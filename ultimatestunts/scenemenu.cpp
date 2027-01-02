/***************************************************************************
                          scenemenu.cpp  -  The main menu: a scene beside the road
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

#include "SDL.h"

#include "pi.h"
#include "holiday.h"
#include "scenemenu.h"
#include "uidraw.h"

#define DEMO_AFTER 90000 //ms

static const SUIColor white(0.97, 0.98, 1.0), dark(0.07, 0.08, 0.10), steel(0.52, 0.56, 0.60), steelDark(0.30, 0.33, 0.37),
	signBlue(0.05, 0.27, 0.68), signGreen(0.03, 0.46, 0.25), signRed(0.80, 0.07, 0.09), signYellow(1.0, 0.76, 0.08);

void CSceneMenu::open()
{
	m_DroppedFile = "";
	if(!m_StyleKey) m_Selected = eDrive; //with this key, the player hasn't left the menu
	m_StyleKey = false;
	m_OpenTime = m_LastInput = SDL_GetTicks();
}

//Where the road is in the picture, see CSceneCamera::viewFromBehind. Relative to the height of the window
#define HORIZON 0.74
#define ROAD_SLOPE 1.35 //half of its width / distance below the horizon

float CSceneMenu::getGround(float offset) const
{
	return std::max(0.16f * m_H, float(HORIZON) * m_H - 0.90f * fabsf(offset) / float(ROAD_SLOPE));
}

void CSceneMenu::updateAreas(float plateX, float plateY)
{
	const float u = uiUnit(), w = m_W, h = m_H;

	m_Areas[eDrive] = {plateX, std::max(plateY - 16.0f * u, 82.0f * u), 172.0f * u, 48.0f * u};

	//Not wider than necessary on very wide screens
	const float half = std::min(0.5f * w, 660.0f * u), middle = 0.5 * w;
	const float board = std::min(190.0f * u, 0.52f * half);
	for(int i = 0; i < 3; i++)
		m_Areas[eRace + i] = {middle + (i - 1) * (board + 7.0f * u), 0.755f * h, board, 62.0f * u};

	//The post, the plate with the text, and the sign on top of each other; but not higher than the large sign
	const float outer = half - 64.0 * u, inner = half - 176.0 * u, size = 88.0 * u, top = m_Areas[eRace].y - 42.0 * u;
	auto roadside = [&](int item, float offset, float s)
	{ m_Areas[item] = {middle + offset, std::min(getGround(offset) + 66.0f * u + 0.53f * s, top - 0.5f * s), s, s}; };
	roadside(ePlayers, -outer, size);
	roadside(eCar, -inner, 0.84f * size); //car and track are at the same sides as in the original
	roadside(eTrack, inner, 0.84f * size);
	roadside(eSettings, outer, size);

	const float small = std::min(170.0f * u, 0.235f * w), row = small + 10.0 * u;
	for(int i = 0; i < 3; i++)
		m_Areas[eReplay + i] = {middle + (i - 1.0f) * row, 31.0f * u, small, 30.0f * u};
}

int CSceneMenu::find(int x, int y) const
{
	x -= m_X;
	y -= m_Y;
	for(int i = 0; i < eNumItems; i++)
	{
		const SArea &a = m_Areas[i];
		//The text below a roadside sign belongs to it
		float below = i >= eTrack && i <= eSettings ? 0.55 * a.h : 0.0;
		if(fabsf(x - a.x) < 0.5 * a.w + 3 && y - a.y < 0.5 * a.h + 3 && y - a.y > -0.5 * a.h - 3 - below) return i;
	}
	return -1;
}

int CSceneMenu::onMouseMove(int x, int y, unsigned int /*buttons*/)
{
	m_LastInput = SDL_GetTicks();
	int item = find(x, y);
	if(item >= 0) m_Selected = item;
	return WIDGET_REDRAW;
}

int CSceneMenu::onMouseClick(int x, int y, unsigned int buttons)
{
	m_LastInput = SDL_GetTicks();
	int item = find(x, y);
	if(item < 0 || buttons != SDL_BUTTON_LEFT) return 0;
	m_Selected = item;
	return WIDGET_QUIT;
}

