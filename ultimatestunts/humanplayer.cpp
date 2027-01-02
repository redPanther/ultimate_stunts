/***************************************************************************
                          humanplayer.cpp  -  A player-class getting input data from the real world ;-)
                             -------------------
    begin                : Thu Dec 5 2002
    copyright            : (C) 2002 by CJP
    email                : cornware-cjp@users.sourceforge.net
 ***************************************************************************/

/***************************************************************************
 *                                                                         *
 *   This program is free software; you can redistribute it and/or modify  *
 *   it under the terms of the GNU General Public License as published by  *
 *   the Free Software Foundation; either version 2 of the License, or     *
 *   (at your option) any later version.                                   *
 *                                                                         *
 ***************************************************************************/

#include <cstdio>
#include <utility>

#include "apriljoke.h"
#include "humanplayer.h"

#include "car.h"
#include "carinput.h"
#include "lconfig.h"

CHumanPlayer::CHumanPlayer(CGameWinSystem *ws, unsigned int ID) : CPlayer(), m_Aid(CDrivingAid::fromConfig())
{
	m_WinSys = ws;
	m_LocalHumanPlayerID = ID;
	m_AutomaticGear = true;
	m_KeyHelp = theMainConfig->getValue("simulation", "key_help") != "false";
	m_ResetTime = -1000.0;
}

CHumanPlayer::~CHumanPlayer()
{
}

bool CHumanPlayer::update()
{
	if(m_MovingObjectId >= 0)
	{
		float up = m_WinSys->getPlayerControlState(eUp, m_LocalHumanPlayerID);
		float down = m_WinSys->getPlayerControlState(eDown, m_LocalHumanPlayerID);
		bool keys = false;
		float steer = m_WinSys->getPlayerSteering(m_LocalHumanPlayerID, keys);

		if(theAprilJoke.isSwapped()) std::swap(up, down);

		//This is called 'input', as it is the input of the moving object.
		//But it is the output of the player.
		CMessage *input = theWorld->getMovingObject(m_MovingObjectId)->m_InputData;

		//TODO: find some way to check what kind of input it is
		CCarInput *carin = (CCarInput *)input;

		carin->m_Forward = up;
		carin->m_Backward = down;
		carin->m_Handbrake = m_WinSys->getPlayerControlState(eHandbrake, m_LocalHumanPlayerID) > 0.5;
		if(m_KeyHelp && keys) steer = m_KeySteering.update(steer, *(const CCar *)theWorld->getMovingObject(m_MovingObjectId), carin->m_Handbrake, theWorld->m_Lastdt);
		carin->m_Right = steer;

		//default
		carin->m_Gear = ((CCar *)theWorld->getMovingObject(m_MovingObjectId))->m_Engine.m_Gear;

		m_Aid.apply(*(const CCar *)theWorld->getMovingObject(m_MovingObjectId), *carin);

		//try the automatic gear, if requested
		if(m_AutomaticGear)
			setAutomaticGear(carin->m_Forward, carin->m_Backward);

		//Try the manual thing
		if(m_WinSys->playerKeyWasPressed(eShiftUp, m_LocalHumanPlayerID) && carin->m_Gear < 6)
			carin->m_Gear++;
		//Reverse only at a low speed
		bool slow = theWorld->getMovingObject(m_MovingObjectId)->m_Velocity.abs() < 5.0;
		if(m_WinSys->playerKeyWasPressed(eShiftDown, m_LocalHumanPlayerID) && carin->m_Gear > (slow ? 0 : 1))
			carin->m_Gear--;

		//The sound starts when this becomes true
		carin->m_CarHorn = m_WinSys->playerKeyWasPressed(eHorn, m_LocalHumanPlayerID);

		//Keep it for some time: in a network game, not every state reaches the server
		float now = theWorld->m_LastTime;
		if(m_WinSys->playerKeyWasPressed(eReset, m_LocalHumanPlayerID)) m_ResetTime = now;
		carin->m_Reset = now >= m_ResetTime && now < m_ResetTime + 0.2;

		updateRumble(*(const CCar *)theWorld->getMovingObject(m_MovingObjectId));

		return true; //input has changed (TODO: make a better system)
	}

	return false;
}

#define RUMBLE_INTERVAL 0.04 //s; wireless gamepads can't get a message in every frame
#define RUMBLE_LENGTH 0.15 //s; it ends by itself when there are no more messages, such as in a pause

void CHumanPlayer::updateRumble(const CCar &car)
{
	m_Feeling.update(car, theWorld->m_Lastdt);

	m_RumbleTime += theWorld->m_Lastdt;
	const float low = m_Feeling.m_Low, high = m_Feeling.m_High;
	const bool isStronger = low > m_RumbleLow + 0.1 || high > m_RumbleHigh + 0.1; //an impact can't wait
	if(!isStronger && m_RumbleTime < RUMBLE_INTERVAL) return;
	if(low < 0.02 && high < 0.02 && m_RumbleLow < 0.02 && m_RumbleHigh < 0.02) return;

	m_WinSys->rumble(m_LocalHumanPlayerID, low, high, RUMBLE_LENGTH);
	m_RumbleLow = low;
	m_RumbleHigh = high;
	m_RumbleTime = 0.0;
}
