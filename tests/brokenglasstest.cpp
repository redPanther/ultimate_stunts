/***************************************************************************
                          brokenglasstest.cpp  -  The windscreen of a wrecked car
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

#include "brokenglass.h"

static int failures = 0;

static void check(bool ok, const char *what)
{
	printf("%s: %s\n", ok ? "ok" : "FAIL", what);
	if(!ok) failures++;
}

static float getArea(const std::vector<CBrokenGlass::SPoint> &p)
{
	float ret = 0.0;
	for(unsigned int i = 0; i < p.size(); i++)
	{
		const CBrokenGlass::SPoint &a = p[i], &b = p[(i + 1) % p.size()];
		ret += 0.5 * (a.x * b.y - b.x * a.y);
	}
	return ret;
}

static int countPieces(const CBrokenGlass &glass, float x, float y)
{
	int ret = 0;
	for(const CBrokenGlass::SPiece &p : glass.m_Pieces)
	{
		bool inside = false;
		for(unsigned int i = 0; i < p.corners.size(); i++)
		{
			const CBrokenGlass::SPoint &a = p.corners[i], &b = p.corners[(i + 1) % p.corners.size()];
			if((a.y > y) != (b.y > y) && x < a.x + (b.x - a.x) * (y - a.y) / (b.y - a.y)) inside = !inside;
		}
		if(inside) ret++;
	}
	return ret;
}

int main()
{
	bool turned = true, small = true, limited = true;
	int places = 0, covered = 0;
	for(unsigned int seed = 1; seed <= 200; seed++)
	{
		const float aspect = seed % 3 == 0 ? 0.6 : (seed % 3 == 1 ? 1.78 : 3.5);
		CBrokenGlass glass;
		glass.create(seed, aspect, 0.3 * aspect, 0.62);
		for(const CBrokenGlass::SPiece &p : glass.m_Pieces)
		{
			if(getArea(p.corners) <= 0.0) turned = false;
			if(hypotf(p.shift.x, p.shift.y) > 0.03) small = false;
		}
		if(glass.m_Pieces.size() < 60 || glass.m_Pieces.size() > 300 || glass.m_Cracks.size() > 1200) limited = false;
		for(int i = 0; i < 200; i++)
		{
			places++;
			if(countPieces(glass, aspect * (i % 20 + 0.5) / 20.0, (i / 20 + 0.5) / 10.0) == 1) covered++;
		}
	}
	check(turned, "no piece is folded");
	check(covered > 0.995 * places, "the pieces cover the whole windscreen, side by side");
	check(small, "the driver can still recognise what is behind it");
	check(limited, "their number");

	CBrokenGlass a, b, c;
	a.create(7, 1.78, 0.6, 0.6);
	b.create(7, 1.78, 0.6, 0.6);
	c.create(8, 1.78, 0.6, 0.6);
	const CBrokenGlass::SPoint pa = a.m_Cracks.back().to, pb = b.m_Cracks.back().to, pc = c.m_Cracks.back().to;
	check(a.m_Pieces.size() == b.m_Pieces.size() && pa.x == pb.x && pa.y == pb.y, "the same seed gives the same cracks");
	check(pa.x != pc.x || pa.y != pc.y, "another seed gives other ones");

	return failures == 0 ? 0 : 1;
}
