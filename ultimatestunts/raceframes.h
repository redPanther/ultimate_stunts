/***************************************************************************
                          raceframes.h  -  Remembers where the cars were during a race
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

#ifndef RACEFRAMES_H
#define RACEFRAMES_H

#include <vector>

#include "matrix.h"
#include "vector.h"

//Everything that can be seen of all cars at one moment
struct SRaceFrame
{
	struct SCarState
	{
		CVector position, velocity;
		CMatrix orientation;
		float steering[4], rotation[4], height[4];
		float damage = 0.0, brakeLight = 0.0;
		int state = 0; //CCarRuleStatus::eState
	};
	float time = 0.0;
	std::vector<SCarState> cars;

	//From the world, and back into it. f: 0.0 = a, 1.0 = b
	static SRaceFrame get();
	static void set(const SRaceFrame &a, const SRaceFrame &b, float f);
};

/*
The whole race until now, for looking at it during a pause.
*/
class CRaceFrames
{
public:
	void clear() { m_Frames.clear(); }
	void add(float time); //the current state of the world; not more often than necessary

	bool empty() const { return m_Frames.empty(); }
	float getEnd() const { return m_Frames.empty() ? 0.0 : m_Frames.back().time; }

	void show(float time) const; //moves the cars

	//Forgets everything after this time
	void goBack(float time);

private:
	std::vector<SRaceFrame> m_Frames;
};

#endif
