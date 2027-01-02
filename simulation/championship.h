/***************************************************************************
                          championship.h  -  Several races with points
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


#ifndef CHAMPIONSHIP_H
#define CHAMPIONSHIP_H

#include <vector>

#include "cstring.h"

class CChampionship
{
public:
	struct SCup
	{
		const char *name; //to be translated
		std::vector<const char *> tracks; //without directory and extension
	};
	static const std::vector<SCup> &getCups();

	struct SDriver
	{
		CString name, car;
		int points = 0, lastPoints = 0;
		std::vector<unsigned int> places; //of all races
	};

	void start(unsigned int cup, const std::vector<SDriver> &drivers);
	void stop() { m_Active = false; }
	void setCar(unsigned int driver, const CString &car); //for the next races

	void load(const CString &filename);
	bool save(const CString &filename) const;

	bool isActive() const { return m_Active; }
	bool isFinished() const { return m_Race >= getNumRaces(); }
	unsigned int getRace() const { return m_Race; } //starting with 0
	unsigned int getNumRaces() const { return getCup().tracks.size(); }
	const SCup &getCup() const { return getCups()[m_Cup]; }
	CString getTrackFile() const; //of the next race

	//places[i] is the place of driver i, starting with 1
	void addResults(const std::vector<unsigned int> &places);

	const std::vector<SDriver> &getDrivers() const { return m_Drivers; }
	std::vector<unsigned int> getRanking() const; //indices of drivers, the best one first

private:
	bool m_Active = false;
	unsigned int m_Cup = 0, m_Race = 0;
	std::vector<SDriver> m_Drivers;
};

#endif
