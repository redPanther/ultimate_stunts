/***************************************************************************
                          importtest.cpp  -  Importing tracks of the original Stunts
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

/*
Without files: makes a track and a zip archive, and imports them.
With files: imports them, and lets a computer player drive there.
*/

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <functional>
#include <set>
#include <zlib.h>

#include "aiplayercar.h"
#include "car.h"
#include "cfile.h"
#include "collisionface.h"
#include "datafile.h"
#include "edittrack.h"
#include "headlessgame.h"
#include "hiscorefile.h"
#include "lconfig.h"
#include "material.h"
#include "tilemodel.h"
#include "rulecontrol.h"
#include "trackgenerator.h"
#include "trackimport.h"
#include "usmisc.h"
#include "usmacros.h"
#include "zipfile.h"

class CImportManagerForTest : public CDataManager
{
protected:
	CDataObject *createObject(const CString &filename, const CParamList &plist, CDataObject::eDataType type) override
	{
		if(type == CDataObject::eMaterial) return new CMaterial(this);
		if(type == CDataObject::eTileModel) return new CTileModel(this);
		return CDataManager::createObject(filename, plist, type);
	}
};

static bool failed = false;

static void check(bool ok, const char *what)
{
	fprintf(stderr, "%s: %s\n", ok ? "ok" : "FAIL", what);
	if(!ok) failed = true;
}

//The height of the ground at a place of the track, without the surface of the water. Only what is at most as high as the land.
static float getGround(CEditTrack &track, CDataManager &manager, float px, float pz)
{
	const int x = int(0.5 + px / TILESIZE), z = int(0.5 + pz / TILESIZE);
	float ret = -1000.0;
	for(int h = 0; h < track.m_H; h++)
	{
		const STile &tile = track.m_Track[h + track.m_H * (z + track.m_W * x)];
		if(tile.m_Model == 0) break;
		CVector r(px - x * TILESIZE, 0.0, pz - z * TILESIZE);
		for(int i = 0; i < ((4 - tile.m_R) & 3); i++) r = CVector(r.z, 0.0, -r.x);
		for(const CCollisionFace &face : ((CTileModel *)manager.getObject(CDataObject::eTileModel, tile.m_Model))->m_Faces)
		{
			if(!face.isSurface || face.nor.y < 0.3) continue;
			r.y = (face.d - r.x * face.nor.x - r.z * face.nor.z) / face.nor.y;
			const float height = r.y + tile.m_Z * VERTSIZE;
			if(height < 1.0 && face.isInside(r)) ret = std::max(ret, height);
		}
	}
	return ret;
}

//Every lake has shores: the ground goes on at every side of every tile
static void checkShores(const CTRKFile &trk, const char *what, bool allKinds)
{
	CImportManagerForTest manager;
	CEditTrack track(&manager);
	track.import(trk);
	int wet = 0, gaps = 0;
	std::set<CString> kinds;
	for(int x = 0; x < track.m_L; x++)
		for(int z = 0; z < track.m_W; z++)
		{
			const STile &tile = track.m_Track[track.m_H * (z + track.m_W * x)];
			const CString file = manager.getObject(CDataObject::eTileModel, tile.m_Model)->getFilename();
			if(file.inStr("tiles/water") != 0) continue;
			wet++;
			kinds.insert(file);
			for(int side = 0; side < 4; side++)
				for(float along : {-29.0, -20.0, -7.0, 7.0, 20.0, 29.0})
				{
					const float out = side < 2 ? 1.0 : -1.0;
					const CVector place = side & 1 ? CVector(out * 30.0, 0.0, along) : CVector(along, 0.0, out * 30.0);
					const CVector inside = CVector(x * TILESIZE, 0.0, z * TILESIZE) + 0.999 * place, outside = inside + 0.002 * place;
					const int ox = int(0.5 + outside.x / TILESIZE + 1.0) - 1, oz = int(0.5 + outside.z / TILESIZE + 1.0) - 1;
					if(ox < 0 || oz < 0 || ox >= track.m_L || oz >= track.m_W) continue;
					if(fabs(getGround(track, manager, inside.x, inside.z) - getGround(track, manager, outside.x, outside.z)) > 0.2) gaps++;
				}
		}
	fprintf(stderr, "     %d tiles with water of %d kinds, %d gaps\n", wet, int(kinds.size()), gaps);
	check(wet > 0 && gaps == 0 && (!allKinds || kinds.size() == 11), what);
}

static CBinBuffer makeTrack(bool complete);

static void checkLakes()
{
	CBinBuffer data = makeTrack(true);
	//A lake with its corners, an island, narrow water in all directions, and single tiles
	const char *lakes[] = {
		"...........#..................",
		".411115..#####..#...#.#.......",
		".111111....#....##..##........",
		".111111....#.....#...#..#.....",
		".11.111....#.............##...",
		".111111....#..#####.....#.....",
		".311112....#...#.#............",
		"...............#.#....1111....",
		".....#.........###....1111....",
		"......................1111####",
		"....####..............1111....",
		"..............................",
		".#######......................",
		".#######......................",
		".##.####......................",
		".#######......................",
		".####.##......................",
		".#######......................",
		".#######......................"};
	for(int row = 0; row < 19; row++)
		for(int x = 0; x < 30; x++)
		{
			const char c = lakes[row][x];
			data[901 + 30 * row + x] = c == '.' ? 0 : c == '#' ? 1 :
																 c - '0';
		}
	CTRKFile trk;
	check(trk.load(data), "loads a track with lakes");
	checkShores(trk, "every lake has shores", true);
}

