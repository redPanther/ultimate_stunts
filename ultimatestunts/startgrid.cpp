/***************************************************************************
                          startgrid.cpp  -  Who takes part in the next race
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

#include "startgrid.h"
#include "translate.h"

#define NUM_BUTTONS 6 //the last one starts the race
#define ROW_HEIGHT 47.0

static const SUIColor white(1, 1, 1), yellow(1.0, 0.76, 0.08), dark(0.07, 0.08, 0.10), panel(0.12, 0.16, 0.24, 0.92);

void CStartGrid::open(bool drivers)
{
	m_Drivers = drivers;
	m_Focus = eList;
	m_Row = m_First = 0;
	m_Place = 1;
	m_Button = NUM_BUTTONS - 1;
}

std::vector<int> CStartGrid::getRows() const
{
	std::vector<int> ret;
	for(unsigned int i = 0; i < m_People.size(); i++)
		if(m_People[i].human == m_Drivers) ret.push_back(i);
	ret.push_back(-1);
	return ret;
}

const CStartGrid::SPerson *CStartGrid::findPlace(int place, int *number) const
{
	for(unsigned int i = 0; i < m_People.size(); i++)
		if(m_People[i].place == place)
		{
			if(number != nullptr) *number = i;
			return &m_People[i];
		}
	return nullptr;
}

/*
----------------------------------------
   LAYOUT
----------------------------------------
*/

CStartGrid::SArea CStartGrid::getList() const
{
	const float u = uiUnit(), margin = 14.0 * u;
	return {margin, 86.0f * u, std::min(0.44f * m_W, 400.0f * u) - margin, m_H - 144.0f * u};
}

CStartGrid::SArea CStartGrid::getRoad() const
{
	const float u = uiUnit();
	const SArea l = getList();
	const float x = l.x + l.w + 12.0 * u;
	return {x, l.y, m_W - 14.0f * u - x, l.h};
}

CStartGrid::SArea CStartGrid::getTab(int i) const
{
	const float u = uiUnit(), gap = 6.0 * u;
	const SArea l = getList();
	const float w = 0.5 * (l.w - 3.0 * gap);
	return {l.x + gap + i * (w + gap), l.y + l.h - 34.0f * u, w, 28.0f * u};
}

int CStartGrid::getNumVisible() const
{
	return std::max(1, int((getList().h - 44.0 * uiUnit()) / (ROW_HEIGHT * uiUnit())));
}

CStartGrid::SArea CStartGrid::getRow(int i) const
{
	const float u = uiUnit();
	const SArea l = getList();
	return {l.x + 6.0f * u, l.y + l.h - 40.0f * u - (i - m_First + 1) * float(ROW_HEIGHT) * u + 2.0f * u, l.w - 12.0f * u, float(ROW_HEIGHT - 4.0) * u};
}

CStartGrid::SArea CStartGrid::getPencil(int i) const
{
	const float u = uiUnit();
	const SArea r = getRow(i);
	return {r.x + r.w - 92.0f * u, r.y + 9.0f * u, 62.0f * u, r.h - 18.0f * u};
}

//Two columns, and the right one is a bit behind, as on a real track
CStartGrid::SArea CStartGrid::getSlot(int place) const
{
	const float u = uiUnit();
	const SArea r = getRoad();
	const float w = std::min(0.40f * r.w, 190.0f * u), top = r.y + r.h - 56.0 * u, step = (r.h - 62.0f * u) / 3.0f;
	const float h = std::min(0.70f * step, 96.0f * u), middle = r.x + 0.5 * r.w, gap = 0.035 * r.w;
	const int column = (place - 1) % 2, row = (place - 1) / 2;
	//Whole pixels, so all lines are equally thick
	return {floorf(column == 0 ? middle - gap - w : middle + gap), floorf(top - row * step - column * 0.22f * step - h), floorf(w), floorf(h)};
}

CStartGrid::SArea CStartGrid::getButton(int i) const
{
	const float u = uiUnit(), margin = 14.0 * u, gap = 8.0 * u, start = std::max(0.23f * m_W, 150.0f * u);
	const float w = (m_W - 2.0 * margin - start - (NUM_BUTTONS - 1) * gap) / (NUM_BUTTONS - 1);
	return {margin + i * (w + gap), 20.0f * u, i == NUM_BUTTONS - 1 ? start : w, 54.0f * u};
}

