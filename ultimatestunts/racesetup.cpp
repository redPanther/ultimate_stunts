/***************************************************************************
                          racesetup.cpp  -  Menu for the choices of a quick race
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


#include <libintl.h>
#define _(String) gettext (String)

#include "datafile.h"
#include "lconfig.h"
#include "racesetup.h"

void CRaceSetup::open()
{
	reset();
	update();
}

SSetting &CRaceSetup::add(SSetting::eType type, const char *section, const char *field,
	const CString &value, const CString &label, const CString &hint)
{
	std::vector<SSetting> &list = m_Tabs.back().settings;
	list.push_back(SSetting(type, section, field, value, label, hint));
	CString current = CString(section) == "" ? CString("") : theMainConfig->getValue(section, field);
	list.back().value = current == "" ? value : current;
	return list.back();
}

void CRaceSetup::update()
{
	m_DefaultsLabel = _("Start!");
	m_BackLabel = _("Back");
	m_OnLabel = _("On");
	m_OffLabel = _("Off");

	m_Tabs.assign(1, SSettingsTab());

	SSetting *s = &add(SSetting::eChoice, "", "track", m_TrackFile, _("Track"));
	vector<CString> tracks = getDataDirContents("tracks", ".track");
	for(const CString &t : tracks)
		s->options.push_back(SSettingOption("tracks/" + t, t.mid(0, t.length() - 6)));

	s = &add(SSetting::eChoice, "", "car", m_Car, _("Your car"));
	for(unsigned int i=0; i < m_CarNames.size(); i++)
		s->options.push_back(SSettingOption(i, m_CarNames[i]));

	add(SSetting::eSwitch, "", "gearbox", CString(m_AutomaticGearbox), _("Automatic gearbox"));

	s = &add(SSetting::eChoice, "simulation", "game_mode", "race", _("Goal"));
	s->options = {{"race", _("The best time")},
		{"stunts", _("Stunt points"), _("Collect points for jumps, rolls, loopings and drifts until the time is up.")}};
	if(s->value == "stunts")
	{
		s = &add(SSetting::eSlider, "simulation", "stunt_time", "120", _("Time limit"), _("In seconds."));
		s->min = 60;
		s->max = 300;
		s->step = 30;
	}

	s = &add(SSetting::eSlider, "simulation", "opponents", "3", _("Opponents"));
	s->max = 5;
	s = &add(SSetting::eChoice, "simulation", "opponent_strength", "normal", _("Strength of the opponents"));
	s->options = {{"easy", _("Easy")}, {"normal", _("Normal")}, {"hard", _("Hard")}};

	s = &add(SSetting::eChoice, "simulation", "time_of_day", "track", _("Time of day"));
	s->options = {{"track", _("Like the track")}, {"morning", _("Morning")}, {"day", _("Day")},
		{"evening", _("Evening")}, {"night", _("Night")}, {"random", _("Random")}};
	s = &add(SSetting::eChoice, "simulation", "weather", "track", _("Weather"));
	s->options = {{"track", _("Like the track")}, {"clear", _("Clear")}, {"cloudy", _("Cloudy")},
		{"fog", _("Fog")}, {"rain", _("Rain"), _("The road is slippery.")}, {"random", _("Random")}};
	s = &add(SSetting::eChoice, "simulation", "difficulty", "normal", _("Damage"));
	s->options = {{"off", _("Indestructible"), _("Collisions do no damage at all.")},
		{"easy", _("Easy"), _("Only very hard collisions wreck the car.")},
		{"normal", _("Normal"), _("Collisions damage the car, and the engine loses power.")},
		{"hard", _("Hard"), _("A few collisions wreck the car.")},
		{"classic", _("Classic"), _("Every real collision wrecks the car, like in the original game.")}};

	m_Preview.m_StuntPoints = theMainConfig->getValue("simulation", "game_mode") == "stunts";
	m_Preview.setTrack(m_TrackFile);
}

void CRaceSetup::applyChange()
{
	SSetting s = settings()[m_Changed]; //a copy: update() replaces the settings
	if(s.field == "track") m_TrackFile = m_NewValue;
	else if(s.field == "car") m_Car = m_NewValue.toInt();
	else if(s.field == "gearbox") m_AutomaticGearbox = m_NewValue == "true";
	else theMainConfig->setValue(s.section, s.field, m_NewValue);
	update();
}

void CRaceSetup::drawSideBar(float x, float y, float w, float h)
{
	m_Preview.draw(x, y, w, h);
}
