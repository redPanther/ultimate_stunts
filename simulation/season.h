/***************************************************************************
                          season.h  -  Tracks in winter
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

#ifndef SEASON_H
#define SEASON_H

#include "binbuffer.h"
#include "cstring.h"

/*
A track with "season = winter" looks different, but drives the same: nearly all tiles have the same picture of
grass, so another one is enough for snow everywhere. The names in the files of tiles and tracks don't change,
only what is drawn.
*/

//The picture to draw instead of this one; the same if it has no other one
CString getWinterPicture(const CString &filename);

//Where snow lies on a picture that stays the same otherwise
enum eSnow
{
	eNoSnow,
	eSnowOnBrightParts, //the upper sides of branches
	eSnowOnGrass //the grass next to a road, which is a part of its picture
};
eSnow getSnow(const CString &filename);

//The content of a track file without its season. For checksums: best times, ghosts and medals stay valid
//when only the season is changed.
CBinBuffer readTrackWithoutSeason(const CString &filename);

#endif
