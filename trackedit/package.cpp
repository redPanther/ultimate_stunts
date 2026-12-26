/***************************************************************************
                          package.cpp  -  Sharing tracks and new tiles in zip files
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
#include <cmath>
#include <algorithm>
#include <cstdlib>
#include <cstring>
#include <set>

#include "datafile.h"
#include "glbfile.h"
#include "image.h"
#include "lconfig.h"
#include "package.h"
#include "stuntscockpit.h"
#include "trackimport.h"
#include "translate.h"
#include "usmacros.h"

#define FORMAT_VERSION 1
#define MAX_PACKAGE_SIZE (64 * 1024 * 1024)
#define MAX_FILE_SIZE (16 * 1024 * 1024)
#define MAX_TOTAL_SIZE (128 * 1024 * 1024) //unpacked
#define MAX_TRACK_SIZE (4 * 1024 * 1024)
#define MAX_IMAGE_SIZE 4096 //pixels
#define MAX_CONF_SIZE (256 * 1024)
#define MAX_CARS 200
#define MAX_VERTICES 200000
#define MAX_ROUTES 8
#define MAX_DISTANCE 8 //tiles

#define TEMP_FILE "packages/check.tmp"

std::vector<CString> STilePack::getTiles() const
{
	std::vector<CString> ret;
	for(const SZipEntry &f : files)
		if(f.name != "pack.conf" && f.name.right(5) == ".conf") ret.push_back("tiles/" + id + "/" + f.name);
	return ret;
}

/*
----------------------------------------
   CHECKING
----------------------------------------
*/

//Letters, numbers, and in the middle also - _ and .
static bool isSafeName(const CString &name, const char *extra)
{
	if(name == "" || name.length() > 64 || !isalnum((unsigned char)name[0]) || name.right(1) == ".") return false;
	for(unsigned char c : name)
		if(c >= 128 || !(isalnum(c) || CString(extra).inStr(c) >= 0)) return false;

	//Windows has devices with these names, also with an extension
	CString upper = name.mid(0, name.inStr('.') < 0 ? name.length() : name.inStr('.'));
	upper.toUpper();
	for(const char *device : {"CON", "PRN", "AUX", "NUL"})
		if(upper == device) return false;
	return !(upper.length() == 4 && (upper.mid(0, 3) == "COM" || upper.mid(0, 3) == "LPT") && isdigit((unsigned char)upper[3]));
}

//Some classes can only read files
class CTempFile
{
public:
	CTempFile(const CBinBuffer &data)
	{
		CDataFile f;
		m_Ok = f.open(TEMP_FILE, true);
		if(!m_Ok) return;
		f.writeBytes(data);
		m_FullName = f.useExtern();
	}
	~CTempFile() { deleteDataFile(TEMP_FILE); }

	bool m_Ok;
	CString m_FullName;
};

static std::vector<CString> split(CString text, char separator)
{
	std::vector<CString> ret;
	while(text != "")
	{
		int pos = text.inStr(separator);
		CString part = pos < 0 ? text : text.mid(0, pos);
		text = pos < 0 ? CString("") : text.mid(pos + 1);
		while(part != "" && part[0] == ' ') part = part.mid(1);
		while(part != "" && part.right(1) == " ") part = part.mid(0, part.length() - 1);
		if(part != "") ret.push_back(part);
	}
	return ret;
}

static const SZipEntry *findFile(const STilePack &pack, const CString &name)
{
	for(const SZipEntry &f : pack.files)
		if(f.name == name) return &f;
	return nullptr;
}

//Can a tile use this file? Either it is in the same pack, or it is a texture of the game.
static bool isAvailable(const STilePack &pack, const CString &file, bool texture)
{
	const CString folder = "tiles/" + pack.id + "/";
	if(file.mid(0, folder.length()) == folder) return findFile(pack, file.mid(folder.length())) != nullptr;
	return texture && file.mid(0, 9) == "textures/" && isSafeName(file.mid(9), "-_.") && dataFileExists(file);
}

