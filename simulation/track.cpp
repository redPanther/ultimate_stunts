/***************************************************************************
                          track.cpp  -  A racing track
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

#include <cstdio>
#include <cmath>

#include "track.h"
#include "debug.h"
#include "datafile.h"
#include "world.h"

static const int MAX_SIZE = 1000, MAX_TILES = 2000000, MAX_HEIGHT = 1000;

CTrack::CTrack(CDataManager *manager) : CDataObject(manager, CDataObject::eTrack)
{
	m_L = m_W = m_H = 0;
}

CTrack::~CTrack()
{
	unload();
}

bool CTrack::load(const CString &filename, const CParamList &list)
{
	CDataObject::load(filename, list);

	//Open the track file
	CDataFile tfile(m_Filename);
	//printf("   The world is being loaded from %s\n\n", tfile.getName().c_str());

	CString line = tfile.readl();
	if(line != "TRACKFILE")
	{
		printf("   Track file \"%s\" does not contain a correct header\n", filename.c_str());
		return false;
	}

	m_L = tfile.readl().toInt();
	m_W = tfile.readl().toInt();
	m_H = tfile.readl().toInt();
	if(m_L < 1 || m_W < 1 || m_H < 1 || m_L > MAX_SIZE || m_W > MAX_SIZE || m_H > MAX_SIZE || m_L * m_W * m_H > MAX_TILES)
	{
		printf("Error: a track can't have the size %d x %d x %d\n", m_L, m_W, m_H);
		m_L = m_W = m_H = 0;
		return false;
	}

	//First: load materials/textures
	if(!findBeginTag(tfile)) //Find "BEGIN"
	{
		printf("Error: could not find the textures section in the track file\n");
		return false;
	}
	std::vector<int> textureIDs;
	while(true)
	{
		line = tfile.readl();
		if(line == "END") break;
		if(line == "\n")
		{
			printf("Error: the track file ends too early\n");
			return false;
		}

		CParamList plist;

		int pos = line.inStr(' ');
		if(pos > 0) //there is a space
		{
			plist = CParamList(line.mid(pos + 1));
			line = line.mid(0, pos);
		}

		int texID = m_DataManager->loadObject(line, plist, CDataObject::eMaterial);
		if(texID < 0)
		{
			printf("Failed to load texture %s\n", line.c_str());
			return false;
		}
		textureIDs.push_back(texID);
	}
	debugPrint("\n   Loaded %d materials\n\n", m_DataManager->getNumObjects(CDataObject::eMaterial));


	if(!findBeginTag(tfile)) //Find "BEGIN"
	{
		printf("Error: could not find the environment section in the track file\n");
		return false;
	}

	while(true)
	{
		CString line = tfile.readl();
		if(line == "END") break;
		if(line == "\n")
		{
			printf("Error: the track file ends too early\n");
			return false;
		}

		int ispos = line.inStr('=');
		if(ispos <= 0) continue;

		CString name = line.mid(0, ispos), value = line.mid(ispos + 1);
		name.Trim();
		value.Trim();

		if(name == "sky")
		{
			m_Environment.m_SkyFilename = value;
		}
		else if(name == "horizon")
		{
			m_Environment.m_HorizonFilename = value;
		}
		else if(name == "envmap")
		{
			m_Environment.m_EnvMapFilename = value;
		}

		else if(name == "lightdir")
		{
			m_Environment.m_LightDirection = value.toVector();
		}
		else if(name == "lightcol")
		{
			m_Environment.m_LightColor = value.toVector();
		}
		else if(name == "ambientcol")
		{
			m_Environment.m_AmbientColor = value.toVector();
		}

		else if(name == "skycol")
		{
			m_Environment.m_SkyColor = value.toVector();
		}
		else if(name == "horizonskycol")
		{
			m_Environment.m_HorizonSkyColor = value.toVector();
		}
		else if(name == "fogcol")
		{
			m_Environment.m_FogColor = value.toVector();
		}
		else if(name == "envcol")
		{
			m_Environment.m_EnvironmentColor = value.toVector();
		}
		else if(name == "season")
		{
			m_Environment.m_Winter = value == "winter";
		}
	}

	//Second: loading collision (and graphics) data
	if(!findBeginTag(tfile)) //Find "BEGIN"
	{
		printf("Error: could not find the tiles section in the track file\n");
		return false;
	}
	while(true)
	{
		line = tfile.readl();
		if(line == "END") break;
		if(line == "\n")
		{
			printf("Error: the track file ends too early\n");
			return false;
		}

		//printf("  line = \"%s\"\n", line.c_str());

		CString tile_flags, texture_indices;
		int pos = line.inStr(' ');
		if(pos > 0) //a space exists
		{
			if((unsigned int)pos < line.length() - 1)
			{
				texture_indices = line.mid(pos + 1, line.length() - pos - 1);
			}
			line = line.mid(0, pos);
		}
		pos = line.inStr(':');
		if(pos > 0) //a : exists
		{
			if((unsigned int)pos < line.length() - 1)
			{
				tile_flags = line.mid(pos + 1, line.length() - pos - 1);
			}
			line = line.mid(0, pos);
		}

		texture_indices = translateTextureIndices(texture_indices, textureIDs);

		CParamList plist;
		SParameter p;
		p.name = "subset";
		p.value = texture_indices;
		plist.push_back(p);
		p.name = "flags";
		p.value = tile_flags;
		plist.push_back(p);

		//The tiles refer to these numbers, so none may be missing
		if(m_DataManager->loadObject(line, plist, CDataObject::eTileModel) < 0)
		{
			printf("Error: could not load the tile %s\n", line.c_str());
			return false;
		}
	}
	debugPrint("\n   Loaded %d tile models\n\n", m_DataManager->getNumObjects(CDataObject::eTileModel));

	//Third: initialising track array
	const int numModels = m_DataManager->getNumObjects(CDataObject::eTileModel);
	if(numModels == 0)
	{
		printf("Error: the track has no tiles\n");
		return false;
	}
	m_Track.resize(m_L * m_W * m_H);
	for(int y = 0; y < m_H; y++)
	{
		if(!findBeginTag(tfile)) //Find "BEGIN"
		{
			printf("Error: could not find track layer %d section in the track file\n", y);
			return false;
		}

		for(int z = 0; z < m_W; z++)
		{
			line = tfile.readl();

			for(int x = 0; x < m_L; x++)
			{
				int n = y + m_H * (z + m_W * x);
				int tp = line.inStr('\t');
				line = line.mid(tp + 1, line.length());

				STile &t = m_Track[n];
				t.m_Model = line.toInt();
				line = line.mid(line.inStr('/') + 1, line.length());
				t.m_R = line.toInt();
				line = line.mid(line.inStr('/') + 1, line.length());
				t.m_Z = line.toInt();
				if(t.m_Model < 0 || t.m_Model >= numModels || t.m_R < 0 || t.m_R > 3 || t.m_Z < -MAX_HEIGHT || t.m_Z > MAX_HEIGHT)
				{
					printf("Error: wrong tile %d/%d/%d at %d,%d,%d\n", t.m_Model, t.m_R, t.m_Z, x, y, z);
					return false;
				}
			}
		}

		if(tfile.readl() != "END") printf(
			"   Error while reading track data: END expected\n"
			"   after track layer %d\n",
			y);
	}

	int s = m_Track.size();
	debugPrint("   Loaded track aray: total %d tiles\n", s);

	//Fourth: loading the possible routes
	if(!loadRoutes(tfile))
	{
		if(m_NeedsRoutes) return false;
		m_Routes.clear();
	}

	debugPrint("   Succesfully loaded the track\n");
	return true;
}

bool CTrack::loadRoutes(CDataFile &tfile)
{
	if(!findBeginTag(tfile)) //Find "BEGIN"
	{
		printf("Error: could not find the route section in the track file\n");
		return false;
	}

	while(true)
	{
		const CString line = tfile.readl();
		if(line == "END") break;
		if(line == "\n")
		{
			printf("Error: the track file ends too early\n");
			return false;
		}

		int pos = line.inStr(':');
		if(pos > 0 && !(line.inStr('#') >= 0 && pos > line.inStr('#')))
		{
			CVector p = line.mid(0, pos).toVector();

			bool isEnd = line.mid(pos + 1).toLower().inStr("end") >= 0;

			//Before the conversion, because a float can be too large for an int. NaN fails too
			if(!(p.x > -0.5 && p.y > -0.5 && p.z > -0.5 && p.x < m_L - 0.5 && p.y < m_W - 0.5 && p.z < m_H - 0.5))
			{
				printf("Error: a route leaves the track: %s\n", line.c_str());
				return false;
			}

			//New route tracker:
			CCheckpoint newPoint;
			newPoint.x = (int)roundf(p.x);
			newPoint.y = (int)roundf(p.z);
			newPoint.z = (int)roundf(p.y);

			STile &t = m_Track[newPoint.y + m_H * (newPoint.z + m_W * newPoint.x)];
			CDataObject *tmodel = m_DataManager->getObject(CDataObject::eTileModel, t.m_Model);

			newPoint.y = t.m_Z; //height translation
			//printf("%.f, %.f, %.f -> %d %d %d\n", p.x, p.y, p.z, newPoint.x,newPoint.y,newPoint.z);

			//Check whether it already exists
			int exroute = -1, extile = -1;
			for(unsigned int r = 0; r < m_Routes.size(); r++)
				for(int i = m_Routes[r].size() - 1; i >= 0; i--)
					if(m_Routes[r][i] == newPoint)
					{
						exroute = (int)r;
						extile = i;
						break;
					}

			if(isEnd)
			{
				if(m_Routes.empty())
				{
					printf("Error: a route without a start\n");
					return false;
				}
				bool isFinish = tmodel->getParamList().getValue("flags", "").inStr('f') >= 0;

				if(m_Routes.size() == 1) //End of basic route
				{
					if(!isFinish)
					{
						printf("Error: end of first route is not a finish tile\n");
						return false;
					}

					//printf("End of first route\n");
				}
				else
				{
					if(exroute < 0 && !isFinish)
					{
						printf("Error: end of new route is not on an existing route or a finish\n");
						return false;
					}

					//printf("End of new route\n");

					if(isFinish)
					{
						m_Routes.back().finishRoute = 0;
						m_Routes.back().finishTile = 0;
					}
					else
					{
						m_Routes.back().finishRoute = exroute;
						m_Routes.back().finishTile = extile;
					}
				}

				//Normal adding to the latest route
				m_Routes.back().push_back(newPoint);

				//add new route
				CRoute newr;
				newr.finishRoute = newr.finishTile = newr.startRoute = newr.startTile = 0;
				m_Routes.push_back(newr);
			}
			else
			{
				if(m_Routes.size() == 0) //start of first route
				{
					bool isStart = tmodel->getParamList().getValue("flags", "").inStr('s') >= 0;
					if(!isStart)
					{
						printf("Error: start of first route is not a start tile\n");
						return false;
					}

					//Add first route:
					//printf("Start of first route\n");
					CRoute first;
					first.finishRoute = first.finishTile = first.startRoute = first.startTile = 0;
					m_Routes.push_back(first);
				}

				if(m_Routes.back().size() == 0 && m_Routes.size() > 1) //start of a new route
				{
					if(exroute < 0)
					{
						printf("Error: start of new route is not on an existing route\n");
						return false;
					}

					//printf("Start of new route\n");
					m_Routes.back().startRoute = exroute;
					m_Routes.back().startTile = extile;
				}

				//Normal adding to the latest route
				m_Routes.back().push_back(newPoint);
			}
		}
	}

	//Remove last empty route
	if(m_Routes.size() > 0 && m_Routes.back().size() == 0)
	{
		m_Routes.resize(m_Routes.size() - 1);
	}

	return true;
}

void CTrack::unload()
{
	m_L = m_W = m_H = 0;
	m_Track.clear();
	m_Routes.clear();

	CDataObject::unload();
}

bool CTrack::findBeginTag(CDataFile &f)
{
	while(true)
	{
		CString line = f.readl();
		if(line == "BEGIN") return true;
		if(line == "\n") return false; //EOF
	}
}

CString CTrack::translateTextureIndices(const CString &original, const std::vector<int> &table)
{
	CString src = original;
	CString ret;

	while(!(src.empty()))
	{
		int IDold = 0;

		int pos = src.inStr(' ');
		if(pos < 0)
		{
			IDold = src.toInt();
			src = "";
		}
		else
		{
			IDold = src.mid(0, pos).toInt();
			src = src.mid(pos + 1);
		}

		if(IDold < 0 || IDold >= int(table.size())) IDold = 0; //a damaged file
		ret += CString(table.empty() ? 0 : table[IDold]) + " ";
	}

	//Remove last space
	ret.trimR();

	return ret;
}
