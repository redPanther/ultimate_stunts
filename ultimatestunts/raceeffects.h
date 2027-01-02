/***************************************************************************
                          raceeffects.h  -  Skid marks, sparks and dents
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


#ifndef RACEEFFECTS_H
#define RACEEFFECTS_H

#include <vector>

#include "car.h"
#include "sceneshader.h"
#include "vector.h"

/*
Effects that show what has happened in a race. All information comes from the
moving objects, so they also work for replays and network games.
*/
class CRaceEffects
{
public:
	CRaceEffects();

	//To be called when the objects of a new race are loaded
	void reset();

	//The race goes on at an earlier time; the damage of the cars must already be the one of that time
	void goBack(float time);

	//To be called once per frame; without showEffects, only what belongs to the cockpit
	void update(bool showEffects);

	void drawSkidMarks(const CVector &camera, float maxDistance) const;
	void drawSparks() const;
	void drawDrops() const;

	//How much water is in a car. Without the rules, so it is there in replays too
	float getWaterFill(unsigned int movObj) const { return movObj < m_Cars.size() ? m_Cars[movObj].waterFill : 0.0; }

	//The dents in the body of a moving object
	const std::vector<CSceneShader::SDent> &getDents(unsigned int movObj) const;

private:
	struct SWheelTrack
	{
		bool active = false;
		CVector left, right; //end of the last mark
		float strength = 0.0;
	};
	struct SCarState
	{
		SWheelTrack wheels[4];
		float damage = 0.0;
		bool inWater = false;
		float waterFill = 0.0; //0.0 - 1.0 = full
		std::vector<CSceneShader::SDent> dents;
		std::vector<float> dentDamage; //of the car, when the dents were made
	};
	std::vector<SCarState> m_Cars;

	struct SMark
	{
		CVector corners[4];
		float strength[2]; //begin, end
		bool soft = false; //on grass etc.
		float time = 0.0;
	};
	std::vector<SMark> m_Marks; //when it's full, the oldest ones are replaced
	unsigned int m_NextMark;

	struct SSpark
	{
		CVector position, velocity;
		float age = 0.0, life = 0.0;
	};
	std::vector<SSpark> m_Sparks;
	std::vector<SSpark> m_Drops; //of water

	void updateSkidMarks(const CCar *car, SCarState &state);
	void updateSparks(const CCar *car);
	void updateWaterFill(const CCar *car, SCarState &state);
	void updateWater(const CCar *car, SCarState &state);
	void updateDents(const CCar *car, SCarState &state);
	void fly(std::vector<SSpark> &list);
	static float random(); //-1.0 .. 1.0
};

#endif