static CString checkModel(const SZipEntry &file, int numTextures)
{
	CGLBFile model;
	{
		CTempFile temp(file.data);
		if(!temp.m_Ok || !model.load(TEMP_FILE) || model.m_Primitives.empty())
			return CString().format(_("%s is not a model of this game"), 300, file.name.c_str());
	}
	size_t vertices = 0;
	for(const CGLBFile::SPrimitive &p : model.m_Primitives)
	{
		vertices += p.vertex.size();
		bool ok = vertices <= MAX_VERTICES && p.material.Texture < numTextures;
		for(int t : p.animation.textures)
			if(t >= numTextures) ok = false;
		if((p.animation.AnimationFlags & 2) != 0 && (p.animation.textures.empty() || !(p.animation.texturePeriod > 0.001))) ok = false;
		for(const CGLBFile::SVertex &v : p.vertex)
			if(!(v.pos.abs() < MAX_DISTANCE * TILESIZE)) ok = false;
		if(!ok) return CString().format(_("The model %s doesn't fit to its tile"), 300, file.name.c_str());
	}
	return "";
}

static CString checkImage(const SZipEntry &file)
{
	bool ok = false;
	CTempFile temp(file.data);
	if(temp.m_Ok)
		if(RGBImageRec *image = GenericImageLoad(temp.m_FullName.c_str()); image != nullptr)
		{
			ok = image->sizeX > 0 && image->sizeY > 0 && image->sizeX <= MAX_IMAGE_SIZE && image->sizeY <= MAX_IMAGE_SIZE;
			free(image->data);
			free(image);
		}
	return ok ? CString("") : CString().format(_("%s is not a picture, or too large"), 300, file.name.c_str());
}

static CString checkRoutes(const CLConfig &conf, const CString &file)
{
	const CString error = CString().format(_("The road of the tile %s is not valid"), 300, file.c_str());
	const int number = conf.getValue("routes", "number").toInt();
	if(number < 0 || number > MAX_ROUTES) return error;
	for(int i = 0; i < number; i++)
		for(const CString side : {"in", "out"})
		{
			const CString section = CString("route") + i;
			const int ends = conf.getValue(section, side + "_number").toInt();
			if(ends < 1 || ends > MAX_ROUTES) return error;
			for(int j = 0; j < ends; j++)
			{
				const CVector v = conf.getValue(section, side + "_" + j).toVector();
				if(!(v.abs() > 0.5) || !(v.abs() < MAX_DISTANCE)) return error;
			}
		}
	return "";
}

static CString checkPack(STilePack &pack)
{
	{
		CTempFile temp(findFile(pack, "pack.conf")->data);
		CLConfig conf(temp.m_FullName);
		if(!temp.m_Ok || conf.getValue("pack", "format").toInt() < 1) return _("This tile package has no valid pack.conf");
		if(conf.getValue("pack", "format").toInt() > FORMAT_VERSION) return _("This tile package needs a newer version of the game");
		pack.id = conf.getValue("pack", "id");
		pack.name = conf.getValue("pack", "name");
		pack.author = conf.getValue("pack", "author");
	}
	CString lower = pack.id;
	if(!isSafeName(pack.id, "-_") || lower.toLower() != pack.id) return _("This tile package has no valid pack.conf");
	if(pack.name == "") pack.name = pack.id;

	std::set<CString> names; //Windows doesn't see a difference between upper and lower case
	for(const SZipEntry &f : pack.files)
	{
		CString name = f.name, extension;
		name.toLower();
		for(const char *e : {".conf", ".glb", ".png", ".jpg", ".txt"})
			if(name.right(strlen(e)) == e) extension = e;
		if(!isSafeName(f.name, "-_.") || extension == "" || !names.insert(name).second)
			return CString().format(_("The file %s is not allowed in a tile package"), 300, f.name.c_str());
		if(extension != ".png" && extension != ".jpg") continue;
		if(CString error = checkImage(f); error != "") return error;
	}

	if(pack.getTiles().empty()) return _("There are no tiles in this tile package");
	for(const SZipEntry &f : pack.files)
	{
		if(f.name == "pack.conf" || f.name.right(5) != ".conf") continue;
		CTempFile temp(f.data);
		CLConfig conf(temp.m_FullName);
		const CString model = conf.getValue("model", "glbfile");
		const std::vector<CString> textures = split(conf.getValue("model", "textures"), ';');
		for(const CString &texture : textures)
		{
			const CString file = split(texture, ' ')[0];
			if(!isAvailable(pack, file, true))
				return CString().format(_("The tile %s needs a missing file: %s"), 400, f.name.c_str(), file.c_str());
		}
		if(!isAvailable(pack, model, false) || model.right(4) != ".glb")
			return CString().format(_("The tile %s needs a missing file: %s"), 400, f.name.c_str(), model.c_str());
		if(CString error = checkRoutes(conf, f.name); error != "") return error;
		if(CString error = checkModel(*findFile(pack, model.mid(("tiles/" + pack.id + "/").length())), textures.size()); error != "") return error;
	}
	return "";
}

