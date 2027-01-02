/***************************************************************************
                          edittrack.cpp  -  An editable track
                             -------------------
    begin                : ma mei 23 2005
    copyright            : (C) 2005 by CJP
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
#include <map>
#include <utility>
#include "edittrack.h"
#include "debug.h"
#include "datafile.h"

#include "trkfile.h"
#include "lconfig.h"

CEditTrack::CEditTrack(CDataManager *manager) : CTrack(manager)
{
	m_NeedsRoutes = false; //an unfinished track can be saved, so it has to be possible to go on with it
}

CEditTrack::~CEditTrack()
{
}

bool CEditTrack::tileIsUsed(int ID) const
{
	for(int i = 0; i < m_L * m_W * m_H; i++)
	{
		const STile &t = m_Track[i];
		if(t.m_Model == ID) return true;
	}

	return false;
}

bool CEditTrack::hasFinish() const
{
	return !m_Routes.empty() && endsAtFinish(m_Routes[0]);
}

bool CEditTrack::endsAtFinish(const CRoute &route) const
{
	if(route.size() < 2) return false;
	const CCheckpoint &end = route.back();
	for(int i = 0; i < m_H; i++)
	{
		const STile &t = m_Track[i + m_H * (end.z + m_W * end.x)];
		const CDataObject *model = m_DataManager->getObject(CDataObject::eTileModel, t.m_Model);
		if(t.m_Z == end.y && model->getParamList().getValue("flags", "").inStr('f') >= 0) return true;
	}
	return false;
}

/*
At a split, the main route goes on straight. If that way only leads back to the road, but another
route gets to the finish, then the main route has to follow that one.
*/
void CEditTrack::findMainRoute()
{
	if(m_Routes.empty() || hasFinish()) return;
	auto findTile = [](const CRoute &route, const CCheckpoint &tile) -> int
	{
		for(unsigned int i = 0; i < route.size(); i++)
			if(route[i] == tile) return i;
		return -1;
	};

	unsigned int last = 1;
	while(last < m_Routes.size() && !endsAtFinish(m_Routes[last])) last++;
	if(last >= m_Routes.size()) return;

	//Back to the start: every route begins on an earlier one
	std::vector<CRoute> others;
	std::vector<bool> used(m_Routes.size(), false);
	used[last] = true;
	CRoute main = m_Routes[last];
	while(!used[0])
	{
		unsigned int parent = 0;
		int split = -1;
		for(; parent < last && split < 0; parent++) split = findTile(m_Routes[parent], main[0]);
		if(split < 0) return;
		last = parent - 1;
		used[last] = true;
		const CRoute &route = m_Routes[last];
		CRoute rest = route;
		rest.erase(rest.begin(), rest.begin() + split);
		if(rest.size() > 1) others.push_back(rest);
		main.insert(main.begin(), route.begin(), route.begin() + split);
	}
	for(unsigned int i = 0; i < m_Routes.size(); i++)
		if(!used[i] && m_Routes[i].size() > 1) others.push_back(m_Routes[i]);

	//Every other route must begin and end on one that comes before it in the file
	m_Routes.assign(1, main);
	auto exists = [&](const CCheckpoint &tile)
	{ return std::any_of(m_Routes.begin(), m_Routes.end(), [&](const CRoute &r)
		  { return findTile(r, tile) >= 0; }); };
	for(bool found = true; found;)
	{
		found = false;
		for(unsigned int i = 0; i < others.size() && !found; i++)
			if(exists(others[i][0]) && exists(others[i].back()))
			{
				m_Routes.push_back(others[i]);
				others.erase(others.begin() + i);
				found = true;
			}
	}
}

void CEditTrack::deleteUnusedTiles()
{
	debugPrint("Removing unused tiles\n");

	unsigned int numTiles = m_DataManager->getNumObjects(CDataObject::eTileModel);
	if(numTiles <= 1) return;

	//Find out which tiles are used
	std::vector<bool> isUsed(numTiles, false);
	for(int i = 0; i < m_L * m_W * m_H; i++)
	{
		STile &t = m_Track[i];
		isUsed[t.m_Model] = true;
	}

	//Don't delete tile 0 (the empty tile)
	isUsed[0] = true;

	//Delete all these tiles, from high to low to preserve later IDs in this loop
	for(int i = numTiles - 1; i >= 1; i--)
	{
		if(!isUsed[i])
			m_DataManager->unloadObject(CDataObject::eTileModel, i);
	}

	//Now make the ID translation table
	int decrease = 0;
	std::vector<int> newID(numTiles, 0);
	for(unsigned int i = 0; i < numTiles; i++)
	{
		if(!isUsed[i]) decrease++;
		newID[i] = i - decrease;
	}

	//And translate tile IDs
	for(int i = 0; i < m_L * m_W * m_H; i++)
	{
		STile &t = m_Track[i];
		t.m_Model = newID[t.m_Model];
	}
}

void CEditTrack::setHeight(unsigned int newHeight)
{
	if(newHeight == (unsigned int)m_H) return;

	std::vector<STile> oldTrack = m_Track;
	unsigned int oldHeight = (unsigned int)m_H;

	unsigned int lowestHeight = oldHeight < newHeight ? oldHeight : newHeight;

	m_H = newHeight;
	m_Track.resize(m_L * m_W * m_H);

	//Initialize empty
	STile emptyTile;
	emptyTile.m_Model = emptyTile.m_Z = emptyTile.m_R = 0;
	for(int i = 0; i < m_W * m_L * m_H; i++)
		m_Track[i] = emptyTile;

	//Copy from old track
	for(int i = 0; i < m_W * m_L; i++)
	{
		unsigned int readOffset = oldHeight * i;
		unsigned int writeOffset = newHeight * i;

		for(unsigned int j = 0; j < lowestHeight; j++)
			m_Track[writeOffset + j] = oldTrack[readOffset + j];
	}
}