//Corkscrews, loopings and wide corners are larger than one tile. None of their parts may get lost in a lake.
static void checkLargeItems()
{
	const auto getTiles = [](const CBinBuffer &data)
	{
		CTRKFile trk;
		trk.load(data);
		CImportManagerForTest manager;
		CEditTrack track(&manager);
		track.import(trk);
		//Roads on a causeway are the same ones without grass, and one layer higher
		std::vector<CString> tiles(track.m_L * track.m_W);
		for(unsigned int i = 0; i < track.m_Track.size(); i++)
		{
			const STile &t = track.m_Track[i];
			CString file = manager.getObject(CDataObject::eTileModel, t.m_Model)->getFilename();
			if(file == "tiles/empty.conf" || file == "tiles/horiz.conf" || file.inStr("tiles/water") == 0) continue;
			const int causeway = file.inStr("-causeway");
			if(causeway >= 0) file = file.mid(0, causeway) + ".conf";
			tiles[i / track.m_H] += file + "/" + int(t.m_R) + "/" + int(t.m_Z) + " ";
		}
		return tiles;
	};

	CBinBuffer data = makeTrack(true);
	const int items[] = {0x55, 0x56, 0x40, 0x41, 0x34, 0x35, 0x36, 0x37, 0x3c, 0x69, 0x75, 0x79};
	for(int i = 0; i < 12; i++)
	{
		//The items have the lowest row first. 0xfd - 0xff: this tile belongs to the large item beside it
		const int pos = 30 * (22 - 4 * (i / 6)) + 2 + 4 * (i % 6);
		data[pos] = items[i];
		data[pos + 1] = 0xfd;
		data[pos - 30] = 0xfe;
		data[pos - 29] = 0xff;
	}
	const std::vector<CString> onLand = getTiles(data);
	for(int i = 0; i < 900; i++) data[901 + i] = 1;
	const std::vector<CString> inLake = getTiles(data);
	int parts = 0, lost = 0;
	for(unsigned int i = 0; i < onLand.size(); i++)
	{
		if(onLand[i] != "") parts++;
		if(onLand[i] != inLake[i]) lost++;
	}
	fprintf(stderr, "     %d places with parts, %d changed in the lake\n", parts, lost);
	check(parts > 35 && lost == 0, "large items are complete in a lake");
}

//A road through a lake has water directly beside it
static void checkCauseways()
{
	//From left to right through a lake of ten tiles, and a short one with a tree beside the road
	CBinBuffer data = makeTrack(true);
	for(int i = 0; i < 900; i++) data[i] = data[901 + i] = 0;
	data[0] = 0x01;
	const int row = 12;
	for(int x = 0; x < 30; x++)
	{
		data[30 * (29 - row) + x] = 0x05;
		for(int z = row - 2; z <= row + 2; z++)
			if((x >= 5 && x < 15) || (x >= 20 && x < 24)) data[901 + 30 * z + x] = 0x01;
	}
	data[30 * (29 - row) + 11] = 0x0b; //a large corner
	data[30 * (29 - row - 1) + 21] = 0x97; //a tree
	CTRKFile trk;
	trk.load(data);
	checkShores(trk, "the ground goes on at causeways", false);

	//A bridge over the water, without ground
	data[30 * (29 - row) + 7] = 0x39;
	data[30 * (29 - row) + 8] = 0x68;
	data[30 * (29 - row) + 9] = 0x38;
	trk.load(data);

	CImportManagerForTest manager;
	CEditTrack track(&manager);
	track.import(trk);
	CString kinds;
	bool ok = true;
	for(int x = 0; x < 30; x++)
	{
		const STile *tiles = &track.m_Track[track.m_H * (row + track.m_W * x)];
		const CString file = manager.getObject(CDataObject::eTileModel, tiles[0].m_Model)->getFilename();
		const bool end = file == "tiles/watercausewayend.conf", middle = file == "tiles/watercauseway.conf";
		kinds += end ? "e" : middle        ? "c" :
			file.inStr("tiles/water") == 0 ? "~" :
											 ".";
		if(!end && !middle) continue;
		if(manager.getObject(CDataObject::eTileModel, tiles[1].m_Model)->getFilename().inStr("-causeway") < 0) ok = false;
		for(float along : {-29.9, -15.0, 0.0, 15.0, 29.9})
			for(float side : {-1.0, 1.0})
			{
				const float px = x * TILESIZE + along, pz = row * TILESIZE;
				if(getGround(track, manager, px, pz + 5.0 * side) < -0.01) ok = false; //also below a ramp
				if(fabs(getGround(track, manager, px, pz + 9.0 * side)) > 0.01) ok = false;
				if(middle && getGround(track, manager, px, pz + 14.0 * side) > -3.0) ok = false;
			}
	}
	fprintf(stderr, "     %s\n", kinds.c_str());
	check(kinds == ".....ecc~ce..ee.......ee......", "causeways in the water, and land below corners and beside trees");
	check(ok, "the road has land on both sides, and then water");
}

