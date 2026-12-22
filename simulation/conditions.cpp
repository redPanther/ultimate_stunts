/***************************************************************************
                          conditions.cpp  -  Time of day and weather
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


#include <cstdlib>

#include "conditions.h"
#include "lconfig.h"

#define RAIN_GRIP 0.75

static CVector mix(const CVector &a, const CVector &b, float f)
{
	return (1.0 - f) * a + f * b;
}

static float brightness(const CVector &c)
{
	return 0.3 * c.x + 0.6 * c.y + 0.1 * c.z;
}

struct STimeOfDay
{
	const char *name;
	CVector lightDir, light, ambient, sky, horizon, fog, environment;
};

static const STimeOfDay times[] = {
	{"morning", CVector(0.80, -0.32, -0.45), CVector(1.00, 0.86, 0.66), CVector(0.10, 0.12, 0.18),
		CVector(0.30, 0.40, 0.80), CVector(0.95, 0.85, 0.80), CVector(0.60, 0.60, 0.62), CVector(0.95, 0.90, 0.90)},
	{"day", CVector(-0.55, -0.85, -0.30), CVector(1.00, 0.98, 0.92), CVector(0.10, 0.11, 0.13),
		CVector(0.30, 0.40, 0.80), CVector(0.90, 0.90, 0.90), CVector(0.60, 0.65, 0.70), CVector(1.00, 1.00, 1.00)},
	{"evening", CVector(-0.85, -0.22, 0.45), CVector(1.00, 0.68, 0.36), CVector(0.10, 0.09, 0.13),
		CVector(0.30, 0.30, 0.70), CVector(1.00, 0.70, 0.45), CVector(0.55, 0.45, 0.42), CVector(1.00, 0.78, 0.65)},
	{"night", CVector(-0.45, -0.60, -0.65), CVector(0.16, 0.19, 0.30), CVector(0.03, 0.035, 0.06),
		CVector(0.00, 0.00, 0.00), CVector(0.05, 0.05, 0.15), CVector(0.03, 0.04, 0.07), CVector(0.10, 0.11, 0.20)}};

static CString getChoice(const char *field, const char *options[], int numOptions)
{
	CString ret = theMainConfig->getValue("simulation", field);
	if(ret == "random") return options[rand() % numOptions];
	if(ret == "track") return "";
	return ret;
}

void SConditions::choose()
{
	static const char *timeNames[] = {"morning", "day", "evening", "night"};
	static const char *weatherNames[] = {"clear", "cloudy", "fog", "rain"};
	time = getChoice("time_of_day", timeNames, 4);
	weather = getChoice("weather", weatherNames, 4);
}

void SConditions::addTo(CParamList &list) const
{
	if(time != "") list.setValue("time_of_day", time);
	if(weather != "") list.setValue("weather", weather);
}

void SConditions::readFrom(const CParamList &list)
{
	time = list.getValue("time_of_day", "");
	weather = list.getValue("weather", "");
}

CString SConditions::getText() const
{
	return time == "" && weather == "" ? CString("") : time + "/" + weather;
}

void SConditions::setText(const CString &text)
{
	int pos = text.inStr('/');
	time = pos > 0 ? text.mid(0, pos) : CString("");
	weather = pos >= 0 ? text.mid(pos + 1) : CString("");
}

void SConditions::apply(CTrack::SEnv &env)
{
	grip = 1.0;
	rain = 0.0;

	for(const STimeOfDay &t : times)
		if(time == CString(t.name))
		{
			env.m_LightDirection = t.lightDir;
			env.m_LightColor = t.light;
			env.m_AmbientColor = t.ambient;
			env.m_SkyColor = t.sky;
			env.m_HorizonSkyColor = t.horizon;
			env.m_FogColor = t.fog;
			env.m_EnvironmentColor = t.environment;
		}
	env.m_Night = brightness(env.m_LightColor) < 0.45 && brightness(env.m_SkyColor) < 0.15;

	//Clouds take away the direct light, but spread a part of it. The colors get gray.
	float clouds = 0.0, lost = 0.0;
	if(weather == "cloudy")
	{
		clouds = 0.75;
		lost = 0.60;
	}
	if(weather == "fog")
	{
		clouds = 0.95;
		lost = 0.70;
		env.m_FogDistance = 0.28;
	}
	if(weather == "rain")
	{
		clouds = 1.00;
		lost = 0.80;
		env.m_FogDistance = 0.70;
		rain = 1.0;
		grip = RAIN_GRIP;
	}
	if(clouds == 0.0f) return;
	if(env.m_Night) lost *= 0.3; //otherwise nothing would be left

	float light = brightness(env.m_LightColor);
	CVector gray(light, light, light);
	env.m_CloudCover = clouds;
	env.m_AmbientColor += 0.28 * lost * mix(env.m_LightColor, gray, 0.7);
	env.m_LightColor = (1.0 - lost) * mix(env.m_LightColor, gray, 0.6);
	env.m_FogColor = mix(env.m_FogColor, 0.6 * gray, 0.8 * clouds);
	env.m_EnvironmentColor = (1.0 - 0.4 * lost) * env.m_EnvironmentColor;

	//The lights of the towns are reflected by the clouds; without it, there is nothing to see
	if(env.m_Night)
	{
		env.m_AmbientColor += clouds * CVector(0.055, 0.06, 0.08);
		env.m_FogColor += clouds * CVector(0.035, 0.035, 0.045);
	}
}
