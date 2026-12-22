/*
Drives computer players over tracks without a window, sound or real time.

usage: simtest --conf=FILE [--require-finish] [--time=SECONDS] [--verbose]
               [--opponents=NUMBER] [--skill=0..1] [--characters] CAR TRACK...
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
#include "headlessgame.h"
#include "usmisc.h"

//The tile model at a grid position; tracks can have several tiles on top of each other
static CString tileName(int x, int y, int z)
{
	const CTrack *track = theWorld->getTrack();
	if(x < 0 || z < 0 || x >= track->m_L || z >= track->m_W) return "(outside)";

	CString ret;
	for(int h = 0; h < track->m_H; h++)
	{
		const STile &tile = track->m_Track[h + track->m_H * (z + track->m_W * x)];
		if(tile.m_Model == 0 || (tile.m_Z != y && ret != "")) continue;
		CString name = theWorld->getTileModel(tile.m_Model)->getFilename();
		name = name.mid(6, name.length() - 11); //without tiles/ and .conf
		ret.format("%s z%d r%d", 200, name.c_str(), tile.m_Z, tile.m_R);
	}
	return ret;
}

static const char *stateName(int state)
{
	static const char *names[] = {"not started", "racing", "finished", "crashed", "given up"};
	return names[state];
}

int main(int argc, char *argv[])
{
	bool characters = false, requireFinish = false, verbose = false;
	float maxTime = 300.0, skill = 1.0;
	unsigned int numOpponents = 0;
	std::vector<const char *> files;
	for(int i = 1; i < argc; i++)
	{
		if(strcmp(argv[i], "--require-finish") == 0) requireFinish = true;
		else if(strcmp(argv[i], "--verbose") == 0) verbose = true;
		else if(strcmp(argv[i], "--characters") == 0) characters = true;
		else if(strncmp(argv[i], "--time=", 7) == 0) maxTime = atof(argv[i] + 7);
		else if(strncmp(argv[i], "--skill=", 8) == 0) skill = atof(argv[i] + 8);
		else if(strncmp(argv[i], "--opponents=", 12) == 0) numOpponents = atoi(argv[i] + 12);
		else if(strncmp(argv[i], "--", 2) != 0) files.push_back(argv[i]);
	}
	if(files.size() < 2)
	{
		fprintf(stderr, "usage: %s --conf=FILE [--require-finish] [--time=SECONDS] [--verbose] CAR TRACK...\n", argv[0]);
		return 2;
	}

	shared_main(argc, argv);

	int failures = 0;
	CHeadlessGame game;
	for(unsigned int i = 1; i < files.size(); i++)
	{
		game.initLocalGame(files[i]);

		CAIPlayerCar player;
		CObjectChoice choice;
		choice.m_Filename = files[0];
		choice.m_PlayerName = "simtest";
		player.m_Skill = skill;
		bool added = game.addPlayer(&player, choice);
		std::vector<CAIPlayerCar> opponents(numOpponents);
		for(CAIPlayerCar &o : opponents)
		{
			o.m_Skill = skill;
			if(characters) o.m_Character = getCharacters()[(&o - &opponents[0]) % getCharacters().size()];
			added = game.addPlayer(&o, choice) && added;
		}
		if(!added || !game.readyAndLoad())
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
		std::vector<CString> trace; //the last seconds, for --verbose
		while(valid && theWorld->m_LastTime < maxTime && game.step(0.02))
		{
			valid = std::isfinite(car->m_Position.abs2()) && std::isfinite(car->m_Velocity.abs2());
			if(verbose && int(theWorld->m_LastTime / 0.25) != int((theWorld->m_LastTime - 0.02) / 0.25))
			{
				CString line;
				line.format("  t=%.2f (%.2f,%.2f,%.2f) %.1f m/s, gas %.1f brake %.1f right %.2f", 200,
					theWorld->m_LastTime, car->m_Position.x / TILESIZE, car->m_Position.y / VERTSIZE,
					car->m_Position.z / TILESIZE, car->m_Velocity.abs(), ((CCarInput *)car->m_InputData)->m_Forward,
					((CCarInput *)car->m_InputData)->m_Backward, ((CCarInput *)car->m_InputData)->m_Right);
				trace.push_back(line);
			}
			bool racing = status.state <= CCarRuleStatus::eRacing;
			for(const CAIPlayerCar &o : opponents)
				if(((CCar *)theWorld->getMovingObject(o.m_MovingObjectId))->m_RuleStatus.state <= CCarRuleStatus::eRacing)
					racing = true;
			if(!racing) break;
		}

		bool finished = status.state == CCarRuleStatus::eFinished;
		bool ok = valid && (finished || !requireFinish);
		fprintf(stderr, "%s %-34s %-9s t=%6.1f penalty=%5.1f tile %d/%d%s\n",
			ok ? "ok  " : "FAIL", files[i], stateName(status.state),
			(finished ? status.finishTime : theWorld->m_LastTime) - status.startTime,
			status.penaltyTime,
			status.lastPosition.empty() ? -1 : status.lastPosition[0], routeLength - 1,
			valid ? "" : " INVALID POSITION");
		if(!ok) failures++;
		for(const CAIPlayerCar &o : opponents)
		{
			const CCar *c = (const CCar *)theWorld->getMovingObject(o.m_MovingObjectId);
			fprintf(stderr, "     opponent: %-6s %-9s place %u t=%6.1f damage %.2f points %d\n", o.m_Character.name, stateName(c->m_RuleStatus.state),
				c->m_Race.place, c->m_RuleStatus.finishTime - c->m_RuleStatus.startTime, c->m_RuleStatus.m_Damage, c->m_Stunts.points);
		}
		if(verbose)
		{
			const CTrack::CRoute &route = theWorld->getTrack()->m_Routes[0];
			for(unsigned int j = 0; j < route.size(); j++)
				fprintf(stderr, "  %s%3d (%d,%d,%d) %s\n", (int)j == status.lastPosition[0] ? "*" : " ",
					j, route[j].x, route[j].y, route[j].z,
					tileName(route[j].x, route[j].y, route[j].z).c_str());
			for(unsigned int j = trace.size() > 200 ? trace.size() - 200 : 0; j < trace.size(); j++)
				fprintf(stderr, "%s\n", trace[j].c_str());
			fprintf(stderr, "  car at (%.2f,%.2f,%.2f), %.1f m/s\n", car->m_Position.x / TILESIZE,
				car->m_Position.y / VERTSIZE, car->m_Position.z / TILESIZE, car->m_Velocity.abs());
		}

		game.stopGame(false);
	}
	return failures == 0 ? 0 : 1;
}
