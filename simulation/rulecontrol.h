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
		SRoutePos pos{};
		CVector position;
		CMatrix orientation;
	};
	struct SResetState
	{
		std::vector<SCheckpoint> checkpoints; //good places where the car has been
		unsigned int next = 0; //index of the place for the next reset
		float lastTime = 0.0;
	};
	std::vector<SResetState> m_ResetStates; //for every car
	std::vector<float> m_MissingTimes; //for every car: when it was told that a part of the track is missing

	std::vector<float> m_WaterTimes; //for every car: when it fell into the water. Negative: it isn't there

	bool m_BeforeStart = false; //true as long as t < 0
	std::vector<CVector> m_PreviousCarPositions; //needed for accurate finish time checking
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
	void addPenaltyDistance(CCar *car, float distance);
	bool isTooMuch(float distance) const; //to leave out
	void tellMissing(unsigned int movObjIndex, const CCar *car);
	float getFinishDirection() const;

	void finish(CCar *car);
	bool checkFinished();

	int m_StartX = 0, m_StartY = 0, m_StartH = 0, m_StartRot = 0, m_StartIndex = 0,
		m_FinishX = 0, m_FinishY = 0, m_FinishH = 0, m_FinishRot = 0, m_FinishIndex = 0;

	bool m_AllowReset;
	bool m_WaterIsEnd; //of the race, in the style of 1990
	std::vector<CDrivingLine> m_Lines; //of every route
	bool isRightDirection(unsigned int route, const CVector &position, const CVector &forward);
	float m_StuntTime;
	void updateWater(unsigned int movObjIndex, CCar *car);
	void updateCheckpoints(unsigned int movObjIndex, CCar *car);
	void resetCar(unsigned int movObjIndex, CCar *car);
};

#endif