//Collects the files that the car uses; all others are ignored. files: from the .zip file, folder: where the car is there
static CString checkCar(SCarPack &car, const std::vector<SZipEntry> &files, const CString &folder, const CLConfig &conf)
{
	auto fail = [&car](const CString &file)
	{ return CString().format(_("The car %s needs a file that is missing or damaged: %s"), 400, car.id.c_str(), file.c_str()); };
	auto find = [&](const CString &name) -> const SZipEntry *
	{
		for(const SZipEntry &e : files)
			if(e.name == folder + name) return &e;
		return nullptr;
	};
	//Either it is in the folder of the car, or it is a file of the game
	auto add = [&](const CString &file, const std::vector<const char *> &extensions) -> const SZipEntry *
	{
		if(file.mid(0, 5) != "cars/") return nullptr;
		const CString name = file.mid(5), dir = name.mid(0, std::max(0, name.inStr('/')));
		if(name.mid(0, dir.length() + 1) != dir + "/" || dir != car.id || !isSafeName(name.mid(dir.length() + 1), "-_.")) return nullptr;
		if(std::none_of(extensions.begin(), extensions.end(), [&](const char *e) { return name.right(strlen(e)) == e; })) return nullptr;
		const SZipEntry *found = find(name);
		if(found == nullptr) return nullptr;
		if(std::none_of(car.files.begin(), car.files.end(), [&](const SZipEntry &e) { return e.name == name; })) car.files.push_back({name, found->data});
		return found;
	};
	auto isFromGame = [&](const CString &file)
	{
		if(file.mid(0, 5) != "cars/") return false;
		const CString name = file.mid(5);
		const int slash = name.inStr('/');
		return slash > 0 && name.mid(0, slash) != car.id && isSafeName(name.mid(0, slash), "-_") && isSafeName(name.mid(slash + 1), "-_.") && dataFileExists(file);
	};

	for(const char *section : {"body", "frontwheels", "rearwheels"})
	{
		const CString file = conf.getValue(section, "geometry");
		if(isFromGame(file) && file.right(4) == ".glb") continue;
		const SZipEntry *found = add(file, {".glb"});
		if(found == nullptr || checkModel(*found, 1) != "") return fail(file); //only the license plate has a texture
	}
	const std::pair<const char *, const char *> pictures[] = {{"skin", "texture"}, {"dashboard", "background_tex"}, {"dashboard", "crash_background_tex"},
		{"dashboard", "crash_tex"}, {"dashboard", "steer_tex"}, {"dashboard", "analog_vel_tex"}, {"dashboard", "analog_rpm_tex"}};
	for(const auto &p : pictures)
	{
		const CString file = conf.getValue(p.first, p.second);
		if(isFromGame(file) || (file == "" && CString(p.first) != "skin")) continue;
		const SZipEntry *found = add(file, {".png", ".jpg"});
		if(found == nullptr || checkImage(*found) != "") return fail(file);
	}
	if(const CString file = conf.getValue("sound", "engine"); !isFromGame(file) && !(file == "" && conf.getValue("sound", "electric") == "true"))
	{
		const SZipEntry *found = add(file, {".wav", ".ogg"});
		if(found == nullptr || found->data.size() < 44) return fail(file);
		const CString magic = file.right(4) == ".wav" ? "RIFF" : "OggS";
		for(int i = 0; i < 4; i++)
			if(char(found->data[i]) != magic[i]) return fail(file);
	}
	if(const CString file = conf.getValue("dashboard", "cockpit"); file != "")
	{
		const SZipEntry *pictures = add(file + ".vsh", {".vsh"}), *parts = add(file + "parts.vsh", {".vsh"}), *data = add(file + ".res", {".res"});
		if(pictures == nullptr || parts == nullptr || data == nullptr || !CStuntsCockpit().load(pictures->data, parts->data, data->data)) return fail(file);
	}
	return "";
}

