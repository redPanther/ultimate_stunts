/*
Puts a car next to the track, and checks how the reset function brings it back.

usage: resettest --conf=FILE
       resettest --conf=FILE directions TRACK...   the car always looks into the right direction
*/
#include <cmath>
#include <cstdio>
#include <cstring>
#include <vector>

#include "aiplayercar.h"
#include "headlessgame.h"
#include "lconfig.h"
#include "routefinder.h"
#include "usmisc.h"

static int failures = 0, allResets = 0;

static void check(bool ok, const char *what)
{
	fprintf(stderr, "%s %s\n", ok ? "ok  " : "FAIL", what);
	if(!ok) failures++;
}

//Drives as usual until it's switched off; then it only does what the test wants
class CTestPlayer : public CAIPlayerCar
{
public:
	bool m_Drive = true, m_Reset = false;

	bool update() override
	{
		if(m_Drive) return CAIPlayerCar::update();

		CCarInput *input = (CCarInput *)theWorld->getMovingObject(m_MovingObjectId)->m_InputData;
		input->m_Forward = input->m_Backward = input->m_Right = 0.0;
		input->m_Gear = 1;
		input->m_Reset = m_Reset;
		return true;
	}
};

static float distance(const CCar *car, const CVector &pos)
{
	return (car->m_Position - pos).abs();
}

static void run(CHeadlessGame &game, float seconds)
{
	for(int i = 0; i < int(seconds / 0.02); i++) game.step(0.02);
}

static void reset(CHeadlessGame &game, CTestPlayer &player)
{
	run(game, 2.0); //the minimum time between resets
	player.m_Reset = true;
	run(game, 0.2);
	player.m_Reset = false;
	run(game, 1.0);
}

static void test(bool allowed)
{
	fprintf(stderr, "--- %s\n", allowed ? "allowed" : "not allowed");
	theMainConfig->setValue("simulation", "allow_reset", allowed ? "true" : "false");

	CHeadlessGame game;
	game.initLocalGame("tracks/default.track");
	CTestPlayer player;
	CObjectChoice choice;
	choice.m_Filename = "cars/ferrarispider.conf";
	choice.m_PlayerName = "resettest";
	if(!game.addPlayer(&player, choice) || !game.readyAndLoad())
	{
		check(false, "loads the game");
		return;
	}
	game.setStartTime();

	CCar *car = (CCar *)theWorld->getMovingObject(player.m_MovingObjectId);
	CCarRuleStatus &status = car->m_RuleStatus;

	run(game, 30.0);
	player.m_Drive = false;
	CVector leftRoad = car->m_Position;
	int progress = status.lastPosition[0];
	check(progress > 3, "drives a part of the track");

	//Upside down and far away
	CMatrix flipped;
	flipped.rotX(3.0);
	CVector wrongPlace = leftRoad + CVector(120.0, 3.0, 90.0);
	car->placeAt(wrongPlace, flipped);
	run(game, 1.0);
	check(!car->isOnRoad(), "is not on the road");
	status.m_Damage = 0.4;

	reset(game, player);
	if(!allowed)
	{
		check(distance(car, wrongPlace) < 60.0, "is not moved");
		return;
	}

	CVector first = car->m_Position;
	check(car->isOnRoad(), "is back on the road");
	check(car->m_Velocity.abs() < 1.0, "stands still");
	check(distance(car, leftRoad) < 60.0, "is close to where it left the road");
	check(status.lastPosition[0] == progress, "keeps its progress");
	check(status.penaltyTime == 0.0, "gets no penalty");
	check(status.m_Damage == 0.4f, "keeps its damage");

	reset(game, player);
	CVector second = car->m_Position;
	reset(game, player);
	CVector third = car->m_Position;
	check(distance(car, first) > 20.0 && (third - second).abs() > 20.0, "goes back further the next times");
	check(car->isOnRoad(), "is on the road there, too");

	for(int i = 0; i < 6; i++) reset(game, player);
	//Drive in the wrong direction from here
	check(!car->m_Race.wrongWay, "isn't warned when standing still");
	CMatrix turn;
	turn.rotY(M_PI);
	CVector start = car->m_Position;
	CMatrix right = car->m_OrientationMatrix;
	car->m_OrientationMatrix = turn * right;
	car->m_Velocity = car->m_OrientationMatrix * CVector(0, 0, -15);
	bool warned = false;
	for(int i = 0; i < 100; i++)
	{
		car->m_Velocity = car->m_OrientationMatrix * CVector(0, 0, -15);
		game.step(0.02);
		if(car->m_Race.wrongWay) warned = true;
	}
	check(warned, "is warned when driving in the wrong direction");
	car->placeAt(start, right);
	reset(game, player);

	CVector last = car->m_Position;
	reset(game, player);
	check(distance(car, last) < 1.0, "doesn't go back without limit");

	player.m_Drive = true;
	for(int i = 0; i < 200 * 50 && status.state == CCarRuleStatus::eRacing; i++) game.step(0.02);
	check(status.state == CCarRuleStatus::eFinished, "can still finish");
}

