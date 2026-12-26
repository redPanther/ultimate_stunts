/***************************************************************************
                          rulecontrol.h  -  Check if players follow the rules
                             -------------------
    begin                : do sep 11 2003
    copyright            : (C) 2003 by CJP
    email                : cornware-cjp@users.sourceforge.net
 ***************************************************************************/

/***************************************************************************
 *                                                                         *
 *   This program is free software; you can redistribute it and/or modify  *
 *   it under the terms of the GNU General Public License as published by  *
 *   the Free Software Foundation; either version 2 of the License, or     *
 *   (at your option) any later version.                                   *
 *                                                                         *
 ***************************************************************************/

#ifndef RULECONTROL_H
#define RULECONTROL_H

#include <vector> //STL vector template
namespace std
{
}
using namespace std;

#include "simulation.h"
#include "car.h"
#include "drivingline.h"
#include "track.h"

#include "vector.h"

/**
  *@author CJP
  */

struct SRuleState
{
	struct SRoutePos
	{
		unsigned int route;
		unsigned int tile;
	};

	//Putting cars back on the road
	struct SCheckpoint
	{
		SRoutePos pos;
		CVector position;
		CMatrix orientation;
	};
	struct SResetState
	{
		vector<SCheckpoint> checkpoints; //good places where the car has been
		unsigned int next; //index of the place for the next reset
		float lastTime;
	};
	vector<SResetState> m_ResetStates; //for every car

	bool m_BeforeStart; //true as long as t < 0
	vector<CVector> m_PreviousCarPositions; //needed for accurate finish time checking
};

class CRuleControl : public CSimulation, public SRuleState
{
public:
	CRuleControl();
	~CRuleControl() override;

	//while playing:
	bool update() override;

	//Duration (s) of a game about stunt points
	static float getStuntTime();

	//The way back from a position to the nearest one where the car was legally; public for the tests
	static float getSmallestDistance(const std::vector<CTrack::CRoute> &routes, const std::vector<int> &lastPosition, SRoutePos &from, SRoutePos to);
	static float getDirectDistance(const std::vector<CTrack::CRoute> &routes, SRoutePos from, SRoutePos to);

	//Everything that changes during a race, for going back in time
	const SRuleState &getState() const { return *this; }
	void setState(const SRuleState &s) { static_cast<SRuleState &>(*this) = s; }

protected:
	bool m_FirstUpdate; //only true on the first iteration

	bool findStartFinish();

	//Car rules:
	void placeStart();
	void updateCarRules(unsigned int movObjIndex, CCar *car);

	void reachRoute(CCarRuleStatus &status, unsigned int route, unsigned int tile);
	void addPenaltytime(CCar *car, float t);

	void finish(CCar *car);
	bool checkFinished();

	int m_StartX, m_StartY, m_StartH, m_StartRot, m_StartIndex,
		m_FinishX, m_FinishY, m_FinishH, m_FinishRot, m_FinishIndex;

	bool m_AllowReset;
	vector<CDrivingLine> m_Lines; //of every route
	bool isRightDirection(unsigned int route, const CVector &position, const CVector &forward);
	float m_StuntTime;
	void updateCheckpoints(unsigned int movObjIndex, CCar *car);
	void resetCar(unsigned int movObjIndex, CCar *car);

};

#endif
