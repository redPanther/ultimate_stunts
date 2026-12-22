/***************************************************************************
                          settingsmenu.cpp  -  A menu with switches, sliders etc. for settings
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

#include <GL/gl.h>
#include <cmath>
#include <cstdlib>

#include "SDL.h"

#include "settingsmenu.h"
#include "uidraw.h"
#include "winsystem.h"

static const SUIColor colPanel(0.02, 0.05, 0.10, 0.80);
static const SUIColor colSideBar(0.04, 0.10, 0.20, 0.85);
static const SUIColor colKnob(0.95, 0.97, 1.0, 1.0);

#define FONT_SIZE 13.0
#define SMALL_FONT_SIZE 11.0
#define ROW_HEIGHT 31.0
#define TAB_HEIGHT 34.0
#define CONTROL_WIDTH 212.0
#define CONTROL_HEIGHT 21.0
#define SLIDER_TEXT_WIDTH 48.0

CSettingsMenu::CSettingsMenu()
{
	m_Tab = 0;
	m_Row = m_Scroll = 0;
	m_HoverTab = -1;
	m_Capturing = m_ButtonDown = false;
	m_Drag = eNoDrag;
	m_DragValue = 0.0;
	m_Unit = 1.0;
	m_Action = eBack;
	m_Changed = 0;
}

void CSettingsMenu::reset()
{
	m_Notice = "";
	selectTab(0);
}

/*
----------------------------------------
   LAYOUT
----------------------------------------
*/

int CSettingsMenu::onResize(int x, int y, int w, int h)
{
	int ret = CWidget::onResize(x, y, w, h);

	//Fit into the frame of the background image, which is stretched over the window
	float ux = w / 800.0, uy = h / 600.0;
	m_Unit = ux < uy ? ux : uy;

	float left = 0.133 * w, right = 0.867 * w, bottom = 0.140 * h, top = 0.815 * h;
	float gap = 8.0 * m_Unit, footer = 40.0 * m_Unit;
	float sideWidth = 128.0 * m_Unit;
	m_SideBar = SRect(left, bottom, sideWidth, top - bottom);
	m_List = SRect(left + sideWidth + gap, bottom + footer + gap,
		right - left - sideWidth - gap, top - bottom - footer - gap);

	float bw = 100.0 * m_Unit, bh = 26.0 * m_Unit, by = bottom + 7.0 * m_Unit;
	m_BackButton = SRect(right - bw - gap, by, bw, bh);
	m_DefaultsButton = SRect(m_BackButton.x - bw - gap, by, bw, bh);

	if(!m_Tabs.empty())
	{
		if(m_Scroll > maxScroll()) m_Scroll = maxScroll();
		selectRow(m_Row);
	}
	return ret;
}

CSettingsMenu::SRect CSettingsMenu::tabRect(unsigned int tab) const
{
	float h = TAB_HEIGHT * m_Unit, margin = 6.0 * m_Unit;
	return SRect(m_SideBar.x + margin, m_SideBar.y + m_SideBar.h - margin - (tab + 1) * h,
		m_SideBar.w - 2.0 * margin, h - 3.0 * m_Unit);
}

unsigned int CSettingsMenu::numVisibleRows() const
{
	int ret = int((m_List.h - 8.0 * m_Unit) / (ROW_HEIGHT * m_Unit));
	return ret < 1 ? 1 : ret;
}

unsigned int CSettingsMenu::maxScroll() const
{
	unsigned int rows = settings().size(), visible = numVisibleRows();
	return rows > visible ? rows - visible : 0;
}

bool CSettingsMenu::isRowVisible(unsigned int row) const
{
	return row < settings().size() && row >= m_Scroll && row < m_Scroll + numVisibleRows();
}

CSettingsMenu::SRect CSettingsMenu::rowRect(unsigned int row) const
{
	float h = ROW_HEIGHT * m_Unit, margin = 5.0 * m_Unit;
	float scrollbar = maxScroll() > 0 ? 9.0 * m_Unit : 0.0;
	return SRect(m_List.x + margin,
		m_List.y + m_List.h - margin - (int(row) - int(m_Scroll) + 1) * h,
		m_List.w - 2.0 * margin - scrollbar, h - 2.0 * m_Unit);
}