void CEditTrack::minimizeHeight()
{
	sortPillars(); //make sure all pillars are defragmented

	unsigned int minHeight = 1; //keep at least 1 layer

	for(int i = 0; i < m_W * m_L; i++)
	{
		unsigned int pillarOffset = m_H * i;
		for(int j = minHeight; j < m_H; j++)
			if(m_Track[pillarOffset + j].m_Model == 0)
			{
				break;
			}
			else
			{
				minHeight = j + 1;
			}

		if(minHeight == (unsigned int)m_H)
			return;
	}

	debugPrint("Setting height from %d to %d\n", m_H, minHeight);
	setHeight(minHeight);
}

bool CEditTrack::save(const CString &filename) const
{
	//The track editor knows all tiles, but the file only gets those that are used, and the empty one
	const std::vector<CDataObject *> allTiles = m_DataManager->getObjectArray(CDataObject::eTileModel);
	std::vector<CDataObject *> tiles;
	std::vector<int> newID(allTiles.size(), 0);
	for(unsigned int i = 0; i < allTiles.size(); i++)
	{
		if(i > 0 && !tileIsUsed(i)) continue;
		newID[i] = tiles.size();
		tiles.push_back(allTiles[i]);
	}

	//Open the track file
	CDataFile tfile;
	if(!tfile.open(filename, true)) return false; //error on opening the file

	tfile.writel("TRACKFILE");
	tfile.writel(m_L);
	tfile.writel(m_W);
	tfile.writel(m_H);

	tfile.writel("");
	tfile.writel("#properties:");
	tfile.writel("#  length");
	tfile.writel("#  width");
	tfile.writel("#  height");
	tfile.writel("");
	tfile.writel("#This track file is created by the Ultimate Stunts track editor");
	tfile.writel("");

	//Write the materials section
	tfile.writel("BEGIN");
	if(needsTextureSection(tiles))
	{
		std::vector<CDataObject *> materials = m_DataManager->getObjectArray(CDataObject::eMaterial);
		for(unsigned int i = 0; i < materials.size(); i++)
		{
			const CDataObject *o = materials[i];
			CString filename = o->getFilename();
			const CParamList &params = o->getParamList();

			CString line = filename;
			for(unsigned int j = 0; j < params.size(); j++)
			{
				line += " " + params[j].name + "=" + params[j].value;
			}

			tfile.writel(line);
		}
	}
	tfile.writel("END");
	tfile.writel("");

	//Write the environment section
	tfile.writel("BEGIN");
	tfile.writel(CString("sky = ") + m_Environment.m_SkyFilename);
	tfile.writel(CString("horizon = ") + m_Environment.m_HorizonFilename);
	tfile.writel(CString("envmap = ") + m_Environment.m_EnvMapFilename);
	tfile.writel(CString("lightdir = ") + m_Environment.m_LightDirection);
	tfile.writel(CString("lightcol = ") + m_Environment.m_LightColor);
	tfile.writel(CString("ambientcol = ") + m_Environment.m_AmbientColor);
	tfile.writel(CString("skycol = ") + m_Environment.m_SkyColor);
	tfile.writel(CString("horizonskycol = ") + m_Environment.m_HorizonSkyColor);
	tfile.writel(CString("fogcol = ") + m_Environment.m_FogColor);
	tfile.writel(CString("envcol = ") + m_Environment.m_EnvironmentColor);
	if(m_Environment.m_Winter) tfile.writel("season = winter");
	tfile.writel("END");
	tfile.writel("");

	//Write the tiles section
	tfile.writel("BEGIN");
	for(unsigned int i = 0; i < tiles.size(); i++)
	{
		const CDataObject *o = tiles[i];
		CString filename = o->getFilename();
		const CParamList &params = o->getParamList();
		CString subset = params.getValue("subset", "");
		CString flags = params.getValue("flags", "");

		CString line = filename;
		if(flags != "")
			line += ":" + flags;

		if(subset != "")
			line += " " + subset;

		tfile.writel(line);
	}
	tfile.writel("END");
	tfile.writel("");

	tfile.writel("#tile_id/rotation/heigth");
	tfile.writel("");


	//Write the track sections
	for(int y = 0; y < m_H; y++)
	{
		tfile.writel("BEGIN");

		for(int z = 0; z < m_W; z++)
		{
			CString line;

			for(int x = 0; x < m_L; x++)
			{
				int n = y + m_H * (z + m_W * x);
				const STile &t = m_Track[n];
				line += CString("\t") + newID[t.m_Model] + "/" + t.m_R + "/" + t.m_Z;
			}

			tfile.writel(line);
		}

		tfile.writel("END");
		tfile.writel("");
	}


	//Write route section
	tfile.writel("BEGIN");

	for(unsigned int r = 0; r < m_Routes.size(); r++)
	{
		tfile.writel("");
		tfile.writel(CString("#Route ") + r);
		for(unsigned int i = 0; i < m_Routes[r].size(); i++)
		{
			CCheckpoint cp = m_Routes[r][i];
			bool isLast = (i == m_Routes[r].size() - 1);

			for(int h = 0; h < m_H; h++)
			{
				const STile &t = m_Track[h + m_H * (cp.z + m_W * cp.x)];
				if(t.m_Z == cp.y)
				{
					cp.y = h;
					break;
				}
			}

			CString line = CString(cp.x) + "," + cp.z + "," + cp.y + ":";

			if(isLast)
				line += " end";

			tfile.writel(line);
		}
	}

	tfile.writel("END");
	tfile.writel("");

	return true;
}

