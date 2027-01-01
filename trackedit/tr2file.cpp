/***************************************************************************
                          tr2file.cpp  -  Tracks of Stunts Online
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

#include <algorithm>
#include <cstdio>
#include <map>

#include "tr2file.h"

#define SIZE 30
#define CELLS (SIZE * SIZE)
#define CORNERS ((SIZE + 1) * (SIZE + 1))
#define UNITS 1024 //of the position of an object, in every square

#define HEADER_LENGTH 14
#define CHUNK_HEADER 9

//What the original has; the next numbers are for the other squares of large tiles
#define LAST_ITEM 0xb5
#define FIRST_PART 0xfd

//New ones of Stunts Online that are in trackedit.conf: separate starts and finishes
#define FIRST_START 0xe2
#define LAST_FINISH 0xf9

bool isTR2(const CBinBuffer &bytes)
{
	return bytes.size() > 4 && bytes[0] == 'S' && bytes[1] == 'T' && bytes[2] == 'R' && bytes[3] == '2';
}

namespace
{

//Numbers of Stunts Online that follow each other, one for each rotation. Some have the order of the original,
//and others are always turned to the right.
struct SGroup
{
	unsigned int first;
	int items[4];
	bool exact, isLarge;
};

const SGroup groups[] = {
	//corners with 3 x 3 squares: asphalt, dirt, ice, only the lines
	{0x108, {0x0a, 0x0b, 0x0c, 0x0d}, false, true},
	{0x10c, {0x14, 0x15, 0x16, 0x17}, false, true},
	{0x110, {0x1e, 0x1f, 0x20, 0x21}, false, true},
	{0x238, {0x0a, 0x0b, 0x0c, 0x0d}, false, true},
	//a wide corner with only the lines
	{0x234, {0x0a, 0x0b, 0x0c, 0x0d}, false, false},
	//corners of a tunnel: sharp, wide, 3 x 3, and a slalom
	{0x18f, {0x06, 0x07, 0x08, 0x09}, false, false},
	{0x193, {0x0a, 0x0b, 0x0c, 0x0d}, false, false},
	{0x197, {0x0a, 0x0b, 0x0c, 0x0d}, false, true},
	{0x19b, {0x3c, 0x3d, 0x3e, 0x3f}, false, false},
	//elevated roads, with another variant of each
	{0x1b3, {0x23, 0x22, 0, 0}, true, false},
	{0x23c, {0x23, 0x22, 0, 0}, false, false},
	{0x1b5, {0x64, 0x63, 0, 0}, true, false},
	{0x240, {0x64, 0x63, 0, 0}, false, false},
	{0x242, {0x64, 0x63, 0, 0}, false, false},
	{0x1bb, {0x68, 0x67, 0, 0}, true, false},
	{0x244, {0x68, 0x67, 0, 0}, false, false},
	{0x1bd, {0x66, 0x65, 0, 0}, true, false},
	{0x246, {0x66, 0x65, 0, 0}, false, false},
	{0x1bf, {0x69, 0x6a, 0x6c, 0x6b}, true, false},
	{0x1c3, {0x69, 0x6a, 0x6c, 0x6b}, false, false},
	{0x1c7, {0x69, 0x6a, 0x6c, 0x6b}, false, false},
	{0x1cb, {0x24, 0x27, 0x25, 0x26}, true, false},
	{0x248, {0x24, 0x27, 0x25, 0x26}, false, false},
	{0x1cf, {0x5f, 0x62, 0x60, 0x61}, true, false},
	{0x24c, {0x5f, 0x62, 0x60, 0x61}, false, false},
	//a diagonal road from corner to corner leads to the same places as a slalom
	{0x227, {0x3c, 0x3f, 0x3d, 0x3e}, false, false},
	{0x22b, {0x3c, 0x3f, 0x3d, 0x3e}, false, false},
	{0x22f, {0x3c, 0x3f, 0x3d, 0x3e}, false, false}};

//What kinds of ground are on both sides of a square. The numbers of the original are only used for water.
enum eGround
{
	eGrass,
	eWater,
	eSand,
	eSnow,
	eIce,
	eAsphalt
};

struct SGround
{
	eGround a = eGrass, b = eGrass;
	int corner = -1; //0 to 3: has both of them; the order is the one of the coasts in the original
};

SGround getGround(unsigned int number)
{
	static const struct
	{
		unsigned int first;
		eGround a, b;
	} corners[] = {{0x02, eWater, eGrass}, {0x07, eWater, eSand}, {0x0b, eGrass, eSand}, {0x11, eGrass, eSnow}, {0x15, eGrass, eIce},
		{0x19, eWater, eSnow}, {0x1d, eWater, eIce}, {0x21, eSand, eSnow}, {0x25, eSand, eIce}, {0x29, eSnow, eIce},
		{0x2e, eGrass, eAsphalt}, {0x32, eWater, eAsphalt}, {0x36, eSand, eAsphalt}, {0x3a, eAsphalt, eSnow}, {0x3e, eAsphalt, eIce}};

	switch(number)
	{
		case 0x01: return {eWater, eWater, -1};
		case 0x06: return {eSand, eSand, -1};
		case 0x0f: return {eSnow, eSnow, -1};
		case 0x10: return {eIce, eIce, -1};
		case 0x2d: return {eAsphalt, eAsphalt, -1};
	}
	for(const auto &c : corners)
		if(number >= c.first && number < c.first + 4) return {c.a, c.b, int(number - c.first)};
	return SGround();
}

/*
The land of the original has only two heights. This finds the squares for it. Corners: 1 = north west, 2 = north east,
4 = south east, 8 = south west
*/
int getSlope(int high)
{
	switch(high)
	{
		case 0: return 0x00;
		case 15: return 0x06;
		case 1 + 2: return 0x07;
		case 8 + 1: return 0x08;
		case 4 + 8: return 0x09;
		case 2 + 4: return 0x0a;
		case 1: return 0x0b;
		case 8: return 0x0c;
		case 4: return 0x0d;
		case 2: return 0x0e;
		case 15 - 4: return 0x0f;
		case 15 - 2: return 0x10;
		case 15 - 1: return 0x11;
		case 15 - 8: return 0x12;
	}
	return -1; //two corners that are opposite to each other
}

