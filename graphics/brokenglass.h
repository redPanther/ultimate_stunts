/***************************************************************************
                          brokenglass.h  -  The windscreen of a wrecked car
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

#ifndef BROKENGLASS_H
#define BROKENGLASS_H

#include <vector>

#include "usgl.h"

/*
A net of cracks around the place that was hit. The pieces between them are a bit tilted, so everything behind them
is seen at a slightly wrong place, and some reflect more light than others.
All lengths are relative to the height of the window: x goes from 0 to aspect, y from 0 to 1.
*/
class CBrokenGlass
{
public:
	struct SPoint
	{
		float x, y;
	};
	struct SPiece
	{
		std::vector<SPoint> corners; //counterclockwise
		SPoint shift; //of what is behind it
		float light; //-1.0 .. 1.0
	};
	struct SCrack
	{
		SPoint from, to;
		float strength; //0.0 .. 1.0
	};

	CBrokenGlass() {}
	~CBrokenGlass();
	CBrokenGlass(const CBrokenGlass &) = delete;
	CBrokenGlass &operator=(const CBrokenGlass &) = delete;

	//The same seed gives the same cracks. x, y: the place that was hit
	void create(unsigned int seed, float aspect, float x, float y);

	//Between uiBegin() and uiEnd(). What is in the viewport now is behind the glass
	void draw(float width, float height);

	std::vector<SPiece> m_Pieces;
	std::vector<SCrack> m_Cracks;

private:
	GLuint m_Behind = 0; //texture
};

#endif
