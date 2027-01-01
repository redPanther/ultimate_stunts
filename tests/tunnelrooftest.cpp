/***************************************************************************
                          tunnelrooftest.cpp  -  Cars don't fall through tunnels, or into bridges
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
#include "datafile.h"
#include "headlessgame.h"
#include "usmisc.h"

static const int ROWS = 12, FIRST_TUNNEL = 2, LAST_TUNNEL = 7, START = 10;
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

//A round track, with the tunnel at the straight road after the start
static void writeTrack(const char *tunnel)
{
	CDataFile file("tracks/tunnelroof.track", true);
	const CString name = file.useExtern();
	FILE *fp = fopen(name.c_str(), "w");
	if(fp == nullptr) return;
	fprintf(fp, "TRACKFILE\n5\n%d\n1\n\nBEGIN\nEND\n\nBEGIN\nEND\n\n"
				"BEGIN\ntiles/empty.conf\ntiles/horiz.conf\ntiles/corner.conf\ntiles/roadhoriz.conf\ntiles/startfinish.conf:sf\ntiles/%s.conf\nEND\n\nBEGIN\n",
		ROWS, tunnel);
	for(int z = 0; z < ROWS; z++)
	{
		for(int x = 0; x < 5; x++)
		{
			int tile = 1, rotation = 0;
			const bool left = x == 1, right = x == 3, top = z == 0, bottom = z == ROWS - 1;
			if((top || bottom) && (left || right))
			{
				tile = 2;
				rotation = top ? (left ? 3 : 2) : (left ? 0 : 1);
			}
			else if((top || bottom) && x == 2)
			{
				tile = 3;
				rotation = 1;
			}
			else if(left || right) tile = 3;
			if(right && z == START) tile = 4;
			if(right && z >= FIRST_TUNNEL && z <= LAST_TUNNEL) tile = 5;
			fprintf(fp, "\t%d/%d/0", tile, rotation);
		}
		fprintf(fp, "\n");
	}
	fprintf(fp, "END\n\nBEGIN\n\n#Route 0\n");
	for(int z = START; z >= 0; z--) fprintf(fp, "3,%d,0:\n", z);
	fprintf(fp, "2,0,0:\n");
	for(int z = 0; z < ROWS; z++) fprintf(fp, "1,%d,0:\n", z);
	fprintf(fp, "2,%d,0:\n3,%d,0:\n3,%d,0: end\nEND\n", ROWS - 1, ROWS - 1, START);
	fclose(fp);
}

int main(int argc, char *argv[])
{
	shared_main(argc, argv);
	theMainConfig->setValue("simulation", "difficulty", "off");
	theMainConfig->setValue("simulation", "allow_reset", "false");

	const struct
	{
		const char *tile;
		float roof;
	} tunnels[] = {{"tunnels", 15.0}, {"tunnelhoriz", 9.8}, {"bridgehoriz1", 0.0}}; //the road on the bridge is another tile

	int failures = 0;

	//However slowly a car turns, it keeps its size. Without width, it would drive through walls.
	for(float angle = 1.0; angle > 0.0; angle *= 0.3)
	{
		CMatrix turn;
		turn.setRotation(angle * CVector(0.1, 0.9, 0.3).normal());
		for(const CVector &side : {CVector(1, 0, 0), CVector(0, 1, 0), CVector(0, 0, 1)})
		{
			const float length = (turn * side).abs();
			if(fabs(length - 1.0) < 1e-4) continue;
			failures++;
			printf("FAIL a rotation by %g changes the length 1 to %g\n", angle, length);
		}
	}

	for(const auto &tunnel : tunnels)
	{
		writeTrack(tunnel.tile);
		for(const CString &file : getDataDirContents("cars", ".conf"))
		{
			CHeadlessGame game;
			CTestPlayer player;
			CObjectChoice choice;
			choice.m_Filename = "cars/" + file;
			choice.m_PlayerName = "test";
			game.initLocalGame("tracks/tunnelroof.track");
			if(!game.addPlayer(&player, choice) || !game.readyAndLoad()) return 1;
			game.setStartTime();
			for(int i = 0; i < 170; i++) game.step(0.02); //the start

			//It comes down from a jump, and slides over the joints of the tiles. The second time, it is in the tunnel.
			CCar *car = (CCar *)theWorld->getMovingObject(player.m_MovingObjectId);
			const CMatrix orientation = car->m_OrientationMatrix;
			const CVector begin(3 * TILE, 0.0, (LAST_TUNNEL + 0.3) * TILE);
			for(bool above : {true, false})
			{
				if(above && tunnel.roof <= 0.0) continue;
				car->m_Position = begin + CVector(0.0, above ? tunnel.roof + 4.0 : 0.5, 0.0);
				car->m_OrientationMatrix = orientation;
				car->m_Velocity = CVector(0.0, above ? -10.0 : 0.0, -40.0);
				car->m_AngularVelocity = CVector(0.0, 0.0, 0.0);
				float lowest = 1000.0, highest = -1000.0;
				for(int i = 0; i < 250 && car->m_Position.z > (FIRST_TUNNEL - 0.4) * TILE; i++)
				{
					game.step(0.02);
					lowest = std::min<float>(lowest, car->m_Position.y);
					highest = std::max<float>(highest, car->m_Position.y);
				}
				const float distance = begin.z - car->m_Position.z;
				const bool ok = distance > 60.0 && (above ? lowest > tunnel.roof - 0.5 : highest < 3.0 && lowest > -1.0);
				if(!ok) failures++;
				printf("%-4s %-12s %-22s %s: %.0f m, height %.2f to %.2f m\n", ok ? "ok" : "FAIL", tunnel.tile, file.c_str(), above ? "on the roof" : "inside", distance, lowest, highest);
			}

			//Nobody drives through the walls of a bridge, from the inside or from the outside
			if(tunnel.roof > 0.0) continue;
			for(bool inside : {true, false})
			{
				const float speed = 30.0;
				CMatrix right;
				right.rotY(-0.25 * M_PI);
				car->m_Position = begin + CVector(inside ? 0.0 : -20.0, 0.5, 0.0);
				car->m_OrientationMatrix = right;
				car->m_Velocity = CVector(sqrt(0.5) * speed, 0.0, -sqrt(0.5) * speed);
				car->m_AngularVelocity = CVector(0.0, 0.0, 0.0);
				bool ok = true;
				for(int i = 0; i < 150; i++)
				{
					game.step(0.02);
					if((fabs(car->m_Position.x - begin.x) < 8.0) != inside) ok = false;
				}
				if(!ok) failures++;
				printf("%-4s %-12s %-22s against the wall from the %s\n", ok ? "ok" : "FAIL", tunnel.tile, file.c_str(), inside ? "inside" : "outside");
			}
		}
	}
	return failures > 0;
}
