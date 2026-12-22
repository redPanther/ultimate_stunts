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
#define FREE_DISTANCE 1.5 //m from the driving line; closer to it, the player doesn't need help on a straight road
#define MAX_STRENGTH 0.7
#define STEER_TIME 0.05 //s
#define STEER_SPEED 8.0 //1/s
#define STRENGTH_TIME 0.10 //s
//Part of the player's steering that always remains
#define AUTHORITY 0.75
#define AUTHORITY_CORNER 0.2 //in a corner, as long as the help doesn't want the other direction: it prevents turning too much
#define SMALL_INPUT 0.3 //below this, the authority fades out, so that nothing jumps close to the center of a stick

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
		steer(car, input, false);
		return;
	}

	float over = speed - here.speed;
	if(over > -1.0)
	{
		input.m_Forward = std::min(input.m_Forward, std::max(0.0f, -over));
		input.m_Backward = std::max(input.m_Backward, std::min(1.0f, 0.3f * over));
	}

	steer(car, input, true);
}

void CDrivingAid::steer(const CCar &car, CCarInput &input, bool active)
{
	if(m_Mode != eFull) return;

	float wanted = m_Steer, strength = 0.0, corner = 0.0;
	if(active)
	{
		const SLinePoint &here = m_Line[m_LinePos];
		float speed = car.m_Velocity.abs();
		unsigned int target = m_Line.getAhead(m_LinePos, std::max(7.0f, 0.4f * speed));

		//From the physics, not from the previous frame: frames don't all take the same time
		float turning = car.m_AngularVelocity.dotProduct(car.m_OrientationMatrix * CVector(0, 1, 0)) / speed;
		wanted = CDrivingLine::getSteering(car, m_Line[target].pos, turning);

		//Only where it's necessary: in corners, at obstacles, and close to the edge of the road
		float curvature = std::max(fabsf(m_Line.getCurvature(m_LinePos)), fabsf(m_Line.getCurvature(target)));
		CVector offset = car.m_Position - here.pos;
		offset.y = 0.0;
		corner = std::min(1.0f, 120.0f * curvature);
		if(here.piece != SLinePoint::eNormal || m_Line[target].piece != SLinePoint::eNormal) corner = 1.0;
		strength = std::max(corner, (offset.abs() - float(FREE_DISTANCE)) / 3.0f);
		strength = MAX_STRENGTH * std::min(1.0f, std::max(0.0f, strength));
	}

	float dt = theWorld->m_Lastdt;
	float change = (1.0 - expf(-dt / STEER_TIME)) * (wanted - m_Steer), limit = STEER_SPEED * dt;
	m_Steer += std::max(-limit, std::min(limit, change));
	m_Strength += (1.0 - expf(-dt / STRENGTH_TIME)) * (strength - m_Strength);
	m_Corner += (1.0 - expf(-dt / STRENGTH_TIME)) * (corner - m_Corner);

	//The player has the last word: the help takes a bit away, but never turns against the player
	float player = input.m_Right, size = fabsf(player), side = player < 0.0 ? -1.0 : 1.0;
	float result = side * (player + m_Strength * (m_Steer - player)); //positive: where the player steers to
	float against = std::max(0.0f, std::min(1.0f, -4.0f * side * m_Steer));
	float least = size * (AUTHORITY - (AUTHORITY - AUTHORITY_CORNER) * m_Corner * (1.0f - against));
	if(result < least) result += std::min(1.0f, size / float(SMALL_INPUT)) * (least - result);
	input.m_Right = side * result;
}
