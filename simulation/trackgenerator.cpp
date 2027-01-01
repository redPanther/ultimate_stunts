/***************************************************************************
                          trackgenerator.cpp  -  Creates random tracks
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
#include <cstdio>
#include <queue>

#include "aiplayercar.h"
#include "datafile.h"
#include "headlessgame.h"
#include "trackgenerator.h"

#define BORDER 2 //cells without a road at the edge

int CTrackGenerator::getTile(const CString &name)
{
	for(unsigned int i = 0; i < m_Tiles.size(); i++)
		if(m_Tiles[i] == name) return i;
	m_Tiles.push_back(name);
	return m_Tiles.size() - 1;
}

bool CTrackGenerator::isFree(int x, int z) const
{
	return x >= BORDER && z >= BORDER && x < m_Size - BORDER && z < m_Size - BORDER && m_Cells[x + m_Size * z].empty();
}

CTrackGenerator::SPosition CTrackGenerator::move(const SPosition &p, int x, int z, int turn)
{
	static const int dx[] = {0, 1, 0, -1}, dz[] = {-1, 0, 1, 0};
	int right = (p.dir + 1) % 4;
	return {p.x + z * dx[p.dir] + x * dx[right], p.z + z * dz[p.dir] + x * dz[right], (p.dir + turn + 4) % 4};
}

bool CTrackGenerator::place(const SPiece &piece, SPosition &pos)
{
	for(const SPart &part : piece.parts)
	{
		SPosition p = move(pos, part.x, part.z);
		if(!isFree(p.x, p.z)) return false;
	}
	//There must be something behind it, too
	SPosition exit = move(pos, piece.exitX, piece.exitZ, piece.turn);
	if(!isFree(exit.x, exit.z)) return false;

	for(const SPart &part : piece.parts)
	{
		SPosition p = move(pos, part.x, part.z);
		int rotation = ((part.rotation - pos.dir) % 4 + 4) % 4;
		cell(p.x, p.z).push_back({getTile(part.tile), rotation, part.height});
	}
	for(const SRoutePoint &r : piece.route)
	{
		SPosition p = move(pos, r.x, r.z);
		m_Route.push_back({p.x, p.z, r.layer});
	}
	pos = exit;
	return true;
}

/*
The rotations are for driving to the north (-z). They are the same as in the tracks
that were made by hand.
*/
CTrackGenerator::SPiece CTrackGenerator::choosePiece(float stunts)
{
	SPiece p;
	p.exitX = p.turn = p.before = p.after = 0;
	p.exitZ = 1;

	//A straight row of tiles
	auto row = [&p](const std::vector<const char *> &tiles, const std::vector<int> &rotations)
	{
		for(unsigned int i = 0; i < tiles.size(); i++)
		{
			p.parts.push_back({0, int(i), tiles[i], rotations[i], 0});
			p.route.push_back({0, int(i), 0});
		}
		p.exitZ = tiles.size();
	};
	bool left = random(2) == 0;
	int side = left ? -1 : 1;

	if(randomFloat() > stunts)
	{
		//Normal roads
		const char *road = "roadhoriz", *corner = "corner";
		//Usually asphalt, but some regions have other roads
		int surface = random(12);
		if(m_Theme == SOptions::eCity) surface = 11;
		if(m_Theme == SOptions::eIce) surface = surface < 8 ? 1 : 11;
		if(m_Theme == SOptions::eDust) surface = surface < 8 ? 0 : 11;
		if(m_Theme == SOptions::eBeach && surface == 1) surface = 11;
		if(surface == 0)
		{
			road = "roadhoriz-dirt";
			corner = "corner-dirt";
		}
		if(surface == 1)
		{
			road = "roadhoriz-ice";
			corner = "corner-ice";
		}
		switch(random(6))
		{
			case 0:
				row({corner}, {left ? 2 : 3});
				p.exitX = side;
				p.exitZ = 0;
				p.turn = side;
				break;
			case 1:
			case 2: //a wide corner
				p.parts = {{0, 0, left ? "corner2x2_inleft" : "corner2x2_inright", 2, 0},
					{side, 0, "horiz", random(4), 0},
					{0, 1, "corner2x2_mid", left ? 2 : 3, 0},
					{side, 1, left ? "corner2x2_inright" : "corner2x2_inleft", left ? 1 : 3, 0}};
				p.route = {{0, 0, 0}, {side, 1, 0}};
				p.exitX = 2 * side;
				p.exitZ = 1;
				p.turn = side;
				break;
			case 3: //an S-bend
				p.parts = {{0, 0, left ? "leftrightcorner_inleft" : "leftrightcorner_inright", 2, 0},
					{side, 0, "leftrightcorner_mid", left ? 2 : 3, 0},
					{0, 1, "leftrightcorner_mid", left ? 0 : 1, 0},
					{side, 1, left ? "leftrightcorner_inleft" : "leftrightcorner_inright", 0, 0}};
				p.route = {{0, 0, 0}, {side, 1, 0}};
				p.exitX = side;
				p.exitZ = 2;
				break;
			default:
				row(std::vector<const char *>(2 + random(3), road), std::vector<int>(4, 0));
		}
		return p;
	}

	switch(random(11))
	{
		case 0: //a jump over a gap
			p.parts = {{0, 0, "jump1", 0, 0}, {0, 1, "horiz", random(4), 0}, {0, 2, "jump1", 2, 0}};
			p.route = {{0, 0, 0}, {0, 2, 0}};
			p.exitZ = 3;
			p.before = 4;
			p.after = 2;
			break;
		case 1: //a hump
			row({"jump1", "jump1"}, {0, 2});
			p.before = 1;
			p.after = 2;
			break;
		case 2: //a bridge
		{
			int length = 2 + random(4);
			p.parts.push_back({0, 0, "jump1", 0, 0});
			p.route.push_back({0, 0, 0});
			for(int i = 1; i <= length; i++)
			{
				p.parts.push_back({0, i, "horiz", random(4), 0});
				p.parts.push_back({0, i, "bridgeroad2", 0, 1});
				p.route.push_back({0, i, 1});
			}
			p.parts.push_back({0, length + 1, "jump1", 2, 0});
			p.route.push_back({0, length + 1, 0});
			p.exitZ = length + 2;
			p.before = 1;
			p.after = 2;
			break;
		}
		case 3:
		case 4: //a looping
			for(int i = 0; i < 2; i++)
			{
				p.parts.push_back({0, i, "looping-bottom", 2 * i, 0});
				p.parts.push_back({0, i, "looping-mid", 2 * i, 1});
				p.parts.push_back({0, i, "looping-top", 2 * i, 2});
			}
			p.route = {{0, 0, 0}, {0, 1, 2}, {0, 0, 2}, {0, 1, 0}};
			p.exitZ = 2;
			p.before = 7;
			p.after = 2;
			break;
		case 5: //a corkscrew
			row({"corklr", "corklr"}, {0, 2});
			p.before = 3;
			p.after = 2;
			break;
		case 6: //a pipe
		{
			std::vector<const char *> tiles = {"pipein1"};
			for(int i = 1 + random(3); i > 0; i--) tiles.push_back("pipe1");
			if(random(2) == 0) tiles[1] = "blockedpipe1";
			tiles.push_back("pipein1");
			std::vector<int> rotations(tiles.size(), 0);
			rotations.back() = 2;
			row(tiles, rotations);
			p.before = 1;
			p.after = 1;
			break;
		}
		case 7:
			row({"slalom"}, {0});
			p.before = p.after = 1;
			break;
		case 8: //a tunnel
		{
			std::vector<const char *> tiles(3 + random(3), "tunnelhoriz");
			tiles.front() = tiles.back() = "tunnelin1";
			std::vector<int> rotations(tiles.size(), 0);
			rotations.back() = 2;
			row(tiles, rotations);
			break;
		}
		case 9: //a banked corner
			p.parts = {{0, 0, left ? "bankedroad_in2" : "bankedroad_in1", 0, 0},
				{0, 1, left ? "bankedcorner_inleft" : "bankedcorner_inright", 2, 0},
				{side, 1, "horiz", random(4), 0},
				{0, 2, "bankedcorner_mid", left ? 2 : 3, 0},
				{side, 2, left ? "bankedcorner_inright" : "bankedcorner_inleft", left ? 1 : 3, 0},
				{2 * side, 2, left ? "bankedroad_in1" : "bankedroad_in2", left ? 3 : 1, 0}};
			p.route = {{0, 0, 0}, {0, 1, 0}, {side, 2, 0}, {2 * side, 2, 0}};
			p.exitX = 3 * side;
			p.exitZ = 2;
			p.turn = side;
			p.before = p.after = 1;
			break;
		default: //a road with an obstacle in the middle
		{
			std::vector<const char *> tiles(3 + random(2), "hroad");
			tiles.front() = tiles.back() = "hroade";
			std::vector<int> rotations(tiles.size(), 0);
			rotations.back() = 2;
			row(tiles, rotations);
			p.before = p.after = 1;
		}
	}
	return p;
}

