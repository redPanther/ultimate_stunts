/***************************************************************************
                          trackgroups.h  -  Favorite tracks, and packs of tracks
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



#ifndef TRACKGROUPS_H
#define TRACKGROUPS_H

#include <map>
#include <set>
#include <vector>

#include "cstring.h"

/*
All tracks are in the same folder, because their results are there too. This is only what helps to
find them: the favorites, and the names of the files that they have been imported from.
Tracks are given without folder and extension.
*/
class CTrackGroups
{
public:
	bool isFavorite(const CString &track) const { return m_Favorites.count(track) > 0; }
	void setFavorite(const CString &track, bool favorite);

	CString getPack(const CString &track) const; //"" if there is none
	void setPack(const CString &track, const CString &pack);

	void removeTrack(const CString &track);

	bool load(const CString &filename);
	bool save(const CString &filename) const;

	//The name of a pack for a file
	static CString getPackName(const CString &filename);

	//Order of the names in a list: "track 9" is before "Track 10"
	static bool isBefore(const CString &a, const CString &b);

private:
	std::set<CString> m_Favorites;
	std::map<CString, CString> m_Packs; //track -> pack
};

#endif
