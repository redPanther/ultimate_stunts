/***************************************************************************
                          songtest.cpp  -  Titles for the car radio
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

#include <cstdio>

#include "songinfo.h"

static int failures = 0;

static void check(bool ok, const char *what)
{
	fprintf(stderr, "%s %s\n", ok ? "ok  " : "FAIL", what);
	if(!ok) failures++;
}

static CString getText(const char *file, const std::vector<std::string> &comments = {}, const std::vector<CString> &titles = {})
{
	return SSongInfo::find(file, comments, titles).getText();
}

int main(int, char *[])
{
	const std::vector<CString> titles = {"#a comment", "one\ttab", "a.ogg\tSomebody\tA song", "b-c.ogg\t\tJust a title"};
	check(getText("music/x.ogg", {"encoder=abc", "title=Night drive", "Artist=The Band", "TITLE=other"}) == "The Band - Night drive", "from the file");
	check(getText("music/a.ogg", {}, titles) == "Somebody - A song" && getText("music/b-c.ogg", {}, titles) == "Just a title", "from the list");
	check(getText("music/a.ogg", {"TITLE=Another one"}, titles) == "Somebody - Another one", "from both");
	check(getText("music/Some_Band-My_song.ogg") == "Some Band - My song" && getText("song.ogg") == "song" && getText("music/-x-.wav") == "-x-", "from the name");
	check(getText("music/x.ogg", {"TITLE=\n\t ", "=", "ARTIST", ""}) == "x", "empty comments");
	check(getText("music/x.ogg", {"TITLE=a\tb\n\nc\x01 "}) == "a b c", "strange characters");
	check(getText("music/x.ogg", {"TITLE=" + std::string(100000, 'x')}).length() == 100, "a very long title");
	check(getText("music/x.ogg", {"TITLE=Caf\xe9"}) == "Caf\xc3\xa9", "ISO 8859-1");

	std::vector<uint8_t> dots, other;
	check(getDotText("Ab 1!", dots) && dots.size() == 30 && getDotText("AB 1!", other) && dots == other, "letters of dots");
	check(getDotText("\xc3\x89\xc3\x9f\xc5\x82\xc5\x91", dots) && getDotText("ESSLO", other) && dots == other, "accents");
	check(getDotText("\xc3\x84\xc3\xb6", dots) && dots.size() == 12 && getDotText("AO", other) && dots != other && getDotText("\xc3\xa4\xc3\x96", other) && dots == other, "two dots stay");
	bool all = true;
	for(unsigned int code = 0xC0; code < 0x180; code++)
	{
		const char text[] = {char(0xC0 | (code >> 6)), char(0x80 | (code & 63)), 0};
		if(!getDotText(text, dots)) all = false;
	}
	check(all, "all Latin letters");
	check(!getDotText("\xd0\x9c\xd0\xb8\xd1\x80", dots), "no Cyrillic letters");
	check(getDotText("", dots) && dots.empty(), "an empty text");
	return failures == 0 ? 0 : 1;
}
