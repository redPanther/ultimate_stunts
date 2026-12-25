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
	eNewYear
};

EHoliday getHolidayOf(int month, int day);

//From the settings and the clock of the computer
EHoliday getHoliday();

#endif
