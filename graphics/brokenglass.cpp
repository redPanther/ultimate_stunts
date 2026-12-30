/***************************************************************************
                          brokenglass.cpp  -  The windscreen of a wrecked car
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

#include "brokenglass.h"
#include "pi.h"
#include "retro.h"
#include "uidraw.h"

CBrokenGlass::~CBrokenGlass()
{
	if(m_Behind != 0) glDeleteTextures(1, &m_Behind);
}

void CBrokenGlass::create(unsigned int seed, float aspect, float x, float y)
{
	m_Pieces.clear();
	m_Cracks.clear();

	//Not the distributions of the standard library, because they are different on every system
	std::minstd_rand generator(seed + 1);
	auto random = [&generator](float min, float max)
	{ return min + (max - min) * float(generator() % 10000) / 10000.0f; };

	//The cracks from the middle to the border, and how far away from the middle others connect them
	const int rays = 21;
	std::vector<float> radius = {0.0};
	const float farthest = hypotf(std::max(x, aspect - x), std::max(y, 1.0f - y));
	for(float r = 0.022; radius.back() < 1.5f * farthest; r *= 1.55) radius.push_back(r);
	const int rings = radius.size() - 1;

	//The points where they meet. There is one more ray, which is the first one again
	std::vector<std::vector<SPoint>> points(rays + 1);
	const float turn = random(0.0, 2.0 * M_PI), step = 2.0 * M_PI / rays;
	for(int i = 0; i < rays; i++)
	{
		const float start = turn + step * (i + random(-0.22, 0.22));
		float angle = start;
		for(int k = 0; k <= rings; k++)
		{
			const float r = radius[k] * random(0.82, 1.18);
			points[i].push_back({x + r * cosf(angle), y + r * sinf(angle)});
			angle = std::clamp(angle + random(-0.07, 0.07), start - 0.12f * step, start + 0.12f * step);
		}
	}
	points[rays] = points[0];

	//Cracks aren't quite straight: every one has a bend, which both pieces beside it share
	auto bend = [&](const SPoint &a, const SPoint &b)
	{
		const float part = random(0.35, 0.65), side = random(-0.04, 0.04);
		return SPoint{a.x + part * (b.x - a.x) - side * (b.y - a.y), a.y + part * (b.y - a.y) + side * (b.x - a.x)};
	};
	std::vector<std::vector<SPoint>> along(rays + 1), across(rays);
	for(int i = 0; i < rays; i++)
		for(int k = 0; k <= rings; k++)
		{
			along[i].push_back(k < rings ? bend(points[i][k], points[i][k + 1]) : points[i][k]);
			across[i].push_back(SPoint()); //needs the next ray
		}
	along[rays] = along[0];
	for(int i = 0; i < rays; i++)
		for(int k = 1; k <= rings; k++) across[i][k] = bend(points[i][k], points[i + 1][k]);

	auto isVisible = [aspect](const std::vector<SPoint> &p)
	{
		float x0 = p[0].x, x1 = x0, y0 = p[0].y, y1 = y0;
		for(const SPoint &q : p)
		{
			x0 = std::min(x0, q.x);
			x1 = std::max(x1, q.x);
			y0 = std::min(y0, q.y);
			y1 = std::max(y1, q.y);
		}
		return x1 > 0.0 && x0 < aspect && y1 > 0.0 && y0 < 1.0;
	};
	auto addCrack = [&](const SPoint &a, const SPoint &b, const SPoint &c, float strength)
	{
		if(isVisible({a, b, c}))
		{
			m_Cracks.push_back({a, b, strength});
			m_Cracks.push_back({b, c, strength * random(0.7, 1.0)});
		}
	};

	for(int i = 0; i < rays; i++)
	{
		SPiece piece = SPiece();
		for(int k = 0; k < rings; k++)
		{
			//Without a crack to the one before, it is the same piece of glass
			const bool isNew = k < 2 || random(0.0, 1.0) < 0.68;
			if(isNew)
			{
				const float a = random(0.0, 2.0 * M_PI), size = random(0.004, 0.022);
				piece.shift = {size * cosf(a), size * sinf(a)};
				piece.light = random(-1.0, 1.0);
				if(k > 0) addCrack(points[i][k], across[i][k], points[i + 1][k], random(0.35, 0.9));
			}
			piece.corners = {points[i][k], along[i][k], points[i][k + 1], across[i][k + 1], points[i + 1][k + 1], along[i + 1][k]};
			if(k > 0) piece.corners.push_back(points[i + 1][k]);
			if(k > 0) piece.corners.push_back(across[i][k]);
			if(isVisible(piece.corners)) m_Pieces.push_back(piece);
			addCrack(points[i][k], along[i][k], points[i][k + 1], random(0.6, 1.0));
		}
	}
}

void CBrokenGlass::draw(float width, float height)
{
	const bool retro = isRetroStyle();

	//What is behind it
	GLint viewport[4];
	glGetIntegerv(GL_VIEWPORT, viewport);
	if(m_Behind == 0) glGenTextures(1, &m_Behind);
	glBindTexture(GL_TEXTURE_2D, m_Behind);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, retro ? GL_NEAREST : GL_LINEAR);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, retro ? GL_NEAREST : GL_LINEAR);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
	glCopyTexImage2D(GL_TEXTURE_2D, 0, GL_RGB8, viewport[0], viewport[1], viewport[2], viewport[3], 0);

	const float pixel = retro ? getRetroPixelSize(int(height)) : std::max(1.0f, height / 700.0f);
	for(const SPiece &p : m_Pieces)
	{
		SPoint middle = {0.0, 0.0};
		for(const SPoint &c : p.corners)
		{
			middle.x += c.x / p.corners.size();
			middle.y += c.y / p.corners.size();
		}
		auto vertex = [&](const SPoint &c)
		{
			glTexCoord2f((c.x + p.shift.x) * height / width, c.y + p.shift.y);
			glVertex2f(c.x * height, c.y * height);
		};
		const float dark = 0.93f + 0.07f * p.light;
		glColor4f(dark, dark, dark, 1.0);
		glBegin(GL_TRIANGLE_FAN);
		vertex(middle);
		for(unsigned int i = 0; i <= p.corners.size(); i++) vertex(p.corners[i % p.corners.size()]);
		glEnd();
	}

	//Light on the glass: brighter at one side of a piece
	glBindTexture(GL_TEXTURE_2D, 0);
	if(!retro)
		for(const SPiece &p : m_Pieces)
		{
			glBegin(GL_POLYGON);
			for(unsigned int i = 0; i < p.corners.size(); i++)
			{
				glColor4f(0.93, 0.97, 1.0, std::max(0.0f, 0.10f + 0.12f * p.light) * (i < p.corners.size() / 2 ? 1.0f : 0.25f));
				glVertex2f(p.corners[i].x * height, p.corners[i].y * height);
			}
			glEnd();
		}

	auto line = [&](const SCrack &c, float halfWidth, float offset, const SUIColor &color)
	{
		const float dx = c.to.x - c.from.x, dy = c.to.y - c.from.y, length = hypotf(dx, dy);
		if(length < 1e-5) return;
		const float nx = -halfWidth * dy / length, ny = halfWidth * dx / length;
		const float x0 = c.from.x * height + offset, y0 = c.from.y * height - offset, x1 = c.to.x * height + offset, y1 = c.to.y * height - offset;
		uiPolygon({x0 + nx, y0 + ny, x0 - nx, y0 - ny, x1 - nx, y1 - ny, x1 + nx, y1 + ny}, color);
	};
	if(retro)
	{
		for(const SCrack &c : m_Cracks) line(c, 0.5f * pixel, 0.0, SUIColor(1.0, 1.0, 1.0));
		return;
	}
	//The edges of the glass are wide and dim, with a dark and a bright side
	for(const SCrack &c : m_Cracks) line(c, 2.2f * pixel * c.strength, 0.0, SUIColor(0.85, 0.93, 0.95, 0.20f * c.strength));
	for(const SCrack &c : m_Cracks) line(c, 0.7f * pixel, 0.9f * pixel, SUIColor(0.05, 0.08, 0.09, 0.45f * c.strength));
	for(const SCrack &c : m_Cracks) line(c, 0.55f * pixel * c.strength, 0.0, SUIColor(0.95, 0.99, 1.0, 0.85f * c.strength));
}