CSettingsMenu::SRect CSettingsMenu::controlRect(unsigned int row) const
{
	SRect r = rowRect(row);
	float w = CONTROL_WIDTH * m_Unit, h = CONTROL_HEIGHT * m_Unit;
	const SSetting &s = settings()[row];
	if(s.type == SSetting::eSwitch) w = 40.0 * m_Unit;
	if(s.type == SSetting::eKey) w = 120.0 * m_Unit;
	return SRect(r.x + r.w - w - 8.0 * m_Unit, r.y + 0.5 * (r.h - h), w, h);
}

CSettingsMenu::SRect CSettingsMenu::sliderTrack(unsigned int row) const
{
	SRect r = controlRect(row);
	r.w -= SLIDER_TEXT_WIDTH * m_Unit;
	return r;
}

//Small numbers of short options are shown next to each other
bool CSettingsMenu::useSegments(const SSetting &setting) const
{
	if(setting.options.size() < 2 || setting.options.size() > 5) return false;
	if(optionIndex(setting) < 0) return false;

	float cell = CONTROL_WIDTH / setting.options.size();
	for(unsigned int i = 0; i < setting.options.size(); i++)
		if(uiTextWidth(setting.options[i].label, SMALL_FONT_SIZE) > cell - 6.0)
			return false;
	return true;
}

/*
----------------------------------------
   VALUES
----------------------------------------
*/

int CSettingsMenu::optionIndex(const SSetting &setting)
{
	for(unsigned int i = 0; i < setting.options.size(); i++)
		if(setting.options[i].value == setting.value) return i;
	return -1;
}

float CSettingsMenu::roundToStep(const SSetting &setting, float value)
{
	value = setting.min + setting.step * floorf((value - setting.min) / setting.step + 0.5);
	if(value < setting.min) value = setting.min;
	if(value > setting.max) value = setting.max;
	return value;
}

static CString numberText(const SSetting &setting, float value)
{
	int decimals = 0;
	for(float step = setting.step; decimals < 4 && fabsf(step - floorf(step + 0.5)) > 0.001; step *= 10.0)
		decimals++;
	CString ret;
	ret.format("%.*f", 40, decimals, value);
	return ret;
}

CString CSettingsMenu::sliderText(const SSetting &setting, float value)
{
	if(!setting.percent) return numberText(setting, value);

	CString ret;
	ret.format("%d %%", 40, int(100.0 * value / setting.max + 0.5));
	return ret;
}

float CSettingsMenu::sliderValueAt(unsigned int row, float x) const
{
	const SSetting &s = settings()[row];
	SRect track = sliderTrack(row);
	float knob = 0.5 * track.h;
	float pos = (x - track.x - knob) / (track.w - 2.0 * knob);
	return roundToStep(s, s.min + pos * (s.max - s.min));
}

/*
----------------------------------------
   ACTIONS
----------------------------------------
*/

void CSettingsMenu::selectTab(unsigned int tab)
{
	setCapturing(false);
	m_Tab = tab;
	m_Row = m_Scroll = 0;
	m_Drag = eNoDrag;
}

void CSettingsMenu::selectRow(unsigned int row)
{
	unsigned int n = settings().size();
	if(row > n + 1) row = n + 1;
	m_Row = row;
	if(row >= n) return;

	if(row < m_Scroll) m_Scroll = row;
	if(row >= m_Scroll + numVisibleRows()) m_Scroll = row + 1 - numVisibleRows();
}

void CSettingsMenu::setCapturing(bool capture)
{
	if(capture == m_Capturing) return;
	m_Capturing = capture;
	theWinSystem->setTextInput(!capture); //we want keys, not characters
}

int CSettingsMenu::quit(eAction action)
{
	setCapturing(false);
	m_Notice = "";
	m_Action = action;
	return WIDGET_QUIT;
}

