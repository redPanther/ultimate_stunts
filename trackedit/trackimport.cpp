/***************************************************************************
                          trackimport.cpp  -  Making tracks from files of the original Stunts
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

#include <cctype>

#include "bound.h"
#include "cfile.h"
#include "datamanager.h"
#include "edittrack.h"
#include "material.h"
#include "tilemodel.h"
#include "trackimport.h"
#include "zipfile.h"

#define MAX_FILE_SIZE (32 * 1024 * 1024)

//The tiles without graphics
class CImportManager : public CDataManager
{
protected:
	CDataObject *createObject(const CString &filename, const CParamList &plist, CDataObject::eDataType type) override
	{
		CDataObject *obj = CDataManager::createObject(filename, plist, type);
		if(obj != nullptr) return obj;
		if(type == CDataObject::eMaterial) return new CMaterial(this);
		if(type == CDataObject::eTileModel) return new CTileModel(this);
		return nullptr;
	}
};

static CString getTrackName(const CString &filename)
{
	CString ret;
	for(unsigned int i = 0; i < filename.length(); i++)
	{
		unsigned char c = filename[i];
		if(c == '/' || c == '\\') ret = "";
		else ret += (char)(c < 128 && (isalnum(c) || c == '-' || c == '_' || c == '.' || c == ' ') ? c : '_');
	}
	int dot = -1;
	for(unsigned int i = 0; i < ret.length(); i++)
		if(ret[i] == '.') dot = i;
	if(dot >= 0) ret = ret.mid(0, dot);
	while(ret != "" && (ret[0] == '.' || ret[0] == ' ')) ret = ret.mid(1); //would be a hidden file
	return ret;
}

std::vector<SStuntsTrack> readStuntsTracks(const CString &filename)
{
	std::vector<SStuntsTrack> ret;
	if(!fileExists(filename)) return ret;
	CBinBuffer data = CFile(filename).readBytes(MAX_FILE_SIZE);

	auto add = [&ret](const CString &name, const CBinBuffer &content)
	{
		SStuntsTrack track;
		track.name = getTrackName(name);
		if(track.name != "" && track.file.load(content)) ret.push_back(track);
	};
	if(data.size() > 2 && data[0] == 'P' && data[1] == 'K')
		for(const SZipEntry &entry : readZip(data, ".trk", 65536)) add(entry.name, entry.data);
	else
		add(filename, data);
	return ret;
}

bool importStuntsTrack(const CTRKFile &file, const CString &trackFile)
{
	CImportManager manager;
	CEditTrack track(&manager);
	if(!track.import(file) || !track.hasFinish()) return false;
	track.deleteUnusedTiles();
	track.minimizeHeight();
	return track.save(trackFile);
}
