/***************************************************************************
                          carperformance.cpp  -  What a car can do, for the data sheet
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

#include <algorithm>
#include <cmath>

#include "bound.h"
#include "carengine.h"
#include "carperformance.h"
#include "datafile.h"
#include "handling.h"
#include "lconfig.h"

#define STEP 0.005 //s
#define MAX_TIME 90.0 //s
#define WHEEL_INERTIA 0.5 //of a disc

CCarPerformance CCarPerformance::calculate(const CString &carfile)
{
	CCarPerformance ret;
	CDataFile dfile(carfile);
	CLConfig conf(dfile.useExtern());

	CCarEngine engine;
	for(const char *gear : {"gear0", "gear1", "gear2", "gear3", "gear4", "gear5", "gear6"})
	{
		float ratio = conf.getValue("engine", gear).toFloat();
		if(ratio > 0.00001 || CString(gear) == "gear0") engine.m_GearRatios.push_back(ratio);
	}
	engine.m_DifferentialRatio = conf.getValue("engine", "differentialratio").toFloat();
	engine.m_M0 = conf.getValue("engine", "zerotorque").toFloat();
	engine.m_Mmax = conf.getValue("engine", "maxtorque").toFloat();
	engine.m_w_Mmax = conf.getValue("engine", "w_maxtorque").toFloat();
	engine.m_Pmax = conf.getValue("engine", "maxpower").toFloat();
	engine.m_w_Pmax = conf.getValue("engine", "w_maxpower").toFloat();
	engine.m_w_Zero = conf.getValue("engine", "w_zero").toFloat();

	const char *axles[] = {"frontwheels", "rearwheels"};
	float traction[2], radius[2], mu[2], roll[2], wheelMass[2], downforce[2];
	CVector position[2];
	for(int i = 0; i < 2; i++)
	{
		traction[i] = conf.getValue(axles[i], "traction").toFloat();
		mu[i] = conf.getValue(axles[i], "mu").toFloat();
		roll[i] = conf.getValue(axles[i], "roll").toFloat();
		wheelMass[i] = conf.getValue(axles[i], "mass").toFloat();
		downforce[i] = conf.getValue(axles[i], "downforce").toFloat();
		position[i] = conf.getValue(axles[i], "position").toVector();
		CBound wheel(nullptr);
		wheel.load(conf.getValue(axles[i], "geometry"), CParamList());
		radius[i] = std::max(0.1f, wheel.m_CylinderRadius);
	}
	ret.power = engine.m_Pmax;
	ret.mass = conf.getValue("body", "mass").toFloat();
	ret.drive = traction[0] < 0.01 ? eRear : (traction[1] < 0.01 ? eFront : eAll);
	if(ret.mass <= 0.0 || engine.m_GearRatios.size() < 2) return ret;
	const float cwa = conf.getValue("body", "cwa").toFloat();

	//How the weight is distributed: more on the rear wheels while accelerating
	const CVector center = conf.getValue("body", "centerofmass").toVector();
	const float wheelbase = std::max(0.5f, fabsf(position[1].z - position[0].z));
	const float height = std::max(0.0f, 0.5f * (radius[0] + radius[1] - position[0].y - position[1].y) + center.y);
	const float rearShare = std::clamp((center.z - position[0].z) / (position[1].z - position[0].z), 0.0f, 1.0f);

	unsigned int gear = 1;
	float v = 0.0, acceleration = 0.0;
	for(int step = 0; step * STEP < MAX_TIME; step++)
	{
		if(step % int(INTERVAL / STEP + 0.5) == 0)
		{
			//The top speed is reached
			if(ret.speed.size() > 50 && v < ret.speed[ret.speed.size() - 50] + 0.05) break;
			ret.speed.push_back(v);
		}

		//The gears are used like the automatic gearbox does it
		const float wAxis = traction[0] * v / radius[0] + traction[1] * v / radius[1];
		auto getTorque = [&](unsigned int g)
		{ return engine.getEngineM(wAxis * engine.getGearRatio(g)) * engine.getGearRatio(g); };
		if(gear + 1 < engine.m_GearRatios.size() && getTorque(gear + 1) > getTorque(gear)) gear++;
		const float torque = getTorque(gear);
		float inertia = 0.0;

		float force = -cwa * v * v;
		for(int i = 0; i < 2; i++)
		{
			float share = i == 0 ? 1.0 - rearShare : rearShare, transfer = ret.mass * acceleration * height / wheelbase;
			float normal = std::max(0.0f, 9.81f * ret.mass * share + (i == 0 ? -transfer : transfer) + downforce[i] * v * v);
			force += std::min(traction[i] * torque / radius[i], 0.95f * mu[i] * normal); //traction control
			force -= roll[i] * normal * std::min(1.0f, v / 3.0f) / radius[i];
			inertia += 2.0 * WHEEL_INERTIA * wheelMass[i];
		}
		const float before = v;
		acceleration = force / (ret.mass + inertia);
		v = std::max(0.0f, v + float(STEP) * acceleration);
		if(ret.time100 < 0.0 && v > 100.0 / 3.6) ret.time100 = STEP * (step + (100.0 / 3.6 - before) / (v - before));
		ret.topSpeed = std::max(ret.topSpeed, v);
	}
	return ret;
}
