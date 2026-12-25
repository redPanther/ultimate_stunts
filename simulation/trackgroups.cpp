/***************************************************************************
                          trackgroups.cpp  -  Favorite tracks, and packs of tracks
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



#include "datafile.h"
#include "trackgroups.h"
#include "utf8.h"

#define HEADER "TRACKLIST 1"
#define MAX_LENGTH 40 //of the name of a pack

static CString cleanText(const CString &text, unsigned int maxLength)
{
	CString ret;
	for(unsigned char c : utf8Repair(text))
		if(c >= 32 && c != 127) ret += char(c); //tabs would confuse the file
	return utf8Left(ret, maxLength);
}

CString CTrackGroups::getPackName(const CString &filename)
{
	std::string name = filename.c_str();
	name = name.substr(name.find_last_of("/\\") + 1);
	if(const size_t dot = name.find_last_of('.'); dot != std::string::npos && dot > 0) name.resize(dot);
	return cleanText(name.c_str(), MAX_LENGTH);
}

void CTrackGroups::setFavorite(const CString &track, bool favorite)
{
	if(favorite) m_Favorites.insert(track);
	else m_Favorites.erase(track);
}

CString CTrackGroups::getPack(const CString &track) const
{
	const auto i = m_Packs.find(track);
	return i == m_Packs.end() ? CString("") : i->second;
}

void CTrackGroups::setPack(const CString &track, const CString &pack)
{
	if(pack == "") m_Packs.erase(track);
	else m_Packs[track] = pack;
}

void CTrackGroups::removeTrack(const CString &track)
{
	m_Favorites.erase(track);
	m_Packs.erase(track);
}

bool CTrackGroups::isBefore(const CString &a, const CString &b)
{
	auto isDigit = [](char c)
	{ return c >= '0' && c <= '9'; };
	auto lower = [](char c)
	{ return int((unsigned char)(c >= 'A' && c <= 'Z' ? c - 'A' + 'a' : c)); };
	const char *p = a.c_str(), *q = b.c_str();
	while(*p != 0 && *q != 0)
	{
		if(isDigit(*p) && isDigit(*q))
		{
			//The longer number is the higher one; they can be too long for an integer
			while(*p == '0') p++;
			while(*q == '0') q++;
			int lengthP = 0, lengthQ = 0;
			while(isDigit(p[lengthP])) lengthP++;
			while(isDigit(q[lengthQ])) lengthQ++;
			if(lengthP != lengthQ) return lengthP < lengthQ;
			for(; lengthP > 0; lengthP--, p++, q++)
				if(*p != *q) return *p < *q;
			continue;
		}
		if(lower(*p) != lower(*q)) return lower(*p) < lower(*q);
		p++;
		q++;
	}
	if(*p != 0 || *q != 0) return *p == 0;
	return a < b; //for example "a1" and "a01"
}

bool CTrackGroups::load(const CString &filename)
{
	m_Favorites.clear();
	m_Packs.clear();
	if(!dataFileExists(filename, true)) return false;
	CDataFile f(filename);
	if(f.readl() != HEADER) return false;

	const int maxLines = 200000;
	for(int i = 0; i < maxLines; i++)
	{
		const CString line = f.readl();
		if(line == "END" || line == "\n") break;
		const int tab = line.inStr('\t');
		if(tab < 0) continue;
		const CString key = line.mid(0, tab), rest = line.mid(tab + 1);
		if(key == "favorite" && rest != "") m_Favorites.insert(cleanText(rest, 250));
		const int tab2 = rest.inStr('\t');
		if(key != "pack" || tab2 < 0) continue;
		const CString pack = cleanText(rest.mid(0, tab2), MAX_LENGTH), track = cleanText(rest.mid(tab2 + 1), 250);
		if(pack != "" && track != "") m_Packs[track] = pack;
	}
	return true;
}

bool CTrackGroups::save(const CString &filename) const
{
	CDataFile f;
	if(!f.open(filename, true)) return false;
	f.writel(HEADER);
	for(const CString &t : m_Favorites) f.writel("favorite\t" + t);
	for(const auto &p : m_Packs) f.writel("pack\t" + p.second + "\t" + p.first);
	f.writel("END");
	f.close();
	return true;
}
