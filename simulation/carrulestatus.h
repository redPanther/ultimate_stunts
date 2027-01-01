/***************************************************************************
                          carrulestatus.h  -  Rule status of a racing car
                             -------------------
    begin                : wo apr 6 2005
    copyright            : (C) 2005 by CJP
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

#ifndef CARRULESTATUS_H
#define CARRULESTATUS_H

#include <vector> //STL vector template


/**
  *@author CJP
  */

class CCarRuleStatus
{
public:
	CCarRuleStatus();
	~CCarRuleStatus();

	//return false when it's invalid, e.g.
	//finishing when already finished
	bool start();
	bool finish();
	bool crash();

	//Processes a collision with the given speed (m/s) at the given time (s).
	//Returns true if this wrecks the car.
	bool addImpact(float speed, float time);

	//The speed (m/s) for addImpact of a car that lands with the given speed towards the ground.
	//cosAngle: 1.0 = parallel to the ground, -1.0 = on its roof. Negative result: no damage at all
	float getLandingImpact(float speed, float cosAngle) const;

	//Water runs into the car; 1.0 = it is full. Returns true if this wrecks the car.
	bool addWater(float part);

	//Remaining part of the engine power: 1.0 for an undamaged car
	float getPowerFactor() const;
	bool addPenalty(float time);

	float startTime; //time when it started racing
	float penaltyTime; //penalty time accumulated while playing
	float finishTime; //time when it finished racing

	enum
	{
		eNotStarted = 0,
		eRacing = 1,
		eFinished = 2,
		eCrashed = 3,
		eGivenUp = 4
	} state;


	std::vector<int> lastPosition; //last legal position on a route

	//tile where the car currently is
	unsigned int currentTile = 0;
	unsigned int currentRoute = 0;

	float m_Damage; //0.0 = undamaged, 1.0 = wrecked

	//How well cars survive collisions
	struct SDamageModel
	{
		const char *name; //value of the difficulty setting
		float minSpeed; //slower collisions do no damage (m/s)
		float wreckSpeed; //a single collision at this speed wrecks a new car (m/s)
		float powerLoss; //lost part of the engine power just before being wrecked
		float softLanding; //what the suspension and the tires can take when the car lands on its wheels (m/s)
		float waterDamage; //of a car that is full of water
	};
	const SDamageModel *m_DamageModel; //NULL: cars are indestructible

private:
	//The current collision. It can take several simulation steps, and hit
	//several faces, but must only be counted once.
	float m_ImpactTime, m_ImpactDamage;
};

#endif
