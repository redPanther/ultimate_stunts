/***************************************************************************
                          drivingaid.cpp  -  Help in corners for human players
                             -------------------
    copyright            : (C) 2026 by the Ultimate Stunts developers
 ***************************************************************************/

/***************************************************************************
 *                                                                         *
 *   This program is free software; you can redistribute it and/or modify  *
 *   it under the terms of the GNU General Public License as published by  *
 *   the Free Software Foundation; either version 2 of the License, or     *
 *   (at your option) any later version.                                   *
 *                                                                         *
 ***************************************************************************/

#include <algorithm>
#include <cmath>

#include "drivingaid.h"
#include "lconfig.h"
#include "world.h"

#define MAX_DISTANCE 14.0 //m from the driving line; further away, the player wants something else

CDrivingAid::eMode CDrivingAid::fromConfig()
{
	CString value = theMainConfig->getValue("simulation", "corner_help");
	if(value == "off") return eOff;
	if(value == "brakes") return eBrakes;
	if(value == "full") return eFull;
	CString difficulty = theMainConfig->getValue("simulation", "difficulty");
	return difficulty == "easy" || difficulty == "off" ? eFull : eOff;
}

void CDrivingAid::apply(const CCar &car, CCarInput &input)
{
	if(m_Mode == eOff) return;
	if(m_Line.empty())
	{
		//A human doesn't follow the line exactly
		float skill = m_Mode == eFull ? 0.95 : 1.1;
		m_Line.create();
		m_Line.planSpeed(car, [skill](unsigned int)
			{ return skill; }, m_Mode == eBrakes);
		if(m_Line.empty()) return;
	}

	m_Line.updatePosition(m_LinePos, car.m_Position);
	const SLinePoint &here = m_Line[m_LinePos];
	float speed = car.m_Velocity.abs();
	CVector nose = car.m_OrientationMatrix * CVector(0, 0, -1);

	//Only on the road, in the right direction, and not during stunts without full help
	if(car.m_SimState != CCar::eRiding || speed < 5.0 || input.m_Handbrake ||
		(here.piece != SLinePoint::eNormal && m_Mode == eBrakes) || (car.m_Position - here.pos).abs() > MAX_DISTANCE ||
		(here.piece != SLinePoint::eLooping && nose.dotProduct(m_Line.getDirection(m_LinePos)) < 0.3))
	{
		m_PreviousNose = nose;
		return;
	}

	float over = speed - here.speed;
	if(over > -1.0)
	{
		input.m_Forward = std::min(input.m_Forward, std::max(0.0f, -over));
		input.m_Backward = std::max(input.m_Backward, std::min(1.0f, 0.3f * over));
	}

	float ahead = std::max(7.0f, 0.4f * speed);
	unsigned int target = m_Line.getAhead(m_LinePos, ahead);
	float steer = CDrivingLine::getSteering(car, m_Line[target].pos, m_PreviousNose);
	if(m_Mode != eFull) return;

	//Only where it's necessary: in corners, at obstacles, and close to the edge of the road. Less against the will of the player.
	float curvature = std::max(fabsf(m_Line.getCurvature(m_LinePos)), fabsf(m_Line.getCurvature(target)));
	CVector offset = car.m_Position - here.pos;
	offset.y = 0.0;
	float strength = 0.7 * std::min(1.0f, std::max(120.0f * curvature, (offset.abs() - 1.5f) / 3.0f));
	if(here.piece != SLinePoint::eNormal || m_Line[target].piece != SLinePoint::eNormal) strength = 0.7;
	if(strength <= 0.0) return;
	if(steer * input.m_Right < 0.0) strength *= 0.8;
	input.m_Right += strength * (steer - input.m_Right);
}
