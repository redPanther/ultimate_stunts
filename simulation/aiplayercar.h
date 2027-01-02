/***************************************************************************
                          aiplayercar.h  -  An AI player for controlling cars
                             -------------------
    begin                : wo dec 18 2002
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

#ifndef AIPLAYERCAR_H
#define AIPLAYERCAR_H

#include <vector>

#include "player.h"
#include "car.h"
#include "carinput.h"
#include "drivingline.h"
#include "opponents.h"

/**
  *@author CJP
  */

//What a computer player remembers from one frame to the next
struct SAIState
{
	unsigned int m_LinePos = 0; //index of the point closest to the car
	float m_LaneOffset = 0.0; //distance from the driving line, positive = to the right
	bool m_WasAhead = false; //of the first human player
	float m_TalkTime = 0.0;
	float m_Roll = 0.0; //rad, during a jump; < 0.0 = no trick
	CVector m_PreviousNose;
	//Getting away after hitting something
	float m_StuckTime = 0.0, m_ReverseTime = 0.0;
	//Asking to be put back on the road when that doesn't help
	unsigned int m_BestLinePos = 0;
	float m_BestLineTime = 0.0;
};

/*
Computer player. At the start of the race, it calculates a driving line over
the main route of the track and the maximum speed at every point of that line.
During the race, it steers towards a point ahead on the line.
*/
class CAIPlayerCar : public CPlayer, protected SAIState
{
public:
	CAIPlayerCar();

	//1.0 = as fast as possible; lower values are more careful in corners
	float m_Skill;
	SCharacter m_Character;
	/*
	Opponents get help where they would be too slow for a gap or a looping, for example after a corner or an accident: a push
	along the road, and some lift over the gap. Without it, many of them are wrecked on difficult tracks. Not for medals and
	for testing tracks, because they show what a car can really do.
	*/
	bool m_IsOpponent = false;
	~CAIPlayerCar() override;

	bool update() override;
	std::any getState() const override { return static_cast<const SAIState &>(*this); }
	void setState(const std::any &state) override { static_cast<SAIState &>(*this) = std::any_cast<const SAIState &>(state); }

protected:
	bool m_FirstTime;

	CCar *m_Car = nullptr;
	CCarInput *m_Carin = nullptr;

	CDrivingLine m_Line;
	CVector getPointAhead(float distance) const;

	//Controls
	void steerTowards(const CVector &target);

	void updatePush(bool isFree);

	//The other cars
	void updateLane(float &maxSpeed);
	CVector getRight(unsigned int linePos) const;
	void talk();

	void doTricks();
	bool isEasyRoad() const;
	void setTargetSpeed(float v, float &gas, float &brake);
};

#endif