/*
----------------------------------------
   INPUT
----------------------------------------
*/

int CStartGrid::finish(eAction action, int person)
{
	m_Action = action;
	m_Person = person;
	return WIDGET_QUIT;
}

void CStartGrid::setFocus(eFocus focus)
{
	m_Focus = focus;
	const std::vector<int> rows = getRows();
	m_Row = std::clamp(m_Row, 0, int(rows.size()) - 1);
	if(focus == ePencil && (rows[m_Row] < 0 || !m_People[rows[m_Row]].editable)) m_Focus = eList;
	if(focus == eGrid) m_Place = std::clamp(m_Place, 1, int(eNumPlaces));
}

//Enter, or a click
int CStartGrid::activate()
{
	const std::vector<int> rows = getRows();
	switch(m_Focus)
	{
		case eTabs:
			m_Drivers = !m_Drivers;
			m_Row = m_First = 0;
			return WIDGET_REDRAW;
		case eList:
			return rows[m_Row] < 0 ? finish(eNew) : finish(eToggle, rows[m_Row]);
		case ePencil:
			return finish(eEdit, rows[m_Row]);
		case eGrid:
		{
			int number = -1;
			return findPlace(m_Place, &number) != nullptr ? finish(eToggle, number) : finish(eMove);
		}
		case eButtons:
		{
			const eAction actions[NUM_BUTTONS] = {eTrack, eCar, eConditions, eNetwork, eBack, eStart};
			return finish(actions[m_Button]);
		}
	}
	return 0;
}

int CStartGrid::onKeyPress(int key)
{
	setFocus(m_Focus); //the list could be shorter now
	const int rows = getRows().size();
	switch(key)
	{
		case SDLK_RETURN:
		case ' ':
			return activate();
		case SDLK_ESCAPE:
			return finish(eBack) | WIDGET_CANCELLED;
		case SDLK_TAB:
			setFocus(eTabs);
			activate();
			setFocus(eList);
			break;
		case SDLK_PAGEUP:
			if(m_Focus == eGrid && m_Place > 1 && findPlace(m_Place) != nullptr) return finish(eSwap);
			break;
		case SDLK_UP:
			if(m_Focus == eList || m_Focus == ePencil)
			{
				if(m_Row == 0) setFocus(eTabs);
				else
				{
					m_Row--;
					setFocus(eList);
				}
			}
			else if(m_Focus == eGrid)
			{
				if(m_Place > 2) m_Place -= 2;
			}
			else if(m_Focus == eButtons) setFocus(m_Button < 3 ? eList : eGrid);
			break;
		case SDLK_DOWN:
			if(m_Focus == eTabs) setFocus(eList);
			else if(m_Focus == eList || m_Focus == ePencil)
			{
				if(m_Row + 1 < rows)
				{
					m_Row++;
					setFocus(eList);
				}
				else
				{
					m_Button = 0;
					setFocus(eButtons);
				}
			}
			else if(m_Focus == eGrid)
			{
				if(m_Place + 2 <= eNumPlaces) m_Place += 2;
				else
				{
					m_Button = NUM_BUTTONS - 1;
					setFocus(eButtons);
				}
			}
			break;
		case SDLK_LEFT:
			if(m_Focus == eTabs) return activate();
			if(m_Focus == eButtons) m_Button = std::max(0, m_Button - 1);
			else if(m_Focus == ePencil) setFocus(eList);
			else if(m_Focus == eGrid && m_Place % 2 == 0) m_Place--;
			else if(m_Focus == eGrid) setFocus(ePencil);
			break;
		case SDLK_RIGHT:
			if(m_Focus == eTabs) return activate();
			if(m_Focus == eButtons) m_Button = std::min(NUM_BUTTONS - 1, m_Button + 1);
			else if(m_Focus == eList)
			{
				setFocus(ePencil);
				if(m_Focus == eList) setFocus(eGrid); //nothing to edit
			}
			else if(m_Focus == ePencil) setFocus(eGrid);
			else if(m_Focus == eGrid && m_Place % 2 == 1) m_Place++;
			break;
	}
	return WIDGET_REDRAW;
}