int CSettingsMenu::change(unsigned int row, const CString &value)
{
	if(value == settings()[row].value) return WIDGET_REDRAW;
	m_Changed = row;
	m_NewValue = value;
	return quit(eChange);
}

int CSettingsMenu::activate(unsigned int row)
{
	if(row == settings().size()) return quit(eDefaults);
	if(row > settings().size()) return quit(eBack);

	const SSetting &s = settings()[row];
	switch(s.type)
	{
		case SSetting::eSwitch:
			return change(row, s.value == "true" ? "false" : "true");
		case SSetting::eChoice:
			if(s.options.empty()) return 0;
			return change(row, s.options[(optionIndex(s) + 1) % s.options.size()].value);
		case SSetting::eKey:
			m_Notice = "";
			setCapturing(true);
			return WIDGET_REDRAW;
		case SSetting::eSlider:
			break;
	}
	return 0;
}

int CSettingsMenu::adjust(unsigned int row, int steps)
{
	if(row >= settings().size()) //the buttons
	{
		selectRow(settings().size() + (steps > 0 ? 1 : 0));
		return WIDGET_REDRAW;
	}

	const SSetting &s = settings()[row];
	switch(s.type)
	{
		case SSetting::eSwitch:
			return change(row, steps > 0 ? "true" : "false");
		case SSetting::eChoice:
		{
			int i = optionIndex(s) + steps;
			if(i < 0 || i >= int(s.options.size())) return 0;
			return change(row, s.options[i].value);
		}
		case SSetting::eSlider:
		{
			float value = CString(s.value).toFloat();
			float next = roundToStep(s, value + steps * s.step);
			if(fabsf(next - value) < 0.01 * s.step) return 0;
			return change(row, numberText(s, next));
		}
		case SSetting::eKey:
			break;
	}
	return 0;
}

int CSettingsMenu::onKeyPress(int key)
{
	if(m_Capturing)
	{
		setCapturing(false);
		if(key == SDLK_ESCAPE) return WIDGET_REDRAW;

		m_Changed = m_Row;
		m_NewValue = key;
		return quit(eChange);
	}

	unsigned int last = settings().size() + 1;
	switch(key)
	{
		case SDLK_ESCAPE:
			quit(eBack);
			return WIDGET_QUIT | WIDGET_CANCELLED;
		case SDLK_RETURN:
		case SDLK_KP_ENTER:
		case ' ':
			return activate(m_Row);
		case SDLK_LEFT:
			return adjust(m_Row, -1);
		case SDLK_RIGHT:
			return adjust(m_Row, 1);
		case SDLK_UP:
			selectRow(m_Row == 0 ? last : m_Row - 1);
			break;
		case SDLK_DOWN:
			selectRow(m_Row == last ? 0 : m_Row + 1);
			break;
		case SDLK_TAB:
			m_Notice = "";
			selectTab(SDL_GetModState() & KMOD_SHIFT ?
					(m_Tab + m_Tabs.size() - 1) % m_Tabs.size() :
					(m_Tab + 1) % m_Tabs.size());
			break;
		case SDLK_PAGEUP:
			m_Notice = "";
			selectTab((m_Tab + m_Tabs.size() - 1) % m_Tabs.size());
			break;
		case SDLK_PAGEDOWN:
			m_Notice = "";
			selectTab((m_Tab + 1) % m_Tabs.size());
			break;
		default:
			return 0;
	}
	return WIDGET_REDRAW;
}