bool CEditTrack::needsTextureSection(const std::vector<CDataObject *> &tiles)
{
	for(unsigned int i = 0; i < tiles.size(); i++)
	{
		//If the tile doesn't have a known conf file:
		if(tiles[i]->getFilename().right(5) != ".conf") return true;
	}

	//All files have a conf file containing the texture info:
	return false;
}

void CEditTrack::sortPillars()
{
	debugPrint("Sorting pillars in track\n");

	for(int z = 0; z < m_W; z++)
		for(int x = 0; x < m_L; x++)
			sortPillar(x, z);
}

void CEditTrack::sortPillar(unsigned int x, unsigned int z)
{
	unsigned int offset = m_H * (m_W * x + z);

	//printf("Sorting pillar %d, %d:\n", x, z);

	//First thing to do: remove all empty tiles below non-empty tiles.
	//You can see this as a kind of a de-fragmentation sweep
	{
		int writePos = 0;

		for(int readPos = 0; readPos < m_H; readPos++)
		{
			if(m_Track[offset + readPos].m_Model == 0)
			{
				//printf("    Skipping %d\n", readPos);
				continue;
			}

			//printf("    Moving %d -> %d\n", readPos, writePos);
			m_Track[offset + writePos] = m_Track[offset + readPos];
			writePos++;
		}

		if(writePos < m_H)
			for(; writePos < m_H; writePos++)
			{
				//printf("    Clearing %d\n", writePos);
				m_Track[offset + writePos].m_Model = 0;
				m_Track[offset + writePos].m_Z = m_Track[offset + m_H - 1].m_Z;
			}
	}

	//TODO: sort non-empty tiles
}

bool CEditTrack::import(const CString &filename)
{
	//Load all the data from the file
	CTRKFile trk;
	return trk.load(filename) && import(trk);
}

bool CEditTrack::import(const CTRKFile &trk)
{
	CLConfig conf(CDataFile("misc/trackedit.conf").useExtern());
	CString templatefile = conf.getValue("trkimport", "templatefile");

	if(templatefile == "")
	{
		printf("misc/trackedit.conf does not contain a trkimport/templatefile value\n");
		return false;
	}
	if(!dataFileExists(templatefile, true))
	{
		printf("Couldn\'t find template file \"%s\"\n", templatefile.c_str());
		return false;
	}

	//Reset the state of the track
	m_DataManager->unloadAll(CDataObject::eTileModel);
	m_DataManager->unloadAll(CDataObject::eMaterial);

	//Load the template track
	load(templatefile, CParamList());

	m_Environment.m_Winter = trk.m_Winter;

	//Skybox handling
	switch(trk.m_Skybox)
	{
		case 0: //desert
			m_Environment.m_HorizonFilename = conf.getValue("trkimport", "background_desert");
			break;
		case 1: //tropical
			m_Environment.m_HorizonFilename = conf.getValue("trkimport", "background_tropical");
			break;
		case 2: //alpine
			m_Environment.m_HorizonFilename = conf.getValue("trkimport", "background_alpine");
			break;
		case 3: //city
			m_Environment.m_HorizonFilename = conf.getValue("trkimport", "background_city");
			break;
		case 4: //country
			m_Environment.m_HorizonFilename = conf.getValue("trkimport", "background_country");
			break;
	}

	//Load tile data
	const std::vector<STile> empty = m_Track;
	for(unsigned int y = 0; y < 30; y++)
		for(unsigned int x = 0; x < 30; x++)
		{
			CTRKFile::STile tile = trk.m_Track[x][y];
			unsigned int offset = m_H * (x + m_W * y);

			CString confitem;

			//Terrain handling
			switch(tile.terrain)
			{
				//Terrain where things like bridges can be placed on top:
				case 0x0:
				case 0x6:
					//flat land: do nothing
					break;


				//Terrain where ony some items can be placed:
				case 0x7:
					placeItem(offset, conf.getValue("trkimport", "terrain_07"));
					if(tile.item != 0)
					{
						confitem = CString("terrain_07_") + hexStr(tile.item);
						placeItem(offset, conf.getValue("trkimport", confitem));
					}
					break;
				case 0x8:
					placeItem(offset, conf.getValue("trkimport", "terrain_08"));
					if(tile.item != 0)
					{
						confitem = CString("terrain_08_") + hexStr(tile.item);
						placeItem(offset, conf.getValue("trkimport", confitem));
					}
					break;
				case 0x9:
					placeItem(offset, conf.getValue("trkimport", "terrain_09"));
					if(tile.item != 0)
					{
						confitem = CString("terrain_09_") + hexStr(tile.item);
						placeItem(offset, conf.getValue("trkimport", confitem));
					}
					break;
				case 0xa:
					placeItem(offset, conf.getValue("trkimport", "terrain_0a"));
					if(tile.item != 0)
					{
						confitem = CString("terrain_0a_") + hexStr(tile.item);
						placeItem(offset, conf.getValue("trkimport", confitem));
					}
					break;


				default:
					//A large item that began at an earlier tile can already be here: it replaces the water, like a small one
					if(m_Track[offset].m_Model != empty[offset].m_Model) break;
					confitem = CString("terrain_") + hexStr(tile.terrain);
					placeItem(offset, conf.getValue("trkimport", confitem));
					break;
			}

			//No simple addition of items here:
			if(tile.terrain >= 0x7)
				continue;

			//Tile handling
			confitem = CString("tile_") + hexStr(tile.item);
			confitem = conf.getValue("trkimport", confitem);
			if(confitem == "")
			{
				if(tile.item != 0x0 && tile.item != 0xfd && tile.item != 0xfe && tile.item != 0xff)
					printf("Stunts track import warning: item type %x not recognised\n", tile.item);
			}
			else
			{
				placeItem(offset, confitem);
			}

			//Increase height for high terrain
			if(tile.terrain == 0x6)
				for(int i = 0; i < m_H; i++)
					m_Track[offset + i].m_Z++;
		}

	makeCauseways(trk);
	makeShores();

	//delete all existing routes
	m_Routes.clear();

	//Follow all the routes in the trk file
	//First find the start tile and its orientation
	for(unsigned int x = 0; x < 30; x++)
		for(unsigned int z = 0; z < 30; z++)
			for(unsigned int y = 0; y < (unsigned int)m_H; y++)
			{
				STile &t = m_Track[y + m_H * (z + m_W * x)];
				CDataObject *tmodel = m_DataManager->getObject(CDataObject::eTileModel, t.m_Model);
				if(tmodel->getParamList().getValue("flags", "").inStr('s') >= 0)
				{
					//Found it: now follow the routes
					CTrack::CCheckpoint start;
					start.x = x;
					start.y = t.m_Z;
					start.z = z;

					m_Routes.push_back(CTrack::CRoute());
					followTRKRoutes(trk, start, t.m_R);

					break;
				}
			}

	findMainRoute();
	return true;
}

