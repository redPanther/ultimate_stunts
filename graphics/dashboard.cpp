/***************************************************************************
                          dashboard.cpp  -  A dashboard for cars etc.
                             -------------------
    begin                : ma jan 30 2006
    copyright            : (C) 2006 by CJP
    email                : cornware-cjp@users.sourceforge.net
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
#include <cstdio>
#include <cmath>
#include "pi.h"

#include "usgl.h"

#include "translate.h"

#include "console.h"
#include "trackmap.h"
#include "uidraw.h"

#include "world.h"
#include "graphicworld.h"
#include "car.h"
#include "carinput.h"
#include "rulecontrol.h"
#include "stunts.h"
#include "datafile.h"
#include "lconfig.h"
#include "retro.h"

#include "dashboard.h"

CDashboard::CDashboard(CGraphicWorld *manager, unsigned int movObjID)
{
	m_MovObjID = movObjID;
	m_GraphicWorld = manager;

	//Default: all NULL
	m_BackgroundTexture = nullptr;
	m_CrashBackgroundTexture = nullptr;
	m_CrashTexture = nullptr;
	m_RPMGaugeTex = nullptr;
	m_SteerTexture = nullptr;
	m_VelGaugeTex = nullptr;

	CMovingObject *mo = theWorld->getMovingObject(movObjID);
	if(mo->getType() == CMessageBuffer::car)
	{
		m_Info = ((CCar *)mo)->m_Dashboard;

		if(m_Info.background_tex != "")
		{
			m_BackgroundTexture =
				(CTexture *)(manager->getObject(CDataObject::eTexture,
					manager->loadObject(
						m_Info.background_tex, CParamList(), CDataObject::eTexture)));

			//Get rid of texture repeating artifact
			m_BackgroundTexture->draw();
			glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP);
			glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP);
		}

		if(m_Info.crash_background_tex == "")
		{
			m_CrashBackgroundTexture = m_BackgroundTexture;
		}
		else
		{
			m_CrashBackgroundTexture =
				(CTexture *)(manager->getObject(CDataObject::eTexture,
					manager->loadObject(
						m_Info.crash_background_tex, CParamList(), CDataObject::eTexture)));

			//Get rid of texture repeating artifact
			m_CrashBackgroundTexture->draw();
			glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP);
			glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP);
		}

		m_HasWindscreen = m_Info.crash_tex == "cars/generic/crash.png"; //the name of an older picture
		if(m_Info.crash_tex != "" && !m_HasWindscreen)
		{
			m_CrashTexture =
				(CTexture *)(manager->getObject(CDataObject::eTexture,
					manager->loadObject(
						m_Info.crash_tex, CParamList(), CDataObject::eTexture)));
		}

		if(m_Info.steer_tex != "")
		{
			m_SteerTexture =
				(CTexture *)(manager->getObject(CDataObject::eTexture,
					manager->loadObject(
						m_Info.steer_tex, CParamList(), CDataObject::eTexture)));
		}

		if(m_Info.analog_vel_tex != "")
		{
			m_VelGaugeTex =
				(CTexture *)(manager->getObject(CDataObject::eTexture,
					manager->loadObject(
						m_Info.analog_vel_tex, CParamList(), CDataObject::eTexture)));
		}

		if(m_Info.analog_rpm_tex != "")
		{
			m_RPMGaugeTex =
				(CTexture *)(manager->getObject(CDataObject::eTexture,
					manager->loadObject(
						m_Info.analog_rpm_tex, CParamList(), CDataObject::eTexture)));
		}
	}
}

CDashboard::~CDashboard()
{
	if(m_CockpitTexture != 0) glDeleteTextures(1, &m_CockpitTexture);
}

bool CDashboard::hasCockpit(unsigned int w, unsigned int h)
{
	//Not for the narrow or low parts of a split screen
	if(m_OnlyGauges || m_Info.cockpit == "" || w < 1.1 * h || w > 2.6 * h) return false;
	if(!m_CockpitLoaded)
	{
		m_CockpitLoaded = true;
		const unsigned int maxSize = 1024 * 1024;
		CBinBuffer files[3];
		const char *endings[3] = {".vsh", "parts.vsh", ".res"};
		for(int i = 0; i < 3; i++)
			if(dataFileExists(m_Info.cockpit + endings[i])) files[i] = CDataFile(m_Info.cockpit + endings[i]).readBytes(maxSize);
		m_Cockpit = std::make_unique<CStuntsCockpit>();
		if(!m_Cockpit->load(files[0], files[1], files[2], theMainConfig->getValue("graphics", "mirrors") != "false")) m_Cockpit = nullptr;
	}
	return m_Cockpit != nullptr;
}

bool CDashboard::hasWideCockpit(unsigned int w, unsigned int h)
{
	if(m_OnlyGauges || m_Info.wide_cockpit == "" || !CWideCockpit::isPossible(w, h)) return false;
	if(!m_WideCockpitLoaded)
	{
		m_WideCockpitLoaded = true;
		m_WideCockpit = std::make_unique<CWideCockpit>();
		if(!m_WideCockpit->load(m_Info.wide_cockpit)) m_WideCockpit = nullptr;
	}
	return m_WideCockpit != nullptr;
}

bool CDashboard::hasFullView(unsigned int w, unsigned int h)
{
	const bool before = m_OnlyGauges;
	m_OnlyGauges = false;
	const bool ret = hasCockpit(w, h) || hasWideCockpit(w, h) || (h >= 0.6 * w && (m_BackgroundTexture != nullptr || m_SteerTexture != nullptr)); //see draw()
	m_OnlyGauges = before;
	return ret;
}

float CDashboard::getVisiblePart(unsigned int w, unsigned int h)
{
	//The picture has 4:3; on wide screens a part of its borders is visible too
	return std::max(1.0, w / (h * 4.0 / 3.0)) * CStuntsCockpit::eWidth / CStuntsCockpit::eFullWidth;
}

std::vector<CDashboard::SMirror> CDashboard::getMirrors(unsigned int w, unsigned int h)
{
	std::vector<SMirror> ret;
	if(theWorld->getMovingObject(m_MovObjID)->getType() != CMessageBuffer::car) return ret;
	if(!hasCockpit(w, h))
	{
		//Alone on the track, there is nothing to see in it
		const bool hasOthers = ((const CCar *)theWorld->getMovingObject(m_MovObjID))->m_Race.numCars > 1;
		if(hasOthers && theMainConfig->getValue("graphics", "mirrors") != "false") ret.push_back(getFloatingMirror(w, h));
		return ret;
	}
	const float part = getVisiblePart(w, h), scaleX = w / (part * CStuntsCockpit::eFullWidth), scaleY = float(h) / CStuntsCockpit::eHeight;
	for(const CStuntsCockpit::SMirror &m : m_Cockpit->getMirrors())
	{
		//Up to the middle of the frame, because this is what hides the border
		auto toX = [&](int x)
		{ return std::clamp(0.5f * w + (x - 0.5f * CStuntsCockpit::eFullWidth) * scaleX, 0.0f, float(w)); };
		auto toY = [&](int y)
		{ return std::clamp(h - y * scaleY, 0.0f, float(h)); };
		SMirror r;
		const int x0 = toX(m.x - 1), x1 = ceilf(toX(m.x + m.w + 1)), y0 = toY(m.y + m.h + 1), y1 = ceilf(toY(m.y - 1));
		if(x1 - x0 < 8 || y1 - y0 < 4) continue;
		r.x = x0;
		r.y = y0;
		r.w = x1 - x0;
		r.h = y1 - y0;
		r.side = m.side;
		const int last = int(m.rows.size()) - 1;
		for(int i = 0; i <= last; i++)
			r.rows.push_back({toX(m.rows[i].first - 1), toX(m.rows[i].second + 2), toY(m.y + i + (i == last ? 2 : 1)), toY(m.y + i - (i == 0 ? 1 : 0))});
		ret.push_back(r);
	}
	return ret;
}

//For cars without a dashboard, or if there is no space for it: in the middle of the upper edge
CDashboard::SMirror CDashboard::getFloatingMirror(unsigned int w, unsigned int h) const
{
	const float unit = getUnit(w, h);
	const int step = isRetroStyle() ? std::max(2, getRetroPixelSize(theWinSystem->getHeight())) : 1; //the corners have large pixels too
	SMirror r;
	r.frame = std::max(step, int(3.0 * unit));
	r.w = std::min(250.0f * unit, 0.25f * w);
	r.h = 0.28 * r.w;
	r.x = (int(w) - r.w) / 2;
	r.y = int(h) - r.h - r.frame - int(6.0 * unit);
	const float radius = 0.3 * r.h;
	for(int y = 0; y < r.h; y += step)
	{
		const int y1 = std::min(y + step, r.h);
		const float middle = 0.5 * (y + y1), d = std::max(0.0f, radius - std::min(middle, r.h - middle));
		const float inset = step * std::round((radius - sqrtf(radius * radius - d * d)) / step);
		r.rows.push_back({r.x + inset, r.x + r.w - inset, float(r.y + y), float(r.y + y1)});
	}
	return r;
}

float CDashboard::getFreeTop(unsigned int w, unsigned int h, float x0, float x1)
{
	float top = h;
	for(const SMirror &m : getMirrors(w, h))
		if(m.side == 0 && m.x < x1 && m.x + m.w > x0) top = std::min(top, float(m.y) - 0.01f * h);
	return top;
}

void CDashboard::drawCockpit(unsigned int w, unsigned int h, const CCar *car)
{
	CStuntsCockpit::SState state;
	state.steer = car->m_DesiredSteering;
	state.speed = car->m_Velocity.abs();
	state.engine = car->m_Engine.m_MainAxisW * car->m_Engine.getGearRatio();
	state.gear = car->m_Engine.m_Gear;
	state.time = theWorld->m_LastTime;
	const bool changed = m_Cockpit->update(state);
	const int scale = hasOldCockpit() ? 1 : CStuntsCockpit::eFineScale, width = scale * CStuntsCockpit::eFullWidth, height = scale * CStuntsCockpit::eHeight;
	const bool first = m_CockpitTexture == 0 || scale != m_CockpitScale;
	if(m_CockpitTexture == 0) glGenTextures(1, &m_CockpitTexture);
	m_CockpitScale = scale;
	glBindTexture(GL_TEXTURE_2D, m_CockpitTexture);
	if(changed || first)
	{
		int begin = 0, end = height;
		const std::vector<unsigned char> &pixels = scale == 1 ? m_Cockpit->getPixels() : m_Cockpit->getFinePixels(begin, end);
		if(first)
		{
			//The old pixels have sharp edges
			glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, scale == 1 ? GL_NEAREST : GL_LINEAR);
			glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, scale != 1 ? GL_LINEAR : GL_NEAREST);
			glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
			glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
			glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, width, height, 0, GL_RGBA, GL_UNSIGNED_BYTE, pixels.data());
		}
		else if(end > begin)
			glTexSubImage2D(GL_TEXTURE_2D, 0, 0, begin, width, end - begin, GL_RGBA, GL_UNSIGNED_BYTE, pixels.data() + 4 * size_t(width) * begin);
	}

	const float part = getVisiblePart(w, h);
	const float left = 0.5 - 0.5 * part, right = 0.5 + 0.5 * part;
	glColor4f(1, 1, 1, 1);
	glBegin(GL_QUADS);
	glTexCoord2f(left, 1);
	glVertex2f(0, 0);
	glTexCoord2f(right, 1);
	glVertex2f(w, 0);
	glTexCoord2f(right, 0);
	glVertex2f(w, h);
	glTexCoord2f(left, 0);
	glVertex2f(0, h);
	glEnd();
}

//The coordinates are fractions of the width of the screen
void CDashboard::drawGauge(const SGauge &g, unsigned int w, const CString &window, const CVector &windowPos, const SUIColor &color)
{
	float r = g.radius;
	if(g.texture != nullptr)
	{
		g.texture->draw();
		glBegin(GL_QUADS);
		glTexCoord2f(0, 0);
		glVertex2f(g.x - r, g.y - r);
		glTexCoord2f(1, 0);
		glVertex2f(g.x + r, g.y - r);
		glTexCoord2f(1, 1);
		glVertex2f(g.x + r, g.y + r);
		glTexCoord2f(0, 1);
		glVertex2f(g.x - r, g.y + r);
		glEnd();
	}

	//The rest is in pixels
	glPushMatrix();
	glScalef(1.0 / w, 1.0 / w, 1.0);
	glTranslatef(g.x * w, g.y * w, 0.0);
	r *= w;
	uiBegin();

	if(window != "")
	{
		//A small window
		float width = (window.length() > 1 ? 0.52 : 0.30) * r, height = 0.29 * r, x = windowPos.x * r, y = windowPos.y * r, border = 0.025 * r;
		uiRoundRect(x - 0.5 * width - border, y - 0.5 * height - border, width + 2.0 * border, height + 2.0 * border,
			0.07 * r, SUIColor(0.36, 0.35, 0.33, 1.0));
		uiRoundRect(x - 0.5 * width - 0.4 * border, y - 0.5 * height - 0.4 * border, width + 0.8 * border, height + 0.8 * border,
			0.055 * r, SUIColor(0.10, 0.10, 0.10, 1.0));
		uiRoundRect(x - 0.5 * width, y - 0.5 * height, width, height, 0.045 * r, SUIColor(0.03, 0.03, 0.035, 1.0));
		uiText(x, y, 0.28 * r, window, color, eUICenter);
	}

	//The needle can go a bit further than the scale
	float value = g.value < -0.02 ? -0.02 : (g.value > 1.03 ? 1.03 : g.value);
	glRotatef(-(g.angle0 + (g.angle1 - g.angle0) * value), 0.0, 0.0, 1.0);
	uiNeedle(0.80 * r, 0.17 * r, 0.030 * r, SUIColor(0.86, 0.09, 0.06, 1.0));
	uiRoundRect(-0.095 * r, -0.095 * r, 0.19 * r, 0.19 * r, 0.095 * r, SUIColor(0.05, 0.05, 0.05, 1.0));
	uiRoundRect(-0.060 * r, -0.060 * r, 0.12 * r, 0.12 * r, 0.060 * r, SUIColor(0.30, 0.30, 0.31, 1.0));

	uiEnd();
	glPopMatrix();
	glColor3f(1, 1, 1);
}

//The water gets higher in the car, as in the original
void CDashboard::drawWater(unsigned int w, unsigned int h, float fill)
{
	//The dashboard hides the lower part
	const bool dashboard = m_BackgroundTexture != nullptr && h >= 0.6 * w && !m_OnlyGauges; //see draw()
	const float bottom = hasCockpit(w, h) ? 0.34 * h : hasWideCockpit(w, h) ? 0.8 * CWideCockpit::getHeight(h) :
																			  (dashboard ? 0.75f * m_Info.background_hth * w : 0.0);
	const float level = bottom + fill * (1.06 * h - bottom), time = theWorld->m_LastTime;
	uiBegin();
	if(isRetroStyle())
		uiPolygon({0.0, 0.0, float(w), 0.0, float(w), level, 0.0, level}, SUIColor(0.0, 0.50, 0.82));
	else
	{
		//It sloshes, and it is darker below
		const int parts = 48;
		auto getLevel = [&](float x)
		{ return level + 0.012f * h * (sinf(9.0 * x + 3.1 * time) + 0.6f * sinf(17.0 * x - 4.3 * time)) + 0.025f * h * (x - 0.5f) * sinf(1.9 * time); };
		for(int i = 0; i < parts; i++)
		{
			const float a = float(i) / parts, b = float(i + 1) / parts, x0 = a * w, x1 = b * w, y0 = getLevel(a), y1 = getLevel(b);
			uiPolygon({x0, 0.0, x1, 0.0, x1, y1, x0, y0}, SUIColor(0.05, 0.30, 0.38, 0.55));
			uiPolygon({x0, 0.0, x1, 0.0, x1, 0.6f * y1, x0, 0.6f * y0}, SUIColor(0.02, 0.16, 0.24, 0.35));
			const float line = 0.006 * h;
			uiPolygon({x0, y0 - line, x1, y1 - line, x1, y1, x0, y0}, SUIColor(0.80, 0.95, 1.0, 0.65));
		}
		//Bubbles
		for(int i = 0; i < 26; i++)
		{
			const float place = fmodf(0.618034 * i, 1.0), speed = 0.22 + 0.25 * fmodf(0.37 * i, 1.0), size = (0.004 + 0.008 * fmodf(0.71 * i, 1.0)) * h;
			const float y = fmodf(speed * time + 0.29 * i, 1.0) * 1.1 * h, x = place * w + 0.008 * h * sinf(5.0 * time + i);
			if(y < level - 2.0 * size) uiRoundRect(x - size, y - size, 2.0 * size, 2.0 * size, size, SUIColor(0.80, 0.95, 1.0, 0.28));
		}
	}
	uiEnd();
	glColor3f(1, 1, 1);
}

void CDashboard::drawWindscreen(unsigned int w, unsigned int h, float waterFill)
{
	if(waterFill > 0.0) return drawWater(w, h, waterFill);

	const CMovingObject *object = theWorld->getMovingObject(m_MovObjID);
	if(!m_HasWindscreen || object->getType() != CMessageBuffer::car) return;
	const CCarRuleStatus &status = ((const CCar *)object)->m_RuleStatus;
	if(status.state != CCarRuleStatus::eCrashed) return;

	//Different for every crash, but the same in its replay
	const unsigned int seed = 1 + (unsigned int)(1000.0f * std::max(0.0f, status.finishTime)) % 10000;
	const float aspect = float(w) / h;
	if(seed != m_GlassSeed || aspect != m_GlassAspect)
	{
		//Not in the middle. The dashboard hides the lower half of the windscreen
		const float side = 0.16 + 0.08 * (seed % 11) / 10.0;
		m_BrokenGlass.create(seed, aspect, (seed % 2 == 0 ? 0.5 - side : 0.5 + side) * aspect, hasCockpit(w, h) ? 0.74 : 0.62);
		m_GlassSeed = seed;
		m_GlassAspect = aspect;
	}

	uiBegin();
	m_BrokenGlass.draw(w, h);
	uiEnd();
	glColor3f(1, 1, 1);
}

void CDashboard::draw(unsigned int w, unsigned int h, eShowMode mode)
{
	CMovingObject *theObj = theWorld->getMovingObject(m_MovObjID);
	if(theObj->getType() != CMessageBuffer::car) return;

	CCar *theCar = (CCar *)theObj;
	bool crashed = theCar->m_RuleStatus.state == CCarRuleStatus::eCrashed;

	const bool cockpit = mode == eFull && hasCockpit(w, h);
	if(cockpit) drawCockpit(w, h, theCar);

	const bool wideCockpit = mode == eFull && !cockpit && hasWideCockpit(w, h);
	if(wideCockpit)
	{
		CWideCockpit::SState state;
		state.paint = m_Info.paint;
		state.speed = theCar->m_Velocity.abs();
		state.engine = theCar->m_Engine.m_MainAxisW * theCar->m_Engine.getGearRatio();
		state.steer = theCar->m_DesiredSteering;
		state.gear = theCar->m_Engine.m_Gear;
		state.crashed = crashed;
		state.gas = ((const CCarInput *)theCar->m_InputData)->m_Forward;
		state.time = theWorld->m_LastTime;
		m_WideCockpit->draw(w, h, state);
	}

	//Place and points are where the map is not
	const float statusWidth = 96.0 * getUnit(w, h);
	m_StatusX = m_GraphicWorld->m_MapLeft ? w - statusWidth - 8.0 * getUnit(w, h) : 14.0 * getUnit(w, h);
	const bool full = mode == eFull;
	m_StatusTop = full ? getFreeTop(w, h, m_StatusX, m_StatusX + statusWidth) : h;

	//To the left of a mirror
	m_ClockX = 0.5 * w;
	const float clockWidth = 75.0 * getUnit(w, h);
	if(full)
		for(const SMirror &m : getMirrors(w, h))
			if(m.side == 0 && m.x < m_ClockX + clockWidth && m.x + m.w > m_ClockX - clockWidth) m_ClockX = std::max((m.frame > 0 ? 0.29f : 0.3f) * w, m.x - clockWidth);

	if(mode == eFull && crashed && m_CrashTexture != nullptr)
	{
		m_CrashTexture->draw();

		glBegin(GL_QUADS);
		glTexCoord2f(0, 0);
		glVertex2f(0, 0);
		glTexCoord2f(1, 0);
		glVertex2f(w, 0);
		glTexCoord2f(1, 1);
		glVertex2f(w, h);
		glTexCoord2f(0, 1);
		glVertex2f(0, h);
		glEnd();
	}

	//Switch from full to timer mode at a certain aspect ratio
	if(mode == eFull && (h < 0.6 * w || m_OnlyGauges))
		mode = eGauges;

	glPushMatrix();
	glScalef(w, w, 1.0);

	//The background
	CTexture *background = m_BackgroundTexture;
	if(crashed) background = m_CrashBackgroundTexture;
	if(mode == eFull && !wideCockpit && background != nullptr)
	{
		background->draw();

		glBegin(GL_QUADS);
		glTexCoord2f(0, 0);
		glVertex2f(0, 0);
		glTexCoord2f(1, 0);
		glVertex2f(1, 0);
		glTexCoord2f(1, 1);
		glVertex2f(1, m_Info.background_hth);
		glTexCoord2f(0, 1);
		glVertex2f(0, m_Info.background_hth);
		glEnd();
	}

	//Analog meters. The gear is in the engine speed meter, or in the only one that there is
	bool hasRPM = m_Info.analog_rpm_pos.abs2() > 0.01, hasVel = m_Info.analog_vel_pos.abs2() > 0.01;
	CVector gearPos = mode == eFull ? m_Info.gear_pos : CVector(0.0, -0.37, 0.0);
	int gearNumber = theCar->m_Engine.m_Gear;
	CString gear = crashed ? CString("") : (gearNumber == 0 ? CString("R") : CString(gearNumber));
	const SUIColor amber(1.0, 0.76, 0.28), red(1.0, 0.42, 0.30), white(0.95, 0.95, 0.92);
	SUIColor gearColor = gearNumber == 0 ? red : amber;
	if(cockpit || wideCockpit) hasRPM = hasVel = false;
	if(hasVel)
	{
		SGauge g = {m_VelGaugeTex, m_Info.analog_vel_pos.x, m_Info.analog_vel_pos.y, m_Info.analog_vel_rad,
			m_Info.analog_vel_an0, m_Info.analog_vel_an1, theCar->m_Velocity.abs() / m_Info.analog_vel_max};
		if(mode != eFull) g.x = g.y = 0.1, g.radius = 0.07;
		//The old cars don't have a digital speedometer, but the meters next to the road do
		if(!hasRPM) drawGauge(g, w, gear, gearPos, gearColor);
		else drawGauge(g, w, mode != eFull && !crashed ? CString(int(3.6 * theCar->m_Velocity.abs())) : CString(""), CVector(0.0, -0.31, 0.0), white);
	}
	if(hasRPM)
	{
		float speed = theCar->m_Engine.m_MainAxisW * theCar->m_Engine.getGearRatio();
		SGauge g = {m_RPMGaugeTex, m_Info.analog_rpm_pos.x, m_Info.analog_rpm_pos.y, m_Info.analog_rpm_rad,
			m_Info.analog_rpm_an0, m_Info.analog_rpm_an1, speed / m_Info.analog_rpm_max};
		if(mode != eFull) g.x = 0.9, g.y = 0.1, g.radius = 0.07;
		drawGauge(g, w, gear, gearPos, gearColor);
	}

	//The steer
	if(mode == eFull && !wideCockpit && m_SteerTexture != nullptr)
	{
		float r = m_Info.steer_rad;

		glPushMatrix();
		glTranslatef(m_Info.steer_pos.x, m_Info.steer_pos.y, 0.0);
		glRotatef(-m_Info.steer_ang * theCar->m_DesiredSteering, 0.0, 0.0, 1.0);

		m_SteerTexture->draw();

		glBegin(GL_QUADS);
		glTexCoord2f(0, 0);
		glVertex2f(-r, -r);
		glTexCoord2f(1, 0);
		glVertex2f(r, -r);
		glTexCoord2f(1, 1);
		glVertex2f(r, r);
		glTexCoord2f(0, 1);
		glVertex2f(-r, r);
		glEnd();

		glPopMatrix();
	}

	glPopMatrix();

	//The message in the middle:
	CString message;
	float msgAlpha = 1.0;
	if(theObj->m_IncomingMessages.size() > 0)
	{
		//remove all messages but the last:
		if(theObj->m_IncomingMessages.size() > 1)
		{
			theObj->m_IncomingMessages[0] = theObj->m_IncomingMessages.back();
			theObj->m_IncomingMessages.resize(1); //delete all messages except the last
		}

		float racingTime = theWorld->m_LastTime;
		float msgAge = racingTime - theObj->m_IncomingMessages[0].m_SendTime;
		float maxAge = 1.0 + 0.1 * theObj->m_IncomingMessages[0].m_Message.length();
		float fadeAge = 1.0;

		/*
		printf("msg \"%s\" age = %.2f - %.2f = %.2f\n",
			theObj->m_IncomingMessages[0].m_Message.c_str(),
			racingTime, theObj->m_IncomingMessages[0].m_SendTime, msgAge);
		*/

		if(msgAge < maxAge)
		{
			message = theObj->m_IncomingMessages[0].m_Message;

			msgAge = msgAge - maxAge + fadeAge;
			if(msgAge > 0.0)
			{
				msgAlpha = 1.0 - msgAge / fadeAge;
			}
		}
		else
		{
			theObj->m_IncomingMessages.clear(); //also delete the last message
		}
	}

	float unit = getUnit(w, h);
	uiBegin();
	if(message.length() > 0)
	{
		//Long ones have to fit into a small window or split screen
		const float size = 34.0 * unit, width = uiTextWidth(message, size);
		drawShadowText(0.5 * w, 0.55 * h, width > 0.95 * w ? size * 0.95 * w / width : size, message, SUIColor(1, 1, 1, msgAlpha), eUICenter);
	}

	//The time, or how much of it is left
	float clock = theWorld->m_LastTime;
	SUIColor clockColor(1, 1, 1);
	if(theWorld->m_StuntMode)
	{
		clock = CRuleControl::getStuntTime() - (clock - theCar->m_RuleStatus.startTime);
		if(clock < 0.0 || theCar->m_RuleStatus.state > CCarRuleStatus::eRacing) clock = 0.0;
		if(clock < 10.0) clockColor = SUIColor(1.0, 0.45, 0.35);
	}
	if(theWorld->m_LastTime > 0.0)
		drawShadowText(m_ClockX, h - 24.0 * unit, 30.0 * unit, CString().fromTime(clock),
			clockColor, eUICenter);
	uiEnd();

	drawRaceStatus(w, h, theCar);
	drawDamage(w, h, theCar->m_RuleStatus);
	drawStunts(w, h, theCar);
	if(theCar->m_HasGhostDelta) drawGhostDelta(w, h, theCar->m_GhostDelta);

	if(m_GraphicWorld->m_DrawMap)
	{
		uiBegin();
		const bool left = m_GraphicWorld->m_MapLeft;
		const float width = 0.198 * w, x = left ? 0.01 * w : 0.99 * w, top = h - 10.0 * unit, first = left ? x : x - width;
		drawTrackMap(x, !left, full ? std::min(top, getFreeTop(w, h, first, first + width)) : top, width, 0.324 * h, theObj);
		uiEnd();
		glColor3f(1, 1, 1);
	}
}

