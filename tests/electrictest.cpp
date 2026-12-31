/***************************************************************************
                          electrictest.cpp  -  The sound of electric cars
 ***************************************************************************/

/***************************************************************************
 *                                                                         *
 *   This program is free software; you can redistribute it and/or modify  *
 *   it under the terms of the GNU General Public License as published by  *
 *   the Free Software Foundation; either version 2 of the License, or     *
 *   (at your option) any later version.                                   *
 *                                                                         *
 ***************************************************************************/

//An electric car is silent when it stands still, whines with gas, and howls while braking. With an
//argument "table", the values are written for listening to them.
#include <cmath>
#include <cstdio>

#include "car.h"
#include "carinput.h"
#include "headlessgame.h"
#include "material.h"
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
	float gas = 0.0, brake = 0.0;
	bool update() override
	{
		CCarInput *input = (CCarInput *)theWorld->getMovingObject(m_MovingObjectId)->m_InputData;
		input->m_Forward = gas;
		input->m_Backward = brake;
		input->m_Right = 0.0;
		input->m_Gear = 1;
		return true;
	}
};

static void drive(const CString &file, bool electric, bool table)
{
	CHeadlessGame game;
	CTestPlayer player;
	CObjectChoice choice;
	choice.m_Filename = file;
	choice.m_PlayerName = "test";
	game.initLocalGame("tracks/small.track");
	if(!game.addPlayer(&player, choice) || !game.readyAndLoad())
	{
		check(false, "loading " + file);
		return;
	}
	game.setStartTime();
	CCar *car = (CCar *)theWorld->getMovingObject(player.m_MovingObjectId);
	for(unsigned int i = 0; i < theWorld->getNumObjects(CDataObject::eMaterial); i++)
	{
		CMaterial *m = theWorld->getMaterial(i);
		m->m_Surface = CMaterial::eRoad;
		m->m_Mu = m->m_Roll = 1.0;
		m->m_Drag = 0.0;
	}
	for(int i = 0; i < 170; i++) game.step(0.02); //the start
	const CVector place(2.0 * TILESIZE, 1.0, 5.0 * TILESIZE);
	car->placeAt(place, CMatrix());

	auto run = [&](float gas, float brake, float seconds)
	{
		player.gas = gas;
		player.brake = brake;
		for(int i = 0; i < int(50.0 * seconds); i++)
		{
			game.step(0.02);
			if((car->m_Position - place).abs() > 1.5 * TILESIZE)
			{
				const float y = car->m_Position.y; //back to the beginning, with the same speed
				car->m_Position = CVector(place.x, y, place.z);
				car->resetBodyPositions();
			}
			if(table)
				printf("T %.4f %.4f %.4f %.1f\n", car->getEnginePitch(), car->getEngineVolume(), car->getGeneratorVolume(), 3.6 * car->m_Velocity.abs());
		}
	};

	printf("%s\n", file.c_str());
	check(car->isElectric() == electric, "is it electric?");
	run(0.0, 0.0, 1.0);
	const float standing = car->getEngineVolume();
	check(electric ? standing < 0.02 : standing > 0.1, "only electric cars are silent when they stand still");
	run(1.0, 0.0, table ? 9.0 : 5.0);
	const float full = car->getEngineVolume(), pitch = car->getEnginePitch();
	check(car->m_Velocity.abs() > 15.0, "it drives");
	check(full > 0.4, "it can be heard with full gas");
	check(car->getGeneratorVolume() < 0.01, "no howling with gas");
	run(0.0, 0.0, table ? 2.0 : 0.5);
	check(car->getEngineVolume() < 0.5 * full, "less sound without gas");
	run(0.0, 1.0, 0.4);
	check(electric ? car->getGeneratorVolume() > 0.2 : car->getGeneratorVolume() == 0.0, "only electric cars howl while braking");
	check(car->getEnginePitch() < pitch, "the sound gets lower while braking");
	run(0.0, 1.0, 5.0);
	check(car->m_Velocity.abs() < 2.0 && (!electric || car->getEngineVolume() + car->getGeneratorVolume() < 0.05), "it stops, and an electric car is silent again");
}

int main(int argc, char *argv[])
{
	shared_main(argc, argv);
	bool table = false;
	for(int i = 1; i < argc; i++)
		if(CString(argv[i]) == "table") table = true;
	theMainConfig->setValue("simulation", "difficulty", "off");
	theMainConfig->setValue("simulation", "allow_reset", "false");
	theMainConfig->setValue("simulation", "corner_help", "off");

	drive("cars/blitzgt.conf", true, table);
	if(!table) drive("cars/ferrarif40.conf", false, false);
	return failures > 0;
}
