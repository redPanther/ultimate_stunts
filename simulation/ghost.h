/***************************************************************************
                          ghost.h  -  Racing against your own best time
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


#ifndef GHOST_H
#define GHOST_H

#include <vector>

#include "car.h"
#include "cstring.h"
#include "objectchoice.h"
#include "simulation.h"

/*
Records the races of the human players. The best one on every track is saved,
and shown the next time as a transparent car that doesn't take part in the race.
*/
//An orientation between a (f=0) and b (f=1), which must not differ too much
CMatrix mixOrientation(const CMatrix &a, const CMatrix &b, float f);

class CGhost : public CSimulation
{
public:
	//show = false: only records the race. The settings can switch it off too
	CGhost(const CString &trackfile, bool show = true);

	void addHumanPlayer(unsigned int movObjID, const CObjectChoice &choice);

	//Loads the ghost into the world, if there is one. The other objects have to be there.
	//It is only shown if the player drives alone: between real opponents, it is confusing.
	void loadObject(bool timeTrial);

	bool update() override;

	//The race goes on at an earlier time. After that, it can't become the best one any more
	void goBack(float time);

	bool isLoaded() const { return !m_Samples.empty(); }

protected:
	struct SSample
	{
		float time = 0.0; //since the start
		CVector position;
		CMatrix orientation;
		float steering[4], height[4];
	};

	CString m_Filename;
	unsigned int m_TrackChecksum; //a ghost is useless when the track has been changed
	bool m_Show;

	//The best race
	CObjectChoice m_Choice;
	float m_TotalTime; //with penalty time; negative if there is none
	std::vector<SSample> m_Samples;
	CCar *m_Car; //nullptr if it's not shown
	unsigned int m_Current;

	//The current race
	struct SRecorder
	{
		unsigned int movObjID = 0;
		CObjectChoice choice;
		std::vector<SSample> samples;
		bool ready = false;
		unsigned int nearest = 0; //the ghost was here at this position
	};
	std::vector<SRecorder> m_Recorders;
	bool m_Counts = true;

	bool load();
	void save(const SRecorder &recorder, float totalTime);
	void record(SRecorder &recorder);
	void updateCar(float time);
	void updateDelta(SRecorder &recorder, float time);
};

#endif
