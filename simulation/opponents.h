/***************************************************************************
                          opponents.h  -  The characters of the computer players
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

#ifndef OPPONENTS_H
#define OPPONENTS_H

#include <vector>

#include "cstring.h"

struct SCharacter
{
	const char *name = "";
	const char *picture = ""; //in data/misc/opponents/, without extension
	const char *description = ""; //to be translated
	const char *cars[3] = {"", "", ""}; //favourite cars, without directory and extension
	const char *overtakes = "", *overtaken = ""; //what they say; to be translated

	float speed = 0.0; //added to the skill, which is the speed in corners
	float aggression = 0.0; //0.0 = keeps distance, 1.0 = pushes others out of the way
	float blocking = 0.0; //how much they keep others behind them
	float risk = 0.0; //how often they enter a corner too fast
	bool showOff = false; //barrel rolls during long jumps
	float straights = 1.0; //how much gas they give where the road is straight
	float heights = 0.0; //added to the skill high above the start
};

const std::vector<SCharacter> &getCharacters();

//nullptr if there is nobody with this name. Upper and lower case are the same.
const SCharacter *findCharacter(const CString &name);

#endif