//Only straight roads can go up and down; see "terrain_XX_YY" in trackedit.conf
bool canBeOnSlope(int item, int slope)
{
	static const std::map<int, std::vector<int>> items = {
		{0x07, {0x04, 0x0e, 0x18, 0x27, 0x3b, 0x62}},
		{0x08, {0x05, 0x0f, 0x19, 0x24, 0x38, 0x5f}},
		{0x09, {0x04, 0x0e, 0x18, 0x26, 0x3a, 0x61}},
		{0x0a, {0x05, 0x0f, 0x19, 0x25, 0x39, 0x60}}};
	if(item == 0) return true;
	const auto found = items.find(slope);
	return found != items.end() && std::find(found->second.begin(), found->second.end(), item) != found->second.end();
}

class CReader
{
public:
	CReader(const CBinBuffer &bytes, CTRKFile &track) : m_Bytes(bytes), m_Track(track) {}
	bool read();

private:
	const CBinBuffer &m_Bytes;
	CTRKFile &m_Track;
	std::map<unsigned int, int> m_Replacements; //tiles that the file itself describes

	unsigned int get(unsigned int pos, int length) const //0 behind the end
	{
		unsigned int ret = 0;
		for(int i = 0; i < length; i++)
			if(pos + i < m_Bytes.size()) ret |= (unsigned int)m_Bytes[pos + i] << (8 * i);
		return ret;
	}
	CTRKFile::STile &getSquare(int x, int y) { return m_Track.m_Track[y][x]; } //y = 0 is the north

	template <class F>
	void forChunks(F function) const;
	void readTiles();
	void readGround();
	void readHeights();
	void readObjects();
	void putLargeCorner(int x, int y, int item);
};

//Calls function(name, begin, length) for every one that is complete
template <class F>
void CReader::forChunks(F function) const
{
	unsigned int pos = HEADER_LENGTH + 2 * CELLS + 1 + CELLS + CORNERS;
	while(pos + CHUNK_HEADER <= m_Bytes.size())
	{
		CString name;
		for(int i = 0; i < 4; i++) name += char(m_Bytes[pos + i]);
		const unsigned int length = get(pos + 5, 4);
		pos += CHUNK_HEADER;
		if(length > m_Bytes.size() - pos) return;
		function(name, pos, length);
		pos += length;
	}
}

