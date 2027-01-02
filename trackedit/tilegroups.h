/***************************************************************************
                          tilegroups.h  -  All tiles that exist, and their order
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

#ifndef TILEGROUPS_H
#define TILEGROUPS_H

#include <vector>

#include "cstring.h"

//The .conf files of the game, and then those of packages in their own folders. Without the empty tile
std::vector<CString> getAllTileFiles();

struct STilePlace
{
	int group, position; //the order in the track editor
	bool operator<(const STilePlace &other) const { return group != other.group ? group < other.group : position < other.position; }
};
STilePlace getTilePlace(const CString &file);

CString getTileGroupName(int group);

//Tiles that are needed often have a key from 0 to 9
CString getTileForKey(int number);
int getKeyOfTile(const CString &file); //-1: none

#endif
