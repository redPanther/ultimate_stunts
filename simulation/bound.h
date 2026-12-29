/***************************************************************************
                          bound.h  -  Plane-based collision model
                             -------------------
    begin                : vr jan 24 2003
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

#ifndef BOUND_H
#define BOUND_H

#include <vector>

#include "collisionmodel.h"

/**
  *@author CJP
  */

class CBound : public CCollisionModel
{
public:
	CBound(CDataManager *manager);
	~CBound() override;

	bool load(const CString &filename, const CParamList &list) override;

	std::vector<CVector> m_Points;

	//More detailed description for wheels
	float m_CylinderRadius = 0.0;
};

#endif
