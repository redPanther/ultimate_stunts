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

//The method of Gauss, with the rules of the Gregorian calendar
int getEasterInMarch(int year)
{
	const int a = year % 19, b = year / 100, c = year % 100;
	const int d = (19 * a + b - b / 4 - (b - (b + 8) / 25 + 1) / 3 + 15) % 30;
	const int e = (32 + 2 * (b % 4) + 2 * (c / 4) - d - c % 4) % 7;
	const int f = d + e - 7 * ((a + 11 * d + 22 * e) / 451) + 114;
	return f / 31 == 3 ? f % 31 + 1 : f % 31 + 32;
}

EHoliday getHolidayOf(int year, int month, int day)
{
	if(month == 12 && day <= 26) return eChristmas;
	if((month == 12 && day == 31) || (month == 1 && day == 1)) return eNewYear;
	if(month == 10 && day >= 25) return eHalloween;
	if(month == 3 || month == 4)
	{
		//From Good Friday to Easter Monday
		const int fromSunday = (month == 3 ? day : day + 31) - getEasterInMarch(year);
		if(fromSunday >= -2 && fromSunday <= 1) return eEaster;
	}
	if(month == 4 && day == 1) return eAprilFool;
	return eNoHoliday;
}

static tm getDate()
{
	const time_t now = time(nullptr);
	const tm *date = localtime(&now);
	return date == nullptr ? tm() : *date; //then it is January 0
}

EHoliday getHoliday()
{
	const CString setting = theMainConfig->getValue("user_interface", "holidays");
	if(setting == "off") return eNoHoliday;
	if(setting == "christmas") return eChristmas;
	if(setting == "newyear") return eNewYear;
	if(setting == "easter") return eEaster;
	if(setting == "halloween") return eHalloween;
	if(setting == "april") return eAprilFool;

	const tm date = getDate();
	return getHolidayOf(date.tm_year + 1900, date.tm_mon + 1, date.tm_mday);
}

bool isAprilFoolsDay()
{
	const EHoliday holiday = getHoliday();
	if(holiday == eAprilFool) return true;
	const tm date = getDate();
	const CString setting = theMainConfig->getValue("user_interface", "holidays");
	return holiday == eEaster && setting != "easter" && date.tm_mon == 3 && date.tm_mday == 1;
}
