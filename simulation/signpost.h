/***************************************************************************
                          ghost.cpp  -  Racing against your own best time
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


#ifndef SIGNPOST_H
#define SIGNPOST_H

#include <vector>

#include "routefinder.h"

/*
Shows a driver where the race goes on, after a spin, next to the road or in the wrong direction.
*/
class CSignpost
{
public:
	struct SMark //on the road
	{
		CVector position, normal, direction;
	};

	void reset(); //for a new game
	void update(const CCar &car);

	float getStrength() const { return m_Strength; } //0.0 = not needed .. 1.0
	const CVector &getTarget() const { return m_Target; } //where to go now
	const std::vector<SMark> &getMarks() const { return m_Marks; }

protected:
	CRouteFinder m_Routes;
	std::vector<SMark> m_Marks;
	CVector m_Target;
	float m_LastTime = 0.0, m_LostTime = 0.0, m_FoundTime = 0.0, m_Strength = 0.0;
	bool m_Ready = false, m_Visible = false;

	void findWay(const CCar &car);
};

#endif