int CSceneMenu::onDropFile(const CString &filename)
{
	m_LastInput = SDL_GetTicks();
	if(m_DroppedFile != "") return 0; //only the first one of several
	m_DroppedFile = filename;
	return WIDGET_QUIT;
}

int CSceneMenu::onKeyPress(int key)
{
	m_LastInput = SDL_GetTicks();
	if(key == SDLK_RETURN || key == ' ') return WIDGET_QUIT;
	if(key == SDLK_ESCAPE) return WIDGET_QUIT | WIDGET_CANCELLED;
	if(key == SDLK_F2)
	{
		m_StyleKey = true;
		return WIDGET_QUIT;
	}

	//What is next to the current one, in every direction: up, down, left, right
	static const int next[eNumItems][4] = {
		{eChampionship - 1, eReplay, eCar, eTrack}, //drive
		{eRace, eCar, eChampionship, eCareer},
		{eCareer, eDrive, eRace, eChampionship},
		{eChampionship, eTrack, eCareer, eRace},
		{eChampionship, eDrive, eDrive, eSettings}, //track
		{eRace, eReplay, eSettings, eCar}, //players
		{eRace, eDrive, ePlayers, eDrive}, //car
		{eChampionship, eExit, eTrack, ePlayers}, //settings
		{ePlayers, eReplay, eExit, eCredits},
		{eDrive, eCredits, eReplay, eExit},
		{eSettings, eExit, eCredits, eReplay}};
	int direction = key == SDLK_UP ? 0 : (key == SDLK_DOWN ? 1 : (key == SDLK_LEFT ? 2 : (key == SDLK_RIGHT ? 3 : -1)));
	if(direction >= 0) m_Selected = next[m_Selected][direction];
	return WIDGET_REDRAW;
}

int CSceneMenu::onIdle()
{
	if(m_DemoEnabled && SDL_GetTicks() > m_LastInput + DEMO_AFTER)
	{
		m_Selected = eDemo;
		return WIDGET_QUIT;
	}
	return WIDGET_REDRAW;
}

static void circle(float x, float y, float r, const SUIColor &color)
{
	uiRoundRect(x - r, y - r, 2.0 * r, 2.0 * r, r, color);
}

//Around x, y, for the pictures on the signs
static void shape(float x, float y, float s, const std::vector<float> &points, const SUIColor &color)
{
	std::vector<float> p;
	for(unsigned int i = 0; i < points.size(); i += 2)
	{
		p.push_back(x + s * points[i]);
		p.push_back(y + s * points[i + 1]);
	}
	uiPolygon(p, color);
}

static void regular(int corners, float x, float y, float r, float angle, const SUIColor &color)
{
	std::vector<float> p;
	for(int i = 0; i < corners; i++)
	{
		p.push_back(x + r * cosf(angle + 2.0 * M_PI * i / corners));
		p.push_back(y + r * sinf(angle + 2.0 * M_PI * i / corners));
	}
	uiPolygon(p, color);
}

//With round corners
static void diamond(float x, float y, float r, float round, const SUIColor &color)
{
	std::vector<float> p;
	for(int corner = 0; corner < 4; corner++)
	{
		float direction = 0.5 * M_PI * corner;
		for(int i = -3; i <= 3; i++)
		{
			float angle = direction + i * M_PI / 12.0;
			p.push_back(x + (r - M_SQRT2 * round) * cosf(direction) + round * cosf(angle));
			p.push_back(y + (r - M_SQRT2 * round) * sinf(direction) + round * sinf(angle));
		}
	}
	uiPolygon(p, color);
}

static void line(float x0, float y0, float x1, float y1, float width, const SUIColor &color)
{
	float dx = x1 - x0, dy = y1 - y0, length = sqrtf(dx * dx + dy * dy) + 1e-4;
	float nx = -0.5 * width * dy / length, ny = 0.5 * width * dx / length;
	uiPolygon({x0 - nx, y0 - ny, x1 - nx, y1 - ny, x1 + nx, y1 + ny, x0 + nx, y0 + ny}, color);
	circle(x1, y1, 0.5 * width, color);
	circle(x0, y0, 0.5 * width, color);
}

