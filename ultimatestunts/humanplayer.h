/***************************************************************************
                          humanplayer.h  -  A player-class getting input data from the real world ;-)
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

#ifndef HUMANPLAYER_H
#define HUMANPLAYER_H

#include "player.h"
#include "carfeeling.h"
#include "drivingaid.h"
#include "keysteering.h"
#include "usmacros.h"
#include "gamewinsystem.h"

/**
  *@author CJP
  */

class CHumanPlayer : public CPlayer
{
public:
	CHumanPlayer(CGameWinSystem *ws, unsigned int ID);
	~CHumanPlayer() override;

	bool m_AutomaticGear;
	CKeySteering m_KeySteering;
	bool m_KeyHelp;
	CDrivingAid m_Aid;

	bool update() override;
	void setState(const std::any & /*state*/) override
	{
		m_ResetTime = -1000.0;
		m_Feeling.reset();
	}
	bool isHuman() const override { return true; }

protected:
	CGameWinSystem *m_WinSys;
	unsigned int m_LocalHumanPlayerID;
	float m_ResetTime; //when the reset key was pressed

	void updateRumble(const CCar &car);
	CCarFeeling m_Feeling;
	float m_RumbleLow = 0.0, m_RumbleHigh = 0.0, m_RumbleTime = 0.0; //the last message to the gamepad, and the time since then
};

#endif