//The shortest way with single tiles
bool CTrackGenerator::wayBack(SPosition from, const SPosition &to)
{
	auto index = [this](const SPosition &p)
	{ return p.dir + 4 * (p.x + m_Size * p.z); };
	std::vector<int> previous(4 * m_Size * m_Size, -2);
	std::queue<SPosition> queue;
	previous[index(from)] = -1;
	queue.push(from);
	while(!queue.empty() && previous[index(to)] == -2)
	{
		SPosition p = queue.front();
		queue.pop();
		if(!isFree(p.x, p.z)) continue; //the start itself is not free, but it only is the end
		for(int turn : {0, -1, 1})
		{
			SPosition next = turn == 0 ? move(p, 0, 1) : move(p, turn, 0, turn);
			if(next.x < 0 || next.z < 0 || next.x >= m_Size || next.z >= m_Size) continue;
			if(previous[index(next)] != -2) continue;
			previous[index(next)] = index(p);
			queue.push(next);
		}
	}
	if(previous[index(to)] == -2) return false;

	std::vector<int> way;
	for(int i = previous[index(to)]; i >= 0; i = previous[i]) way.push_back(i);
	way.push_back(-1);
	std::reverse(way.begin(), way.end());
	for(unsigned int i = 1; i < way.size(); i++)
	{
		int cellNr = way[i] / 4;
		SPosition p = {cellNr % m_Size, cellNr / m_Size, way[i] % 4};
		int nextDir = i + 1 < way.size() ? way[i + 1] % 4 : to.dir;
		int turn = (nextDir - p.dir + 4) % 4;
		SPiece piece;
		piece.parts = {{0, 0, turn == 0 ? "roadhoriz" : "corner", turn == 0 ? 0 : (turn == 3 ? 2 : 3),
			0}};
		if(!cell(p.x, p.z).empty()) return false; //it crosses itself
		cell(p.x, p.z).push_back({getTile(piece.parts[0].tile), ((piece.parts[0].rotation - p.dir) % 4 + 4) % 4, 0});
		m_Route.push_back({p.x, p.z, 0});
	}
	return true;
}