static int importFiles(int argc, char *argv[])
{
	for(int i = 2; i < argc; i++)
		for(const SStuntsTrack &t : readStuntsTracks(argv[i]))
		{
			CString file = CString("tracks/") + t.name + ".track";
			bool ok = importStuntsTrack(t.file, file);
			fprintf(stderr, "%s: %s", t.name.c_str(), ok ? "imported" : "no way to a finish");
			const CTRKFile::SLeftOut &left = t.file.m_LeftOut;
			if(!left.isEmpty())
				fprintf(stderr, " (left out: %d tiles, %d changed, %d objects, hills %d, ground %d, rules %d)",
					left.tiles, left.changedTiles, left.objects, left.hills, left.ground, left.rules);
			if(ok && getenv("NO_DRIVING") == nullptr) fprintf(stderr, ", computer player %.1f s", CTrackGenerator::test(file, 400.0));
			fprintf(stderr, "\n");
		}
	return 0;
}

//A rectangle; the first row is the southern one
static CBinBuffer makeTrack(bool withFinish)
{
	CBinBuffer ret;
	ret.resize(1802, 0);
	auto put = [&ret](int x, int row, int item)
	{ ret[30 * row + x] = item; };
	for(int x = 11; x < 20; x++)
	{
		put(x, 10, 0x05);
		put(x, 20, 0x05);
	}
	for(int row = 11; row < 20; row++)
	{
		put(10, row, 0x04);
		put(20, row, 0x04);
	}
	put(10, 10, 0x08);
	put(20, 10, 0x09);
	put(10, 20, 0x06);
	if(withFinish) put(20, 20, 0x07); //without it, the road leads out of the area
	put(10, 15, 0x01);
	put(29, 29, 0x0a); //a large corner that doesn't fit
	ret[900] = 2;
	return ret;
}

static void append(CBinBuffer &b, unsigned int value, int bytes)
{
	for(int i = 0; i < bytes; i++) b.push_back(i < 4 ? (value >> (8 * i)) & 0xff : 0);
}

static CBinBuffer makeZip(const CString &name, const CBinBuffer &data, bool compress)
{
	CBinBuffer packed = data;
	if(compress)
	{
		z_stream stream = {};
		deflateInit2(&stream, 9, Z_DEFLATED, -MAX_WBITS, 8, Z_DEFAULT_STRATEGY);
		packed.resize(deflateBound(&stream, data.size()));
		stream.next_in = const_cast<Bytef *>(data.data());
		stream.avail_in = data.size();
		stream.next_out = packed.data();
		stream.avail_out = packed.size();
		deflate(&stream, Z_FINISH);
		packed.resize(stream.total_out);
		deflateEnd(&stream);
	}

	CBinBuffer common; //of both headers
	append(common, 0, 2);
	append(common, compress ? 8 : 0, 2);
	append(common, 0, 4);
	append(common, crc32(0, data.data(), data.size()), 4);
	append(common, packed.size(), 4);
	append(common, data.size(), 4);
	append(common, name.length(), 2);
	append(common, 0, 2);

	CBinBuffer ret;
	auto add = [&ret](const CBinBuffer &b)
	{ ret.insert(ret.end(), b.begin(), b.end()); };
	append(ret, 0x04034b50, 4);
	append(ret, 20, 2);
	add(common);
	for(unsigned int i = 0; i < name.length(); i++) ret.push_back(name[i]);
	add(packed);
	unsigned int start = ret.size();
	append(ret, 0x02014b50, 4);
	append(ret, 20, 2);
	append(ret, 20, 2);
	add(common);
	append(ret, 0, 10);
	append(ret, 0, 4);
	for(unsigned int i = 0; i < name.length(); i++) ret.push_back(name[i]);
	unsigned int size = ret.size() - start;
	append(ret, 0x06054b50, 4);
	append(ret, 0, 4);
	append(ret, 1, 2);
	append(ret, 1, 2);
	append(ret, size, 4);
	append(ret, start, 4);
	append(ret, 7, 2);
	for(char c : {'c', 'o', 'm', 'm', 'e', 'n', 't'}) ret.push_back(c);
	return ret;
}

static std::vector<SStuntsTrack> read(const CString &name, const CBinBuffer &data)
{
	{
		CFile f(name, true);
		f.writeBytes(data);
	}
	return readStuntsTracks(name);
}

//One entry of a .hig file
static CBinBuffer makeTime(const char *name, const char *car, unsigned int time)
{
	CBinBuffer ret;
	ret.resize(52, 0);
	for(int i = 0; name[i] != 0; i++) ret[i] = name[i];
	for(int i = 0; car[i] != 0; i++) ret[17 + i] = car[i];
	ret[50] = time & 0xff;
	ret[51] = time >> 8;
	return ret;
}

