/***************************************************************************
                          holidayscene.cpp  -  Decoration of the track on holidays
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

#include "SDL.h"

#include "drivingline.h"
#include "holiday.h"
#include "holidayscene.h"
#include "pi.h"
#include "sceneshader.h"
#include "usgl.h"
#include "world.h"

#define TREE_DISTANCE 420.0 //m along the road
#define MAX_TREES 12

void CHolidayScene::reset()
{
	m_Trees.clear();
	m_TreesFound = false;
	m_Rockets.clear();
}

/*
----------------------------------------
   TREES
----------------------------------------
*/

//With its own generator: the computer players use rand(), and the decoration must not change how they drive
static std::mt19937 generator{std::random_device{}()};

static float getRandom()
{
	return (generator() >> 8) / 16777216.0f;
}

//Two at the start, and some more along the road; only on grass, and not close to any road
void CHolidayScene::findTrees()
{
	m_TreesFound = true;
	const unsigned int numRoutes = theWorld->getTrack()->m_Routes.size();
	std::vector<CDrivingLine> lines(numRoutes);
	for(unsigned int i = 0; i < numRoutes; i++) lines[i].create(i);
	if(lines.empty() || lines[0].size() < 20) return;
	const CDrivingLine &line = lines[0];

	auto tryPlace = [&](unsigned int i, float side)
	{
		const CVector right = line.getDirection(i).crossProduct(CVector(0, 1, 0)).normal();
		const CVector p = line[i].pos + 13.0f * side * right;
		const CCollisionFace *face = theWorld->m_Detector.getGroundFace(p + CVector(0, 1, 0));
		if(face == nullptr || face->nor.y < 0.95 || face->isWater || face->material == nullptr || face->material->m_Surface != CMaterial::eGrass) return false;

		STree t;
		t.position = CVector(p.x, (face->d - face->nor.x * p.x - face->nor.z * p.z) / face->nor.y, p.z);
		if(fabsf(t.position.y - line[i].pos.y) > 1.5) return false;
		for(const CDrivingLine &other : lines)
			for(const SLinePoint &o : other)
			{
				CVector d = o.pos - t.position;
				d.y = 0.0;
				if(d.abs2() < 11.0 * 11.0) return false;
			}
		//Not in a tunnel, or below a bridge
		const float ceiling = theWorld->m_Detector.getLineDistance(t.position + CVector(0, 1, 0), CVector(0, 1, 0));
		if(ceiling >= 0.0 && ceiling < 20.0) return false;
		t.height = 5.2 + 1.6 * getRandom();
		t.angle = 6.28 * getRandom();
		m_Trees.push_back(t);
		return true;
	};

	float distance = 0.0, next = 45.0, side = 1.0;
	for(unsigned int i = 1; i < line.size() && m_Trees.size() < MAX_TREES; i++)
	{
		distance += (line[i].pos - line[i - 1].pos).abs();
		if(distance < next) continue;
		const bool atStart = m_Trees.empty();
		bool found = tryPlace(i, side);
		if(atStart) found = tryPlace(i, -side) || found;
		if(!found) continue; //try the next point
		next = distance + TREE_DISTANCE;
		side = -side;
	}
}

//Call this between glBegin and glEnd. Shaders only see the material of the first corner, so it starts a new part.
static void setColor(const CVector &c, float glow)
{
	glEnd();
	const float color[] = {c.x, c.y, c.z, 1.0}, emission[] = {glow, glow, glow, 1.0};
	glMaterialfv(GL_FRONT_AND_BACK, GL_AMBIENT_AND_DIFFUSE, color);
	glMaterialfv(GL_FRONT_AND_BACK, GL_EMISSION, emission);
	glBegin(GL_TRIANGLES);
}

static void triangle(const CVector &a, const CVector &b, const CVector &c)
{
	const CVector n = (b - a).crossProduct(c - a).normal();
	glNormal3f(n.x, n.y, n.z);
	for(const CVector &v : {a, b, c}) glVertex3f(v.x, v.y, v.z);
}

//A ball with 8 sides is enough for something so small
static void ball(const CVector &p, float r)
{
	const CVector x(r, 0, 0), y(0, r, 0), z(0, 0, r);
	for(float s : {1.0f, -1.0f})
	{
		triangle(p + s * y, p + z, p + x);
		triangle(p + s * y, p + x, p - z);
		triangle(p + s * y, p - z, p - x);
		triangle(p + s * y, p - x, p + z);
	}
}

