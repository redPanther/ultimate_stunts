/***************************************************************************
                          continuetest.cpp  -  Driving on from a replay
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


//Driving on from a moment of a replay

#include <cmath>
#include <cstdio>
#include <vector>

#include "aiplayercar.h"
#include "headlessgame.h"
#include "replayer.h"
#include "usmisc.h"

#define TRACK "tracks/pinewood.track"
#define STORED "stored.repl"

static int failures = 0;

static void check(bool ok, const char *what)
{
	fprintf(stderr, "%s %s\n", ok ? "ok  " : "FAIL", what);
	if(!ok) failures++;
}

//Drives like a computer, but the game thinks that it's a human
class CTestPlayer : public CAIPlayerCar
{
public:
	bool m_Crash = false; //always full gas, and never steers
	bool isHuman() const override { return true; }
	bool update() override
	{
		const bool ret = CAIPlayerCar::update();
		//A human sees where the car is, but this one has to search. The first place, because the start and the finish
		//are on the same road.
		if(m_LinePos < 5 && theWorld->m_LastTime > 3.0)
		{
			auto distance = [this](unsigned int i) { return (m_Line[i].pos - m_Car->m_Position).abs2(); };
			unsigned int i = 0;
			while(i + 1 < m_Line.size() && distance(i) > 10.0 * 10.0) i++;
			while(i + 1 < m_Line.size() && distance(i + 1) < distance(i)) i++;
			m_LinePos = i;
		}
		if(m_Crash)
		{
			CCarInput *input = (CCarInput *)theWorld->getMovingObject(m_MovingObjectId)->m_InputData;
			input->m_Right = input->m_Backward = 0.0;
			input->m_Forward = 1.0;
		}
		return ret;
	}
};

static const CCar *getCar(unsigned int i) { return (const CCar *)theWorld->getMovingObject(i); }

struct SMoment
{
	CVector position, velocity;
	CMatrix orientation;
	float progress = 0.0, damage = 0.0, penalty = 0.0, startTime = 0.0;
	int gear = 0, tile = 0, place = 0, points = 0;
	std::vector<int> lastPosition;

	explicit SMoment(const CCar *car) :
		position(car->m_Position), velocity(car->m_Velocity), orientation(car->m_OrientationMatrix), progress(car->m_Race.progress),
		damage(car->m_RuleStatus.m_Damage), penalty(car->m_RuleStatus.penaltyTime), startTime(car->m_RuleStatus.startTime),
		gear(car->m_Engine.m_Gear), tile(car->m_RuleStatus.currentTile), place(car->m_Race.place), points(car->m_Stunts.points),
		lastPosition(car->m_RuleStatus.lastPosition.begin(), car->m_RuleStatus.lastPosition.end()) {}
};

struct SRace
{
	CHeadlessGame game;
	CTestPlayer human;
	CAIPlayerCar computer;

	bool start(int humanCar)
	{
		game.m_AllowRewind = true;
		game.initLocalGame(TRACK);
		CObjectChoice choice;
		choice.m_Filename = "cars/ferrarispider.conf";
		for(int i = 0; i < 2; i++)
		{
			choice.m_PlayerName = i == humanCar ? "human" : "computer";
			if(!game.addPlayer(i == humanCar ? static_cast<CPlayer *>(&human) : &computer, choice)) return false;
		}
		if(!game.readyAndLoad()) return false;
		game.setStartTime();
		return true;
	}

	bool driveOn(const CString &replay, int humanCar, float time)
	{
		game.m_AllowRewind = true;
		if(!game.initContinuedGame(replay)) return false;
		const std::vector<CObjectChoice> cars = game.getContinuedCars();
		for(int i = 0; i < int(cars.size()); i++)
			if(!game.addPlayer(i == humanCar ? static_cast<CPlayer *>(&human) : &computer, cars[i])) return false;
		if(!game.readyAndLoad()) return false;
		game.setStartTime();
		return game.continueReplay(time);
	}

	void finish(unsigned int car)
	{
		for(int i = 0; i < 300 * 50 && getCar(car)->m_RuleStatus.state <= CCarRuleStatus::eRacing; i++) game.step(0.02);
	}
};

//Times of all frames; checks that they only go forward
static std::vector<float> readTimes(const CString &file)
{
	std::vector<float> ret;
	CHeadlessGame game;
	game.initReplayGame(file);
	if(!game.readyAndLoad()) return ret;
	CReplayer replay(nullptr);
	if(!replay.open(file, false)) return ret;
	float time;
	while(replay.readFrame(time)) ret.push_back(time);
	return ret;
}

int main(int argc, char *argv[])
{
	shared_main(argc, argv);

	//The race that is recorded. At different moments, the state of both cars is remembered.
	std::vector<float> times = {0.5, 7.0, 15.0, 31.0};
	std::vector<SMoment> moments;
	float finishTime = 0.0;
	{
		SRace race;
		if(!race.start(0)) return 1;
		for(float t : times)
		{
			while(theWorld->m_LastTime < t) race.game.step(0.02);
			for(int i = 0; i < 2; i++) moments.emplace_back(getCar(i));
		}
		race.finish(0);
		check(getCar(0)->m_RuleStatus.state == CCarRuleStatus::eFinished, "the race that is recorded");
		finishTime = getCar(0)->m_RuleStatus.finishTime;
		for(int i = 0; i < 100; i++) race.game.step(0.02);
		const CString file = race.game.getReplayFile();
		race.game.stopGame(false);
		copyDataFile(file, STORED);
	}

	for(int humanCar = 0; humanCar < 2; humanCar++)
		for(unsigned int k = 0; k < times.size(); k++)
		{
			fprintf(stderr, "--- car %d drives on after %.1f s\n", humanCar, times[k]);
			CString file;
			{
				SRace race;
				if(!race.driveOn(STORED, humanCar, times[k]))
				{
					check(false, "it is possible");
					continue;
				}
				check(std::fabs(theWorld->m_LastTime - times[k]) < 0.25 && !theWorld->m_Paused, "at the right time");
				const float diff = theWorld->m_LastTime - times[k];
				for(int i = 0; i < 2; i++)
				{
					const SMoment &a = moments[2 * k + i], b(getCar(i));
					const CVector expected = a.position + diff * a.velocity;
					fprintf(stderr, "     %.2f m and %.2f m/s at %.1f m/s, %.2f s\n", (b.position - expected).abs(), (b.velocity - a.velocity).abs(), a.velocity.abs(), diff);
					check((b.position - expected).abs() < 0.6 && (b.velocity - a.velocity).abs() < 3.0, "position and speed");
					check((a.orientation * CVector(0, 0, 1) - b.orientation * CVector(0, 0, 1)).abs() < 0.3, "direction");
					check(std::fabs(a.progress - b.progress) < 0.02 && a.place == b.place && std::abs(a.tile - b.tile) <= 1, "place in the race");
					check(std::fabs(a.damage - b.damage) < 0.01 && std::fabs(a.penalty - b.penalty) < 0.01 && std::fabs(a.startTime - b.startTime) < 0.05, "damage and penalty");
					check(std::abs(a.gear - b.gear) <= 1 && std::abs(a.points - b.points) <= 200, "gear and stunts");
					if(std::abs(a.points - b.points) > 0) fprintf(stderr, "     %d stunt points, not %d\n", b.points, a.points);
				}
				check(race.game.canRewind(), "turning back time is possible");

				//It just goes on, without a jump or a crash
				const CVector before = getCar(humanCar)->m_Velocity;
				for(int i = 0; i < 5; i++) race.game.step(0.02);
				check((getCar(humanCar)->m_Velocity - before).abs() < 4.0, "it drives on");
				race.finish(humanCar);
				const CCarRuleStatus &status = getCar(humanCar)->m_RuleStatus;
				fprintf(stderr, "     finish after %.2f s, the recorded one after %.2f s\n", status.finishTime, finishTime);
				//The cars are close together. If they touch, one can end up on the grass, which costs about 8 s.
				check(status.state == CCarRuleStatus::eFinished && status.finishTime < finishTime + 15.0 && status.penaltyTime < 0.01, "it reaches the finish");
				race.game.stopGame();
				bool counts = false;
				for(const SHiscoreEntry &e : race.game.getHiscore(true)) counts = counts || e.time > 0.0;
				check(!counts, "this isn't a best time");
				file = race.game.getReplayFile();
			}
			const std::vector<float> all = readTimes(file);
			float gap = 0.0, least = 1.0;
			for(unsigned int i = 1; i < all.size(); i++)
			{
				gap = std::max(gap, all[i] - all[i - 1]);
				least = std::min(least, all[i] - all[i - 1]);
			}
			check(all.size() > 1000 && all[0] < 0.1 && gap < 0.3 && least > 0.0, "the new replay has the whole race");
		}

	fprintf(stderr, "--- after the finish\n");
	{
		SRace race;
		const bool ok = race.driveOn(STORED, 0, 1000.0);
		fprintf(stderr, "     %.2f s, state %d, the finish was after %.2f s\n", theWorld->m_LastTime, int(getCar(0)->m_RuleStatus.state), finishTime);
		check(ok && getCar(0)->m_RuleStatus.state == CCarRuleStatus::eRacing &&
			fabs(theWorld->m_LastTime - finishTime + 3.0) < 0.3, "it goes back to some seconds before it");
	}

	fprintf(stderr, "--- after a crash, from the replay of the last race\n");
	{
		CString file;
		float crashTime = 0.0;
		{
			SRace race;
			race.human.m_Crash = true;
			race.start(0);
			race.finish(0);
			check(getCar(0)->m_RuleStatus.state == CCarRuleStatus::eCrashed, "there is a crash");
			crashTime = theWorld->m_LastTime;
			for(int i = 0; i < 100; i++) race.game.step(0.02);
			file = race.game.getReplayFile();
			race.game.stopGame(false);
		}
		SRace race;
		check(race.driveOn(file, 0, crashTime + 1.0) && std::fabs(theWorld->m_LastTime - crashTime + 3.0) < 0.3, "it goes back to some seconds before it");
		race.finish(0);
		check(getCar(0)->m_RuleStatus.state == CCarRuleStatus::eFinished, "now it reaches the finish");
	}

	fprintf(stderr, "--- damaged files\n");
	{
		CBinBuffer data;
		{
			CDataFile f(STORED);
			data = f.readBytes(100000000);
		}
		for(unsigned int size : {0u, 20u, 200u, 400u, 5000u})
		{
			{
				CDataFile f("broken.repl", true);
				CBinBuffer part;
				part.assign(data.begin(), data.begin() + size);
				f.writeBytes(part);
			}
			SRace race;
			const bool ok = race.driveOn("broken.repl", 0, 10.0);
			fprintf(stderr, "     %u bytes: %s\n", size, ok ? "drives on" : "refused");
			if(size < 5000) check(!ok, "it is refused");
		}
		SRace race;
		check(!race.game.initContinuedGame("missing.repl"), "a missing file");
	}
	return failures == 0 ? 0 : 1;
}
