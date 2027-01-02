/***************************************************************************
                          driverstats.cpp  -  What every human driver has done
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

#include "datafile.h"
#include "driverstats.h"

#define HEADER "DRIVERS 1"
#define MIN_DISTANCE 100.0 //m; less than this was no race
#define MAX_NUMBER 1000000000
#define MAX_DRIVERS 1000
#define MAX_OPPONENTS 100

CDriverStats::SDriver CDriverStats::get(unsigned int driver) const
{
	const auto i = m_Drivers.find(driver);
	return i == m_Drivers.end() ? SDriver() : i->second;
}

void CDriverStats::addRace(const std::vector<SResult> &results, bool countPlaces)
{
	for(const SResult &r : results)
	{
		if(r.driver == 0 || (!r.finished && r.distance < MIN_DISTANCE)) continue;
		SDriver &d = m_Drivers[r.driver];
		d.races++;
		d.jumps += r.numJumps;
		d.distance += r.distance;
		d.topSpeed = std::max(d.topSpeed, r.topSpeed);
		if(r.crashed) d.wrecks++;
		if(!countPlaces) continue;

		if(r.finished && r.place == 1 && results.size() > 1) d.wins++;
		for(const SResult &o : results)
		{
			if(o.driver != 0 || o.name == "") continue;
			//Nobody has won if both of them didn't get to the finish
			if(r.finished && (!o.finished || r.place < o.place)) d.opponents[o.name].won++;
			else if(o.finished) d.opponents[o.name].lost++;
		}
	}
}

/*
----------------------------------------
   FILE
----------------------------------------
*/

bool CDriverStats::load(const CString &filename)
{
	m_Drivers.clear();
	if(!dataFileExists(filename, true)) return false;
	CDataFile f(filename);
	if(f.readl() != HEADER) return false;

	SDriver *driver = nullptr;
	const int maxLines = 100000;
	for(int i = 0; i < maxLines; i++)
	{
		const CString line = f.readl();
		if(line == "END" || line == "\n") break;
		std::vector<CString> parts;
		CString rest = line;
		for(int tab = rest.inStr('\t'); tab >= 0; tab = rest.inStr('\t'))
		{
			parts.push_back(rest.mid(0, tab));
			rest = rest.mid(tab + 1);
		}
		parts.push_back(rest);

		auto number = [&parts](unsigned int part) -> unsigned int
		{ return std::clamp(parts[part].toInt(), 0, MAX_NUMBER); };
		auto real = [&parts](unsigned int part) -> float
		{
			const float value = parts[part].toFloat();
			return std::isfinite(value) ? std::clamp(value, 0.0f, 1e12f) : 0.0f;
		};
		if(parts[0] == "driver" && parts.size() >= 9)
		{
			driver = nullptr;
			if(number(1) == 0 || m_Drivers.size() >= MAX_DRIVERS) continue;
			driver = &m_Drivers[number(1)];
			*driver = SDriver();
			driver->races = number(2);
			driver->wins = number(3);
			driver->cups = number(4);
			driver->jumps = number(5);
			driver->wrecks = number(6);
			driver->distance = real(7);
			driver->topSpeed = real(8);
		}
		else if(parts[0] == "against" && parts.size() >= 4 && driver != nullptr && driver->opponents.size() < MAX_OPPONENTS)
			driver->opponents[parts[1]] = {number(2), number(3)};
	}
	return true;
}

bool CDriverStats::save(const CString &filename) const
{
	CDataFile f;
	if(!f.open(filename, true)) return false;
	f.writel(HEADER);
	for(const auto &[id, d] : m_Drivers)
	{
		f.writel(CString().format("driver\t%u\t%u\t%u\t%u\t%u\t%u\t%.0f\t%.2f", 200, id, d.races, d.wins, d.cups, d.jumps, d.wrecks, d.distance, d.topSpeed));
		for(const auto &[name, score] : d.opponents)
			f.writel("against\t" + name + CString().format("\t%u\t%u", 60, score.won, score.lost));
	}
	f.writel("END");
	f.close();
	return true;
}
