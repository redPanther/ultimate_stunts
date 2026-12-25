/*
Records a short race in a rainy night, and checks that the replay shows the same.

usage: replaytest --conf=FILE
*/
#include <cmath>
#include <cstdio>
#include <vector>

#include "aiplayercar.h"
#include "headlessgame.h"
#include "usmisc.h"

static int failures = 0;

static void check(bool ok, const char *what)
{
	fprintf(stderr, "%s %s\n", ok ? "ok  " : "FAIL", what);
	if(!ok) failures++;
}

int main(int argc, char *argv[])
{
	shared_main(argc, argv);
	theMainConfig->setValue("simulation", "weather", "rain");
	theMainConfig->setValue("simulation", "time_of_day", "night");

	std::vector<CVector> path;
	std::vector<bool> brakeLight;
	{
		CHeadlessGame game;
		game.initLocalGame("tracks/small.track");
		CAIPlayerCar player;
		CObjectChoice choice;
		choice.m_Filename = "cars/ferrarispider.conf";
		choice.m_PlayerName = "replaytest";
		if(!game.addPlayer(&player, choice) || !game.readyAndLoad())
		{
			check(false, "loads the game");
			return 1;
		}
		check(theWorld->m_Conditions.rain > 0.0 && theWorld->getTrack()->m_Environment.m_Night, "it rains at night");
		game.setStartTime();
		while(theWorld->m_LastTime < 8.0 && game.step(0.02))
		{
			const CCar *car = (const CCar *)theWorld->getMovingObject(0);
			path.push_back(car->m_Position);
			brakeLight.push_back(car->m_BrakeLight > 0.5);
		}
		game.stopGame(false);
	}

	theMainConfig->setValue("simulation", "weather", "clear");
	theMainConfig->setValue("simulation", "time_of_day", "day");
	CHeadlessGame game;
	game.initReplayGame("last_race.repl");
	if(!game.readyAndLoad())
	{
		check(false, "loads the replay");
		return 1;
	}
	check(theWorld->m_Conditions.rain > 0.0, "it also rains in the replay");
	check(theWorld->getTrack()->m_Environment.m_Night, "it is also night");
	game.setStartTime();
	float maxDistance = 0.0;
	unsigned int i = 0, braking = 0, sameLight = 0;
	for(; i + 5 < path.size() && game.step(0.02); i++)
	{
		float d = (theWorld->getMovingObject(0)->m_Position - path[i]).abs();
		if(theWorld->m_LastTime > 0.5 && d > maxDistance) maxDistance = d;
		if(brakeLight[i]) braking++;
		if((((const CCar *)theWorld->getMovingObject(0))->m_BrakeLight > 0.5) == brakeLight[i]) sameLight++;
	}
	fprintf(stderr, "     %u steps, difference at most %.2f m\n", i, maxDistance);
	check(i > 400 && maxDistance < 3.0, "the car drives the same way");
	fprintf(stderr, "     brake lights on: %u steps, the same as in the race: %u of %u\n", braking, sameLight, i);
	check(braking > 5 && braking < i / 2 && sameLight > 0.9 * i, "with the same brake lights");
	game.stopGame(false);

	//What the server of a network game sends
	SConditions a, b;
	a.weather = "fog";
	b.setText(a.getText());
	check(b.weather == "fog" && b.time == "", "the weather as a text");
	a.time = "evening";
	b.setText(a.getText());
	check(b.weather == "fog" && b.time == "evening", "together with the time of day");
	check(SConditions().getText() == "", "nothing to send for the weather of the track");
	return failures == 0 ? 0 : 1;
}
