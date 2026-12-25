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

#include "apriljoke.h"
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

	check(getHolidayOf(2026, 11, 30) == eNoHoliday && getHolidayOf(2026, 12, 1) == eChristmas, "Christmas starts on December 1");
	check(getHolidayOf(2026, 12, 26) == eChristmas && getHolidayOf(2026, 12, 27) == eNoHoliday, "and ends on December 26");
	check(getHolidayOf(2026, 12, 30) == eNoHoliday && getHolidayOf(2026, 12, 31) == eNewYear, "New Year starts on December 31");
	check(getHolidayOf(2026, 1, 1) == eNewYear && getHolidayOf(2026, 1, 2) == eNoHoliday, "and ends on January 1");

	//Known dates of Easter Sunday; in March or April
	const int easter[][3] = {{1961, 4, 2}, {2000, 4, 23}, {2008, 3, 23}, {2018, 4, 1}, {2024, 3, 31}, {2026, 4, 5}, {2027, 3, 28}, {2029, 4, 1}, {2038, 4, 25}, {2049, 4, 18}, {2076, 4, 19}, {2100, 3, 28}};
	bool ok = true;
	for(const auto &e : easter) ok = ok && getEasterInMarch(e[0]) == (e[1] == 3 ? e[2] : e[2] + 31);
	check(ok, "the date of Easter");
	check(getHolidayOf(2026, 4, 2) == eNoHoliday && getHolidayOf(2026, 4, 3) == eEaster && getHolidayOf(2026, 4, 6) == eEaster && getHolidayOf(2026, 4, 7) == eNoHoliday, "from Good Friday to Easter Monday");
	check(getHolidayOf(2024, 3, 29) == eEaster && getHolidayOf(2024, 4, 1) == eEaster && getHolidayOf(2024, 4, 2) == eNoHoliday, "also from March to April");
	check(getHolidayOf(2026, 4, 1) == eAprilFool && getHolidayOf(2026, 3, 31) == eNoHoliday, "April 1");
	check(getHolidayOf(2026, 10, 24) == eNoHoliday && getHolidayOf(2026, 10, 25) == eHalloween && getHolidayOf(2026, 10, 31) == eHalloween && getHolidayOf(2026, 11, 1) == eNoHoliday, "a week of Halloween");

	int days = 0;
	for(int month = 1; month <= 12; month++)
		for(int day = 1; day <= 31; day++)
			if(getHolidayOf(2026, month, day) != eNoHoliday) days++;
	check(days == 28 + 4 + 1 + 7, "nothing on all other days");

	check(withSetting("off") == eNoHoliday, "switched off");
	check(withSetting("christmas") == eChristmas, "always Christmas");
	check(withSetting("newyear") == eNewYear, "always New Year");
	check(withSetting("easter") == eEaster && !isAprilFoolsDay(), "always Easter");
	check(withSetting("halloween") == eHalloween && !isAprilFoolsDay(), "always Halloween");
	check(withSetting("april") == eAprilFool && isAprilFoolsDay(), "always April 1");
	const EHoliday today = withSetting("on");
	check(withSetting("") == today && withSetting("nonsense") == today, "without a setting, it depends on the day");

	//Gas and brake are only swapped behind the border, and it always comes earlier
	CAprilJoke joke;
	joke.start(false);
	bool nothing = true;
	for(float t = 0.0; t < 200.0; t += 0.02)
	{
		joke.update(t);
		if(joke.isSwapped() || joke.getBorder() > 0.0 || joke.hasEnded()) nothing = false;
	}
	check(nothing, "no joke on other days");
	joke.start(true);
	int number = 0, ends = 0;
	float swapped = 0.0, visible = 0.0;
	bool good = true;
	for(float t = -3.0; t < 300.0; t += 0.02)
	{
		const bool before = joke.isSwapped();
		joke.update(t);
		visible = joke.getBorder() >= 1.0 ? visible + 0.02 : 0.0;
		if(joke.isSwapped() && !before)
		{
			number++;
			if(t < 10.0 || visible < 0.7) good = false; //a warning
		}
		if(joke.isSwapped() && joke.getBorder() < 1.0) good = false;
		if(joke.isSwapped()) swapped += 0.02;
		if(joke.hasEnded()) ends++;
	}
	check(good && number >= 6 && number <= 12 && ends >= number - 1 && ends <= number, "the joke comes with a warning");
	check(swapped < 1.05 * number * CAprilJoke::LENGTH, "and it doesn't take long");
	return failures == 0 ? 0 : 1;
}
