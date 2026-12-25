/***************************************************************************
                          handling.h  -  How the cars drive: from arcade to simulation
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

#ifndef HANDLING_H
#define HANDLING_H

#include "cstring.h"
#include "material.h"

/*
Setting simulation:handling:
	classic:    the driving physics of Ultimate Stunts 0.7
	arcade:     much grip, easy drifts, many driving aids
	sport:      realistic tires with some help
	simulation: no help at all
*/
struct SHandling
{
	SHandling() : SHandling("classic") {}
	explicit SHandling(const CString &name);

	//Reads the setting. Unknown and missing values give "sport".
	static SHandling fromConfig();

	CString name;
	bool classic; //all values below are not used

	//Tires
	float roundness; //0.0 = full grip for steering and braking together; 1.0 = they share it
	float slideGrip; //grip of a sliding tire, compared with the maximum
	float peakAngle; //slip angle (rad) at which a tire has its maximum grip
	float peakSlip; //the same for braking and accelerating (fraction of the speed)

	//Steering
	float steerLock; //factor for the maximum steering angle of the car
	float steerSpeed; //fraction/s
	float counterSteer; //how much the car steers into a slide by itself: 0.0 .. 1.0

	//Driving aids
	float maxDrift; //angle (rad) that a drift doesn't exceed; 0.0 = no limit
	float yawDamping; //1/s, during a drift
	bool abs, tractionControl;

	float engineBrake; //fraction of the maximum torque, without gas

	//Setting simulation:power_gear, for every model: see CCar::updatePowerGear
	bool powerGear = false;

	//Factor for the grip on a surface, and for the slip at which the grip is maximal
	float getSurfaceGrip(CMaterial::eSurface surface) const;
	float getSurfaceSlip(CMaterial::eSurface surface) const;

	//Factor for the rolling resistance: with less grip, the car could get stuck
	float getSurfaceDrag(CMaterial::eSurface surface) const;

	//File names of times that can't be compared with those of other models
	CString getFileSuffix() const
	{ return (classic ? CString("") : CString("-") + name) + (powerGear ? "-powergear" : ""); }

protected:
	float m_Dirt, m_Ice, m_Grass;
};

#endif