int CStartGrid::onMouseMove(int x, int y, unsigned int /*buttons*/)
{
	const float px = x - m_X, py = y - m_Y;
	const int rows = getRows().size();
	for(int i = m_First; i < rows && i < m_First + getNumVisible(); i++)
		if(getRow(i).contains(px, py))
		{
			m_Row = i;
			setFocus(getPencil(i).contains(px, py) ? ePencil : eList);
		}
	for(int i = 1; i <= eNumPlaces; i++)
		if(getSlot(i).contains(px, py))
		{
			m_Place = i;
			setFocus(eGrid);
		}
	for(int i = 0; i < NUM_BUTTONS; i++)
		if(getButton(i).contains(px, py))
		{
			m_Button = i;
			setFocus(eButtons);
		}
	return WIDGET_REDRAW;
}

int CStartGrid::onMouseClick(int x, int y, unsigned int buttons)
{
	if(buttons != SDL_BUTTON_LEFT) return 0;
	const float px = x - m_X, py = y - m_Y;
	for(int i = 0; i < 2; i++)
		if(getTab(i).contains(px, py))
		{
			open(i == 1);
			return WIDGET_REDRAW;
		}

	onMouseMove(x, y, buttons);
	bool hit = false;
	const int rows = getRows().size();
	for(int i = m_First; i < rows && i < m_First + getNumVisible(); i++) hit = hit || getRow(i).contains(px, py);
	for(int i = 1; i <= eNumPlaces; i++) hit = hit || getSlot(i).contains(px, py);
	for(int i = 0; i < NUM_BUTTONS; i++) hit = hit || getButton(i).contains(px, py);
	return hit ? activate() : 0;
}

int CStartGrid::onMouseWheel(int dy)
{
	m_Row -= dy;
	setFocus(eList);
	return WIDGET_REDRAW;
}

/*
----------------------------------------
   DRAWING
----------------------------------------
*/

void CStartGrid::frame(const SArea &a, float radius, const SUIColor &color) const
{
	const float d = 2.5 * uiUnit();
	uiRoundRect(a.x - d, a.y - d, a.w + 2.0 * d, a.h + 2.0 * d, radius + d, color);
}

//A photo, or the helmet of somebody whose face we don't know
void CStartGrid::drawPerson(const SPerson &p, float x, float y, float w, float h) const
{
	if(p.picture != "")
	{
		uiPicture("misc/opponents/" + p.picture, x, y, w, h);
		return;
	}
	const float r = 0.40 * std::min(w, h), cx = x + 0.5 * w, cy = y + 0.5 * h;
	const SUIColor color(p.color.x, p.color.y, p.color.z), edge(0.85, 0.88, 0.92);
	uiRoundRect(cx - 1.08 * r, cy - 1.08 * r, 2.16 * r, 2.16 * r, r, edge); //dark colors need it on a dark road
	uiRoundRect(cx - r, cy - r, 2.0 * r, 2.0 * r, 0.92 * r, color);
	uiRoundRect(cx - 0.15 * r, cy - 0.28 * r, 1.27 * r, 0.62 * r, 0.2 * r, dark);
	uiRoundRect(cx + 0.02 * r, cy + 0.06 * r, 0.85 * r, 0.14 * r, 0.07 * r, SUIColor(0.45, 0.60, 0.80));
}

