/***************************************************************************
                          championship.cpp  -  Several races with points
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

#include "championship.h"

#define N_(String) String

const std::vector<CChampionship::SCup> &CChampionship::getCups()
{
	//Tracks that the computer players can drive
	static const std::vector<SCup> cups = {
		{N_("Beginner's cup"), {"downhill", "corners", "default"}},
		{N_("Mountain cup"),   {"hill", "clifftest", "serge", "mountain"}},
		{N_("Stunt cup"),      {"default", "oleg_sup", "andr3", "andr4", "andr2"}}
	};
	return cups;
}

void CChampionship::start(unsigned int cup, const std::vector<SDriver> &drivers)
{
	m_Cup = cup;
	m_Race = 0;
	m_Drivers = drivers;
	m_Active = true;
}

CString CChampionship::getTrackFile() const
{
	return CString("tracks/") + getCup().tracks[isFinished() ? 0 : m_Race] + ".track";
}

void CChampionship::addResults(const std::vector<unsigned int> &places)
{
	if(isFinished()) return;

	static const int points[] = {10, 7, 5, 3, 2, 1};
	for(unsigned int i=0; i < m_Drivers.size() && i < places.size(); i++)
	{
		SDriver &d = m_Drivers[i];
		d.lastPoints = places[i] >= 1 && places[i] <= sizeof(points)/sizeof(points[0]) ? points[places[i]-1] : 0;
		d.points += d.lastPoints;
		d.places.push_back(places[i]);
	}
	m_Race++;
}

std::vector<unsigned int> CChampionship::getRanking() const
{
	std::vector<unsigned int> ret;
	for(unsigned int i=0; i < m_Drivers.size(); i++) ret.push_back(i);

	//With the same number of points, the best place counts, and then the last race
	std::stable_sort(ret.begin(), ret.end(), [this](unsigned int a, unsigned int b)
	{
		const SDriver &da = m_Drivers[a], &db = m_Drivers[b];
		if(da.points != db.points) return da.points > db.points;
		if(da.places.empty() || db.places.empty()) return false;
		unsigned int bestA = *std::min_element(da.places.begin(), da.places.end());
		unsigned int bestB = *std::min_element(db.places.begin(), db.places.end());
		if(bestA != bestB) return bestA < bestB;
		return da.places.back() < db.places.back();
	});
	return ret;
}
