//The power gear of the original Stunts: only if it is switched on, only with enough speed, and
//not for ever
#include <algorithm>
#include <cstdio>

#include "car.h"
#include "carinput.h"
#include "handling.h"
#include "headlessgame.h"
#include "usmisc.h"

static int failures = 0;

static void check(bool ok, const CString &what)
{
	printf("%s: %s\n", ok ? "ok" : "FAILED", what.c_str());
	if(!ok) failures++;
}

class CTestPlayer : public CPlayer
{
public:
	float gas = 1.0, brake = 0.0;
	bool update() override
	{
		CCar *car = (CCar *)theWorld->getMovingObject(m_MovingObjectId);
		CCarInput *input = (CCarInput *)car->m_InputData;
		input->m_Forward = gas;
		input->m_Backward = brake;
		input->m_Right = 0.0;
		input->m_Gear = car->m_Engine.m_GearRatios.size() - 1;
		return true;
	}
};

//Drops the car from a height onto grass, and returns its speed afterwards
static float jump(const CString &file, bool enabled, float speed, float height, const CString &model)
{
	theMainConfig->setValue("simulation", "power_gear", enabled ? "true" : "false");
	theMainConfig->setValue("simulation", "handling", model);

	CHeadlessGame game;
	CTestPlayer player;
	CObjectChoice choice;
	choice.m_Filename = file;
	choice.m_PlayerName = "test";
	game.initLocalGame("tracks/small.track");
	if(!game.addPlayer(&player, choice) || !game.readyAndLoad())
	{
		check(false, "loading " + file);
		return 0.0;
	}
	game.setStartTime();
	CCar *car = (CCar *)theWorld->getMovingObject(player.m_MovingObjectId);
	for(int i = 0; i < 170; i++) game.step(0.02); //the start
	for(unsigned int i = 0; i < theWorld->getNumObjects(CDataObject::eMaterial); i++)
	{
		CMaterial *m = theWorld->getMaterial(i);
		m->m_Surface = CMaterial::eGrass;
		m->m_Roll = 20.0;
		m->m_Mu = 0.9;
	}

	const float z = 3.4 * TILESIZE;
	car->placeAt(CVector(0.0, 1.0 + height, z), CMatrix());
	car->m_Velocity = CVector(0, 0, -speed);
	car->m_Engine.m_Gear = car->m_Engine.m_GearRatios.size() - 1;
	for(int i = 0; i < 4; i++) car->m_Wheel[i].m_w = speed / car->m_Wheel[i].m_Radius;

	bool seen = false;
	for(int i = 0; i < 500; i++)
	{
		game.step(0.02);
		if(car->m_PowerGear) seen = true;
		if(car->m_Position.z < 0.5 * TILESIZE) car->m_Position.z += 2.0 * TILESIZE; //endless
	}
	float ret = car->m_Velocity.abs();
	printf("%s, %s, %s: %.0f km/h, after a drop of %.0f m %.0f km/h%s\n", file.c_str(), model.c_str(),
		enabled ? "on" : "off", 3.6 * speed, height, 3.6 * ret, seen ? ", power gear" : "");
	check(seen == car->m_PowerGear, "it doesn't stop by itself");

	if(car->m_PowerGear)
	{
		player.gas = 0.0;
		for(int i = 0; i < 5; i++) game.step(0.02);
		check(!car->m_PowerGear, "it ends without gas");
	}
	return ret;
}

int main(int argc, char *argv[])
{
	shared_main(argc, argv);
	theMainConfig->setValue("simulation", "difficulty", "off");
	theMainConfig->setValue("simulation", "allow_reset", "false");
	theMainConfig->setValue("simulation", "corner_help", "off");

	for(const char *model : {"classic", "arcade", "sport", "simulation"})
		for(const char *file : {"cars/ferrarispider.conf", "cars/f1.conf"})
		{
			const float speed = CString(file) == "cars/f1.conf" ? 90.0 : 75.0;
			const float normal = jump(file, false, speed, 2.0, model), power = jump(file, true, speed, 2.0, model);
			check(normal < speed - 1.0, "grass slows the car down");
			check(power > 1.2 * speed, "the power gear makes it faster");
			check(jump(file, true, 35.0, 2.0, model) < 60.0, "a slow car doesn't get it");
			check(jump(file, true, speed, 0.0, model) < speed - 1.0, "a flat road is not enough");
		}

	theMainConfig->setValue("simulation", "handling", "classic");
	theMainConfig->setValue("simulation", "power_gear", "true");
	check(SHandling::fromConfig().getFileSuffix() == "-powergear", "it has its own best times");
	check(!SHandling().powerGear, "not in network games");
	return failures == 0 ? 0 : 1;
}
