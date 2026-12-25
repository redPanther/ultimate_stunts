/***************************************************************************
                          holidaytest.cpp  -  The days with decoration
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

#include <cstdio>

#include "holiday.h"
#include "lconfig.h"
#include "usmisc.h"

static int failures = 0;

static void check(bool ok, const char *what)
{
	fprintf(stderr, "%s %s\n", ok ? "ok  " : "FAIL", what);
	if(!ok) failures++;
}

static EHoliday withSetting(const CString &value)
{
	theMainConfig->setValue("user_interface", "holidays", value);
	return getHoliday();
}

int main(int argc, char *argv[])
{
	shared_main(argc, argv);

	check(getHolidayOf(11, 30) == eNoHoliday && getHolidayOf(12, 1) == eChristmas, "Christmas starts on December 1");
	check(getHolidayOf(12, 26) == eChristmas && getHolidayOf(12, 27) == eNoHoliday, "and ends on December 26");
	check(getHolidayOf(12, 30) == eNoHoliday && getHolidayOf(12, 31) == eNewYear, "New Year starts on December 31");
	check(getHolidayOf(1, 1) == eNewYear && getHolidayOf(1, 2) == eNoHoliday, "and ends on January 1");

	int days = 0;
	for(int month = 1; month <= 12; month++)
		for(int day = 1; day <= 31; day++)
			if(getHolidayOf(month, day) != eNoHoliday) days++;
	check(days == 28, "nothing on all other days");

	check(withSetting("off") == eNoHoliday, "switched off");
	check(withSetting("christmas") == eChristmas, "always Christmas");
	check(withSetting("newyear") == eNewYear, "always New Year");
	const EHoliday today = withSetting("on");
	check(withSetting("") == today && withSetting("nonsense") == today, "without a setting, it depends on the day");

	return failures == 0 ? 0 : 1;
}
