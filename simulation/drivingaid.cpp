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
#define FREE_DISTANCE 4.5 //m from the driving line; closer to it, the player doesn't need help on a straight road
#define MIN_SPEED 5.0 //m/s
#define FULL_SPEED 14.0 //m/s; below it, the help is weaker
#define MAX_STRENGTH 0.7
#define STEER_TIME 0.05 //s
#define STEER_SPEED 8.0 //1/s
#define STRENGTH_TIME 0.10 //s
//Part of the player's steering that always remains
#define AUTHORITY 0.75
#define AUTHORITY_CORNER 0.35 //in a corner, as long as the help doesn't want the other direction: it prevents turning too much
#define RESISTANCE_TIME 0.4 //s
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
	if(m_Routes.empty())
	{
		//A human doesn't follow the line exactly
		float skill = m_Mode == eFull ? 0.95 : 1.1;
		m_Routes.resize(theWorld->getTrack()->m_Routes.size());
		for(unsigned int i = 0; i < m_Routes.size(); i++)
		{
			m_Routes[i].line.create(i);
			m_Routes[i].line.planSpeed(car, [skill](unsigned int)
				{ return skill; }, m_Mode == eBrakes);
		}
	}
	if(m_Routes.empty() || m_Routes[0].line.empty()) return;

	chooseRoute(car, input.m_Right);
	const CDrivingLine &line = m_Routes[m_Route].line;
	unsigned int pos = m_Routes[m_Route].pos;
	const SLinePoint &here = line[pos];
	float speed = car.m_Velocity.abs();
	CVector nose = car.m_OrientationMatrix * CVector(0, 0, -1);

	//Only on the road, in the right direction, and not during stunts without full help
	if(car.m_SimState != CCar::eRiding || speed < MIN_SPEED || input.m_Handbrake ||
		(here.piece != SLinePoint::eNormal && m_Mode == eBrakes) || (car.m_Position - here.pos).abs() > MAX_DISTANCE ||
		(here.piece != SLinePoint::eLooping && nose.dotProduct(line.getDirection(pos)) < 0.3))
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

//At a junction, only the player knows where he wants to go
void CDrivingAid::chooseRoute(const CCar &car, float steering)
{
	CVector nose = car.m_OrientationMatrix * CVector(0, 0, -1);
	float speed = car.m_Velocity.abs(), best = 1e9;
	unsigned int route = m_Route;
	for(unsigned int i = 0; i < m_Routes.size(); i++)
	{
		SRoute &r = m_Routes[i];
		r.line.updatePosition(r.pos, car.m_Position);
		if(m_Routes.size() == 1) return;

		float penalty = (r.line[r.pos].pos - car.m_Position).abs() + 8.0 * (1.0 - nose.dotProduct(r.line.getDirection(r.pos)));
		if(i != m_Route) penalty += 1.0; //don't change without a reason
		if(fabsf(steering) > 0.3 && speed > MIN_SPEED)
		{
			//Which way does it go?
			CVector ahead = r.line[r.line.getAhead(r.pos, std::max(25.0f, 1.2f * speed))].pos - car.m_Position;
			float side = ahead.dotProduct(car.m_OrientationMatrix * CVector(1, 0, 0)) / (ahead.abs() + 0.1);
			penalty -= 10.0 * std::max(-0.5f, std::min(0.5f, steering < 0.0f ? -side : side));
		}
		if(penalty < best)
		{
			best = penalty;
			route = i;
		}
	}
	m_Route = route;
}

void CDrivingAid::steer(const CCar &car, CCarInput &input, bool active)
{
	if(m_Mode != eFull) return;

	float wanted = m_Steer, strength = 0.0, corner = 0.0;
	if(active)
	{
		const CDrivingLine &line = m_Routes[m_Route].line;
		unsigned int pos = m_Routes[m_Route].pos;
		const SLinePoint &here = line[pos];
		float speed = car.m_Velocity.abs();
		unsigned int target = line.getAhead(pos, std::max(7.0f, 0.4f * speed));

		//From the physics, not from the previous frame: frames don't all take the same time
		float turning = car.m_AngularVelocity.dotProduct(car.m_OrientationMatrix * CVector(0, 1, 0)) / speed;
		wanted = CDrivingLine::getSteering(car, line[target].pos, turning);

		//Only where it's necessary: in corners, at obstacles, and close to the edge of the road
		float curvature = std::max(fabsf(line.getCurvature(pos)), fabsf(line.getCurvature(target)));
		CVector offset = car.m_Position - here.pos;
		offset.y = 0.0;
		corner = std::min(1.0f, 120.0f * curvature);
		if(here.piece != SLinePoint::eNormal || line[target].piece != SLinePoint::eNormal) corner = 1.0;
		strength = std::max(corner, (offset.abs() - float(FREE_DISTANCE)) / 3.0f);
		strength = MAX_STRENGTH * std::min(1.0f, std::max(0.0f, strength));
		strength *= std::min(1.0f, (speed - float(MIN_SPEED)) / float(FULL_SPEED - MIN_SPEED));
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
	m_Resistance += size > 0.4 && against > 0.5 ? dt / RESISTANCE_TIME : -0.5 * dt / RESISTANCE_TIME;
	m_Resistance = std::max(0.0f, std::min(1.0f, m_Resistance));
	result += m_Resistance * (size - result);
	float least = size * (AUTHORITY + (1.0 - AUTHORITY) * m_Resistance - (AUTHORITY - AUTHORITY_CORNER) * m_Corner * (1.0f - against));
	if(result < least) result += std::min(1.0f, size / float(SMALL_INPUT)) * (least - result);
	input.m_Right = side * result;
}
