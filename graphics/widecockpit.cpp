/***************************************************************************
                          widecockpit.cpp  -  A cockpit that fills the whole width of the screen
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

#include "datafile.h"
#include "pi.h"
#include "retro.h"
#include "uidraw.h"
#include "usgl.h"
#include "widecockpit.h"

//See tools/makecockpits.py
#define PICTURE_W 0.96
#define PICTURE_H 0.24
#define METER_W 0.27
#define METER_H 0.135
#define METER_Y 0.02
#define METER_MAX 18000.0 //rpm
#define WINDOW_X 0.325
#define WINDOW_Y 0.072
#define WHEEL_Y -0.035
#define WHEEL_R 0.214 //the middle of its rim

std::unique_ptr<CTexture> CWideCockpit::loadPicture(const CString &file, bool smooth)
{
	if(!dataFileExists(file)) return nullptr;
	CParamList plist;
	SParameter p;
	p.value = 2048; //not the limit for textures from the settings, because it is as wide as the screen
	for(const char *size : {"sizex", "sizey"})
	{
		p.name = size;
		plist.push_back(p);
	}
	p.name = "smooth";
	p.value = smooth ? "true" : "false";
	plist.push_back(p);
	std::unique_ptr<CTexture> ret = std::make_unique<CTexture>(nullptr);
	if(!ret->load(file, plist)) return nullptr;
	ret->draw(); //binds the texture
	if(smooth) CTexture::setMipmapFilter();
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
	return ret;
}

bool CWideCockpit::load(const CString &name)
{
	m_Retro = isRetroStyle();
	const CString ending = m_Retro ? (hasOldCockpit() ? "_retro_large.png" : "_retro.png") : ".png";
	m_Paint = loadPicture(name + "_paint" + ending, !m_Retro);
	m_Inside = loadPicture(name + ending, !m_Retro);
	m_Meter = loadPicture(name + "_meter" + ending, !m_Retro);
	return m_Paint != nullptr && m_Inside != nullptr && m_Meter != nullptr;
}

//x0 can be larger than x1: then it is a mirror image
static void drawPicture(const CTexture &picture, float x0, float x1, float y0, float y1)
{
	picture.draw();
	glBegin(GL_QUADS);
	glTexCoord2f(0, 0);
	glVertex2f(x0, y0);
	glTexCoord2f(1, 0);
	glVertex2f(x1, y0);
	glTexCoord2f(1, 1);
	glVertex2f(x1, y1);
	glTexCoord2f(0, 1);
	glVertex2f(x0, y1);
	glEnd();
}

//Seven segments; x,y is the middle
static void drawDigit(float x, float y, float h, int segments, const SUIColor &on)
{
	const SUIColor off(0.16 * on.r, 0.16 * on.g, 0.16 * on.b);
	const float w = 0.26 * h, half = 0.5 * h, t = 0.065 * h, gap = 0.02 * h;
	auto draw = [&](int number, float cx, float cy, float length, bool upright)
	{
		const float l = length - gap, s = l - t;
		const SUIColor &color = segments & (1 << number) ? on : off;
		if(upright) uiPolygon({cx, cy - l, cx + t, cy - s, cx + t, cy + s, cx, cy + l, cx - t, cy + s, cx - t, cy - s}, color);
		else uiPolygon({cx - l, cy, cx - s, cy - t, cx + s, cy - t, cx + l, cy, cx + s, cy + t, cx - s, cy + t}, color);
	};
	draw(0, x, y + half, w, false);
	draw(1, x + w, y + 0.5 * half, 0.5 * half, true);
	draw(2, x + w, y - 0.5 * half, 0.5 * half, true);
	draw(3, x, y - half, w, false);
	draw(4, x - w, y - 0.5 * half, 0.5 * half, true);
	draw(5, x - w, y + 0.5 * half, 0.5 * half, true);
	draw(6, x, y, w, false);
}

void CWideCockpit::draw(unsigned int w, unsigned int h, const SState &state) const
{
	static const int digits[] = {0x3F, 0x06, 0x5B, 0x4F, 0x66, 0x6D, 0x7D, 0x07, 0x7F, 0x6F};
	const float unit = h / 0.75, middle = 0.5 * w;

	uiBegin();
	for(const CTexture *picture : {m_Paint.get(), m_Inside.get()})
	{
		if(picture == m_Paint.get()) glColor4f(state.paint.x, state.paint.y, state.paint.z, 1.0);
		else glColor4f(1, 1, 1, 1);
		for(float side : {-1.0f, 1.0f})
			drawPicture(*picture, middle, middle + side * PICTURE_W * unit, 0.0, PICTURE_H * unit);
	}
	drawPicture(*m_Meter, middle - 0.5 * METER_W * unit, middle + 0.5 * METER_W * unit, METER_Y * unit, (METER_Y + METER_H) * unit);

	//In the large pixels of the picture
	const float pixel = PICTURE_W * unit / m_Inside->getSizeX();
	auto block = [&](float x, float y, float size, const SUIColor &color)
	{
		const float px = middle + pixel * floorf((x - middle) / pixel), py = pixel * floorf(y / pixel);
		uiRoundRect(px, py, size * pixel, size * pixel, 0.0, color);
	};

	//The needle
	const float value = std::clamp(state.engine * 30.0 / (M_PI * METER_MAX), 0.0, 1.03);
	const float angle = (174.0 - 168.0 * value) * M_PI / 180.0, c = cosf(angle), s = sinf(angle), length = 0.104 * unit, y0 = METER_Y * unit;
	const SUIColor white(0.96, 0.96, 0.94);
	if(m_Retro)
	{
		const int steps = std::max(1, int(length / pixel));
		for(int i = 0; i <= steps; i++) block(middle + i * pixel * c, y0 + i * pixel * s, 1.0, white);
	}
	else
	{
		const float a = 0.0024 * unit, b = 0.0009 * unit;
		uiPolygon({middle + a * s, y0 - a * c, middle + length * c + b * s, y0 + length * s - b * c, middle + length * c - b * s, y0 + length * s + b * c, middle - a * s, y0 + a * c}, white);
		const float r = 0.0095 * unit;
		uiRoundRect(middle - r, y0 - r, 2.0 * r, 2.0 * r, r, SUIColor(0.20, 0.20, 0.21));
	}

	//A mark on the wheel, as in the original
	const float turn = 1.0 * std::clamp(state.steer, -1.0f, 1.0f);
	const float mx = middle + WHEEL_R * unit * sinf(turn), my = (WHEEL_Y + 0.97 * WHEEL_R * cosf(turn)) * unit;
	const SUIColor blue(0.28, 0.42, 1.0);
	if(m_Retro) block(mx - pixel, my - pixel, pixel > 0.003 * unit ? 2.0 : 4.0, blue);
	else uiRoundRect(mx - 0.0058 * unit, my - 0.0058 * unit, 0.0116 * unit, 0.0116 * unit, unit, blue);

	//Speed and gear
	if(!state.crashed)
	{
		const SUIColor green(0.30, 0.95, 0.50), amber(1.0, 0.76, 0.28), red(1.0, 0.38, 0.28);
		const float size = 0.032 * unit, y = (WINDOW_Y)*unit, step = 0.0255 * unit;
		const int speed = std::min(999, int(3.6 * state.speed));
		for(int i = 0, rest = speed; i < 3; i++, rest /= 10)
			drawDigit(middle - WINDOW_X * unit + (1 - i) * step, y, size, i == 0 || rest > 0 ? digits[rest % 10] : 0, green);
		drawDigit(middle + WINDOW_X * unit, y, size, state.gear == 0 ? 0x50 : digits[state.gear % 10], state.gear == 0 ? red : amber); //0x50: r
		uiText(middle - WINDOW_X * unit, 0.031 * unit, 0.014 * unit, "km/h", SUIColor(0.72, 0.72, 0.70), eUICenter);
	}
	uiEnd();
	glColor3f(1, 1, 1);
}
