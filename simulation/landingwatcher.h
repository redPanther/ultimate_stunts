/***************************************************************************
                          landingwatcher.h  -  Notices when a car lands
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

#ifndef LANDINGWATCHER_H
#define LANDINGWATCHER_H

#include "vector.h"

class CCar;

/*
For the sound of a landing. It only looks at the movement of a car, so it also works in replays and for the cars of other
players, where nothing is simulated.
*/
class CLandingWatcher
{
public:
	//Once for every picture. Returns the speed towards the ground (m/s) if the car has just landed, otherwise 0.0
	float update(const CCar &car, float dt);

private:
	float m_FlightTime = 0.0; //s
	CVector m_Position, m_Velocity; //in the last picture
};

#endif
