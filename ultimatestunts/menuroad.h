/***************************************************************************
                          menuroad.h  -  The road of the main menu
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

#ifndef MENUROAD_H
#define MENUROAD_H

#include <vector>

#include "vector.h"

class CCar;
class CGraphicWorld;
class CReflection;
struct SGraphicSettings;

/*
The road behind the main menu is the same for every track: straight at the car, and then a wide corner. The real
one could end at the edge of a hill, or in a building. It is only a picture, nobody can drive there.
*/
class CMenuRoad
{
public:
	//After the tiles of the track, and before the graphics are loaded
	void loadTiles();
	void clear();

	//Around a car that stands on the start
	void place(const CCar &car, int radius);
	bool isPlaced() const { return !m_Pieces.empty(); }

	int getGroundModel() const { return m_Ground; }
	float getHeight() const { return m_Height; }

	//Only what is closer to center than range. lod 0: depends on the distance
	void draw(CGraphicWorld &world, const SGraphicSettings &settings, CReflection *reflection, const CVector &center, float range, int lod) const;

private:
	struct SPiece
	{
		int model;
		CVector position;
		int rotation; //in steps of 90 degrees
	};
	std::vector<SPiece> m_Pieces;
	int m_Ground = -1, m_Straight = -1, m_CornerIn = -1, m_CornerMiddle = -1, m_CornerOut = -1; //tile models
	float m_Height = 0.0;
};

#endif
