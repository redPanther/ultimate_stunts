/***************************************************************************
                          menuroad.cpp  -  The road of the main menu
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

#include <cmath>

#include "menuroad.h"
#include "car.h"
#include "graphicworld.h"
#include "usgl.h"
#include "usmacros.h"
#include "world.h"

//CGraphicWorld loads every model only once, so the same tile must not be there with two numbers
static int loadTile(const char *name)
{
	const int id = theWorld->loadObject(name, CParamList(), CDataObject::eTileModel);
	if(id < 0) return -1;
	const CTileModel *tile = theWorld->getTileModel(id);
	for(int i = 0; i < id; i++)
	{
		const CTileModel *other = theWorld->getTileModel(i);
		if(other->getGLBFilename() != tile->getGLBFilename() || other->getSubset() != tile->getSubset() ||
			other->getParamList().getValue("flags", "") != tile->getParamList().getValue("flags", "")) continue;
		theWorld->unloadObject(CDataObject::eTileModel, id);
		return i;
	}
	return id;
}

void CMenuRoad::loadTiles()
{
	clear();
	m_Ground = loadTile("tiles/horiz.conf");
	m_Straight = loadTile("tiles/roadhoriz.conf");
	m_CornerIn = loadTile("tiles/corner2x2_inright.conf");
	m_CornerMiddle = loadTile("tiles/corner2x2_mid.conf");
	m_CornerOut = loadTile("tiles/corner2x2_inleft.conf");
}

void CMenuRoad::clear()
{
	m_Pieces.clear();
	m_Ground = m_Straight = m_CornerIn = m_CornerMiddle = m_CornerOut = -1;
}

void CMenuRoad::place(const CCar &car, int radius)
{
	m_Pieces.clear();
	if(m_Ground < 0 || m_Straight < 0 || m_CornerIn < 0 || m_CornerMiddle < 0 || m_CornerOut < 0) return; //then the track is shown

	const CCollisionFace *ground = theWorld->m_Detector.getGroundFace(car.m_Position);
	if(ground == nullptr || ground->nor.y < 0.9) return;
	const CVector &p = car.m_Position;
	m_Height = (ground->d - ground->nor.x * p.x - ground->nor.z * p.z) / ground->nor.y;

	const CVector direction = car.m_OrientationMatrix * CVector(0, 0, -1);
	int rotation;
	if(std::fabs(direction.x) > std::fabs(direction.z)) rotation = direction.x > 0.0 ? 1 : 3;
	else rotation = direction.z > 0.0 ? 0 : 2;
	const CVector forward[] = {CVector(0, 0, 1), CVector(1, 0, 0), CVector(0, 0, -1), CVector(-1, 0, 0)};
	const CVector ahead = forward[rotation], right = ahead.crossProduct(CVector(0, 1, 0));
	const CVector start(TILESIZE * roundf(p.x / TILESIZE), m_Height, TILESIZE * roundf(p.z / TILESIZE));

	//In tiles, as seen from the start
	for(int z = -1; z <= radius; z++)
		for(int x = -radius; x <= radius; x++)
		{
			int model = m_Ground, r = rotation;
			if(x == 0 && z <= 0) model = m_Straight;
			if(x == 0 && z == 1) model = m_CornerIn;
			if(x == 0 && z == 2)
			{
				model = m_CornerMiddle;
				r = rotation + 1;
			}
			if(x == 1 && z == 2)
			{
				model = m_CornerOut;
				r = rotation + 1;
			}
			if(x > 1 && z == 2)
			{
				model = m_Straight;
				r = rotation + 1;
			}
			m_Pieces.push_back({model, start + (TILESIZE * x) * right + (TILESIZE * z) * ahead, r % 4});
		}
}

void CMenuRoad::draw(CGraphicWorld &world, const SGraphicSettings &settings, CReflection *reflection, const CVector &center, float range, int lod) const
{
	for(const SPiece &p : m_Pieces)
	{
		CVector d = p.position - center;
		d.y = 0.0;
		const float distance = d.abs();
		if(distance > range) continue;

		glPushMatrix();
		glTranslatef(p.position.x, p.position.y, p.position.z);
		glRotatef(90 * p.rotation, 0, 1, 0);
		const int tiles = int(distance / TILESIZE + 0.5);
		const int detail = lod > 0 ? lod : (tiles > 7 ? 4 : (tiles > 3 ? 3 : (tiles > 1 ? 2 : 1))); //like CGameRenderer::viewPillar
		world.getTile(p.model)->draw(&settings, distance < settings.m_ReflectionDist ? reflection : nullptr, detail, theWorld->m_LastTime);
		glPopMatrix();
	}
}
