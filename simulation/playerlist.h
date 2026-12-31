/***************************************************************************
                          playerlist.h  -  The players and the track of the last game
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


#ifndef PLAYERLIST_H
#define PLAYERLIST_H

#include <vector>

#include "cstring.h"
#include "vector.h"

//What the main menu shows after the next start of the game
class CPlayerList
{
public:
	struct SPlayer
	{
		CString name; //empty: the default name
		CString car; //data file
		CVector color;
		bool isHuman = true, automaticGearbox = true;
		int place = -1; //at the start: 1 is the first one; 0 = doesn't drive in this race; -1 = not known (older files)
		unsigned int driver = 0; //the number of a human player, for medals, career and statistics; 0 = none yet
		bool operator==(const SPlayer &p) const
		{ return name == p.name && car == p.car && (color - p.color).abs() < 0.001 && isHuman == p.isHuman && automaticGearbox == p.automaticGearbox && place == p.place && driver == p.driver; }
	};
	std::vector<SPlayer> m_Players;
	CString m_Track; //data file

	bool operator==(const CPlayerList &l) const { return m_Players == l.m_Players && m_Track == l.m_Track; }

	//False if there is no usable file. Cars and tracks that don't exist any more are empty.
	bool load(const CString &filename);
	bool save(const CString &filename) const;
};

#endif
