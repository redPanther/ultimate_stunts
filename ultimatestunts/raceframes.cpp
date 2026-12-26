/***************************************************************************
                          raceframes.cpp  -  Remembers where the cars were during a race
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

#include "car.h"
#include "ghost.h"
#include "raceframes.h"
#include "world.h"

#define FRAME_INTERVAL 0.04 //s

SRaceFrame SRaceFrame::get()
{
	SRaceFrame ret;
	ret.time = theWorld->m_LastTime;
	for(unsigned int i = 0; i < theWorld->getNumObjects(CDataObject::eMovingObject); i++)
	{
		const CCar *car = (const CCar *)theWorld->getMovingObject(i);
		SCarState s;
		s.position = car->m_Position;
		s.velocity = car->m_Velocity;
		s.orientation = car->m_OrientationMatrix;
		for(int w = 0; w < 4; w++)
		{
			s.steering[w] = car->m_Wheel[w].m_DesiredSt;
			s.rotation[w] = car->m_Wheel[w].m_a;
			s.height[w] = car->m_Wheel[w].m_Height;
		}
		s.damage = car->m_RuleStatus.m_Damage;
		s.brakeLight = car->m_BrakeLight;
		s.state = car->m_RuleStatus.state;
		ret.cars.push_back(s);
	}
	return ret;
}

void SRaceFrame::set(const SRaceFrame &a, const SRaceFrame &b, float f)
{
	for(unsigned int i = 0; i < a.cars.size() && i < theWorld->getNumObjects(CDataObject::eMovingObject); i++)
	{
		CCar *car = (CCar *)theWorld->getMovingObject(i);
		const SCarState &sa = a.cars[i], &sb = b.cars[i];
		float g = (sa.position - sb.position).abs() < 5.0 ? f : 0.0; //not after a reset
		car->m_Position = (1.0 - g) * sa.position + g * sb.position;
		car->m_Velocity = sa.velocity;
		car->m_OrientationMatrix = g > 0.0 ? mixOrientation(sa.orientation, sb.orientation, g) : sa.orientation;
		for(int w = 0; w < 4; w++)
		{
			car->m_Wheel[w].m_DesiredSt = sa.steering[w];
			car->m_Wheel[w].m_a = sa.rotation[w];
			car->m_Wheel[w].m_Height = (1.0 - g) * sa.height[w] + g * sb.height[w];
		}
		car->m_RuleStatus.m_Damage = sa.damage;
		car->m_BrakeLight = sa.brakeLight;
		car->m_RuleStatus.state = decltype(car->m_RuleStatus.state)(sa.state);
		car->resetBodyPositions();
	}
}

void CRaceFrames::add(float time)
{
	if(!m_Frames.empty() && time < m_Frames.back().time + FRAME_INTERVAL) return;
	m_Frames.push_back(SRaceFrame::get());
	m_Frames.back().time = time;
}

void CRaceFrames::show(float time) const
{
	if(m_Frames.empty()) return;
	auto next = std::upper_bound(m_Frames.begin(), m_Frames.end(), time,
		[](float t, const SRaceFrame &f)
		{ return t < f.time; });
	const SRaceFrame &b = next == m_Frames.end() ? m_Frames.back() : *next;
	const SRaceFrame &a = next == m_Frames.begin() ? m_Frames.front() : *(next - 1);
	SRaceFrame::set(a, b, b.time > a.time ? std::clamp((time - a.time) / (b.time - a.time), 0.0f, 1.0f) : 0.0f);
}

void CRaceFrames::goBack(float time)
{
	while(!m_Frames.empty() && m_Frames.back().time > time) m_Frames.pop_back();
}
