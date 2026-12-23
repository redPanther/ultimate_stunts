/***************************************************************************
                          aldevice.h  -  The OpenAL device, and loading wave files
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

#ifndef ALDEVICE_H
#define ALDEVICE_H

#include <AL/al.h>

#include "cstring.h"

bool openSoundDevice();
void closeSoundDevice();

//Returns 0 if it fails
ALuint loadWaveFile(const CString &filename);

#endif
