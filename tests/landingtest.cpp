/***************************************************************************
                          landingtest.cpp  -  Hard landings damage a car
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
#include "carinput.h"
#include "headlessgame.h"
#include "landingwatcher.h"
#include "pi.h"
#include "usmisc.h"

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

struct SLanding
{
	float damage = 0.0;
	bool crashed = false, hasSound = false;
	float speed = 0.0; //what the sound of the landing gets
	int number = 0;
};

//In a replay, only the movement of the car is known
static SLanding replay()
{
	SLanding ret;
	CHeadlessGame game;
	game.initReplayGame("last_race.repl");
	if(!game.readyAndLoad()) return ret;
	game.setStartTime();
	CLandingWatcher watcher;
	const CCar *car = (const CCar *)theWorld->getMovingObject(0);
	while(game.step(0.01))
	{
		const float speed = watcher.update(*car, 0.01);
		if(speed <= 0.0) continue;
		ret.number++;
		ret.speed = std::max(ret.speed, speed);
	}
	return ret;
}

//With this speed towards the road
static SLanding land(const char *difficulty, float speed, bool upsideDown, float height = 3.0)
{
	SLanding ret;
	theMainConfig->setValue("simulation", "difficulty", difficulty);
	CHeadlessGame game;
	CTestPlayer player;
	CObjectChoice choice;
	choice.m_Filename = "cars/porsche911.conf";
	choice.m_PlayerName = "test";
	game.initLocalGame("tracks/small.track");
	if(!game.addPlayer(&player, choice) || !game.readyAndLoad()) return ret;
	game.setStartTime();
	for(int i = 0; i < 170; i++) game.step(0.02); //the start

	CCar *car = (CCar *)theWorld->getMovingObject(player.m_MovingObjectId);
	car->m_Position.y += height;
	car->m_Velocity = CVector(0.0, -speed, 0.0) + car->m_OrientationMatrix * CVector(0.0, 0.0, -10.0);
	if(upsideDown)
	{
		CMatrix turn;
		turn.rotZ(M_PI);
		car->m_OrientationMatrix = turn * car->m_OrientationMatrix;
	}
	CLandingWatcher watcher;
	watcher.update(*car, 0.02);
	for(int i = 0; i < 60; i++)
	{
		game.step(0.02);
		const float speed = watcher.update(*car, 0.02);
		if(speed > 0.0) ret.number++;
		ret.speed = std::max(ret.speed, speed);
		if(watcher.update(*car, 0.0) > 0.0) ret.number = 100; //pause
		for(const CCollisionData &c : car->m_AllCollisions)
			if(c.getRadVel() > 1.0) ret.hasSound = true;
	}
	ret.damage = car->m_RuleStatus.m_Damage;
	ret.crashed = car->m_RuleStatus.state == CCarRuleStatus::eCrashed;
	game.stopGame(false);
	return ret;
}

int main(int argc, char *argv[])
{
	shared_main(argc, argv);
	theMainConfig->setValue("simulation", "allow_reset", "false");

	//Jumps of normal tracks end with up to 36 m/s, if the car is fast
	const struct
	{
		const char *difficulty;
		float speed;
		bool upsideDown;
		float minDamage, maxDamage;
	} landings[] = {
		{"off", 60.0, false, 0.0, 0.0},
		{"easy", 30.0, false, 0.0, 0.0}, {"easy", 43.0, false, 0.02, 0.2},
		{"normal", 10.0, false, 0.0, 0.0}, {"normal", 26.0, false, 0.0, 0.0}, {"normal", 31.0, false, 0.0, 0.05}, {"normal", 36.0, false, 0.02, 0.15},
		{"normal", 43.0, false, 0.15, 0.35}, {"normal", 62.0, false, 1.0, 1.0}, {"normal", 12.0, true, 0.03, 0.3},
		{"hard", 26.0, false, 0.0, 0.0}, {"hard", 31.0, false, 0.02, 0.2}, {"hard", 40.0, false, 0.4, 0.8},
		{"classic", 36.0, false, 0.0, 0.0}, {"classic", 43.0, false, 1.0, 1.0}, {"classic", 12.0, true, 1.0, 1.0}};

	int failures = 0;
	for(const auto &l : landings)
	{
		const SLanding r = land(l.difficulty, l.speed, l.upsideDown);
		const bool ok = r.damage >= l.minDamage - 0.001 && r.damage <= l.maxDamage + 0.001 && r.crashed == (l.minDamage >= 1.0) &&
			(r.damage > 0.0) == r.hasSound;
		if(!ok) failures++;
		printf("%-4s %-8s %4.0f m/s%s: damage %.3f%s%s\n", ok ? "ok" : "FAIL", l.difficulty, l.speed, l.upsideDown ? " on the roof" : "", r.damage,
			r.crashed ? ", wrecked" : "", r.hasSound ? ", with a sound" : "");
	}

	//What one hears of it
	for(const float speed : {12.0, 24.0, 40.0})
	{
		//High enough to be no bump; it gets a bit faster until it lands
		const SLanding live = land("normal", speed, false, 0.5 * speed), replayed = replay();
		const bool ok = live.number == 1 && live.speed > speed && live.speed < speed + 12.0 && replayed.number == 1 && fabs(replayed.speed - live.speed) < 3.0;
		if(!ok) failures++;
		printf("%-4s sound of a landing with %.0f m/s: %d with %.1f m/s, in the replay %d with %.1f m/s\n", ok ? "ok" : "FAIL", speed, live.number, live.speed, replayed.number, replayed.speed);
	}
	return failures > 0;
}