void CSceneMenu::drawPlate() const
{
	const float u = uiUnit();
	const SArea &a = m_Areas[eDrive];
	const bool selected = m_Selected == eDrive;
	const float s = selected ? 1.08 + 0.025 * sinf(0.005 * SDL_GetTicks()) : 1.0, w = s * a.w, h = s * a.h;
	const float x = a.x - 0.5 * w, y = a.y - 0.5 * h;

	uiRoundRect(x - 5.0 * u, y - 5.0 * u, w + 10.0 * u, h + 10.0 * u, 11.0 * u, selected ? signYellow : SUIColor(0, 0, 0, 0.45));
	uiRoundRect(x - 2.0 * u, y - 2.0 * u, w + 4.0 * u, h + 4.0 * u, 9.0 * u, dark);
	uiRoundRect(x, y, w, h, 7.0 * u, white);

	//The blue field at the left side; with stripes instead of a country
	const float field = 0.60 * h;
	uiRoundRect(x, y, field, h, 7.0 * u, signBlue);
	uiRoundRect(x + 0.6 * field, y, 0.4 * field, h, 0.0, signBlue);
	for(int row = 0; row < 4; row++)
		for(int col = 0; col < 3; col++)
			if((row + col) % 2 == 0)
				uiRoundRect(x + field * (0.23 + 0.18 * col), y + 0.32 * h + 0.18 * field * row, 0.18 * field, 0.18 * field, 0.0, white);

	uiTextFit(x + 0.5 * (field + w), a.y, 27.0 * s * u, m_Texts[eDrive].label, dark, w - field - 14.0 * u, eUICenter);

	//What kind of race it is
	const CString &info = m_Texts[eDrive].info;
	if(info == "") return;
	const float size = 13.0 * u, room = std::min(300.0f * u, 0.55f * m_W), iw = std::min(uiTextWidth(info, size), room) + 20.0f * u, iy = a.y - 0.5 * a.h - 21.0 * u;
	uiRoundRect(a.x - 0.5 * iw, iy - 10.0 * u, iw, 20.0 * u, 6.0 * u, SUIColor(0.04, 0.05, 0.07, 0.82));
	uiTextFit(a.x, iy, size, info, white, room, eUICenter);
}

//A cable with colored lamps, that hangs between some points
static void drawLights(float x0, float x1, float y)
{
	const float u = uiUnit();
	const int arcs = 7, lamps = 6;
	const SUIColor colors[] = {SUIColor(1.0, 0.22, 0.18), SUIColor(1.0, 0.80, 0.25), SUIColor(0.35, 0.90, 0.40), SUIColor(0.35, 0.65, 1.0)};
	auto point = [&](int number, float &x, float &y1)
	{
		const float part = float(number % lamps) / lamps;
		x = x0 + (x1 - x0) * number / (arcs * lamps);
		y1 = y - 4.0 * 15.0 * u * part * (1.0 - part);
	};
	float x = 0.0, h = 0.0, nextX = 0.0, nextH = 0.0;
	for(int i = 0; i < arcs * lamps; i++)
	{
		point(i, x, h);
		point(i + 1, nextX, nextH);
		line(x, h, nextX, nextH, 1.3 * u, SUIColor(0.05, 0.10, 0.06));
	}
	for(int i = 0; i <= arcs * lamps; i++)
	{
		point(i, x, h);
		SUIColor c = colors[i % 4];
		const float light = 0.62 + 0.38 * sinf(0.0021 * SDL_GetTicks() + 2.4 * i); //slowly
		h -= 3.0 * u;
		for(float r : {8.0f, 5.5f}) circle(x, h, r * u, SUIColor(c.r, c.g, c.b, 0.20 * light));
		circle(x, h, 2.9 * u, SUIColor(c.r * light, c.g * light, c.b * light));
	}
}