void CHolidayScene::drawTrees(const CVector &center, float range)
{
	if(getHoliday() != eChristmas) return;
	if(!m_TreesFound) findTrees();
	if(m_Trees.empty()) return;

	glPushAttrib(GL_ENABLE_BIT | GL_LIGHTING_BIT | GL_CURRENT_BIT | GL_TEXTURE_BIT);
	glDisable(GL_CULL_FACE);
	glDisable(GL_TEXTURE_2D);
	glDisable(GL_COLOR_MATERIAL);
	const float black[] = {0.0, 0.0, 0.0, 1.0};
	glMaterialfv(GL_FRONT_AND_BACK, GL_SPECULAR, black);
	glColor3f(1, 1, 1);
	CSceneShader *shader = CSceneShader::getActive();
	if(shader != nullptr) shader->setTextured(false);

	const CVector bulbs[] = {CVector(1.0, 0.16, 0.12), CVector(1.0, 0.78, 0.20), CVector(0.25, 0.55, 1.0), CVector(0.95, 0.30, 0.85)};
	const unsigned int blink = SDL_GetTicks() / 700;
	for(const STree &t : m_Trees)
	{
		if((t.position - center).abs2() > range * range) continue;
		const float h = t.height;
		const int sides = 9;
		auto around = [&](float angle, float radius, float height)
		{ return t.position + CVector(radius * cosf(t.angle + angle), height, radius * sinf(t.angle + angle)); };

		glBegin(GL_TRIANGLES);
		setColor(CVector(0.30, 0.19, 0.10), 0.0);
		for(int i = 0; i < sides; i++)
		{
			const float a = 2.0 * M_PI * i / sides, b = 2.0 * M_PI * (i + 1) / sides, r = 0.035 * h;
			triangle(around(b, r, -0.2), around(a, r, -0.2), around(a, r, 0.2 * h));
			triangle(around(b, r, -0.2), around(a, r, 0.2 * h), around(b, r, 0.2 * h));
		}
		const float low[] = {0.12f, 0.36f, 0.60f}, high[] = {0.55f, 0.77f, 0.97f}, radius[] = {0.30f, 0.23f, 0.155f};
		for(int layer = 0; layer < 3; layer++)
		{
			setColor(CVector(0.07, 0.30 + 0.03 * layer, 0.12), 0.0);
			for(int i = 0; i < sides; i++)
			{
				const float a = 2.0 * M_PI * i / sides, b = 2.0 * M_PI * (i + 1) / sides;
				triangle(around(b, radius[layer] * h, low[layer] * h), around(a, radius[layer] * h, low[layer] * h), around(0, 0, high[layer] * h));
			}
		}
		for(int i = 0; i < 21; i++)
		{
			const int layer = i % 3;
			const float part = 0.12 + 0.55 * ((i * 7) % 10) / 10.0, r = (1.0 - part) * radius[layer] * h + 0.03;
			setColor(bulbs[i % 4], (blink + i) % 5 == 0 ? 0.15 : 1.0);
			ball(around(2.4 * i, r, (low[layer] + part * (high[layer] - low[layer])) * h), 0.10);
		}
		//The star
		setColor(CVector(1.0, 0.85, 0.25), 1.0);
		const CVector top = around(0, 0, 1.01 * h);
		for(int i = 0; i < 5; i++)
		{
			auto point = [&](int number)
			{
				const float a = M_PI * (0.5 + 0.2 * number), r = number % 2 == 0 ? 0.42 : 0.17;
				return top + CVector(r * cosf(a) * cosf(t.angle), r * sinf(a), r * cosf(a) * sinf(t.angle));
			};
			triangle(point(2 * i - 1), point(2 * i), point(2 * i + 1));
			triangle(top, point(2 * i - 1), point(2 * i + 1));
		}
		glEnd();
	}
	if(shader != nullptr) shader->setTextured(true);
	glPopAttrib();
}

/*
----------------------------------------
   FIREWORKS
----------------------------------------
*/

#define RISE_TIME 0.9 //s
#define SPARK_TIME 1.9

