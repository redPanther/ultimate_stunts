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
		if(m_Icons[i].ID == m_Active)
			uiRoundRect(x - 2.5 * u, y - 2.5 * u, w + 5.0 * u, h + 5.0 * u, 8.0 * u, uiHighlightColor);
		uiRoundRect(x, y, w, h, 6.0 * u, selected ? uiAccentColor : uiControlColor);

		float labelH = m_ShowLabels ? 14.0 * u : 0.0;
		float size = h - labelH - 8.0 * u;
		float cx = x + 0.5 * w, cy = y + labelH + 0.5 * (h - labelH);
		if(m_Icons[i].ID == CIconList::eTestDrive)
			uiArrow(cx, cy, 0.55 * size, SUIColor(0.35, 0.95, 0.45));
		else if(m_Icons[i].ID == CIconList::eRaise || m_Icons[i].ID == CIconList::eLower)
		{
			//A hill or a hollow, and an arrow
			const bool raise = m_Icons[i].ID == CIconList::eRaise;
			const float s = 0.5 * size, up = raise ? 1.0 : -1.0, ay = cy + (raise ? 0.55 : 0.35) * s;
			const SUIColor grass(0.35, 0.68, 0.22), yellow(1.0, 0.82, 0.20);
			if(raise)
				uiPolygon({cx - s, cy - 0.9f * s, cx + s, cy - 0.9f * s, cx + 0.45f * s, cy - 0.15f * s, cx - 0.45f * s, cy - 0.15f * s}, grass);
			else
			{
				uiPolygon({cx - s, cy - 0.9f * s, cx - 0.4f * s, cy - 0.9f * s, cx - 0.4f * s, cy - 0.7f * s, cx - s, cy - 0.15f * s}, grass);
				uiPolygon({cx + 0.4f * s, cy - 0.9f * s, cx + s, cy - 0.9f * s, cx + s, cy - 0.15f * s, cx + 0.4f * s, cy - 0.7f * s}, grass);
				uiRoundRect(cx - 0.45 * s, cy - 0.9 * s, 0.9 * s, 0.2 * s, 0.0, grass);
			}
			uiRoundRect(cx - 0.13 * s, ay - 0.45 * s, 0.26 * s, 0.6 * s, 0.0, yellow);
			const float tip = ay + up * 0.45f * s, base = ay + up * 0.02f * s;
			if(raise) uiPolygon({cx - 0.4f * s, base, cx + 0.4f * s, base, cx, tip}, yellow);
			else uiPolygon({cx + 0.4f * s, base - 0.2f * s, cx - 0.4f * s, base - 0.2f * s, cx, tip - 0.2f * s}, yellow);
		}
		else if(m_Icons[i].ID == CIconList::eGrid || m_Icons[i].ID == CIconList::eTopView)
		{
			//A piece of land with lines, or a map with a road
			const float s = 0.42 * size;
			const bool grid = m_Icons[i].ID == CIconList::eGrid;
			uiRoundRect(cx - s, cy - s, 2.0 * s, 2.0 * s, 0.1 * s, SUIColor(0.30, 0.60, 0.22));
			const SUIColor color = grid ? SUIColor(0.92, 0.96, 1.0) : SUIColor(0.25, 0.27, 0.30);
			const float thick = (grid ? 0.12 : 0.42) * s;
			for(float pos : grid ? std::vector<float>{-0.34, 0.34} : std::vector<float>{-0.3})
			{
				uiRoundRect(cx - s, cy + pos * s - 0.5 * thick, 2.0 * s, thick, 0.0, color);
				uiRoundRect(cx + (grid ? pos : -pos) * s - 0.5 * thick, cy - s, thick, 2.0 * s, 0.0, color);
			}
		}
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
			uiTextFit(cx, y + 10.0 * u, 9.5 * u, m_Icons[i].label, uiTextColor, w - 4.0 * u, eUICenter);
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
