//The track editor raises and lowers the land. The real models of the tiles must fit together afterwards.
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <map>
#include <random>

#include "edittrack.h"
#include "glbfile.h"
#include "routetracker.h"
#include "terrain.h"
#include "tetile.h"
#include "usmacros.h"
#include "usmisc.h"

//The tiles with their routes, but without graphics
class CTile : public CTETile
{
public:
	CTile(CDataManager *manager) : CTETile(manager) {}
	bool load(const CString &filename, const CParamList &list) override
	{
		m_Filename = m_ConfFilename = filename;
		m_ParamList = list;
		if(!loadDescription(filename)) return false;
		m_ParamList.setValue("flags", m_Flags); //marks the finish
		return true;
	}
};

class CManager : public CDataManager
{
protected:
	CDataObject *createObject(const CString &, const CParamList &, CDataObject::eDataType type) override
	{
		if(type == CDataObject::eMaterial) return new CDataObject(this, type);
		if(type == CDataObject::eTileModel) return new CTile(this);
		return nullptr;
	}
};

static int numErrors = 0;

//rand() is different on every system
static std::mt19937 generator(1);
static int getRandom()
{
	return generator() >> 1;
}

static void check(bool ok, const char *what)
{
	printf("%s: %s\n", ok ? "ok" : "FAIL", what);
	if(!ok) numErrors++;
}

static const int numCorners = 4;
static const int cornerX[] = {-1, 1, 1, -1}, cornerZ[] = {-1, -1, 1, 1};

static CString getFile(CDataManager &manager, const STile &tile)
{
	return manager.getObject(CDataObject::eTileModel, tile.m_Model)->getFilename();
}

struct SHeights
{
	float h[numCorners];
};

//The highest points of a model at the corners, without water. -1000: nothing
static SHeights getModelHeights(const CString &conf)
{
	static std::map<CString, SHeights> known;
	const auto it = known.find(conf);
	if(it != known.end()) return it->second;

	SHeights ret;
	for(float &h : ret.h) h = -1000.0;
	CGLBFile file;
	if(!file.load(conf.mid(0, conf.length() - 5) + ".glb")) printf("no model for %s\n", conf.c_str());
	for(const CGLBFile::SPrimitive &p : file.m_Primitives)
	{
		if(p.material.Opacity < 0.9) continue;
		for(const CGLBFile::SVertex &v : p.vertex)
			for(int i = 0; i < numCorners; i++)
				if(std::fabs(v.pos.x - 0.5 * TILESIZE * cornerX[i]) < 0.1 && std::fabs(v.pos.z - 0.5 * TILESIZE * cornerZ[i]) < 0.1)
					ret.h[i] = std::max(ret.h[i], v.pos.y);
	}
	known[conf] = ret;
	return ret;
}

//Of everything in one place
static SHeights getHeights(CEditTrack &track, CDataManager &manager, int x, int z)
{
	SHeights ret;
	for(float &h : ret.h) h = -1000.0;
	for(int i = 0; i < track.m_H; i++)
	{
		const STile &tile = track.m_Track[i + track.m_H * (z + track.m_W * x)];
		if(tile.m_Model == 0) break;
		const SHeights m = getModelHeights(getFile(manager, tile));
		//A rotation by 90 degrees brings x to -z, and z to x
		for(int k = 0; k < numCorners; k++)
			ret.h[(k + 4 - tile.m_R) & 3] = std::max(ret.h[(k + 4 - tile.m_R) & 3], m.h[k] + VERTSIZE * tile.m_Z);
	}
	return ret;
}

static int getNumGaps(CEditTrack &track, CDataManager &manager)
{
	int ret = 0;
	std::map<std::pair<int, int>, float> heights;
	for(int x = 0; x < track.m_L; x++)
		for(int z = 0; z < track.m_W; z++)
		{
			const SHeights h = getHeights(track, manager, x, z);
			for(int k = 0; k < numCorners; k++)
			{
				const std::pair<int, int> corner(x + (cornerX[k] + 1) / 2, z + (cornerZ[k] + 1) / 2);
				const auto known = heights.find(corner);
				if(known == heights.end()) heights[corner] = h.h[k];
				else if(std::fabs(known->second - h.h[k]) > 0.1) ret++;
			}
		}
	return ret;
}

