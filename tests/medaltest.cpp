/***************************************************************************
                          medaltest.cpp  -  Medals for good times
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

#include <cmath>
#include <cstdio>

#include "aiplayercar.h"
#include "datafile.h"
#include "headlessgame.h"
#include "medals.h"
#include "usmisc.h"
#include "world.h"

static int failures = 0;

static void check(bool ok, const char *what)
{
	fprintf(stderr, "%s %s\n", ok ? "ok  " : "FAIL", what);
	if(!ok) failures++;
}

//Time for a track, with a number of frames per second
static float drive(const CString &track, float fps)
{
	CWorld *oldWorld = theWorld;
	float ret = -1.0;
	{
		CHeadlessGame game;
		game.m_Demo = true;
		game.initLocalGame(track);
		CAIPlayerCar player;
		CObjectChoice choice;
		choice.m_Filename = "cars/ferrarispider.conf";
		choice.m_PlayerName = "test";
		if(game.addPlayer(&player, choice) && game.readyAndLoad())
		{
			game.setStartTime();
			const CCarRuleStatus &status = ((const CCar *)theWorld->getMovingObject(player.m_MovingObjectId))->m_RuleStatus;
			while(theWorld->m_LastTime < 100.0 && status.state <= CCarRuleStatus::eRacing && game.step(1.0 / fps)) {}
			if(status.state == CCarRuleStatus::eFinished) ret = status.finishTime - status.startTime;
			game.stopGame(false);
		}
	}
	theWorld = oldWorld;
	return ret;
}

int main(int argc, char *argv[])
{
	shared_main(argc, argv);
	const CString track = "tracks/small.track", car = "cars/ferrarispider.conf", file = "medals.txt";
	deleteDataFile(file);

	const float normal = drive(track, 50.0);
	bool same = normal > 0.0;
	for(float fps : {25.0f, 60.0f, 75.0f, 144.0f, 300.0f})
	{
		const float time = drive(track, fps);
		fprintf(stderr, "     %.0f fps: %.2f s\n", fps, time);
		if(fabsf(time - normal) > 0.01 * normal) same = false;
	}
	check(same, "the frame rate doesn't change how fast the cars are");

	SMedalTimes t;
	check(t.getMedal(1.0) == eNoMedal, "no medals without times");
	t.gold = 10.0;
	t.silver = 11.0;
	t.bronze = 12.5;
	check(t.getMedal(9.0) == eGoldMedal && t.getMedal(10.009) == eGoldMedal && t.getMedal(10.011) == eSilverMedal, "gold, as it is shown on the screen");
	check(t.getMedal(12.5) == eBronzeMedal && t.getMedal(12.52) == eNoMedal && t.getMedal(-1.0) == eNoMedal, "the other medals");

	CMedals medals;
	check(!medals.load(file) && !medals.getKnownTimes(track, car, "-sport", "").exist(), "nothing at the beginning");
	check(medals.addTime(track, car, "-sport", "", 1.0) == eNoMedal, "no medal before the times are known");
	t = medals.getTimes(track, car, "-sport", "");
	check(t.exist() && t.gold < t.silver && t.silver < t.bronze, "times for a track");
	const SMedalTimes jeep = medals.getTimes(track, "cars/jeep.conf", "-sport", "");
	check(jeep.exist() && jeep.silver > t.silver, "a slow car gets more time");
	const SMedalTimes rain = medals.getTimes(track, car, "-sport", "day/rain");
	check(rain.exist() && rain.silver > t.silver, "and also in the rain");

	check(medals.addTime(track, car, "-sport", "", t.silver) == eSilverMedal, "a silver medal");
	check(medals.addTime(track, car, "-sport", "", t.bronze) == eBronzeMedal && medals.getMedal(track, car, "-sport", "") == eSilverMedal, "keeps the best one");
	check(medals.getMedal(track, "cars/jeep.conf", "-sport", "") == eNoMedal && medals.getMedal(track, car, "", "") == eNoMedal, "not with another car or handling");
	check(medals.addTime(track, car, "-sport", "day/rain", rain.gold) == eGoldMedal && medals.getBestMedal(track, "-sport") == eGoldMedal && medals.getBestMedal(track, "") == eNoMedal, "the best one of a track");

	CMedals other;
	check(medals.save(file) && other.load(file) && other.getMedal(track, car, "-sport", "") == eSilverMedal &&
			fabsf(other.getKnownTimes(track, car, "-sport", "").gold - t.gold) < 0.005,
		"the same after saving and loading");

	//Before the race, there is a warning if a car is too slow for a ramp
	check(medals.isSuitable(track, "cars/tford.conf", "-sport", "") && medals.isSuitable("tracks/default.track", "cars/jeep.conf", "-sport", ""), "slow cars can drive on many tracks");
	check(!medals.isSuitable("tracks/default.track", "cars/tford.conf", "-sport", "") && medals.isSuitable("tracks/default.track", car, "-sport", ""), "the slowest one can't drive on every track");
	const CString hill = "tracks/hill.track", alfa = "cars/alfa6c_2500.conf";
	check(!medals.isSuitable(hill, alfa, "-sport", "") && medals.isSuitable(hill, alfa, "-sport", "", 1.21, 1.08), "in the career, a tuned car can be suitable for more tracks");
	check(!medals.isSuitable(hill, alfa, "-sport", "", 0.8), "and a damaged one isn't");

	//Every driver has own medals, and the times are the same
	check(medals.getMedal(track, car, "-sport", "", 2) == eNoMedal && medals.count(eSilverMedal, 2) == 0, "another driver has no medals");
	medals.addTime(track, car, "-sport", "", t.gold, 2);
	check(medals.getMedal(track, car, "-sport", "", 2) == eGoldMedal && medals.count(eGoldMedal, 2) == 1 &&
			medals.getMedal(track, car, "-sport", "") == eSilverMedal,
		"one driver doesn't change the medals of another one");
	check(medals.save(file) && other.load(file) && other.getMedal(track, car, "-sport", "", 2) == eGoldMedal &&
			other.getMedal(track, car, "-sport", "") == eSilverMedal,
		"the same for two drivers after loading");
	medals.removeDriver(2);
	check(medals.count(eGoldMedal, 2) == 0 && medals.getMedal(track, car, "-sport", "") == eSilverMedal, "a driver is deleted");

	//Another track with the same name
	const CString copy = "tracks/copy.track";
	copyDataFile(track, copy);
	other.getTimes(copy, car, "-sport", "");
	other.addTime(copy, car, "-sport", "", 1.0);
	copyDataFile("tracks/icerun.track", copy);
	check(other.getMedal(copy, car, "-sport", "") == eGoldMedal && !other.getKnownTimes(copy, car, "-sport", "").exist(), "a track has changed");
	check(other.getTimes(copy, car, "-sport", "").exist() && other.getMedal(copy, car, "-sport", "") == eNoMedal, "then it starts again");
	other.removeTrack(copy);
	check(other.getBestMedal(copy, "-sport") == eNoMedal && other.getBestMedal(track, "-sport") == eGoldMedal, "a track is deleted");

	{
		CDataFile f(file, true);
		for(const char *line : {"MEDALS 1", "a", "a\tb\tc\t1\tnan\t2\t3\t1", "a\tb\tc\t1\t1\t2\t3\t9", "a\tb\tc\t1\t3\t2\t1\t1", "d\tb\t-sport\t1\t1\t2\t3\t3", "medal\t2\t9", "medal\t-2\t3", "e\tb\tc\t1\t3\t2\t1\t1", "medal\t2\t3"}) f.writel(line);
	}
	check(other.load(file) && other.getBestMedal("a", "c") == eNoMedal && other.getBestMedal("d", "-sport") == eGoldMedal && other.count(eGoldMedal, 2) == 0, "a damaged file");
	return failures == 0 ? 0 : 1;
}