int CSettingsMenu::onMouseMove(int mx, int my, unsigned int buttons)
{
	float x = mx - m_X, y = my - m_Y;
	bool down = (buttons & SDL_BUTTON_LMASK) != 0;
	bool pressed = down && !m_ButtonDown;
	m_ButtonDown = down;

	if(m_Capturing) return 0;

	if(pressed)
	{
		for(unsigned int i = 0; i < settings().size(); i++)
			if(isRowVisible(i) && settings()[i].type == SSetting::eSlider &&
				sliderTrack(i).contains(x, y))
			{
				selectRow(i);
				m_Drag = eDragSlider;
			}
		if(maxScroll() > 0 && m_List.contains(x, y) && x > m_List.x + m_List.w - 14.0 * m_Unit)
			m_Drag = eDragScrollbar;
	}

	if(m_Drag == eDragSlider)
	{
		m_DragValue = sliderValueAt(m_Row, x);
		return WIDGET_REDRAW;
	}
	if(m_Drag == eDragScrollbar)
	{
		float pos = (m_List.y + m_List.h - y) / m_List.h; //0 = top, 1 = bottom
		int scroll = int(pos * settings().size() - 0.5 * numVisibleRows() + 0.5);
		if(scroll < 0) scroll = 0;
		if(scroll > int(maxScroll())) scroll = maxScroll();
		m_Scroll = scroll;
		if(!isRowVisible(m_Row)) m_Row = m_Scroll;
		return WIDGET_REDRAW;
	}

	int oldTab = m_HoverTab;
	unsigned int oldRow = m_Row;
	m_HoverTab = -1;
	for(unsigned int i = 0; i < m_Tabs.size(); i++)
		if(tabRect(i).contains(x, y)) m_HoverTab = i;
	for(unsigned int i = 0; i < settings().size(); i++)
		if(isRowVisible(i) && rowRect(i).contains(x, y)) m_Row = i;
	if(m_DefaultsButton.contains(x, y)) m_Row = settings().size();
	if(m_BackButton.contains(x, y)) m_Row = settings().size() + 1;

	return (oldTab != m_HoverTab || oldRow != m_Row) ? WIDGET_REDRAW : 0;
}

int CSettingsMenu::onMouseClick(int mx, int my, unsigned int button)
{
	if(button != SDL_BUTTON_LEFT) return 0;

	float x = mx - m_X, y = my - m_Y;
	m_ButtonDown = false;

	if(m_Drag == eDragSlider)
	{
		m_Drag = eNoDrag;
		return change(m_Row, numberText(settings()[m_Row], sliderValueAt(m_Row, x)));
	}
	if(m_Drag == eDragScrollbar)
	{
		m_Drag = eNoDrag;
		return WIDGET_REDRAW;
	}

	if(m_Capturing) //a click elsewhere cancels it
	{
		setCapturing(false);
		return WIDGET_REDRAW;
	}

	for(unsigned int i = 0; i < m_Tabs.size() && m_Tabs.size() > 1; i++)
		if(tabRect(i).contains(x, y))
		{
			m_Notice = "";
			selectTab(i);
			return WIDGET_REDRAW;
		}

	if(m_DefaultsButton.contains(x, y)) return activate(settings().size());
	if(m_BackButton.contains(x, y)) return activate(settings().size() + 1);

	for(unsigned int i = 0; i < settings().size(); i++)
	{
		if(!isRowVisible(i) || !rowRect(i).contains(x, y)) continue;
		m_Row = i;

		const SSetting &s = settings()[i];
		SRect r = controlRect(i);
		if(s.type == SSetting::eSwitch) return activate(i); //the entire row
		if(!r.contains(x, y)) return WIDGET_REDRAW;

		if(s.type == SSetting::eSlider)
			return change(i, numberText(s, sliderValueAt(i, x)));
		if(s.type == SSetting::eChoice)
		{
			if(useSegments(s))
				return change(i, s.options[int((x - r.x) / r.w * s.options.size())].value);
			return adjust(i, x < r.x + 0.5 * r.w ? -1 : 1);
		}
		return activate(i);
	}

	return 0;
}

int CSettingsMenu::onMouseWheel(int dy)
{
	if(m_Capturing || m_Drag != eNoDrag) return 0;

	int scroll = int(m_Scroll) - dy;
	if(scroll < 0) scroll = 0;
	if(scroll > int(maxScroll())) scroll = maxScroll();
	m_Scroll = scroll;
	if(m_Row < settings().size() && !isRowVisible(m_Row))
		m_Row = m_Row < m_Scroll ? m_Scroll : m_Scroll + numVisibleRows() - 1;
	return WIDGET_REDRAW;
}

/*
----------------------------------------
   DRAWING
----------------------------------------
*/

