/***************************************************************************
                          tilegroups.cpp  -  All tiles that exist, and their order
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

#include "tilegroups.h"
#include "datafile.h"
#include "translate.h"

std::vector<CString> getAllTileFiles()
{
	std::vector<CString> ret;
	for(const CString &file : getDataDirContents("tiles", ".conf"))
		if(file != "empty.conf") ret.push_back("tiles/" + file);
	for(const CString &folder : getDataDirContents("tiles"))
		if(folder[0] != '.' && dataFileExists("tiles/" + folder + "/pack.conf"))
			for(const CString &file : getDataDirContents("tiles/" + folder, ".conf"))
				if(file != "pack.conf") ret.push_back("tiles/" + folder + "/" + file);
	return ret;
}

enum eTileGroup
{
	eRoad,
	eCorners,
	eStunts,
	eFastRoad,
	eBridges,
	eCliffs,
	eGround,
	eDecoration,
	ePackages
};

//How the name of the file begins. The first one that fits counts
static const struct
{
	const char *name;
	eTileGroup group;
} tileNames[] = {
	{"startfinish", eRoad}, {"start", eRoad}, {"finish", eRoad}, {"roadhoriz", eRoad}, {"roaddiag", eRoad}, {"crossroad", eRoad},
	{"corner2x2_in", eCorners}, {"corner2x2_mid", eCorners}, {"corner", eCorners}, {"leftrightcorner", eCorners}, {"splits", eCorners},
	{"jump", eStunts}, {"looping", eStunts}, {"corklr", eStunts}, {"crkbridge", eStunts}, {"pipe", eStunts}, {"blockedpipe", eStunts}, {"slalom", eStunts},
	{"banked", eFastRoad}, {"hroad", eFastRoad}, {"heroad", eFastRoad},
	{"bridge", eBridges}, {"climb", eBridges}, {"viaduct", eBridges}, {"pillars", eBridges}, {"tunnel", eBridges}, {"trench", eBridges}, {"watercauseway", eBridges},
	{"cliff", eCliffs}, {"canyon", eCliffs}, {"pyramid", eCliffs},
	{"horiz", eGround}, {"diag", eGround}, {"water", eGround}};

STilePlace getTilePlace(const CString &file)
{
	const CString prefix = "tiles/";
	const CString name = file.mid(0, prefix.length()) == prefix ? file.mid(prefix.length()) : file;
	const int number = sizeof(tileNames) / sizeof(tileNames[0]);
	if(name.inStr('/') >= 0) return {ePackages, number};
	if(name.inStr("-causeway") >= 0) return {eBridges, number}; //they belong on top of "watercauseway"
	for(int i = 0; i < number; i++)
	{
		const CString begin = tileNames[i].name;
		if(name.mid(0, begin.length()) == begin) return {tileNames[i].group, i};
	}
	return {eDecoration, number};
}

static const char *keyTiles[] = {
	"tiles/pinetree.conf",
	"tiles/roadhoriz.conf", "tiles/corner.conf",
	"tiles/corner2x2_inleft.conf", "tiles/corner2x2_mid.conf", "tiles/corner2x2_inright.conf",
	"tiles/startfinish.conf", "tiles/horiz.conf", "tiles/water1.conf", "tiles/jump1.conf"};

CString getTileForKey(int number)
{
	return number >= 0 && number <= 9 ? keyTiles[number] : "";
}

int getKeyOfTile(const CString &file)
{
	for(int i = 0; i <= 9; i++)
		if(file == keyTiles[i]) return i;
	return -1;
}

CString getTileGroupName(int group)
{
	switch(group)
	{
		case eRoad: return _("Road");
		case eCorners: return _("Corners");
		case eStunts: return _("Stunts");
		case eFastRoad: return _("Highway and banked corners");
		case eBridges: return _("Bridges and tunnels");
		case eCliffs: return _("Cliffs, canyon, pyramid");
		case eGround: return _("Ground and water");
		case ePackages: return _("From packages");
	}
	return _("Buildings and plants");
}
