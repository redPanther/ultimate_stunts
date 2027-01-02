/***************************************************************************
                          material.cpp  -  Friction coefficients etc.
                             -------------------
    begin                : vr dec 3 2004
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

#include <algorithm>
#include <cmath>
#include <initializer_list>

#include "material.h"

CMaterial::CMaterial(CDataManager *manager) : CDataObject(manager, CDataObject::eMaterial)
{
	m_Surface = eRoad;
	m_Mul = 1;
	m_Mu = 1.0;
	m_Roll = 1.0;
}

CMaterial::~CMaterial()
{
}

bool CMaterial::load(const CString &filename, const CParamList &list)
{
	CDataObject::load(filename, list);

	m_Mul = m_ParamList.getValue("scale", "1").toInt();
	m_Mu = m_ParamList.getValue("mu", "1.0").toFloat();
	m_Roll = m_ParamList.getValue("roll", "1.0").toFloat();

	//The rolling resistance of the tiles tells what they are made of
	m_Surface = eRoad;
	if(m_Roll > 10.5) m_Surface = eGrass;
	else if(m_Roll > 4.5) m_Surface = eDirt;
	else if(m_Roll < 0.6 && m_Mu < 0.75) m_Surface = eIce;

	//Beside the road, everything slows down, so there is no way to win time there. Dirt roads are a part of the track.
	CString value = m_ParamList.getValue("drag", "");
	const float drag = value != "" ? value.toFloat() : (m_Surface == eGrass ? 0.03f * m_Roll : 0.0f);
	m_Drag = std::isfinite(drag) ? std::clamp(drag, 0.0f, 5.0f) : 0.0f;

	//The names of the pictures tell what else can be hit
	CString name = filename;
	name.toLower();
	auto has = [&name](std::initializer_list<const char *> words)
	{ return std::any_of(words.begin(), words.end(), [&name](const char *w) { return name.inStr(w) >= 0; }); };
	m_ImpactSurface = CCollisionData::eStone;
	if(has({"wood", "pine", "tree", "door", "fence", "plank"})) m_ImpactSurface = CCollisionData::eWood;
	else if(has({"metal", "steel", "iron", "glass", "net", "startfinish", "sign"})) m_ImpactSurface = CCollisionData::eMetal;
	else if(has({"grass", "sand", "dirt", "earth", "snow", "tulips"}) || m_Surface == eGrass || m_Surface == eDirt) m_ImpactSurface = CCollisionData::eSoft;

	return true;
}
