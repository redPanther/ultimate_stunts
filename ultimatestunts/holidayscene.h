/***************************************************************************
                          holidayscene.h  -  Decoration of the track on holidays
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



#ifndef HOLIDAYSCENE_H
#define HOLIDAYSCENE_H

#include <vector>

#include "holiday.h"
#include "vector.h"

class CHolidayScene
{
public:
	void reset(); //for the track that is loaded in theWorld

	//Next to the road; nobody can crash into it. Christmas: decorated firs. Easter: eggs, and sometimes
	//a hare. Halloween: pumpkins.
	void drawPlaces(const CVector &center, float range);

	//At Easter, one golden egg is hidden somewhere. The first player who drives there gets a message.
	void updateGoldenEgg();

	void drawBats(const CVector &center, float range) const; //above the pumpkins

	//Fireworks at New Year, in front of the camera. low: earlier and lower, to see them out of a car
	void updateFireworks(const CVector &camera, const CVector &direction, bool low);
	void drawFireworks() const;

private:
	struct SPlace
	{
		CVector position;
		CVector back; //against the driving direction, so where the cars come from
		float size = 0.0, angle = 0.0; //both are random; size is 0.0 .. 1.0
		unsigned int number = 0;
	};
	std::vector<SPlace> m_Places;
	EHoliday m_PlacesFor = eNoHoliday;
	bool m_PlacesFound = false;
	void findPlaces();
	void update(); //finds them if it's necessary

	std::vector<SPlace> m_GoldenEgg; //only one, or none

	static void drawTree(const SPlace &place);
	static void drawEggs(const SPlace &place);
	static void drawPumpkins(const SPlace &place);

	struct SRocket
	{
		CVector place; //where it explodes
		CVector color, color2;
		float start = 0.0; //s
		float size = 0.0; //m
		std::vector<CVector> directions; //of the sparks
	};
	std::vector<SRocket> m_Rockets;
	float m_NextRocket = 0.0, m_LastTime = 0.0;
};

#endif
