/*
Checks that stunts are recognised, and that bad landings give no points.

usage: stunttest --conf=FILE
*/
#include <cmath>
#include <cstdio>
#include <map>

#include "aiplayercar.h"
#include "headlessgame.h"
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
	bool m_Drive = true, m_Handbrake = false;
	float m_Gas = 0.0, m_Right = 0.0;

	bool update() override
	{
		if(m_Drive) return CAIPlayerCar::update();
		CCarInput *input = (CCarInput *)theWorld->getMovingObject(m_MovingObjectId)->m_InputData;
		input->m_Forward = m_Gas;
		input->m_Backward = 0.0;
		input->m_Right = m_Right;
		input->m_Handbrake = m_Handbrake;
		input->m_Gear = 3;
		return true;
	}
};

typedef std::map<int, int> tCounts;

//Drives for some time, and returns how often every stunt was done
static tCounts run(CHeadlessGame &game, const CCar *car, float seconds, bool verbose = true)
{
	tCounts ret;
	unsigned int number = car->m_Stunts.number;
	for(int i = 0; i < int(seconds / 0.02) && game.step(0.02); i++)
	{
		const CCar::SStunts &s = car->m_Stunts;
		if(s.number == number) continue;
		number = s.number;
		ret[s.lastType]++;
		if(verbose)
			fprintf(stderr, "     t=%.1f %s %.1f: %d points (x%d)\n", theWorld->m_LastTime,
				CStunts::getName(s.lastType).c_str(), s.lastValue, s.lastPoints, s.combo);
	}
	return ret;
}

static bool load(CHeadlessGame &game, CTestPlayer &player, const char *track)
{
	game.initLocalGame(track);
	CObjectChoice choice;
	choice.m_Filename = "cars/ferrarispider.conf";
	choice.m_PlayerName = "stunttest";
	if(!game.addPlayer(&player, choice) || !game.readyAndLoad())
	{
		check(false, "loads the game");
		return false;
	}
	game.setStartTime();
	return true;
}

