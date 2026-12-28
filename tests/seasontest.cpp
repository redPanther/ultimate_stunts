/***************************************************************************
                          seasontest.cpp  -  Tracks in winter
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

//Tracks in winter look different, but are the same tracks

#include <cstdio>

#include "datafile.h"
#include "headlessgame.h"
#include "medals.h"
#include "season.h"
#include "trackgenerator.h"
#include "usmisc.h"
#include "world.h"

static int failures = 0;

static void check(bool ok, const char *what)
{
	fprintf(stderr, "%s %s\n", ok ? "ok  " : "FAIL", what);
	if(!ok) failures++;
}

static bool contains(const CBinBuffer &data, const CString &text)
{
	return CString(std::string(data.begin(), data.end()).c_str()).inStr(text) >= 0;
}

static CBinBuffer read(const CString &file)
{
	CDataFile f(file);
	return f.readBytes(1000000);
}

//The same track in winter
static void makeWinter(const CString &from, const CString &to, const char *lineEnd)
{
	const CBinBuffer data = read(from);
	std::string text(data.begin(), data.end());
	const size_t pos = text.find("envcol");
	text.insert(text.find('\n', pos) + 1, std::string("season = winter") + lineEnd);
	CDataFile f(to, true);
	CBinBuffer out;
	out.assign(text.begin(), text.end());
	f.writeBytes(out);
}

static bool isWinter(const CString &track)
{
	CWorld *old = theWorld;
	bool ret = false;
	{
		CHeadlessGame game;
		game.initLocalGame(track);
		ret = game.readyAndLoad() && theWorld->getTrack()->m_Environment.m_Winter;
	}
	theWorld = old;
	return ret;
}

int main(int argc, char *argv[])
{
	shared_main(argc, argv);

	for(const char *file : {"textures/grass2.jpg", "environment/alpine-horizon.png", "environment/balaton-horizon.png", "environment/kyoto-horizon.png"})
		check(getWinterPicture(file) != file && dataFileExists(getWinterPicture(file)), file);
	check(getWinterPicture("textures/water1.jpg") == "textures/water1.jpg", "other pictures stay");
	check(getSnow("textures/pine.png") == eSnowOnBrightParts && getSnow("textures/road2.jpg") == eSnowOnGrass && getSnow("textures/road1.jpg") == eNoSnow, "snow on trees and next to the road");

	const CString summer = "tracks/pinewood.track", winter = "tracks/seasontest.track";
	for(const char *lineEnd : {"\n", "\r\n"})
	{
		makeWinter(summer, winter, lineEnd);
		check(contains(read(winter), "season = winter") && readTrackWithoutSeason(winter) == read(summer), "the season doesn't change the checksum");
	}
	makeWinter(summer, winter, "\n");
	check(readTrackWithoutSeason(summer) == read(summer), "a track without a season");
	check(!isWinter(summer) && isWinter(winter) && isWinter("tracks/icerun.track"), "loading the season");

	const CString car = "cars/ferrarispider.conf";
	const float a = CTrackGenerator::test(summer, 300.0, car), b = CTrackGenerator::test(winter, 300.0, car);
	fprintf(stderr, "     %.2f s in summer, %.2f s in winter\n", a, b);
	check(a > 0.0 && a == b, "it drives the same");

	deleteDataFile(winter);
	return failures == 0 ? 0 : 1;
}
