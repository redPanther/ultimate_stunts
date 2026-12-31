/***************************************************************************
                          material.h  -  Friction coefficients etc.
                             -------------------
    begin                : ma jan 27 2003
    copyright            : (C) 2003 by CJP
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

#ifndef MATERIAL_H
#define MATERIAL_H

#include "dataobject.h"
#include "cstring.h"
#include "collisiondata.h"

/**
  *@author CJP
  */

class CMaterial : public CDataObject
{
public:
	CMaterial(CDataManager *manager);
	~CMaterial() override;

	bool load(const CString &filename, const CParamList &list) override;

	enum eSurface
	{
		eRoad,
		eDirt,
		eIce,
		eGrass
	};
	eSurface m_Surface;
	CCollisionData::eSurface m_ImpactSurface = CCollisionData::eStone; //the sound of a collision

	int m_Mul; //texture size multiplier
	float m_Mu; //static friction coefficient
	float m_Roll; //roll friction coefficient
	float m_Drag = 0.0; //how much it slows down every car: the braking in g at 150 km/h. More than that at higher speeds.
};

#endif
