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
namespace std {}
using namespace std;

#include "player.h"
#include "car.h"
#include "carinput.h"
#include "opponents.h"

/**
  *@author CJP
  */

/*
Computer player. At the start of the race, it calculates a driving line over
the main route of the track and the maximum speed at every point of that line.
During the race, it steers towards a point ahead on the line.
*/
class CAIPlayerCar : public CPlayer
{
	public:
		CAIPlayerCar();

		//1.0 = as fast as possible; lower values are more careful in corners
		float m_Skill;
		SCharacter m_Character;
		~CAIPlayerCar() override;

		bool update() override;

	protected:
		bool m_FirstTime;

		CCar *m_Car;
		CCarInput *m_Carin;

		//Driving line
		struct SLinePoint
		{
			CVector pos;
			float mu;       //friction of the road surface
			float maxSpeed; //limit of the track piece; <= 0 if there is none
			float speed;    //planned speed, including braking for what comes next
			int crest;      //how much the slope decreases here: the car can come loose from the road
		};
		vector<SLinePoint> m_Line;
		unsigned int m_LinePos; //index of the point closest to the car

		void createLine();
		void addPoint(const CVector &pos, float mu, float maxSpeed = 0.0);
		void addCurve(
			const CVector &p1, const CVector &dir1,
			const CVector &p2, const CVector &dir2, float mu, float maxSpeed = 0.0);
		void planSpeed();
		void updateLinePos();
		CVector getPointAhead(float distance) const;

		//Controls
		void steerTowards(const CVector &target);

		//The other cars
		float m_LaneOffset; //distance from the driving line, positive = to the right
		void updateLane(float &maxSpeed);
		CVector getRight(unsigned int linePos) const;
		bool m_WasAhead; //of the first human player
		float m_TalkTime;
		void talk();

		void doTricks();
		float m_Roll; //rad, during a jump; < 0.0 = no trick
		void setTargetSpeed(float v, float &gas, float &brake);
		CVector m_PreviousNose;

		//Getting away after hitting something
		float m_StuckTime, m_ReverseTime;

		//Asking to be put back on the road when that doesn't help
		unsigned int m_BestLinePos;
		float m_BestLineTime;
};

#endif