static void testTimes(const CBinBuffer &track)
{
	CBinBuffer hig;
	hig += makeTime("Zak McKracken", "Porsche/March INDY", 951);
	hig += makeTime("J\x81rgen", "Ferrari GTO", 1300);
	hig += makeTime("", "no name", 1400);
	hig += makeTime("no time", "x", 0);
	for(int i = 0; i < 3; i++) hig += makeTime(".................", "....................", 0xffff);
	const CHiscore times = readStuntsTimes(hig);
	check(times.size() == 3, "times of the original, without the unused ones");
	if(times.size() != 3) return;
	check(times[0].name == "Zak McKracken" && times[0].carname == "Porsche/March INDY" && std::fabs(times[0].time - 47.55) < 0.001, "driver, car and time");
	check(times[1].name == "J\xc3\xbcrgen" && std::fabs(times[1].time - 65.0) < 0.001, "characters of DOS");
	check(times[2].name == "?" && times[2].carname == "no name", "a driver without a name");
	CBinBuffer wrong = hig;
	wrong.resize(363);
	check(readStuntsTimes(wrong).empty() && readStuntsTimes(CBinBuffer()).empty(), "a file with a wrong size");
	srand(3);
	for(int i = 0; i < 500; i++)
	{
		for(unsigned char &c : wrong) c = rand() % 256;
		wrong.resize(364);
		readStuntsTimes(wrong);
	}

	//The file next to the track, in the same folder of the archive
	const CBinBuffer zip = writeZip({{"a/ONE.TRK", track}, {"a/one.hig", hig}, {"b/ONE.HIG", CBinBuffer()}, {"b/TWO.TRK", makeTrack(false)}});
	std::vector<SStuntsTrack> tracks = read("times.zip", zip);
	check(tracks.size() == 2 && tracks[0].times.size() == 3 && tracks[1].times.empty(), "times in an archive");
	{
		CFile f("Single.HIG", true);
		f.writeBytes(hig);
	}
	tracks = read("Single.TRK", track);
	check(tracks.size() == 1 && tracks[0].times.size() == 3, "times next to a track");

	const CString file = "tracks/timestest.track", saved = "tracks/timestest" ORIGINAL_TIMES ".high";
	deleteDataFile(saved);
	importStuntsTimes(CHiscore(), file);
	check(!dataFileExists(saved, true), "no file without times");
	importStuntsTimes(times, file);
	importStuntsTimes(times, file);
	const CHiscore loaded = CHiscoreFile(file, ORIGINAL_TIMES).getEntries();
	check(loaded.size() == 3 && loaded[0].name == "Zak McKracken" && std::fabs(loaded[1].time - 65.0) < 0.01, "saved once");
	check(CHiscoreFile(file).getEntries().empty(), "separate from the results of this game");
	deleteDataFile(saved);
}

//How much the nose of a car moves up and down while it drives up a spiral, in degrees; negative if it never gets there
static float getSpiralRocking()
{
	CBinBuffer data = makeTrack(true);
	data[30 * 15 + 10] = 0xb3; //the start in the other direction, so that the spiral comes before the ramp
	const std::array<int, 3> items[] = {{20, 15, 0x75}, {21, 15, 0xff}, {20, 14, 0xfe}, {21, 14, 0xfd}, {20, 16, 0x3b}};
	for(const std::array<int, 3> &i : items) data[30 * i[1] + i[0]] = i[2];
	CTRKFile file;
	if(!file.load(data) || !importStuntsTrack(file, "tracks/spiral.track")) return -1.0;

	CWorld *oldWorld = theWorld;
	float lowest = 90.0, highest = -90.0;
	{
		CHeadlessGame game;
		game.m_Demo = true;
		game.initLocalGame("tracks/spiral.track");
		CAIPlayerCar player;
		CObjectChoice choice;
		choice.m_Filename = "cars/ferrarispider.conf";
		choice.m_PlayerName = "test";
		if(game.addPlayer(&player, choice) && game.readyAndLoad())
		{
			game.setStartTime();
			const CCar *car = (const CCar *)theWorld->getMovingObject(player.m_MovingObjectId);
			while(theWorld->m_LastTime < 100.0 && car->m_Position.y < 0.9 * VERTSIZE && game.step(0.02))
			{
				if(car->m_Position.y < 0.2 * VERTSIZE) continue;
				const float pitch = 57.2958 * asinf((car->m_OrientationMatrix * CVector(0, 0, -1)).y);
				lowest = std::min(lowest, pitch);
				highest = std::max(highest, pitch);
			}
			game.stopGame(false);
		}
	}
	theWorld = oldWorld;
	printf("Pitch in the spiral: %.1f to %.1f degrees\n", lowest, highest);
	return highest - lowest;
}