void CTrackGenerator::addScenery()
{
	static const std::vector<const char *> scenery[SOptions::eNumThemes] = {
		{"pinetree", "pinetree", "pinetree", "pforest", "farmhouse", "church", "mill"},
		{"palmtree", "palmtree", "palmtree", "palmtree", "joes", "hotel", "tenniscourt"},
		{"hotel", "hotel", "joes", "church", "tenniscourt", "pinetree"},
		{"pinetree", "pinetree", "pinetree", "pforest", "farmhouse"},
		{"greek", "obelisks", "obelisks", "palmtree", "farmhouse", "mill"}};
	const std::vector<const char *> &names = scenery[m_Theme];
	int empty = m_Theme == SOptions::eCity ? 72 : 80; //percent
	for(int z = 0; z < m_Size; z++)
		for(int x = 0; x < m_Size; x++)
		{
			if(!cell(x, z).empty()) continue;
			const char *name = random(100) < empty ? "horiz" : names[random(names.size())];
			cell(x, z).push_back({getTile(name), random(4), 0});
		}
}

bool CTrackGenerator::generate(unsigned int seed, const SOptions &options)
{
	static const int sizes[] = {16, 22, 30}, lengths[] = {22, 48, 95};
	int size = options.size < 0 ? 0 : (options.size > 2 ? 2 : options.size);
	m_Random.seed(seed);
	m_Theme = options.theme;
	m_Size = sizes[size];
	m_Cells.assign(m_Size * m_Size, std::vector<SPlaced>());
	m_Route.clear();
	m_Tiles = {"empty", "horiz"};

	SPosition start = {m_Size / 4 + random(m_Size / 2), m_Size / 4 + random(m_Size / 2), random(4)};
	cell(start.x, start.z).push_back({getTile("startfinish"), ((0 - start.dir) % 4 + 4) % 4, 0});
	m_Route.push_back({start.x, start.z, 0});

	SPiece straight;
	straight.parts = {{0, 0, "roadhoriz", 0, 0}};
	straight.route = {{0, 0, 0}};
	straight.exitX = straight.turn = straight.before = straight.after = 0;
	straight.exitZ = 1;

	SPosition pos = move(start, 0, 1);
	int straights = 1;
	for(int failures = 0; int(m_Route.size()) < lengths[size] && failures < 60;)
	{
		SPiece piece = choosePiece(options.stunts);

		//Try it completely, and undo it if there is not enough room
		std::vector<std::vector<SPlaced>> cells = m_Cells;
		std::vector<SRoutePoint> route = m_Route;
		SPosition next = pos;
		bool ok = true;
		for(int i = straights; ok && i < piece.before; i++) ok = place(straight, next);
		if(ok) ok = place(piece, next);
		for(int i = 0; ok && i < piece.after; i++) ok = place(straight, next);

		//Don't drive into a dead end
		if(ok)
		{
			std::vector<std::vector<SPlaced>> here = m_Cells;
			std::vector<SRoutePoint> routeHere = m_Route;
			ok = wayBack(next, start);
			m_Cells = here;
			m_Route = routeHere;
		}
		if(!ok)
		{
			m_Cells = cells;
			m_Route = route;
			failures++;
			continue;
		}
		pos = next;
		bool isStraight = piece.parts[0].tile == CString("roadhoriz");
		straights = isStraight ? straights + int(piece.parts.size()) : piece.after;
	}
	if(int(m_Route.size()) < 0.8 * lengths[size]) return false; //rather another try than a boring track

	if(!wayBack(pos, start)) return false;
	m_Route.push_back({start.x, start.z, 0});
	addScenery();
	return true;
}

