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
