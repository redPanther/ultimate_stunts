/***************************************************************************
                          scenerypictures.h  -  The pictures for the scenery of a track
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

#ifndef SCENERYPICTURES_H
#define SCENERYPICTURES_H

#include <vector>

#include "cstring.h"

enum ePictureUse
{
	eCloudPicture,
	eHorizonPicture
};

//All files that fit, also the player's own ones. The current one is always there, wherever it is
std::vector<CString> getSceneryPictures(ePictureUse use, const CString &current);

//For the player
CString getPictureName(const CString &file);

#endif
