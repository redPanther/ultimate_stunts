/***************************************************************************
                          codriver.cpp  -  Tells the player what comes next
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

#include "codriver.h"
#include "world.h"

#define MIN_RANGE 120.0 //m
#define RANGE_TIME 4.5 //s
#define MAX_DISTANCE 25.0 //m from the route; further away, the car is lost
#define JUNCTION_DISTANCE 10.0 //m; other routes that are this close still can be taken
#define SAME_DISTANCE 15.0 //m; calls that are closer together mean the same thing
#define BRAKES 8.0 //m/s^2 on a dry road
#define ACCELERATION 4.0 //m/s^2
#define TOLERANCE 1.1 //the speeds on the signs are a bit careful

void CCoDriver::reset()
{
	m_Ready = false;
	m_Calls.clear();
}

bool CCoDriver::findCall(const CCar &car, unsigned int route, SCall &call) const
{
	const CRouteFinder::SRoute &r = m_Routes.m_Routes[route];
	float speed = car.m_Velocity.abs(), range = std::max(MIN_RANGE, RANGE_TIME * speed);

	//Not if the car is somewhere else, or goes into the wrong direction
	CVector offset = car.m_Position - r.line[r.pos].pos, nose = car.m_OrientationMatrix * CVector(0, 0, -1);
	offset.y = 0.0;
	if(offset.abs() > (route == m_Routes.getNumber() ? MAX_DISTANCE : JUNCTION_DISTANCE)) return false;
	if(r.line[r.pos].piece != SLinePoint::eLooping && nose.dotProduct(r.line.getDirection(r.pos)) < 0.0) return false;

	for(const SPaceNote &n : m_Notes[route])
	{
		if(n.end < r.pos || n.isWide()) continue;
		//The rest of a stunt is not interesting
		if(!n.isCorner && n.begin < r.pos) continue;

		call.type = n.type;
		call.speed = n.speed;
		call.recommended = n.recommended;
		call.distance = getLineLength(r.line, r.pos, n.begin);
		call.urgency = eCalm;
		if(call.distance > range) return false;
		if(n.speed == 0) return true;

		float wanted = n.speed / 3.6, d = call.distance;
		if(n.recommended)
		{
			if(speed < wanted) call.urgency = eAttention;
			if(sqrtf(speed * speed + 2.0 * ACCELERATION * d) < 0.95 * wanted) call.urgency = eUrgent;
		}
		else
		{
			wanted *= TOLERANCE;
			float brakes = BRAKES * theWorld->m_Conditions.grip;
			if(speed > sqrtf(wanted * wanted + brakes * d)) call.urgency = eAttention;
			if(speed > sqrtf(wanted * wanted + 2.0 * brakes * d)) call.urgency = eUrgent;
		}
		return true;
	}
	return false;
}

void CCoDriver::update(const CCar &car)
{
	if(!m_Ready)
	{
		m_Ready = true;
		m_Notes.clear();
		m_Routes.create();
		for(const CRouteFinder::SRoute &r : m_Routes.m_Routes) m_Notes.push_back(createPaceNotes(r.line));
	}
	m_Calls.clear();
	if(!m_Routes.isCreated()) return;

	//Also in replays, the position of the steering wheel is known
	m_Routes.update(car, car.m_DesiredSteering);

	SCall call;
	call.otherWay = false;
	if(findCall(car, m_Routes.getNumber(), call)) m_Calls.push_back(call);
	for(unsigned int i = 0; i < m_Notes.size() && m_Calls.size() < 2; i++)
	{
		if(i == m_Routes.getNumber() || !findCall(car, i, call)) continue;
		call.otherWay = true;
		if(call.urgency == eUrgent) call.urgency = eAttention; //the player doesn't have to go there
		bool known = false;
		for(const SCall &c : m_Calls)
			if(c.type == call.type && fabsf(c.distance - call.distance) < SAME_DISTANCE) known = true;
		if(!known) m_Calls.push_back(call);
	}
}
