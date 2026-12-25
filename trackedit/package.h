/***************************************************************************
                          package.h  -  Sharing tracks and new tiles in zip files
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

#ifndef PACKAGE_H
#define PACKAGE_H

#include <functional>
#include <vector>

#include "cstring.h"
#include "zipfile.h"

/*
A package is a .zip file with tracks, tiles that are not part of the game, or both.
The format is described in doc/packages.md. Everything is checked before it is installed.
*/

//Tiles that belong together. They are installed in the folder tiles/ID/
struct STilePack
{
	CString id, name, author;
	std::vector<SZipEntry> files; //names without folders
	std::vector<CString> getTiles() const; //the installed .conf files
};

struct SPackage
{
	std::vector<STilePack> packs;
	std::vector<SZipEntry> tracks; //names without folder, with .track
	CString error; //in the language of the user; then, there is nothing else

	bool isEmpty() const { return packs.empty() && tracks.empty(); }
};

//Without an error and empty: this is no package, e.g. one with tracks of the original Stunts
SPackage readPackage(const CString &filename);

//Asks before something is overwritten. Returns the data files of the installed tracks.
//Before a track is overwritten, removeTrack is called with its data file.
std::vector<CString> installPackage(const SPackage &package,
	const std::function<bool(const CString &question)> &ask,
	const std::function<void(const CString &track)> &removeTrack);

//Makes a package with a track and the tile packs that it needs, in the folder packages/ of the
//saved data. Returns the full file name, or nothing if it failed.
CString exportTrack(const CString &trackFile);

#endif
