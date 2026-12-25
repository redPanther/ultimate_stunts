/***************************************************************************
                          medals.h  -  Medals for good times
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

#ifndef MEDALS_H
#define MEDALS_H

#include <vector>

#include "cstring.h"

enum EMedal
{
	eNoMedal,
	eBronzeMedal,
	eSilverMedal,
	eGoldMedal
};

//The slowest times (s) for the medals; all are 0 if there are no medals
struct SMedalTimes
{
	float gold = 0.0, silver = 0.0, bronze = 0.0;

	bool exist() const { return gold > 0.0; }
	EMedal getMedal(float time) const; //a negative time is not a finish
	float getTime(EMedal medal) const;

	//Computer players drive over the track with this car, so every car can win every medal.
	//conditions: like SConditions::getText. This takes about a second.
	static SMedalTimes calculate(const CString &track, const CString &car, const CString &conditions);
};

/*
The medals that have been won, and the times for them. A medal belongs to a track with a certain
car, handling model and weather. When the track file changes, it starts again.
*/
class CMedals
{
public:
	//Calculates the times when they're needed for the first time
	SMedalTimes getTimes(const CString &track, const CString &car, const CString &handling, const CString &conditions);

	//The same, but without calculating them
	SMedalTimes getKnownTimes(const CString &track, const CString &car, const CString &handling, const CString &conditions) const;

	//Returns the medal for this time, which may be worse than an earlier one
	EMedal addTime(const CString &track, const CString &car, const CString &handling, const CString &conditions, float time);

	//With this car, or with any car and any weather
	EMedal getMedal(const CString &track, const CString &car, const CString &handling, const CString &conditions) const;
	EMedal getBestMedal(const CString &track, const CString &handling) const;

	void removeTrack(const CString &track);

	bool load(const CString &filename);
	bool save(const CString &filename) const;

private:
	struct SEntry
	{
		CString track, car, variant; //variant: handling model and rain
		unsigned int checksum = 0; //of the track file
		SMedalTimes times;
		EMedal medal = eNoMedal;
	};
	std::vector<SEntry> m_Entries;

	int find(const CString &track, const CString &car, const CString &variant) const;
};

#endif
