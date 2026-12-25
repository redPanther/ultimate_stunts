/***************************************************************************
                          soundworld.h  -  All the sound data
                             -------------------
    begin                : ma aug 11 2003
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

#ifndef SOUNDWORLD_H
#define SOUNDWORLD_H

#include <vector>
namespace std
{
}
using namespace std;

#include "sndsample.h"
#include "soundobj.h"
#include "world.h"
#include "datamanager.h"

/**
  *@author CJP
  */

class CSoundWorld : public CDataManager
{
public:
	CSoundWorld();
	~CSoundWorld() override;

	bool loadObjects();
	void unloadObjects();

	vector<CSoundObj *> m_Channels;

	bool m_Retro = false; //sounds like in 1990
	CSndSample *m_Impacts[4] = {}; //for every CCollisionData::eSurface

protected:
	CDataObject *createObject(const CString &filename, const CParamList &plist, CDataObject::eDataType type) override;
};

#endif
