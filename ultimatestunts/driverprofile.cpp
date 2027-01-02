/***************************************************************************
                          driverprofile.cpp  -  Page with everything about a driver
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

#include "SDL.h"

#include "driverprofile.h"
#include "medalview.h"
#include "translate.h"
#include "uidraw.h"

#define MARGIN 14.0
#define GAP 8.0
#define BUTTON_Y 20.0
#define BUTTON_HEIGHT 38.0

float CDriverProfile::getButtonWidth() const
{
	const float u = uiUnit();
	return (m_W - 2.0 * MARGIN * u - (m_Buttons.size() - 1.0) * GAP * u) / m_Buttons.size();
}

int CDriverProfile::findButton(int x, int y) const
{
	const float u = uiUnit(), px = x - m_X, py = y - m_Y, w = getButtonWidth();
	if(py < BUTTON_Y * u || py > (BUTTON_Y + BUTTON_HEIGHT) * u) return -1;
	for(unsigned int i = 0; i < m_Buttons.size(); i++)
	{
		const float left = MARGIN * u + i * (w + GAP * u);
		if(px >= left && px < left + w) return i;
	}
	return -1;
}

int CDriverProfile::onKeyPress(int key)
{
	const int number = m_Buttons.size();
	switch(key)
	{
		case SDLK_RETURN: return WIDGET_QUIT;
		case SDLK_ESCAPE: return WIDGET_QUIT | WIDGET_CANCELLED;
		case SDLK_LEFT:
		case SDLK_UP: m_Button = (m_Button + number - 1) % number; break;
		case SDLK_RIGHT:
		case SDLK_DOWN: m_Button = (m_Button + 1) % number; break;
	}
	return WIDGET_REDRAW;
}

int CDriverProfile::onMouseMove(int x, int y, unsigned int /*buttons*/)
{
	const int button = findButton(x, y);
	if(button >= 0) m_Button = button;
	return WIDGET_REDRAW;
}

int CDriverProfile::onMouseClick(int x, int y, unsigned int buttons)
{
	const int button = findButton(x, y);
	if(button < 0 || buttons != SDL_BUTTON_LEFT) return 0;
	m_Button = button;
	return WIDGET_QUIT;
}