void CHolidayScene::updateFireworks(const CVector &camera, const CVector &direction, bool low)
{
	const float now = 0.001 * SDL_GetTicks();
	if(now > m_LastTime + 1.0) m_NextRocket = now; //it has not been used for some time
	m_LastTime = now;
	m_Rockets.erase(std::remove_if(m_Rockets.begin(), m_Rockets.end(), [now](const SRocket &r) { return now > r.start + RISE_TIME + SPARK_TIME; }), m_Rockets.end());
	if(now < m_NextRocket) return;
	//Many at first: after the finish, there are only some seconds
	m_NextRocket = now + (m_Rockets.size() < 3 ? 0.12 : 0.35 + 1.0 * getRandom());

	const CVector colors[] = {CVector(1.0, 0.35, 0.25), CVector(1.0, 0.80, 0.30), CVector(0.40, 1.0, 0.45), CVector(0.40, 0.65, 1.0), CVector(1.0, 0.45, 0.95), CVector(0.95, 0.95, 1.0)};
	SRocket r;
	const float angle = atan2f(direction.z, direction.x) + 1.3 * (getRandom() - 0.5), distance = 210.0 + 90.0 * getRandom();
	r.place = camera + CVector(distance * cosf(angle), low ? 14.0 + 26.0 * getRandom() : 16.0 + 62.0 * getRandom(), distance * sinf(angle));
	r.color = colors[generator() % 6];
	r.color2 = generator() % 3 == 0 ? colors[generator() % 6] : r.color;
	r.start = low && m_Rockets.size() < 3 ? now - 0.5 : now;
	r.size = 24.0 + 16.0 * getRandom();
	for(int i = 0; i < 70; i++)
	{
		//Everywhere on a ball
		const float y = 2.0 * getRandom() - 1.0, a = 2.0 * M_PI * getRandom(), s = sqrtf(1.0 - y * y);
		r.directions.push_back((0.82 + 0.18 * getRandom()) * CVector(s * cosf(a), y, s * sinf(a)));
	}
	m_Rockets.push_back(r);
}

void CHolidayScene::drawFireworks() const
{
	if(m_Rockets.empty()) return;

	glPushAttrib(GL_ENABLE_BIT | GL_CURRENT_BIT | GL_DEPTH_BUFFER_BIT | GL_COLOR_BUFFER_BIT | GL_LINE_BIT);
	glDisable(GL_LIGHTING);
	glDisable(GL_FOG);
	glEnable(GL_BLEND);
	glBlendFunc(GL_SRC_ALPHA, GL_ONE);
	glDepthMask(GL_FALSE);
	glLineWidth(2.0);
	glBindTexture(GL_TEXTURE_2D, 0); //no texture

	const float now = 0.001 * SDL_GetTicks();
	glBegin(GL_LINES);
	auto line = [](const CVector &from, const CVector &to, const CVector &c, float alpha)
	{
		glColor4f(c.x, c.y, c.z, 0.0);
		glVertex3f(from.x, from.y, from.z);
		glColor4f(c.x, c.y, c.z, alpha);
		glVertex3f(to.x, to.y, to.z);
	};
	for(const SRocket &r : m_Rockets)
	{
		const float age = now - r.start;
		if(age < RISE_TIME)
		{
			//Slower and slower
			const float left = 1.0 - age / RISE_TIME, height = 0.95 * (r.place.y > 0.0 ? r.place.y : 0.0) * left * left;
			line(r.place - CVector(0, height + 9.0 * left + 1.0, 0), r.place - CVector(0, height, 0), CVector(1.0, 0.8, 0.5), 0.7);
			continue;
		}
		const float t = (age - RISE_TIME) / SPARK_TIME;
		auto position = [&r](const CVector &direction, float part)
		{ return r.place + r.size * (1.0f - expf(-3.2f * part)) * direction - CVector(0, 13.0 * part * part, 0); };
		const float alpha = std::clamp(1.6f * (1.0f - t), 0.0f, 1.0f);
		for(unsigned int i = 0; i < r.directions.size(); i++)
		{
			const CVector &color = i % 2 == 0 ? r.color : r.color2;
			const bool sparkle = t > 0.55 && (i + SDL_GetTicks() / 60) % 3 == 0;
			line(position(r.directions[i], std::max(0.0f, t - 0.09f)), position(r.directions[i], t), sparkle ? CVector(1, 1, 1) : color, alpha);
		}
	}
	glEnd();
	glPopAttrib();
}