void CSettingsMenu::drawButton(const SRect &r, const CString &label, bool selected)
{
	uiRoundRect(r.x, r.y, r.w, r.h, 6.0 * m_Unit, selected ? uiAccentColor : uiControlColor);
	uiText(r.x + 0.5 * r.w, r.y + 0.5 * r.h, FONT_SIZE * m_Unit, label, uiTextColor, eUICenter);
}

void CSettingsMenu::drawRow(unsigned int row)
{
	const SSetting &s = settings()[row];
	bool selected = row == m_Row;
	SRect r = rowRect(row), c = controlRect(row);
	float u = m_Unit, middle = r.y + 0.5 * r.h;
	float font = FONT_SIZE * u, smallFont = SMALL_FONT_SIZE * u;

	if(selected)
		uiRoundRect(r.x, r.y, r.w, r.h, 6.0 * u, uiSelectedColor);
	uiText(r.x + 10.0 * u, middle, font, s.label, uiTextColor);

	switch(s.type)
	{
		case SSetting::eSwitch:
		{
			bool on = s.value == "true";
			uiRoundRect(c.x, c.y, c.w, c.h, c.h, on ? uiAccentColor : uiControlColor);
			float knob = c.h - 5.0 * u;
			uiRoundRect(on ? c.x + c.w - knob - 2.5 * u : c.x + 2.5 * u, c.y + 2.5 * u,
				knob, knob, knob, colKnob);
			uiText(c.x - 8.0 * u, middle, smallFont, on ? m_OnLabel : m_OffLabel,
				on ? uiTextColor : uiDimTextColor, eUIRight);
			break;
		}
		case SSetting::eSlider:
		{
			float value = (m_Drag == eDragSlider && selected) ?
				m_DragValue :
				CString(s.value).toFloat();
			float pos = (value - s.min) / (s.max - s.min);
			if(pos < 0.0) pos = 0.0;
			if(pos > 1.0) pos = 1.0;

			SRect t = sliderTrack(row);
			float radius = 0.5 * t.h, thickness = 6.0 * u;
			float x = t.x + radius + pos * (t.w - 2.0 * radius);
			uiRoundRect(t.x, middle - 0.5 * thickness, t.w, thickness, thickness, uiControlColor);
			uiRoundRect(t.x, middle - 0.5 * thickness, x - t.x, thickness, thickness, uiAccentColor);
			float knob = (selected ? 18.0 : 15.0) * u;
			uiRoundRect(x - 0.5 * knob, middle - 0.5 * knob, knob, knob, knob, colKnob);
			uiText(c.x + c.w, middle, smallFont, sliderText(s, value), uiTextColor, eUIRight);
			break;
		}
		case SSetting::eChoice:
		{
			uiRoundRect(c.x, c.y, c.w, c.h, 6.0 * u, uiControlColor);
			int index = optionIndex(s);
			if(useSegments(s))
			{
				float cell = c.w / s.options.size();
				uiRoundRect(c.x + index * cell, c.y, cell, c.h, 6.0 * u, uiAccentColor);
				for(unsigned int i = 0; i < s.options.size(); i++)
					uiText(c.x + (i + 0.5) * cell, middle, smallFont, s.options[i].label,
						int(i) == index ? colKnob : uiDimTextColor, eUICenter);
				break;
			}

			SUIColor dim = uiDimTextColor;
			dim.a = 0.25;
			uiArrow(c.x + 12.0 * u, middle, -10.0 * u, index > 0 ? uiTextColor : dim);
			uiArrow(c.x + c.w - 12.0 * u, middle, 10.0 * u,
				index + 1 < int(s.options.size()) ? uiTextColor : dim);
			uiText(c.x + 0.5 * c.w, middle, smallFont,
				index >= 0 ? s.options[index].label : s.value, uiTextColor, eUICenter);
			break;
		}
		case SSetting::eKey:
		{
			bool capturing = selected && m_Capturing;
			uiRoundRect(c.x, c.y, c.w, c.h, 5.0 * u, capturing ? uiHighlightColor : uiControlColor);
			uiText(c.x + 0.5 * c.w, middle, smallFont, capturing ? m_PressKeyLabel : (s.valueLabel != "" ? s.valueLabel : s.value),
				capturing ? SUIColor(0.1, 0.1, 0.1) : uiTextColor, eUICenter);
			break;
		}
	}
}

