/***************************************************************************
                          songinfo.h  -  Title and artist of the music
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



#ifndef SONGINFO_H
#define SONGINFO_H

#include <cstdint>
#include <string>
#include <vector>

#include "cstring.h"

struct SSongInfo
{
	CString artist, title; //artist can be empty

	//"artist - title"
	CString getText() const;

	/*
	What the file itself doesn't say comes from music/titles.txt, or from its name, like "Artist-Title.ogg".
	comments: like "TITLE=...", as in an Ogg Vorbis file
	titles: lines of the text file; name of the music file, artist and title, with tabs between them
	*/
	static SSongInfo find(const CString &filename, const std::vector<std::string> &comments, const std::vector<CString> &titles);
};

/*
Letters of 5 x 7 dots, as in the display of an old radio. Every byte is a column, with the highest dot
in the lowest bit; there is an empty column after every letter. Only capitals; letters with accents
lose them, except for the German ones. Returns false if there are letters that it doesn't have.
*/
bool getDotText(const CString &text, std::vector<uint8_t> &columns);

#endif