//Lets a fast car drive, and calls the function after every step on a tile with this name
static void driveOver(const CString &trackFile, const CString &tileName, float maxTime, const std::function<void(const CCar &car, bool first)> &f)
{
	CWorld *oldWorld = theWorld;
	{
		CHeadlessGame game;
		game.m_Demo = true;
		game.initLocalGame(trackFile);
		CAIPlayerCar player;
		CObjectChoice choice;
		choice.m_Filename = "cars/f1.conf";
		choice.m_PlayerName = "test";
		if(game.addPlayer(&player, choice) && game.readyAndLoad())
		{
			game.setStartTime();
			const CTrack *track = theWorld->getTrack();
			const CCar *car = (const CCar *)theWorld->getMovingObject(player.m_MovingObjectId);
			bool wasThere = false;
			while(theWorld->m_LastTime < maxTime && game.step(0.02))
			{
				const int x = int(floorf(car->m_Position.x / TILESIZE + 0.5)), z = int(floorf(car->m_Position.z / TILESIZE + 0.5));
				bool there = false;
				if(x >= 0 && z >= 0 && x < track->m_L && z < track->m_W)
					for(int h = 0; h < track->m_H; h++)
					{
						const STile &tile = track->m_Track[h + track->m_H * (z + track->m_W * x)];
						if(tile.m_Model > 0 && theWorld->getTileModel(tile.m_Model)->getFilename().inStr(tileName) >= 0) there = true;
					}
				if(there) f(*car, !wasThere);
				wasThere = there;
			}
			game.stopGame(false);
		}
	}
	theWorld = oldWorld;
}

//How fast the nose of a car moves up and down in a banked corner, in degrees/s; negative if it never gets there
static float getBankedShaking()
{
	double sum = 0.0;
	int number = 0;
	float last = 0.0;
	driveOver("tracks/stuntpark.track", "bankedcorner", 60.0, [&](const CCar &car, bool first)
		{
		const float pitch = 57.2958 * asinf((car.m_OrientationMatrix * CVector(0, 0, -1)).y);
		if(!first)
		{
			sum += (pitch - last) * (pitch - last) / (0.02 * 0.02);
			number++;
		}
		last = pitch; });
	if(number == 0) return -1.0;
	const float ret = sqrt(sum / number);
	printf("Shaking in the banked corner: %.1f degrees/s\n", ret);
	return ret;
}

//How much the speed changes with which a car turns in a looping, from one step to the next one, in degrees/s
static float getLoopingShaking()
{
	double sum = 0.0;
	int number = 0, steps = 0;
	float lastSpeed = 0.0;
	CVector last;
	driveOver("tracks/hill.track", "looping-bottom", 90.0, [&](const CCar &car, bool first)
		{
		const CVector direction = car.m_OrientationMatrix * CVector(0, 0, -1);
		const float speed = 57.2958 * (direction - last).abs() / 0.02;
		last = direction;
		steps = first ? 0 : steps + 1;
		if(steps > 1 && car.m_Position.y > 1.0) //not on the flat road before it
		{
			sum += (speed - lastSpeed) * (speed - lastSpeed);
			number++;
		}
		lastSpeed = speed; });
	if(number == 0) return -1.0;
	const float ret = sqrt(sum / number);
	printf("Shaking in the looping: %.1f degrees/s\n", ret);
	return ret;
}

//The same track as a file of Stunts Online
static CBinBuffer makeTR2(const CBinBuffer &trk)
{
	CBinBuffer ret;
	for(char c : {'S', 'T', 'R', '2'}) ret.push_back(c);
	append(ret, 44, 2);
	append(ret, 30, 1);
	append(ret, 30, 1);
	append(ret, 225, 2);
	append(ret, 0, 4); //size of the file
	for(int i = 0; i < 900; i++) append(ret, trk[i], 2);
	ret.push_back(trk[900]);
	for(int row = 0; row < 30; row++)
		for(int x = 0; x < 30; x++) ret.push_back(trk[901 + 30 * (29 - row) + x]);
	ret.resize(ret.size() + 31 * 31, 0);
	return ret;
}

static void addChunk(CBinBuffer &b, const char *name, const std::vector<std::pair<int, int>> &values) //value, bytes
{
	int length = 0;
	for(const auto &v : values) length += v.second;
	for(int i = 0; i < 4; i++) b.push_back(name[i]);
	append(b, 1, 1);
	append(b, length, 4);
	for(const auto &[value, bytes] : values) append(b, value, bytes);
}

