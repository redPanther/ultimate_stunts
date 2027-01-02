/***************************************************************************
                          tr2file.h  -  Tracks of Stunts Online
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

#ifndef TR2FILE_H
#define TR2FILE_H

#include "trkfile.h"

/*
Stunts Online saves tracks in a format with much more possibilities than the original one: heights, other kinds of ground,
objects at any place, and new roads. See doc/file-formats.md.

This makes a track of the original from it. Everything that doesn't exist there is replaced with something similar, or
left out; see CTRKFile::m_LeftOut.
*/
bool isTR2(const CBinBuffer &bytes);
bool readTR2(const CBinBuffer &bytes, CTRKFile &track);

//Of a tile on the grid, in a .trk file. 0: there is nothing like it. "exact" is false if it only looks similar
struct STR2Tile
{
	int item = 0;
	bool exact = true;
	bool isLarge = false; //a corner with 3 x 3 squares; "item" is the corner with 2 x 2 squares in the middle of it
};
STR2Tile getTR2Tile(unsigned int number);

#endif
