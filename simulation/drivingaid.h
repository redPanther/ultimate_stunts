/***************************************************************************
                          drivingaid.h  -  Help in corners for human players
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

#ifndef DRIVINGAID_H
#define DRIVINGAID_H

#include "car.h"
#include "carinput.h"
#include "cstring.h"
#include "routefinder.h"

/*
Setting simulation:corner_help:
	off:    the player does everything
	brakes: the car brakes when it is too fast for the next corner
	full:   it also steers a bit, and brakes earlier
	auto:   "full" if the difficulty is easy or off, otherwise "off"
*/
class CDrivingAid
{
public:
	enum eMode
	{
		eOff,
		eBrakes,
		eFull
	};

	explicit CDrivingAid(eMode mode) : m_Mode(mode) {}
	static eMode fromConfig();

	//Changes the input of the player where it's necessary
	void apply(const CCar &car, CCarInput &input);

	float getSteer() const { return m_Steer; } //where the help wants to steer to
	float getSpeed() const { return m_Routes.isCreated() ? m_Routes.getRoute().line[m_Routes.getRoute().pos].speed : 0.0; } //the highest one here
	unsigned int getRoute() const { return m_Routes.getNumber(); }

protected:
	eMode m_Mode;
	CRouteFinder m_Routes;

	//Of the help with steering; they change slowly, so that the steering wheel doesn't tremble
	float m_Steer = 0.0, m_Strength = 0.0, m_Corner = 0.0;

	float m_Resistance = 0.0; //1.0 = the player keeps steering against the help, so it gives up

	void steer(const CCar &car, CCarInput &input, bool active);
};

#endif
