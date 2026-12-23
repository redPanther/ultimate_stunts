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

#include "uswindows.h"

#ifdef __APPLE__
#include "SDL_opengl.h" //the header of macOS lacks the types of the newer functions
#else
#include <GL/gl.h>
#endif

#ifdef _WIN32
#include <GL/glext.h>
#endif

#endif
