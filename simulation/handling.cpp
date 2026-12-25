/***************************************************************************
                          handling.cpp  -  How the cars drive: from arcade to simulation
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

#include "handling.h"
#include "lconfig.h"

SHandling::SHandling(const CString &n)
{
	name = n;
	classic = n == "classic";

	//sport
	roundness = 0.85;
	slideGrip = 0.80;
	peakAngle = 0.085;
	peakSlip = 0.12;
	steerLock = 2.2;
	steerSpeed = 3.0;
	counterSteer = 0.55;
	maxDrift = 0.70;
	yawDamping = 2.0;
	abs = tractionControl = true;
	engineBrake = 0.10;
	m_Dirt = 0.78;
	m_Ice = 0.52;
	m_Grass = 0.72;

	if(n == "arcade")
	{
		roundness = 0.5;
		slideGrip = 0.88;
		peakAngle = 0.07;
		steerSpeed = 4.0;
		counterSteer = 0.75;
		maxDrift = 0.60;
		yawDamping = 3.5;
		engineBrake = 0.05;
		m_Dirt = 0.85;
		m_Ice = 0.60;
		m_Grass = 0.80;
	}
	else if(n == "simulation")
	{
		roundness = 1.0;
		slideGrip = 0.72;
		peakAngle = 0.10;
		steerSpeed = 2.5;
		counterSteer = 0.0;
		maxDrift = 0.0;
		yawDamping = 0.0;
		abs = tractionControl = false;
		engineBrake = 0.15;
	}
}

SHandling SHandling::fromConfig()
{
	CString value = theMainConfig->getValue("simulation", "handling");
	if(value != "classic" && value != "arcade" && value != "simulation") value = "sport";
	SHandling ret(value);
	ret.powerGear = theMainConfig->getValue("simulation", "power_gear") == "true";
	return ret;
}

float SHandling::getSurfaceGrip(CMaterial::eSurface surface) const
{
	switch(surface)
	{
		case CMaterial::eDirt: return m_Dirt;
		case CMaterial::eIce: return m_Ice;
		case CMaterial::eGrass: return m_Grass;
		default: return 1.0;
	}
}

float SHandling::getSurfaceSlip(CMaterial::eSurface surface) const
{
	//On loose ground, a tire has to dig in: the car starts to slide more gently
	switch(surface)
	{
		case CMaterial::eDirt: return 2.0;
		case CMaterial::eGrass: return 1.7;
		case CMaterial::eIce: return 1.3;
		default: return 1.0;
	}
}

float SHandling::getSurfaceDrag(CMaterial::eSurface surface) const
{
	return surface == CMaterial::eGrass ? 0.55 : (surface == CMaterial::eDirt ? 0.8 : 1.0);
}
