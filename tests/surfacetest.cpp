/***************************************************************************
                          surfacetest.cpp  -  What a car has hit, for the sound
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

#include "aiplayercar.h"
#include "car.h"
#include "datafile.h"
#include "headlessgame.h"
#include "lconfig.h"
#include "material.h"
#include "objectchoice.h"
#include "usmisc.h"
#include "world.h"

static int failures = 0;

static void check(bool ok, const char *what)
{
	fprintf(stderr, "%s %s\n", ok ? "ok  " : "FAIL", what);
	if(!ok) failures++;
}

static CCollisionData::eSurface getSurface(const char *file, const char *roll)
{
	CParamList list;
	SParameter p;
	p.name = "roll";
	p.value = roll;
	list.push_back(p);
	CMaterial m(nullptr);
	m.load(file, list);
	return m.m_ImpactSurface;
}

int main(int argc, char *argv[])
{
	shared_main(argc, argv);
	theMainConfig->setValue("simulation", "difficulty", "simulation");
	check(getSurface("textures/pine.png", "1") == CCollisionData::eWood && getSurface("textures/wood.jpg", "1") == CCollisionData::eWood, "wood");
	check(getSurface("textures/steelgrid.png", "1") == CCollisionData::eMetal, "metal");
	check(getSurface("textures/grass2.jpg", "20") == CCollisionData::eSoft && getSurface("tiles/mypack/meadow.png", "20") == CCollisionData::eSoft, "grass, also with another name");
	check(getSurface("textures/bricks1.jpg", "1") == CCollisionData::eStone && getSurface("textures/road1.jpg", "1") == CCollisionData::eStone, "stone");

	for(const char *file : {"impact_stone", "impact_wood", "impact_soft", "1990/engine", "1990/skid", "1990/scrape", "1990/crash", "1990/impact_stone", "1990/impact_metal", "1990/impact_wood", "1990/impact_soft"})
		if(!dataFileExists(CString("sounds/") + file + ".wav")) check(false, file);

	CHeadlessGame game;
	CAIPlayerCar player, other;
	CObjectChoice choice;
	choice.m_Filename = "cars/ferrarispider.conf";
	choice.m_PlayerName = "test";
	game.initLocalGame("tracks/default.track");
	if(!game.addPlayer(&player, choice) || !game.addPlayer(&other, choice) || !game.readyAndLoad())
	{
		check(false, "loading");
		return 1;
	}
	game.setStartTime();
	CCar *car = (CCar *)theWorld->getMovingObject(player.m_MovingObjectId), *second = (CCar *)theWorld->getMovingObject(other.m_MovingObjectId);

	//Falling on the roof, first on grass, then on another car
	auto fall = [&](const CVector &place, CCollisionData::eSurface surface)
	{
		CMatrix upsideDown;
		upsideDown.rotZ(3.14159);
		car->placeAt(place, upsideDown);
		for(int i = 0; i < 200; i++)
		{
			game.step(0.02);
			for(const CCollisionData &c : car->m_AllCollisions)
				if(c.surface == surface && c.getRadVel() > 1.0) return true;
		}
		return false;
	};
	const CVector start = car->m_Position;
	for(int i = 0; i < 400 && theWorld->m_LastTime < 0.1; i++) game.step(0.02); //the start puts the cars on their places
	check(fall(second->m_Position + CVector(0, 2.5, 0), CCollisionData::eMetal), "hitting another car");
	check(fall(start + CVector(25, 6, 0), CCollisionData::eSoft) || fall(start + CVector(0, 6, 25), CCollisionData::eSoft), "falling into the grass");

	//Over the network and in replays
	bool ok = true;
	for(int i = 0; i < 4; i++)
	{
		CCollisionData hard, soft;
		hard.nor = soft.nor = CVector(1, 0, 0);
		hard.vdiff = CVector(10, 0, 0);
		soft.vdiff = CVector(1, 0, 0);
		hard.surface = CCollisionData::eSurface(i);
		soft.surface = CCollisionData::eSurface((i + 1) % 4);
		car->m_AllCollisions = {soft, hard};
		CBinBuffer data;
		car->getData(data);
		car->m_AllCollisions.clear();
		unsigned int pos = 0;
		ok = ok && car->setData(data, pos) && car->m_AllCollisions.size() == 1 && car->m_AllCollisions[0].surface == i;
	}
	check(ok, "the surface is in the messages");
	return failures == 0 ? 0 : 1;
}