void CSceneMenu::drawGantry() const
{
	const float u = uiUnit();
	const SArea &first = m_Areas[eRace], &last = m_Areas[eChampionship];
	const float x0 = first.x - 0.5 * first.w - 26.0 * u, x1 = last.x + 0.5 * last.w + 26.0 * u, y = first.y;

	//Two posts beside the road, and a framework between them
	const float ground = getGround(x1 - 0.5 * m_W);
	for(float x : {x0, x1})
	{
		uiRoundRect(x - 5.0 * u, ground, 10.0 * u, y + 40.0 * u - ground, 2.0 * u, steelDark);
		uiRoundRect(x - 5.0 * u, ground, 4.0 * u, y + 40.0 * u - ground, 2.0 * u, steel);
	}
	const float low = y + 8.0 * u, high = y + 32.0 * u;
	const int parts = 14;
	for(int i = 0; i < parts; i++)
	{
		float a = x0 + (x1 - x0) * i / parts, b = x0 + (x1 - x0) * (i + 1) / parts;
		line(a, i % 2 == 0 ? low : high, b, i % 2 == 0 ? high : low, 2.5 * u, steelDark);
	}
	uiRoundRect(x0 - 5.0 * u, low - 3.0 * u, x1 - x0 + 10.0 * u, 6.0 * u, 2.0 * u, steel);
	uiRoundRect(x0 - 5.0 * u, high - 3.0 * u, x1 - x0 + 10.0 * u, 6.0 * u, 2.0 * u, steel);

	for(int item = eRace; item <= eChampionship; item++)
	{
		const SArea &a = m_Areas[item];
		const bool selected = item == m_Selected;
		const float s = selected ? 1.07 : 1.0, w = s * a.w, h = s * a.h, x = a.x - 0.5 * w, b = a.y - 0.5 * h;
		if(selected) uiRoundRect(x - 4.0 * u, b - 4.0 * u, w + 8.0 * u, h + 8.0 * u, 11.0 * u, signYellow);
		uiRoundRect(x, b, w, h, 8.0 * u, white);
		uiRoundRect(x + 2.5 * u, b + 2.5 * u, w - 5.0 * u, h - 5.0 * u, 6.0 * u, selected ? SUIColor(0.10, 0.40, 0.90) : signBlue);

		const SText &t = m_Texts[item];
		//An arrow to the lane, or what is going on there
		uiTextFit(a.x, a.y + 10.0 * u, 18.0 * u, t.label, white, w - 20.0 * u, eUICenter);
		if(t.info != "")
			uiTextFit(a.x, a.y - 14.0 * u, 12.0 * u, t.info, SUIColor(0.80, 0.90, 1.0), w - 20.0 * u, eUICenter);
		else
		{
			const float ay = a.y - 15.0 * u;
			uiRoundRect(a.x - 2.0 * u, ay - 1.0 * u, 4.0 * u, 11.0 * u, 0.0, white);
			uiPolygon({a.x - 8.0f * u, ay, a.x, ay - 9.0f * u, a.x + 8.0f * u, ay}, white);
		}
	}

	//Below the signs, so they stay readable
	if(getHoliday() == eChristmas) drawLights(x0, x1, y - 0.5 * first.h - 1.0 * u);
}

