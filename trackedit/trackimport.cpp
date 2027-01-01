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

#include <algorithm>
#include <cctype>
#include <cmath>

#include <map>

#include "bound.h"
#include "cfile.h"
#include "datamanager.h"
#include "edittrack.h"
#include "hiscorefile.h"
#include "material.h"
#include "tilemodel.h"
#include "trackimport.h"
#include "translate.h"
#include "utf8.h"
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

CString getTrackName(const CString &filename)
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

//The characters of DOS from 128 on
static const unsigned short codePage437[128] = {
	0x00c7, 0x00fc, 0x00e9, 0x00e2, 0x00e4, 0x00e0, 0x00e5, 0x00e7, 0x00ea, 0x00eb, 0x00e8, 0x00ef, 0x00ee, 0x00ec, 0x00c4, 0x00c5,
	0x00c9, 0x00e6, 0x00c6, 0x00f4, 0x00f6, 0x00f2, 0x00fb, 0x00f9, 0x00ff, 0x00d6, 0x00dc, 0x00a2, 0x00a3, 0x00a5, 0x20a7, 0x0192,
	0x00e1, 0x00ed, 0x00f3, 0x00fa, 0x00f1, 0x00d1, 0x00aa, 0x00ba, 0x00bf, 0x2310, 0x00ac, 0x00bd, 0x00bc, 0x00a1, 0x00ab, 0x00bb,
	0x2591, 0x2592, 0x2593, 0x2502, 0x2524, 0x2561, 0x2562, 0x2556, 0x2555, 0x2563, 0x2551, 0x2557, 0x255d, 0x255c, 0x255b, 0x2510,
	0x2514, 0x2534, 0x252c, 0x251c, 0x2500, 0x253c, 0x255e, 0x255f, 0x255a, 0x2554, 0x2569, 0x2566, 0x2560, 0x2550, 0x256c, 0x2567,
	0x2568, 0x2564, 0x2565, 0x2559, 0x2558, 0x2552, 0x2553, 0x256b, 0x256a, 0x2518, 0x250c, 0x2588, 0x2584, 0x258c, 0x2590, 0x2580,
	0x03b1, 0x00df, 0x0393, 0x03c0, 0x03a3, 0x03c3, 0x00b5, 0x03c4, 0x03a6, 0x0398, 0x03a9, 0x03b4, 0x221e, 0x03c6, 0x03b5, 0x2229,
	0x2261, 0x00b1, 0x2265, 0x2264, 0x2320, 0x2321, 0x00f7, 0x2248, 0x00b0, 0x2219, 0x00b7, 0x221a, 0x207f, 0x00b2, 0x25a0, 0x00a0};

//A text that ends with 0, or at the end of the field
static CString getText(const CBinBuffer &data, size_t pos, size_t length)
{
	std::string ret;
	for(size_t i = pos; i < pos + length && data[i] != 0; i++)
		if(data[i] >= 32 && data[i] != 127) utf8Append(ret, data[i] < 128 ? data[i] : codePage437[data[i] - 128]);
	while(!ret.empty() && (ret.back() == '.' || ret.back() == ' ')) ret.pop_back(); //unused places only have dots
	return ret.c_str();
}

//See https://wiki.stunts.hu/wiki/Highscore_file_format
CHiscore readStuntsTimes(const CBinBuffer &data)
{
	const unsigned int number = 7, size = 52, unused = 0xffff;
	CHiscore ret;
	if(data.size() != number * size) return ret;
	for(unsigned int i = 0; i < number; i++)
	{
		const size_t pos = i * size;
		const unsigned int time = data[pos + 50] | (data[pos + 51] << 8); //in 0.05 s
		SHiscoreEntry e;
		e.name = getText(data, pos, 17);
		e.carname = getText(data, pos + 17, 21);
		e.time = 0.05 * time;
		e.isNew = false;
		if(time == 0 || time == unused || (e.name == "" && e.carname == "")) continue;
		if(e.name == "") e.name = "?"; //the player has not entered one
		ret.push_back(e);
	}
	return ret;
}

void importStuntsTimes(const CHiscore &times, const CString &trackFile)
{
	if(times.empty()) return;
	CHiscoreFile file(trackFile, ORIGINAL_TIMES);
	CHiscore known = file.getEntries(), added;
	for(const SHiscoreEntry &e : times)
	{
		auto isSame = [&e](const SHiscoreEntry &o)
		{ return o.name == e.name && o.carname == e.carname && fabsf(o.time - e.time) < 0.01; };
		if(std::any_of(known.begin(), known.end(), isSame)) continue;
		known.push_back(e);
		added.push_back(e);
	}
	if(!added.empty()) file.addEntries(added);
}

//The name without extension, in lower case: the same for a track and its times
static CString getKey(const CString &filename)
{
	CString ret = filename.mid(0, filename.length() - 4);
	return ret.toLower();
}

std::vector<SStuntsTrack> readStuntsTracks(const CString &filename)
{
	std::vector<SStuntsTrack> ret;
	if(!fileExists(filename)) return ret;
	CBinBuffer data = CFile(filename).readBytes(MAX_FILE_SIZE);

	//Large collections have some names twice, in several folders; Windows doesn't see a difference between upper and lower case
	std::map<CString, CBinBuffer> known;
	std::map<CString, CHiscore> times;
	auto add = [&](const CString &name, const CBinBuffer &content)
	{
		SStuntsTrack track;
		if(const auto t = times.find(getKey(name)); t != times.end()) track.times = t->second;
		const CString base = getTrackName(name);
		if(base == "" || !track.file.load(content)) return;
		for(int i = 1;; i++)
		{
			track.name = i == 1 ? base : base + "_" + i;
			CString lower = track.name;
			lower.toLower();
			auto other = known.find(lower);
			if(other != known.end() && other->second == content)
			{
				//The same track again, maybe with other times
				for(SStuntsTrack &t : ret)
					if(t.name == track.name) t.times.insert(t.times.end(), track.times.begin(), track.times.end());
				return;
			}
			if(other != known.end()) continue;
			known[lower] = content;
			break;
		}
		ret.push_back(track);
	};
	if(data.size() > 2 && data[0] == 'P' && data[1] == 'K')
	{
		for(const SZipEntry &entry : readZip(data, ".hig", 4096)) times[getKey(entry.name)] = readStuntsTimes(entry.data);
		for(const SZipEntry &entry : readZip(data, ".trk", 65536)) add(entry.name, entry.data);
		for(const SZipEntry &entry : readZip(data, ".tr2", 1024 * 1024)) add(entry.name, entry.data);
	}
	else
	{
		for(const char *extension : {".hig", ".HIG"})
			if(const CString file = filename.mid(0, filename.length() - 4) + extension; fileExists(file))
				times[getKey(filename)] = readStuntsTimes(CFile(file).readBytes(4096));
		add(filename, data);
	}
	return ret;
}

CString getLeftOutText(const CTRKFile::SLeftOut &left)
{
	CString ret;
	auto add = [&ret](const CString &text)
	{ ret += (ret == "" ? CString("") : CString(", ")) + text; };
	if(left.hills) add(_("hills are lower or flat"));
	if(left.ground) add(_("sand, snow, ice or asphalt beside the road"));
	if(left.changedTiles > 0) add(CString().format(_("%d road parts look different"), 100, left.changedTiles));
	if(left.tiles > 0) add(CString().format(_("%d road parts are missing"), 100, left.tiles));
	if(left.objects > 0) add(CString().format(_("%d objects are missing"), 100, left.objects));
	if(left.rules) add(_("checkpoints and laps"));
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
