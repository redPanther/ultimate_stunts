/***************************************************************************
                          collisiondetector.h  -  Detects collisions and resting contacts
                             -------------------
    begin                : ma mrt 22 2004
    copyright            : (C) 2004 by CJP
    email                : cornware-cjp@users.sourceforge.net
 ***************************************************************************/

/***************************************************************************
 *                                                                         *
 *   This program is free software; you can redistribute it and/or modify  *
 *   it under the terms of the GNU General Public License as published by  *
 *   the Free Software Foundation; either version 2 of the License, or     *
 *   (at your option) any later version.                                   *
 *                                                                         *
 ***************************************************************************/

#ifndef COLLISIONDETECTOR_H
#define COLLISIONDETECTOR_H

//Time (s) until a car in the water is full. Less than the time that a race goes on after an accident
#define WATER_FILL_TIME 2.7

#include <vector> //STL vector template

#include "material.h"
#include "vector.h"
#include "collisionmodel.h"
#include "collisionface.h"
#include "collisiondata.h"
#include "bound.h"
#include "movingobject.h"
/**
  *@author CJP
  */

class CCollisionDetector
{
public:
	CCollisionDetector();
	~CCollisionDetector();
	void reset();

	std::vector<CCollisionData> getCollisions(const CMovingObject *obj);

	//Distance to the first tile in this direction (a unit vector), up to 100 m. Negative = nothing found.
	float getLineDistance(const CVector &pos, const CVector &dir);

	//Height of the highest surface at a place: what is below it, doesn't get wet. Very low if there is nothing
	float getRoofHeight(float x, float z);

	//How deep a place is below the surface of the water, without its waves. Negative: not in the water
	float getWaterDepth(const CVector &pos);

	const CCollisionFace *getGroundFace(const CVector &pos);

	float getLineCollision(const CVector &pos, const CVector &dir);

protected:
	CVector m_TrackMin, m_TrackMax;
	bool m_FirstUpdate;

	//Object <-> object collisions
	CCollisionData ObjObjTest(const CBody &body1, const CBody &body2, CVector vdiff, CVector vmean);

	//Object <-> tile collisions
	std::vector<CCollisionData> ObjTileTest(const CMovingObject *theObj, int xtile, int ztile, int htile);
	void tileRotate(CVector &v, int rot);

	//Object <-> track bound collisions
	void calculateTrackBounds();
	std::vector<CCollisionData> ObjTrackBoundTest(const CBody &body, CVector vdiff);

	//Ground face tests
	const CCollisionFace *getTileGround(int xtile, int ztile, int htile, const CVector &pos, float &dmax);
	CCollisionFace m_LastGroundFace;

	//Line tile test
	float LineTileTest(const CVector &pos, const CVector &dir, int xtile, int ztile, int htile, bool bothSides = false);


	//Generic tests

	//return true if there could be a collision
	bool sphereTest(const CVector &p1, const CCollisionModel *b1, const CVector &p2, const CCollisionModel *b2);

	/*
	Test whether bodies 1 and 2 are separated in direction dir
	Positive returned distance = no collision
	Negative = penetration depth
	*/
	float dirTest(
		const CVector &p1, const CMatrix &o1, const CBound *b1,
		const CVector &p2, const CMatrix &o2, const CBound *b2,
		const CVector &dir);
};

#endif
