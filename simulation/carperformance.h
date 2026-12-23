/***************************************************************************
                          carperformance.h  -  What a car can do, for the data sheet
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

#ifndef CARPERFORMANCE_H
#define CARPERFORMANCE_H

#include <vector>

#include "cstring.h"

struct CCarPerformance
{
	static constexpr float INTERVAL = 0.1; //s

	float power = 0.0; //W
	float mass = 0.0; //kg
	enum
	{
		eRear,
		eFront,
		eAll
	} drive = eRear;

	//Accelerating with full gas on a flat road, from standing still
	std::vector<float> speed; //m/s, for every INTERVAL
	float time100 = -1.0; //s until 100 km/h; negative if it never gets there
	float topSpeed = 0.0; //m/s

	//Calculated with the same forces as in CCar, but without simulating the whole car
	static CCarPerformance calculate(const CString &carfile);
};

#endif
