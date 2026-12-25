//The track editor turns new tiles so that they continue the road. Every road tile of the real
//tracks is turned to a wrong direction, and has to come back.
#include <cstdio>
#include <map>

#include "edittrack.h"
#include "routetracker.h"
#include "tetile.h"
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

int main(int argc, char *argv[])
{
	shared_main(argc, argv);

	int tested = 0, right = 0;
	std::map<CString, int> wrong;
	for(int i = 2; i < argc; i++)
	{
		CManager manager;
		CEditTrack track(&manager);
		if(!track.load(argv[i], CParamList()))
		{
			printf("skipped: %s has tiles without descriptions\n", argv[i]);
			continue;
		}
		CRouteTracker tracker(&track);
		tracker.trackRoutes();
		if(!track.m_Markers.empty() || track.m_Routes.empty())
		{
			printf("skipped: %s has loose ends\n", argv[i]);
			continue;
		}

		for(int x = 0; x < track.m_L; x++)
			for(int z = 0; z < track.m_W; z++)
				for(int h = 0; h < track.m_H; h++)
				{
					STile &tile = track.m_Track[h + track.m_H * (z + track.m_W * x)];
					if(tile.m_Model == 0) break;
					const CTETile *model = (const CTETile *)manager.getObject(CDataObject::eTileModel, tile.m_Model);
					if(model->m_Routes.empty())
					{
						if(tracker.findRotation(tile, x, z) != tile.m_R)
						{
							printf("FAIL: a tile without a road was turned\n");
							return 1;
						}
						continue;
					}

					const STile original = tile;
					for(int turn = 1; turn < 4; turn++)
					{
						tile.m_R = (original.m_R + turn) & 3;
						STile result = tile;
						result.m_R = tracker.findRotation(tile, x, z);

						//Right means: the route is complete
						tile = result;
						CEditTrack copy = track;
						CRouteTracker(&copy).trackRoutes();
						tested++;
						if(copy.m_Markers.empty() && copy.m_Routes.size() == track.m_Routes.size() &&
							copy.m_Routes[0].size() == track.m_Routes[0].size())
							right++;
						else wrong[model->m_ConfFilename]++;
						tile = original;
					}
				}
	}
	for(const auto &w : wrong) printf("not always: %s (%d)\n", w.first.c_str(), w.second);
	printf("%d of %d turned correctly\n", right, tested);
	return tested > 100 && right >= 0.98 * tested ? 0 : 1;
}