/*
In the original, a road in a lake has water directly beside it. So it gets a narrow causeway here, and not a tile full of
land: one tile for the ground, and the road without its grass on top of it. Every end must be completely at the land, or
completely in the water. Corners and wide roads stay on land.
*/
void CEditTrack::makeCauseways(const CTRKFile &trk)
{
	std::map<CString, int> numbers;
	for(unsigned int i = 0; i < m_DataManager->getNumObjects(CDataObject::eTileModel); i++)
		numbers[m_DataManager->getObject(CDataObject::eTileModel, i)->getFilename()] = i;
	const auto middle = numbers.find("tiles/watercauseway.conf"), end = numbers.find("tiles/watercausewayend.conf");
	const auto water = numbers.find("tiles/water1.conf"), edge = numbers.find("tiles/wateredge1.conf");
	if(middle == numbers.end() || end == numbers.end() || water == numbers.end() || edge == numbers.end()) return;

	//The model of the road for a causeway, or -1
	std::vector<int> roads(m_W * m_L, -1);
	for(int x = 0; x < m_L; x++)
		for(int z = 0; z < m_W; z++)
		{
			const STile *tiles = &m_Track[m_H * (z + m_W * x)];
			if(trk.m_Track[z][x].terrain != 0x1 || tiles[0].m_Z != 0) continue;
			const CString file = m_DataManager->getObject(CDataObject::eTileModel, tiles[0].m_Model)->getFilename();
			const auto road = numbers.find(file.mid(0, file.length() - 5) + "-causeway.conf");
			if(road != numbers.end()) roads[z + m_W * x] = road->second;
		}

	//The corners of a tile are numbered as in makeShores()
	auto getPoint = [this](int x, int z, int corner)
	{ return (corner == 2 || corner == 3 ? z + 1 : z) + (m_W + 1) * (corner == 1 || corner == 2 ? x + 1 : x); };
	std::vector<int> ends(roads.size(), 0); //how many ends are at the land
	std::vector<int> rotations(roads.size(), 0);
	while(true)
	{
		std::vector<bool> isHigh((m_L + 1) * (m_W + 1), false);
		for(int x = 0; x < m_L; x++)
			for(int z = 0; z < m_W; z++)
			{
				const STile &tile = m_Track[m_H * (z + m_W * x)];
				if(roads[z + m_W * x] >= 0) continue;
				for(int corner = 0; corner < 4; corner++)
				{
					const bool deep = tile.m_Z < 0 && (int(tile.m_Model) == water->second || (int(tile.m_Model) == edge->second && ((corner + tile.m_R) & 3) == 0));
					if(!deep) isHigh[getPoint(x, z, corner)] = true;
				}
			}

		//Where an end has one corner at the land, two causeways meet. Only the worse one of them becomes land, because
		//this can be enough for the other one.
		int worst = -1, most = 0;
		for(int x = 0; x < m_L; x++)
			for(int z = 0; z < m_W; z++)
			{
				const int index = z + m_W * x;
				if(roads[index] < 0) continue;
				const int r = m_Track[m_H * index].m_R;
				bool high[4];
				for(int i = 0; i < 4; i++) high[i] = isHigh[getPoint(x, z, (i - r) & 3)];
				const int uneven = (high[0] != high[1] ? 1 : 0) + (high[2] != high[3] ? 1 : 0);
				if(uneven > most)
				{
					worst = index;
					most = uneven;
				}
				ends[index] = (high[0] ? 1 : 0) + (high[2] ? 1 : 0);
				rotations[index] = high[2] ? (r + 2) & 3 : r;
			}
		if(worst < 0) break;
		roads[worst] = -1;
	}

	for(unsigned int i = 0; i < roads.size(); i++)
	{
		if(roads[i] < 0 || ends[i] == 2) continue; //with land at both ends, it is land
		if(m_Track[m_H * i + m_H - 1].m_Model != 0) setHeight(m_H + 1);
		STile *tiles = &m_Track[m_H * i];
		for(int h = m_H - 1; h > 0; h--) tiles[h] = tiles[h - 1];
		tiles[1].m_Model = roads[i];
		tiles[0].m_Model = ends[i] > 0 ? end->second : middle->second;
		tiles[0].m_R = rotations[i];
		tiles[0].m_Z = -1;
	}
}

