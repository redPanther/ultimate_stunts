/***************************************************************************
                          cracks.h  -  Cracks in the windscreen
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

#ifndef CRACKS_H
#define CRACKS_H

#include <vector>

/*
Every hit makes the cracks in the windscreen a bit longer. They begin at one place, and split again and again. When the
car is wrecked, they grow over the whole windscreen, as in the original Stunts.
All lengths are relative to the height of the window: x goes from 0 to aspect, y from 0 to 1.
*/
class CCracks
{
public:
	struct SLine
	{
		float x0, y0, x1, y1;
		float begin, end; //when it is reached: about the distance to the first point of all cracks, along the cracks
	};

	//The same seed gives the same cracks. x, y: where they begin
	void create(unsigned int seed, float aspect, float x, float y);

	//How far the cracks go with this damage (0.0 .. 1.0)
	float getLength(float damage) const;

	//The part of them that is not longer than this
	std::vector<SLine> getLines(float distance) const;

	void draw(float height, float distance) const; //between uiBegin() and uiEnd()

private:
	std::vector<SLine> m_Lines;
	float m_Reach = 0.0; //the longest distance
};

#endif
