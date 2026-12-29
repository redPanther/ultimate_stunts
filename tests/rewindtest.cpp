/*
Goes back in time during a race, and checks whether exactly the same happens again. Also
looks at who gets the signpost.

usage: rewindtest --conf=FILE TRACK...
*/
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <vector>

#include "aiplayercar.h"
#include "carinput.h"
#include "datafile.h"
#include "headlessgame.h"
#include "lconfig.h"
#include "replayer.h"
#include "signpost.h"
#include "usmisc.h"

static int failures = 0;

static void check(bool ok, const char *what)
{
	fprintf(stderr, "%s %s\n", ok ? "ok  " : "FAIL", what);
	if(!ok) failures++;
}

//Drives like a computer, but the game thinks that it's a human
class CTestPlayer : public CAIPlayerCar
{
public:
	float m_TurnFrom = 1e9; //s
	bool isHuman() const override { return true; }
	bool update() override
	{
		if(!CAIPlayerCar::update()) return false;
		if(theWorld->m_LastTime > m_TurnFrom && theWorld->m_LastTime < m_TurnFrom + 2.0) //a lot of steering, and the handbrake
		{
			CCarInput *input = (CCarInput *)theWorld->getMovingObject(m_MovingObjectId)->m_InputData;
			input->m_Right = 1.0;
			input->m_Forward = 0.6;
			input->m_Backward = 0.0;
			input->m_Handbrake = true;
		}
		return true;
	}
};

struct SRace
{
	CHeadlessGame game;
	CTestPlayer human;
	CAIPlayerCar computers[3];

	bool start(const char *track, int numComputers)
	{
		game.m_AllowRewind = true;
		game.initLocalGame(track);
		CObjectChoice choice;
		choice.m_Filename = "cars/ferrarispider.conf";
		choice.m_PlayerName = "human";
		if(!game.addPlayer(&human, choice)) return false;
		for(int i = 0; i < numComputers; i++)
		{
			choice.m_PlayerName = CString("computer") + CString(i);
			if(!game.addPlayer(&computers[i], choice)) return false;
		}
		if(!game.readyAndLoad()) return false;
		game.setStartTime();
		return true;
	}

	const CCar *car() const { return (const CCar *)theWorld->getMovingObject(human.m_MovingObjectId); }
};

typedef std::vector<float> tValues;

//Everything that somebody could notice
static void addValues(tValues &v)
{
	v.push_back(theWorld->m_LastTime);
	for(unsigned int i = 0; i < theWorld->getNumObjects(CDataObject::eMovingObject); i++)
	{
		const CCar *car = (const CCar *)theWorld->getMovingObject(i);
		for(const CVector &p : {car->m_Position, car->m_Velocity, car->m_AngularVelocity, car->m_OrientationMatrix * CVector(1, 2, 3)})
			for(float f : {p.x, p.y, p.z}) v.push_back(f);
		for(const CCarWheel &w : car->m_Wheel) v.push_back(w.m_w);
		v.push_back(car->m_Engine.m_MainAxisW);
		v.push_back(car->m_Engine.m_Gear);
		v.push_back(car->m_RuleStatus.m_Damage);
		v.push_back(car->m_RuleStatus.penaltyTime);
		v.push_back(car->m_RuleStatus.state);
		v.push_back(car->m_Race.progress);
		v.push_back(car->m_Race.place);
		v.push_back(car->m_Stunts.points);
	}
}

static tValues record(SRace &race, int steps)
{
	tValues ret;
	for(int i = 0; i < steps; i++)
	{
		race.game.step(0.02);
		addValues(ret);
	}
	return ret;
}

static long getSize(const CString &filename)
{
	CDataFile f(filename);
	return f.getSize();
}

