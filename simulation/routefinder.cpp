/***************************************************************************
                          routefinder.cpp  -  Which route of the track a car takes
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

#include "routefinder.h"
#include "world.h"

#define LOST_DISTANCE 50.0 //m
#define MIN_SPEED 5.0 //m/s; the steering of a slower car says nothing

bool CRouteFinder::create()
{
	m_Routes.clear();
	m_Current = 0;
	if(theWorld->getTrack() == nullptr) return false;

	m_Routes.resize(theWorld->getTrack()->m_Routes.size());
	for(unsigned int i = 0; i < m_Routes.size(); i++) m_Routes[i].line.create(i);
	for(const SRoute &r : m_Routes)
		if(r.line.empty())
		{
			m_Routes.clear();
			break;
		}
	return isCreated();
}

void CRouteFinder::update(const CCar &car, float steering)
{
	CVector nose = car.m_OrientationMatrix * CVector(0, 0, -1);
	float speed = car.m_Velocity.abs(), best = 1e9;
	unsigned int route = m_Current;
	for(unsigned int i = 0; i < m_Routes.size(); i++)
	{
		SRoute &r = m_Routes[i];
		r.line.updatePosition(r.pos, car.m_Position);
		if((r.line[r.pos].pos - car.m_Position).abs() > LOST_DISTANCE)
		{
			//Not found nearby, so the car can be anywhere
			for(unsigned int j = 0; j < r.line.size(); j++)
				if((r.line[j].pos - car.m_Position).abs2() < 0.25 * LOST_DISTANCE * LOST_DISTANCE)
				{
					r.pos = j;
					r.line.updatePosition(r.pos, car.m_Position);
					break;
				}
		}
		if(m_Routes.size() == 1) return;

		float penalty = (r.line[r.pos].pos - car.m_Position).abs() + 8.0 * (1.0 - nose.dotProduct(r.line.getDirection(r.pos)));
		if(i != m_Current) penalty += 1.0; //don't change without a reason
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
	m_Current = route;
}
