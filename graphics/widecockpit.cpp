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
#include "lconfig.h"
#include "pi.h"
#include "retro.h"
#include "usgl.h"
#include "widecockpit.h"

//See tools/makecockpits.py
#define PICTURE_W 0.96
#define PICTURE_H 0.24

#define GATE_TIME 1.4 //s; how long the gate of the gears is visible
#define GATE_SPEED 6.0 //1/s; how fast it comes and goes
#define GATE_SIZE 0.16 //it is not higher than this

CWideCockpit::~CWideCockpit()
{
	if(m_TurnedTexture != 0) glDeleteTextures(1, &m_TurnedTexture);
}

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

CWideCockpit::SNeedle CWideCockpit::loadNeedle(const CLConfig &conf, const CString &section)
{
	SNeedle ret;
	const CVector pos = conf.getValue(section, "pos").toVector(), color = conf.getValue(section, "color").toVector();
	ret.x = pos.x;
	ret.y = pos.y;
	ret.length = conf.getValue(section, "length").toFloat();
	ret.angle0 = conf.getValue(section, "an0").toFloat() * M_PI / 180.0;
	ret.angle1 = conf.getValue(section, "an1").toFloat() * M_PI / 180.0;
	ret.max = std::max(0.001f, conf.getValue(section, "max").toFloat());
	ret.color = SUIColor(color.x, color.y, color.z);
	return ret;
}

