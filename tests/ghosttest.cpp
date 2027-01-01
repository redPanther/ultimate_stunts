/*
Drives a race twice, and checks whether the first one comes back as a ghost.

usage: ghosttest --conf=FILE
*/
#include <cmath>
#include <cstdio>
#include <vector>

#include "translate.h"
#include "aiplayercar.h"
#include "datafile.h"
#include "headlessgame.h"
#include "lconfig.h"
#include "usmisc.h"

static int failures = 0;

static void check(bool ok, const char *what)
{
	fprintf(stderr, "%s %s\n", ok ? "ok  " : "FAIL", what);
	if(!ok) failures++;
}

class CTestPlayer : public CAIPlayerCar
{
public:
	bool m_Human = true, m_Waits = false;
	bool isHuman() const override { return m_Human; }
	bool update() override { return m_Waits || CAIPlayerCar::update(); }
};

struct SRace
{
	std::vector<CVector> path, ghostPath;
	unsigned int numObjects = 0;
	float time = -1.0, maxDelta = 0.0;
	bool hasDelta = false, wrongWay = false;
	unsigned int splits = 0;
	float progress = 0.0;
	CString message; //the last one
};

static SRace drive(const char *track, bool human, bool withOther = false, bool showGhost = true)
{
	SRace ret;
	CHeadlessGame game;
	game.m_ShowGhost = showGhost;
	game.initLocalGame(track);
	CTestPlayer player;
	player.m_Human = human;
	CObjectChoice choice;
	choice.m_Filename = "cars/ferrarispider.conf";
	choice.m_PlayerName = "ghosttest";
	CTestPlayer other; //stays at the start
	other.m_Human = false;
	other.m_Waits = true;
	if(!game.addPlayer(&player, choice) || (withOther && !game.addPlayer(&other, choice)) || !game.readyAndLoad())
	{
		check(false, "loads the game");
		return ret;
	}
	game.setStartTime();

	CCar *car = (CCar *)theWorld->getMovingObject(player.m_MovingObjectId);
	ret.numObjects = theWorld->getNumObjects(CDataObject::eMovingObject);
	while(theWorld->m_LastTime < 100.0 && game.step(0.02) && car->m_RuleStatus.state <= CCarRuleStatus::eRacing)
	{
		if(theWorld->m_LastTime < 0.0) continue;
		ret.path.push_back(car->m_Position);
		if(ret.numObjects > 1) ret.ghostPath.push_back(theWorld->getMovingObject(1)->m_Position);
		if(car->m_Race.wrongWay) ret.wrongWay = true;
		ret.splits = car->m_Race.split;
		ret.progress = car->m_Race.progress;
		if(car->m_HasGhostDelta)
		{
			ret.hasDelta = true;
			if(fabsf(car->m_GhostDelta) > ret.maxDelta) ret.maxDelta = fabsf(car->m_GhostDelta);
		}
	}
	if(car->m_RuleStatus.state == CCarRuleStatus::eFinished)
		ret.time = car->m_RuleStatus.finishTime - car->m_RuleStatus.startTime;
	theWorld->m_ChatSystem.loopBack();
	theWorld->m_ChatSystem.deliverMessages();
	if(!car->m_IncomingMessages.empty()) ret.message = car->m_IncomingMessages.back().m_Message;
	game.stopGame(false);
	return ret;
}

int main(int argc, char *argv[])
{
	shared_main(argc, argv);
	const char *track = "tracks/small.track", *file = "tracks/small-sport.ghost";
	deleteDataFile(file);

	SRace race = drive(track, false);
	check(race.time > 0.0 && race.numObjects == 1, "a computer player can finish");
	check(!dataFileExists(file), "computer players make no ghost");

	SRace first = drive(track, true);
	check(first.time > 0.0 && first.numObjects == 1, "the first race has no ghost");
	check(first.splits == 3 && first.progress > 0.9, "there are three split times");
	check(!first.wrongWay, "driving normally isn't the wrong way");
	check(dataFileExists(file), "the ghost is saved");

	SRace second = drive(track, true);
	check(second.numObjects == 2, "the second race has a ghost");
	check(second.time > 0.0 && second.time == first.time, "the ghost doesn't influence the race");

	const CString alone = _("You finished!"), others = _("You finished (waiting for other players)");
	check(race.message == alone && second.message == alone, "alone, or only with a ghost, nobody has to wait");
	check(drive(track, false, true).message == others, "somebody else is still driving");

	check(drive(track, true, true).numObjects == 2, "with an opponent, there is no ghost");

	float maxDistance = 0.0;
	for(unsigned int i = 0; i < second.ghostPath.size() && i < first.path.size(); i++)
	{
		float distance = (second.ghostPath[i] - first.path[i]).abs();
		if(distance > maxDistance) maxDistance = distance;
	}
	check(!second.ghostPath.empty() && maxDistance < 0.5, "the ghost drives the same way");
	check(second.hasDelta && second.maxDelta < 0.1, "the time difference is right");

	theMainConfig->setValue("simulation", "ghost", "false");
	check(drive(track, true).numObjects == 1, "the ghost can be switched off");
	theMainConfig->setValue("simulation", "ghost", "true");

	//Like in the championship; a better race has to be saved there too
	check(drive(track, true, false, false).numObjects == 1, "a game can hide the ghost");
	deleteDataFile(file);
	drive(track, true, false, false);
	check(dataFileExists(file), "a hidden ghost is still saved");

	//A damaged file must not do any harm
	{
		CDataFile f(file);
		CBinBuffer data = f.readBytes(2000);
		f.close();
		CDataFile g(file, true);
		g.writeBytes(data);
	}
	check(drive(track, true).numObjects == 1, "an incomplete file is ignored");

	return failures == 0 ? 0 : 1;
}
