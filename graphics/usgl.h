/***************************************************************************
 *                                                                         *
 *   This program is free software; you can redistribute it and/or modify  *
 *   it under the terms of the GNU General Public License as published by  *
 *   the Free Software Foundation; either version 2 of the License, or     *
 *   (at your option) any later version.                                   *
 *                                                                         *
 ***************************************************************************/

#ifndef USGL_H
#define USGL_H

//OpenGL. The header of Windows needs windows.h, and only knows version 1.1

#ifdef _WIN32
#include <windows.h>
#undef near
#undef far
#endif

#include <GL/gl.h>

#ifdef _WIN32
#include <GL/glext.h>
#endif

#endif
