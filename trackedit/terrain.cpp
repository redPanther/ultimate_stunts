/***************************************************************************
                          terrain.cpp  -  Raising and lowering the land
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

#include <algorithm>
#include <cstdlib>
#include <vector>

#include "terrain.h"
#include "trackdocument.h"
#include "usmacros.h"

#define MAX_LEVEL 100
#define WATER_HEIGHT 15.0 //of the surface above the ground, in the models of the water

/*
The corners of a tile are numbered like this:
  0 1   -z
  3 2   +z
A tile with the rotation r has its corner 0 at the place -r (modulo 4).
*/
static int getCorner(int number, int rotation)
{
	return (number + 4 - rotation) & 3;
}

namespace
{

//What a tile of the land looks like without a rotation: 1 = high, 0 = low, -1 = there is nothing
struct SLandTile
{
	const char *file;
	int corners[4];
	bool water;
};

const SLandTile landTiles[] = {
	{"tiles/horiz.conf", {0, 0, 0, 0}, false},
	{"tiles/diag1.conf", {1, 0, 0, 0}, false},
	{"tiles/diag2.conf", {1, 1, 0, 0}, false},
	{"tiles/diag3.conf", {0, 1, -1, 1}, false},
	{"tiles/diag4.conf", {-1, 0, 0, 0}, false},
	{"tiles/diag5.conf", {1, 0, -1, 0}, false},
	{"tiles/water1.conf", {0, 0, 0, 0}, true},
	{"tiles/wateredge1.conf", {0, 1, 1, 1}, true},
	{"tiles/wateredge2.conf", {1, 0, 0, 0}, true},
	{"tiles/wateredge3.conf", {1, 1, 0, 0}, true},
	{"tiles/watercauseway.conf", {0, 0, 0, 0}, true},
	{"tiles/watercausewayend.conf", {1, 1, 0, 0}, true}};

struct SPlace
{
	std::vector<STile> tiles; //without those of the land
	int corners[4] = {0, 0, 0, 0}, before[4] = {0, 0, 0, 0};
	bool moved[4] = {false, false, false, false};
	bool land = false; //has tiles of the land
	bool empty = false; //has no tiles at all
	bool wet = false, wasWet = false;
	int water = 0; //level of the ground of the water

	int getLow() const { return *std::min_element(corners, corners + 4); }
	int getHigh() const { return *std::max_element(corners, corners + 4); }
	bool isChanged() const { return wet != wasWet || !std::equal(corners, corners + 4, before); }
	bool isSaddle() const { return corners[0] == corners[2] && corners[1] == corners[3] && corners[0] != corners[1]; }
};

class CTerrain
{
public:
	CTerrain(CEditTrack &track, CDataManager &manager) : m_Track(track), m_Manager(manager) {}
	bool change(int x, int z, int step, int &height);
	std::vector<SLandHeights> getHeights();
	int findTileAt(int x, int z, int height) const;
	bool clear(int x, int z, int height);
	bool m_TooDeep = false;

private:
	CEditTrack &m_Track;
	CDataManager &m_Manager;
	std::vector<SPlace> m_Places;
	std::vector<int> m_Queue;
	int m_Step = 1;

	int findTile(const CString &file) const; //-1: not loaded
	bool isLand(const STile &tile) const;
	bool isCauseway(const STile &tile) const { return getFile(tile).inStr("tiles/watercauseway") == 0; }
	CString getFile(const STile &tile) const { return m_Manager.getObject(CDataObject::eTileModel, tile.m_Model)->getFilename(); }

