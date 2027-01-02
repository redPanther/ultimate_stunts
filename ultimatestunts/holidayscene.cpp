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
#include <functional>
#include <random>

#include "SDL.h"

#include "car.h"
#include "chatsystem.h"
#include "drivingline.h"
#include "holiday.h"
#include "holidayscene.h"
#include "pi.h"
#include "sceneshader.h"
#include "translate.h"
#include "usgl.h"
#include "world.h"

#define MAX_PLACES 40

void CHolidayScene::reset()
{
	m_Places.clear();
	m_GoldenEgg.clear();
	m_PlacesFound = false;
	m_Rockets.clear();
}

/*
----------------------------------------
   PLACES NEXT TO THE ROAD
----------------------------------------
*/

//With its own generator: the computer players use rand(), and the decoration must not change how they drive
static std::mt19937 generator{std::random_device{}()};

static float getRandom()
{
	return (generator() >> 8) / 16777216.0f;
}

//Two at the start, and some more along the road; only on grass, and not close to any road
void CHolidayScene::findPlaces()
{
	m_Places.clear();
	m_GoldenEgg.clear();
	m_PlacesFound = true;
	m_PlacesFor = getHoliday();
	if(m_PlacesFor != eChristmas && m_PlacesFor != eEaster && m_PlacesFor != eHalloween) return;
	const bool eggs = m_PlacesFor == eEaster;
	const float interval = eggs ? 190.0 : 420.0; //m along the road
	const unsigned int maxPlaces = eggs ? MAX_PLACES : 12;
	const float sideways = m_PlacesFor == eChristmas ? 13.0 : 11.0, free = sideways - 2.0; //m from the middle of the road

	const unsigned int numRoutes = theWorld->getTrack()->m_Routes.size();
	std::vector<CDrivingLine> lines(numRoutes);
	for(unsigned int i = 0; i < numRoutes; i++) lines[i].create(i);
	if(lines.empty() || lines[0].size() < 20) return;
	const CDrivingLine &line = lines[0];

	auto tryPlace = [&](unsigned int i, float offset, std::vector<SPlace> &places)
	{
		const CVector right = line.getDirection(i).crossProduct(CVector(0, 1, 0)).normal();
		const CVector p = line[i].pos + offset * right;
		const CCollisionFace *face = theWorld->m_Detector.getGroundFace(p + CVector(0, 1, 0));
		if(face == nullptr || face->nor.y < 0.95 || face->isWater || face->material == nullptr || face->material->m_Surface != CMaterial::eGrass) return false;

		SPlace t;
		t.position = CVector(p.x, (face->d - face->nor.x * p.x - face->nor.z * p.z) / face->nor.y, p.z);
		if(fabsf(t.position.y - line[i].pos.y) > 1.5) return false;
		for(const CDrivingLine &other : lines)
			for(const SLinePoint &o : other)
			{
				CVector d = o.pos - t.position;
				d.y = 0.0;
				if(d.abs2() < free * free) return false;
			}
		//Not in a tunnel, or below a bridge
		const float ceiling = theWorld->m_Detector.getLineDistance(t.position + CVector(0, 1, 0), CVector(0, 1, 0));
		if(ceiling >= 0.0 && ceiling < 20.0) return false;
		t.back = -line.getDirection(i);
		t.size = getRandom();
		t.angle = 6.28 * getRandom();
		t.number = places.size();
		places.push_back(t);
		return true;
	};

	float distance = 0.0, next = 45.0, side = 1.0;
	for(unsigned int i = 1; i < line.size() && m_Places.size() < maxPlaces; i++)
	{
		distance += (line[i].pos - line[i - 1].pos).abs();
		if(distance < next) continue;
		const bool atStart = m_Places.empty();
		bool found = tryPlace(i, side * sideways, m_Places);
		if(atStart) found = tryPlace(i, -side * sideways, m_Places) || found;
		if(!found) continue; //try the next point
		next = distance + interval;
		side = -side;
	}

	//Not close to the start, and further away from the road
	if(eggs && line.size() > 80)
		for(int i = 0; i < 200 && m_GoldenEgg.empty(); i++)
			tryPlace(60 + int(getRandom() * (line.size() - 80)), (getRandom() < 0.5 ? -1.0 : 1.0) * (14.0 + 8.0 * getRandom()), m_GoldenEgg);
}