void CSceneMenu::drawRoadSign(int item) const
{
	const float u = uiUnit();
	const SArea &a = m_Areas[item];
	const bool selected = item == m_Selected;
	const float s = selected ? 1.10 : 1.0, r = 0.5 * s * a.h, x = a.x, y = a.y, k = a.h / (88.0 * u);
	const SText &t = m_Texts[item];

	//The post stands beside the road; the near ones are longer
	const float post = 7.0 * k * u, ground = std::min(getGround(a.x - 0.5 * m_W), a.y - 0.53f * a.h - 50.0f * u);
	uiRoundRect(x - post, ground - 3.0 * u, 2.0 * post, 6.0 * u, 3.0 * u, SUIColor(0, 0, 0, 0.35));
	uiRoundRect(x - 0.5 * post, ground, post, y - ground, 0.0, steelDark);
	uiRoundRect(x - 0.5 * post, ground, 0.4 * post, y - ground, 0.0, steel);

	const float halo = r + 5.0 * u;
	switch(item)
	{
		case eTrack:
			//Like the warning signs in the race
			if(selected) diamond(x, y, 1.36 * r, 0.16 * r, white);
			diamond(x, y, 1.20 * r, 0.13 * r, dark);
			diamond(x, y, 1.16 * r, 0.12 * r, signYellow);
			diamond(x, y, 1.04 * r, 0.09 * r, dark);
			diamond(x, y, 0.98 * r, 0.08 * r, signYellow);
			//A looping
			for(int i = 0; i < 20; i++)
			{
				float a0 = -0.5 * M_PI + 2.0 * M_PI * i / 20, a1 = -0.5 * M_PI + 2.0 * M_PI * (i + 1) / 20, q = 0.24 * r;
				line(x + q * cosf(a0), y + 0.10 * r + q * sinf(a0), x + q * cosf(a1), y + 0.10 * r + q * sinf(a1), 0.085 * r, dark);
			}
			line(x - 0.52 * r, y - 0.14 * r, x + 0.42 * r, y - 0.14 * r, 0.085 * r, dark);
			uiArrow(x + 0.48 * r, y - 0.14 * r, 0.22 * r, dark);
			break;
		case ePlayers:
			if(selected) regular(8, x, y, 1.08 * halo, M_PI / 8.0, signYellow);
			regular(8, x, y, 1.08 * r, M_PI / 8.0, white);
			regular(8, x, y, 0.98 * r, M_PI / 8.0, signRed);
			//Helmets
			for(int i = 0; i < 2; i++)
			{
				float q = (i == 0 ? 0.30 : 0.40) * r, hx = x + (i == 0 ? 0.34 : -0.18) * r, hy = y + (i == 0 ? 0.20 : -0.08) * r;
				circle(hx, hy, 1.14 * q, signRed);
				circle(hx, hy, q, i == 0 ? SUIColor(1.0, 0.80, 0.80) : white);
				uiRoundRect(hx - 0.86 * q, hy - 1.02 * q, 1.72 * q, 0.6 * q, 0.16 * q, i == 0 ? SUIColor(1.0, 0.80, 0.80) : white);
				uiRoundRect(hx - 0.1 * q, hy - 0.30 * q, 1.12 * q, 0.56 * q, 0.2 * q, dark);
			}
			break;
		case eCar:
			if(selected) circle(x, y, halo, signYellow);
			circle(x, y, r, white);
			circle(x, y, 0.93 * r, signBlue);
			//A sports car from the side
			shape(x, y, r, {-0.66, -0.20, 0.68, -0.20, 0.70, -0.06, 0.58, 0.04, 0.20, 0.09, -0.62, 0.11, -0.70, 0.02}, white);
			shape(x, y, r, {-0.50, 0.08, 0.24, 0.06, -0.02, 0.29, -0.28, 0.30}, white);
			shape(x, y, r, {-0.30, 0.11, 0.09, 0.11, -0.04, 0.23, -0.23, 0.24}, signBlue);
			for(float wheel : {-0.40, 0.40})
			{
				circle(x + wheel * r, y - 0.19 * r, 0.185 * r, signBlue);
				circle(x + wheel * r, y - 0.19 * r, 0.14 * r, white);
			}
			break;
		case eSettings:
			if(selected) uiRoundRect(x - halo, y - halo, 2.0 * halo, 2.0 * halo, 0.22 * r, signYellow);
			uiRoundRect(x - r, y - r, 2.0 * r, 2.0 * r, 0.18 * r, white);
			uiRoundRect(x - 0.92 * r, y - 0.92 * r, 1.84 * r, 1.84 * r, 0.13 * r, signGreen);
			//A gear wheel
			for(int i = 0; i < 4; i++)
			{
				float angle = M_PI * i / 4.0 + (selected ? 0.0006 * SDL_GetTicks() : 0.0), dx = 0.52 * r * cosf(angle), dy = 0.52 * r * sinf(angle);
				line(x - dx, y - dy, x + dx, y + dy, 0.20 * r, white);
			}
			circle(x, y, 0.44 * r, white);
			circle(x, y, 0.20 * r, signGreen);
			break;
	}

	//The white plate below, with the text
	const float size = (k > 0.9 ? 15.0 : 14.0) * u, room = (k > 0.9 ? 116.0 : 106.0) * u, h = (t.info == "" ? 24.0 : 39.0) * u;
	float w = std::max(uiTextWidth(t.label, size), uiTextWidth(t.info, 0.74 * size)) + 16.0 * u;
	w = std::clamp(w, 80.0f * u, room);
	const float top = y - (item == eTrack ? 1.20 : 1.06) * 0.5 * a.h - 4.0 * u;
	uiRoundRect(x - 0.5 * w - 2.0 * u, top - h - 2.0 * u, w + 4.0 * u, h + 4.0 * u, 6.0 * u, selected ? signYellow : dark);
	uiRoundRect(x - 0.5 * w, top - h, w, h, 4.5 * u, white);
	uiTextFit(x, top - 12.5 * u, size, t.label, dark, w - 10.0 * u, eUICenter);
	if(t.info != "") uiTextFit(x, top - 28.0 * u, 0.74 * size, t.info, SUIColor(0.30, 0.34, 0.40), w - 10.0 * u, eUICenter);
}