/*
In the original, the water is as high as the land, and only the corners of a lake have a shore. Here it is lower, so
there would be a gap at all straight sides, and cars would fall under the land. So the water gets shores there.

The corners of a tile and its sides have the numbers 0 = left top (side: top), and then clockwise, with the north (-z) at
the top. In the models, a rotation moves the place n to the place n - rotation.
*/
void CEditTrack::makeShores()
{
	std::map<CString, int> numbers;
	for(unsigned int i = 0; i < m_DataManager->getNumObjects(CDataObject::eTileModel); i++)
		numbers[m_DataManager->getObject(CDataObject::eTileModel, i)->getFilename()] = i;
	auto getNumber = [&numbers](const char *name)
	{
		const auto found = numbers.find(CString("tiles/") + name + ".conf");
		return found == numbers.end() ? -1 : found->second;
	};
	const int water = getNumber("water1"), edge = getNumber("wateredge1");
	const int causeway = getNumber("watercauseway"), causewayEnd = getNumber("watercausewayend");
	if(water < 0 || edge < 0) return;

	auto getTile = [this](int x, int z) -> STile &
	{ return m_Track[m_H * (z + m_W * x)]; };
	auto isWet = [&](int x, int z)
	{ const STile &t = getTile(x, z); return t.m_Z < 0 && (int(t.m_Model) == water || int(t.m_Model) == edge); };
	auto getPoint = [this](int x, int z, int corner)
	{ return (corner == 2 || corner == 3 ? z + 1 : z) + (m_W + 1) * (corner == 1 || corner == 2 ? x + 1 : x); };

	//Where is land?
	std::vector<bool> isHigh((m_L + 1) * (m_W + 1), false);
	for(int x = 0; x < m_L; x++)
		for(int z = 0; z < m_W; z++)
			for(int corner = 0; corner < 4; corner++)
			{
				const STile &t = getTile(x, z);
				const int place = (corner + t.m_R) & 3;
				const bool deep = (isWet(x, z) && (int(t.m_Model) == water || place == 0)) ||
					int(t.m_Model) == causeway || (int(t.m_Model) == causewayEnd && place >= 2);
				if(!deep) isHigh[getPoint(x, z, corner)] = true;
			}

	auto isNarrow = [&](int x, int z)
	{
		if(x < 0 || z < 0 || x >= m_L || z >= m_W || !isWet(x, z)) return false;
		for(int corner = 0; corner < 4; corner++)
			if(!isHigh[getPoint(x, z, corner)]) return false;
		return true;
	};

	std::vector<STile> shores;
	std::vector<int> places;
	for(int x = 0; x < m_L; x++)
		for(int z = 0; z < m_W; z++)
		{
			if(!isWet(x, z)) continue;
			const char *name = "water1";
			int rotation = 0;
			//Turns the tile until its pattern fits. The bits are the high corners, or the open sides.
			auto turn = [&rotation](int model, int wanted)
			{
				for(rotation = 0; rotation < 4; rotation++)
				{
					int turned = 0;
					for(int i = 0; i < 4; i++)
						if(model & (1 << ((i + rotation) & 3))) turned |= 1 << i;
					if(turned == wanted) return true;
				}
				return false;
			};
			if(isNarrow(x, z))
			{
				static const int offset[4][2] = {{0, -1}, {1, 0}, {0, 1}, {-1, 0}};
				int open = 0;
				for(int i = 0; i < 4; i++)
					if(isNarrow(x + offset[i][0], z + offset[i][1])) open |= 1 << i;
				for(const auto &[model, file] : {std::pair<int, const char *>(0, "waterpond"), {1, "waterchannelend"}, {5, "waterchannel"}, {3, "waterchannelcorner"}, {7, "waterchannelsplit"}, {15, "waterchannelcross"}})
				{
					name = file;
					if(turn(model, open)) break;
				}
			}
			else
			{
				int high = 0;
				for(int i = 0; i < 4; i++)
					if(isHigh[getPoint(x, z, i)]) high |= 1 << i;
				for(const auto &[model, file] : {std::pair<int, const char *>(0, "water1"), {1, "wateredge2"}, {3, "wateredge3"}, {5, "wateredge4"}, {14, "wateredge1"}})
				{
					name = file;
					if(turn(model, high)) break;
				}
			}
			STile shore = getTile(x, z);
			shore.m_Model = getNumber(name);
			shore.m_R = rotation;
			if(getNumber(name) < 0) continue;
			shores.push_back(shore);
			places.push_back(z + m_W * x);
		}
	for(unsigned int i = 0; i < places.size(); i++) m_Track[m_H * places[i]] = shores[i];
}