float CDashboard::getUnit(unsigned int w, unsigned int h)
{
	float unit = h / 600.0;
	if(w / 800.0 < unit) unit = w / 800.0;
	return unit < 0.7f ? 0.7f : unit; //split screen
}

void CDashboard::drawShadowText(float x, float y, float size, const CString &text, const SUIColor &color, eUIAlign align)
{
	float offset = 1.0 + 0.04 * size;
	uiText(x + offset, y - offset, size, text, SUIColor(0, 0, 0, 0.5 * color.a), align);
	uiText(x, y, size, text, color, align);
}

void CDashboard::drawRaceStatus(unsigned int w, unsigned int h, const CCar *car)
{
	const CCar::SRace &race = car->m_Race;
	const float unit = getUnit(w, h), x = m_StatusX;
	const float y = m_StatusTop - 48.0 * unit;

	uiBegin();
	if(race.numCars > 1)
	{
		CString place = race.place, total = CString("/") + CString(race.numCars);
		SUIColor color = race.place == 1 ? SUIColor(1.0, 0.85, 0.2) : SUIColor(1, 1, 1);
		drawShadowText(x, y, 44.0 * unit, place, color, eUILeft);
		drawShadowText(x + uiTextWidth(place, 44.0 * unit) + 3.0 * unit, y - 7.0 * unit, 20.0 * unit, total,
			SUIColor(0.9, 0.9, 0.9), eUILeft);
	}

	float now = theWorld->m_LastTime - car->m_RuleStatus.startTime;
	bool racing = car->m_RuleStatus.state <= CCarRuleStatus::eRacing;
	if(race.split > 0 && now < race.splitTime + 4.0 && racing)
	{
		CString text = CString().format(_("Split %d: %s"), 80, race.split, CString().fromTime(race.splitTime).c_str());
		float size = 18.0 * unit, delta = 0.0;
		CString deltaText;
		if(race.hasSplitDelta)
		{
			delta = race.splitDelta;
			deltaText.format("  %+.2f", 40, delta);
		}
		float left = 0.5 * (w - uiTextWidth(text + deltaText, size)), top = h - 104.0 * unit;
		drawShadowText(left, top, size, text, SUIColor(1, 1, 1), eUILeft);
		drawShadowText(left + uiTextWidth(text, size), top, size, deltaText,
			delta <= 0.0 ? SUIColor(0.35, 1.0, 0.45) : SUIColor(1.0, 0.45, 0.35), eUILeft);
	}

	if(race.wrongWay && racing && fmodf(theWorld->m_LastTime, 0.8) < 0.55)
		drawShadowText(0.5 * w, 0.70 * h, 38.0 * unit, _("Wrong way!"), SUIColor(1.0, 0.25, 0.15), eUICenter);
	uiEnd();
}