bool CReader::read()
{
	if(!isTR2(m_Bytes) || m_Bytes.size() < HEADER_LENGTH + 2 * CELLS + 1 + CELLS + CORNERS ||
		m_Bytes[6] != SIZE || m_Bytes[7] != SIZE)
	{
		printf("This isn't a track of Stunts Online, or it has an unknown size\n");
		return false;
	}
	m_Track = CTRKFile();
	m_Track.m_Skybox = m_Bytes[HEADER_LENGTH + 2 * CELLS];
	readTiles();
	readGround();
	readHeights();
	readObjects();
	return true;
}

/*
A corner with 3 x 3 squares begins and ends at the same places as one with 2 x 2 squares that has a straight road at both
ends.
*/
void CReader::putLargeCorner(int x, int y, int item)
{
	const int surface = item >= 0x1e ? 20 : item >= 0x14 ? 10 :
														   0;
	const int northSouth = 0x04 + surface, eastWest = 0x05 + surface;
	const int type = item - 0x0a - surface;
	const bool west = type == 1 || type == 3, north = type == 2 || type == 3; //where the ends of the road are

	for(int i = 0; i < 9; i++) getSquare(x + i % 3, y + i / 3).item = 0;
	const int cx = west ? x + 1 : x, cy = north ? y + 1 : y;
	getSquare(cx, cy).item = item;
	getSquare(cx + 1, cy).item = 0xff;
	getSquare(cx, cy + 1).item = 0xfe;
	getSquare(cx + 1, cy + 1).item = 0xfd;
	getSquare(west ? x + 2 : x, north ? y : y + 2).item = northSouth;
	getSquare(west ? x : x + 2, north ? y + 2 : y).item = eastWest;
}

void CReader::readTiles()
{
	//Roads with another surface: the number, the tile of the original that has the same shape, and the surface
	forChunks([this](const CString &name, unsigned int begin, unsigned int length)
		{
			if(name != "BLKS" || length < 2) return;
			const unsigned int number = std::min(get(begin + 1, 1), (length - 2) / 4);
			for(unsigned int i = 0; i < number; i++)
			{
				const int base = get(begin + 4 + 4 * i, 1);
				if(base > 0 && base <= LAST_ITEM) m_Replacements[get(begin + 2 + 4 * i, 2)] = base;
			} });

	std::vector<std::pair<int, int>> large;
	for(int i = 0; i < CELLS; i++)
	{
		const int x = i % SIZE, y = SIZE - 1 - i / SIZE;
		const unsigned int number = get(HEADER_LENGTH + 2 * i, 2);
		unsigned char &item = getSquare(x, y).item;
		if(number <= LAST_ITEM || (number >= FIRST_START && number <= LAST_FINISH) || (number >= FIRST_PART && number <= 0xff))
		{
			item = number;
			continue;
		}
		STR2Tile tile = getTR2Tile(number);
		if(const auto found = m_Replacements.find(number); found != m_Replacements.end()) tile = {found->second, false, false};
		if(tile.isLarge && (x > SIZE - 3 || y > SIZE - 3)) tile = STR2Tile();
		item = tile.item;
		if(tile.item == 0) m_Track.m_LeftOut.tiles++;
		else if(!tile.exact) m_Track.m_LeftOut.changedTiles++;
		if(tile.isLarge) large.push_back({x, y});
	}
	for(const auto &[x, y] : large) putLargeCorner(x, y, getSquare(x, y).item);
}