int CDriverProfile::onRedraw()
{
	const float u = uiUnit(), gap = GAP * u, left = MARGIN * u, width = m_W - 2.0 * left;
	const SUIColor white(1, 1, 1), tile(0.12, 0.16, 0.24, 0.92);
	enterArea();
	uiBegin();
	uiRoundRect(0, 0, m_W, m_H, 0.0, SUIColor(0.04, 0.06, 0.10));
	uiShade(0, 0, m_W, 0.5 * m_H, 0.5);

	//The driver, and the career beside
	const float headHeight = 104.0 * u, headY = m_H - 14.0 * u - headHeight, half = 0.5 * (width - gap);
	uiRoundRect(left, headY, half, headHeight, 8.0 * u, uiPanelColor);
	uiHelmet(left + 52.0 * u, headY + 0.5 * headHeight, 34.0 * u, SUIColor(m_Color.x, m_Color.y, m_Color.z));
	const float nameX = left + 104.0 * u, nameRoom = half - 116.0 * u;
	uiTextFit(nameX, headY + 0.5 * headHeight + 12.0 * u, 25.0 * u, m_Name, white, nameRoom);
	uiTextFit(nameX, headY + 0.5 * headHeight - 16.0 * u, 12.0 * u, m_Info, uiDimTextColor, nameRoom);
	const float right = left + half + gap;
	uiRoundRect(right, headY, half, headHeight, 8.0 * u, uiPanelColor);
	for(unsigned int i = 0; i < m_Lines.size(); i++)
	{
		const float y = headY + headHeight - (18.0 + 22.5 * i) * u, labelRoom = 0.42 * half;
		uiTextFit(right + 14.0 * u, y, 13.0 * u, m_Lines[i].label, uiDimTextColor, labelRoom);
		uiTextFit(right + half - 14.0 * u, y, 13.0 * u, m_Lines[i].value, uiTextColor, half - labelRoom - 36.0 * u, eUIRight);
	}

	//The most important numbers
	const float tileHeight = 66.0 * u, tileY = headY - gap - tileHeight, tileWidth = (width - 5.0 * gap) / 6.0;
	const struct
	{
		CString value, label;
		EMedal medal;
	} tiles[6] = {{m_Races, _("Races"), eNoMedal}, {m_Wins, _("Wins"), eNoMedal}, {m_Distance, _("Distance"), eNoMedal},
		{m_Gold, getMedalName(eGoldMedal), eGoldMedal}, {m_Silver, getMedalName(eSilverMedal), eSilverMedal}, {m_Bronze, getMedalName(eBronzeMedal), eBronzeMedal}};
	for(int i = 0; i < 6; i++)
	{
		const float x = left + i * (tileWidth + gap), space = tiles[i].medal == eNoMedal ? 0.0 : 26.0 * u;
		uiRoundRect(x, tileY, tileWidth, tileHeight, 8.0 * u, tile);
		uiTextFit(x + 12.0 * u, tileY + 0.5 * tileHeight + 9.0 * u, 23.0 * u, tiles[i].value, tiles[i].medal == eNoMedal ? white : getMedalColor(tiles[i].medal), tileWidth - 20.0 * u - space);
		uiTextFit(x + 12.0 * u, tileY + 0.5 * tileHeight - 18.0 * u, 11.0 * u, tiles[i].label, uiDimTextColor, tileWidth - 20.0 * u);
		if(tiles[i].medal != eNoMedal) drawMedal(x + tileWidth - 21.0 * u, tileY + 0.5 * tileHeight + 5.0 * u, 20.0 * u, tiles[i].medal);
	}

	//Against the computer players
	const float bottom = (BUTTON_Y + BUTTON_HEIGHT + 12.0) * u, height = tileY - gap - bottom;
	uiRoundRect(left, bottom, width, height, 8.0 * u, uiPanelColor);
	uiTextFit(left + 14.0 * u, bottom + height - 20.0 * u, 16.0 * u, _("Against the opponents"), uiTextColor, 0.55 * width);
	uiTextFit(left + width - 14.0 * u, bottom + height - 20.0 * u, 11.0 * u, _("Won : lost"), uiDimTextColor, 0.35 * width, eUIRight);
	const int rows = std::max(1, int(m_Opponents.size() + 1) / 2);
	const float rowHeight = (height - 44.0 * u) / rows, column = 0.5 * (width - 42.0 * u);
	for(unsigned int i = 0; i < m_Opponents.size(); i++)
	{
		const SOpponent &o = m_Opponents[i];
		const float x = left + 14.0 * u + (i % 2) * (column + 14.0 * u), y = bottom + 8.0 * u + (rows - 1 - int(i / 2)) * rowHeight;
		const float ph = std::min(rowHeight - 6.0f * u, 80.0f * u), pw = 0.84 * ph, py = y + 0.5 * (rowHeight - ph);
		uiPicture("misc/opponents/" + o.picture, x, py, pw, ph);
		const float tx = x + pw + 12.0 * u, room = column - pw - 12.0 * u, middle = py + 0.5 * ph;
		uiTextFit(tx, middle + 11.0 * u, 15.0 * u, o.name, white, room - 90.0 * u);
		uiText(x + column, middle + 11.0 * u, 15.0 * u, CString(o.won) + " : " + CString(o.lost), uiTextColor, eUIRight);
		const unsigned int all = o.won + o.lost;
		uiRoundRect(tx, middle - 14.0 * u, room, 8.0 * u, 4.0 * u, all == 0 ? uiControlColor : SUIColor(0.80, 0.24, 0.18));
		if(o.won > 0) uiRoundRect(tx, middle - 14.0 * u, std::max(8.0f * u, room * o.won / all), 8.0 * u, 4.0 * u, SUIColor(0.20, 0.70, 0.38));
	}

	const float w = getButtonWidth();
	for(unsigned int i = 0; i < m_Buttons.size(); i++)
	{
		const float x = left + i * (w + gap);
		uiRoundRect(x, BUTTON_Y * u, w, BUTTON_HEIGHT * u, 7.0 * u, int(i) == m_Button ? uiAccentColor : tile);
		uiTextFit(x + 0.5 * w, (BUTTON_Y + 0.5 * BUTTON_HEIGHT) * u, 14.0 * u, m_Buttons[i], uiTextColor, w - 12.0 * u, eUICenter);
	}
	uiHazardStripes(0, 0, m_W, 8.0 * u);
	uiEnd();
	return 0;
}