//Corners where water stands beside dry land that is not higher than its ground
static int getNumWalls(CEditTrack &track, CDataManager &manager)
{
	std::map<std::pair<int, int>, float> water;
	int ret = 0;
	for(bool dry : {false, true})
		for(int x = 0; x < track.m_L; x++)
			for(int z = 0; z < track.m_W; z++)
			{
				const STile &tile = track.m_Track[track.m_H * (z + track.m_W * x)];
				if((getFile(manager, tile).mid(0, 11) != "tiles/water") != dry) continue;
				const SHeights h = getHeights(track, manager, x, z);
				for(int k = 0; k < numCorners; k++)
				{
					const std::pair<int, int> corner(x + (cornerX[k] + 1) / 2, z + (cornerZ[k] + 1) / 2);
					const float ground = VERTSIZE * tile.m_Z;
					if(!dry && std::fabs(h.h[k] - ground) < 0.1) water[corner] = ground;
					if(dry && water.count(corner) > 0 && h.h[k] < water[corner] + 0.1) ret++;
				}
			}
	return ret;
}

//Is the grid of the editor on the land, and on the water?
static bool isGridOnLand(CEditTrack &track, CDataManager &manager)
{
	const std::vector<SLandHeights> land = getLandHeights(track, manager);
	for(int x = 0; x < track.m_L; x++)
		for(int z = 0; z < track.m_W; z++)
		{
			const SHeights h = getHeights(track, manager, x, z);
			const STile &tile = track.m_Track[track.m_H * (z + track.m_W * x)];
			const bool water = getFile(manager, tile).mid(0, 11) == "tiles/water";
			for(int k = 0; k < numCorners; k++)
			{
				const float expected = water ? std::max(h.h[k], VERTSIZE * tile.m_Z + 15.0f) : h.h[k];
				if(std::fabs(land[z + track.m_W * x].corners[k] - expected) > 0.1) return false;
			}
		}
	return true;
}

static void setTile(CEditTrack &track, CDataManager &manager, int x, int z, const char *file, int rotation = 0, int height = 0)
{
	STile tile;
	tile.m_Model = manager.loadObject(file, CParamList(), CDataObject::eTileModel);
	tile.m_R = rotation;
	tile.m_Z = height;
	track.m_Track[track.m_H * (z + track.m_W * x)] = tile;
}

static CString describe(CEditTrack &track, CDataManager &manager, int x, int z)
{
	CString ret;
	for(int i = 0; i < track.m_H; i++)
	{
		const STile &tile = track.m_Track[i + track.m_H * (z + track.m_W * x)];
		if(tile.m_Model == 0) break;
		const CString file = getFile(manager, tile);
		ret += (i > 0 ? " " : "") + file.mid(6, file.length() - 11) + "/" + tile.m_R + "/" + tile.m_Z;
	}
	return ret;
}