int CSettingsMenu::onRedraw()
{
	if(m_Tabs.empty()) return 0;

	glLoadIdentity();
	glTranslatef(m_X, m_Y, 0);
	glScissor(m_X, m_Y, m_W, m_H);
	uiBegin();

	float u = m_Unit, gap = 8.0 * u;

	//The tabs
	uiRoundRect(m_SideBar.x, m_SideBar.y, m_SideBar.w, m_SideBar.h, 8.0 * u, colSideBar);
	if(m_Tabs.size() == 1)
		drawSideBar(m_SideBar.x, m_SideBar.y, m_SideBar.w, m_SideBar.h);
	for(unsigned int i = 0; i < m_Tabs.size() && m_Tabs.size() > 1; i++)
	{
		SRect r = tabRect(i);
		if(i == m_Tab)
			uiRoundRect(r.x, r.y, r.w, r.h, 6.0 * u, uiAccentColor);
		else if(int(i) == m_HoverTab)
			uiRoundRect(r.x, r.y, r.w, r.h, 6.0 * u, uiSelectedColor);
		uiText(r.x + 10.0 * u, r.y + 0.5 * r.h, FONT_SIZE * u, m_Tabs[i].label,
			i == m_Tab ? colKnob : uiTextColor);
	}

	//The settings
	uiRoundRect(m_List.x, m_List.y, m_List.w, m_List.h, 8.0 * u, colPanel);
	for(unsigned int i = 0; i < settings().size(); i++)
		if(isRowVisible(i)) drawRow(i);

	if(maxScroll() > 0)
	{
		float x = m_List.x + m_List.w - 10.0 * u, h = m_List.h - 2.0 * gap;
		float n = settings().size();
		float size = h * numVisibleRows() / n;
		uiRoundRect(x, m_List.y + gap, 5.0 * u, h, 5.0 * u, uiControlColor);
		uiRoundRect(x, m_List.y + gap + h - size - h * m_Scroll / n, 5.0 * u, size, 5.0 * u, uiDimTextColor);
	}

	//The hint and the buttons
	uiRoundRect(m_List.x, m_SideBar.y, m_List.w, 40.0 * u, 8.0 * u, colPanel);
	drawButton(m_DefaultsButton, m_DefaultsLabel, m_Row == settings().size());
	drawButton(m_BackButton, m_BackLabel, m_Row == settings().size() + 1);

	CString hint = m_Notice;
	if(hint == "" && m_Row < settings().size())
	{
		const SSetting &s = settings()[m_Row];
		hint = s.hint;
		int index = optionIndex(s);
		if(index >= 0 && s.options[index].hint != "") hint = s.options[index].hint;
	}

	//At most two lines
	float width = m_DefaultsButton.x - m_List.x - 2.0 * gap;
	CString line[2];
	unsigned int current = 0;
	while(hint != "")
	{
		int pos = hint.inStr(' ');
		CString word = pos < 0 ? hint : hint.mid(0, pos);
		hint = pos < 0 ? CString("") : hint.mid(pos + 1);
		CString longer = line[current] == "" ? word : line[current] + " " + word;
		if(current == 0 && line[0] != "" && uiTextWidth(longer, SMALL_FONT_SIZE * u) > width)
		{
			current = 1;
			longer = word;
		}
		line[current] = longer;
	}
	float middle = m_SideBar.y + 20.0 * u, x = m_List.x + gap;
	SUIColor color = m_Notice == "" ? uiDimTextColor : uiHighlightColor;
	if(line[1] == "")
		uiText(x, middle, SMALL_FONT_SIZE * u, line[0], color);
	else
	{
		uiText(x, middle + 7.5 * u, SMALL_FONT_SIZE * u, line[0], color);
		uiText(x, middle - 7.5 * u, SMALL_FONT_SIZE * u, line[1], color);
	}

	uiEnd();
	return 0;
}