void CStartGrid::drawList() const
{
	const float u = uiUnit();
	const SArea l = getList();
	uiRoundRect(l.x, l.y, l.w, l.h, 8.0 * u, uiPanelColor);
	const char *tabs[] = {_("Computer"), _("Drivers")};
	for(int i = 0; i < 2; i++)
	{
		const SArea t = getTab(i);
		if(m_Focus == eTabs && m_Drivers == (i == 1)) frame(t, 6.0 * u, yellow);
		uiRoundRect(t.x, t.y, t.w, t.h, 6.0 * u, m_Drivers == (i == 1) ? uiAccentColor : uiControlColor);
		uiTextFit(t.x + 0.5 * t.w, t.y + 0.5 * t.h, 14.0 * u, tabs[i], white, t.w - 10.0 * u, eUICenter);
	}

	const std::vector<int> rows = getRows();
	const int number = rows.size(), visible = getNumVisible();
	for(int i = m_First; i < number && i < m_First + visible; i++)
	{
		const SArea r = getRow(i);
		const bool focus = m_Row == i && (m_Focus == eList || m_Focus == ePencil);
		if(m_Row == i && m_Focus == eList) frame(r, 6.0 * u, white);
		const float middle = r.y + 0.5 * r.h, right = r.x + r.w;
		if(rows[i] < 0)
		{
			uiRoundRect(r.x, r.y, r.w, r.h, 6.0 * u, panel);
			uiTextFit(r.x + 0.5 * r.w, middle, 14.0 * u, CString("+ ") + (m_Drivers ? _("New driver") : _("New opponent")), uiTextColor, r.w - 12.0 * u, eUICenter);
			continue;
		}
		const SPerson &p = m_People[rows[i]];
		uiRoundRect(r.x, r.y, r.w, r.h, 6.0 * u, p.place > 0 ? SUIColor(0.10, 0.24, 0.46) : panel);
		if(p.place > 0) uiRoundRect(r.x, r.y, 4.0 * u, r.h, 2.0 * u, yellow);
		drawPerson(p, r.x + 8.0 * u, r.y + 2.0 * u, 34.0 * u, r.h - 4.0 * u);
		uiText(right - 15.0 * u, middle, 17.0 * u, p.place > 0 ? CString(p.place) : CString("+"), p.place > 0 ? yellow : uiDimTextColor, eUICenter);
		const bool edit = focus && p.editable;
		if(edit)
		{
			const SArea e = getPencil(i);
			if(m_Focus == ePencil) frame(e, 5.0 * u, white);
			uiRoundRect(e.x, e.y, e.w, e.h, 5.0 * u, uiAccentColor);
			uiTextFit(e.x + 0.5 * e.w, middle, 12.0 * u, _("Change"), white, e.w - 6.0 * u, eUICenter);
		}
		const float x = r.x + 50.0 * u, room = right - x - (edit ? 98.0 : 30.0) * u;
		uiTextFit(x, middle + 9.0 * u, 15.0 * u, p.name, white, room);
		uiTextFit(x, middle - 9.0 * u, 10.0 * u, p.info, uiDimTextColor, room);
	}
	if(number > visible)
	{
		const float h = l.h - 52.0 * u, part = h * visible / number;
		uiRoundRect(l.x + l.w - 5.0 * u, l.y + 6.0 * u + (h - part) * (1.0 - float(m_First) / (number - visible)), 4.0 * u, part, 2.0 * u, uiDimTextColor);
	}
}

void CStartGrid::drawRoad() const
{
	const float u = uiUnit();
	const SArea r = getRoad(), first = getSlot(1), second = getSlot(2);
	uiRoundRect(r.x, r.y, r.w, r.h, 8.0 * u, SUIColor(0.25, 0.44, 0.15));
	const float left = first.x - 16.0 * u, right = second.x + second.w + 16.0 * u;
	uiRoundRect(left - 5.0 * u, r.y, right - left + 10.0 * u, r.h, 0.0, white);
	uiRoundRect(left, r.y, right - left, r.h, 0.0, SUIColor(0.22, 0.23, 0.25));

	//The starting line
	const int squares = 30;
	const float size = (right - left) / squares, top = r.y + r.h - 8.0 * u;
	for(int i = 0; i < squares; i++)
		for(int j = 0; j < 2; j++)
			uiRoundRect(left + i * size, top - (j + 1) * size, size, size, 0.0, (i + j) % 2 == 0 ? white : SUIColor(0.05, 0.05, 0.06));

	for(int place = 1; place <= eNumPlaces; place++)
	{
		const SArea s = getSlot(place);
		const SPerson *p = findPlace(place);
		const bool focus = m_Focus == eGrid && m_Place == place;
		const SUIColor line = focus ? yellow : (p != nullptr ? white : SUIColor(0.56, 0.57, 0.58));
		const float t = std::max(1.0f, roundf((focus ? 4.5 : 3.0) * u));
		if(p != nullptr) uiRoundRect(s.x, s.y, s.w, s.h, 0.0, SUIColor(0.14, 0.15, 0.16));
		uiRoundRect(s.x, s.y + s.h - t, s.w, t, 0.0, line);
		uiRoundRect(s.x, s.y, t, s.h, 0.0, line);
		uiRoundRect(s.x + s.w - t, s.y, t, s.h, 0.0, line);

		const float middle = s.y + 0.5 * s.h - 1.0 * u;
		if(p == nullptr)
		{
			uiTextFit(s.x + 0.5 * s.w, middle + 7.0 * u, 15.0 * u, m_OpenForOthers ? _("Open") : _("Free"), SUIColor(1, 1, 1, 0.7), s.w - 16.0 * u, eUICenter);
			uiTextFit(s.x + 0.5 * s.w, middle - 12.0 * u, 10.0 * u, m_OpenForOthers ? _("for other players") : CString().format(_("Place %d"), 40, place).c_str(), SUIColor(1, 1, 1, 0.55), s.w - 16.0 * u, eUICenter);
			continue;
		}
		const float ph = s.h - 16.0 * u, pw = std::min(0.84f * ph, 0.40f * s.w);
		drawPerson(*p, s.x + 8.0 * u, s.y + 6.0 * u, pw, ph);
		const float x = s.x + pw + 15.0 * u, room = s.x + s.w - 9.0 * u - x;
		uiTextFit(x, middle + 9.0 * u, 16.0 * u, p->name, focus ? yellow : white, room);
		uiTextFit(x, middle - 10.0 * u, 10.0 * u, p->car, SUIColor(0.80, 0.84, 0.90), room);
	}
}