bool CTrackGenerator::save(const CString &filename) const
{
	unsigned int height = 1;
	for(const std::vector<SPlaced> &c : m_Cells)
		if(c.size() > height) height = c.size();

	CDataFile f;
	if(!f.open(filename, true)) return false;
	f.writel("TRACKFILE");
	f.writel(m_Size);
	f.writel(m_Size);
	f.writel(height);
	f.writel("");
	f.writel("#This track was created by the random track generator");
	f.writel("");
	f.writel("BEGIN");
	f.writel("END");
	f.writel("");
	f.writel("BEGIN");
	static const std::vector<const char *> environments[SOptions::eNumThemes] = {
		{"horizon = environment/alpine-horizon.png", "lightdir = -0.55,-0.75,-0.35", "lightcol = 1.0,0.95,0.85",
			"ambientcol = 0.05,0.05,0.07", "skycol = 0.3,0.4,0.8", "horizonskycol = 0.9,0.9,0.9",
			"fogcol = 0.55,0.6,0.65", "envcol = 1.0,1.0,1.0"},
		{"horizon = environment/tropical-horizon.png", "lightdir = -0.8,-0.28,0.45", "lightcol = 1.0,0.72,0.42",
			"ambientcol = 0.1,0.09,0.12", "skycol = 0.3,0.3,0.7", "horizonskycol = 1.0,0.72,0.5",
			"fogcol = 0.6,0.5,0.45", "envcol = 1.0,0.82,0.7"},
		{"horizon = environment/london-horizon.png", "lightdir = -0.45,-0.6,-0.65", "lightcol = 0.18,0.21,0.33",
			"ambientcol = 0.04,0.045,0.075", "skycol = 0.0,0.0,0.02", "horizonskycol = 0.12,0.09,0.18",
			"fogcol = 0.04,0.05,0.08", "envcol = 0.15,0.16,0.26"},
		{"horizon = environment/alpine-horizon.png", "lightdir = 0.7,-0.35,-0.5", "lightcol = 0.85,0.92,1.0",
			"ambientcol = 0.12,0.14,0.2", "skycol = 0.45,0.55,0.85", "horizonskycol = 0.92,0.95,1.0",
			"fogcol = 0.75,0.8,0.88", "envcol = 0.9,0.95,1.0", "season = winter"},
		{"horizon = environment/desert-horizon.png", "lightdir = 0.5,-0.7,0.35", "lightcol = 1.0,0.92,0.72",
			"ambientcol = 0.1,0.09,0.06", "skycol = 0.4,0.5,0.8", "horizonskycol = 1.0,0.9,0.72",
			"fogcol = 0.7,0.62,0.48", "envcol = 1.0,0.95,0.85"}};
	f.writel("sky = environment/clouds.rgba");
	f.writel("envmap = environment/spheremap.rgb");
	for(const char *line : environments[m_Theme])
		f.writel(line);
	f.writel("END");
	f.writel("");
	f.writel("BEGIN");
	for(const CString &t : m_Tiles)
		f.writel("tiles/" + t + ".conf" + (t == "startfinish" ? ":sf" : ""));
	f.writel("END");
	for(unsigned int h = 0; h < height; h++)
	{
		f.writel("");
		f.writel("BEGIN");
		for(int z = 0; z < m_Size; z++)
		{
			CString line;
			for(int x = 0; x < m_Size; x++)
			{
				const std::vector<SPlaced> &c = m_Cells[x + m_Size * z];
				SPlaced t = h < c.size() ? c[h] : SPlaced{0, 0, 0};
				line += CString().format("\t%d/%d/%d", 40, t.tile, t.rotation, t.height);
			}
			f.writel(line);
		}
		f.writel("END");
	}
	f.writel("");
	f.writel("BEGIN");
	for(unsigned int i = 0; i < m_Route.size(); i++)
		f.writel(CString().format("%d,%d,%d:%s", 60, m_Route[i].x, m_Route[i].z, m_Route[i].layer,
			i + 1 < m_Route.size() ? "0.0" : "end"));
	f.writel("END");
	f.close();
	return true;
}

