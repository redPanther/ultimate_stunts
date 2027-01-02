/***************************************************************************
                          messagelinetest.cpp  -  The line for messages shows the right thing at the right time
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

#include "car.h"
#include "chatmessage.h"
#include "headlessgame.h"
#include "messageline.h"
#include "usmisc.h"

static int failures = 0;

static void check(bool ok, const char *what)
{
	fprintf(stderr, "%s %s\n", ok ? "ok  " : "FAIL", what);
	if(!ok) failures++;
}

class CTestPlayer : public CPlayer
{
public:
	bool update() override { return true; }
};

int main(int argc, char *argv[])
{
	shared_main(argc, argv);
	CHeadlessGame game; //has the world

	//Over the network, and from a version that doesn't know it
	CChatMessage sent, received;
	sent.m_Message = "Joe: Bye!";
	sent.m_IsMinor = true;
	CBinBuffer b, old;
	sent.getData(b);
	unsigned int pos = 0;
	check(received.setData(b, pos) && received.m_IsMinor && received.m_Message == sent.m_Message, "the kind of a message is sent");
	for(unsigned int i = 0; i + 1 < b.size(); i++) old += b[i];
	pos = 0;
	check(received.setData(old, pos) && !received.m_IsMinor && !old.isBeyondEnd(pos), "a message of an older version");

	CTestPlayer player;
	CObjectChoice choice;
	choice.m_Filename = "cars/porsche911.conf";
	choice.m_PlayerName = "test";
	game.initLocalGame("tracks/small.track");
	if(!game.addPlayer(&player, choice) || !game.readyAndLoad()) return 1;
	CCar *car = (CCar *)theWorld->getMovingObject(player.m_MovingObjectId);
	car->m_RuleStatus.state = CCarRuleStatus::eRacing;
	car->m_RuleStatus.startTime = 0.0;

	CMessageLine line;
	CMessageLine::SSong song;
	float now = 10.0;
	auto wait = [&](float seconds)
	{
		for(float t = 0.0; t < seconds; t += 0.05)
		{
			theWorld->m_LastTime = now += 0.05;
			line.update(*car, 0.05, &song);
		}
	};
	auto send = [&](const char *text, bool isMinor)
	{
		theWorld->m_LastTime = now;
		CChatMessage m;
		m.m_Message = text;
		m.m_IsMinor = isMinor;
		car->m_IncomingMessages.push_back(m);
	};

	wait(0.2);
	check(line.getKind() == CMessageLine::eNothing, "empty at the beginning");
	song.info.title = "So";
	song.info.artist = "Somebody";
	song.seconds = 6.0;
	wait(1.0);
	check(line.getKind() == CMessageLine::eSong && line.getText() == "So  Somebody", "a new song");
	car->m_Race.split = 1;
	car->m_Race.splitTime = now;
	wait(1.0);
	check(line.getKind() == CMessageLine::eSplit, "a split time is more important");
	send("Wrong!", false);
	send("one", true);
	send("two", true);
	wait(1.0);
	check(line.getText() == "one", "messages are more important than that, and large ones are not in the line");
	wait(2.0);
	check(line.getText() == "two", "one after the other, also if they come at the same time");
	wait(2.0);
	check(line.getKind() == CMessageLine::eSong && song.seconds > 4.0, "the song comes back, and has waited");
	wait(6.0);
	check(line.getKind() == CMessageLine::eNothing, "it ends");
	send("three", true);
	wait(0.5);
	now = 5.0;
	wait(0.2);
	check(line.getKind() == CMessageLine::eNothing, "nothing of that after going back in time");
	return failures == 0 ? 0 : 1;
}