static void testRewind(const char *track)
{
	fprintf(stderr, "--- %s\n", track);
	SRace race;
	if(!race.start(track, 3))
	{
		check(false, "loads the game");
		return;
	}
	check(!race.game.canRewind(), "not before the start");
	while(theWorld->m_LastTime < 4.0) race.game.step(0.02);

	//Several times, so that there are also corners, jumps and collisions
	bool same = true, close = true;
	for(int i = 0; i < 6 && race.car()->m_RuleStatus.state == CCarRuleStatus::eRacing; i++)
	{
		if(!race.game.canRewind()) check(false, "is possible during the race");
		const float before = theWorld->m_LastTime;
		if(i == 2) race.human.m_TurnFrom = before;
		const tValues first = record(race, 200);
		const float time = race.game.goBack(before);
		if(std::fabs(time - before) > 0.12) close = false;

		//The saved state can be a bit earlier or later
		tValues second;
		while(theWorld->m_LastTime < before + 4.2) 
		{
			race.game.step(0.02);
			addValues(second);
		}
		const unsigned int perStep = first.size() / 200;
		unsigned int a = 0, b = 0, compared = 0;
		while(a < first.size() && first[a] < second[0] - 0.005) a += perStep;
		while(b < second.size() && second[b] < first[0] - 0.005) b += perStep;
		for(; a < first.size() && b < second.size() && same; a++, b++, compared++)
			if(first[a] != second[b])
			{
				fprintf(stderr, "     %d: value %d of car %d after %.2f s: %f, not %f\n", i, int((a % perStep) - 1) % 24,
					int((a % perStep) - 1) / 24, first[a - a % perStep] - before, second[b], first[a]);
				same = false;
			}
		if(compared < 100 * perStep) same = false;
	}
	check(close, "goes to the right time");
	check(same, "the same happens again");

	const float now = theWorld->m_LastTime;
	check(std::fabs(race.game.goBack(0.0) - std::max(0.0f, now - 20.0f)) < 0.5 || race.game.getOldestTime() > 0.0, "not further than there are states");
	check(race.game.wasRewound(), "the game knows it");
}

//A race that has been rewound is not a result
static void testResult()
{
	fprintf(stderr, "--- results\n");
	for(const char *ext : {".ghost", ".high", "-sport.ghost", "-sport.high"}) deleteDataFile(CString("tracks/small") + ext); //of an earlier test
	int numTimes[2] = {0, 0};
	bool hasGhost[2] = {false, false};
	for(int rewound = 1; rewound >= 0; rewound--)
	{
		CString replay;
		{
			SRace race;
			if(!race.start("tracks/small.track", 0))
			{
				check(false, "loads the game");
				return;
			}
			bool done = rewound == 0;
			for(int i = 0; i < 400 * 50; i++)
			{
				if(!race.game.step(0.02)) break;
				if(!done && theWorld->m_LastTime > 12.0)
				{
					race.game.goBack(6.0);
					done = true;
				}
			}
			check(race.car()->m_RuleStatus.state == CCarRuleStatus::eFinished, "reaches the finish");
			check(!race.game.canRewind(), "not after the finish");
			replay = race.game.getReplayFile();
			race.game.stopGame();
			for(const SHiscoreEntry &e : race.game.getHiscore(true))
				if(e.time > 0.0) numTimes[rewound]++;
		}
		//In the next race there is a ghost, or not
		SRace race;
		race.start("tracks/small.track", 0);
		for(unsigned int i = 0; i < theWorld->getNumObjects(CDataObject::eMovingObject); i++)
			if(theWorld->getMovingObject(i)->m_Ghost) hasGhost[rewound] = true;
		check(!race.game.wasRewound(), "the next race is normal again");
	}
	check(numTimes[1] == 0 && !hasGhost[1], "no time and no ghost after going back");
	check(numTimes[0] == 1 && hasGhost[0], "a time and a ghost without it");
}

