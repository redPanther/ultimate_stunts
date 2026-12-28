/***************************************************************************
                          season.cpp  -  Tracks in winter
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

#include <algorithm>
#include <cstring>

#include "season.h"
#include "datafile.h"

CString getWinterPicture(const CString &filename)
{
	static const char *pictures[][2] = {
		{"textures/grass2.jpg", "textures/snow1.jpg"},
		//Only the ones with green meadows. A desert or a beach stays what it is.
		{"environment/alpine-horizon.png", "environment/winter-horizon.png"},
		{"environment/balaton-horizon.png", "environment/winter-horizon.png"},
		{"environment/kyoto-horizon.png", "environment/winter-horizon.png"}};
	for(const auto &p : pictures)
		if(filename == p[0]) return p[1];
	return filename;
}

eSnow getSnow(const CString &filename)
{
	if(filename == "textures/pine.png") return eSnowOnBrightParts;
	for(const char *road : {"textures/road2.jpg", "textures/dirtroad1.jpg", "textures/splits1.jpg", "textures/splits1-dirt.jpg"})
		if(filename == road) return eSnowOnGrass;
	return eNoSnow;
}

CBinBuffer readTrackWithoutSeason(const CString &filename)
{
	CDataFile f(filename);
	CBinBuffer data = f.readBytes(10 * 1024 * 1024);
	for(const char *line : {"\nseason = winter\n", "\nseason = winter\r\n"})
	{
		auto found = std::search(data.begin(), data.end(), line, line + strlen(line));
		if(found != data.end()) data.erase(found + 1, found + strlen(line));
	}
	return data;
}
