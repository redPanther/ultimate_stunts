/***************************************************************************
                          parkedcartest.cpp  -  Cars that are parked as a decoration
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

#include "car.h"
#include "carinput.h"
#include "datafile.h"
#include "headlessgame.h"
#include "usmisc.h"

static const float TILE = 60.0;

class CTestPlayer : public CPlayer
{
public:
	bool update() override
	{
		CCarInput *input = (CCarInput *)theWorld->getMovingObject(m_MovingObjectId)->m_InputData;
		input->m_Forward = input->m_Backward = input->m_Right = 0.0;
		return true;
	}
};

//A small round track, with the decoration in the middle
static void writeTrack(const char *decoration)
{
	CDataFile file("tracks/parkedcar.track", true);
	const CString name = file.useExtern();
	FILE *fp = fopen(name.c_str(), "w");
	if(fp == nullptr) return;
	fprintf(fp, "TRACKFILE\n5\n5\n1\n\nBEGIN\nEND\n\nBEGIN\nEND\n\n"
				"BEGIN\ntiles/empty.conf\ntiles/horiz.conf\ntiles/corner.conf\ntiles/roadhoriz.conf\ntiles/startfinish.conf:sf\ntiles/%s.conf\nEND\n\n"
				"BEGIN\n"
				"	2/3/0	3/1/0	3/1/0	3/1/0	2/2/0\n"
				"	3/0/0	1/0/0	1/0/0	1/0/0	3/0/0\n"
				"	3/0/0	1/0/0	5/0/0	1/0/0	4/0/0\n"
				"	3/0/0	1/0/0	1/0/0	1/0/0	3/0/0\n"
				"	2/0/0	3/1/0	3/1/0	3/1/0	2/1/0\n"
				"END\n\nBEGIN\n\n#Route 0\n4,2,0:\n4,1,0:\n4,0,0:\n3,0,0:\n2,0,0:\n1,0,0:\n0,0,0:\n0,1,0:\n0,2,0:\n0,3,0:\n0,4,0:\n"
				"1,4,0:\n2,4,0:\n3,4,0:\n4,4,0:\n4,3,0:\n4,2,0: end\nEND\n",
		decoration);
	fclose(fp);
}

int main(int argc, char *argv[])
{
	shared_main(argc, argv);
	theMainConfig->setValue("simulation", "difficulty", "off");
	theMainConfig->setValue("simulation", "allow_reset", "false");

	//The place beside the middle of the tile, and if a car is parked there
	const struct
	{
		const char *tile;
		float x;
		bool isParked;
	} places[] = {{"parkedcar1", 0.0, true}, {"parkedcar1", 6.0, false}, {"parkedcar2", 0.0, true}, {"parkedcar2", -6.0, false},
		{"carpark", -12.5, true}, {"carpark", 2.5, true}, {"carpark", -2.5, false}, {"carpark", 20.0, false}};

	int failures = 0;
	for(const auto &place : places)
	{
		writeTrack(place.tile);
		CHeadlessGame game;
		CTestPlayer player;
		CObjectChoice choice;
		choice.m_Filename = "cars/porsche911.conf";
		choice.m_PlayerName = "test";
		game.initLocalGame("tracks/parkedcar.track");
		if(!game.addPlayer(&player, choice) || !game.readyAndLoad()) return 1;
		game.setStartTime();
		for(int i = 0; i < 170; i++) game.step(0.02); //the start

		CCar *car = (CCar *)theWorld->getMovingObject(player.m_MovingObjectId);
		car->m_Position = CVector(2 * TILE + place.x, 0.3, 2 * TILE + 16.0);
		car->m_Velocity = CVector(0.0, 0.0, -20.0);
		bool hit = false, metal = true;
		float highest = 0.0;
		for(int i = 0; i < 150 && car->m_Position.z > 2 * TILE - 16.0; i++)
		{
			game.step(0.02);
			for(const CCollisionData &c : car->m_AllCollisions)
			{
				hit = true;
				if(c.surface != CCollisionData::eMetal) metal = false;
			}
			highest = std::max<float>(highest, car->m_Position.y);
		}
		const bool passed = car->m_Position.z < 2 * TILE - 16.0;
		const bool ok = metal && hit == place.isParked && passed != place.isParked && highest < 3.0;
		if(!ok) failures++;
		printf("%-4s %-12s at %5.1f m: %s, %s\n", ok ? "ok" : "FAIL", place.tile, place.x, hit ? "hit a car" : "hit nothing", passed ? "drove on" : "stopped");
	}
	return failures > 0;
}
