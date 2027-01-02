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
#include "hiscore.h"
#include "trkfile.h"

struct SStuntsTrack
{
	CString name; //without folder and extension, and safe as the name of a file
	CTRKFile file;
	CHiscore times; //of the .hig file next to it
};

//Without folder and extension, and safe as the name of a file. Can be empty.
CString getTrackName(const CString &filename);

//The tracks in a .trk or .tr2 file, or in a .zip file with one or more of them
std::vector<SStuntsTrack> readStuntsTracks(const CString &filename);

//What is missing or different in a track from Stunts Online, as a list for the player. Empty if nothing is
CString getLeftOutText(const CTRKFile::SLeftOut &left);

/*
The best times of the original are in a .hig file with the same name as the track. The cars are different
ones there, so they are not mixed with the results of this game, but have a file with this suffix.
*/
#define ORIGINAL_TIMES "-original"

CHiscore readStuntsTimes(const CBinBuffer &data); //the content of a .hig file; can be empty

//Adds them to the ones that are there already, but nothing twice
void importStuntsTimes(const CHiscore &times, const CString &trackFile);

//Saves it as a track of this game. Returns false if there is no way from the start to a finish.
//Doesn't need a window, and doesn't touch a loaded track.
bool importStuntsTrack(const CTRKFile &file, const CString &trackFile);

#endif
