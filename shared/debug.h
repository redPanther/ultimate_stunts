/***************************************************************************
                          debug.h  -  Messages for developers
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
#ifndef DEBUG_H
#define DEBUG_H

//Messages that only help to find problems in the program are shown after "--debug".
//Errors that a player should know about are written with printf() instead.
void setDebug(bool debug);
bool isDebug();

#ifdef __GNUC__
__attribute__((format(printf, 1, 2)))
#endif
void debugPrint(const char *format, ...);

#endif
