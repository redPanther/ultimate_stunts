/***************************************************************************
                          gamestyle.cpp  -  The game with all extras, or as in 1990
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

#include <iterator>

#include "gamestyle.h"
#include "lconfig.h"
#include "usmisc.h"

static const char *styles[] = {"modern", "retro", "classic"};

#define CUSTOM_SECTION "custom_style" //the values of the player

struct SStyleSetting
{
	const char *section, *field;
	const char *values[3]; //nullptr: the player can choose it there
	const char *normal = nullptr; //for a player who hasn't chosen anything
};

//The first values are the defaults
static const SStyleSetting settings[] = {
	{"graphics", "style", {"modern", "1990", "1990"}},
	{"graphics", "retro_pixels", {nullptr, "medium", "large"}, "medium"},
	{"sound", "style", {"graphics", "graphics", "graphics"}},
	{"graphics", "mirrors", {"true", "true", "false"}},
	{"graphics", "draw_map", {"true", "true", "false"}},
	{"graphics", "speed_effect", {"normal", "normal", "off"}},
	{"graphics", "driver_names", {"true", "true", "false"}},
	{"sound", "show_song", {"true", "true", "false"}},
	{"simulation", "road_signs", {"true", "true", "true"}}, //the original had some
	{"simulation", "weather", {nullptr, nullptr, "clear"}, "track"},
	{"simulation", "time_of_day", {nullptr, nullptr, "day"}, "track"},
	{"simulation", "co_driver", {"true", "true", "false"}},
	{"simulation", "signpost", {"true", "true", "true"}}, //an arrow in 1990
	{"simulation", "corner_help", {"auto", "auto", "off"}},
	{"simulation", "ghost", {"true", "true", "false"}},
	{"simulation", "stunt_points", {"true", "true", "false"}},
	{"simulation", "slow_motion", {"true", "true", "false"}}};

//Two sections can have a field with the same name
static CString getCustomField(const SStyleSetting &s)
{
	return CString(s.section) + "_" + s.field;
}

static CString getValue(const SStyleSetting &s)
{
	const CString value = theMainConfig->getValue(s.section, s.field);
	if(value != "") return value;
	return s.values[0] != nullptr ? s.values[0] : s.normal; //missing in older configuration files
}

CString getGameStyle()
{
	for(unsigned int i = 0; i < std::size(styles); i++)
	{
		bool same = true;
		for(const SStyleSetting &s : settings)
			if(s.values[i] != nullptr && getValue(s) != s.values[i]) same = false;
		if(same) return styles[i];
	}
	return "custom";
}

bool hasCustomGameStyle()
{
	return getGameStyle() == "custom" || theMainConfig->getValue(CUSTOM_SECTION, getCustomField(settings[0])) != "";
}

void setGameStyle(const CString &style)
{
	const CString old = getGameStyle();
	if(style == old) return;

	if(style == "custom")
	{
		for(const SStyleSetting &s : settings)
		{
			const CString value = theMainConfig->getValue(CUSTOM_SECTION, getCustomField(s));
			if(value != "") theMainConfig->setValue(s.section, s.field, value);
		}
		return;
	}

	int before = -1; //custom
	for(unsigned int i = 0; i < std::size(styles); i++)
		if(old == styles[i]) before = i;
	for(unsigned int i = 0; i < std::size(styles); i++)
	{
		if(style != styles[i]) continue;
		for(const SStyleSetting &s : settings)
		{
			if(before < 0) theMainConfig->setValue(CUSTOM_SECTION, getCustomField(s), getValue(s));

			//What the player has chosen comes back after a style that needs something else
			const CString chosen = getCustomField(s) + "_chosen";
			const bool wasFree = before < 0 || s.values[before] == nullptr;
			if(s.values[i] != nullptr)
			{
				if(wasFree && s.normal != nullptr) theMainConfig->setValue(CUSTOM_SECTION, chosen, getValue(s));
				theMainConfig->setValue(s.section, s.field, s.values[i]);
			}
			else if(!wasFree)
			{
				const CString value = theMainConfig->getValue(CUSTOM_SECTION, chosen);
				theMainConfig->setValue(s.section, s.field, value != "" ? value : CString(s.normal));
			}
		}
	}
}

CString getNextGameStyle()
{
	const CString style = getGameStyle();
	for(unsigned int i = 0; i + 1 < std::size(styles); i++)
		if(style == styles[i]) return styles[i + 1];
	return style != "custom" && hasCustomGameStyle() ? "custom" : styles[0];
}