//Every few seconds, the car turns around and drives back over a part of the track that it doesn't know yet
static void testDirections(const char *track)
{
	theMainConfig->setValue("simulation", "allow_reset", "true");
	theMainConfig->setValue("simulation", "difficulty", "off");
	CHeadlessGame game;
	game.initLocalGame(track);
	CTestPlayer player;
	CObjectChoice choice;
	choice.m_Filename = "cars/ferrarispider.conf";
	choice.m_PlayerName = "resettest";
	if(!game.addPlayer(&player, choice) || !game.readyAndLoad())
	{
		check(false, "loads the game");
		return;
	}
	game.setStartTime();
	CCar *car = (CCar *)theWorld->getMovingObject(player.m_MovingObjectId);
	CRouteFinder finder;
	finder.create();

	int resets = 0, wrong = 0;
	while(theWorld->m_LastTime < 40.0 && car->m_RuleStatus.state <= CCarRuleStatus::eRacing)
	{
		player.m_Drive = true;
		run(game, 5.0);
		player.m_Drive = false;
		finder.update(*car, 0.0);
		const CDrivingLine &line = finder.getRoute().line;

		//Slide to a new part of the track, and drive back from there
		unsigned int pos = line.getAhead(finder.getRoute().pos, 1.2 * TILESIZE);
		if(pos + 90 > line.size()) break;
		CMatrix orientation;
		orientation.targetZ(line.getDirection(pos), true);
		car->placeAt(line[pos].pos + CVector(0, 0.8, 0), orientation);
		for(int i = 0; i < 60; i++)
		{
			CVector v = car->m_OrientationMatrix * CVector(0, 0, -12);
			car->m_Velocity.x = v.x;
			car->m_Velocity.z = v.z;
			game.step(0.02);
		}

		if(car->m_RuleStatus.state > CCarRuleStatus::eRacing) break; //already finished
		reset(game, player);

		//Compare with the closest point of the route where the car was put
		const CDrivingLine &route = finder.m_Routes[car->m_RuleStatus.currentRoute].line;
		unsigned int nearest = 0;
		for(unsigned int i = 0; i < route.size(); i++)
			if((route[i].pos - car->m_Position).abs2() < (route[nearest].pos - car->m_Position).abs2()) nearest = i;
		CVector nose = car->m_OrientationMatrix * CVector(0, 0, -1), direction = route.getDirection(nearest);
		resets++;
		if(nose.dotProduct(direction) < 0.5)
		{
			wrong++;
			fprintf(stderr, "     %s: wrong direction (%.2f) at %.1f %.1f\n", track, nose.dotProduct(direction),
				car->m_Position.x / TILESIZE, car->m_Position.z / TILESIZE);
		}
	}
	fprintf(stderr, "%s: %d resets, %d in the wrong direction\n", track, resets, wrong);
	check(wrong == 0, "always looks into the right direction");
	allResets += resets;
}

int main(int argc, char *argv[])
{
	shared_main(argc, argv);
	if(argc > 3 && strcmp(argv[2], "directions") == 0)
	{
		for(int i = 3; i < argc; i++) testDirections(argv[i]);
		check(allResets > 100, "there were enough resets");
		return failures == 0 ? 0 : 1;
	}
	test(true);
	test(false);
	return failures == 0 ? 0 : 1;
}
