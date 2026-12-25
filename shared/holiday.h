/***************************************************************************
                          holiday.h  -  Which holiday is it?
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



#ifndef HOLIDAY_H
#define HOLIDAY_H

/*
Some decoration on holidays. It never changes how the cars drive, or the results.
*/
enum EHoliday
{
	eNoHoliday,
	eChristmas,
	eNewYear,
	eEaster,
	eHalloween,
	eAprilFool
};

EHoliday getHolidayOf(int year, int month, int day);

//Easter Sunday; March 32 is April 1
int getEasterInMarch(int year);

//From the settings and the clock of the computer
EHoliday getHoliday();

//April 1 can also be in the Easter holidays
bool isAprilFoolsDay();

#endif
