/*
Puts a car next to the track, and checks how the reset function brings it back.

usage: resettest --conf=FILE
*/
#include <cmath>
#include <cstdio>
#include <vector>

#include "aiplayercar.h"
#include "headlessgame.h"
#include "lconfig.h"
#include "usmisc.h"

static int failures = 0;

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

int main(int argc, char *argv[])
{
	shared_main(argc, argv);
	test(true);
	test(false);
	return failures == 0 ? 0 : 1;
}
