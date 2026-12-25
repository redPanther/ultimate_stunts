/***************************************************************************
                          holiday.cpp  -  Which holiday is it?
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



#include <ctime>

#include "holiday.h"
#include "lconfig.h"

EHoliday getHolidayOf(int month, int day)
{
	if(month == 12 && day <= 26) return eChristmas;
	if((month == 12 && day == 31) || (month == 1 && day == 1)) return eNewYear;
	return eNoHoliday;
}

EHoliday getHoliday()
{
	const CString setting = theMainConfig->getValue("user_interface", "holidays");
	if(setting == "off") return eNoHoliday;
	if(setting == "christmas") return eChristmas;
	if(setting == "newyear") return eNewYear;

	const time_t now = time(nullptr);
	const tm *date = localtime(&now);
	return date == nullptr ? eNoHoliday : getHolidayOf(date->tm_mon + 1, date->tm_mday);
}
