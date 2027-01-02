/***************************************************************************
                          driverstatstest.cpp  -  Statistics and medals of several drivers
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

#include "datafile.h"
#include "driverstats.h"
#include "usmisc.h"

static int failures = 0;

static void check(bool ok, const char *what)
{
	fprintf(stderr, "%s %s\n", ok ? "ok  " : "FAIL", what);
	if(!ok) failures++;
}

static CDriverStats::SResult result(unsigned int driver, const CString &name, bool finished, unsigned int place)
{
	CDriverStats::SResult r;
	r.driver = driver;
	r.name = name;
	r.finished = finished;
	r.place = place;
	r.distance = 2000.0;
	r.topSpeed = 50.0;
	r.numJumps = 3;
	return r;
}

int main(int argc, char *argv[])
{
	shared_main(argc, argv);
	const CString file = "drivers.txt";
	deleteDataFile(file);
	CDriverStats stats, other;
	check(!stats.load(file) && stats.get(1).races == 0, "nothing at the first start");

	stats.addRace({result(1, "", true, 2), result(0, "Skid", true, 1), result(0, "Bernie", true, 4), result(2, "", true, 3)}, true);
	CDriverStats::SDriver d = stats.get(1);
	check(d.races == 1 && d.wins == 0 && d.jumps == 3 && fabs(d.distance - 2000.0) < 0.1, "a race is counted");
	check(d.opponents["Skid"].lost == 1 && d.opponents["Skid"].won == 0 && d.opponents["Bernie"].won == 1, "won and lost");
	check(stats.get(2).races == 1 && stats.get(2).opponents["Skid"].lost == 1, "every driver has own numbers");

	stats.addRace({result(1, "", true, 1)}, true);
	check(stats.get(1).races == 2 && stats.get(1).wins == 0, "alone, there is no victory");
	stats.addRace({result(1, "", true, 1), result(0, "Skid", false, 2), result(0, "", false, 3)}, true);
	d = stats.get(1);
	check(d.wins == 1 && d.opponents["Skid"].won == 1 && d.opponents.size() == 2, "a victory; own opponents are not in the list");
	stats.addRace({result(1, "", false, 1), result(0, "Skid", false, 2)}, true);
	d = stats.get(1);
	check(d.races == 4 && d.wins == 1 && d.opponents["Skid"].won == 1 && d.opponents["Skid"].lost == 1, "nobody wins without a finish");
	stats.addRace({result(1, "", true, 1), result(0, "Skid", true, 2)}, false);
	check(stats.get(1).races == 5 && stats.get(1).wins == 1, "no victory after turning back time");
	CDriverStats::SResult little = result(1, "", false, 1);
	little.distance = 5.0;
	stats.addRace({little}, true);
	check(stats.get(1).races == 5, "leaving at the start is no race");

	stats.addCup(1);
	check(stats.save(file) && other.load(file), "saving and loading");
	d = other.get(1);
	check(d.races == 5 && d.wins == 1 && d.cups == 1 && d.jumps == 15 && fabs(d.distance - 10000.0) < 1.0 && fabs(d.topSpeed - 50.0) < 0.1 &&
			d.opponents["Skid"].won == 1 && d.opponents["Skid"].lost == 1 && other.get(2).races == 1,
		"the same after that");
	other.remove(1);
	check(other.get(1).races == 0 && other.get(2).races == 1, "a driver is deleted");

	{
		CDataFile f(file, true);
		for(const char *line : {"DRIVERS 1", "against\tSkid\t1\t1", "driver\t1\t2", "driver\t0\t1\t1\t1\t1\t1\t1\t1", "against\tSkid\t1\t1", "driver", "", "driver\t3\t-5\t99999999999\t0\t0\t0\tnan\tinf", "against\tSkid", "driver\t4\t7\t0\t0\t0\t0\t0\t0"}) f.writel(line);
	}
	other.load(file);
	check(other.get(3).races == 0 && std::isfinite(other.get(3).distance) && std::isfinite(other.get(3).topSpeed) && other.get(3).opponents.empty(), "a damaged file");
	return failures == 0 ? 0 : 1;
}
