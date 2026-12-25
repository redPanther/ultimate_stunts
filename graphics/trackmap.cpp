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

#include <algorithm>
#include <cmath>
#include <vector>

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

struct SPoint
{
	float x, y;
};

//The routes only have one point for every tile. Without the corners between them, it looks like a road.
static std::vector<SPoint> smooth(std::vector<SPoint> points)
{
	for(int pass = 0; pass < 2 && points.size() > 2; pass++)
	{
		std::vector<SPoint> next = {points.front()};
		for(size_t i = 0; i + 1 < points.size(); i++)
		{
			const SPoint &a = points[i], &b = points[i + 1];
			next.push_back({0.75f * a.x + 0.25f * b.x, 0.75f * a.y + 0.25f * b.y});
			next.push_back({0.25f * a.x + 0.75f * b.x, 0.25f * a.y + 0.75f * b.y});
		}
		next.push_back(points.back());
		points = next;
	}
	return points;
}

//Not with glLineWidth, because the widest lines are too thin for large screens
static void drawRoad(const std::vector<SPoint> &points, float width, const SUIColor &color)
{
	glColor4f(color.r, color.g, color.b, color.a);
	glBegin(GL_QUAD_STRIP);
	for(size_t i = 0; i < points.size(); i++)
	{
		const SPoint &a = points[i > 0 ? i - 1 : 0], &b = points[std::min(i + 1, points.size() - 1)];
		const float dx = b.x - a.x, dy = b.y - a.y, length = std::max(0.001f, sqrtf(dx * dx + dy * dy));
		const float nx = -0.5 * width * dy / length, ny = 0.5 * width * dx / length;
		glVertex2f(points[i].x + nx, points[i].y + ny);
		glVertex2f(points[i].x - nx, points[i].y - ny);
	}
	glEnd();
}

static void drawContents(const SMapArea &map, float middleX, float middleY, float scale, const CMovingObject *own)
{
	const float u = uiUnit();
	auto toX = [&](float x)
	{ return middleX + scale * (x - 0.5f * (map.minX + map.maxX)); };
	auto toY = [&](float z)
	{ return middleY - scale * (z - 0.5f * (map.minZ + map.maxZ)); };

	//A light road with a dark edge; the side routes are thinner. On large tracks, the roads are close together.
	const std::vector<CTrack::CRoute> &routes = theWorld->getTrack()->m_Routes;
	const float width = std::clamp(0.45f * scale, 2.4f * u, 4.6f * u);
	std::vector<std::vector<SPoint>> roads;
	for(const CTrack::CRoute &route : routes)
	{
		std::vector<SPoint> points;
		for(const CTrack::CCheckpoint &c : route) points.push_back({toX(c.x), toY(c.z)});
		roads.push_back(smooth(points));
	}
	glBindTexture(GL_TEXTURE_2D, 0);
	for(int pass = 0; pass < 2; pass++)
		for(size_t i = roads.size(); i > 0; i--)
		{
			const float w = i == 1 ? width : 0.65f * width;
			if(pass == 0) drawRoad(roads[i - 1], w + 2.4 * u, SUIColor(0.0, 0.05, 0.06, 1.0));
			else drawRoad(roads[i - 1], w, i == 1 ? SUIColor(1.0, 1.0, 1.0) : SUIColor(0.78, 0.82, 0.84));
		}

	//The start: a bar across the road
	if(!routes.empty() && routes[0].size() > 1)
	{
		const CTrack::CCheckpoint &a = routes[0][0], &b = routes[0][1];
		bool vertical = a.x == b.x;
		float l = 13.0 * u, t = 3.6 * u, w = vertical ? l : t, h = vertical ? t : l;
		uiRoundRect(toX(a.x) - 0.5 * w, toY(a.z) - 0.5 * h, w, h, 0.0, SUIColor(1.0, 0.82, 0.15));
	}

	//The own car last, on top of the others
	for(int pass = 0; pass < 3; pass++)
		for(unsigned int i = 0; i < theWorld->getNumObjects(CDataObject::eMovingObject); i++)
		{
			const CMovingObject *mo = theWorld->getMovingObject(i);
			if((mo == own ? 2 : (mo->m_Ghost ? 0 : 1)) != pass) continue;
			const float x = toX(mo->m_Position.x / TILESIZE), y = toY(mo->m_Position.z / TILESIZE);
			if(pass == 2)
			{
				//An arrow, so that the direction is clear too
				const CVector nose = mo->m_OrientationMatrix * CVector(0, 0, -1);
				const float length = std::max(0.01f, sqrtf(nose.x * nose.x + nose.z * nose.z)), fx = nose.x / length, fy = -nose.z / length;
				for(int part = 0; part < 2; part++)
				{
					const float s = (part == 0 ? 10.5 : 7.5) * u;
					uiPolygon({x + 1.15f * s * fx, y + 1.15f * s * fy, x - 0.75f * s * fx - 0.8f * s * fy, y - 0.75f * s * fy + 0.8f * s * fx,
							  x - 0.35f * s * fx, y - 0.35f * s * fy, x - 0.75f * s * fx + 0.8f * s * fy, y - 0.75f * s * fy - 0.8f * s * fx},
						part == 0 ? SUIColor(1.0, 1.0, 1.0) : SUIColor(0.95, 0.10, 0.06));
				}
				continue;
			}
			const SUIColor colors[] = {SUIColor(0.62, 0.90, 1.0, 0.75), SUIColor(0.20, 0.55, 1.0)};
			const float s = 7.5 * u, edge = 1.6 * u;
			uiRoundRect(x - 0.5 * s - edge, y - 0.5 * s - edge, s + 2.0 * edge, s + 2.0 * edge, s,
				pass == 0 ? SUIColor(0.0, 0.0, 0.0, 0.6) : SUIColor(1.0, 1.0, 1.0));
			uiRoundRect(x - 0.5 * s, y - 0.5 * s, s, s, s, colors[pass]);
		}
}

void drawTrackMap(float x, bool fromRight, float top, float w, float h, const CMovingObject *own)
{
	const SMapArea map;
	if(map.isEmpty()) return;
	const float u = uiUnit(), margin = 14.0 * u;
	const float scale = map.getScale(w - 2.0 * margin, h - 2.0 * margin);
	w = std::max(0.4f * w, scale * (map.maxX - map.minX) + 2.0f * margin);
	h = std::max(0.3f * h, scale * (map.maxZ - map.minZ) + 2.0f * margin);

	if(fromRight) x -= w;
	const float y = top - h;
	uiRoundRect(x - 1.5 * u, y - 1.5 * u, w + 3.0 * u, h + 3.0 * u, 9.5 * u, SUIColor(0.85, 0.90, 0.92, 0.85));
	uiRoundRect(x, y, w, h, 8.0 * u, SUIColor(0.04, 0.33, 0.36, 0.92));
	drawContents(map, x + 0.5 * w, y + 0.5 * h, scale, own);
}

void drawTrackMapInside(float x, float y, float w, float h, const CMovingObject *own)
{
	const SMapArea map;
	if(map.isEmpty()) return;
	const float u = uiUnit();
	uiRoundRect(x, y, w, h, 6.0 * u, SUIColor(0.04, 0.33, 0.36, 0.95));
	drawContents(map, x + 0.5 * w, y + 0.5 * h, map.getScale(w - 18.0 * u, h - 18.0 * u), own);
}
