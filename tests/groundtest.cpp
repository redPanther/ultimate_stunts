/***************************************************************************
                          groundtest.cpp  -  Grass and sand slow down every car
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

#include <cstdio>

#include <cmath>
#include <cstdio>

#include "car.h"
#include "carinput.h"
#include "headlessgame.h"
#include "lconfig.h"
#include "material.h"
#include "usmisc.h"

static int failures = 0;

static void check(bool ok, const char *car, const char *what, float value)
{
	printf("%-4s %-24s %-46s %7.1f\n", ok ? "ok" : "FAIL", car, what, value);
	if(!ok) failures++;
}

class CFullGas : public CPlayer
{
public:
	bool update() override
	{
		CCarInput *input = (CCarInput *)theWorld->getMovingObject(m_MovingObjectId)->m_InputData;
		input->m_Forward = 1.0;
		input->m_Backward = input->m_Right = 0.0;
		setAutomaticGear(input->m_Forward, input->m_Backward);
		return true;
	}
};

static CMaterial getGround(const char *mu, const char *roll, const char *drag = "")
{
	CParamList list;
	for(const auto &[name, value] : {std::pair{"mu", mu}, std::pair{"roll", roll}, std::pair{"drag", drag}})
	{
		if(*value == '\0') continue;
		SParameter p;
		p.name = name;
		p.value = value;
		list.push_back(p);
	}
	CMaterial m(nullptr);
	m.load("textures/ground.jpg", list);
	return m;
}

static const CVector place(2.0 * TILESIZE, 1.0, 5.0 * TILESIZE);

//Everything becomes one endless area with this ground
static void setGround(const CMaterial &ground)
{
	for(unsigned int i = 0; i < theWorld->getNumObjects(CDataObject::eMaterial); i++)
	{
		CMaterial *m = theWorld->getMaterial(i);
		m->m_Surface = ground.m_Surface;
		m->m_Mu = ground.m_Mu;
		m->m_Roll = ground.m_Roll;
		m->m_Drag = ground.m_Drag;
	}
}

//Drives with full gas until the time is over or the speed is reached. Returns the speed in km/h.
static float drive(CHeadlessGame &game, CCar *car, float time, float maxSpeed = 1000.0)
{
	float speed = 0.0;
	for(float t = 0.0; t < time && speed < maxSpeed; t += 0.02)
	{
		game.step(0.02);
		speed = 3.6 * car->m_Velocity.abs();
		if((car->m_Position - place).abs() > 1.5 * TILESIZE)
		{
			car->m_Position = CVector(place.x, car->m_Position.y, place.z); //back to the beginning, with the same speed
			car->resetBodyPositions();
		}
	}
	return speed;
}

int main(int argc, char *argv[])
{
	shared_main(argc, argv);
	theMainConfig->setValue("simulation", "difficulty", "off");
	theMainConfig->setValue("simulation", "allow_reset", "false");
	theMainConfig->setValue("simulation", "corner_help", "off");

	const CMaterial road = getGround("1", "1"), dirt = getGround("0.9", "10"), grass = getGround("0.9", "20"), sand = getGround("0.8", "40"), ice = getGround("0.7", "0.5");
	check(road.m_Drag == 0.0 && dirt.m_Drag == 0.0 && ice.m_Drag == 0.0, "", "roads, dirt and ice don't slow down", 0.0);
	check(fabs(grass.m_Drag - 0.6) < 0.01 && sand.m_Drag > 1.5 * grass.m_Drag, "", "sand slows down more than grass", sand.m_Drag);
	check(fabs(getGround("0.7", "0.5", "0.3").m_Drag - 0.3) < 0.01, "", "any ground can have its own value", 0.3);
	check(getGround("1", "20", "0").m_Drag == 0.0, "", "also none", 0.0);
	check(getGround("1", "20", "-5").m_Drag == 0.0 && getGround("1", "20", "1e30").m_Drag <= 5.0 && getGround("1", "20", "nan").m_Drag <= 5.0, "", "wrong values", 0.0);

	for(const char *file : {"cars/f1.conf", "cars/diablo.conf", "cars/ferrarispider.conf", "cars/subaruimpreza.conf", "cars/jeep.conf"})
	{
		CHeadlessGame game;
		CFullGas player;
		CObjectChoice choice;
		choice.m_Filename = file;
		choice.m_PlayerName = "test";
		game.initLocalGame("tracks/small.track");
		if(!game.addPlayer(&player, choice) || !game.readyAndLoad()) return 1;
		game.setStartTime();
		CCar *car = (CCar *)theWorld->getMovingObject(player.m_MovingObjectId);
		setGround(road);
		for(int i = 0; i < 170; i++) game.step(0.02);

		car->placeAt(place, CMatrix());
		const float before = drive(game, car, 30.0, 150.0);
		setGround(grass);
		const float after = drive(game, car, 3.0);
		check(after < before - 5.0, file, "from the road to grass, 3 s with full gas", after - before);
		check(drive(game, car, 30.0) < 0.75 * before + 40.0, file, "top speed on grass", drive(game, car, 1.0));

		//Nobody gets stuck
		car->placeAt(place, CMatrix());
		const float slow = drive(game, car, 8.0);
		check(slow > 40.0, file, "8 s after a stop on grass", slow);
	}
	return failures > 0;
}
