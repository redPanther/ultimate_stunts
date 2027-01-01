/*
Checks the points and the ranking of a championship.

usage: championshiptest DATADIR
*/
#include <cstdio>

#include "cfile.h"
#include "championship.h"

static int failures = 0;

static void check(bool ok, const char *what)
{
	fprintf(stderr, "%s %s\n", ok ? "ok  " : "FAIL", what);
	if(!ok) failures++;
}

int main(int argc, char *argv[])
{
	CString dataDir = argc > 1 ? argv[1] : "./data/";

	bool found = true;
	for(const CChampionship::SCup &cup : CChampionship::getCups())
		for(const char *track : cup.tracks)
			if(!fileExists(dataDir + "tracks/" + track + ".track")) found = false;
	check(found, "all tracks of the cups exist");

	CChampionship c;
	check(!c.isActive(), "is not active at first");
	std::vector<CChampionship::SDriver> drivers(3);
	drivers[0].name = "A";
	drivers[1].name = "B";
	drivers[2].name = "C";
	c.start(0, drivers);
	check(c.isActive() && !c.isFinished() && c.getRace() == 0, "starts with the first race");

	CString first = c.getTrackFile();
	c.addResults({2, 1, 3});
	check(c.getDrivers()[1].points == 10 && c.getDrivers()[0].points == 7, "gives points");
	check(c.getRanking() == std::vector<unsigned int>({1, 0, 2}), "makes a ranking");
	check(c.getTrackFile() != first, "continues with another track");

	c.addResults({1, 2, 3});
	check(c.getDrivers()[0].points == c.getDrivers()[1].points, "two drivers have the same points");
	check(c.getRanking()[0] == 0, "then the last race decides");

	c.setCar(0, "Jeep");
	c.setCar(3, "Jeep"); //there is no such driver
	check(c.getDrivers()[0].car == "Jeep" && c.getDrivers()[1].car == "" && c.getDrivers()[0].points > 0, "another car for the next races, with the same points");

	while(!c.isFinished()) c.addResults({3, 2, 1});
	int points = c.getDrivers()[0].points;
	c.addResults({1, 2, 3});
	check(c.getDrivers()[0].points == points, "gives no points after the last race");
	return failures == 0 ? 0 : 1;
}
