/***************************************************************************
                          debug.cpp  -  Messages for developers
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
#include <cstdarg>
#include <cstdio>

#include "debug.h"

static bool _Debug = false;

void setDebug(bool debug)
{
	_Debug = debug;
}

bool isDebug()
{
	return _Debug;
}

void debugPrint(const char *format, ...)
{
	if(!_Debug) return;

	va_list args;
	va_start(args, format);
	vprintf(format, args);
	va_end(args);
}
