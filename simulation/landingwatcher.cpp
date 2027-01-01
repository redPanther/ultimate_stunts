/***************************************************************************
                          landingwatcher.cpp  -  Notices when a car lands
                             -------------------
    copyright            : (C) 2027 by the Ultimate Stunts developers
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
#include "landingwatcher.h"

#define MIN_FLIGHT_TIME 0.2 //s; shorter ones are only bumps
#define MIN_LANDING_SPEED 3.0 //m/s, towards the ground

float CLandingWatcher::update(const CCar &car, float dt)
{
	if(dt <= 0.0) return 0.0; //pause

	//Wheels only have a height if they touch something, see CCar::simulateAir()
	const bool flying = std::all_of(std::begin(car.m_Wheel), std::end(car.m_Wheel), [](const CCarWheel &w)
		{ return w.m_Height < 0.001; });

	//A car that is put back on the road, or a replay at another time, doesn't land
	const bool jumped = (car.m_Position - m_Position).abs() > 5.0 + 2.0 * dt * std::max(car.m_Velocity.abs(), m_Velocity.abs());

	//The ground only takes away the speed towards it. The springs can need one more picture until the wheels have a height.
	const CVector change = car.m_Velocity - m_Velocity, up = car.m_OrientationMatrix * CVector(0, 1, 0);
	const float speed = change.abs();
	const bool landed = !jumped && m_FlightTime > MIN_FLIGHT_TIME && speed > MIN_LANDING_SPEED + 20.0 * dt &&
		fabs(change.dotProduct(up)) > 0.6 * speed; //not a wall

	m_FlightTime = flying && !jumped && !landed ? m_FlightTime + dt : 0.0;
	m_Position = car.m_Position;
	m_Velocity = car.m_Velocity;
	return landed ? speed : 0.0;
}