static void testStuntsOnline()
{
	const int TILES = 14, GROUND = 1815, HEIGHTS = 2715;
	const CBinBuffer trk = makeTrack(true);
	CTRKFile original, file;
	auto isSame = [&original, &file]()
	{
		bool ret = original.m_Skybox == file.m_Skybox;
		for(int y = 0; y < 30; y++)
			for(int x = 0; x < 30; x++)
				ret = ret && original.m_Track[y][x].item == file.m_Track[y][x].item && original.m_Track[y][x].terrain == file.m_Track[y][x].terrain;
		return ret;
	};
	CBinBuffer same = trk;
	for(int i = 0; i < 3; i++) same[901 + 30 * 2 + i] = 1 + i; //water
	check(original.load(same) && file.load(makeTR2(same)) && isSame() && file.m_LeftOut.isEmpty(), "a simple track is the same as a .trk file");

	//x, and row from the south
	auto item = [&file](int x, int row) -> int
	{ return file.m_Track[29 - row][x].item; };
	auto terrain = [&file](int x, int row) -> int
	{ return file.m_Track[29 - row][x].terrain; };
	CBinBuffer data = makeTR2(trk);
	auto put = [&data](int x, int row, int number)
	{ data[14 + 2 * (30 * row + x)] = number & 0xff; data[15 + 2 * (30 * row + x)] = number >> 8; };
	auto putLarge = [&put](int x, int row, int number)
	{
		for(int i = 0; i < 9; i++) put(x + i % 3, row - i / 3, i == 0 ? number : i < 3 ? 0xff :
				i % 3 == 0                                                             ? 0xfe :
																						 0xfd);
	};

	//A large corner instead of the one in the north west, and a tile that the file describes
	for(int x = 10; x < 13; x++)
		for(int row = 18; row < 21; row++) put(x, row, 0);
	putLarge(10, 20, 0x108);
	put(15, 20, 0x133);
	addChunk(data, "BLKS", {{1, 1}, {1, 1}, {0x133, 2}, {0x05, 1}, {2, 1}});
	check(file.load(data) && item(10, 20) == 0x0a && item(12, 20) == 0x05 && item(10, 18) == 0x04 && item(15, 20) == 0x05, "a large corner, and a described tile");
	check(file.m_LeftOut.changedTiles == 2 && file.m_LeftOut.tiles == 0, "they are counted");
	check(importStuntsTrack(file, "tracks/online.track") && CTrackGenerator::test("tracks/online.track", 300.0) > 0.0, "a computer player reaches the finish");

	//A start that isn't a finish, and a finish in the south, on the way to the west
	data = makeTR2(trk);
	put(10, 15, 0xe2);
	put(15, 10, 0xf1);
	check(file.load(data) && importStuntsTrack(file, "tracks/online.track") && CTrackGenerator::test("tracks/online.track", 300.0) > 0.0, "a separate finish");
	put(15, 10, 0x05);
	check(file.load(data) && !importStuntsTrack(file, "tracks/online.track"), "a start alone isn't a finish");

	//The rotations of an elevated corner have another order than in the original
	data = makeTR2(trk);
	for(int i = 0; i < 4; i++) put(1 + 3 * i, 25, 0x1bf + i);
	check(file.load(data) && item(1, 25) == 0x69 && item(4, 25) == 0x6a && item(7, 25) == 0x6c && item(10, 25) == 0x6b, "turned tiles");

	//Ground: snow nearly everywhere, and a lake
	data = makeTR2(trk);
	for(int i = 0; i < 900; i++) data[GROUND + i] = 0x0f;
	data[GROUND + 30 * 3 + 4] = 0x1a; //water and snow
	check(file.load(data) && file.m_Winter && !file.m_LeftOut.ground && terrain(4, 3) == 0x03 && terrain(5, 3) == 0, "a winter track with water");
	data[GROUND] = 0x06;
	check(file.load(data) && file.m_LeftOut.ground, "sand is left out");

	//A hill of 2 x 2 squares, one below a straight road, and one below a corner
	data = makeTR2(trk);
	auto raise = [&data](int x, int row, int height)
	{ data[HEIGHTS + 31 * row + x] = height; };
	for(int i = 0; i < 9; i++) raise(3 + i % 3, 3 + i / 3, 2);
	check(file.load(data) && terrain(3, 3) == 0x06 && terrain(4, 4) == 0x06 && terrain(3, 5) == 0x09 && terrain(2, 3) == 0x0a && terrain(5, 5) == 0x0c &&
			file.m_LeftOut.isEmpty(),
		"a hill");
	for(int x = 9; x <= 12; x++)
		for(int row = 12; row <= 13; row++) raise(x, row, 2);
	check(file.load(data) && terrain(10, 12) == 0x06 && terrain(10, 13) == 0x09 && item(10, 13) == 0x04 && !file.m_LeftOut.hills, "a road goes over a hill");
	check(importStuntsTrack(file, "tracks/online.track") && CTrackGenerator::test("tracks/online.track", 300.0) > 0.0, "and a computer player too");
	raise(20, 20, 2);
	check(file.load(data) && terrain(20, 20) == 0 && terrain(3, 3) == 0x06 && file.m_LeftOut.hills, "the land below a corner is flat");

	//Objects: a tree, another one at the same place, one on the road, and something unknown
	data = makeTR2(trk);
	addChunk(data, "SCN3", {{4, 2}, {0x99, 2}, {2 * 1024 + 900, 2}, {1 * 1024, 2}, {3, 1}, {0, 1}, {0x99, 2}, {2 * 1024, 2}, {1 * 1024, 2}, {3, 1}, {0, 1}, {0x99, 2}, {12 * 1024, 2}, {10 * 1024, 2}, {3, 1}, {0, 1}, {0x114, 2}, {0, 2}, {0, 2}, {3, 1}, {0, 1}});
	check(file.load(data) && item(2, 1) == 0x99 && item(12, 10) == 0x05 && file.m_LeftOut.objects == 3, "objects");
	check(read("online.zip", writeZip({{"a/ONE.TR2", data}, {"b/two.trk", trk}})).size() == 2, "in an archive");

	//Damaged files
	srand(2);
	bool complete = true;
	for(unsigned int i = 0; i < data.size(); i += 5)
	{
		CBinBuffer part = data;
		part.resize(i);
		if(file.load(part) != (i >= HEIGHTS + 31u * 31)) complete = false;
	}
	check(complete, "incomplete files");
	for(int i = 0; i < 100; i++)
	{
		CBinBuffer noise = data;
		const unsigned int first = i % 3 == 0 ? HEIGHTS + 31 * 31 : TILES;
		for(int k = 0; k < (i % 2 ? 20 : 3000); k++) noise[first + rand() % (noise.size() - first)] = rand() % 256;
		for(int k = 0; k < 900 && i % 3 == 1; k++) noise[TILES + 2 * k + 1] = rand() % 3;
		if(!file.load(noise)) continue;
		for(const auto &row : file.m_Track)
			for(const CTRKFile::STile &t : row) complete = complete && t.terrain <= 0x12;
		importStuntsTrack(file, "tracks/noise.track");
	}
	check(complete, "random files");
}

