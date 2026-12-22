/*
Drives computer players over tracks without a window, sound or real time.

usage: simtest --conf=FILE [--require-finish] [--time=SECONDS] CAR TRACK...
CAR and TRACK are relative to the data directory, e.g. cars/diablo.conf

Prints one line per track. Fails if a track can't be loaded, if the physics
gives invalid positions, or (with --require-finish) if the finish isn't reached.
*/
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>

#include "aiplayercar.h"
#include "gamecore.h"
#include "usmisc.h"

class CHeadlessGame : public CGameCore
{
public:
	//Like CGameCore::update, but with a fixed time step instead of a clock
	bool step(float dt)
	{
		theWorld->m_Lastdt = dt;
		theWorld->m_LastTime += dt;

		for(unsigned int i=0; i < m_Players.size(); i++)
			m_Players[i]->update();

		bool ret = true;
		for(unsigned int i=0; i < m_Simulations.size(); i++)
			ret = ret && m_Simulations[i]->update();

		theWorld->m_ChatSystem.loopBack();
		theWorld->m_ChatSystem.deliverMessages();
		return ret;
	}
};

static const char *stateName(int state)
{
	static const char *names[] = {"not started", "racing", "finished", "crashed", "given up"};
	return names[state];
}

int main(int argc, char *argv[])
{
	bool requireFinish = false;
	float maxTime = 300.0;
	std::vector<const char *> files;
	for(int i=1; i < argc; i++)
	{
		if(strcmp(argv[i], "--require-finish") == 0) requireFinish = true;
		else if(strncmp(argv[i], "--time=", 7) == 0) maxTime = atof(argv[i] + 7);
		else if(strncmp(argv[i], "--", 2) != 0) files.push_back(argv[i]);
	}
	if(files.size() < 2)
	{
		fprintf(stderr, "usage: %s --conf=FILE [--require-finish] [--time=SECONDS] CAR TRACK...\n", argv[0]);
		return 2;
	}

	shared_main(argc, argv);

	int failures = 0;
	CHeadlessGame game;
	for(unsigned int i=1; i < files.size(); i++)
	{
		game.initLocalGame(files[i]);

		CAIPlayerCar player;
		CObjectChoice choice;
		choice.m_Filename = files[0];
		choice.m_PlayerName = "simtest";
		if(!game.addPlayer(&player, choice) || !game.readyAndLoad())
		{
			fprintf(stderr, "FAIL %s: could not be loaded\n", files[i]);
			failures++;
			continue;
		}
		game.setStartTime();

		CCar *car = (CCar *)theWorld->getMovingObject(player.m_MovingObjectId);
		const CCarRuleStatus &status = car->m_RuleStatus;
		int routeLength = theWorld->getTrack()->m_Routes[0].size();

		bool valid = true;
		while(valid && theWorld->m_LastTime < maxTime && game.step(0.02))
		{
			valid = std::isfinite(car->m_Position.abs2()) && std::isfinite(car->m_Velocity.abs2());
			if(status.state > CCarRuleStatus::eRacing) break;
		}

		bool finished = status.state == CCarRuleStatus::eFinished;
		bool ok = valid && (finished || !requireFinish);
		fprintf(stderr, "%s %-34s %-9s t=%6.1f penalty=%5.1f tile %d/%d%s\n",
			ok ? "ok  " : "FAIL", files[i], stateName(status.state),
			(finished ? status.finishTime : theWorld->m_LastTime) - status.startTime,
			status.penaltyTime,
			status.lastPosition.empty() ? -1 : status.lastPosition[0], routeLength-1,
			valid ? "" : " INVALID POSITION");
		if(!ok) failures++;

		game.stopGame(false);
	}
	return failures == 0 ? 0 : 1;
}
