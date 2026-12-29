/***************************************************************************
                          carengine.cpp  -  Engine + drivetrain of a car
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

#include <cmath>

#include "carengine.h"
#include "lconfig.h"

CCarEngine::CCarEngine()
{
	m_Gear = 1;
	m_MainAxisM = 0.0;
	m_MainAxisW = 0.0;
	m_Gas = 0.0;
	m_PowerFactor = 1.0;
}

CCarEngine::~CCarEngine()
{
}

void CCarEngine::loadTorque(CLConfig &conf, float factor)
{
	m_M0 = factor * conf.getValue("engine", "zerotorque").toFloat();
	m_Mmax = factor * conf.getValue("engine", "maxtorque").toFloat();
	m_w_Mmax = conf.getValue("engine", "w_maxtorque").toFloat();
	m_Pmax = factor * conf.getValue("engine", "maxpower").toFloat();
	m_w_Pmax = conf.getValue("engine", "w_maxpower").toFloat();
	m_w_Zero = conf.getValue("engine", "w_zero").toFloat();

	m_TorqueStep = conf.getValue("engine", "torquestep").toFloat();
	m_LaunchTorque = factor * conf.getValue("engine", "launchtorque").toFloat();
	m_w_Launch = conf.getValue("engine", "w_launch").toFloat();
	m_TorqueCurve.clear();
	CString rest = conf.getValue("engine", "torquecurve");
	while(m_TorqueStep > 0.0 && rest != "")
	{
		int comma = rest.inStr(',');
		m_TorqueCurve.push_back(factor * (comma < 0 ? rest : rest.mid(0, comma)).toFloat());
		rest = comma < 0 ? CString("") : rest.mid(comma + 1);
	}
}

void CCarEngine::update(float dt, float w1, float w2, float w3, float w4)
{
	float currentW = 0.5 * m_FrontTraction * (w1 + w2) + 0.5 * m_RearTraction * (w3 + w4);
	float factor = std::exp(-100.0 * dt);
	m_MainAxisW = factor * m_MainAxisW + (1.0 - factor) * currentW;

	float MEngine = getEngineM(m_MainAxisW * getGearRatio());

	//fprintf(stderr, "%.f\t%.f\n", m_MainAxisW * getGearRatio(), MEngine);

	MEngine *= m_Gas * m_PowerFactor;

	//The engine brakes without gas, but it doesn't stop the car
	float drive = m_MainAxisW * getGearRatio();
	if(m_EngineBrake > 0.0)
		MEngine -= (1.0 - m_Gas) * m_EngineBrake * m_Mmax * fminf(1.0, fmaxf(0.0, (drive - 80.0) / 150.0));

	m_MainAxisM = MEngine * getGearRatio();
}

float CCarEngine::getWheelM(unsigned int wheelnr)
{
	if(wheelnr == 0 || wheelnr == 1)
		return 0.5 * m_FrontTraction * m_MainAxisM;

	if(wheelnr == 2 || wheelnr == 3)
		return 0.5 * m_RearTraction * m_MainAxisM;

	return 0.0;
}

float CCarEngine::getGearRatio(int gear) const
{
	if(gear < 0) gear = m_Gear;
	if(gear >= int(m_GearRatios.size())) gear = m_GearRatios.size() - 1; //a wrong number from the network
	return gear < 0 ? 0.0 : m_DifferentialRatio * m_GearRatios[gear];
}

float CCarEngine::getEngineM(float wengine, int gear) const
{
	if(gear < 0) gear = m_Gear;
	if(m_w_Launch > 0.0 && gear <= 1 && wengine < m_w_Launch) return m_LaunchTorque; //also while rolling back

	if(!m_TorqueCurve.empty())
	{
		const float pos = fmaxf(0.0, wengine) / m_TorqueStep;
		const unsigned int i = (unsigned int)fminf(pos, 1e6), last = m_TorqueCurve.size() - 1;
		if(i >= last) return m_TorqueCurve[last] - fminf(0.1 * m_Mmax, 0.1 * m_Mmax * (pos - last));
		return m_TorqueCurve[i] + (pos - i) * (m_TorqueCurve[i + 1] - m_TorqueCurve[i]);
	}

	//Piecewise fit through several points

	float Mengine = 0.0;

	if(wengine < 0.0)
	{
		//negative RPMs
		//TODO: make something more realistic
		Mengine = m_M0;
	}
	else if(wengine < m_w_Mmax)
	{
		float wrel = (wengine - m_w_Mmax) / m_w_Mmax;
		Mengine = m_Mmax - (m_Mmax - m_M0) * wrel * wrel;
	}
	else if(wengine < m_w_Pmax)
	{
		float dw = m_w_Pmax - m_w_Mmax;
		float wrel = (wengine - m_w_Mmax) / dw;

		float A = (3 + dw / m_w_Pmax) * m_Pmax / m_w_Pmax - 3 * m_Mmax;
		float B = (2 + dw / m_w_Pmax) * m_Pmax / m_w_Pmax - 2 * m_Mmax;
		Mengine = m_Mmax + A * wrel * wrel - B * wrel * wrel * wrel;
	}
	else
	{
		float wrel = (wengine - m_w_Pmax) / (m_w_Zero - m_w_Pmax);
		Mengine = (m_Pmax / m_w_Pmax) * (1.0 - wrel * wrel);

		if(Mengine < -0.1 * m_Mmax) Mengine = -0.1 * m_Mmax;
	}

	return Mengine;
}
