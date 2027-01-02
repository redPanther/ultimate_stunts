/***************************************************************************
                          messageline.cpp  -  One line for everything that is good to know, but not urgent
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

#include "car.h"
#include "messageline.h"
#include "translate.h"
#include "usmisc.h"
#include "world.h"

#define SPLIT_TIME 4.0 //s
#define FADE_IN 0.2 //s
#define FADE_OUT 0.4 //s
#define MAX_MESSAGES 3 //more of them would be too late

static const SUIColor white(1, 1, 1), grey(0.78, 0.81, 0.84), green(0.35, 1.0, 0.45), red(1.0, 0.45, 0.35), blue(0.45, 0.85, 1.0);

void CMessageLine::update(const CCar &car, float dt, SSong *song)
{
	const float now = theWorld->m_LastTime;
	if(int(car.getMovObjID()) != m_Car || now < m_Time) //another car, or back in time
	{
		*this = CMessageLine();
		m_Car = car.getMovObjID();
	}
	m_Time = now;

	const float known = m_Newest;
	for(const CChatMessage &m : car.m_IncomingMessages)
	{
		if(!m.m_IsMinor || m.m_SendTime <= known || fabs(now - m.m_SendTime) > 5.0) continue;
		m_Newest = std::max(m_Newest, m.m_SendTime);
		m_Messages.push_back({m.m_Message, 2.0f + 0.05f * m.m_Message.length()});
		if(m_Messages.size() > MAX_MESSAGES) m_Messages.pop_front();
	}
	if(m_Kind == eMessage && !m_Messages.empty())
	{
		m_Messages.front().seconds -= dt;
		if(m_Messages.front().seconds <= 0.0)
		{
			m_Messages.pop_front();
			m_Kind = eNothing; //the next one fades in
		}
	}
	if(m_Kind == eSong && song != nullptr) song->seconds -= dt;

	const CCar::SRace &race = car.m_Race;
	const float splitLeft = race.splitTime + SPLIT_TIME - (now - car.m_RuleStatus.startTime);
	eKind kind = eNothing;
	std::vector<SPart> parts;
	if(!m_Messages.empty())
	{
		kind = eMessage;
		parts.push_back({m_Messages.front().text, white});
		m_Left = m_Messages.front().seconds;
	}
	else if(race.split > 0 && splitLeft > 0.0 && splitLeft < SPLIT_TIME + 1.0 && car.m_RuleStatus.state <= CCarRuleStatus::eRacing)
	{
		kind = eSplit;
		parts.push_back({CString().format(_("Split %d: %s"), 80, race.split, CString().fromTime(race.splitTime).c_str()), white});
		if(race.hasSplitDelta) parts.push_back({CString().format("%+.2f", 40, race.splitDelta), race.splitDelta <= 0.0 ? green : red});
		m_Left = splitLeft;
	}
	else if(song != nullptr && song->seconds > 0.0)
	{
		kind = eSong;
		parts.push_back({song->info.title, white});
		if(song->info.artist != "") parts.push_back({song->info.artist, grey});
		m_Left = song->seconds;
	}
	m_Age = kind == m_Kind ? m_Age + dt : 0.0;
	m_Kind = kind;
	m_Parts = parts;
}

CString CMessageLine::getText() const
{
	CString ret;
	for(const SPart &p : m_Parts) ret += (ret == "" ? p.text : CString("  ") + p.text);
	return ret;
}

void CMessageLine::draw(float middle, float top, float belowTop, float maxWidth, float unit) const
{
	if(m_Kind == eNothing) return;
	const float alpha = std::clamp(std::min(m_Age / (float)FADE_IN, m_Left / (float)FADE_OUT), 0.0f, 1.0f);
	const float border = 11.0 * unit, gap = 10.0 * unit;
	float size = 15.0 * unit, icon = m_Kind == eSong ? 18.0 * unit : 0.0;
	auto getWidth = [&]()
	{
		float width = icon + (m_Parts.size() - 1) * gap;
		for(const SPart &p : m_Parts) width += uiTextWidth(p.text, size);
		return width;
	};
	float width = getWidth();
	if(width + 2.0 * border > maxWidth)
	{
		//There is more space below the signs beside the clock
		top = std::min(top, belowTop);
		const float most = 300.0 * unit;
		if(width > most)
		{
			size *= std::max(0.7f, most / width);
			width = std::min(getWidth(), most);
		}
	}

	const float height = 25.0 * unit, y = top - 0.5 * height;
	float x = middle - 0.5 * width;
	uiBegin();
	uiRoundRect(x - border, top - height, width + 2.0 * border, height, 6.0 * unit, SUIColor(0.05, 0.08, 0.12, 0.60 * alpha));
	if(icon > 0.0)
	{
		const SUIColor color(blue.r, blue.g, blue.b, alpha);
		const float r = 2.8 * unit, nx = x + 1.0 * unit, ny = y - 7.0 * unit, stem = nx + 2.0 * r;
		uiRoundRect(nx, ny, 2.0 * r, 1.7 * r, r, color);
		uiRoundRect(stem - 1.3 * unit, ny + 0.8 * r, 1.3 * unit, 12.0 * unit, 0.0, color);
		uiPolygon({stem, ny + 0.8f * r + 12.0f * unit, stem + 5.0f * unit, ny + 0.8f * r + 8.0f * unit, stem + 5.0f * unit, ny + 0.8f * r + 5.0f * unit, stem, ny + 0.8f * r + 8.5f * unit}, color);
		x += icon;
	}
	float left = width - icon - (m_Parts.size() - 1) * gap;
	for(const SPart &p : m_Parts)
	{
		const float w = std::min(left, uiTextWidth(p.text, size));
		uiTextFit(x, y, size, p.text, SUIColor(p.color.r, p.color.g, p.color.b, alpha), w + 1.0, eUILeft);
		x += w + gap;
		left -= w;
	}
	uiEnd();
}
