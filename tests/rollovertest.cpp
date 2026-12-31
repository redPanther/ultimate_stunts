/*
Steers as hard as possible at several speeds, and checks that high cars stay on their wheels.

usage: rollovertest --conf=FILE [CAR]
*/
#include <algorithm>
#include <cmath>
#include <cstdio>

#include "car.h"
#include "carinput.h"
#include "headlessgame.h"
#include "usmisc.h"

class CTestPlayer : public CPlayer
{
public:
	float gas = 0.0, brake = 0.0, steer = 0.0;
	bool handbrake = false;
	bool update() override
	{
		CCarInput *input = (CCarInput *)theWorld->getMovingObject(m_MovingObjectId)->m_InputData;
		input->m_Forward = gas;
		input->m_Backward = brake;
		input->m_Right = steer;
		input->m_Handbrake = handbrake;
		setAutomaticGear(input->m_Forward, input->m_Backward);
		return true;
	}
};

//Returns the number of failures
static int testCar(const CString &carfile)
{
	int failures = 0;
	printf("%s\n", carfile.c_str());
	for(const char *model : {"classic", "arcade", "sport", "simulation"})
	{
		theMainConfig->setValue("simulation", "handling", model);
		CHeadlessGame game;
		game.initLocalGame("tracks/small.track");
		CTestPlayer player;
		CObjectChoice choice;
		choice.m_Filename = carfile;
		choice.m_PlayerName = "test";
		if(!game.addPlayer(&player, choice) || !game.readyAndLoad())
		{
			printf("FAIL: could not be loaded\n");
			return 1;
		}
		game.setStartTime();
		CCar *car = (CCar *)theWorld->getMovingObject(player.m_MovingObjectId);

		//An endless flat road
		for(unsigned int i = 0; i < theWorld->getNumObjects(CDataObject::eMaterial); i++)
		{
			CMaterial *m = theWorld->getMaterial(i);
			m->m_Surface = CMaterial::eRoad;
			m->m_Mu = m->m_Roll = 1.0;
			m->m_Drag = 0.0;
		}
		for(int i = 0; i < 170; i++) game.step(0.02); //the start

		enum { eCorner, eSlalom, eHandbrake, eBrake, eNumTests };
		static const char *names[] = {"corner", "slalom", "handbrake", "braking"};
		for(int test = 0; test < eNumTests; test++)
		{
			float most = 0.0;
			for(float speed = 12.0; speed < 37.0; speed += 6.0)
			{
				player.gas = player.brake = player.steer = 0.0;
				player.handbrake = false;
				car->placeAt(CVector(2.0 * TILESIZE, 1.0, 5.0 * TILESIZE), CMatrix());
				for(int i = 0; i < 50; i++) game.step(0.02);
				car->m_Velocity = CVector(0, 0, -speed);
				for(int i = 0; i < 4; i++) car->m_Wheel[i].m_w = speed / car->m_Wheel[i].m_Radius;
				car->m_Engine.m_Gear = 3;

				for(int i = 0; i < 200; i++)
				{
					const float t = 0.02 * i;
					player.handbrake = test == eHandbrake && t < 0.7;
					player.brake = test == eBrake && t < 1.0 ? 1.0 : 0.0;
					player.gas = player.handbrake || player.brake > 0.0 ? 0.0 : 0.5;
					player.steer = (test == eSlalom && fmodf(t, 1.6) > 0.8) || (test == eBrake && t > 1.0) ? -1.0 : 1.0;
					game.step(0.02);
					const float up = (car->m_OrientationMatrix * CVector(0, 1, 0)).y;
					most = std::max(most, float(57.2958 * acosf(std::clamp(up, -1.0f, 1.0f))));
				}
			}
			const bool ok = most < 30.0;
			printf("%s %-10s %-9s leans at most %.0f degrees\n", ok ? "ok  " : "FAIL", model, names[test], most);
			if(!ok) failures++;
		}
		game.stopGame(false);
	}
	return failures;
}

int main(int argc, char *argv[])
{
	shared_main(argc, argv);
	theMainConfig->setValue("simulation", "difficulty", "off");
	theMainConfig->setValue("simulation", "allow_reset", "false");
	theMainConfig->setValue("simulation", "corner_help", "off");

	int failures = 0;
	if(argc > 2) failures = testCar(argv[2]);
	else
		for(const char *car : {"cars/jeep.conf", "cars/monster.conf", "cars/tford.conf"}) failures += testCar(car);
	return failures == 0 ? 0 : 1;
}