void CSceneMenu::drawSmall(int item) const
{
	const float u = uiUnit();
	const SArea &a = m_Areas[item];
	const bool selected = item == m_Selected;
	const SText &t = m_Texts[item];
	uiRoundRect(a.x - 0.5 * a.w, a.y - 0.5 * a.h, a.w, a.h, 6.0 * u, selected ? signYellow : SUIColor(0.04, 0.05, 0.07, 0.82));
	CString text = t.info == "" ? t.label : t.label + ": " + t.info;
	uiTextFit(a.x, a.y, 14.0 * u, text, selected ? dark : white, a.w - 12.0 * u, eUICenter);
}

int CSceneMenu::onRedraw()
{
	const float u = uiUnit();
	float plateX = 0.5 * m_W, plateY = 0.24 * m_H;
	bool scene = m_DrawScene && m_DrawScene(plateX, plateY);
	updateAreas(plateX, plateY);

	enterArea();
	uiBegin();
	if(!scene)
	{
		//A simple road at night
		uiRoundRect(0, 0, m_W, m_H, 0.0, SUIColor(0.05, 0.09, 0.18));
		uiRoundRect(0, 0, m_W, 0.36 * m_H, 0.0, SUIColor(0.05, 0.12, 0.07));
		uiPolygon({0.5f * m_W - 0.62f * m_H, 0.0f, 0.5f * m_W + 0.62f * m_H, 0.0f, 0.5f * m_W + 0.03f * m_H, 0.36f * m_H, 0.5f * m_W - 0.03f * m_H, 0.36f * m_H}, SUIColor(0.13, 0.14, 0.16));
	}
	uiShade(0, 0, m_W, 0.20 * m_H, 0.65);
	uiShade(0, m_H, m_W, -0.22 * m_H, 0.55);

	float logo = std::min(350.0f * u, 0.8f * m_W);
	uiLogo(0.5 * (m_W - logo), m_H - 8.0 * u - UI_LOGO_RATIO * logo, logo);

	drawGantry();
	//The far ones first
	for(int item : {eTrack, eCar, ePlayers, eSettings}) drawRoadSign(item);
	drawPlate();
	for(int item = eReplay; item <= eExit; item++) drawSmall(item);
	uiHazardStripes(0, 0, m_W, 8.0 * u);

	//Out of the dark
	float age = 0.001 * (SDL_GetTicks() - m_OpenTime);
	if(age < 0.4) uiRoundRect(0, 0, m_W, m_H, 0.0, SUIColor(0, 0, 0, 1.0 - age / 0.4));
	uiEnd();
	return 0;
}