void CEditTrack::followTRKRoutes(const CTRKFile &file, CTrack::CCheckpoint start, int dir)
{
	if(m_Routes.size() >= 30 * 30) return;

	std::vector<CTrack::CCheckpoint> splitPoints;
	std::vector<int> splitDirs;

	auto getItem = [&file](int z, int x) -> unsigned char
	{ return z < 0 || x < 0 ? 0 : file.m_Track[z][x].item; };

	for(int steps = 0; steps < 10000; steps++) //damaged files must not take forever
	{
		unsigned char item = file.m_Track[start.z][start.x].item;
		int altdir = -1; //meaning: no split or join, no skip

		switch(item)
		{
			case 0xfd:
				trackTRKCorners(
					item,
					getItem(start.z - 1, start.x - 1),
					dir, start.y, altdir);
				break;
			case 0xfe:
				trackTRKCorners(
					item,
					getItem(start.z - 1, start.x),
					dir, start.y, altdir);
				break;
			case 0xff:
				trackTRKCorners(
					item,
					getItem(start.z, start.x - 1),
					dir, start.y, altdir);
				break;
			default:
				trackTRKCorners(
					file.m_Track[start.z][start.x].terrain,
					item,
					dir, start.y, altdir);
		};

		if(file.m_Track[start.z][start.x].terrain == 0x06)
			start.y++;

		//search for current position in existing routes
		bool found = false;
		for(unsigned int r = 0; r < m_Routes.size(); r++)
			for(unsigned int i = 0; i < m_Routes[r].size(); i++)
			{
				if(r == m_Routes.size() - 1 && i == m_Routes[r].size() - 1) continue; //don't check this

				if(m_Routes[r][i] == start)
				{
					found = true;
					break;
				}
			}

		if(found && item != 0x4a && item != 0x7d && item != 0x8a) //not a crosspoint
		{
			if(altdir == -2) //found a join
			{
				debugPrint("Stopping route %lu on a join\n", static_cast<unsigned long>(m_Routes.size()) - 1);
				m_Routes.back().push_back(start);
				break;
			}
			else
			{
				if(altdir != -3 && m_Routes.back().size() > 0)
				{
					//This is not a valid route, so undo it:
					debugPrint("Collision with other route: undo routing\n");
					if(undoRoutingFromSplit(splitPoints))
					{
						debugPrint("Continuing routing from last splits\n");
						start = splitPoints.back();
						dir = splitDirs.back();
						splitPoints.resize(splitPoints.size() - 1);
						splitDirs.resize(splitDirs.size() - 1);
						debugPrint("  %lu splits remaining on this route\n", static_cast<unsigned long>(splitPoints.size()));
						continue;
					}
					else
					{
						break;
					}
				}
			}
		}

		//Add tile to current route
		debugPrint("Following route %lu: %d %d %d\n", static_cast<unsigned long>(m_Routes.size()) - 1, start.x, start.y, start.z);
		if(altdir != -3 && //-3 means skip
			(m_Routes.back().size() == 0 || !(start == m_Routes.back().back())) //is different
		)
			m_Routes.back().push_back(start);

		if(altdir >= 0) //found a split
		{
			debugPrint("Splitting the route\n");
			splitPoints.push_back(start);
			splitDirs.push_back(altdir);
		}

		//move forward
		switch(dir)
		{
			case 0:
				start.z--;
				break;
			case 1:
				start.x--;
				break;
			case 2:
				start.z++;
				break;
			case 3:
				start.x++;
				break;
		}

		if(start.x < 0 || start.z < 0 || start.x >= 30 || start.z >= 30)
		{
			debugPrint("Over the edge: undo routing\n");
			//This is not a valid route, so undo it:
			if(undoRoutingFromSplit(splitPoints))
			{
				debugPrint("Continuing routing from last splits\n");
				start = splitPoints.back();
				dir = splitDirs.back();
				splitPoints.resize(splitPoints.size() - 1);
				splitDirs.resize(splitDirs.size() - 1);
				continue;
			}
			else
			{
				break;
			}
		}

		//Check for finish tiles
		unsigned char newItem = file.m_Track[start.z][start.x].item;
		if(newItem == 0x01 ||
			newItem == 0x86 || newItem == 0x87 || newItem == 0x88 || newItem == 0x89 ||
			newItem == 0x93 || newItem == 0x94 || newItem == 0x95 || newItem == 0x96 ||
			newItem == 0xb3 || newItem == 0xb4 || newItem == 0xb5 ||
			(newItem >= 0xee && newItem <= 0xf9)) //Stunts Online: not a start
		{
			start.y = (file.m_Track[start.z][start.x].terrain == 0x06);
			debugPrint("Stopping route %lu on finish %d %d %d\n",
				static_cast<unsigned long>(m_Routes.size()) - 1,
				start.x, start.y, start.z);
			m_Routes.back().push_back(start);
			break;
		}
	}

	//Process alternative routes
	for(unsigned int i = 0; i < splitPoints.size(); i++)
	{
		m_Routes.push_back(CTrack::CRoute());
		followTRKRoutes(file, splitPoints[i], splitDirs[i]);
	}
}

bool CEditTrack::undoRoutingFromSplit(std::vector<CTrack::CCheckpoint> &splitpoints)
{
	if(m_Routes.size() < 2 && splitpoints.empty()) return false;

	if(splitpoints.size() > 0)
	{
		//Delete until splitpoint
		while(!m_Routes.back().empty())
		{
			if(m_Routes.back().back() == splitpoints.back())
				break; //this is the split point

			//Otherwise this is not yet the splitpoint:
			m_Routes.back().resize(m_Routes.back().size() - 1);
		}

		//And continue from splitpoint
		return true;
	}

	//Otherwise:

	//Delete completely
	m_Routes.resize(m_Routes.size() - 1);

	//And don't continue
	return false;
}

