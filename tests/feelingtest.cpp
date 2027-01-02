/***************************************************************************
                          feelingtest.cpp  -  The vibration of a gamepad fits to what the car does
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
#include <cmath>
#include <cstdio>

#include "car.h"
#include "carfeeling.h"
#include "carinput.h"
#include "headlessgame.h"
#include "usmisc.h"

static int failures = 0;

static void check(bool ok, const char *what)
{
	fprintf(stderr, "%s %s\n", ok ? "ok  " : "FAIL", what);
	if(!ok) failures++;
}

class CTestPlayer : public CPlayer
{
public:
	bool update() override
	{
		CCarInput *input = (CCarInput *)theWorld->getMovingObject(m_MovingObjectId)->m_InputData;
		input->m_Forward = input->m_Backward = input->m_Right = 0.0;
		return true;
	}
};

struct SFeeling
{
	float strongest = 0.0, last = 0.0; //of the slow motor
	float seconds = 0.0;
};

//Starts at a height above the ground, beside the start, and with a speed downwards and forwards
static SFeeling drive(float side, float height, float down, float forward)
{
	SFeeling ret;
	CHeadlessGame game;
	CTestPlayer player;
	CObjectChoice choice;
	choice.m_Filename = "cars/porsche911.conf";
	choice.m_PlayerName = "test";
	game.initLocalGame("tracks/small.track");
	if(!game.addPlayer(&player, choice) || !game.readyAndLoad()) exit(1);
	game.setStartTime();
	for(int i = 0; i < 170; i++) game.step(0.02); //the start

	CCar *car = (CCar *)theWorld->getMovingObject(player.m_MovingObjectId);
	car->m_Position += car->m_OrientationMatrix * CVector(side, height, 0.0);
	car->m_Velocity = CVector(0.0, -down, 0.0) + car->m_OrientationMatrix * CVector(0.0, 0.0, -forward);
	CCarFeeling feeling;
	for(int i = 0; i < 40; i++)
	{
		game.step(0.02);
		feeling.update(*car, 0.02);
		ret.strongest = std::max(ret.strongest, feeling.m_Low);
		ret.last = feeling.m_Low;
		if(feeling.m_Low > 0.1) ret.seconds += 0.02;
	}
	fprintf(stderr, "     side %.0f, height %.1f, %.0f m/s down, %.0f m/s forward: %.2f, at the end %.2f, %.2f s\n", side, height, down, forward,
		ret.strongest, ret.last, ret.seconds);
	return ret;
}

int main(int argc, char *argv[])
{
	shared_main(argc, argv);

	const SFeeling stand = drive(0.0, 0.0, 0.0, 0.0), road = drive(0.0, 0.0, 0.0, 20.0);
	check(stand.strongest == 0.0, "nothing while the car stands");
	check(road.strongest == 0.0, "nothing on a good road");

	const SFeeling soft = drive(0.0, 2.5, 0.0, 10.0), hard = drive(0.0, 4.0, 20.0, 10.0), damage = drive(0.0, 4.0, 40.0, 10.0);
	check(soft.strongest > 0.3 && soft.seconds > 0.05 && soft.seconds < 0.2, "a landing is short");
	check(fabs(hard.strongest - soft.strongest) < 0.01 && fabs(damage.strongest - soft.strongest) < 0.01 && damage.seconds < 0.2,
		"it is the same after a high jump, and when it damages the car");
	check(soft.last == 0.0 && damage.last == 0.0, "it ends after the landing");

	const SFeeling slow = drive(20.0, 0.0, 0.0, 8.0), fast = drive(20.0, 0.0, 0.0, 40.0);
	check(slow.last > 0.05 && slow.last < 0.2, "grass is weak, but it doesn't end");
	check(slow.last == fast.last, "it doesn't get stronger with the speed");
	return failures == 0 ? 0 : 1;
}