void CHolidayScene::update()
{
	if(!m_PlacesFound || m_PlacesFor != getHoliday()) findPlaces();
}

void CHolidayScene::updateGoldenEgg()
{
	update();
	if(m_GoldenEgg.empty() || theWorld->m_LastTime <= 0.0) return;
	for(unsigned int i = 0; i < theWorld->getNumObjects(CDataObject::eMovingObject); i++)
	{
		const CMovingObject *mo = theWorld->getMovingObject(i);
		if(mo->getType() != CMessageBuffer::car || mo->m_Ghost || !((const CCar *)mo)->m_HumanDriver) continue;
		if((mo->m_Position - m_GoldenEgg[0].position).abs2() > 4.0 * 4.0) continue;
		m_GoldenEgg.clear();
		CChatMessage m;
		m.m_Message = _("You have found the golden egg!");
		m.m_ToMovingObject = mo->getMovObjID();
		m.m_IsMinor = true;
		theWorld->m_ChatSystem.sendMessage(m);
		return;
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

static const CVector bulbs[] = {CVector(1.0, 0.16, 0.12), CVector(1.0, 0.78, 0.20), CVector(0.25, 0.55, 1.0), CVector(0.95, 0.30, 0.85)};

void CHolidayScene::drawTree(const SPlace &t)
{
	const unsigned int blink = SDL_GetTicks() / 700;
	const float h = 5.2 + 1.6 * t.size;
	const int sides = 9;
	auto around = [&](float angle, float radius, float height)
	{ return t.position + CVector(radius * cosf(t.angle + angle), height, radius * sinf(t.angle + angle)); };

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
}

//A round thing, from below to above. shape: radius at a height of -1.0 .. 1.0 and an angle
static void roundShape(const CVector &p, const CVector &size, int rings, int sides, const std::function<float(float, float)> &shape,
	const std::function<void(int)> &setRingColor)
{
	auto point = [&](int ring, int side)
	{
		const float a = M_PI * ring / rings, b = 2.0 * M_PI * (side % sides) / sides, y = -cosf(a), r = sinf(a) * shape(y, b);
		return p + CVector(size.x * r * cosf(b), size.y * y, size.z * r * sinf(b));
	};
	for(int i = 0; i < rings; i++)
	{
		setRingColor(i);
		for(int j = 0; j < sides; j++)
		{
			const CVector a = point(i, j), b = point(i, j + 1), c = point(i + 1, j + 1), d = point(i + 1, j);
			if(i > 0) triangle(a, c, b);
			if(i < rings - 1) triangle(a, d, c);
			if(i == rings - 1) triangle(a, c, b);
		}
	}
}

static void egg(const CVector &p, float size, const CVector &color, const CVector &stripes, float glow)
{
	roundShape(p + CVector(0, 0.44 * size, 0), CVector(0.36 * size, 0.5 * size, 0.36 * size), 9, 10, [](float y, float)
		{ return 1.0f - 0.16f * y; }, [&](int ring)
		{ setColor(ring == 3 || ring == 5 ? stripes : color, glow); });
}

static void ellipsoid(const CVector &p, const CVector &size, const CVector &color)
{
	roundShape(p, size, 6, 8, [](float, float)
		{ return 1.0f; }, [&](int ring)
		{ if(ring == 0) setColor(color, 0.0); });
}

//It sits and looks at the cars. Everything is on a line, so it only has to be turned in steps.
static void hare(const CVector &p, const CVector &nose)
{
	const CVector fur(0.52, 0.38, 0.24), light(0.85, 0.78, 0.68), side = nose.crossProduct(CVector(0, 1, 0));
	auto at = [&](float forward, float up, float right)
	{ return p + forward * nose + CVector(0, up, 0) + right * side; };
	ellipsoid(at(0.0, 0.48, 0.0), CVector(0.40, 0.52, 0.40), fur);
	ellipsoid(at(0.20, 0.42, 0.0), CVector(0.26, 0.36, 0.26), light);
	ellipsoid(at(0.20, 1.12, 0.0), CVector(0.27, 0.25, 0.27), fur);
	ellipsoid(at(0.40, 1.04, 0.0), CVector(0.12, 0.10, 0.12), light);
	ellipsoid(at(-0.42, 0.24, 0.0), CVector(0.15, 0.15, 0.15), CVector(0.95, 0.93, 0.90));
	for(float s : {-1.0f, 1.0f})
	{
		ellipsoid(at(0.12, 1.60, 0.12 * s), CVector(0.09, 0.36, 0.09), fur);
		ellipsoid(at(0.30, 0.10, 0.20 * s), CVector(0.15, 0.10, 0.15), fur);
		ellipsoid(at(0.42, 1.18, 0.12 * s), CVector(0.04, 0.05, 0.04), CVector(0.05, 0.04, 0.03));
	}
}

void CHolidayScene::drawEggs(const SPlace &t)
{
	const CVector colors[] = {CVector(0.90, 0.20, 0.22), CVector(0.98, 0.78, 0.15), CVector(0.20, 0.50, 0.92), CVector(0.30, 0.72, 0.30), CVector(0.80, 0.35, 0.80), CVector(0.98, 0.55, 0.15)};
	const int number = 3 + t.number % 3;
	for(int i = 0; i < number; i++)
	{
		const float angle = t.angle + 2.0 * M_PI * i / number, size = 0.62 + 0.10 * ((t.number + 2 * i) % 3);
		egg(t.position + CVector(0.75 * cosf(angle), 0.0, 0.75 * sinf(angle)), size, colors[(t.number + i) % 6], i % 2 == 0 ? CVector(0.96, 0.95, 0.90) : colors[(t.number + i + 2) % 6], 0.0);
	}
	if(t.number % 6 == 3) hare(t.position + 1.6 * t.back, t.back);
}

static void pumpkin(const CVector &p, float size, const CVector &front)
{
	const CVector middle = p + CVector(0, 0.38 * size, 0), color(0.93, 0.40, 0.05);
	const float height = 0.42 * size, width = 0.52 * size;
	auto ribs = [](float, float angle)
	{ return 0.93f + 0.07f * fabsf(cosf(4.0f * angle)); };
	roundShape(middle, CVector(width, height, width), 7, 24, ribs, [&](int ring)
		{ if(ring == 0) setColor(color, 0.0); });
	ellipsoid(p + CVector(0, 0.84 * size, 0), CVector(0.06, 0.13, 0.06) * size, CVector(0.20, 0.36, 0.12));

	//The face has a light inside
	const CVector side = front.crossProduct(CVector(0, 1, 0));
	auto point = [&](float right, float up)
	{
		//On the surface; both are angles
		return middle + 1.03f * (width * cosf(up) * (cosf(right) * front + sinf(right) * side) + CVector(0, height * sinf(up), 0));
	};
	const float flicker = 0.90 + 0.10 * sinf(0.011 * SDL_GetTicks() + p.x) * sinf(0.0043 * SDL_GetTicks());
	setColor(CVector(1.0, 0.80, 0.25), flicker);
	for(float s : {-1.0f, 1.0f}) triangle(point(0.62 * s, 0.10), point(0.18 * s, 0.10), point(0.40 * s, 0.55));
	triangle(point(-0.10, -0.08), point(0.10, -0.08), point(0.0, 0.10));
	for(int i = -3; i < 3; i++)
	{
		//Curved, and with teeth
		auto low = [](int k)
		{ return -0.62f + 0.035f * k * k; };
		const float a = 0.23 * i, b = 0.23 * (i + 1), tooth = i % 2 == 0 ? 0.10 : 0.26;
		triangle(point(a, low(i)), point(b, low(i + 1)), point(b, low(i + 1) + tooth));
		triangle(point(a, low(i)), point(b, low(i + 1) + tooth), point(a, low(i) + tooth));
	}
}

void CHolidayScene::drawPumpkins(const SPlace &t)
{
	const CVector side = t.back.crossProduct(CVector(0, 1, 0));
	pumpkin(t.position, 1.9 + 0.4 * t.size, t.back);
	pumpkin(t.position + 1.7f * side + 0.3f * t.back, 1.15, (t.back + 0.35f * side).normal());
	if(t.number % 2 == 1) pumpkin(t.position - 1.6f * side + 0.5f * t.back, 0.9, (t.back - 0.3f * side).normal());
}

void CHolidayScene::drawPlaces(const CVector &center, float range)
{
	update();
	if(m_Places.empty()) return;
	if(m_PlacesFor != eChristmas) range = std::min(range, 260.0f); //they're small

	glPushAttrib(GL_ENABLE_BIT | GL_LIGHTING_BIT | GL_CURRENT_BIT | GL_TEXTURE_BIT);
	glDisable(GL_CULL_FACE);
	glDisable(GL_TEXTURE_2D);
	glDisable(GL_COLOR_MATERIAL);
	const float black[] = {0.0, 0.0, 0.0, 1.0};
	glMaterialfv(GL_FRONT_AND_BACK, GL_SPECULAR, black);
	glColor3f(1, 1, 1);
	CSceneShader *shader = CSceneShader::getActive();
	if(shader != nullptr) shader->setTextured(false);

	glBegin(GL_TRIANGLES);
	for(const SPlace &t : m_Places)
	{
		if((t.position - center).abs2() > range * range) continue;
		if(m_PlacesFor == eChristmas) drawTree(t);
		if(m_PlacesFor == eEaster) drawEggs(t);
		if(m_PlacesFor == eHalloween) drawPumpkins(t);
	}
	for(const SPlace &t : m_GoldenEgg)
		if((t.position - center).abs2() < range * range) egg(t.position, 0.95, CVector(1.0, 0.78, 0.15), CVector(1.0, 0.90, 0.45), 0.25);
	glEnd();
	if(shader != nullptr) shader->setTextured(true);
	glPopAttrib();
}

void CHolidayScene::drawBats(const CVector &center, float range) const
{
	if(m_PlacesFor != eHalloween || m_Places.empty()) return;
	glPushAttrib(GL_ENABLE_BIT | GL_CURRENT_BIT);
	glDisable(GL_LIGHTING);
	glDisable(GL_CULL_FACE);
	glBindTexture(GL_TEXTURE_2D, 0); //no texture
	//Against a dark sky, black would be invisible
	if(theWorld->getTrack()->m_Environment.m_Night) glColor3f(0.23, 0.20, 0.30);
	else glColor3f(0.10, 0.08, 0.12);

	const float now = 0.001 * SDL_GetTicks();
	glBegin(GL_TRIANGLES);
	for(const SPlace &t : m_Places)
	{
		if((t.position - center).abs2() > range * range) continue;
		for(int i = 0; i < 4; i++)
		{
			//Not a perfect circle, and every one has its own speed
			const float a = t.angle + 1.7 * i + (0.75 + 0.13 * i) * now * (i % 2 == 0 ? 1.0 : -1.0), r = 5.0 + 1.6 * i + 1.5 * sinf(1.3 * now + i);
			const CVector p = t.position + CVector(r * cosf(a), 7.5 + 1.5 * i + 1.1 * sinf(1.9 * now + 2.0 * i), r * sinf(a));
			const CVector nose = CVector(-sinf(a), 0, cosf(a)) * (i % 2 == 0 ? 1.0 : -1.0), side = nose.crossProduct(CVector(0, 1, 0)), up(0, 1, 0);
			const float flap = sinf(13.0 * now + 2.1 * i);
			auto draw = [](const CVector &v1, const CVector &v2, const CVector &v3)
			{ for(const CVector &v : {v1, v2, v3}) glVertex3f(v.x, v.y, v.z); };
			for(float s : {-1.0f, 1.0f})
			{
				const CVector elbow = p + 0.55f * s * side + 0.28f * flap * up + 0.12f * nose, tip = p + 1.15f * s * side + (0.62f * flap - 0.1f) * up - 0.20f * nose;
				draw(p + 0.22f * nose, elbow, p - 0.28f * nose);
				draw(elbow, tip, p + 0.50f * s * side + 0.22f * flap * up - 0.30f * nose);
				draw(p - 0.28f * nose, elbow, p + 0.50f * s * side + 0.22f * flap * up - 0.30f * nose);
				draw(p + 0.10f * s * side + 0.24f * nose, p + 0.13f * s * side + 0.24f * up + 0.20f * nose, p + 0.20f * nose);
			}
		}
	}
	glEnd();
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
	m_Rockets.erase(std::remove_if(m_Rockets.begin(), m_Rockets.end(), [now](const SRocket &r)
						{ return now > r.start + RISE_TIME + SPARK_TIME; }),
		m_Rockets.end());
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