void CEditTrack::trackTRKCorners(unsigned char terrain, unsigned char item, int &dir, int &height, int &altdir)
{
	//default:
	height = 0;
	altdir = -1;

	//Corners:
	switch(item)
	{
		//No road items:
		case 0x00:
		case 0x97:
		case 0x98:
		case 0x99:
		case 0x9a:
		case 0x9b:
		case 0x9c:
		case 0x9d:
		case 0x9e:
		case 0x9f:
		case 0xa0:
		case 0xa1:
		case 0xa2:
		case 0xa3:
		case 0xa4:
		case 0xa5:
		case 0xa6:
		case 0xa7:
		case 0xa8:
		case 0xa9:
		case 0xaa:
		case 0xab:
		case 0xac:
		case 0xad:
		case 0xae:
		case 0xaf:
		case 0xb0:
		case 0xb1:
		case 0xb2:
			altdir = -3;
			break;

		//Straight road items:
		case 0x04:
		case 0x0e:
		case 0x18:
		case 0x22:
		case 0x28:
		case 0x2a:
		case 0x2c:
		case 0x2e:
		case 0x30:
		case 0x31:
		case 0x3a:
		case 0x3b:
		case 0x40:
		case 0x42:
		case 0x44:
		case 0x46:
		case 0x47:
		case 0x53:
		case 0x55:
		case 0x61:
		case 0x62:
		case 0x63:
		case 0x67:
		case 0x6d:
		case 0x6f:
		case 0x71:
		case 0x73:
			if(dir == 1 || dir == 3)
				altdir = -3;
			break;

		case 0x05:
		case 0x0f:
		case 0x19:
		case 0x23:
		case 0x29:
		case 0x2b:
		case 0x2d:
		case 0x2f:
		case 0x32:
		case 0x33:
		case 0x38:
		case 0x39:
		case 0x41:
		case 0x43:
		case 0x45:
		case 0x48:
		case 0x49:
		case 0x54:
		case 0x56:
		case 0x5f:
		case 0x60:
		case 0x64:
		case 0x68:
		case 0x6e:
		case 0x70:
		case 0x72:
		case 0x74:
			if(dir == 0 || dir == 2)
				altdir = -3;
			break;

		//Sharp corners:
		case 0x06:
		case 0x10:
		case 0x1a:
			dir = (dir == 0) ? 3 : 2;
			break;
		case 0x07:
		case 0x11:
		case 0x1b:
			dir = (dir == 0) ? 1 : 2;
			break;
		case 0x08:
		case 0x12:
		case 0x1c:
			dir = (dir == 2) ? 3 : 0;
			break;
		case 0x09:
		case 0x13:
		case 0x1d:
			dir = (dir == 2) ? 1 : 0;
			break;

		//High-speed slaloms:
		case 0x3c:
			switch(terrain)
			{
				case 0xfd:
					if(dir == 3)
					{
						dir = 0;
						altdir = -3;
					}
					break;
				case 0xfe:
					if(dir == 0) { dir = 3; }
					break;
				case 0xff:
					if(dir == 2) { dir = 1; }
					break;
				default:
					if(dir == 1)
					{
						dir = 2;
						altdir = -3;
					}
					break;
			};
			break;
		case 0x3d:
			switch(terrain)
			{
				case 0xfd:
					if(dir == 2)
					{
						dir = 1;
						altdir = -3;
					}
					break;
				case 0xfe:
					if(dir == 3) { dir = 0; }
					break;
				case 0xff:
					if(dir == 1) { dir = 2; }
					break;
				default:
					if(dir == 0)
					{
						dir = 3;
						altdir = -3;
					}
					break;
			};
			break;
		case 0x3e:
			switch(terrain)
			{
				case 0xfd:
					if(dir == 0) { dir = 1; }
					break;
				case 0xfe:
					if(dir == 1)
					{
						dir = 0;
						altdir = -3;
					}
					break;
				case 0xff:
					if(dir == 3)
					{
						dir = 2;
						altdir = -3;
					}
					break;
				default:
					if(dir == 2) { dir = 3; }
					break;
			};
			break;
		case 0x3f:
			switch(terrain)
			{
				case 0xfd:
					if(dir == 1) { dir = 0; }
					break;
				case 0xfe:
					if(dir == 2)
					{
						dir = 3;
						altdir = -3;
					}
					break;
				case 0xff:
					if(dir == 0)
					{
						dir = 1;
						altdir = -3;
					}
					break;
				default:
					if(dir == 3) { dir = 2; }
					break;
			};
			break;

		//wide corners
		case 0x0a:
		case 0x14:
		case 0x1e:
		case 0x34:
		case 0x69:
			if(terrain <= 0x12)
			{
				dir = (dir == 0) ? 3 : 2;
				altdir = -3;
			}
			break;
		case 0x0b:
		case 0x15:
		case 0x1f:
		case 0x35:
		case 0x6a:
			if(terrain == 0xff)
			{
				dir = (dir == 0) ? 1 : 2;
				altdir = -3;
			}
			break;
		case 0x0c:
		case 0x16:
		case 0x20:
		case 0x36:
		case 0x6b:
			if(terrain == 0xfe)
			{
				dir = (dir == 2) ? 3 : 0;
				altdir = -3;
			}
			break;
		case 0x0d:
		case 0x17:
		case 0x21:
		case 0x37:
		case 0x6c:
			if(terrain == 0xfd)
			{
				dir = (dir == 2) ? 1 : 0;
				altdir = -3;
			}
			break;

		//Splits:
		case 0x4b:
		case 0x7e:
		case 0x8b:
			switch(dir)
			{
				case 0: altdir = 1; break;
				case 2: altdir = -2; break;
				case 3:
					altdir = -2;
					dir = 2;
					break;
			};
			break;
		case 0x4c:
		case 0x7f:
		case 0x8c:
			switch(dir)
			{
				case 1: altdir = 2; break;
				case 3: altdir = -2; break;
				case 0:
					altdir = -2;
					dir = 3;
					break;
			};
			break;
		case 0x4d:
		case 0x80:
		case 0x8d:
			switch(dir)
			{
				case 2: altdir = 3; break;
				case 0: altdir = -2; break;
				case 1:
					altdir = -2;
					dir = 0;
					break;
			};
			break;
		case 0x4e:
		case 0x81:
		case 0x8e:
			switch(dir)
			{
				case 3: altdir = 0; break;
				case 1: altdir = -2; break;
				case 2:
					altdir = -2;
					dir = 1;
					break;
			};
			break;
		case 0x4f:
		case 0x82:
		case 0x8f:
			switch(dir)
			{
				case 0: altdir = 3; break;
				case 1:
					altdir = -2;
					dir = 2;
					break;
				case 2: altdir = -2; break;
			};
			break;
		case 0x50:
		case 0x83:
		case 0x90:
			switch(dir)
			{
				case 1: altdir = 0; break;
				case 2:
					altdir = -2;
					dir = 3;
					break;
				case 3: altdir = -2; break;
			};
			break;
		case 0x51:
		case 0x84:
		case 0x91:
			switch(dir)
			{
				case 2: altdir = 1; break;
				case 3:
					altdir = -2;
					dir = 0;
					break;
				case 0: altdir = -2; break;
			};
			break;
		case 0x52:
		case 0x85:
		case 0x92:
			switch(dir)
			{
				case 3: altdir = 2; break;
				case 0:
					altdir = -2;
					dir = 1;
					break;
				case 1: altdir = -2; break;
			};
			break;

		//Wide splits:
		case 0x57:
			if(terrain == 0xff)
				switch(dir)
				{
					case 0: altdir = 1; break;
					case 2: altdir = -2; break;
					case 3:
						altdir = -2;
						dir = 2;
						break;
				};
			break;
		case 0x58:
			if(terrain <= 0x12)
				switch(dir)
				{
					case 1: altdir = 2; break;
					case 3: altdir = -2; break;
					case 0:
						altdir = -2;
						dir = 3;
						break;
				};
			break;
		case 0x59:
			if(terrain == 0xfe)
				switch(dir)
				{
					case 2: altdir = 3; break;
					case 0: altdir = -2; break;
					case 1:
						altdir = -2;
						dir = 0;
						break;
				};
			break;
		case 0x5a:
			if(terrain == 0xfd)
				switch(dir)
				{
					case 3: altdir = 0; break;
					case 1: altdir = -2; break;
					case 2:
						altdir = -2;
						dir = 1;
						break;
				};
			break;
		case 0x5b:
			if(terrain <= 0x12)
				switch(dir)
				{
					case 0: altdir = 3; break;
					case 1:
						altdir = -2;
						dir = 2;
						break;
					case 2: altdir = -2; break;
				};
			break;
		case 0x5c:
			if(terrain == 0xfe)
				switch(dir)
				{
					case 1: altdir = 0; break;
					case 2:
						altdir = -2;
						dir = 3;
						break;
					case 3: altdir = -2; break;
				};
			break;
		case 0x5d:
			if(terrain == 0xfd)
				switch(dir)
				{
					case 2: altdir = 1; break;
					case 3:
						altdir = -2;
						dir = 0;
						break;
					case 0: altdir = -2; break;
				};
			break;
		case 0x5e:
			if(terrain == 0xff)
				switch(dir)
				{
					case 3: altdir = 2; break;
					case 0:
						altdir = -2;
						dir = 1;
						break;
					case 1: altdir = -2; break;
				};
			break;
	};

	//Bridges:
	switch(item)
	{
		case 0x22:
		case 0x23:
		case 0x63:
		case 0x64:
		case 0x67:
		case 0x68:
		case 0x69:
		case 0x6a:
		case 0x6b:
		case 0x6c:
			height = 1;
			break;

		//Viaducts
		case 0x65:
			height = (dir == 0 || dir == 2);
			break;
		case 0x66:
			height = (dir == 1 || dir == 3);
			break;

		//Start on hill
		case 0x24:
		case 0x38:
		case 0x5f:

		case 0x25:
		case 0x39:
		case 0x60:

		case 0x26:
		case 0x3a:
		case 0x61:

		case 0x27:
		case 0x3b:
		case 0x62:
			height = (terrain == 0x07 || terrain == 0x08 || terrain == 0x09 || terrain == 0x0a);
			break;
	}
}

