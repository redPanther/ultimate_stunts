/***************************************************************************
                          pausepanel.cpp  -  The buttons for looking at a race during a pause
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

#include "car.h"
#include "pausepanel.h"
#include "translate.h"
#include "uidraw.h"
#include "usgl.h"
#include "usmacros.h"
#include "winsystem.h"
#include "world.h"

#define FAST 5.0 //times the normal speed

void CPausePanel::open(float time, float end, bool replay)
{
	m_Time = time;
	m_End = std::max(end, 0.1f);
	m_Replay = replay;
	m_Speed = 0.0;
	m_Moved = m_Dragging = false;
	m_Selected = eGoOn;
	bool down;
	theWinSystem->getMouse(m_MouseX, m_MouseY, down);
	m_WasDown = down;
}

CPausePanel::SArea CPausePanel::getPanel() const
{
	float u = uiUnit(), w = 760.0 * u, h = 142.0 * u;
	return {0.5f * (theWinSystem->getWidth() - w), 14.0f * u, w, h};
}

float CPausePanel::getHeight()
{
	return 156.0 * uiUnit() / theWinSystem->getHeight();
}

CPausePanel::SArea CPausePanel::getArea(int button) const
{
	const float u = uiUnit();
	SArea p = getPanel();
	const float left = p.x + 176.0 * u, right = p.x + p.w - 16.0 * u, y = p.y + 22.0 * u, h = 32.0 * u, gap = 5.0 * u, small = 40.0 * u;
	if(button == eTimeLine) return {left, y + h + 14.0f * u, right - left, 20.0f * u};
	if(button <= eToEnd) return {left + button * (small + gap), y, small, h};

	//The rest of the row
	float x = left + 5.0 * (small + gap) + 8.0 * u, w = (right - x - 2.0 * gap) / 3.0;
	return {x + (button - eChangeCamera) * (w + gap), y, w, h};
}

void CPausePanel::setTime(float time)
{
	m_Time = std::clamp(time, 0.0f, m_End);
	m_Moved = true;
}

CPausePanel::eAction CPausePanel::press(int button)
{
	switch(button)
	{
		case eToStart:
			setTime(0.0);
			m_Speed = 0.0;
			break;
		case eRewind: m_Speed = m_Speed == -FAST ? 0.0 : -FAST; break;
		case ePlay:
			if(m_Speed == 0.0 && isAtEnd()) setTime(0.0);
			m_Speed = m_Speed == 0.0 ? 1.0 : 0.0;
			break;
		case eForward: m_Speed = m_Speed == FAST ? 0.0 : FAST; break;
		case eToEnd:
			setTime(m_End);
			m_Speed = 0.0;
			break;
		case eChangeCamera: return eCamera;
		case eGoOn: return eContinue;
		case eLeave: return eStop;
	}
	return eNothing;
}

CPausePanel::eAction CPausePanel::update(CWinSystem &winsys, float dt)
{
	eAction ret = eNothing;

	//Keys and gamepads
	if(winsys.menuKeyWasPressed(SDLK_UP)) m_Selected = eTimeLine;
	if(winsys.menuKeyWasPressed(SDLK_DOWN) && m_Selected == eTimeLine) m_Selected = ePlay;
	bool left = winsys.menuKeyWasPressed(SDLK_LEFT), right = winsys.menuKeyWasPressed(SDLK_RIGHT);
	if(m_Selected == eTimeLine)
	{
		float direction = float(winsys.menuKeyIsDown(SDLK_RIGHT)) - float(winsys.menuKeyIsDown(SDLK_LEFT));
		if(direction != 0.0)
		{
			setTime(m_Time + 6.0 * direction * dt);
			m_Speed = 0.0;
		}
	}
	else
	{
		if(left) m_Selected = (m_Selected + eNumButtons - 1) % eNumButtons;
		if(right) m_Selected = (m_Selected + 1) % eNumButtons;
	}
	if(winsys.menuKeyWasPressed(SDLK_PAGEUP)) setTime(m_Time - 5.0);
	if(winsys.menuKeyWasPressed(SDLK_PAGEDOWN)) setTime(m_Time + 5.0);
	if(winsys.menuKeyWasPressed(SDLK_RETURN)) ret = press(m_Selected == eTimeLine ? int(ePlay) : m_Selected);
	if(winsys.menuKeyWasPressed(' ')) press(ePlay);
	if(winsys.menuKeyWasPressed(SDLK_ESCAPE)) ret = eContinue;

	//Mouse
	int x, y;
	bool down;
	winsys.getMouse(x, y, down);
	bool clicked = winsys.mouseWasClicked();
	if(x != m_MouseX || y != m_MouseY || clicked)
		for(int i = 0; i <= eTimeLine; i++)
			if(getArea(i).contains(x, y)) m_Selected = i;
	m_MouseX = x;
	m_MouseY = y;

	SArea line = getArea(eTimeLine);
	if(down && !m_WasDown && line.contains(x, y)) m_Dragging = true;
	if(m_Dragging && down)
	{
		setTime(m_End * (x - line.x) / line.w);
		m_Speed = 0.0;
	}
	else if(clicked && line.contains(x, y)) //pressed and released between two pictures
	{
		setTime(m_End * (x - line.x) / line.w);
		m_Speed = 0.0;
	}
	else if(clicked && !m_Dragging)
		for(int i = 0; i < eNumButtons; i++)
			if(getArea(i).contains(x, y)) ret = press(i);
	if(!down) m_Dragging = false;
	m_WasDown = down;

	if(m_Speed != 0.0)
	{
		setTime(m_Time + m_Speed * dt);
		if((m_Speed > 0.0 && m_Time >= m_End) || (m_Speed < 0.0 && m_Time <= 0.0)) m_Speed = 0.0;
	}
	return ret;
}

void CPausePanel::drawMap(const SArea &a, const CCar *car) const
{
	const float u = uiUnit();
	const CTrack *track = theWorld->getTrack();
	float minX = 1e6, maxX = -1e6, minZ = 1e6, maxZ = -1e6;
	for(const CTrack::CRoute &route : track->m_Routes)
		for(const CTrack::CCheckpoint &c : route)
		{
			minX = std::min(minX, float(c.x));
			maxX = std::max(maxX, float(c.x));
			minZ = std::min(minZ, float(c.z));
			maxZ = std::max(maxZ, float(c.z));
		}
	if(maxX < minX) return;

	uiRoundRect(a.x, a.y, a.w, a.h, 6.0 * u, SUIColor(0.10, 0.24, 0.16, 0.95));
	float scale = std::min((a.w - 18.0f * u) / (maxX - minX + 0.1f), (a.h - 18.0f * u) / (maxZ - minZ + 0.1f));
	auto toX = [&](float x)
	{ return a.x + 0.5f * a.w + scale * (x - 0.5f * (minX + maxX)); };
	auto toY = [&](float z)
	{ return a.y + 0.5f * a.h - scale * (z - 0.5f * (minZ + maxZ)); };

	glBindTexture(GL_TEXTURE_2D, 0);
	glLineWidth(std::max(1.0f, 2.2f * u));
	glColor4f(0.80, 0.84, 0.80, 1.0);
	for(const CTrack::CRoute &route : track->m_Routes)
	{
		glBegin(GL_LINE_STRIP);
		for(const CTrack::CCheckpoint &c : route) glVertex2f(toX(c.x), toY(c.z));
		glEnd();
	}
	glLineWidth(1.0);

	//The own car last, on top of the others
	for(int pass = 0; pass < 2; pass++)
		for(unsigned int i = 0; i < theWorld->getNumObjects(CDataObject::eMovingObject); i++)
		{
			const CMovingObject *mo = theWorld->getMovingObject(i);
			if(mo->m_Ghost || (mo == car) != (pass == 1)) continue;
			float s = (pass == 1 ? 10.0 : 7.0) * u;
			uiRoundRect(toX(mo->m_Position.x / TILESIZE) - 0.5 * s, toY(mo->m_Position.z / TILESIZE) - 0.5 * s, s, s, s,
				pass == 1 ? SUIColor(1.0, 0.25, 0.18) : SUIColor(0.35, 0.65, 1.0));
		}
}

//The usual pictures of a recorder
static void drawSymbol(int button, float x, float y, float s, bool playing, const SUIColor &color)
{
	auto bar = [&](float bx)
	{ uiRoundRect(bx - 0.09 * s, y - 0.42 * s, 0.18 * s, 0.84 * s, 0.0, color); };
	switch(button)
	{
		case 0:
			bar(x - 0.45 * s);
			uiArrow(x + 0.1 * s, y, -0.85 * s, color);
			break;
		case 1:
			uiArrow(x - 0.32 * s, y, -0.75 * s, color);
			uiArrow(x + 0.28 * s, y, -0.75 * s, color);
			break;
		case 2:
			if(playing)
			{
				bar(x - 0.2 * s);
				bar(x + 0.2 * s);
			}
			else
				uiArrow(x, y, s, color);
			break;
		case 3:
			uiArrow(x - 0.28 * s, y, 0.75 * s, color);
			uiArrow(x + 0.32 * s, y, 0.75 * s, color);
			break;
		case 4:
			uiArrow(x - 0.1 * s, y, 0.85 * s, color);
			bar(x + 0.45 * s);
			break;
	}
}

void CPausePanel::draw(const CCar *car) const
{
	const float u = uiUnit();
	const SArea p = getPanel();

	uiBeginOverlay();
	uiRoundRect(p.x - 2.0 * u, p.y - 2.0 * u, p.w + 4.0 * u, p.h + 4.0 * u, 12.0 * u, SUIColor(0.45, 0.52, 0.62, 0.6));
	uiRoundRect(p.x, p.y, p.w, p.h, 11.0 * u, SUIColor(0.03, 0.06, 0.11, 0.93));
	uiHazardStripes(p.x + 12.0 * u, p.y + p.h - 6.0 * u, p.w - 24.0 * u, 4.0 * u);

	drawMap({p.x + 12.0f * u, p.y + 12.0f * u, 150.0f * u, p.h - 26.0f * u}, car);

	SArea line = getArea(eTimeLine);
	float top = line.y + line.h + 15.0 * u;
	CString name = car->m_DriverName == "" ? car->m_CarName : car->m_DriverName + "  \267  " + car->m_CarName;
	CString time = CString().fromTime(m_Time) + " / " + CString().fromTime(m_End);
	uiText(line.x + line.w, top, 14.0 * u, time, uiHighlightColor, eUIRight);
	uiTextFit(line.x, top, 14.0 * u, name, uiTextColor, line.w - uiTextWidth(time, 14.0 * u) - 16.0 * u);

	//The time line
	float bar = 7.0 * u, y = line.y + 0.5 * line.h, part = m_Time / m_End, knob = (m_Selected == eTimeLine ? 20.0 : 15.0) * u;
	uiRoundRect(line.x, y - 0.5 * bar, line.w, bar, bar, uiControlColor);
	uiRoundRect(line.x, y - 0.5 * bar, std::max(bar, part * line.w), bar, bar, uiAccentColor);
	uiRoundRect(line.x + part * line.w - 0.5 * knob, y - 0.5 * knob, knob, knob, knob, m_Selected == eTimeLine ? uiHighlightColor : uiTextColor);

	for(int i = 0; i < eNumButtons; i++)
	{
		SArea a = getArea(i);
		bool active = (i == eRewind && m_Speed < 0.0) || (i == ePlay && m_Speed == 1.0) || (i == eForward && m_Speed > 1.0);
		uiRoundRect(a.x, a.y, a.w, a.h, 6.0 * u, i == m_Selected ? uiAccentColor : (active ? uiSelectedColor : uiControlColor));
		if(i <= eToEnd)
			drawSymbol(i, a.x + 0.5 * a.w, a.y + 0.5 * a.h, 15.0 * u, m_Speed == 1.0, active ? uiHighlightColor : uiTextColor);
		else
		{
			CString label = i == eChangeCamera ? _("Camera") : (i == eGoOn ? _("Continue") : (m_Replay ? _("Close") : _("End the race")));
			uiTextFit(a.x + 0.5 * a.w, a.y + 0.5 * a.h, 13.0 * u, label, uiTextColor, a.w - 10.0 * u, eUICenter);
		}
	}
	uiEndOverlay();
}
