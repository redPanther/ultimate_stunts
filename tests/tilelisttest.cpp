//The track editor offers all tiles, but a saved track only contains those that it uses.
#include <algorithm>
#include <cstdio>
#include <set>

#include "edittrack.h"
#include "routetracker.h"
#include "tetile.h"
#include "tilegroups.h"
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

static void check(bool ok, const char *what)
{
	printf("%s: %s\n", ok ? "ok" : "FAIL", what);
	if(!ok) numErrors++;
}

static int getNumTiles(const CManager &manager)
{
	return manager.getNumObjects(CDataObject::eTileModel);
}

static CString getFile(const CManager &manager, const STile &tile)
{
	return manager.getObject(CDataObject::eTileModel, tile.m_Model)->getFilename();
}

//Like in the track editor
static void loadAllTiles(CManager &manager)
{
	for(const CString &file : getAllTileFiles()) manager.loadObject(file, CParamList(), CDataObject::eTileModel);
}

int main(int argc, char *argv[])
{
	shared_main(argc, argv);

	const std::vector<CString> files = getAllTileFiles();
	std::set<int> groups;
	bool named = true;
	for(const CString &file : files)
	{
		const int group = getTilePlace(file).group;
		groups.insert(group);
		if(getTileGroupName(group) == "") named = false;
	}
	check(files.size() > 100, "finds the tiles of the game");
	check(groups.size() == 8 && named, "there are tiles in every group, except the one for packages");
	check(getTilePlace("tiles/startfinish.conf") < getTilePlace("tiles/roadhoriz.conf") &&
			getTilePlace("tiles/corner2x2_mid.conf") < getTilePlace("tiles/corner.conf") &&
			getTilePlace("tiles/roadhoriz.conf").group == getTilePlace("tiles/roadhoriz-ice.conf").group,
		"the order of the tiles");
	bool keys = true;
	for(int i = 0; i <= 9; i++)
		keys = keys && std::find(files.begin(), files.end(), getTileForKey(i)) != files.end() && getKeyOfTile(getTileForKey(i)) == i;
	check(keys && getKeyOfTile("tiles/church.conf") == -1, "there is a tile for every key from 0 to 9");
	check(getTilePlace("tiles/mypack/roadhoriz.conf").group != getTilePlace("tiles/roadhoriz.conf").group, "a tile of a package");

	{
		CManager manager, manager2;
		CEditTrack track(&manager), saved(&manager2);
		check(track.load("tracks/sunset.track", CParamList()), "load a track");
		loadAllTiles(manager);
		const int all = getNumTiles(manager);
		check(all > int(files.size()), "all tiles are loaded");

		//Use the last one, which the track has not used
		check(!track.tileIsUsed(all - 1), "the last tile is not used yet");
		track.m_Track[0].m_Model = all - 1;
		check(track.save("saved.track") && saved.load("saved.track", CParamList()), "save and load again");
		check(getNumTiles(manager2) < 40, "only the used tiles are in the file");
		bool same = saved.m_Track.size() == track.m_Track.size(), used = true;
		for(unsigned int i = 0; same && i < track.m_Track.size(); i++)
		{
			const STile &a = track.m_Track[i], &b = saved.m_Track[i];
			if(a.m_R != b.m_R || a.m_Z != b.m_Z || getFile(manager, a) != getFile(manager2, b)) same = false;
		}
		for(int i = 1; i < getNumTiles(manager2); i++) used = used && saved.tileIsUsed(i);
		check(same, "every tile is still at its place");
		check(used, "there are no unused tiles in the file");
	}

	{
		CManager manager;
		CEditTrack track(&manager);
		check(track.load("misc/newtrack.template", CParamList()), "a new track");
		check(track.m_L == 30 && track.m_W == 30, "its size");

		//The smallest round
		loadAllTiles(manager);
		const int road = manager.loadObject("tiles/roadhoriz.conf", CParamList(), CDataObject::eTileModel);
		const int corner = manager.loadObject("tiles/corner.conf", CParamList(), CDataObject::eTileModel);
		const struct
		{
			int x, z, model, rotation;
		} round[] = {{15, 14, corner, 3}, {16, 14, corner, 2}, {16, 15, road, 0}, {16, 16, corner, 1}, {15, 16, corner, 0}};
		for(const auto &r : round)
		{
			STile tile;
			tile.m_Model = r.model;
			tile.m_Z = 0;
			tile.m_R = r.rotation;
			track.m_Track[track.m_H * (r.z + track.m_W * r.x)] = tile;
		}
		CRouteTracker(&track).trackRoutes();
		check(track.m_Markers.empty() && track.hasFinish(), "a round can be built from the start");

		//Take a part of the road away, save it, and go on later
		track.m_Track[track.m_H * (15 + track.m_W * 16)].m_Model = 0;
		CRouteTracker(&track).trackRoutes();
		check(!track.m_Markers.empty() && !track.hasFinish(), "an unfinished track");
		CManager manager2, manager3;
		CEditTrack again(&manager2);
		CTrack race(&manager3);
		check(track.save("unfinished.track") && again.load("unfinished.track", CParamList()), "the editor can open it again");
		check(again.m_Track.size() == track.m_Track.size() && again.m_Routes.empty(), "it has its tiles, but no route");
		CRouteTracker(&again).trackRoutes();
		check(again.m_Routes.size() == track.m_Routes.size() && again.m_Markers.size() == track.m_Markers.size(),
			"the editor finds the loose ends again");
		check(!race.load("unfinished.track", CParamList()), "nobody can race on it");
	}

	printf(numErrors == 0 ? "All tests passed\n" : "%d tests failed\n", numErrors);
	return numErrors == 0 ? 0 : 1;
}
