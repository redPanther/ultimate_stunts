/***************************************************************************
                          cracks.cpp  -  Cracks in the windscreen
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
#include <cmath>
#include <random>

#include "cracks.h"
#include "pi.h"
#include "retro.h"
#include "uidraw.h"

static const float MIN_DAMAGE = 0.08;
static const unsigned int MAX_LINES = 600;

void CCracks::create(unsigned int seed, float aspect, float x, float y)
{
	m_Lines.clear();
	m_Reach = 0.0;

	//Not the distributions of the standard library, because they are different on every system
	std::minstd_rand generator(seed + 1);
	auto random = [&generator](float min, float max)
	{ return min + (max - min) * float(generator() % 10000) / 10000.0f; };

	struct SEnd
	{
		float x, y, angle, distance;
		int depth; //how often it has split
		float slow; //not all grow at the same speed, or small ones would look like a star
	};
	std::vector<SEnd> ends;
	const int number = 9;
	const float turn = random(0.0, 2.0 * M_PI);
	for(int i = 0; i < number; i++)
		ends.push_back({x, y, turn + float(2.0 * M_PI) * (i + random(-0.3, 0.3)) / number, 0.0, 0, random(0.95, 2.4)});

	//The list grows in the loop
	for(unsigned int i = 0; i < ends.size() && m_Lines.size() < MAX_LINES; i++)
	{
		SEnd e = ends[i];
		//The first ones go to the border, the others end somewhere
		int parts = e.depth == 0 ? 100 : int(random(1.0, 5.0 - e.depth));
		while(parts-- > 0 && m_Lines.size() < MAX_LINES && e.x > 0.0 && e.x < aspect && e.y > 0.0 && e.y < 1.0)
		{
			const float length = random(0.07, 0.20);
			const SLine line = {e.x, e.y, e.x + length * cosf(e.angle), e.y + length * sinf(e.angle), e.distance, e.distance + e.slow * length};
			m_Lines.push_back(line);
			e.x = line.x1;
			e.y = line.y1;
			e.distance = line.end;
			m_Reach = std::max(m_Reach, line.end);
			if(e.depth < 3 && random(0.0, 1.0) < 0.75)
			{
				const float side = random(0.0, 1.0) < 0.5 ? -1.0 : 1.0;
				ends.push_back({e.x, e.y, e.angle + side * random(0.45, 0.95), e.distance, e.depth + 1, e.slow});
				e.angle -= side * random(0.0, 0.15);
			}
			else
				e.angle += random(-0.15, 0.15);
		}
	}
}

float CCracks::getLength(float damage) const
{
	if(damage >= 1.0) return m_Reach;
	if(damage < MIN_DAMAGE) return 0.0;
	return 0.05 + 0.27 * (damage - MIN_DAMAGE) / (1.0 - MIN_DAMAGE); //the driver still has to see the road
}

std::vector<CCracks::SLine> CCracks::getLines(float distance) const
{
	std::vector<SLine> ret;
	for(SLine l : m_Lines)
	{
		if(l.begin >= distance) continue;
		if(l.end > distance)
		{
			const float part = (distance - l.begin) / (l.end - l.begin);
			l.x1 = l.x0 + part * (l.x1 - l.x0);
			l.y1 = l.y0 + part * (l.y1 - l.y0);
			l.end = distance;
		}
		ret.push_back(l);
	}
	return ret;
}

void CCracks::draw(float height, float distance) const
{
	const bool retro = isRetroStyle();
	const float pixel = std::max(1.0f, height / 600.0f), retroWidth = retro ? getRetroPixelSize(int(height)) : 0.0;
	const std::vector<SLine> lines = getLines(distance);

	//The dark side of the glass makes them visible in front of the sky
	for(bool dark : {true, false})
	{
		const float offset = !dark ? 0.0f : (retro ? retroWidth : 1.2f * pixel);
		const SUIColor color = dark ? SUIColor(0.0, 0.0, 0.0, retro ? 1.0 : 0.55) : SUIColor(1.0, 1.0, 1.0, retro ? 1.0 : 0.9);
		for(const SLine &l : lines)
		{
			//Thinner to the outside
			auto halfWidth = [&](float d) { return retro ? 0.5f * retroWidth : pixel * std::max(0.5f, 1.3f - 0.9f * d); };
			const float dx = l.x1 - l.x0, dy = l.y1 - l.y0, length = sqrtf(dx * dx + dy * dy);
			if(length < 1e-5) continue;
			const float nx = -dy / length, ny = dx / length, w0 = halfWidth(l.begin), w1 = halfWidth(l.end);
			const float x0 = l.x0 * height + offset, y0 = l.y0 * height - offset, x1 = l.x1 * height + offset, y1 = l.y1 * height - offset;
			uiPolygon({x0 + w0 * nx, y0 + w0 * ny, x0 - w0 * nx, y0 - w0 * ny, x1 - w1 * nx, y1 - w1 * ny, x1 + w1 * nx, y1 + w1 * ny}, color);
		}
	}
}