int main(int argc, char *argv[])
{
	shared_main(argc, argv);
	theMainConfig->setValue("simulation", "difficulty", "off");
	{
		//Without the results of an earlier run
		CDataFile old("tracks/small" + SHandling::fromConfig().getFileSuffix() + "-stunts.high", true);
	}

	const char *argTrack = argc > 2 ? argv[2] : nullptr;
	for(const char *track : {argTrack != nullptr ? argTrack : "tracks/hill.track", "tracks/andr1.track"})
	{
		CHeadlessGame game;
		CTestPlayer player;
		if(!load(game, player, track)) return 1;
		const CCar *car = (const CCar *)theWorld->getMovingObject(player.m_MovingObjectId);
		tCounts counts = run(game, car, argTrack != nullptr ? 400.0 : (track == CString("tracks/hill.track") ? 95.0 : 20.0));
		if(argTrack != nullptr) return failures;
		if(track == CString("tracks/hill.track"))
		{
			check(counts[CCar::SStunts::eJump] > 0, "the computer player jumps");
			check(counts[CCar::SStunts::eLoop] == 1, "a looping is recognised");
		}
		else
			check(counts[CCar::SStunts::eCorkscrew] == 1, "a corkscrew is recognised");
		check(car->m_Stunts.points > 0, "that gives points");

		const CCar::SRace &r = car->m_Race;
		const float average = r.distance / (theWorld->m_LastTime - car->m_RuleStatus.startTime);
		fprintf(stderr, "     average %.0f km/h, top speed %.0f km/h, %u jumps\n", 3.6 * average, 3.6 * r.topSpeed, r.numJumps);
		check(average > 10.0 && r.topSpeed > average && r.topSpeed < 120.0 && r.numJumps < 20 && (r.numJumps > 0) == (counts[CCar::SStunts::eJump] > 0), "speeds and number of jumps");
		check(r.impactSpeed == 0.0, "no impact without an accident");
		const float before = car->m_Velocity.abs();
		((CCar *)car)->m_RuleStatus.crash();
		game.step(0.02);
		check(fabs(car->m_Race.impactSpeed - before) < 0.01, "the speed of an accident");
		game.stopGame(false);
	}
	{
		CHeadlessGame game;
		CTestPlayer player;
		if(!load(game, player, "tracks/small.track")) return 1;
		CCar *car = (CCar *)theWorld->getMovingObject(player.m_MovingObjectId);
		player.m_Drive = false;
		run(game, car, 4.0);

		//Thrown into the air
		for(int turns = 0; turns < 3; turns++)
		{
			car->placeAt(CVector(2.0 * TILESIZE, 12.0, 6.0 * TILESIZE), CMatrix());
			car->m_Velocity = CVector(0, 8, -25);
			run(game, car, 0.1);
			player.m_Handbrake = true;
			player.m_Right = turns == 0 ? 0.0 : 1.0;
			run(game, car, turns == 2 ? 0.45 : 0.95);
			player.m_Handbrake = turns == 2; //keep it upside down
			player.m_Right = 0.0;
			if(turns == 2)
				for(int i = 0; i < 200 && car->m_SimState == CCar::eFlying; i++)
				{
					game.step(0.02);
					car->m_AngularVelocity = CVector(0, 0, 0);
				}
			tCounts counts = run(game, car, 3.0);
			fprintf(stderr, "     landing angle %.2f\n", car->m_LandingAngle);
			if(turns < 2) check(counts[CCar::SStunts::eJump] == 1, "a jump is recognised");
			if(turns == 0) check(counts[CCar::SStunts::eAirRoll] == 0, "a normal jump has no roll");
			if(turns == 1) check(counts[CCar::SStunts::eAirRoll] == 1, "a roll in the air is recognised");
			if(turns == 1) check(car->m_LandingAngle < 0.7, "the car gets back on its wheels");
			if(turns == 2) check(counts.empty(), "landing upside down gives no points");
		}

		//A drift with the handbrake
		car->placeAt(CVector(2.0 * TILESIZE, 0.6, 6.0 * TILESIZE), CMatrix());
		run(game, car, 1.0);
		car->m_Velocity = CVector(0, 0, -30);
		player.m_Handbrake = true;
		player.m_Right = 1.0;
		tCounts counts = run(game, car, 1.5);
		player.m_Handbrake = false;
		player.m_Right = 0.0;
		player.m_Gas = 0.4;
		for(auto &c : run(game, car, 3.0)) counts[c.first] += c.second;
		check(counts[CCar::SStunts::eDrift] == 1, "a drift is recognised");
		game.stopGame(false);
	}

	//The stunt mode ends by itself, and has its own list of the best results
	{
		theMainConfig->setValue("simulation", "stunt_time", "20");
		CHeadlessGame game;
		game.m_StuntMode = true;
		CTestPlayer player;
		if(!load(game, player, "tracks/small.track")) return 1;
		CCar *car = (CCar *)theWorld->getMovingObject(player.m_MovingObjectId);
		run(game, car, 19.0);
		check(car->m_RuleStatus.state == CCarRuleStatus::eRacing, "crossing the finish doesn't end the stunt mode");
		run(game, car, 10.0);
		check(car->m_RuleStatus.state == CCarRuleStatus::eFinished, "it ends when the time is up");
		car->m_Stunts.points = 700;
		game.stopGame(true);
		car = nullptr;
	}
	CHiscoreFile file("tracks/small.track", SHandling::fromConfig().getFileSuffix(), true);
	CHiscore more = file.getEntries();
	bool found = false;
	for(const SHiscoreEntry &e : more)
		if(std::abs(e.time - 700.0) < 0.5) found = true;
	check(found, "the points are saved");
	more.resize(1);
	more[0].time = 900.0;
	file.addEntries(more);
	more[0].time = 100.0;
	file.addEntries(more);
	CHiscore list = file.getEntries();
	check(list.size() >= 3 && list[0].time > 899.0 && list.back().time < 101.0, "more points are better");

	return failures == 0 ? 0 : 1;
}
