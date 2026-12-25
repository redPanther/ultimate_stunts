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

/*
----------------------------------------
   DISPLAY
----------------------------------------
*/

static const struct
{
	char c;
	uint8_t columns[5];
} letters[] = {
	{' ', {0x00, 0x00, 0x00, 0x00, 0x00}}, {'!', {0x00, 0x00, 0x5F, 0x00, 0x00}}, {'"', {0x00, 0x07, 0x00, 0x07, 0x00}},
	{'#', {0x14, 0x7F, 0x14, 0x7F, 0x14}}, {'&', {0x36, 0x49, 0x55, 0x22, 0x50}}, {'\'', {0x00, 0x05, 0x03, 0x00, 0x00}},
	{'(', {0x00, 0x1C, 0x22, 0x41, 0x00}}, {')', {0x00, 0x41, 0x22, 0x1C, 0x00}}, {'*', {0x14, 0x08, 0x3E, 0x08, 0x14}},
	{'+', {0x08, 0x08, 0x3E, 0x08, 0x08}}, {',', {0x00, 0x50, 0x30, 0x00, 0x00}}, {'-', {0x08, 0x08, 0x08, 0x08, 0x08}},
	{'.', {0x00, 0x60, 0x60, 0x00, 0x00}}, {'/', {0x20, 0x10, 0x08, 0x04, 0x02}}, {':', {0x00, 0x36, 0x36, 0x00, 0x00}},
	{';', {0x00, 0x56, 0x36, 0x00, 0x00}}, {'?', {0x02, 0x01, 0x51, 0x09, 0x06}},
	{'0', {0x3E, 0x51, 0x49, 0x45, 0x3E}}, {'1', {0x00, 0x42, 0x7F, 0x40, 0x00}}, {'2', {0x42, 0x61, 0x51, 0x49, 0x46}},
	{'3', {0x21, 0x41, 0x45, 0x4B, 0x31}}, {'4', {0x18, 0x14, 0x12, 0x7F, 0x10}}, {'5', {0x27, 0x45, 0x45, 0x45, 0x39}},
	{'6', {0x3C, 0x4A, 0x49, 0x49, 0x30}}, {'7', {0x01, 0x71, 0x09, 0x05, 0x03}}, {'8', {0x36, 0x49, 0x49, 0x49, 0x36}},
	{'9', {0x06, 0x49, 0x49, 0x29, 0x1E}},
	{'A', {0x7E, 0x11, 0x11, 0x11, 0x7E}}, {'B', {0x7F, 0x49, 0x49, 0x49, 0x36}}, {'C', {0x3E, 0x41, 0x41, 0x41, 0x22}},
	{'D', {0x7F, 0x41, 0x41, 0x22, 0x1C}}, {'E', {0x7F, 0x49, 0x49, 0x49, 0x41}}, {'F', {0x7F, 0x09, 0x09, 0x09, 0x01}},
	{'G', {0x3E, 0x41, 0x49, 0x49, 0x7A}}, {'H', {0x7F, 0x08, 0x08, 0x08, 0x7F}}, {'I', {0x00, 0x41, 0x7F, 0x41, 0x00}},
	{'J', {0x20, 0x40, 0x41, 0x3F, 0x01}}, {'K', {0x7F, 0x08, 0x14, 0x22, 0x41}}, {'L', {0x7F, 0x40, 0x40, 0x40, 0x40}},
	{'M', {0x7F, 0x02, 0x0C, 0x02, 0x7F}}, {'N', {0x7F, 0x04, 0x08, 0x10, 0x7F}}, {'O', {0x3E, 0x41, 0x41, 0x41, 0x3E}},
	{'P', {0x7F, 0x09, 0x09, 0x09, 0x06}}, {'Q', {0x3E, 0x41, 0x51, 0x21, 0x5E}}, {'R', {0x7F, 0x09, 0x19, 0x29, 0x46}},
	{'S', {0x46, 0x49, 0x49, 0x49, 0x31}}, {'T', {0x01, 0x01, 0x7F, 0x01, 0x01}}, {'U', {0x3F, 0x40, 0x40, 0x40, 0x3F}},
	{'V', {0x1F, 0x20, 0x40, 0x20, 0x1F}}, {'W', {0x3F, 0x40, 0x38, 0x40, 0x3F}}, {'X', {0x63, 0x14, 0x08, 0x14, 0x63}},
	{'Y', {0x07, 0x08, 0x70, 0x08, 0x07}}, {'Z', {0x61, 0x51, 0x49, 0x45, 0x43}},
	//A, O and U with two dots
	{'a', {0x7D, 0x12, 0x12, 0x12, 0x7D}}, {'o', {0x3D, 0x42, 0x42, 0x42, 0x3D}}, {'u', {0x3D, 0x40, 0x40, 0x40, 0x3D}}};

//0 if there is nothing similar
static char getSimpleLetter(unsigned int code)
{
	static const char latin1[] = "AAAAAAACEEEEIIIIDNOOOOOXOUUUUYTSAAAAAAACEEEEIIIIDNOOOOO/OUUUUYTY"; //from U+00C0
	static const char latinA[] = "AAAAAACCCCCCCCDDDDEEEEEEEEEEGGGGGGGGHHHHIIIIIIIIIIIIJJKKKLLLLLLLLLLNNNNNNNNN" //from U+0100
		"OOOOOOOORRRRRRSSSSSSSSTTTTTTUUUUUUUUUUUUWWYYYZZZZZZS";
	static_assert(sizeof(latin1) == 65 && sizeof(latinA) == 129);
	if(code >= 'a' && code <= 'z') return code - 'a' + 'A';
	if(code == 0xC4 || code == 0xE4) return 'a';
	if(code == 0xD6 || code == 0xF6) return 'o';
	if(code == 0xDC || code == 0xFC) return 'u';
	if(code < 128) return code;
	if(code >= 0xC0 && code < 0x100) return latin1[code - 0xC0];
	if(code >= 0x100 && code < 0x180) return latinA[code - 0x100];
	if(code == 0x2013 || code == 0x2014) return '-';
	if(code == 0x2018 || code == 0x2019) return '\'';
	if(code == 0x201C || code == 0x201D || code == 0x201E) return '"';
	return 0;
}

bool getDotText(const CString &text, std::vector<uint8_t> &columns)
{
	columns.clear();
	for(size_t pos = 0; pos < text.length();)
	{
		const unsigned int code = utf8Next(text, pos);
		const char c = getSimpleLetter(code);
		const int number = code == 0xDF ? 2 : 1; //the German sharp s becomes SS
		bool found = false;
		for(const auto &l : letters)
			if(l.c == c)
			{
				for(int i = 0; i < number; i++)
				{
					columns.insert(columns.end(), l.columns, l.columns + 5);
					columns.push_back(0);
				}
				found = true;
			}
		if(!found) return false;
	}
	return true;
}
