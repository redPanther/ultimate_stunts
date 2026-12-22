/***************************************************************************
                          stunts.h  -  Recognises stunts, and gives points for them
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

#ifndef STUNTS_H
#define STUNTS_H

#include <vector>

#include "car.h"

/*
Recognises jumps, rolls, loopings, drifts etc. from the movement of the cars.
Several stunts shortly after each other are a combination: every next one counts
one time more. The points for a jump are only given after a good landing.
*/
class CStunts
{
public:
	//To be called when all objects of a new race are loaded
	void reset();

	//To be called after every update of the simulation. Fills in CCar::m_Stunts.
	void update();

	static CString getName(CCar::SStunts::eType type);

private:
	typedef CCar::SStunts::eType eType;

	struct SStunt
	{
		eType type;
		float value, points, begin;
	};
	struct STracker
	{
		CVector lastPosition;
		float damage = 0.0;

		bool flying = false;
		float flyStart = 0.0, landTime = -1000.0, awardTime = -1000.0;
		CVector flyRotation; //rad around the axes of the car

		bool tilted = false;
		float tiltStart = 0.0;
		CVector tiltRotation;
		float tiltUp = 1.0; //the smallest vertical component of the direction to the top of the car

		float driftStart = -1.0, driftEnd = 0.0, driftPoints = 0.0, driftAngle = 0.0;

		std::vector<SStunt> pending; //until it's clear that the landing was good
	};
	std::vector<STracker> m_Trackers;

	void updateAir(CCar *car, STracker &t, float now, const CVector &rotation);
	void updateTilt(CCar *car, STracker &t, float now, const CVector &rotation);
	void updateDrift(CCar *car, STracker &t, float now);
	void award(CCar *car, const SStunt &stunt, float now);
};

#endif