//The tiles that a track uses
static std::vector<CString> getTiles(const CBinBuffer &track)
{
	std::vector<CString> ret;
	CString line;
	for(size_t i = 0; i <= track.size(); i++)
	{
		const char c = i < track.size() ? char(track[i]) : '\n';
		if(c != '\n' && c != '\r')
		{
			if(line.length() < 1000) line += c;
			continue;
		}
		if(line.mid(0, 6) == "tiles/") ret.push_back(split(line, ' ')[0]);
		line = "";
	}
	return ret;
}

static CString checkTrack(const SZipEntry &track, const std::vector<STilePack> &packs)
{
	const CString magic = "TRACKFILE";
	for(unsigned int i = 0; i < magic.length(); i++)
		if(i >= track.data.size() || char(track.data[i]) != magic[i])
			return CString().format(_("%s is not a track of this game"), 300, track.name.c_str());

	for(const CString &tile : getTiles(track.data))
	{
		bool found = dataFileExists(tile);
		for(const STilePack &pack : packs)
			for(const CString &t : pack.getTiles())
				if(t == tile) found = true;
		if(!found)
			return CString().format(_("The track %s needs a tile that is missing: %s"), 400, track.name.c_str(), tile.c_str());
	}
	return "";
}

/*
----------------------------------------
   IMPORT AND EXPORT
----------------------------------------
*/

static CString getFolder(const CString &name)
{
	int slash = -1;
	for(unsigned int i = 0; i < name.length(); i++)
		if(name[i] == '/') slash = i;
	return name.mid(0, slash + 1);
}

SPackage readPackage(const CString &filename)
{
	SPackage ret;
	if(!fileExists(filename)) return ret;
	const CBinBuffer data = CFile(filename).readBytes(MAX_PACKAGE_SIZE);
	if(data.size() < 4 || data[0] != 'P' || data[1] != 'K') return ret;
	const std::vector<SZipEntry> entries = readZip(data, "", MAX_FILE_SIZE, MAX_TOTAL_SIZE);

	//Every folder with a pack.conf is a tile pack. The folders above it are not important.
	std::vector<CString> folders;
	for(const SZipEntry &e : entries)
		if(e.name == getFolder(e.name) + "pack.conf") folders.push_back(getFolder(e.name));

	auto fail = [](const CString &error)
	{
		SPackage failed;
		failed.error = error;
		return failed;
	};
	for(const CString &folder : folders)
	{
		STilePack pack;
		for(const SZipEntry &e : entries)
			if(getFolder(e.name) == folder && e.name.right(6) != ".track")
				pack.files.push_back({e.name.mid(folder.length()), e.data});
		if(CString error = checkPack(pack); error != "") return fail(error);
		for(const STilePack &other : ret.packs)
			if(other.id == pack.id) return fail(_("This tile package has no valid pack.conf"));
		ret.packs.push_back(pack);
	}
	for(const SZipEntry &e : entries)
	{
		//Every other .conf file with a body is a car
		const CString folder = getFolder(e.name);
		if(e.name.right(5) != ".conf" || e.data.size() > MAX_CONF_SIZE || std::find(folders.begin(), folders.end(), folder) != folders.end()) continue;
		CTempFile temp(e.data);
		if(!temp.m_Ok) continue;
		CLConfig conf(temp.m_FullName);
		if(conf.getValue("body", "geometry") == "") continue;
		SCarPack car;
		car.id = e.name.mid(folder.length(), e.name.length() - folder.length() - 5);
		car.name = conf.getValue("description", "fullname");
		if(car.name == "") car.name = car.id;
		CString lower = car.id;
		if(!isSafeName(car.id, "-_") || lower.toLower() != car.id || ret.cars.size() >= MAX_CARS ||
			std::any_of(ret.cars.begin(), ret.cars.end(), [&car](const SCarPack &c) { return c.id == car.id; }))
			return fail(CString().format(_("The name of the car %s is not allowed"), 300, car.id.c_str()));
		if(CString error = checkCar(car, entries, folder, conf); error != "") return fail(error);
		car.files.push_back({car.id + ".conf", e.data}); //the last one, when everything else is there
		ret.cars.push_back(car);
	}
	for(const SZipEntry &e : entries)
	{
		if(e.name.right(6) != ".track" || e.data.size() > MAX_TRACK_SIZE) continue;
		const CString name = getTrackName(e.name);
		if(name == "") continue;
		SZipEntry track = {name + ".track", e.data};
		if(CString error = checkTrack(track, ret.packs); error != "") return fail(error);
		ret.tracks.push_back(track);
	}
	return ret;
}

