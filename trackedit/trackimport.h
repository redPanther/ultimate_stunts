/***************************************************************************
                          trackimport.h  -  Making tracks from files of the original Stunts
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

#ifndef TRACKIMPORT_H
#define TRACKIMPORT_H

#include <vector>

#include "cstring.h"
#include "trkfile.h"

struct SStuntsTrack
{
	CString name; //without folder and extension, and safe as the name of a file
	CTRKFile file;
};

//Without folder and extension, and safe as the name of a file. Can be empty.
CString getTrackName(const CString &filename);

//The tracks in a .trk file, or in a .zip file with one or more of them
std::vector<SStuntsTrack> readStuntsTracks(const CString &filename);

//Saves it as a track of this game. Returns false if there is no way from the start to a finish.
//Doesn't need a window, and doesn't touch a loaded track.
bool importStuntsTrack(const CTRKFile &file, const CString &trackFile);

#endif
