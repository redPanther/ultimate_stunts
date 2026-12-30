/***************************************************************************
                          gamestyle.h  -  The game with all extras, or as in 1990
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

#ifndef GAMESTYLE_H
#define GAMESTYLE_H

#include "cstring.h"

/*
A style sets many settings at once: how the game looks and sounds, and what it shows and does to help the player.
It never changes how the cars drive, because every kind of driving physics has its own best times and medals.
Everything that belongs to the computer or to the taste of the player stays too, like the quality and the volume.

"modern":  the values of new installations
"retro":   the look of 1990, with all help
"classic": also without everything that the original didn't have
"custom":  the player has changed single settings
*/
CString getGameStyle();

//The settings of "custom" are kept when another style is chosen, and come back with "custom"
void setGameStyle(const CString &style);
bool hasCustomGameStyle();

//For a key that goes through all of them
CString getNextGameStyle();

#endif
