/***************************************************************************
                          routefinder.h  -  Which route of the track a car takes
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

#ifndef ROUTEFINDER_H
#define ROUTEFINDER_H

#include <vector>

#include "car.h"
#include "drivingline.h"

//Follows a car over the main route and the side routes of the track
class CRouteFinder
{
public:
	struct SRoute
	{
		CDrivingLine line;
		unsigned int pos = 0; //the point that is closest to the car
	};

	//For the track that is loaded in theWorld. False if it has no routes
	bool create();
	bool isCreated() const { return !m_Routes.empty(); }

	//steering: -1.0 .. 1.0. At a junction, only the player knows where he wants to go
	void update(const CCar &car, float steering);

	const SRoute &getRoute() const { return m_Routes[m_Current]; }
	unsigned int getNumber() const { return m_Current; }

	std::vector<SRoute> m_Routes;

protected:
	unsigned int m_Current = 0; //the one where the car is, or wants to go
};

#endif
