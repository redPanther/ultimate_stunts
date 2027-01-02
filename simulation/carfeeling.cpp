/***************************************************************************
                          carfeeling.cpp  -  What the driver feels, for the vibration of a gamepad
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

#include "car.h"
#include "carfeeling.h"
#include "material.h"

#define MIN_FLIGHT 0.15 //s; less than that is only a bump, if it isn't hard
#define MIN_LANDING 2.0 //m/s, towards the ground
#define MIN_IMPACT 6.0 //m/s, after a very short flight
#define HARD_LANDING 25.0 //m/s, the strongest one; more than that damages the car

void CCarFeeling::addPulse(float strength, float seconds)
{
	strength = std::min(strength, 1.0f);
	const float now = m_PulseTime > 0.0 ? m_Pulse * m_PulseTime / m_PulseLength : 0.0;
	if(strength <= now) return;
	m_Pulse = strength;
	m_PulseTime = m_PulseLength = seconds;
}

void CCarFeeling::update(const CCar &car, float dt)
{
	m_PulseTime = std::max(0.0f, m_PulseTime - dt);
	const float speed = car.m_Velocity.abs();

	//Collisions, and scratching along something
	float impact = 0.0, scratch = 0.0;
	bool fatal = false;
	for(const CCollisionData &c : car.m_AllCollisions)
	{
		impact = std::max(impact, c.getRadVel());
		scratch = std::max(scratch, c.getTangVel() * (c.surface == CCollisionData::eSoft ? 0.4f : 1.0f));
		fatal = fatal || c.fatal;
	}
	if(fatal)
		addPulse(1.0, 0.8);
	else if(impact > 2.0) //m/s
		addPulse(0.3 + impact / 20.0, 0.3);

	//Landings
	if(car.m_SimState == CCar::eFlying)
	{
		m_FlightTime += dt;
		m_FlightVelocity = car.m_Velocity;
	}
	else
	{
		if(m_FlightTime > 0.0)
		{
			CVector up(0, 1, 0);
			for(const CCarWheel &w : car.m_Wheel)
				if(w.m_Ground.nor.abs2() > 0.25) up = w.m_Ground.nor;
			const float landing = -m_FlightVelocity.dotProduct(up);
			if(landing > (m_FlightTime > MIN_FLIGHT ? MIN_LANDING : MIN_IMPACT))
			{
				const float strength = std::min(1.0, landing / HARD_LANDING);
				addPulse(0.25 + 0.75 * strength, 0.15 + 0.3 * strength);
			}
		}
		m_FlightTime = 0.0;
	}

	//The ground below the wheels
	float rough = 0.0, skid = 0.0;
	if(car.m_SimState == CCar::eRiding)
		for(const CCarWheel &w : car.m_Wheel)
		{
			if(w.m_Ground.material == nullptr || w.m_Ground.nor.abs2() < 0.25) continue;
			const CMaterial::eSurface surface = w.m_Ground.material->m_Surface;
			if(surface == CMaterial::eGrass)
				rough += 0.25 * 0.3;
			else if(surface == CMaterial::eDirt)
				rough += 0.25 * 0.15;
			else if(surface == CMaterial::eRoad)
				skid += 0.25 * std::min(1.0f, w.m_SkidVolume);
		}
	rough *= std::min(1.0, speed / 30.0);
	skid = skid > 0.2 ? 0.25 * skid : 0.0; //not at every corner
	scratch = std::min(1.0, 0.02 * scratch);

	const float pulse = m_PulseTime > 0.0 ? m_Pulse * m_PulseTime / m_PulseLength : 0.0;
	m_Low = std::max({pulse, rough, 0.3f * scratch});
	m_High = std::max({0.7f * pulse, 0.3f * rough, skid, 0.5f * scratch});
}
