/***************************************************************************
                          menu.cpp  -  A menu GUI element
                             -------------------
    begin                : do dec 16 2004
    copyright            : (C) 2004 by CJP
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

#include "usgl.h"
#include <cstdio>
#include "SDL.h"

#include "menu.h"
#include "uidraw.h"

CMenu::CMenu()
{
	m_Selected = 0;
	m_AlignLeft = false;
	m_Selectable = true;
}

CMenu::~CMenu()
{
}

int CMenu::onKeyPress(int key)
{
	if(key == SDLK_DOWN)
	{
		if(m_Selected < m_Lines.size() - 1)
		{
			m_Selected++;
		}
		else
		{
			m_Selected = 0;
		}
	}

	if(key == SDLK_UP)
	{
		if(m_Selected > 0)
		{
			m_Selected--;
		}
		else
		{
			m_Selected = m_Lines.size() - 1;
		}
	}

	if(key == SDLK_RETURN) return WIDGET_QUIT;
	if(key == SDLK_ESCAPE) return WIDGET_CANCELLED | WIDGET_QUIT;

	return WIDGET_REDRAW;
}

int CMenu::getRowHeight()
{
	return int(31.0 * uiUnit());
}

int CMenu::getdy()
{
	if(m_Lines.size() == 0) return 1;

	int dy_resizable = m_H / m_Lines.size();

	if(dy_resizable > getRowHeight()) return getRowHeight();

	return dy_resizable;
}

int CMenu::onMouseMove(int /*x*/, int y, unsigned int /*buttons*/)
{
	int numl = m_Lines.size();
	int yrel = int(float(m_Y + m_H - y) / getdy());

	if(yrel < numl && yrel >= 0)
	{
		int s = yrel;
		if(s < 0) s = 0;
		if(s >= numl) s = numl - 1;

		m_Selected = s;
		return WIDGET_REDRAW;
	}

	return 0;
}

int CMenu::onMouseClick(int x, int y, unsigned int buttons)
{
	CMenu::onMouseMove(x, y, buttons);

	if(buttons == SDL_BUTTON_LEFT)
		return WIDGET_QUIT;

	return 0;
}

void CMenu::drawLine(const CString &line, float middle, float height, float width, bool selected)
{
	float u = uiUnit(), margin = 12.0 * u, size = 14.0 * u;
	if(size > 0.7 * height) size = 0.7 * height;

	if(selected)
		uiRoundRect(3.0 * u, middle - 0.5 * height + 1.0 * u, width - 6.0 * u, height - 2.0 * u, 6.0 * u, uiAccentColor);

	std::vector<CString> parts;
	CString rest = line;
	for(int pos = rest.inStr('\t'); pos >= 0; pos = rest.inStr('\t'))
	{
		parts.push_back(rest.mid(0, pos));
		rest = rest.mid(pos + 1);
	}
	parts.push_back(rest);

	if(parts.size() == 1 && !m_AlignLeft)
	{
		uiText(0.5 * width, middle, size, line, uiTextColor, eUICenter);
		return;
	}

	//Long texts get smaller or shorter, so that they never overlap
	const float inside = width - 2.0 * margin, gap = 0.6 * size;
	for(unsigned int i = 0; i < parts.size(); i++)
	{
		if(i < m_Columns.size())
		{
			float end = i + 1 < parts.size() && i + 1 < m_Columns.size() ? m_Columns[i + 1] * inside - gap : inside;
			uiTextFit(margin + m_Columns[i] * inside, middle, size, parts[i], uiTextColor, end - m_Columns[i] * inside);
		}
		else if(i == 0)
			uiTextFit(margin, middle, size, parts[i], uiTextColor, inside);
		else
			uiTextFit(width - margin, middle, 0.9 * size, parts[i], selected ? uiTextColor : uiDimTextColor,
				m_Columns.empty() ? inside - uiTextWidth(parts[0], size) - gap : inside, eUIRight);
	}
}

int CMenu::onRedraw()
{
	enterArea();
	if(m_Lines.size() == 0) return 0; //we're ready then

	int dy = getdy();
	uiBegin();
	float height = dy * m_Lines.size() + 4.0 * uiUnit();
	if(height > m_H) height = m_H;
	uiRoundRect(0, m_H - height, m_W, height, 8.0 * uiUnit(), uiPanelColor);

	float width = m_RequestH > m_H ? m_W - 18 : m_W; //scrollbar
	for(unsigned int i = 0; i < m_Lines.size(); i++)
		drawLine(m_Lines[i], m_H - 2.0 * uiUnit() - (i + 0.5) * dy, dy, width, i == m_Selected && m_Selectable);
	uiEnd();
	return 0;
}
