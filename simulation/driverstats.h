/***************************************************************************
                          driverstats.h  -  What every human driver has done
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

#ifndef DRIVERSTATS_H
#define DRIVERSTATS_H

#include <map>
#include <vector>

#include "cstring.h"

//Everything is about local races; the number of a driver never changes, unlike the name
class CDriverStats
{
public:
	struct SScore
	{
		unsigned int won = 0, lost = 0;
	};
	struct SDriver
	{
		unsigned int races = 0, wins = 0, cups = 0, jumps = 0, wrecks = 0;
		double distance = 0.0; //m
		float topSpeed = 0.0; //m/s
		std::map<CString, SScore> opponents; //computer players of the game, by name
	};

	//One of the cars after a race
	struct SResult
	{
		unsigned int driver = 0; //0 = a computer player
		CString name; //"" = one that isn't counted, such as an own opponent
		bool finished = false, crashed = false;
		unsigned int place = 1;
		float distance = 0.0, topSpeed = 0.0;
		unsigned int numJumps = 0;
	};
	//countPlaces: false if the result says nothing, because somebody turned back time
	void addRace(const std::vector<SResult> &results, bool countPlaces);
	void addCup(unsigned int driver) { m_Drivers[driver].cups++; }

	SDriver get(unsigned int driver) const;
	void remove(unsigned int driver) { m_Drivers.erase(driver); }

	bool load(const CString &filename);
	bool save(const CString &filename) const;

private:
	std::map<unsigned int, SDriver> m_Drivers;
};

#endif
