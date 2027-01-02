/***************************************************************************
                          playerlisttest.cpp  -  Saving the players and the track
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

#include "datafile.h"
#include "playerlist.h"
#include "usmisc.h"

static int failures = 0;

static void check(bool ok, const char *what)
{
	fprintf(stderr, "%s %s\n", ok ? "ok  " : "FAIL", what);
	if(!ok) failures++;
}

static bool loadText(CPlayerList &list, const CString &text)
{
	CBinBuffer data;
	for(char c : text) data.push_back(c);
	{
		CDataFile f("players.txt", true);
		f.writeBytes(data);
	}
	return list.load("players.txt");
}

int main(int argc, char *argv[])
{
	shared_main(argc, argv);
	deleteDataFile("players.txt");
	CPlayerList list, other;
	check(!list.load("players.txt") && list.m_Players.empty(), "nothing at the first start");

	CPlayerList::SPlayer p;
	p.name = "J\xc3\xbcrgen the 1st";
	p.car = "cars/diablo.conf";
	p.color = CVector(0.25, 0.5, 1.0);
	p.automaticGearbox = false;
	p.place = 2;
	p.driver = 7;
	list.m_Players.push_back(p);
	p.name = "";
	p.car = "cars/jeep.conf";
	p.isHuman = false;
	p.place = 0;
	p.driver = 0;
	list.m_Players.push_back(p);
	list.m_Track = "tracks/default.track";
	check(list.save("players.txt") && other.load("players.txt") && other == list, "the same after saving and loading");
	check(other.m_Players[0].place == 2 && other.m_Players[0].driver == 7 && other.m_Players[1].place == 0, "the places at the start, and who only waits");

	list.m_Players[0].name = "two\nplayer";
	check(list.save("players.txt") && other.load("players.txt") && other.m_Players.size() == 2 && other.m_Players[0].name == "twoplayer", "a line break in a name");

	check(loadText(other, "PLAYERS\ntrack tracks/gone.track\nplayer\nname A\ncar cars/gone.conf\nEND\n") && other.m_Track == "" && other.m_Players[0].car == "", "a car and a track that are gone");
	check(loadText(other, "PLAYERS\r\ntrack tracks/../../x.track\r\nplayer\r\nname A\r\ncar cars/../ultimatestunts.conf\r\ncolor 5,nan,-1\r\n") &&
			other.m_Track == "" && other.m_Players[0].car == "" && other.m_Players[0].name == "A" && other.m_Players[0].color.x == 1.0 && other.m_Players[0].color.y == 0.0 && other.m_Players[0].color.z == 0.0,
		"files of other folders and wrong colors");
	check(!loadText(other, "") && !loadText(other, "something else\nplayer\n") && !loadText(other, "PLAYERS\nEND\n"), "no players");

	CString many = "PLAYERS\n";
	for(int i = 0; i < 5000; i++) many += "player\n";
	check(loadText(other, "PLAYERS\nplayer\nname A\nplayer\nplace -5\nplayer\nplace 99999\nEND\n") && other.m_Players[0].place == -1 &&
			other.m_Players[1].place == 0 && other.m_Players[2].place == 32,
		"files without places, or with wrong ones");
	check(loadText(other, many) && other.m_Players.size() == 32, "not too many players");

	list.save("players.txt");
	const CBinBuffer good = CDataFile("players.txt").readBytes(10000);
	srand(1);
	for(int i = 0; i < 500; i++)
	{
		CString text;
		for(unsigned char c : good) text += char(rand() % 20 == 0 ? rand() % 256 : c);
		loadText(other, text);
	}
	check(true, "damaged files");
	deleteDataFile("players.txt");
	return failures == 0 ? 0 : 1;
}