//The recorded file only contains what has really happened
static void testReplay()
{
	fprintf(stderr, "--- replay\n");
	CString file;
	{
		SRace race;
		if(!race.start("tracks/small.track", 0)) return;
		while(theWorld->m_LastTime < 10.0) race.game.step(0.02);
		race.game.goBack(5.0);
		while(theWorld->m_LastTime < 8.0) race.game.step(0.02);
		race.game.stopGame(false);
		file = race.game.getReplayFile();
	}
	check(getSize(file) > 1000, "there is a file");

	CHeadlessGame game;
	game.initReplayGame(file);
	if(!game.readyAndLoad())
	{
		check(false, "loads the replay");
		return;
	}
	CReplayer replayer(nullptr);
	bool ok = replayer.open(file, false);
	float time = -1000.0, last = -1000.0, gap = 0.0;
	int frames = 0;
	while(ok && replayer.readFrame(time))
	{
		if(time <= last)
		{
			fprintf(stderr, "     %f after %f\n", time, last);
			ok = false;
		}
		if(frames > 0) gap = std::max(gap, time - last);
		last = time;
		frames++;
	}
	fprintf(stderr, "     %d frames, the last one at %.2f s\n", frames, last);
	check(ok && frames > 300, "the time only goes forward");
	check(gap < 0.1 && std::fabs(last - 8.0) < 0.1, "without a gap");

	//Also after it has been read completely, for the time line
	replayer.rewind();
	int again = 0;
	while(replayer.readFrame(time)) again++;
	check(again == frames, "it can be read again");
}

static void testSignpost(int number, char *tracks[])
{
	fprintf(stderr, "--- signpost\n");
	float visible = 0.0, total = 0.0;
	for(int i = 0; i < number; i++)
	{
		SRace race;
		if(!race.start(tracks[i], 0)) continue;
		CSignpost post;
		float here = 0.0;
		while(theWorld->m_LastTime < 60.0 && race.car()->m_RuleStatus.state <= CCarRuleStatus::eRacing)
		{
			race.game.step(0.02);
			post.update(*race.car());
			if(post.getStrength() > 0.5) here += 0.02;
			if(theWorld->m_LastTime > 0.0) total += 0.02;
		}
		if(here > 0.0) fprintf(stderr, "     %s: %.1f s\n", tracks[i], here);
		visible += here;
	}
	fprintf(stderr, "     visible during %.1f of %.0f s\n", visible, total);
	check(total > 60.0 && visible < 0.02 * total, "isn't there for who drives normally");

	SRace race;
	if(!race.start("tracks/default.track", 0)) return;
	CSignpost post;
	while(theWorld->m_LastTime < 12.0)
	{
		race.game.step(0.02);
		post.update(*race.car());
	}
	check(post.getStrength() == 0.0, "is hidden");
	CCar *car = (CCar *)theWorld->getMovingObject(race.human.m_MovingObjectId);
	CRouteFinder finder;
	finder.create();
	finder.update(*car, 0.0);
	const CDrivingLine &line = finder.getRoute().line;
	const CVector place = car->m_Position, direction = line.getDirection(finder.getRoute().pos);

	//Somebody has turned around, and stands there
	CMatrix wrong;
	wrong.targetZ(direction, true);
	auto stand = [&](const CVector &pos, const CMatrix &orientation)
	{
		for(int i = 0; i < 100; i++)
		{
			car->placeAt(pos, orientation);
			race.game.step(0.02);
			post.update(*car);
		}
	};
	stand(place, wrong);
	check(post.getStrength() == 1.0, "is there after a spin");
	check((post.getTarget() - place).dotProduct(direction) > 5.0, "points to where the race goes on");
	check(post.getMarks().size() > 3, "there are marks on the road");
	for(const CSignpost::SMark &m : post.getMarks())
		if(m.direction.abs() < 0.99 || m.direction.abs() > 1.01 || std::fabs(m.position.y - place.y) > 3.0) check(false, "with a good position");
	CMatrix right;
	right.targetZ(-1.0 * direction, true);
	stand(place, right);
	check(post.getStrength() == 0.0, "disappears after turning");
	const CVector side = direction.crossProduct(CVector(0, 1, 0));
	stand(place + 14.0 * side, right);
	check(post.getStrength() == 1.0, "is there next to the road");
}

int main(int argc, char *argv[])
{
	shared_main(argc, argv);
	theMainConfig->setValue("simulation", "allow_reset", "true");
	testRewind("tracks/default.track");
	testRewind("tracks/small.track");
	testResult();
	testReplay();
	testSignpost(argc - 2, argv + 2);
	return failures == 0 ? 0 : 1;
}
