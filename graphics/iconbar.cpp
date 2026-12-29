/***************************************************************************
                          iconbar.cpp  -  A toolbar with icons
                             -------------------
    begin                : za jun 9 2007
    copyright            : (C) 2007 by CJP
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
#include <cstdio>
#include "usgl.h"

#include "iconbar.h"
#include "uidraw.h"

CIconBar::CIconBar() : CWidget()
{
	m_Selected = CIconList::eNone;

	//Load the icon list if necessary
	if(theIconList == nullptr)
		theIconList = new CIconList;
}


CIconBar::~CIconBar()
{
}

void CIconBar::getArea(unsigned int icon, float &x, float &y, float &w, float &h) const
{
	float u = uiUnit(), gap = 4.0 * u;
	h = m_H - 2.0 * gap;
	if(h > 52.0 * u) h = 52.0 * u;
	w = m_ShowLabels ? 68.0 * u : h;

	//Everything must fit
	float total = 0.0;
	for(const SIcon &i : m_Icons) total += i.xpos - int(i.xpos) + 1.0;
	if(total * (w + gap) > m_W - gap) w = (m_W - gap) / total - gap;

	float left = gap;
	for(unsigned int i = 0; i <= icon; i++)
	{
		//A distance of more than 2 starts a new group
		if(m_Icons[i].xpos > 2.0) left += 0.35 * w;
		if(i > 0) left += w + gap;
	}
	x = left;
	y = 0.5 * (m_H - h);
}

int CIconBar::onRedraw()
{
	enterArea();
	uiBegin();
	uiRoundRect(0, 0, m_W, m_H, 0, SUIColor(0.03, 0.06, 0.12));
	for(unsigned int i = 0; i < m_Icons.size(); i++)
	{
		float x, y, w, h, u = uiUnit();
		getArea(i, x, y, w, h);
		bool selected = m_Icons[i].ID == m_Selected;
		uiRoundRect(x, y, w, h, 6.0 * u, selected ? uiAccentColor : uiControlColor);

		float labelH = m_ShowLabels ? 14.0 * u : 0.0;
		float size = h - labelH - 8.0 * u;
		float cx = x + 0.5 * w, cy = y + labelH + 0.5 * (h - labelH);
		if(m_Icons[i].ID == CIconList::eTestDrive)
			uiArrow(cx, cy, 0.55 * size, SUIColor(0.35, 0.95, 0.45));
		else if(m_Icons[i].ID == CIconList::eNew)
		{
			//An empty sheet with a plus
			const float s = 0.9 * size, thick = 0.14 * s, length = 0.5 * s;
			uiRoundRect(cx - 0.39 * s, cy - 0.5 * s, 0.78 * s, s, 0.1 * s, SUIColor(0.94, 0.96, 1.0));
			uiRoundRect(cx - 0.5 * length, cy - 0.5 * thick, length, thick, 0.0, SUIColor(0.05, 0.60, 0.20));
			uiRoundRect(cx - 0.5 * thick, cy - 0.5 * length, thick, length, 0.0, SUIColor(0.05, 0.60, 0.20));
		}
		else
		{
			glPushMatrix();
			glTranslatef(cx, cy, 0);
			glScalef(size / 32.0, size / 32.0, 1.0);
			glColor3f(1, 1, 1);
			theIconList->enable();
			theIconList->draw(m_Icons[i].ID);
			theIconList->disable();
			glPopMatrix();
		}
		if(m_ShowLabels)
			uiText(cx, y + 10.0 * u, 9.5 * u, m_Icons[i].label, uiTextColor, eUICenter);
	}
	uiEnd();
	return 0;
}

int CIconBar::onMouseMove(int x, int y, unsigned int /*buttons*/)
{
	CIconList::eIconID sel = CIconList::eNone;
	CString description;
	for(unsigned int i = 0; i < m_Icons.size(); i++)
	{
		float ix, iy, iw, ih;
		getArea(i, ix, iy, iw, ih);
		if(x < m_X + ix || x > m_X + ix + iw || y < m_Y + iy || y > m_Y + iy + ih) continue;
		sel = m_Icons[i].ID;
		description = m_Icons[i].description;
	}
	if(sel == m_Selected) return 0;

	m_Selected = sel;
	m_Description = description;
	return WIDGET_REDRAW;
}

int CIconBar::onMouseClick(int x, int y, unsigned int buttons)
{
	int ret = onMouseMove(x, y, buttons);

	if(m_Selected == CIconList::eNone) return ret;

	return ret | WIDGET_QUIT;
}
