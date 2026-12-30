/***************************************************************************
                          racestatus.h  -  Position in the race, wrong way, split times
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


#ifndef RACESTATUS_H
#define RACESTATUS_H

#include <vector>

#include "car.h"
#include "track.h"

/*
Information for the drivers. It has no influence on the race, and only needs the
positions of the cars, so it also works for replays and network games.
*/
class CRaceStatus
{
public:
	//To be called when all objects of a new race are loaded
	void reset();

	//To be called after every update of the simulation. Fills in CCar::m_Race.
	void update();

private:
	struct STracker
	{
		int route, tile; //last known position on the track
		float wrongTime; //how long it has been driving in the wrong direction
		unsigned int numSplits;
	};
	std::vector<STracker> m_Trackers; //for every moving object

	static void updateStatistics(CCar *car);
	void updateProgress(CCar *car, STracker &tracker);
	void updateSplits(CCar *car, STracker &tracker);
	void updatePlaces();

	static CVector tilePosition(const CTrack::CCheckpoint &c);
	static bool isAhead(const CCar *a, const CCar *b);
};

#endif
