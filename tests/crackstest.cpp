/***************************************************************************
                          crackstest.cpp  -  Cracks in the windscreen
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

#include <cmath>
#include <cstdio>

#include "cracks.h"

static int failures = 0;

static void check(bool ok, const char *what)
{
	printf("%s: %s\n", ok ? "ok" : "FAIL", what);
	if(!ok) failures++;
}

//Every line begins at the first point, or where another one ends or splits
static bool isConnected(const std::vector<CCracks::SLine> &lines, float x, float y)
{
	for(const CCracks::SLine &l : lines)
	{
		bool found = fabs(l.x0 - x) + fabs(l.y0 - y) < 1e-5;
		for(const CCracks::SLine &k : lines) found = found || fabs(l.x0 - k.x1) + fabs(l.y0 - k.y1) < 1e-5;
		if(!found) return false;
	}
	return true;
}

int main()
{
	bool connected = true, grows = true, smallFirst = true, everywhere = true, limited = true;
	for(unsigned int seed = 1; seed <= 200; seed++)
	{
		const float aspect = seed % 3 == 0 ? 0.6 : (seed % 3 == 1 ? 1.78 : 3.5), x = 0.3 * aspect, y = 0.62;
		CCracks cracks;
		cracks.create(seed, aspect, x, y);
		float last = -1.0;
		for(int damage = 0; damage <= 10; damage++)
		{
			const float length = cracks.getLength(0.1 * damage);
			const std::vector<CCracks::SLine> lines = cracks.getLines(length);
			if(length < last || (damage >= 2 && lines.empty())) grows = false;
			last = length;
			if(!isConnected(lines, x, y)) connected = false;
			if(damage == 10)
			{
				//All four corners of the window
				bool corners[4] = {false, false, false, false};
				for(const CCracks::SLine &l : lines) corners[(l.x1 > 0.5 * aspect ? 1 : 0) + (l.y1 > 0.5 ? 2 : 0)] = true;
				for(bool c : corners) everywhere = everywhere && c;
				if(lines.size() < 40 || lines.size() > 600) limited = false;
			}
			else
				for(const CCracks::SLine &l : lines)
					if(hypot(l.x1 - x, l.y1 - y) > 0.35) smallFirst = false;
		}
	}
	check(connected, "all cracks belong together");
	check(grows, "more damage makes them longer");
	check(smallFirst, "the driver can still see the road before the car is wrecked");
	check(everywhere, "they cover the whole windscreen of a wrecked car");
	check(limited, "their number");

	CCracks a, b, c;
	a.create(7, 1.78, 0.6, 0.6);
	b.create(7, 1.78, 0.6, 0.6);
	c.create(8, 1.78, 0.6, 0.6);
	const auto la = a.getLines(10.0), lb = b.getLines(10.0), lc = c.getLines(10.0);
	check(la.size() == lb.size() && la.back().x1 == lb.back().x1 && la.back().y1 == lb.back().y1, "the same seed gives the same cracks");
	check(la.size() != lc.size() || la.back().x1 != lc.back().x1, "another seed gives other ones");
	check(CCracks().getLines(1.0).empty(), "nothing without create()");

	return failures == 0 ? 0 : 1;
}