void CReader::readGround()
{
	int cold = 0, land = 0;
	bool other = false;
	for(int i = 0; i < CELLS; i++)
	{
		const SGround ground = getGround(get(HEADER_LENGTH + 2 * CELLS + 1 + i, 1));
		unsigned char &terrain = getSquare(i % SIZE, SIZE - 1 - i / SIZE).terrain;
		terrain = 0;
		if(ground.a == eWater) terrain = ground.corner < 0 ? 0x01 : 0x02 + ground.corner;
		for(eGround g : {ground.a, ground.b})
		{
			if(g == eWater) continue;
			land++;
			if(g == eSnow || g == eIce) cold++;
			other = other || g == eSand || g == eAsphalt;
		}
	}
	//The whole track is in winter here, or nothing of it
	m_Track.m_Winter = 2 * cold > land;
	m_Track.m_LeftOut.ground = other || (cold > 0 && cold < land);
}

void CReader::readHeights()
{
	bool high[SIZE + 1][SIZE + 1];
	for(int i = 0; i < CORNERS; i++)
	{
		const int height = get(HEADER_LENGTH + 2 * CELLS + 1 + CELLS + i, 1); //in half levels
		high[SIZE - i / (SIZE + 1)][i % (SIZE + 1)] = height >= 2;
		if(height != 0 && height != 2) m_Track.m_LeftOut.hills = true;
	}
	forChunks([this](const CString &name, unsigned int, unsigned int)
		{ if(name == "CLIF" || name == "CORN") m_Track.m_LeftOut.hills = true; });

	//Where the original has no tile for it, the land has to be low. That can change the squares around it.
	for(bool changed = true; changed;)
	{
		changed = false;
		for(int y = 0; y < SIZE; y++)
			for(int x = 0; x < SIZE; x++)
			{
				bool *const corners[] = {&high[y][x], &high[y][x + 1], &high[y + 1][x + 1], &high[y + 1][x]};
				int all = 0;
				for(int i = 0; i < 4; i++)
					if(*corners[i]) all |= 1 << i;
				if(all == 0) continue;
				const int slope = getSlope(all);
				const CTRKFile::STile &square = getSquare(x, y);
				if(square.terrain == 0 && slope >= 0 && (slope == 0x06 || canBeOnSlope(square.item, slope))) continue;
				for(bool *corner : corners) *corner = false;
				m_Track.m_LeftOut.hills = changed = true;
			}
	}
	for(int y = 0; y < SIZE; y++)
		for(int x = 0; x < SIZE; x++)
		{
			const int all = high[y][x] + 2 * high[y][x + 1] + 4 * high[y + 1][x + 1] + 8 * high[y + 1][x];
			if(all != 0) getSquare(x, y).terrain = getSlope(all);
		}
}

//Objects beside the grid move into the middle of the square, if nothing is there
void CReader::readObjects()
{
	forChunks([this](const CString &name, unsigned int begin, unsigned int length)
		{
			if(name == "CHKP" || (name == "LAPS" && get(begin, 1) > 1)) m_Track.m_LeftOut.rules = true;
			if(name != "SCN2" && name != "SCN3") return;
			const unsigned int size = name == "SCN2" ? 7 : 8;
			const unsigned int number = length < 2 ? 0 : std::min(get(begin, 2), (length - 2) / size);
			for(unsigned int i = 0; i < number; i++)
			{
				const unsigned int pos = begin + 2 + i * size;
				int item = get(pos, 2);
				const int x = get(pos + 2, 2) / UNITS, y = SIZE - 1 - int(get(pos + 4, 2) / UNITS);
				if(item >= 0x18e && item < 0x18f) item = 0x02; //a parked car
				const bool known = item == 0x02 || (item >= 0x97 && item <= 0xb2);
				if(item == 0x1d3 || item == 0x1d4) continue; //corners have signs here anyway
				if(!known || x >= SIZE || y < 0 || getSquare(x, y).item != 0 || (getSquare(x, y).terrain > 0x06))
				{
					m_Track.m_LeftOut.objects++;
					continue;
				}
				getSquare(x, y).item = item;
			} });
}

} //namespace

STR2Tile getTR2Tile(unsigned int number)
{
	if(number <= LAST_ITEM) return {int(number), true, false};
	for(const SGroup &g : groups)
		if(number >= g.first && number < g.first + 4 && g.items[number - g.first] != 0)
			return {g.items[number - g.first], g.exact, g.isLarge};
	return STR2Tile();
}

bool readTR2(const CBinBuffer &bytes, CTRKFile &track)
{
	return CReader(bytes, track).read();
}