void CEditTrack::placeItem(unsigned int offset, const CString &item)
{
	CString s = item;
	while(true)
	{
		int sep = s.inStr(',');
		if(sep < 0) break;
		int x = s.mid(0, sep).toInt();
		s = s.mid(sep + 1);

		sep = s.inStr(',');
		if(sep < 0) break;
		int y = s.mid(0, sep).toInt();
		s = s.mid(sep + 1);

		sep = s.inStr(':');
		if(sep < 0) break;
		int z = s.mid(0, sep).toInt();
		s = s.mid(sep + 1);

		sep = s.inStr('/');
		if(sep < 0) break;
		int model = s.mid(0, sep).toInt();
		s = s.mid(sep + 1);

		sep = s.inStr('/');
		if(sep < 0) break;
		int rot = s.mid(0, sep).toInt();
		s = s.mid(sep + 1);

		sep = s.inStr(';');
		if(sep < 0) break;
		int height = s.mid(0, sep).toInt();
		s = s.mid(sep + 1);

		//Large items at the edge of the area
		int column = offset / m_H;
		if(z < 0 || z >= m_H || column % m_W + y >= m_W || column / m_W + x >= m_L) continue;

		//Place the item
		unsigned int index = offset + z + m_H * (y + m_W * x); //I don't know why x and y are not the other way around
		m_Track[index].m_Model = model;
		m_Track[index].m_R = rot;
		m_Track[index].m_Z = height;
	}
}

CString CEditTrack::hexStr(unsigned char x)
{
	CString ret = "00";

	unsigned char a = x >> 4;
	unsigned char b = x & 15;

	if(a < 10)
	{
		ret[0] = '0' + a;
	}
	else
	{
		ret[0] = 'a' + a - 10;
	}

	if(b < 10)
	{
		ret[1] = '0' + b;
	}
	else
	{
		ret[1] = 'a' + b - 10;
	}

	//printf("  x = %d (%x); a = %d (%x); b = %d (%x); ret = %s\n", x, x, a, a, b, b, ret.c_str());

	return ret;
}
