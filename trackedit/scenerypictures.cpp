/***************************************************************************
                          scenerypictures.cpp  -  The pictures for the scenery of a track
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

#include <algorithm>

#include "scenerypictures.h"
#include "datafile.h"
#include "translate.h"

#define PICTURE_FOLDER "environment/"

static CString getExtension(const CString &file)
{
	for(int i = int(file.length()) - 1; i >= 0 && file[i] != '/'; i--)
		if(file[i] == '.') return CString(file.mid(i)).toLower();
	return "";
}

std::vector<CString> getSceneryPictures(ePictureUse use, const CString &current)
{
	std::vector<CString> ret;
	for(const CString &file : getDataDirContents(PICTURE_FOLDER))
	{
		const CString extension = getExtension(file), name = CString(file).toLower();
		if(file[0] == '.' || (extension != ".png" && extension != ".jpg" && extension != ".jpeg" && extension != ".rgb" && extension != ".rgba")) continue;

		//Pictures with other names can be anything, so they are in both lists
		if(name == "spheremap.rgb") continue; //only for reflections
		if(name.inStr(use == eCloudPicture ? "horizon" : "clouds") >= 0) continue;
		ret.push_back(CString(PICTURE_FOLDER) + file);
	}
	if(current != "" && std::find(ret.begin(), ret.end(), current) == ret.end()) ret.push_back(current);
	std::sort(ret.begin(), ret.end());
	return ret;
}

CString getPictureName(const CString &file)
{
	const struct
	{
		const char *file;
		CString name;
	} names[] = {
		{PICTURE_FOLDER "alpine-horizon.png", _("Mountains")},
		{PICTURE_FOLDER "balaton-horizon.png", _("Hills and a lake")},
		{PICTURE_FOLDER "clouds.rgba", _("Clouds")},
		{PICTURE_FOLDER "desert-horizon.png", _("Desert")},
		{PICTURE_FOLDER "heaped-clouds.png", _("Heaped clouds")},
		{PICTURE_FOLDER "kyoto-horizon.png", _("Forest lake")},
		{PICTURE_FOLDER "london-horizon.png", _("City")},
		{PICTURE_FOLDER "tropical-horizon.png", _("Tropical coast")},
		{PICTURE_FOLDER "veil-clouds.png", _("Veil clouds")},
		{PICTURE_FOLDER "winter-horizon.png", _("Snowy mountains")}};
	for(const auto &n : names)
		if(file == n.file) return n.name;

	const CString known = PICTURE_FOLDER;
	const CString name = file.mid(0, known.length()) == known ? file.mid(known.length()) : file;
	return name.mid(0, name.length() - getExtension(name).length());
}
