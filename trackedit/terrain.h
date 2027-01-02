/***************************************************************************
                          terrain.h  -  Raising and lowering the land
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

#ifndef TERRAIN_H
#define TERRAIN_H

#include <vector>

#include "action.h"

/*
Raises (step = 1) or lowers (step = -1) the land at x, z. The tiles around it become slopes, so that there are no
holes. A slope becomes flat first. "height" is the new one; it is only used before if there is no tile at all.

Water stays at its level: land that is raised out of it becomes dry, and land beside it that is lowered gets wet.
If there is land beside the water that is as low as its ground, then lowering it only lets the water in.
Straight roads can become slopes too; everything else only moves up or down as a whole.

Returns false, and changes nothing, if something is in the way. If that is because it would be deeper than the water
beside it, "tooDeep" is true.
*/
bool changeTerrain(CEditTrack &track, CDataManager &manager, int x, int z, int step, int &height, bool *tooDeep = nullptr);

/*
The height of the land, or of the water, at the corners of a tile, in meters. The corners are, seen from above with
the north (-z) at the top: 0 = left top, 1 = right top, 2 = right bottom, 3 = left bottom
*/
struct SLandHeights
{
	bool empty = true; //there is no tile
	float corners[4] = {0.0, 0.0, 0.0, 0.0};
};
//The tile at x, z has the number z + width * x
std::vector<SLandHeights> getLandHeights(CEditTrack &track, CDataManager &manager);

/*
What the player sees at a place: the number of the highest tile there that isn't only land, or of the land if there is
nothing else. At the height of the cursor if possible. -1: nothing at all
*/
int findTileAt(CEditTrack &track, CDataManager &manager, int x, int z, int height);

//Removes what findTileAt finds, with everything else at the same height. Land stays, or comes instead, so there are no
//holes. Returns false, and changes nothing, if there is only land.
bool clearPlace(CEditTrack &track, CDataManager &manager, int x, int z, int height);

class CClearAction : public CAction
{
public:
	CClearAction(int x, int z, int height) : m_X(x), m_Z(z), m_Height(height) {}
	bool doAction(CEditTrack *track) const override;
	CAction *copy() const override { return new CClearAction(*this); }

private:
	int m_X, m_Z, m_Height;
};

class CTerrainAction : public CAction
{
public:
	CTerrainAction(int x, int z, int height, int step) : m_X(x), m_Z(z), m_Height(height), m_Step(step) {}
	bool doAction(CEditTrack *track) const override;
	CAction *copy() const override { return new CTerrainAction(*this); }

private:
	int m_X, m_Z, m_Height, m_Step;
};

#endif
