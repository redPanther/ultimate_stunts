/***************************************************************************
                          trackmap.cpp  -  A small map with the cars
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

#include <algorithm>

#include "movingobject.h"
#include "trackmap.h"
#include "uidraw.h"
#include "usgl.h"
#include "world.h"

struct SMapArea
{
	float minX = 1e6, maxX = -1e6, minZ = 1e6, maxZ = -1e6; //tiles

	SMapArea()
	{
		for(const CTrack::CRoute &route : theWorld->getTrack()->m_Routes)
			for(const CTrack::CCheckpoint &c : route)
			{
				minX = std::min(minX, float(c.x));
				maxX = std::max(maxX, float(c.x));
				minZ = std::min(minZ, float(c.z));
				maxZ = std::max(maxZ, float(c.z));
			}
	}

	bool isEmpty() const { return maxX < minX; }
	float getScale(float w, float h) const { return std::min(w / (maxX - minX + 0.1f), h / (maxZ - minZ + 0.1f)); }
};

static void drawContents(const SMapArea &map, float middleX, float middleY, float scale, const CMovingObject *own)
{
	const float u = uiUnit();
	auto toX = [&](float x)
	{ return middleX + scale * (x - 0.5f * (map.minX + map.maxX)); };
	auto toY = [&](float z)
	{ return middleY - scale * (z - 0.5f * (map.minZ + map.maxZ)); };

	//A light road with a dark edge
	const std::vector<CTrack::CRoute> &routes = theWorld->getTrack()->m_Routes;
	glBindTexture(GL_TEXTURE_2D, 0);
	for(int pass = 0; pass < 2; pass++)
	{
		glLineWidth((pass == 0 ? 5.0f : 2.6f) * std::max(0.6f, u));
		if(pass == 0) glColor4f(0.0, 0.0, 0.0, 0.9);
		else glColor4f(1.0, 1.0, 1.0, 1.0);
		for(const CTrack::CRoute &route : routes)
		{
			glBegin(GL_LINE_STRIP);
			for(const CTrack::CCheckpoint &c : route) glVertex2f(toX(c.x), toY(c.z));
			glEnd();
		}
	}
	glLineWidth(1.0);

	//The start: a bar across the road
	if(!routes.empty() && routes[0].size() > 1)
	{
		const CTrack::CCheckpoint &a = routes[0][0], &b = routes[0][1];
		bool vertical = a.x == b.x;
		float l = 11.0 * u, t = 3.0 * u, w = vertical ? l : t, h = vertical ? t : l;
		uiRoundRect(toX(a.x) - 0.5 * w, toY(a.z) - 0.5 * h, w, h, 0.0, SUIColor(1.0, 0.82, 0.15));
	}

	//The own car last, on top of the others
	for(int pass = 0; pass < 3; pass++)
		for(unsigned int i = 0; i < theWorld->getNumObjects(CDataObject::eMovingObject); i++)
		{
			const CMovingObject *mo = theWorld->getMovingObject(i);
			if((mo == own ? 2 : (mo->m_Ghost ? 0 : 1)) != pass) continue;
			const float x = toX(mo->m_Position.x / TILESIZE), y = toY(mo->m_Position.z / TILESIZE);
			const SUIColor colors[] = {SUIColor(0.62, 0.90, 1.0, 0.75), SUIColor(0.20, 0.55, 1.0), SUIColor(1.0, 0.16, 0.10)};
			const float s = (pass == 2 ? 9.0 : 7.0) * u, edge = 1.6 * u;
			uiRoundRect(x - 0.5 * s - edge, y - 0.5 * s - edge, s + 2.0 * edge, s + 2.0 * edge, s,
				pass == 0 ? SUIColor(0.0, 0.0, 0.0, 0.6) : SUIColor(1.0, 1.0, 1.0));
			uiRoundRect(x - 0.5 * s, y - 0.5 * s, s, s, s, colors[pass]);
		}
}

void drawTrackMap(float right, float top, float w, float h, const CMovingObject *own)
{
	const SMapArea map;
	if(map.isEmpty()) return;
	const float u = uiUnit(), margin = 11.0 * u;
	const float scale = map.getScale(w - 2.0 * margin, h - 2.0 * margin);
	w = std::max(0.4f * w, scale * (map.maxX - map.minX) + 2.0f * margin);
	h = std::max(0.3f * h, scale * (map.maxZ - map.minZ) + 2.0f * margin);

	const float x = right - w, y = top - h;
	uiRoundRect(x - 1.5 * u, y - 1.5 * u, w + 3.0 * u, h + 3.0 * u, 9.5 * u, SUIColor(0.75, 0.78, 0.82, 0.55));
	uiRoundRect(x, y, w, h, 8.0 * u, SUIColor(0.06, 0.13, 0.10, 0.80));
	drawContents(map, x + 0.5 * w, y + 0.5 * h, scale, own);
}

void drawTrackMapInside(float x, float y, float w, float h, const CMovingObject *own)
{
	const SMapArea map;
	if(map.isEmpty()) return;
	const float u = uiUnit();
	uiRoundRect(x, y, w, h, 6.0 * u, SUIColor(0.10, 0.24, 0.16, 0.95));
	drawContents(map, x + 0.5 * w, y + 0.5 * h, map.getScale(w - 18.0 * u, h - 18.0 * u), own);
}
