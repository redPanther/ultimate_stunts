/***************************************************************************
                          utf8.h  -  Characters in texts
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

#ifndef UTF8_H
#define UTF8_H

#include <string>

#include "cstring.h"

/*
All texts are UTF-8. Older versions used ISO 8859-1, and their settings, results and network
messages can still contain it. So bytes that are not valid UTF-8 are read as ISO 8859-1.
*/

//The character that starts at pos; pos is moved to the next one. pos must be inside the text.
unsigned int utf8Next(const std::string &text, size_t &pos);

void utf8Append(std::string &text, unsigned int code);

//The number of characters, not of bytes
unsigned int utf8Length(const std::string &text);

//The first or last characters
CString utf8Left(const CString &text, unsigned int number);
CString utf8Right(const CString &text, unsigned int number);

//Replaces ISO 8859-1 by UTF-8. Valid UTF-8 is not changed.
std::string utf8Repair(const std::string &text);

#endif
