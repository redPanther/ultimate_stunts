/***************************************************************************
                          carengine.h  -  Engine + drivetrain of a car
                             -------------------
    begin                : di mrt 8 2005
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

#ifndef CARENGINE_H
#define CARENGINE_H

#include <vector> //STL vector template
namespace std
{
}
using namespace std;

class CLConfig;

/**
  *@author CJP
  */

class CCarEngine
{
public:
	CCarEngine();
	~CCarEngine();

	//Drivetrain settings:
	vector<float> m_GearRatios;
	float m_DifferentialRatio = 0.0;
	float m_FrontTraction = 0.0, m_RearTraction = 0.0;

	//Torque curve settings:
	float m_M0 = 0.0; //Torque @ 0 RPM
	float m_Mmax = 0.0, m_w_Mmax = 0.0; //Max torque point
	float m_Pmax = 0.0, m_w_Pmax = 0.0; //Max power point
	float m_w_Zero = 0.0; //zero-torque point

	//Instead of the points above: values with a fixed distance, starting with 0 rad/s
	vector<float> m_TorqueCurve;
	float m_TorqueStep = 0.0;
	float m_LaunchTorque = 0.0, m_w_Launch = 0.0; //only in the first gear, up to this speed

	//The torque curve of a car, multiplied with a factor
	void loadTorque(CLConfig &conf, float factor = 1.0);


	//input:
	float m_Gas;
	float m_EngineBrake = 0.0; //fraction of the maximum torque, without gas
	float m_PowerFactor; //1.0 = full power; less for a damaged car
	unsigned int m_Gear;

	//from wheels:
	float m_MainAxisW;
	void update(float dt, float w1, float w2, float w3, float w4);

	//to wheels:
	float m_MainAxisM;
	float getWheelM(unsigned int wheelnr);

	float getGearRatio(int gear = -1) const;
	float getEngineM(float wengine, int gear = -1) const;
};

#endif
