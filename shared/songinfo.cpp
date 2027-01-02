/***************************************************************************
                          songinfo.cpp  -  Title and artist of the music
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


#include "songinfo.h"
#include "utf8.h"

#define MAX_LENGTH 100 //characters

/*
----------------------------------------
   TITLE
----------------------------------------
*/

//Music files can come from anywhere
static CString cleanText(const std::string &text)
{
	const std::string repaired = utf8Repair(text.substr(0, 1000));
	std::string ret;
	unsigned int length = 0;
	for(size_t pos = 0; pos < repaired.size() && length < MAX_LENGTH;)
	{
		const unsigned int code = utf8Next(repaired, pos);
		const bool space = code <= 32 || (code >= 127 && code <= 160);
		if(space && (ret.empty() || ret.back() == ' ')) continue;
		if(space) ret += ' ';
		else utf8Append(ret, code);
		length++;
	}
	while(!ret.empty() && ret.back() == ' ') ret.pop_back();
	return CString(ret.c_str());
}

CString SSongInfo::getText() const
{
	return artist == "" ? title : artist + " - " + title;
}

SSongInfo SSongInfo::find(const CString &filename, const std::vector<std::string> &comments, const std::vector<CString> &titles)
{
	SSongInfo ret;
	for(const std::string &c : comments)
	{
		const size_t pos = c.find('=');
		if(pos == std::string::npos) continue;
		std::string key = c.substr(0, pos);
		for(char &k : key) k = toupper((unsigned char)k);
		if(key == "TITLE" && ret.title == "") ret.title = cleanText(c.substr(pos + 1));
		if(key == "ARTIST" && ret.artist == "") ret.artist = cleanText(c.substr(pos + 1));
	}

	std::string name = filename.c_str();
	name = name.substr(name.find_last_of('/') + 1); //also if there is none
	for(const CString &line : titles)
	{
		const std::string l = line.c_str();
		const size_t tab1 = l.find('\t'), tab2 = tab1 == std::string::npos ? tab1 : l.find('\t', tab1 + 1);
		if(tab2 == std::string::npos || l.substr(0, tab1) != name) continue;
		if(ret.artist == "") ret.artist = cleanText(l.substr(tab1 + 1, tab2 - tab1 - 1));
		if(ret.title == "") ret.title = cleanText(l.substr(tab2 + 1));
	}
	if(ret.title != "") return ret;

	if(const size_t dot = name.find_last_of('.'); dot != std::string::npos && dot > 0) name.resize(dot);
	for(char &c : name)
		if(c == '_') c = ' ';
	const size_t line = name.find('-');
	if(ret.artist == "" && line != std::string::npos && line > 0 && line + 1 < name.size())
	{
		ret.artist = cleanText(name.substr(0, line));
		name = name.substr(line + 1);
	}
	ret.title = cleanText(name);
	return ret;
}
