/***************************************************************************
                          track.h  -  A racing track
                             -------------------
    begin                : di dec 7 2004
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

#ifndef TRACK_H
#define TRACK_H

#include <vector> //STL vector template
namespace std
{
}
using namespace std;

#include "dataobject.h"
#include "datafile.h"
#include "vector.h"

/**
  *@author CJP
  */

struct STile
{
	int m_Model;
	int m_Z, m_R; //height, orientation. 0 <= m_R <= 3
};

class CTrack : public CDataObject
{
public:
	CTrack(CDataManager *manager);
	~CTrack() override;

	bool load(const CString &filename, const CParamList &list) override;
	void unload() override;

	vector<STile> m_Track; //refer to tile model elements in the manager object
	int m_L, m_W, m_H;

	//New rule data format:
	class CCheckpoint
	{
	public:
		int x, y, z;

		inline bool operator==(const CCheckpoint &val) const
		{ return x == val.x && y == val.y && z == val.z; }

		inline bool operator!=(const CCheckpoint &val) const
		{ return x != val.x || y != val.y || z != val.z; }
	};
	class CRoute : public vector<CCheckpoint>
	{
	public:
		//Point on "parent route" where this route starts (0 for primary route):
		unsigned int startRoute = 0, startTile = 0;

		//Point on "parent route" where this route ends (0 for primary route):
		unsigned int finishRoute = 0, finishTile = 0;
	};
	vector<CRoute> m_Routes;

	//Environment
	struct SEnv
	{
		CString m_SkyFilename;
		CString m_HorizonFilename;
		CString m_EnvMapFilename;

		CVector m_LightDirection;
		CVector m_LightColor;
		CVector m_AmbientColor;

		CVector m_SkyColor;
		CVector m_HorizonSkyColor;
		CVector m_FogColor;
		CVector m_EnvironmentColor;

		bool m_Winter = false; //see season.h

		//Not in the track file, see conditions.h
		bool m_Night = false;
		float m_CloudCover = 0.0; //0.0 = some clouds, 1.0 = overcast
		float m_FogDistance = 1.0; //factor for the viewing distance
	} m_Environment;

	//Translates indices according to a lookup table
	static CString translateTextureIndices(const CString &original, const vector<int> &table);

private:
	bool findBeginTag(CDataFile &f);
};

#endif
