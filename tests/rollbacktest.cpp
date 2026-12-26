//A car that rolls back must be able to drive on, in the first gear too
#include <cstdio>

#include "car.h"
#include "carinput.h"
#include "headlessgame.h"
#include "usmisc.h"

class CTestPlayer : public CPlayer
{
public:
	float gas = 0.0;
	bool update() override
	{
		CCarInput *input = (CCarInput *)theWorld->getMovingObject(m_MovingObjectId)->m_InputData;
		input->m_Forward = gas;
		input->m_Backward = input->m_Right = 0.0;
		input->m_Gear = 1; //like with the manual gearbox
		return true;
	}
};

int main(int argc, char *argv[])
{
	shared_main(argc, argv);
	theMainConfig->setValue("simulation", "difficulty", "off");
	theMainConfig->setValue("simulation", "allow_reset", "false");

	int failures = 0;
	for(const CString &file : getDataDirContents("cars", ".conf"))
	{
		CHeadlessGame game;
		CTestPlayer player;
		CObjectChoice choice;
		choice.m_Filename = "cars/" + file;
		choice.m_PlayerName = "test";
		game.initLocalGame("tracks/small.track");
		if(!game.addPlayer(&player, choice) || !game.readyAndLoad()) return 1;
		game.setStartTime();
		CCar *car = (CCar *)theWorld->getMovingObject(player.m_MovingObjectId);
		for(int i = 0; i < 170; i++) game.step(0.02); //the start

		const float back = 2.0; //m/s
		const CVector forward = car->m_OrientationMatrix * CVector(0, 0, -1);
		car->m_Velocity = forward * -back;
		for(int i = 0; i < 4; i++) car->m_Wheel[i].m_w = -back / car->m_Wheel[i].m_Radius;
		for(int i = 0; i < 5; i++) game.step(0.02);
		const bool rolling = car->m_Velocity.dotProduct(forward) < -0.5;

		player.gas = 1.0;
		for(int i = 0; i < 150; i++) game.step(0.02);
		const float speed = car->m_Velocity.dotProduct(forward);
		const bool ok = rolling && speed > 2.0;
		printf("%-4s %-22s after 3 s: %.1f m/s\n", ok ? "ok" : "FAIL", file.c_str(), speed);
		if(!ok) failures++;
	}
	return failures > 0;
}
