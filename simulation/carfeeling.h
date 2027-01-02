/***************************************************************************
                          carfeeling.h  -  What the driver feels, for the vibration of a gamepad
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

#ifndef CARFEELING_H
#define CARFEELING_H

#include "vector.h"

class CCar;

/*
Collisions and landings are short and strong; grass, sliding and scratching along a wall are weak and last as
long as they happen. A gamepad has a slow motor with a large weight, and a fast one with a small weight.
*/
class CCarFeeling
{
public:
	float m_Low = 0.0, m_High = 0.0; //the two motors, 0.0 - 1.0

	//After every frame; the car can have any state
	void update(const CCar &car, float dt);
	void reset() { *this = CCarFeeling(); }

private:
	void addPulse(float strength, float seconds);

	float m_FlightTime = 0.0; //s
	CVector m_FlightVelocity; //the last one before the landing
	float m_Pulse = 0.0, m_PulseTime = 0.0, m_PulseLength = 1.0;
};

#endif
