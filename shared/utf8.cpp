/***************************************************************************
                          utf8.cpp  -  Characters in texts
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

#include "utf8.h"

unsigned int utf8Next(const std::string &text, size_t &pos)
{
	unsigned char first = text[pos++];
	int extra = first >= 0xF0 && first < 0xF5 ? 3 : (first >= 0xE0 && first < 0xF0 ? 2 : (first >= 0xC2 && first < 0xE0 ? 1 : 0));
	if(extra == 0 || pos + extra > text.length()) return first;

	unsigned int code = first & (0x3F >> extra);
	for(int i = 0; i < extra; i++)
	{
		unsigned char c = text[pos + i];
		if((c & 0xC0) != 0x80) return first;
		code = (code << 6) | (c & 0x3F);
	}

	//Too long, surrogates, or too high
	const unsigned int smallest[] = {0, 0x80, 0x800, 0x10000};
	if(code < smallest[extra] || (code >= 0xD800 && code < 0xE000) || code > 0x10FFFF) return first;

	pos += extra;
	return code;
}

void utf8Append(std::string &text, unsigned int code)
{
	if(code < 0x80)
	{
		text += char(code);
		return;
	}
	int extra = code < 0x800 ? 1 : (code < 0x10000 ? 2 : 3);
	text += char((0xF80 >> extra & 0xFF) | code >> (6 * extra));
	while(extra-- > 0) text += char(0x80 | (code >> (6 * extra) & 0x3F));
}

unsigned int utf8Length(const std::string &text)
{
	unsigned int ret = 0;
	for(size_t pos = 0; pos < text.length(); ret++) utf8Next(text, pos);
	return ret;
}

CString utf8Left(const CString &text, unsigned int number)
{
	size_t pos = 0;
	for(; number > 0 && pos < text.length(); number--) utf8Next(text, pos);
	return text.mid(0, pos);
}

CString utf8Right(const CString &text, unsigned int number)
{
	unsigned int length = utf8Length(text);
	return number >= length ? text : text.mid(utf8Left(text, length - number).length());
}

std::string utf8Repair(const std::string &text)
{
	std::string ret;
	for(size_t pos = 0; pos < text.length();) utf8Append(ret, utf8Next(text, pos));
	return ret;
}
