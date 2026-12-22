/***************************************************************************
 *                                                                         *
 *   This program is free software; you can redistribute it and/or modify  *
 *   it under the terms of the GNU General Public License as published by  *
 *   the Free Software Foundation; either version 2 of the License, or     *
 *   (at your option) any later version.                                   *
 *                                                                         *
 ***************************************************************************/

#ifndef USWINDOWS_H
#define USWINDOWS_H

//windows.h, without the macros that have the same names as something of ours

#ifdef _WIN32

#include <windows.h>

#undef near
#undef far
#undef LOBYTE
#undef HIBYTE
#undef VERTSIZE

#endif

#endif
