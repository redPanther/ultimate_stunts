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

	//Every landing is the same short vibration, also when it damages the car
	bool landed = false;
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
			landed = -m_FlightVelocity.dotProduct(up) > (m_FlightTime > MIN_FLIGHT ? MIN_LANDING : MIN_IMPACT);
		}
		m_FlightTime = 0.0;
	}

	//Collisions, and scratching along something
	float impact = 0.0;
	bool fatal = false, scratch = false;
	for(const CCollisionData &c : car.m_AllCollisions)
	{
		const float towards = c.getRadVel(), along = c.getTangVel();
		const bool isScratch = towards < 5.0 && towards < 0.5 * along;
		if(!isScratch) impact = std::max(impact, towards);
		scratch = scratch || (isScratch && along > 3.0);
		fatal = fatal || c.fatal;
	}
	if(fatal)
		addPulse(1.0, 0.8);
	else if(landed)
		addPulse(0.5, 0.15);
	else if(impact > 2.0) //m/s
		addPulse(0.3 + impact / 20.0, 0.3);

	//The ground below the wheels
	bool grass = false;
	float skid = 0.0;
	if(car.m_SimState == CCar::eRiding && speed > 2.0)
		for(const CCarWheel &w : car.m_Wheel)
		{
			if(w.m_Ground.material == nullptr || w.m_Ground.nor.abs2() < 0.25) continue;
			const CMaterial::eSurface surface = w.m_Ground.material->m_Surface;
			grass = grass || surface == CMaterial::eGrass;
			if(surface == CMaterial::eRoad) skid += 0.25 * std::min(1.0f, w.m_SkidVolume);
		}
	skid = skid > 0.2 ? 0.25 * skid : 0.0; //not at every corner

	const float pulse = m_PulseTime > 0.0 ? m_Pulse * m_PulseTime / m_PulseLength : 0.0;
	m_Low = std::max(pulse, grass ? 0.12f : 0.0f);
	m_High = std::max({0.7f * pulse, skid, scratch ? 0.2f : 0.0f});
}
