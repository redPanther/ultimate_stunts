/***************************************************************************
                          opponenttest.cpp  -  Opponents get over gaps, also when they are slow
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

#include <cstdio>
#include <cstdlib>
#include <filesystem>

#include "aiplayercar.h"
#include "headlessgame.h"
#include "track.h"
#include "usmisc.h"

static int failures = 0;

static void check(bool ok, const char *what)
{
	fprintf(stderr, "%s %s\n", ok ? "ok  " : "FAIL", what);
	if(!ok) failures++;
}

//A ramp shortly after the start, a gap, and a ramp at the other side
static bool writeTrack(const char *file)
{
	FILE *f = fopen(file, "w");
	if(f == nullptr) return false;
	fprintf(f, "TRACKFILE\n3\n11\n1\n\nBEGIN\nEND\n\nBEGIN\nsky = environment/clouds.rgba\nhorizon = environment/balaton-horizon.png\nEND\n\n"
			   "BEGIN\ntiles/empty.conf\ntiles/horiz.conf\ntiles/roadhoriz.conf\ntiles/start.conf\ntiles/finish.conf\ntiles/jump1-bridge.conf\nEND\n\nBEGIN\n");
	const char *tiles[] = {"1/0/0", "2/0/0", "4/0/0", "2/0/0", "2/0/0", "5/2/0", "1/0/0", "5/0/0", "2/0/0", "3/0/0", "1/0/0"};
	for(const char *t : tiles) fprintf(f, "\t1/0/0\t%s\t1/0/0\n", t);
	fprintf(f, "END\n\nBEGIN\n1,9,0:0.0\n1,8,0:\n1,7,0:\n1,5,0:\n1,4,0:\n1,3,0:\n1,2,0:9.0 end\nEND\n");
	return fclose(f) == 0;
}

//Returns whether it gets to the ramp at the other side without damage
static bool drive(const char *car, bool isOpponent)
{
	CHeadlessGame game;
	game.initLocalGame("tracks/gap.track");
	CAIPlayerCar player;
	CObjectChoice choice;
	choice.m_Filename = car;
	choice.m_PlayerName = "test";
	player.m_IsOpponent = isOpponent;
	if(!game.addPlayer(&player, choice) || !game.readyAndLoad()) exit(1);
	game.setStartTime();
	const CCar *c = (const CCar *)theWorld->getMovingObject(player.m_MovingObjectId);
	float height = 0.0; //above the end of the gap
	for(int i = 0; i < 30 * 50 && c->m_RuleStatus.state <= CCarRuleStatus::eRacing; i++)
	{
		const bool isBefore = c->m_Position.z > 5.5 * TILESIZE;
		game.step(0.02);
		if(isBefore && c->m_Position.z <= 5.5 * TILESIZE) height = c->m_Position.y;
	}
	const bool finished = c->m_RuleStatus.state == CCarRuleStatus::eFinished;
	const float damage = c->m_RuleStatus.m_Damage;
	fprintf(stderr, "     %-24s %-9s height %.1f, finished %d, damage %.2f\n", car, isOpponent ? "opponent" : "alone", height, int(finished), damage);
	game.stopGame(false);
	return finished && damage < 0.1 && height > VERTSIZE;
}

int main(int argc, char *argv[])
{
	shared_main(argc, argv);
	std::filesystem::create_directories("tracks");
	if(!writeTrack("tracks/gap.track")) return 1;

	for(const char *car : {"cars/dunefox.conf", "cars/db4gt.conf", "cars/chrysler_tc_46.conf"})
		check(drive(car, true), "an opponent gets over the gap");
	check(!drive("cars/chrysler_tc_46.conf", false), "without help, the run-up is too short");
	return failures == 0 ? 0 : 1;
}