bool CWideCockpit::load(const CString &name)
{
	if(!dataFileExists(name + ".conf")) return false;
	m_Retro = isRetroStyle();
	const CString ending = m_Retro ? (hasOldCockpit() ? "_retro_large.png" : "_retro.png") : ".png";
	m_Paint = loadPicture(name + "_paint" + ending, !m_Retro);
	m_Inside = loadPicture(name + ending, !m_Retro);
	m_InsideLeft = loadPicture(name + "_left" + ending, !m_Retro);
	m_Meter = loadPicture(name + "_meter" + ending, !m_Retro);
	m_Wheel = loadPicture(name + "_wheel" + ending, !m_Retro);
	m_Knob = loadPicture(name + "_knob" + ending, !m_Retro);
	m_Gate = loadPicture(name + "_gate" + ending, !m_Retro);
	if(m_Paint == nullptr || m_Inside == nullptr) return false;

	CDataFile file(name + ".conf");
	const CLConfig conf(file.useExtern());
	m_MeterPos = conf.getValue("meter", "pos").toVector();
	m_MeterSize = conf.getValue("meter", "size").toVector();
	m_DisplayPos = conf.getValue("display", "pos").toVector();
	m_DisplaySize = conf.getValue("display", "size").toVector();
	const CVector display = conf.getValue("display", "color").toVector();
	m_DisplayColor = SUIColor(display.x, display.y, display.z);
	m_Speed = loadNeedle(conf, "speed");
	m_Engine = loadNeedle(conf, "engine");
	m_Boost = loadNeedle(conf, "boost");
	m_Throttle = loadNeedle(conf, "throttle");

	const CVector wheel = conf.getValue("wheel", "pos").toVector();
	m_WheelX = wheel.x;
	m_WheelY = wheel.y;
	m_WheelRadius = conf.getValue("wheel", "radius").toFloat();
	m_WheelAngle = conf.getValue("wheel", "angle").toFloat() * M_PI / 180.0;

	m_SpeedX = conf.getValue("numbers", "speed").toFloat();
	m_GearX = conf.getValue("numbers", "gear").toFloat();
	m_NumberY = conf.getValue("numbers", "y").toFloat();
	m_NumberSize = conf.getValue("numbers", "size").toFloat();
	CString digits = conf.getValue("numbers", "digits");
	m_Digits = digits == "" ? 3 : std::clamp(digits.toInt(), 1, 6);
	m_HasGearNumber = conf.getValue("numbers", "gear") != "";
	m_HasUnit = conf.getValue("numbers", "unit") == "true";
	const CVector numbers = conf.getValue("numbers", "color").toVector();
	m_NumberColor = SUIColor(numbers.x, numbers.y, numbers.z);

	m_ReverseX = conf.getValue("letters", "reverse").toFloat();
	m_ForwardX = conf.getValue("letters", "forward").toFloat();
	m_LetterY = conf.getValue("letters", "y").toFloat();
	m_LetterSize = conf.getValue("letters", "size").toFloat();
	const CVector letters = conf.getValue("letters", "color").toVector();
	m_LetterColor = SUIColor(letters.x, letters.y, letters.z);

	const CVector bars = conf.getValue("power", "pos").toVector(), heights = conf.getValue("power", "heights").toVector(), power = conf.getValue("power", "color").toVector();
	m_Power.count = std::clamp(conf.getValue("power", "count").toInt(), 0, 100);
	m_Power.x = bars.x;
	m_Power.y = bars.y;
	m_Power.step = conf.getValue("power", "step").toFloat();
	m_Power.width = conf.getValue("power", "width").toFloat();
	m_Power.height0 = heights.x;
	m_Power.height1 = heights.y;
	m_Power.color = SUIColor(power.x, power.y, power.z);

	const CVector gate = conf.getValue("gate", "pos").toVector(), step = conf.getValue("gate", "step").toVector();
	m_GateX = gate.x;
	m_GateMiddle = gate.y;
	m_GateColumn = step.x;
	m_GateRow = step.y;
	m_KnobSize = conf.getValue("gate", "knob").toFloat();

	if(m_Retro && m_Wheel != nullptr)
	{
		m_Wheel->draw(); //binds the texture
		m_WheelPixels.resize(4 * m_Wheel->getSizeX() * m_Wheel->getSizeY());
		glPixelStorei(GL_PACK_ALIGNMENT, 1);
		glGetTexImage(GL_TEXTURE_2D, 0, GL_RGBA, GL_UNSIGNED_BYTE, m_WheelPixels.data());
	}
	return true;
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

//On the same way as in the original: out of the old gear, to the side, and into the new one
void CWideCockpit::moveKnob(float distance, int gear)
{
	const int place = std::clamp(gear, 0, 5);
	const float tx = m_GateX + (place / 2 - 1) * m_GateColumn, ty = m_GateMiddle + (place % 2 == 0 ? 1.0 : -1.0) * m_GateRow;
	auto approach = [&](float &value, float target)
	{
		const float step = std::min(distance, fabsf(target - value));
		value = step >= fabsf(target - value) ? target : value + (target > value ? step : -step);
		distance -= step;
	};
	if(m_KnobX != tx)
	{
		approach(m_KnobY, m_GateMiddle);
		if(m_KnobY != m_GateMiddle) return;
		approach(m_KnobX, tx);
		if(m_KnobX != tx) return;
	}
	approach(m_KnobY, ty);
}

void CWideCockpit::updateTime(const SState &state)
{
	const float passed = state.time - m_LastTime;
	const float gas = state.crashed ? 0.0 : std::clamp(state.gas, 0.0f, 1.0f);
	const float wanted = gas * std::clamp(state.engine * 30.0 / (M_PI * 5000.0), 0.0, 1.0);
	m_LastTime = state.time;

	//While the car stands, the driver can see which gear it has
	if(state.gear != m_LastGear) m_GearTime = state.time;
	m_LastGear = state.gear;
	const bool isGateVisible = m_Gate == nullptr || state.gear == 0 || state.speed < 1.0 || (state.time >= m_GearTime && state.time < m_GearTime + GATE_TIME);
	if(passed < 0.0 || passed > 2.0) //a new race, or a jump in time
	{
		m_GateHeight = isGateVisible ? 1.0 : 0.0;
		moveKnob(100.0, state.gear);
		m_BoostValue = wanted;
		m_ThrottleValue = gas;
		return;
	}
	m_GateHeight = std::clamp(m_GateHeight + (isGateVisible ? 1.0f : -1.0f) * (float)GATE_SPEED * passed, 0.0f, 1.0f);
	if(m_GateHeight > 0.7) moveKnob(0.35 * passed, state.gear); //first the gate, then the knob
	m_BoostValue += (1.0 - expf(-passed / (wanted > m_BoostValue ? 0.35 : 0.12))) * (wanted - m_BoostValue);
	m_ThrottleValue += (1.0 - expf(-passed / 0.07)) * (gas - m_ThrottleValue);
}

void CWideCockpit::drawBlock(const SGrid &g, float x, float y, float size, const SUIColor &color) const
{
	uiRoundRect(g.middle + g.pixel * floorf(x * g.unit / g.pixel), g.pixel * floorf(y * g.unit / g.pixel), size * g.pixel, size * g.pixel, 0.0, color);
}

void CWideCockpit::drawNeedle(const SGrid &g, const SNeedle &n, float value) const
{
	if(n.length <= 0.0) return;
	const float angle = n.angle0 + (n.angle1 - n.angle0) * std::clamp(value / n.max, 0.0f, 1.03f), s = sinf(angle), c = cosf(angle);
	if(m_Retro)
	{
		const float step = g.pixel / g.unit;
		const int steps = std::max(1, int(n.length / step));
		for(int i = 0; i <= steps; i++) drawBlock(g, n.x + i * step * s, n.y + i * step * c, 1.0, n.color);
		return;
	}
	const float x = g.middle + n.x * g.unit, y = n.y * g.unit, length = n.length * g.unit, a = 0.023 * length, b = 0.009 * length;
	uiPolygon({x + a * c, y - a * s, x + length * s + b * c, y + length * c - b * s, x + length * s - b * c, y + length * c + b * s, x - a * c, y + a * s}, n.color);
	const float r = 0.10 * std::min(length, 0.095f * g.unit);
	uiRoundRect(x - r, y - r, 2.0 * r, 2.0 * r, r, SUIColor(0.20, 0.20, 0.21));
}

void CWideCockpit::drawLever(const SGrid &g, const SNeedle &n, float value) const
{
	if(n.length <= 0.0) return;
	const float angle = n.angle0 + (n.angle1 - n.angle0) * std::clamp(value / n.max, 0.0f, 1.0f), s = sinf(angle), c = cosf(angle);
	const SUIColor edge(0.55 * n.color.r, 0.55 * n.color.g, 0.55 * n.color.b), dark(0.07, 0.065, 0.06), shine(0.43, 0.42, 0.40);
	const float r = 0.0115, kx = n.x + n.length * s, ky = n.y + n.length * c;
	if(m_Retro)
	{
		const float step = g.pixel / g.unit;
		for(float l = 0.0; l < n.length; l += step)
		{
			if(r > 4.0 * step) drawBlock(g, n.x + l * s + step * c, n.y + l * c - step * s, 1.0, edge);
			drawBlock(g, n.x + l * s, n.y + l * c, 1.0, n.color);
		}
		const int size = int(r / step + 0.5);
		for(int y = -size; y <= size; y++)
			for(int x = -size; x <= size; x++)
				if(x * x + y * y <= size * size + 1) drawBlock(g, kx + x * step, ky + y * step, 1.0, x < 0 && y > 0 && x * x + y * y < 5 ? shine : dark);
		return;
	}
	auto bar = [&](float half, float shift, const SUIColor &color)
	{
		const float x0 = g.middle + (n.x + shift * c) * g.unit, y0 = (n.y - shift * s) * g.unit, x1 = x0 + n.length * s * g.unit, y1 = y0 + n.length * c * g.unit, w = half * g.unit;
		uiPolygon({x0 + w * c, y0 - w * s, x1 + w * c, y1 - w * s, x1 - w * c, y1 + w * s, x0 - w * c, y0 + w * s}, color);
	};
	auto disc = [&](float x, float y, float radius, const SUIColor &color)
	{ uiRoundRect(g.middle + (x - radius) * g.unit, (y - radius) * g.unit, 2.0 * radius * g.unit, 2.0 * radius * g.unit, g.unit, color); };
	bar(0.0032, 0.0, edge);
	bar(0.0014, -0.0008, n.color);
	disc(kx, ky, r, dark);
	disc(kx - 0.26 * r, ky + 0.30 * r, 0.33 * r, shine);
}

void CWideCockpit::drawBars(const SGrid &g, const SBars &bars, float value) const
{
	const int on = int(value * bars.count + 0.5);
	for(int i = 0; i < std::min(on, bars.count); i++)
	{
		const float height = bars.height0 + (bars.height1 - bars.height0) * i / std::max(1, bars.count - 1);
		float x0 = bars.x + i * bars.step, y0 = bars.y, x1 = x0 + bars.width, y1 = y0 + height;
		if(m_Retro)
			for(float *v : {&x0, &y0, &x1, &y1}) *v = roundf(*v * g.unit / g.pixel) * g.pixel / g.unit;
		uiRoundRect(g.middle + x0 * g.unit, y0 * g.unit, (x1 - x0) * g.unit, (y1 - y0) * g.unit, m_Retro ? 0.0 : 0.002 * g.unit, bars.color);
	}
}

void CWideCockpit::drawWheel(const SGrid &g, float angle)
{
	const float x = g.middle + m_WheelX * g.unit, y = m_WheelY * g.unit;
	if(m_Wheel == nullptr)
	{
		//Only a mark, as in the original
		const float mx = m_WheelX + m_WheelRadius * sinf(angle), my = m_WheelY + 0.97 * m_WheelRadius * cosf(angle), r = 0.0058;
		const SUIColor blue(0.28, 0.42, 1.0);
		const float pixel = g.pixel / g.unit;
		if(m_Retro) drawBlock(g, mx - pixel, my - pixel, pixel > 0.003 ? 2.0 : 4.0, blue);
		else uiRoundRect(g.middle + (mx - r) * g.unit, (my - r) * g.unit, 2.0 * r * g.unit, 2.0 * r * g.unit, g.unit, blue);
		return;
	}

	const float r = m_WheelRadius * g.unit;
	glColor4f(1, 1, 1, 1);
	if(!m_Retro)
	{
		m_Wheel->draw();
		glPushMatrix();
		glTranslatef(x, y, 0.0);
		glRotatef(-angle * 180.0 / M_PI, 0.0, 0.0, 1.0);
		glBegin(GL_QUADS);
		for(int i = 0; i < 4; i++)
		{
			const float sx = i == 1 || i == 2 ? 1.0 : 0.0, sy = i >= 2 ? 1.0 : 0.0;
			glTexCoord2f(sx, sy);
			glVertex2f((2.0 * sx - 1.0) * r, (2.0 * sy - 1.0) * r);
		}
		glEnd();
		glPopMatrix();
		return;
	}

	//Large pixels stay upright
	const int size = m_Wheel->getSizeX();
	const bool first = m_TurnedTexture == 0;
	if(first) glGenTextures(1, &m_TurnedTexture);
	glBindTexture(GL_TEXTURE_2D, m_TurnedTexture);
	if(first || fabsf(angle - m_TurnedAngle) > 0.5 / size)
	{
		m_TurnedAngle = angle;
		m_TurnedPixels.assign(m_WheelPixels.size(), 0);
		const float s = sinf(angle), c = cosf(angle), half = 0.5 * size;
		for(int py = 0; py < size; py++)
			for(int px = 0; px < size; px++)
			{
				const float dx = px + 0.5f - half, dy = py + 0.5f - half;
				const int fx = floorf(c * dx - s * dy + half), fy = floorf(s * dx + c * dy + half);
				if(fx >= 0 && fy >= 0 && fx < size && fy < size) std::copy_n(&m_WheelPixels[4 * (size_t(size) * fy + fx)], 4, &m_TurnedPixels[4 * (size_t(size) * py + px)]);
			}
		for(GLenum filter : {GL_TEXTURE_MIN_FILTER, GL_TEXTURE_MAG_FILTER}) glTexParameteri(GL_TEXTURE_2D, filter, GL_NEAREST);
		for(GLenum wrap : {GL_TEXTURE_WRAP_S, GL_TEXTURE_WRAP_T}) glTexParameteri(GL_TEXTURE_2D, wrap, GL_CLAMP_TO_EDGE);
		glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, size, size, 0, GL_RGBA, GL_UNSIGNED_BYTE, m_TurnedPixels.data());
	}
	glBegin(GL_QUADS);
	glTexCoord2f(0, 0);
	glVertex2f(x - r, y - r);
	glTexCoord2f(1, 0);
	glVertex2f(x + r, y - r);
	glTexCoord2f(1, 1);
	glVertex2f(x + r, y + r);
	glTexCoord2f(0, 1);
	glVertex2f(x - r, y + r);
	glEnd();
}