void CDashboard::drawStunts(unsigned int w, unsigned int h, const CCar *car)
{
	const CCar::SStunts &s = car->m_Stunts;
	if(!theWorld->m_StuntMode && theMainConfig->getValue("simulation", "stunt_points") == "false") return;

	float unit = getUnit(w, h), now = theWorld->m_LastTime;
	uiBegin();
	if(theWorld->m_StuntMode || s.points > 0)
	{
		float x = m_StatusX, y = m_StatusTop - (car->m_Race.numCars > 1 ? 88.0 : 40.0) * unit;
		float size = theWorld->m_StuntMode ? 30.0 * unit : 18.0 * unit;
		CString points = s.points;
		drawShadowText(x, y, size, points, SUIColor(1.0, 0.85, 0.2), eUILeft);
		drawShadowText(x + uiTextWidth(points, size) + 6.0 * unit, y - 0.12 * size, 0.55 * size, _("points"),
			SUIColor(0.9, 0.9, 0.9), eUILeft);
	}

	//What is going on now, or the last stunt
	float age = now - s.lastTime;
	if(s.driftPoints > 0.0)
		drawShadowText(0.5 * w, 0.66 * h, 22.0 * unit,
			CStunts::getName(CCar::SStunts::eDrift) + "  " + CString(10 * int(0.1 * s.driftPoints)),
			SUIColor(0.55, 0.85, 1.0), eUICenter);
	else if(s.airTime > 0.5)
		drawShadowText(0.5 * w, 0.66 * h, 22.0 * unit, CString().format(_("%.1f s in the air"), 60, s.airTime),
			SUIColor(0.55, 0.85, 1.0), eUICenter);
	else if(s.lastType != CCar::SStunts::eNone && age >= 0.0 && age < 2.2)
	{
		float alpha = age < 1.6 ? 1.0 : (2.2 - age) / 0.6;
		float size = (age < 0.15 ? 26.0 + 60.0 * (0.15 - age) : 26.0) * unit;
		CString text = CStunts::getName(s.lastType);
		bool turns = s.lastType == CCar::SStunts::eAirRoll || s.lastType == CCar::SStunts::eFlip ||
			s.lastType == CCar::SStunts::eSpin;
		if(turns && s.lastValue > 1.5) text = text + " " + CString(int(s.lastValue)) + "x";
		drawShadowText(0.5 * w, 0.66 * h, size, text + "  +" + CString(s.lastPoints),
			SUIColor(1.0, 0.85, 0.2, alpha), eUICenter);
		if(s.combo > 1)
			drawShadowText(0.5 * w, 0.66 * h - 26.0 * unit, 17.0 * unit, CString().format(_("Combination x%d"), 60, s.combo),
				SUIColor(1.0, 0.6, 0.3, alpha), eUICenter);
	}
	uiEnd();
}