int main(int argc, char *argv[])
{
	shared_main(argc, argv);

	CManager manager;
	CEditTrack track(&manager);
	check(track.load("misc/newtrack.template", CParamList()), "load a new track");
	for(const char *file : {"tiles/diag1.conf", "tiles/diag2.conf", "tiles/diag3.conf", "tiles/diag4.conf", "tiles/diag5.conf",
			"tiles/water1.conf", "tiles/wateredge1.conf", "tiles/wateredge2.conf", "tiles/wateredge3.conf",
			"tiles/roadhoriz.conf", "tiles/roaddiag.conf", "tiles/church.conf", "tiles/corner.conf"})
		manager.loadObject(file, CParamList(), CDataObject::eTileModel);
	const CEditTrack flat = track;
	int height = 0;
	auto change = [&](int x, int z, int step)
	{ return changeTerrain(track, manager, x, z, step, height); };
	auto at = [&](int x, int z)
	{ return describe(track, manager, x, z); };

	check(getNumGaps(track, manager) == 0, "flat land has no gaps");
	check(change(5, 5, 1) && height == 1 && at(5, 5) == "horiz/0/1", "raise");
	check(at(5, 6) == "diag2/0/0" && at(5, 4) == "diag2/2/0" && at(4, 4).mid(0, 5) == "diag1", "slopes and corners around it");
	check(getNumGaps(track, manager) == 0, "a hill has no gaps");
	check(isGridOnLand(track, manager), "the grid follows the hill");
	check(change(5, 6, 1) && height == 1 && at(5, 6) == "horiz/0/1" && at(5, 7) == "diag2/0/0", "a slope becomes flat at its upper end");
	check(change(5, 5, -1) && height == 0, "lower");
	check(getNumGaps(track, manager) == 0, "still no gaps");

	//A road
	track = flat;
	setTile(track, manager, 5, 5, "tiles/roadhoriz.conf");
	setTile(track, manager, 5, 6, "tiles/roadhoriz.conf", 2);
	setTile(track, manager, 5, 4, "tiles/roadhoriz.conf");
	check(change(5, 5, 1) && at(5, 5) == "roadhoriz/0/1" && at(5, 6) == "roaddiag/0/0" && at(5, 4) == "roaddiag/2/0", "a road goes over the hill");
	check(change(5, 5, -1) && at(5, 5) == "roadhoriz/0/0" && at(5, 6) == "roadhoriz/0/0" && at(5, 4) == "roadhoriz/2/0", "and is flat again");
	const CString before = at(4, 5);
	check(!change(4, 5, 1) && at(4, 5) == before && at(5, 5) == "roadhoriz/0/0", "a road can't be tilted to the side, and nothing changes");

	//A building
	track = flat;
	setTile(track, manager, 5, 5, "tiles/church.conf", 1);
	check(change(5, 5, 1) && at(5, 5) == "church/1/1", "a building is raised with the land");
	check(!change(5, 4, -1), "a building can't become a slope");

	//Clearing a place leaves no holes
	check(clearPlace(track, manager, 5, 5, 1) && at(5, 5) == "horiz/0/1", "there is grass where the building was");
	check(!clearPlace(track, manager, 5, 5, 1) && at(5, 5) == "horiz/0/1", "land can't be removed");
	check(!clearPlace(track, manager, -1, 5, 0) && !clearPlace(track, manager, 5, track.m_W, 0), "nothing outside the track");
	track = flat;
	setTile(track, manager, 5, 5, "tiles/roaddiag.conf", 1);
	check(clearPlace(track, manager, 5, 5, 0) && at(5, 5) == "diag2/1/0" && getNumGaps(track, manager) > 0, "a slope stays a slope");
	track = flat;
	track.setHeight(3);
	{
		STile tile;
		tile.m_Model = manager.loadObject("tiles/pinetree.conf", CParamList(), CDataObject::eTileModel);
		tile.m_R = 0;
		tile.m_Z = 0;
		STile *place = &track.m_Track[track.m_H * (5 + track.m_W * 5)];
		place[1] = tile;
		tile.m_Model = manager.loadObject("tiles/bridgeroad1.conf", CParamList(), CDataObject::eTileModel);
		tile.m_Z = 2;
		place[2] = tile;
		const int first = track.m_H * (5 + track.m_W * 5);
		check(findTileAt(track, manager, 5, 5, 0) == first + 1, "finds the tree on the grass");
		check(findTileAt(track, manager, 5, 5, 2) == first + 2 && findTileAt(track, manager, 5, 5, 1) == first + 2, "finds the bridge above it");
		check(findTileAt(track, manager, 6, 5, 7) == track.m_H * (5 + track.m_W * 6), "finds the grass if there is nothing else");
		check(clearPlace(track, manager, 5, 5, 0) && findTileAt(track, manager, 5, 5, 0) == first + 1, "removes only the tree");
		check(clearPlace(track, manager, 5, 5, 0) && at(5, 5) == "horiz/0/0", "and then the bridge");
	}

	//A road on a causeway: without the road, there is only water
	track = flat;
	track.setHeight(2);
	for(const auto &[ground, left] : {std::pair<const char *, const char *>("tiles/watercauseway.conf", "water1/0/-1"), {"tiles/watercausewayend.conf", "wateredge3/1/-1"}})
	{
		setTile(track, manager, 5, 5, ground, 1, -1);
		STile &road = track.m_Track[track.m_H * (5 + track.m_W * 5) + 1];
		road.m_Model = manager.loadObject("tiles/roadhoriz-causeway.conf", CParamList(), CDataObject::eTileModel);
		road.m_R = 1;
		road.m_Z = 0;
		const CString before = at(5, 5);
		check(!change(5, 5, 1) && at(5, 5) == before, "a causeway stays at its level");
		check(clearPlace(track, manager, 5, 5, 0) && at(5, 5) == left, "a causeway goes away with its road");
		setTile(track, manager, 5, 5, ground, 1, -1);
		check(clearPlace(track, manager, 5, 5, -1) && at(5, 5) == left, "a causeway without a road goes away, too");
	}

	//Water, as deep as in other tracks
	track = flat;
	check(change(10, 10, -1) && height == -1, "a hollow");
	setTile(track, manager, 10, 10, "tiles/water1.conf", 0, -1);
	check(change(11, 10, -1) && at(11, 10) == "water1/0/-1" && at(12, 10) == "wateredge3/3/-1", "water flows into lower land");
	check(at(10, 10) == "water1/0/-1" && getNumGaps(track, manager) == 0, "the lake has no gaps");
	check(at(10, 9).mid(0, 9) == "wateredge", "also into the old shore");
	check(isGridOnLand(track, manager), "the grid is on the water");
	bool tooDeep = false;
	check(!changeTerrain(track, manager, 10, 10, -1, height, &tooDeep) && tooDeep, "not deeper than the water");
	check(change(10, 10, 1) && at(10, 10) == "horiz/0/0", "an island is dry");
	check(change(11, 10, 1) && at(11, 10) == "horiz/0/0" && at(12, 10) == "horiz/0/0", "without water, there is land again");

	//Water that was put into a wide hollow by hand
	track = flat;
	change(10, 10, -1);
	change(11, 10, -1);
	change(12, 10, -1);
	setTile(track, manager, 10, 10, "tiles/water1.conf", 0, -1);
	check(change(12, 10, -1) && height == -1 && at(11, 10) == "water1/0/-1" && at(12, 10) == "water1/0/-1" && getNumWalls(track, manager) == 0,
		"lowering land lets the water in");
	check(!change(12, 10, -1), "but only once");
	track = flat;
	change(10, 10, -1);
	setTile(track, manager, 10, 10, "tiles/water1.conf", 0, -1);
	check(change(10, 10, -1) && at(9, 10).mid(0, 10) == "wateredge3" && at(9, 9).mid(0, 9) == "wateredge" && getNumWalls(track, manager) == 0,
		"lowering the water makes its shores");

	//A hole in the track
	track = flat;
	track.m_Track[track.m_H * (8 + track.m_W * 8)].m_Model = 0;
	check(change(8, 7, 1) && at(8, 8) == "diag2/0/0", "a hole is filled");

	//At random, but always the same
	track = flat;
	track.m_Track[track.m_H * (15 + track.m_W * 15)] = track.m_Track[0]; //without the start
	int changed = 0, gaps = 0;
	for(int i = 0; i < 400; i++)
	{
		//One after the other, because the order of arguments is different in every compiler
		const int x = getRandom() % track.m_L, z = getRandom() % track.m_W;
		if(change(x, z, getRandom() % 3 == 0 ? -1 : 1)) changed++;
		gaps += getNumGaps(track, manager);
	}
	printf("%d changes, %d layers\n", changed, track.m_H);
	check(changed == 400 && gaps == 0, "mountains have no gaps");
	check(isGridOnLand(track, manager), "the grid follows the mountains");
	check(track.save("mountains.track"), "save");
	CManager manager2;
	CEditTrack saved(&manager2);
	check(saved.load("mountains.track", CParamList()) && getNumGaps(saved, manager2) == 0, "load again");

	//Water with land that goes up and down around it
	track = flat;
	track.m_Track[track.m_H * (15 + track.m_W * 15)] = track.m_Track[0];
	int walls = 0, withWater = 0, refused = 0;
	gaps = 0;
	for(int i = 0; i < 1000; i++)
	{
		//If the lake has gone, make a new one in the same way as a player
		int numWet = 0, hollowX = -1, hollowZ = -1, hollow = 0;
		for(int x = 0; x < track.m_L; x++)
			for(int z = 0; z < track.m_W; z++)
			{
				const STile &tile = track.m_Track[track.m_H * (z + track.m_W * x)];
				const CString file = getFile(manager, tile);
				if(file.mid(0, 11) == "tiles/water") numWet++;
				if(file != "tiles/horiz.conf" || tile.m_Z >= 0) continue;
				hollowX = x;
				hollowZ = z;
				hollow = tile.m_Z;
			}
		if(numWet > 0) withWater++;
		else if(hollowX >= 0)
		{
			const CEditTrack old = track;
			setTile(track, manager, hollowX, hollowZ, "tiles/water1.conf", 0, hollow);
			if(!change(hollowX, hollowZ, -1)) track = old; //beside a deeper place
		}
		else
		{
			track = flat;
			change(10, 10, -1);
		}
		const int x = 6 + getRandom() % 9, z = 6 + getRandom() % 9;
		if(!change(x, z, getRandom() % 5 < 3 ? -1 : 1)) refused++;
		gaps += getNumGaps(track, manager);
		walls += getNumWalls(track, manager);
	}
	printf("%d with water, %d refused, %d gaps, %d walls\n", withWater, refused, gaps, walls);
	check(withWater > 500 && refused > 50, "there are lakes");
	check(gaps == 0 && walls == 0, "lakes have no gaps, and no walls of water");

	printf(numErrors == 0 ? "All tests passed\n" : "%d tests failed\n", numErrors);
	return numErrors == 0 ? 0 : 1;
}