void CStartGrid::drawButtons() const
{
	const float u = uiUnit();
	const SText back = {_("Back"), ""}, *texts[] = {&m_Track, &m_Car, &m_Conditions, &m_Network, &back, &m_Start};
	for(int i = 0; i < NUM_BUTTONS; i++)
	{
		const SArea b = getButton(i);
		const bool focus = m_Focus == eButtons && m_Button == i, start = i == NUM_BUTTONS - 1;
		if(focus) frame(b, 7.0 * u, white);
		uiRoundRect(b.x, b.y, b.w, b.h, 7.0 * u, start ? yellow : (focus ? uiAccentColor : panel));
		const float x = b.x + 0.5 * b.w, y = b.y + 0.5 * b.h, room = b.w - 14.0 * u;
		const SUIColor color = start ? dark : uiTextColor, dim = start ? SUIColor(0.25, 0.20, 0.05) : (focus ? white : uiDimTextColor);
		uiTextFit(x, texts[i]->info == "" ? y : y + 9.0 * u, (start ? 19.0 : 14.0) * u, texts[i]->label, color, room, eUICenter);
		if(texts[i]->info != "") uiTextFit(x, y - 13.0 * u, 11.0 * u, texts[i]->info, dim, room, eUICenter);
	}
}

int CStartGrid::onRedraw()
{
	const float u = uiUnit();
	setFocus(m_Focus);
	const int rows = getRows().size(), visible = getNumVisible();
	m_First = std::clamp(m_First, std::max(0, m_Row - visible + 1), m_Row);
	m_First = std::clamp(m_First, 0, std::max(0, rows - visible));

	enterArea();
	uiBegin();
	uiRoundRect(0, 0, m_W, m_H, 0.0, SUIColor(0.04, 0.06, 0.10));
	uiShade(0, 0, m_W, 0.5 * m_H, 0.5);
	const CString title = _("Starting grid");
	uiText(18.0 * u, m_H - 32.0 * u, 21.0 * u, title, uiTextColor);
	const CString hint = m_Focus == eGrid && findPlace(m_Place) != nullptr ? _("Click: leaves the race. Page up: one place forward") : (m_Focus == eGrid ? _("Click: the first driver starts here") : "");
	const float used = 40.0 * u + uiTextWidth(title, 21.0 * u);
	uiTextFit(m_W - 18.0 * u, m_H - 32.0 * u, 12.0 * u, hint, uiDimTextColor, m_W - 18.0 * u - used, eUIRight);
	drawList();
	drawRoad();
	drawButtons();
	uiHazardStripes(0, 0, m_W, 8.0 * u);
	uiEnd();
	return 0;
}