static bool writeFile(const CString &name, const CBinBuffer &data)
{
	CDataFile f;
	if(!f.open(name, true)) return false;
	f.writeBytes(data);
	return true;
}

std::vector<CString> installPackage(const SPackage &package,
	const std::function<bool(const CString &question)> &ask,
	const std::function<void(const CString &track)> &removeTrack,
	std::vector<CString> *cars)
{
	std::vector<CString> ret;
	for(const STilePack &pack : package.packs)
	{
		const CString folder = "tiles/" + pack.id + "/";
		std::vector<CString> old;
		bool same = true;
		for(const CString &file : getDataDirContents(folder))
			if(file[0] != '.' && dataFileExists(folder + file)) old.push_back(file);
		for(const SZipEntry &f : pack.files)
			if(!dataFileExists(folder + f.name) || CDataFile(folder + f.name).readBytes(MAX_FILE_SIZE) != f.data) same = false;
		if(same) continue;
		if(!old.empty())
		{
			if(!ask(CString().format(_("The tiles \"%s\" are already installed. Replace them?"), 300, pack.name.c_str()))) continue;
			for(const CString &file : old) deleteDataFile(folder + file);
		}
		for(const SZipEntry &f : pack.files) writeFile(folder + f.name, f.data);
	}
	for(const SCarPack &car : package.cars)
	{
		bool same = true, ok = true;
		for(const SZipEntry &f : car.files)
			if(!dataFileExists("cars/" + f.name) || CDataFile("cars/" + f.name).readBytes(MAX_FILE_SIZE) != f.data) same = false;
		if(!same && dataFileExists(car.getFile()) && !ask(CString().format(_("The car \"%s\" is already installed. Replace it?"), 300, car.name.c_str()))) continue;
		if(!same)
			for(const SZipEntry &f : car.files) ok = ok && writeFile("cars/" + f.name, f.data);
		if(ok && cars != nullptr) cars->push_back(car.getFile());
	}
	for(const SZipEntry &t : package.tracks)
	{
		const CString file = "tracks/" + t.name;
		if(dataFileExists(file))
		{
			if(!ask(CString().format(_("File %s already exists. Overwrite?"), 200, t.name.c_str()))) continue;
			removeTrack(file); //including the results
		}
		if(writeFile(file, t.data)) ret.push_back(file);
	}
	return ret;
}

CString exportTrack(const CString &trackFile)
{
	if(!dataFileExists(trackFile)) return "";
	const CString name = getTrackName(trackFile);
	if(name == "") return "";
	std::vector<SZipEntry> files = {{"tracks/" + name + ".track", CDataFile(trackFile).readBytes(MAX_TRACK_SIZE)}};

	std::set<CString> folders;
	for(const CString &tile : getTiles(files[0].data))
		if(dataFileExists(getFolder(tile) + "pack.conf")) folders.insert(getFolder(tile));
	for(const CString &folder : folders)
		for(const CString &file : getDataDirContents(folder))
			if(file[0] != '.' && dataFileExists(folder + file)) files.push_back({folder + file, CDataFile(folder + file).readBytes(MAX_FILE_SIZE)});

	const CString target = "packages/" + name + ".zip";
	return writeFile(target, writeZip(files)) ? CDataFile(target).useExtern() : CString("");
}