bool CWideCockpit::getDisplay(unsigned int w, unsigned int h, SDisplay &display) const
{
	if(m_DisplaySize.x <= 0.0 || m_DisplaySize.y <= 0.0) return false;
	const float unit = h / 0.75;
	display.x = 0.5 * w + (m_DisplayPos.x - 0.5 * m_DisplaySize.x) * unit;
	display.y = (m_DisplayPos.y - 0.5 * m_DisplaySize.y) * unit;
	display.w = m_DisplaySize.x * unit;
	display.h = m_DisplaySize.y * unit;
	display.color = m_DisplayColor;
	return display.x >= 0.0 && display.x + display.w <= w;
}

void CWideCockpit::draw(unsigned int w, unsigned int h, const SState &state)
{
	static const int digits[] = {0x3F, 0x06, 0x5B, 0x4F, 0x66, 0x6D, 0x7D, 0x07, 0x7F, 0x6F};
	const float unit = h / 0.75, middle = 0.5 * w;
	const SGrid grid = {middle, unit, float(PICTURE_W) * unit / m_Inside->getSizeX()};
	updateTime(state);

	uiBegin();
	for(float side : {-1.0f, 1.0f})
	{
		const CTexture &inside = side < 0.0 && m_InsideLeft != nullptr ? *m_InsideLeft : *m_Inside;
		glColor4f(state.paint.x, state.paint.y, state.paint.z, 1.0);
		drawPicture(*m_Paint, middle, middle + side * PICTURE_W * unit, 0.0, PICTURE_H * unit);
		glColor4f(1, 1, 1, 1);
		drawPicture(inside, middle, middle + side * PICTURE_W * unit, 0.0, PICTURE_H * unit);
	}
	if(m_Meter != nullptr)
		drawPicture(*m_Meter, middle + (m_MeterPos.x - 0.5 * m_MeterSize.x) * unit, middle + (m_MeterPos.x + 0.5 * m_MeterSize.x) * unit, m_MeterPos.y * unit, (m_MeterPos.y + m_MeterSize.y) * unit);

	const float speed = 3.6 * state.speed;
	drawNeedle(grid, m_Speed, speed);
	drawNeedle(grid, m_Engine, state.engine * 30.0 / M_PI);
	drawNeedle(grid, m_Boost, m_BoostValue);
	drawLever(grid, m_Throttle, m_ThrottleValue);
	drawBars(grid, m_Power, m_ThrottleValue);
	if(m_LetterSize > 0.0)
		for(bool reverse : {true, false})
			uiText(middle + (reverse ? m_ReverseX : m_ForwardX) * unit, m_LetterY * unit, m_LetterSize * unit, reverse ? "R" : "D",
				reverse == (state.gear == 0) ? m_LetterColor : SUIColor(0.41, 0.50, 0.57), eUICenter);
	float gateY = -(1.0 - m_GateHeight * (2.0 - m_GateHeight)) * GATE_SIZE;
	if(m_Retro) gateY = grid.pixel / unit * roundf(gateY * unit / grid.pixel);
	if(m_Gate != nullptr && m_GateHeight > 0.0)
	{
		glColor4f(1, 1, 1, 1);
		drawPicture(*m_Gate, middle, middle + PICTURE_W * unit, gateY * unit, (gateY + PICTURE_H) * unit);
	}
	if(m_Knob != nullptr && m_GateHeight > 0.0)
	{
		float x = m_KnobX - 0.5 * m_KnobSize, y = gateY + m_KnobY - 0.5 * m_KnobSize;
		if(m_Retro) //on the same grid as the other pixels
		{
			const float pixel = grid.pixel / unit;
			x = pixel * roundf(x / pixel);
			y = pixel * roundf(y / pixel);
		}
		glColor4f(1, 1, 1, 1);
		drawPicture(*m_Knob, middle + x * unit, middle + (x + m_KnobSize) * unit, y * unit, (y + m_KnobSize) * unit);
		uiText(middle + (x + 0.5 * m_KnobSize) * unit, (y + 0.5 * m_KnobSize) * unit, 0.50 * m_KnobSize * unit, state.gear == 0 ? CString("R") : CString(state.gear), SUIColor(1, 1, 1), eUICenter);
	}
	drawWheel(grid, m_WheelAngle * std::clamp(state.steer, -1.0f, 1.0f));

	if(m_NumberSize > 0.0 && !state.crashed)
	{
		const SUIColor amber(1.0, 0.76, 0.28), red(1.0, 0.38, 0.28);
		const float size = m_NumberSize * unit, y = m_NumberY * unit, step = 0.8 * size;
		int largest = 1;
		for(int i = 0; i < m_Digits; i++) largest *= 10;
		for(int i = 0, rest = std::min(largest - 1, int(speed)); i < m_Digits; i++, rest /= 10)
			drawDigit(middle + m_SpeedX * unit + (0.5 * (m_Digits - 1) - i) * step, y, size, i == 0 || rest > 0 ? digits[rest % 10] : 0, m_NumberColor);
		if(m_HasGearNumber) drawDigit(middle + m_GearX * unit, y, size, state.gear == 0 ? 0x50 : digits[state.gear % 10], state.gear == 0 ? red : amber); //0x50: r
		if(m_HasUnit) uiText(middle + m_SpeedX * unit, y - 1.28 * size, 0.44 * size, "km/h", SUIColor(0.72, 0.72, 0.70), eUICenter);
	}
	uiEnd();
	glColor3f(1, 1, 1);
}
