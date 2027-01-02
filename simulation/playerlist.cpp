/***************************************************************************
                          playerlist.cpp  -  The players and the track of the last game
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
#include <algorithm>
#include <cstdio>

#include "datafile.h"
#include "playerlist.h"

#define HEADER "PLAYERS"
#define MAX_PLAYERS 32
#define MAX_NAME 200 //bytes

//Line breaks and tabs would confuse the file and the menus
static CString cleanText(const CString &text)
{
	CString ret;
	for(unsigned char c : text)
		if(c >= 32 && c != 127) ret += char(c);
	return ret.length() > MAX_NAME ? CString("") : ret;
}

static CString findFile(const CString &file, const CString &folder, const CString &extension)
{
	const bool ok = file.mid(0, folder.length()) == folder && file.right(extension.length()) == extension &&
		file.inStr("..") < 0 && dataFileExists(file, true);
	return ok ? file : CString("");
}

bool CPlayerList::load(const CString &filename)
{
	m_Players.clear();
	m_Track = "";
	if(!dataFileExists(filename, true)) return false;
	CDataFile f(filename);
	if(f.readl() != HEADER) return false;

	const int maxLines = 1000;
	for(int i = 0; i < maxLines; i++)
	{
		const CString line = f.readl();
		if(line == "END" || line == "\n") break;
		const int space = line.inStr(' ');
		const CString key = space < 0 ? line : line.mid(0, space);
		CString value = cleanText(space < 0 ? CString("") : line.mid(space + 1));
		if(key == "track") m_Track = findFile(value, "tracks/", ".track");
		if(key == "player")
		{
			if(m_Players.size() >= MAX_PLAYERS) break;
			m_Players.push_back(SPlayer());
		}
		if(m_Players.empty()) continue;

		SPlayer &p = m_Players.back();
		if(key == "name") p.name = value;
		else if(key == "car") p.car = findFile(value, "cars/", ".conf");
		else if(key == "type") p.isHuman = value != "computer";
		else if(key == "place") p.place = std::clamp(value.toInt(), 0, MAX_PLAYERS);
		else if(key == "driver") p.driver = std::clamp(value.toInt(), 0, 1000000);
		else if(key == "gearbox") p.automaticGearbox = value != "manual";
		else if(key == "color")
		{
			auto limit = [](float c)
			{ return c > 0.0f ? std::min(c, 1.0f) : 0.0f; };
			const CVector c = value.toVector();
			p.color = CVector(limit(c.x), limit(c.y), limit(c.z));
		}
	}
	return !m_Players.empty();
}

bool CPlayerList::save(const CString &filename) const
{
	CDataFile f;
	if(!f.open(filename, true)) return false;
	f.writel(HEADER);
	f.writel("track " + m_Track);
	for(const SPlayer &p : m_Players)
	{
		f.writel("player");
		f.writel("name " + cleanText(p.name));
		f.writel("car " + p.car);
		f.writel(CString().format("color %.3f,%.3f,%.3f", 60, p.color.x, p.color.y, p.color.z));
		f.writel(p.isHuman ? "type human" : "type computer");
		f.writel(p.automaticGearbox ? "gearbox automatic" : "gearbox manual");
		if(p.place >= 0) f.writel(CString("place ") + p.place);
		if(p.driver > 0) f.writel(CString("driver ") + p.driver);
	}
	f.writel("END");
	f.close();
	return true;
}