float CTrackGenerator::test(const CString &filename, float maxTime, const CString &carFile, float skill, const CString &conditions,
	float power, float grip)
{
	CWorld *oldWorld = theWorld; //a new game creates its own one
	float ret = -1.0;
	{
		CHeadlessGame game;
		game.m_Demo = true; //no replay and ghost
		game.initLocalGame(filename);
		game.setConditions(conditions);
		CAIPlayerCar player;
		player.m_Skill = skill;
		CObjectChoice choice;
		choice.m_Filename = carFile;
		choice.m_PlayerName = "test";
		if(power != 1.0f) choice.m_Parameters.setValue("power", power);
		if(grip != 1.0f) choice.m_Parameters.setValue("grip", grip);
		if(game.addPlayer(&player, choice) && game.readyAndLoad())
		{
			game.setStartTime();
			const CCar *car = (const CCar *)theWorld->getMovingObject(player.m_MovingObjectId);
			const CCarRuleStatus &status = car->m_RuleStatus;
			CVector last = car->m_Position;
			bool clean = true;
			while(clean && theWorld->m_LastTime < maxTime && status.state <= CCarRuleStatus::eRacing && game.step(0.02))
			{
				//Being put back on the road means that something was too difficult
				if((car->m_Position - last).abs() > 20.0 && theWorld->m_LastTime > 1.0) clean = false;
				last = car->m_Position;
			}
			if(clean && status.state == CCarRuleStatus::eFinished && status.penaltyTime < 0.1)
				ret = status.finishTime - status.startTime;
			game.stopGame(false);
		}
	}
	theWorld = oldWorld;
	return ret;
}
