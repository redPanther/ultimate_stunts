/***************************************************************************
                          codriver.h  -  Tells the player what comes next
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

#ifndef CODRIVER_H
#define CODRIVER_H

#include <vector>

#include "roadsigns.h"
#include "routefinder.h"

/*
Knows all routes, and announces the next corner or stunt of the one where the car is.
Before a junction, there can be one more call for the other way.
*/
class CCoDriver
{
public:
	enum eUrgency
	{
		eCalm,
		eAttention, //brake soon, or accelerate
		eUrgent //too fast, or too slow for a stunt
	};

	struct SCall
	{
		SRoadSign::eType type;
		int speed; //km/h, 0 = none
		bool recommended; //at least this speed
		float distance; //m, 0.0 = it's here
		eUrgency urgency;
		bool otherWay; //only if the player leaves the current route at a junction
	};

	void reset(); //for a new game
	void update(const CCar &car);

	//At most two; the first one is for the most probable way
	const std::vector<SCall> &getCalls() const { return m_Calls; }

protected:
	CRouteFinder m_Routes;
	std::vector<std::vector<SPaceNote>> m_Notes; //of every route
	std::vector<SCall> m_Calls;
	bool m_Ready = false;

	bool findCall(const CCar &car, unsigned int route, SCall &call) const;
};

#endif
