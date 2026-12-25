/***************************************************************************
                          trackgroupstest.cpp  -  Favorite tracks and packs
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
#include <cstdlib>
#include <iterator>

#include "datafile.h"
#include "trackgroups.h"
#include "usmisc.h"

static int failures = 0;

static void check(bool ok, const char *what)
{
	fprintf(stderr, "%s %s\n", ok ? "ok  " : "FAIL", what);
	if(!ok) failures++;
}

#define TESTFILE "tracklist-test.txt"

int main(int argc, char *argv[])
{
	shared_main(argc, argv);

	check(CTrackGroups::getPackName("/home/me/ZakStunts 2026.zip") == "ZakStunts 2026", "name of a pack");
	check(CTrackGroups::getPackName("C:\\Users\\me\\pack.v2.zip") == "pack.v2", "with a path of Windows");
	check(CTrackGroups::getPackName("a\tb\n.zip") == "ab", "without control characters");
	check(CTrackGroups::getPackName(std::string(300, 'x').c_str()).length() == 40, "not too long");

	const char *order[] = {"", "a", "a1", "A2", "a10", "a10b", "a11", "ab", "AP_3", "ap_27", "AP_030", "b99999999999999999998", "b99999999999999999999", "zct"};
	bool ok = true;
	for(unsigned int i = 0; i < std::size(order); i++)
		for(unsigned int j = 0; j < std::size(order); j++)
			if(CTrackGroups::isBefore(order[i], order[j]) != (i < j)) ok = false;
	check(ok, "order of the names");
	check(CTrackGroups::isBefore("a01", "a1") != CTrackGroups::isBefore("a1", "a01") && CTrackGroups::isBefore("A", "a") != CTrackGroups::isBefore("a", "A"), "no names are the same");

	CTrackGroups g;
	g.setFavorite("small", true);
	g.setFavorite("a track with spaces", true);
	g.setFavorite("default", true);
	g.setFavorite("default", false);
	g.setPack("Zct01", "My pack");
	g.setPack("small", "My pack");
	g.setPack("Zct02", "gone");
	g.setPack("Zct02", "");
	check(g.save(TESTFILE), "save");

	CTrackGroups h;
	check(h.load(TESTFILE), "load");
	check(h.isFavorite("small") && h.isFavorite("a track with spaces") && !h.isFavorite("default") && !h.isFavorite("Zct01"), "favorites");
	check(h.getPack("Zct01") == "My pack" && h.getPack("small") == "My pack" && h.getPack("Zct02") == "" && h.getPack("default") == "", "packs");

	h.removeTrack("small");
	check(!h.isFavorite("small") && h.getPack("small") == "" && h.getPack("Zct01") == "My pack", "a track that is deleted");

	//Damaged files
	auto write = [](const CString &text)
	{
		CDataFile f;
		if(f.open(TESTFILE, true)) f.writel(text);
	};
	write("something else\nfavorite\tsmall");
	check(!h.load(TESTFILE) && !h.isFavorite("small") && h.getPack("Zct01") == "", "another file");
	write("TRACKLIST 1\nfavorite\nfavorite\t\npack\t\tx\npack\tx\npack\ty\t\n\t\t\t\nfavorite\tsmall");
	check(h.load(TESTFILE) && h.isFavorite("small") && !h.isFavorite("") && h.getPack("x") == "" && h.getPack("") == "", "wrong lines, and no end");
	deleteDataFile(TESTFILE);
	check(!h.load(TESTFILE) && !h.isFavorite("small"), "no file");
	return failures == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}
