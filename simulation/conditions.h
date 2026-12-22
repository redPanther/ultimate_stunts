/***************************************************************************
                          conditions.h  -  Time of day and weather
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


#ifndef CONDITIONS_H
#define CONDITIONS_H

#include "track.h"

/*
The player can choose another time of day and weather than those of the track.
Settings (section simulation):
	time_of_day: track, morning, day, evening, night or random
	weather:     track, clear, cloudy, fog, rain or random
*/
struct SConditions
{
	float grip = 1.0; //factor for the grip of all tires
	float rain = 0.0; //0.0 = dry, 1.0 = heavy rain

	//Reads the settings (if they should be used), and changes the environment of the track
	void apply(CTrack::SEnv &env, bool useSettings);
};

#endif