int main(int argc, char *argv[])
{
	shared_main(argc, argv);
	if(argc > 2) return importFiles(argc, argv);

	const CBinBuffer good = makeTrack(true);
	testTimes(good);
	std::vector<SStuntsTrack> tracks = read("My Track.TRK", good);
	check(tracks.size() == 1 && tracks[0].name == "My Track", "a .trk file");
	if(tracks.size() == 1)
	{
		bool ok = importStuntsTrack(tracks[0].file, "tracks/imported.track");
		check(ok, "importing it");
		check(ok && CTrackGenerator::test("tracks/imported.track", 300.0) > 0.0, "a computer player reaches the finish");
	}

	for(bool compress : {false, true})
	{
		CBinBuffer zip = makeZip("folder/../ZCT1.TRK", good, compress);
		tracks = read("test.zip", zip);
		check(tracks.size() == 1 && tracks[0].name == "ZCT1", compress ? "a compressed archive" : "an archive");

		//Every kind of damage must be harmless
		for(unsigned int i = 0; i < zip.size(); i += 7)
		{
			CBinBuffer damaged = zip;
			damaged[i] ^= 0xff;
			for(const SZipEntry &e : readZip(damaged, ".trk", 65536))
				if(e.data != good) check(false, "damaged data is recognised");
			damaged.resize(i);
			if(i < zip.size() - 7 && !readZip(damaged, ".trk", 65536).empty()) check(false, "an incomplete archive is recognised");
		}
	}

	{
		//A large collection, with the same name in two folders
		CBinBuffer other = good;
		other[0] = 'x'; //of the name of the driver etc., not important here
		other[1801] ^= 1;
		std::vector<SZipEntry> entries = {{"a/ONE.TRK", good}, {"b/one.trk", good}, {"c/One.trk", other}};
		for(int i = 0; i < 2500; i++) entries.push_back({CString("many/T") + i + ".trk", good});
		tracks = read("many.zip", writeZip(entries));
		check(tracks.size() == 2502 && tracks[0].name == "ONE" && tracks[1].name == "One_2", "a large collection");
	}

	{
		//At the split, straight on leads back to the road, and only the way to the side to the finish
		CBinBuffer split = makeTrack(true);
		auto put = [&split](int x, int row, int item)
		{ split[30 * row + x] = item; };
		for(int x = 11; x < 20; x++)
		{
			put(x, 10, 0);
			put(x, 13, 0x05);
		}
		for(int row = 10; row < 13; row++) put(10, row, 0);
		put(20, 13, 0x51);
		put(10, 13, 0x08);
		put(20, 10, 0x08);
		for(int x = 21; x < 25; x++) put(x, 10, 0x05);
		put(25, 10, 0x09);
		for(int row = 11; row < 25; row++) put(25, row, 0x04);
		put(25, 25, 0x07);
		for(int x = 16; x < 25; x++) put(x, 25, 0x05);
		put(15, 25, 0x06);
		for(int row = 21; row < 25; row++) put(15, row, 0x04);
		put(15, 20, 0x50);
		CTRKFile file;
		const bool ok = file.load(split) && importStuntsTrack(file, "tracks/split.track");
		check(ok, "the finish is on a side road");
		check(ok && CTrackGenerator::test("tracks/split.track", 300.0) > 0.0, "a computer player finds it");
	}
	{
		//The computer players have to know the whole way, but the original only has the tiles on the ground
		auto drive = [](const std::vector<std::array<int, 3>> &items, const char *what)
		{
			CBinBuffer data = makeTrack(true);
			for(const std::array<int, 3> &i : items) data[30 * i[1] + i[0]] = i[2];
			CTRKFile file;
			const bool ok = file.load(data) && importStuntsTrack(file, "tracks/parts.track");
			check(ok && CTrackGenerator::test("tracks/parts.track", 300.0) > 0.0, what);
		};
		drive({{14, 10, 0x41}, {15, 10, 0xff}}, "a computer player drives through a looping");
		drive({{20, 15, 0x75}, {21, 15, 0xff}, {20, 14, 0xfe}, {21, 14, 0xfd}, {20, 16, 0x3b}}, "up a spiral, and down a ramp");
		const float rocking = getSpiralRocking();
		check(rocking >= 0.0 && rocking < 1.0, "a car doesn't rock in a spiral");
		const float shaking = getBankedShaking();
		check(shaking >= 0.0 && shaking < 5.0, "a car isn't shaken in a banked corner");
		const float loopingShaking = getLoopingShaking();
		check(loopingShaking >= 0.0 && loopingShaking < 15.0, "a car isn't shaken in a looping");
		drive({{14, 10, 0x70}, {15, 10, 0x72}}, "past an obstacle that ends directly after its beginning");
	}
	{
		//Exactly between two faces, there is no hole
		CCollisionFace left, right;
		left.nor = right.nor = CVector(0, 1, 0);
		for(const CVector &v : {CVector(0, 0, -30), CVector(-7.5, 0, 30), CVector(0, 0, 30)}) left.push_back(v);
		for(const CVector &v : {CVector(0, 0, -30), CVector(0, 0, 30), CVector(7.5, 0, -30)}) right.push_back(v);
		bool closed = true;
		for(float z = -29.99; z < 30.0; z += 0.01)
			for(float x : {-0.0001f, 0.0f, 0.0001f})
				if(!left.isInside(CVector(x, 0, z)) && !right.isInside(CVector(x, 0, z))) closed = false;
		check(closed, "no hole between two faces");
		check(!left.isInside(CVector(0.1, 0, 0)) && !right.isInside(CVector(-0.1, 0, 0)) && !right.isInside(CVector(0, 0, 31)) && left.isInside(CVector(-1, 0, 0)), "but outside of them");
	}

	{
		//Two routes that start on each other, and one that is the way out
		auto makeRoute = [](int row, int length, int startRoute, int startTile, int finishRoute, int finishTile)
		{
			CTrack::CRoute r;
			for(int i = 0; i < length; i++)
			{
				CTrack::CCheckpoint c;
				c.x = i;
				c.y = 0;
				c.z = row;
				r.push_back(c);
			}
			r.startRoute = startRoute;
			r.startTile = startTile;
			r.finishRoute = finishRoute;
			r.finishTile = finishTile;
			return r;
		};
		std::vector<CTrack::CRoute> routes = {makeRoute(0, 9, 0, 0, 0, 0), makeRoute(1, 5, 2, 2, 0, 5), makeRoute(2, 5, 1, 2, 0, 6), makeRoute(3, 4, 0, 1, 1, 1)};
		CRuleControl::SRoutePos from, to;
		to.route = 1;
		to.tile = 3;
		float d = CRuleControl::getSmallestDistance(routes, {4, -1, -1, -1}, from, to);
		//Two tiles back on route 1, over the whole route 3, to the main route
		check(std::fabs(d - 5.0 * TILESIZE) < 0.1 && from.route == 0 && from.tile == 1, "the shortest legal way");
		routes.pop_back();
		d = CRuleControl::getSmallestDistance(routes, {4, -1, -1}, from, to);
		check(d == 0.0 && from.route == 1, "routes that only start on each other");
	}

	{
		//Every part of the original has a tile, and all files of the tiles exist
		CLConfig conf(CDataFile("misc/trackedit.conf").useExtern());
		CImportManagerForTest manager;
		CEditTrack all(&manager);
		check(all.load(conf.getValue("trkimport", "templatefile"), CParamList()), "all tiles can be loaded");
		const int numTiles = manager.getNumObjects(CDataObject::eTileModel);
		bool complete = true;
		for(int item = 1; item <= 0xb5; item++)
		{
			CString rest = conf.getValue("trkimport", CString().format("tile_%02x", 20, item));
			int parts = 0;
			for(int x, y, h, tile, r, z; sscanf(rest.c_str(), " %d,%d,%d:%d/%d/%d;", &x, &y, &h, &tile, &r, &z) == 6; parts++)
			{
				if(tile < 1 || tile >= numTiles || r < 0 || r > 3) complete = false;
				const int end = rest.inStr(';');
				rest = end < 0 ? CString("") : rest.mid(end + 1);
			}
			if(parts == 0)
			{
				fprintf(stderr, "no tile for item %02x\n", item);
				complete = false;
			}
		}
		check(complete, "there is a tile for every part of the original");
	}

	checkLakes();
	checkLargeItems();
	checkCauseways();
	testStuntsOnline();

	deleteDataFile("tracks/broken.track"); //of an earlier test
	CTRKFile broken;
	check(broken.load(makeTrack(false)) && !importStuntsTrack(broken, "tracks/broken.track"), "a track without a way to the finish");
	check(!dataFileExists("tracks/broken.track", true), "it is not saved");
	CBinBuffer noise;
	noise.resize(1802);
	srand(1);
	for(int i = 0; i < 200; i++)
	{
		for(Uint8 &b : noise) b = i % 2 ? rand() % 256 : rand() % 0x97;
		for(int j = 901; j < 1801; j++) noise[j] = rand() % 0x13;
		CTRKFile f;
		if(f.load(noise)) importStuntsTrack(f, "tracks/noise.track");
	}
	check(true, "random files");
	noise.resize(1000);
	check(read("short.trk", noise).empty(), "a file of the wrong size");
	return failed ? 1 : 0;
}
