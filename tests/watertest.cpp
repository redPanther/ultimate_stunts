/***************************************************************************
                          watertest.cpp  -  Cars that fall into the water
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

#include <cmath>
#include <cstdio>

#include "car.h"
#include "carinput.h"
#include "datafile.h"
#include "headlessgame.h"
#include "usmisc.h"

static const float TILE = 60.0;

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

//A small round track, with a lake in the middle
static void writeTrack()
{
	CDataFile file("tracks/lake.track", true);
	const CString name = file.useExtern();
	FILE *fp = fopen(name.c_str(), "w");
	if(fp == nullptr) return;
	fprintf(fp, "TRACKFILE\n5\n5\n1\n\nBEGIN\nEND\n\nBEGIN\nEND\n\n"
				"BEGIN\ntiles/empty.conf\ntiles/horiz.conf\ntiles/corner.conf\ntiles/roadhoriz.conf\ntiles/startfinish.conf:sf\ntiles/water1.conf\nEND\n\n"
				"BEGIN\n"
				"	2/3/0	3/1/0	3/1/0	3/1/0	2/2/0\n"
				"	3/0/0	1/0/0	1/0/0	1/0/0	3/0/0\n"
				"	3/0/0	1/0/0	5/0/-1	1/0/0	4/0/0\n"
				"	3/0/0	1/0/0	1/0/0	1/0/0	3/0/0\n"
				"	2/0/0	3/1/0	3/1/0	3/1/0	2/1/0\n"
				"END\n\nBEGIN\n\n#Route 0\n4,2,0:\n4,1,0:\n4,0,0:\n3,0,0:\n2,0,0:\n1,0,0:\n0,0,0:\n0,1,0:\n0,2,0:\n0,3,0:\n0,4,0:\n"
				"1,4,0:\n2,4,0:\n3,4,0:\n4,4,0:\n4,3,0:\n4,2,0: end\nEND\n");
	fclose(fp);
}

int main(int argc, char *argv[])
{
	shared_main(argc, argv);
	writeTrack();

	const struct
	{
		const char *difficulty, *style;
		bool canReset;
		float damage;
		bool isWrecked;
	} rules[] = {{"off", "modern", true, 0.0, false}, {"easy", "modern", true, 0.15, false}, {"normal", "modern", true, 0.3, false}, {"hard", "modern", true, 0.5, false},
		{"classic", "modern", true, 1.0, true}, {"normal", "modern", false, 1.0, true}, {"off", "modern", false, 0.0, false},
		{"normal", "1990", true, 1.0, true}, {"easy", "1990", true, 1.0, true}, {"off", "1990", true, 0.0, false}};

	int failures = 0;
	for(const auto &r : rules)
	{
		theMainConfig->setValue("simulation", "difficulty", r.difficulty);
		theMainConfig->setValue("graphics", "style", r.style);
		theMainConfig->setValue("simulation", "allow_reset", r.canReset ? "true" : "false");
		const bool canStay = !r.canReset && !r.isWrecked; //nothing would bring it back

		CHeadlessGame game;
		CTestPlayer player;
		CObjectChoice choice;
		choice.m_Filename = "cars/f1.conf";
		choice.m_PlayerName = "test";
		game.initLocalGame("tracks/lake.track");
		if(!game.addPlayer(&player, choice) || !game.readyAndLoad()) return 1;
		game.setStartTime();
		for(int i = 0; i < 170; i++) game.step(0.02); //the start

		CCar *car = (CCar *)theWorld->getMovingObject(player.m_MovingObjectId);
		const CVector start = car->m_Position, lake(2 * TILE, 0.0, 2 * TILE);
		bool ok = theWorld->m_Detector.getWaterDepth(start) < 0.0 && theWorld->m_Detector.getWaterDepth(lake) < 0.0 &&
			fabs(theWorld->m_Detector.getWaterDepth(lake - CVector(0.0, 5.0, 0.0)) - 2.0) < 0.01;
		car->m_Position = lake + CVector(0.0, 1.0, 0.0);
		car->m_Velocity = CVector(0.0, 0.0, -10.0);
		float flooded = 0.0, fill = 0.0, halfDamage = -1.0, earlyDepth = 0.0, lateDepth = 0.0;
		for(int i = 0; i < 250; i++)
		{
			game.step(0.02);
			if(!car->m_Flooded) continue;
			flooded += 0.02;
			if(car->m_WaterFill < fill) ok = false; //it only gets more
			fill = car->m_WaterFill;
			if(halfDamage < 0.0 && fill > 0.5) halfDamage = car->m_RuleStatus.m_Damage;
			if(fill < 0.3) earlyDepth = car->m_WaterDepth;
			lateDepth = car->m_WaterDepth;
		}
		const CCarRuleStatus &status = car->m_RuleStatus;
		const bool isBack = (car->m_Position - start).abs() < 5.0;
		ok = ok && isBack == (r.canReset && !r.isWrecked) && fabs(status.m_Damage - r.damage) < 0.01 &&
			(status.state == CCarRuleStatus::eCrashed) == r.isWrecked && (canStay ? flooded == 0.0 : flooded > 2.5) && (!isBack || flooded < 2.9);
		if(!canStay) ok = ok && fill > 0.95 && fabs(halfDamage - (r.isWrecked ? 1.0 : 0.5 * r.damage)) < 0.01 && earlyDepth < 3.5 && lateDepth > earlyDepth;
		if(!ok) failures++;
		printf("%-4s %-8s %-6s %-13s: %.1f s in the water, %.1f to %.1f m deep, damage %.2f, %s\n", ok ? "ok" : "FAIL", r.difficulty, r.style, r.canReset ? "with reset" : "without reset",
			flooded, earlyDepth, lateDepth, status.m_Damage, isBack ? "back on the road" : "not on the road");
	}
	return failures > 0;
}