	void read(int index);
	void move(int index, int corner, int level);
	void moveNeighbours(int index);
	template <class F>
	void forNeighbours(int index, int corner, F function) const;
	bool canBeWet(const SPlace &place) const;
	bool touchesWater(int index, int level, bool onlyChanged = false) const;
	bool letWaterIn(int index);
	void flood();
	bool hasWalls() const;
	bool apply();
	bool getTiles(const SPlace &place, std::vector<STile> &tiles) const;
	bool addLand(const SPlace &place, std::vector<STile> &tiles) const;
};

int CTerrain::findTile(const CString &file) const
{
	const int number = m_Manager.getNumObjects(CDataObject::eTileModel);
	for(int i = 1; i < number; i++)
		if(m_Manager.getObject(CDataObject::eTileModel, i)->getFilename() == file) return i;
	return -1;
}

bool CTerrain::isLand(const STile &tile) const
{
	const CString file = getFile(tile);
	return std::any_of(std::begin(landTiles), std::end(landTiles), [&](const SLandTile &t)
		{ return file == t.file; });
}

int CTerrain::findTileAt(int x, int z, int height) const
{
	if(x < 0 || z < 0 || x >= m_Track.m_L || z >= m_Track.m_W) return -1;
	const int begin = m_Track.m_H * (z + m_Track.m_W * x);
	int ret = -1, best = -1;
	for(int i = begin; i < begin + m_Track.m_H; i++)
	{
		const STile &tile = m_Track.m_Track[i];
		if(tile.m_Model == 0) break;
		const int score = (isLand(tile) ? 0 : 2) + (tile.m_Z == height ? 1 : 0);
		if(score < best) continue;
		best = score;
		ret = i;
	}
	return ret;
}

bool CTerrain::clear(int x, int z, int height)
{
	const int found = findTileAt(x, z, height);
	if(found < 0 || (isLand(m_Track.m_Track[found]) && !isCauseway(m_Track.m_Track[found]))) return false;
	height = m_Track.m_Track[found].m_Z;

	const int index = z + m_Track.m_W * x;
	m_Places.assign(m_Track.m_L * m_Track.m_W, SPlace());
	read(index);
	SPlace &place = m_Places[index];

	std::vector<STile> tiles;
	int lowest = height;
	bool keepsLand = place.land;
	for(int h = 0; h < m_Track.m_H; h++)
	{
		const STile &tile = m_Track.m_Track[m_Track.m_H * index + h];
		if(tile.m_Model == 0) break;
		if(isCauseway(tile)) //it goes away with its road, and only water is left
		{
			keepsLand = false;
			continue;
		}
		lowest = std::min(lowest, tile.m_Z);
		if(tile.m_Z != height || isLand(tile)) tiles.push_back(tile);
	}
	if(!keepsLand && lowest == height)
	{
		std::vector<STile> land;
		if(!addLand(place, land)) return false;
		tiles.insert(tiles.begin(), land.begin(), land.end());
	}
	m_Track.setHeight(std::max(m_Track.m_H, int(tiles.size())));
	STile empty;
	empty.m_Model = empty.m_R = empty.m_Z = 0;
	for(int h = 0; h < m_Track.m_H; h++) m_Track.m_Track[m_Track.m_H * index + h] = h < int(tiles.size()) ? tiles[h] : empty;
	return true;
}

void CTerrain::read(int index)
{
	SPlace &place = m_Places[index];
	int low = 0, high[4] = {-10000, -10000, -10000, -10000};
	bool first = true;
	for(int h = 0; h < m_Track.m_H; h++)
	{
		const STile &tile = m_Track.m_Track[m_Track.m_H * index + h];
		if(tile.m_Model == 0) break;
		const CString file = getFile(tile);
		const SLandTile *type = std::find_if(std::begin(landTiles), std::end(landTiles), [&](const SLandTile &t)
			{ return file == t.file; });
		if(type == std::end(landTiles))
		{
			place.tiles.push_back(tile);
			continue;
		}
		place.land = true;
		if(first || tile.m_Z < low) low = tile.m_Z;
		first = false;
		if(type->water)
		{
			place.wet = true;
			place.water = tile.m_Z;
		}
		//There can be older land below
		for(int i = 0; i < 4; i++)
			if(type->corners[i] >= 0) high[getCorner(i, tile.m_R)] = std::max(high[getCorner(i, tile.m_R)], tile.m_Z + type->corners[i]);
	}

	if(place.land)
		for(int i = 0; i < 4; i++) place.corners[i] = std::max(high[i], low);
	else if(!place.tiles.empty())
	{
		const STile &base = *std::min_element(place.tiles.begin(), place.tiles.end(), [](const STile &a, const STile &b)
			{ return a.m_Z < b.m_Z; });
		const bool slope = getFile(base).mid(0, 14) == "tiles/roaddiag";
		for(int i = 0; i < 4; i++) place.corners[getCorner(i, base.m_R)] = base.m_Z + (slope && i < 2 ? 1 : 0);
	}
	else
		place.empty = true;

	if(place.wet && place.getLow() != place.water) place.wet = false; //there is land above it
	place.wasWet = place.wet;
	std::copy(place.corners, place.corners + 4, place.before);
}

//The other tiles that have the same corner
template <class F>
void CTerrain::forNeighbours(int index, int corner, F function) const
{
	const int x = index / m_Track.m_W + (corner == 1 || corner == 2 ? 1 : 0), z = index % m_Track.m_W + (corner >= 2 ? 1 : 0);
	static const int offset[4][2] = {{0, 0}, {-1, 0}, {-1, -1}, {0, -1}};
	for(int i = 0; i < 4; i++)
	{
		const int nx = x + offset[i][0], nz = z + offset[i][1];
		if(i != corner && nx >= 0 && nz >= 0 && nx < m_Track.m_L && nz < m_Track.m_W) function(nz + m_Track.m_W * nx, i);
	}
}

void CTerrain::move(int index, int corner, int level)
{
	SPlace &place = m_Places[index];
	if(m_Step * (level - place.corners[corner]) <= 0) return;
	place.corners[corner] = level;
	place.moved[corner] = true;
	m_Queue.push_back(index);
}

void CTerrain::moveNeighbours(int index)
{
	SPlace &place = m_Places[index];

	//One tile can't be steeper than one level
	const int limit = m_Step > 0 ? place.getHigh() - 1 : place.getLow() + 1;
	for(int i = 0; i < 4; i++) move(index, i, limit);

	//There is no tile for water with two high corners that are opposite to each other
	if(place.wet && place.isSaddle())
		for(int i = 0; i < 4; i++) move(index, i, limit + m_Step);

	for(int i = 0; i < 4; i++)
	{
		if(!place.moved[i]) continue;
		place.moved[i] = false;
		const int level = place.corners[i];
		forNeighbours(index, i, [&](int other, int corner)
			{ move(other, corner, level); });
	}
}

bool CTerrain::canBeWet(const SPlace &place) const
{
	return (place.land || place.empty) && place.tiles.empty() && place.getHigh() <= place.getLow() + 1 && !place.isSaddle();
}

//Is there water beside it, whose ground is at this level?
bool CTerrain::touchesWater(int index, int level, bool onlyChanged) const
{
	bool ret = false;
	for(int i = 0; i < 4 && !ret; i++)
		if(m_Places[index].corners[i] == level)
			forNeighbours(index, i, [&](int other, int corner)
				{
					const SPlace &o = m_Places[other];
					if(o.wet && o.water == level && o.corners[corner] == level && (!onlyChanged || o.isChanged())) ret = true; });
	return ret;
}

//Into all land that is connected with this place, and as low as the ground of the water
bool CTerrain::letWaterIn(int index)
{
	const int level = m_Places[index].getLow();
	std::vector<int> found(1, index);
	std::vector<bool> known(m_Places.size(), false);
	known[index] = true;
	bool water = m_Places[index].wet;
	for(unsigned int n = 0; n < found.size(); n++)
	{
		if(touchesWater(found[n], level)) water = true;
		for(int i = 0; i < 4; i++)
			if(m_Places[found[n]].corners[i] == level)
				forNeighbours(found[n], i, [&](int other, int corner)
					{
						const SPlace &o = m_Places[other];
						if(known[other] || o.wet || o.empty || o.corners[corner] != level || o.getLow() != level || !canBeWet(o)) return;
						known[other] = true;
						found.push_back(other); });
	}
	if(!water) return false;
	bool changed = false;
	for(int i : found)
	{
		SPlace &place = m_Places[i];
		if(place.wet || !canBeWet(place)) continue;
		place.wet = changed = true;
		place.water = level;
	}
	return changed;
}

//Does the water stand beside lower land now?
bool CTerrain::hasWalls() const
{
	for(unsigned int i = 0; i < m_Places.size(); i++)
	{
		const SPlace &place = m_Places[i];
		if(place.wet || place.empty) continue;
		for(int corner : place.corners)
			if((corner > place.getLow() || place.isSaddle()) && touchesWater(i, corner, !place.isChanged())) return true;
	}
	return false;
}

//From the water into places that are as low now
void CTerrain::flood()
{
	std::vector<int> queue;
	for(unsigned int i = 0; i < m_Places.size(); i++)
	{
		SPlace &p = m_Places[i];
		if(p.wet && p.getLow() > p.water) p.wet = false;
		if(p.isChanged()) queue.push_back(i);
	}
	while(!queue.empty())
	{
		const int index = queue.back();
		queue.pop_back();
		SPlace &place = m_Places[index];
		if(!place.wet)
		{
			const int low = place.getLow();
			if(!canBeWet(place) || !touchesWater(index, low)) continue;
			place.wet = true;
			place.water = low;
		}
		else if(place.wasWet)
			continue;

		//A new part of the water can go on into the next tiles
		for(int i = 0; i < 4; i++)
			if(place.corners[i] == place.water)
				forNeighbours(index, i, [&](int other, int corner)
					{
						const SPlace &o = m_Places[other];
						if(!o.wet && o.land && o.corners[corner] == place.water) queue.push_back(other); });
	}
}

bool CTerrain::addLand(const SPlace &place, std::vector<STile> &tiles) const
{
	const int low = place.getLow();
	int number = 0, high = -1, deep = -1; //of the high corners
	for(int i = 0; i < 4; i++)
	{
		if(place.corners[i] == low) deep = i;
		else
		{
			number++;
			//Of two neighbours, the first one in the order of the numbers
			if(high < 0 || i != high + 1) high = i;
		}
	}
	if(number == 2 && place.corners[0] > low && place.corners[1] > low) high = 0;
	if(number == 2 && place.corners[3] > low && place.corners[0] > low) high = 3;

	auto add = [&](const char *file, int corner, int level)
	{
		STile tile;
		tile.m_Model = findTile(file);
		tile.m_Z = level;
		tile.m_R = (4 - corner) & 3;
		tiles.push_back(tile);
		return tile.m_Model > 0;
	};
	if(place.isSaddle())
	{
		const int first = place.corners[0] > low ? 0 : 1;
		return !place.wet && add("tiles/diag5.conf", first, low) && add("tiles/diag5.conf", first + 2, low);
	}
	switch(number)
	{
		case 0: return add(place.wet ? "tiles/water1.conf" : "tiles/horiz.conf", 0, low);
		case 1: return add(place.wet ? "tiles/wateredge2.conf" : "tiles/diag1.conf", high, low);
		case 2: return add(place.wet ? "tiles/wateredge3.conf" : "tiles/diag2.conf", high, low);
	}
	if(place.wet) return add("tiles/wateredge1.conf", deep, low);
	return add("tiles/diag3.conf", deep, low) && add("tiles/diag4.conf", deep, low + 1);
}

//False if there are no tiles for this shape
bool CTerrain::getTiles(const SPlace &place, std::vector<STile> &tiles) const
{
	const int low = place.getLow(), high = place.getHigh(), step = place.corners[0] - place.before[0];
	if(high > low + 1 || low < -MAX_LEVEL || high > MAX_LEVEL || (place.wet && low < place.water)) return false;
	bool same = true; //the same shape on another level
	for(int i = 1; i < 4; i++) same = same && place.corners[i] - place.before[i] == step;

	if(place.land || place.empty)
	{
		if(!addLand(place, tiles)) return false;
		const int before = *std::min_element(place.before, place.before + 4);
		for(STile tile : place.tiles)
		{
			//Something that stands on the ground, or is above it, like a bridge
			if(tile.m_Z <= before && same) tile.m_Z += step;
			else if(tile.m_Z <= high) return false;
			tiles.push_back(tile);
		}
		return true;
	}

	tiles = place.tiles;
	if(same)
	{
		for(STile &tile : tiles) tile.m_Z += step;
		return true;
	}

	//A straight road goes up or down
	if(tiles.size() != 1) return false;
	const CString file = getFile(tiles[0]), flat = "tiles/roadhoriz", slope = "tiles/roaddiag";
	CString kind;
	if(file.mid(0, flat.length()) == flat) kind = file.mid(flat.length());
	else if(file.mid(0, slope.length()) == slope) kind = file.mid(slope.length());
	else return false;
	tiles[0].m_Z = low;
	if(low == high) tiles[0].m_Model = findTile(flat + kind);
	else
	{
		int rotation = -1;
		for(int r = tiles[0].m_R & 1; r < 4; r += 2)
			if(place.corners[getCorner(0, r)] == high && place.corners[getCorner(1, r)] == high &&
				place.corners[getCorner(2, r)] == low && place.corners[getCorner(3, r)] == low) rotation = r;
		if(rotation < 0) return false;
		tiles[0].m_R = rotation;
		tiles[0].m_Model = findTile(slope + kind);
	}
	return tiles[0].m_Model > 0;
}

bool CTerrain::change(int x, int z, int step, int &height)
{
	if(x < 0 || z < 0 || x >= m_Track.m_L || z >= m_Track.m_W) return false;
	m_Step = step;
	m_Places.assign(m_Track.m_L * m_Track.m_W, SPlace());
	for(unsigned int i = 0; i < m_Places.size(); i++) read(i);

	const int index = z + m_Track.m_W * x;
	const int level = m_Places[index].empty ? height : m_Places[index].getLow();
	for(SPlace &p : m_Places)
		if(p.empty)
			for(int i = 0; i < 4; i++) p.corners[i] = p.before[i] = level;

	const int low = m_Places[index].getLow(), high = m_Places[index].getHigh();
	if(step < 0 && low == high && letWaterIn(index))
	{
		m_TooDeep = hasWalls();
		height = low;
		return !m_TooDeep && apply();
	}
	int target = step > 0 ? high : low;
	if(low == high) target += step;
	if(std::abs(target) > MAX_LEVEL) return false;
	for(int i = 0; i < 4; i++) move(index, i, target);
	while(!m_Queue.empty())
	{
		const int next = m_Queue.back();
		m_Queue.pop_back();
		moveNeighbours(next);
	}
	flood();

	for(const SPlace &p : m_Places) m_TooDeep = m_TooDeep || (p.wet && p.getLow() < p.water);
	m_TooDeep = m_TooDeep || hasWalls();
	if(m_TooDeep || !apply()) return false;
	height = target;
	return true;
}

std::vector<SLandHeights> CTerrain::getHeights()
{
	m_Places.assign(m_Track.m_L * m_Track.m_W, SPlace());
	std::vector<SLandHeights> ret(m_Places.size());
	for(unsigned int i = 0; i < m_Places.size(); i++)
	{
		read(i);
		const SPlace &place = m_Places[i];
		ret[i].empty = place.empty;
		for(int k = 0; k < 4; k++)
		{
			ret[i].corners[k] = VERTSIZE * place.corners[k];
			if(place.wet) ret[i].corners[k] = std::max(ret[i].corners[k], float(VERTSIZE * place.water + WATER_HEIGHT));
		}
	}
	return ret;
}

//Puts the tiles into the track
bool CTerrain::apply()
{
	std::vector<std::vector<STile>> result(m_Places.size());
	unsigned int needed = m_Track.m_H;
	for(unsigned int i = 0; i < m_Places.size(); i++)
	{
		if(!m_Places[i].isChanged()) continue;
		if(!getTiles(m_Places[i], result[i])) return false;
		std::stable_sort(result[i].begin(), result[i].end(), [](const STile &a, const STile &b)
			{ return a.m_Z < b.m_Z; });
		needed = std::max(needed, (unsigned int)result[i].size());
	}
	m_Track.setHeight(needed);
	for(unsigned int i = 0; i < m_Places.size(); i++)
	{
		if(!m_Places[i].isChanged()) continue;
		STile empty;
		empty.m_Model = empty.m_R = empty.m_Z = 0;
		for(int h = 0; h < m_Track.m_H; h++)
			m_Track.m_Track[m_Track.m_H * i + h] = h < int(result[i].size()) ? result[i][h] : empty;
	}
	return true;
}

} //namespace

bool changeTerrain(CEditTrack &track, CDataManager &manager, int x, int z, int step, int &height, bool *tooDeep)
{
	CTerrain terrain(track, manager);
	const bool ret = terrain.change(x, z, step, height);
	if(tooDeep != nullptr) *tooDeep = terrain.m_TooDeep;
	return ret;
}

std::vector<SLandHeights> getLandHeights(CEditTrack &track, CDataManager &manager)
{
	return CTerrain(track, manager).getHeights();
}

int findTileAt(CEditTrack &track, CDataManager &manager, int x, int z, int height)
{
	return CTerrain(track, manager).findTileAt(x, z, height);
}

bool clearPlace(CEditTrack &track, CDataManager &manager, int x, int z, int height)
{
	return CTerrain(track, manager).clear(x, z, height);
}

bool CClearAction::doAction(CEditTrack *track) const
{
	return clearPlace(*track, *theTrackDocument->m_DataManager, m_X, m_Z, m_Height);
}

bool CTerrainAction::doAction(CEditTrack *track) const
{
	int height = m_Height;
	return changeTerrain(*track, *theTrackDocument->m_DataManager, m_X, m_Z, m_Step, height);
}
