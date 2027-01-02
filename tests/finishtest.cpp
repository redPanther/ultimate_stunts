/***************************************************************************
                          finishtest.cpp  -  When a race is finished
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
#include <memory>
#include <vector>

#include "car.h"
#include "headlessgame.h"
#include "player.h"
#include "rulecontrol.h"
#include "track.h"
#include "usmacros.h"
#include "usmisc.h"

static int failures = 0;

static void check(bool ok, const char *what)
{
	fprintf(stderr, "%s %s\n", ok ? "ok  " : "FAIL", what);
	if(!ok) failures++;
}

class CNobody : public CPlayer
{
public:
	bool update() override { return false; }
};

//Moves a car over the track, without driving, and asks the rules what they think of it
class CWalk
{
public:
	explicit CWalk(const CString &track)
	{
		m_Game.initLocalGame(track);
		CObjectChoice choice;
		choice.m_Filename = "cars/ferrarispider.conf";
		choice.m_PlayerName = "finishtest";
		m_Loaded = m_Game.addPlayer(&m_Player, choice) && m_Game.readyAndLoad();
		if(m_Loaded) restart();
	}

	void restart()
	{
		m_Rules = std::make_unique<CRuleControl>();
		theWorld->m_LastTime = -1.0;
		m_Rules->update();
		theWorld->m_LastTime = 0.1;
		m_Rules->update();
		theWorld->m_ChatSystem.m_OutQueue.clear();
	}

	void moveTo(const CVector &target, bool jump = false)
	{
		CCar *car = getCar();
		const CVector start = car->m_Position;
		const int steps = jump ? 1 : 1 + int((target - start).abs() / 2.0);
		for(int i = 1; i <= steps; i++)
		{
			car->m_Position = start + (float(i) / steps) * (target - start);
			theWorld->m_Lastdt = 0.02;
			theWorld->m_LastTime += 0.02;
			m_Rules->update();
		}
	}

	//Along a route, from the middle of one tile to the next, in both directions
	void walk(unsigned int route, int from, int to, bool jump = false)
	{
		const int step = to >= from ? 1 : -1;
		for(int i = from; i != to + step; i += step) moveTo(getTile(route, i), jump && i == from);
	}

	static CVector getTile(unsigned int route, int tile)
	{
		const CTrack::CCheckpoint &c = theWorld->getTrack()->m_Routes[route][tile];
		return CVector(TILESIZE * c.x, VERTSIZE * c.y + 1.0, TILESIZE * c.z);
	}

	static CCar *getCar() { return (CCar *)theWorld->getMovingObject(0); }
	static bool isFinished() { return getCar()->m_RuleStatus.state == CCarRuleStatus::eFinished; }
	static float getPenalty() { return getCar()->m_RuleStatus.penaltyTime; }
	static int getNumMessages() { return theWorld->m_ChatSystem.m_OutQueue.size(); }

	bool m_Loaded;

private:
	CHeadlessGame m_Game;
	CNobody m_Player;
	std::unique_ptr<CRuleControl> m_Rules;
};

//Every way through every track leads to the finish, without a penalty
static void testTrack(const CString &track)
{
	CWalk w(track);
	if(!w.m_Loaded)
	{
		check(false, track.c_str());
		return;
	}
	const std::vector<CTrack::CRoute> routes = theWorld->getTrack()->m_Routes;
	const int last = routes[0].size() - 1;
	const CVector over = 0.5 * (CWalk::getTile(0, last) - CWalk::getTile(0, last - 1));
	int bad = 0;
	for(unsigned int r = 0; r < routes.size(); r++)
	{
		//Only side roads of the main route; the others would need a search for the way
		if(r > 0 && (routes[r].startRoute != 0 || routes[r].finishRoute != 0 || routes[r].size() < 2)) continue;
		w.restart();
		if(r == 0) w.walk(0, 0, last);
		else
		{
			w.walk(0, 0, routes[r].startTile);
			w.walk(r, 1, routes[r].size() - 1);
			//Some side roads lead back to an earlier place
			w.walk(0, routes[r].finishTile, last);
		}
		w.moveTo(CWalk::getTile(0, last) + over);
		if(!CWalk::isFinished() || CWalk::getPenalty() > 0.0)
		{
			fprintf(stderr, "     %s, route %u: %s, penalty %.1f s\n", track.c_str(), r, CWalk::isFinished() ? "finished" : "not finished", CWalk::getPenalty());
			bad++;
		}
	}
	check(bad == 0, track.c_str());
}

//A track where a bridge crosses the straight road at the start
static void testRules()
{
	CWalk w("tracks/default_1990.track");
	if(!w.m_Loaded)
	{
		check(false, "loads the game");
		return;
	}
	const int last = theWorld->getTrack()->m_Routes[0].size() - 1;
	const CVector finish = CWalk::getTile(0, last);
	const CVector over = 0.5 * (finish - CWalk::getTile(0, last - 1));

	fprintf(stderr, "--- the finish in the wrong direction\n");
	w.walk(0, 0, last - 1);
	w.moveTo(finish - 0.7 * over);
	check(!CWalk::isFinished(), "not before the line");
	w.moveTo(CWalk::getTile(0, 1) + CVector(60, 0, 0), true); //around it
	w.walk(0, 1, 0);
	w.moveTo(finish - over);
	check(!CWalk::isFinished(), "it doesn't count");
	w.moveTo(finish + over);
	check(CWalk::isFinished() && CWalk::getPenalty() == 0.0, "but then in the right one");

	fprintf(stderr, "--- turning around after the start\n");
	w.restart();
	w.walk(0, 0, 3);
	w.walk(0, 2, 0);
	w.moveTo(finish - over);
	check(!CWalk::isFinished() && CWalk::getPenalty() == 0.0, "it doesn't count");
	w.walk(0, 0, last);
	w.moveTo(finish + over);
	check(CWalk::isFinished() && CWalk::getPenalty() == 0.0, "but after a whole lap");

	fprintf(stderr, "--- falling from the bridge to the start\n");
	w.restart();
	w.walk(0, 0, 46);
	w.walk(0, 1, 0, true);
	w.moveTo(finish - 2.0 * over);
	check(!CWalk::isFinished() && CWalk::getPenalty() == 0.0, "backwards, it doesn't count");
	check(CWalk::getNumMessages() == 0, "no message yet");
	w.moveTo(finish + over);
	check(!CWalk::isFinished() && CWalk::getPenalty() == 0.0, "forwards neither, because too much is missing");
	check(CWalk::getNumMessages() == 1, "one message about that");
	w.walk(0, 65, last, true);
	w.moveTo(finish + over);
	check(!CWalk::isFinished() && CWalk::getPenalty() == 0.0, "driving only the end of the track doesn't help");
	w.walk(0, 44, last, true);
	w.moveTo(finish + over);
	check(CWalk::isFinished() && CWalk::getPenalty() == 0.0, "after going back to the bridge, it does");

	fprintf(stderr, "--- a small part is missing\n");
	w.restart();
	w.walk(0, 0, last - 10);
	w.moveTo(finish - 2.0 * over, true);
	w.moveTo(finish - 0.7 * over);
	check(!CWalk::isFinished() && CWalk::getPenalty() == 0.0, "no penalty before the line");
	w.moveTo(finish + over);
	check(CWalk::isFinished() && CWalk::getPenalty() > 5.0, "a penalty, but it counts");

	w.restart();
	w.walk(0, 0, 20);
	w.walk(0, 28, last, true);
	w.moveTo(finish + over);
	check(CWalk::isFinished() && CWalk::getPenalty() > 5.0, "the same in the middle of the track");
}

int main(int argc, char *argv[])
{
	shared_main(argc, argv);

	testRules();
	fprintf(stderr, "--- all tracks\n");
	for(const CString &file : getDataDirContents("tracks", ".track")) testTrack("tracks/" + file);

	return failures == 0 ? 0 : 1;
}
