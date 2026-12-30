/***************************************************************************
                          gamestyletest.cpp  -  Changing between the game styles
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

#include "gamestyle.h"
#include "lconfig.h"
#include "usmisc.h"

static int failures = 0;

static void check(bool ok, const char *what)
{
	printf("%s: %s\n", ok ? "ok" : "FAIL", what);
	if(!ok) failures++;
}

static CString get(const char *section, const char *field)
{
	return theMainConfig->getValue(section, field);
}

int main(int argc, char *argv[])
{
	shared_main(argc, argv);
	check(getGameStyle() == "modern" && !hasCustomGameStyle(), "a new installation is modern");

	const CString handling = get("simulation", "handling"), difficulty = get("simulation", "difficulty"), antialiasing = get("graphics", "antialiasing");
	setGameStyle("classic");
	check(getGameStyle() == "classic" && get("graphics", "style") == "1990" && get("graphics", "mirrors") == "false" && get("simulation", "co_driver") == "false", "as in 1990");
	check(get("simulation", "signpost") == "true", "the original had an arrow to the road too");
	check(get("simulation", "handling") == handling && get("simulation", "difficulty") == difficulty, "the cars drive the same");
	check(get("graphics", "antialiasing") == antialiasing, "the quality stays");
	setGameStyle("retro");
	check(getGameStyle() == "retro" && get("graphics", "style") == "1990" && get("graphics", "mirrors") == "true", "the look of 1990, with help");
	check(getNextGameStyle() == "classic", "the key goes on");
	setGameStyle("classic");
	check(getNextGameStyle() == "modern", "the key begins again");
	setGameStyle("modern");
	check(getGameStyle() == "modern" && !hasCustomGameStyle(), "back to modern");

	//The settings of the player
	theMainConfig->setValue("graphics", "draw_map", "right");
	theMainConfig->setValue("simulation", "ghost", "false");
	check(getGameStyle() == "custom" && getNextGameStyle() == "modern", "a single change makes an own style");
	setGameStyle("classic");
	check(getGameStyle() == "classic" && getNextGameStyle() == "custom", "the own style is still there");
	setGameStyle("modern");
	check(get("graphics", "draw_map") == "true" && get("simulation", "ghost") == "true", "another style in between");

	//Also after the next start
	check(theMainConfig->saveFile("gamestyle.conf"), "save the settings");
	*theMainConfig = CLConfig("gamestyle.conf");
	check(getGameStyle() == "modern" && hasCustomGameStyle(), "read them again");
	setGameStyle("custom");
	check(getGameStyle() == "custom" && get("graphics", "draw_map") == "right" && get("simulation", "ghost") == "false" && get("graphics", "style") == "modern", "the own style comes back");

	//A file of an older version
	*theMainConfig = CLConfig();
	check(getGameStyle() == "modern", "missing values");
	setGameStyle("classic");
	setGameStyle("modern");
	check(getGameStyle() == "modern", "there and back without values");

	printf(failures == 0 ? "All tests passed\n" : "%d tests failed\n", failures);

	//The weather doesn't belong to the other styles
	*theMainConfig = CLConfig();
	theMainConfig->setValue("simulation", "weather", "rain");
	check(getGameStyle() == "modern", "modern with any weather");
	setGameStyle("retro");
	check(get("simulation", "weather") == "rain", "retro with any weather");
	setGameStyle("classic");
	check(get("simulation", "weather") == "clear" && get("simulation", "time_of_day") == "day" && get("simulation", "road_signs") == "true", "1990 always had a clear day, and signs");
	setGameStyle("modern");
	check(getGameStyle() == "modern" && get("simulation", "weather") == "rain" && get("simulation", "time_of_day") == "track", "the weather of the player comes back");
	setGameStyle("classic");
	theMainConfig->setValue("simulation", "weather", "fog");
	check(getGameStyle() == "custom", "another weather in 1990");

	return failures == 0 ? 0 : 1;
}
