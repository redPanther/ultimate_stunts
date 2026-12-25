/***************************************************************************
                          keysteering.cpp  -  Steering with keys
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

#include "keysteering.h"

//These values are from tests with a simulated driver, who only has keys and reacts as late as a human
#define SLOW 8.0 //m/s; full steering up to this speed
#define FAST 35.0 //only what is needed from here on
#define LEAST 0.12
#define MARGIN 0.05 //more than the corner needs
#define FACTOR 1.1 //the same
#define AHEAD 0.35 //s; how far to look for the corner
#define HOLD_TIME 0.4 //s; then the steering increases
#define FULL_TIME 0.9 //s; from nothing to the full steering
#define SLIDE_FACTOR 6.0 //1/rad

float CKeySteering::update(float key, const CCar &car, bool handbrake, float dt)
{
	if(!m_Started)
	{
		m_Started = true;
		m_Routes.create(); //without routes, only the time counts
	}

	const float side = key > 0.5 ? 1.0 : (key < -0.5 ? -1.0 : 0.0);
	m_Time = side == m_Side ? m_Time + dt : 0.0;
	m_Side = side;
	if(side == 0.0 || handbrake) return side;

	const float speed = car.m_Velocity.abs();
	float needed = 0.0;
	if(m_Routes.isCreated())
	{
		m_Routes.update(car, side);
		const CDrivingLine &line = m_Routes.getRoute().line;
		if(!line.empty())
		{
			const float curvature = line.getCurvature(line.getAhead(m_Routes.getRoute().pos, AHEAD * speed));
			const float wheelBase = fabsf(car.m_Wheel[0].m_NeutralPos.z - car.m_Wheel[2].m_NeutralPos.z);
			needed = std::max(0.0f, side * car.getSteerInput(atanf(wheelBase * curvature)));
		}
	}

	float value = std::max(float(LEAST), float(FACTOR) * needed + float(MARGIN));
	value += std::max(0.0f, m_Time - float(HOLD_TIME)) / float(FULL_TIME);
	value = std::max(value, float(LEAST) + float(SLIDE_FACTOR) * side * car.getSlipAngle());
	value += std::clamp((float(FAST) - speed) / float(FAST - SLOW), 0.0f, 1.0f);
	return side * std::min(1.0f, value);
}