void CDashboard::drawDamage(unsigned int w, unsigned int h, const CCarRuleStatus &status)
{
	bool crashed = status.state == CCarRuleStatus::eCrashed;

	//Without damage, only show it if it can appear bit by bit
	bool gradual = status.m_DamageModel != nullptr &&
		status.m_DamageModel->wreckSpeed > status.m_DamageModel->minSpeed;
	if(!gradual && !crashed && status.m_Damage <= 0.0) return;

	float unit = getUnit(w, h);

	float barW = 130.0 * unit, barH = 9.0 * unit, border = 2.0 * unit;
	float x = m_ClockX - 0.5 * barW, y = h - 68.0 * unit;

	//From green via yellow to red
	float damage = status.m_Damage < 1.0 ? status.m_Damage : 1.0;
	SUIColor color(damage < 0.5 ? 2.0 * damage : 1.0, damage < 0.5 ? 0.8 : 1.6 * (1.0 - damage), 0.1);

	uiBegin();
	uiRoundRect(x - border, y - border, barW + 2.0 * border, barH + 2.0 * border, barH,
		SUIColor(0.0, 0.0, 0.0, 0.55));
	uiRoundRect(x, y, barW * damage, barH, barH, color);
	uiText(m_ClockX, y + barH + 9.0 * unit, 11.0 * unit, _("Damage"), SUIColor(1.0, 1.0, 1.0, 0.9), eUICenter);
	if(crashed)
		uiText(0.5 * w, y - 24.0 * unit, 26.0 * unit, _("Wrecked!"), SUIColor(1.0, 0.25, 0.15), eUICenter);
	uiEnd();
}

void CDashboard::drawGhostDelta(unsigned int w, unsigned int h, float delta)
{
	float unit = getUnit(w, h);

	CString text;
	text.format("%s %+.2f", 80, _("Ghost"), delta);
	SUIColor color = delta <= 0.0 ? SUIColor(0.35, 1.0, 0.45) : SUIColor(1.0, 0.45, 0.35);

	//To the left of the time
	float size = 15.0 * unit, width = uiTextWidth(text, size) + 16.0 * unit;
	float x = std::max(m_ClockX - 90.0f * unit - width, m_GraphicWorld->m_MapLeft ? 0.235f * w : 0.0f), y = h - 24.0 * unit;
	if(x + width > m_ClockX - 60.0f * unit) //no space there next to a mirror, so below the damage
	{
		x = m_ClockX - 0.5 * width;
		y = h - 86.0 * unit;
	}
	uiBegin();
	uiRoundRect(x, y - 0.8 * size, width, 1.6 * size, 5.0 * unit, SUIColor(0.0, 0.0, 0.0, 0.45));
	uiText(x + 0.5 * width, y, size, text, color, eUICenter);
	uiEnd();
}
