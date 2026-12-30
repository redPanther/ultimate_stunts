/***************************************************************************
                          picturelist.cpp  -  Shows pictures for the scenery, to choose one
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
#include "usgl.h"

#include "picturelist.h"
#include "season.h"
#include "translate.h"
#include "uidraw.h"

#define SCROLLBAR_WIDTH 20

CPictureList::CPictureList(ePictureUse use, const CTrack::SEnv &environment) :
	m_Use(use),
	m_Environment(environment),
	m_Current(use == eCloudPicture ? environment.m_SkyFilename : environment.m_HorizonFilename)
{
	for(const CString &file : getSceneryPictures(use, m_Current))
	{
		if(file == m_Current) m_Selected = m_Pictures.size();
		m_Pictures.emplace_back();
		m_Pictures.back().file = file;
	}
	if(m_Pictures.empty()) m_Pictures.emplace_back();
}

int CPictureList::getColumns() const
{
	return std::max(1, std::min(int(m_Pictures.size()), std::min(3, int((m_W - SCROLLBAR_WIDTH) / (190.0 * uiUnit())))));
}

int CPictureList::getCellW() const
{
	//A single picture doesn't need the whole width
	return std::min((m_W - SCROLLBAR_WIDTH) / getColumns(), int(320.0 * uiUnit()));
}

int CPictureList::getCellH() const
{
	return int(0.36 * getCellW() + 28.0 * uiUnit());
}

int CPictureList::getLeft() const
{
	return std::max(0, (m_W - SCROLLBAR_WIDTH - getColumns() * getCellW()) / 2);
}

void CPictureList::limitScrolling()
{
	const int columns = getColumns(), rows = (m_Pictures.size() + columns - 1) / columns;
	m_RequestH = rows * getCellH();
	if(m_ShowSelection && m_H > 0)
	{
		const int top = int(m_Selected) / columns * getCellH();
		m_ScrollPosition = std::max(top + getCellH() - m_H, std::min(m_ScrollPosition, top));
		m_ShowSelection = false;
	}
	m_ScrollPosition = std::max(0, std::min(m_ScrollPosition, m_RequestH - m_H));
}

int CPictureList::find(int x, int y) const
{
	if(!isInWidget(x, y) || isInScrollbar(x, y)) return -1;
	const int left = m_X + getLeft(), column = (x - left) / getCellW(), row = (m_Y + m_H - 1 - y + m_ScrollPosition) / getCellH();
	const int number = row * getColumns() + column;
	return x >= left && column < getColumns() && number < int(m_Pictures.size()) ? number : -1;
}

int CPictureList::onKeyPress(int key)
{
	const int columns = getColumns(), step = key == SDLK_LEFT ? -1 : (key == SDLK_RIGHT ? 1 : (key == SDLK_UP ? -columns : (key == SDLK_DOWN ? columns : 0)));
	const int next = int(m_Selected) + step;
	if(next >= 0 && next < int(m_Pictures.size())) m_Selected = next;
	m_ShowSelection = true;
	return WIDGET_REDRAW;
}

int CPictureList::onMouseMove(int x, int y, unsigned int buttons)
{
	if(isInScrollbar(x, y)) return handleScrollbarMove(x, y, buttons) ? WIDGET_REDRAW : 0;
	const int number = find(x, y);
	if(number >= 0) m_Selected = number;
	return WIDGET_REDRAW;
}

int CPictureList::onMouseClick(int x, int y, unsigned int buttons)
{
	const int number = find(x, y);
	if(number < 0 || buttons != SDL_BUTTON_LEFT) return 0;
	m_Selected = number;
	return WIDGET_QUIT;
}

int CPictureList::onMouseWheel(int dy)
{
	m_ScrollPosition -= dy * getCellH() / 2;
	limitScrolling();
	return WIDGET_REDRAW;
}

void CPictureList::drawPicture(SPicture &picture, float x, float y, float w, float h)
{
	if(picture.texture == nullptr)
	{
		CParamList plist;
		plist.setValue("sizex", "1024");
		plist.setValue("sizey", "256");
		picture.texture = std::make_unique<CTexture>(nullptr);
		const bool winter = m_Environment.m_Winter && m_Use == eHorizonPicture;
		picture.damaged = !picture.texture->load(winter ? getWinterPicture(picture.file) : picture.file, plist);
	}

	const CVector &sky = m_Environment.m_SkyColor, &horizon = m_Environment.m_HorizonSkyColor, &light = m_Environment.m_EnvironmentColor;
	glBindTexture(GL_TEXTURE_2D, 0);
	glBegin(GL_QUADS);
	glColor3f(horizon.x, horizon.y, horizon.z);
	glVertex2f(x, y);
	glVertex2f(x + w, y);
	glColor3f(sky.x, sky.y, sky.z);
	glVertex2f(x + w, y + h);
	glVertex2f(x, y + h);
	glEnd();

	if(picture.damaged)
	{
		uiText(x + 0.5 * w, y + 0.5 * h, 24.0 * uiUnit(), "?", uiTextColor, eUICenter);
		return;
	}

	//The background is four times as wide as high, with some sky above it. The clouds are repeated.
	const float part = m_Use == eHorizonPicture ? 0.85 : 1.0, right = w / (part * h) / (m_Use == eHorizonPicture ? 4.0 : 1.0);
	picture.texture->draw();
	glColor3f(light.x, light.y, light.z);
	glBegin(GL_QUADS);
	glTexCoord2f(0.0, 0.0);
	glVertex2f(x, y);
	glTexCoord2f(right, 0.0);
	glVertex2f(x + w, y);
	glTexCoord2f(right, 1.0);
	glVertex2f(x + w, y + part * h);
	glTexCoord2f(0.0, 1.0);
	glVertex2f(x, y + part * h);
	glEnd();
	glBindTexture(GL_TEXTURE_2D, 0);
}

int CPictureList::onRedraw()
{
	limitScrolling();
	enterArea();
	uiBegin();
	const float u = uiUnit(), w = getCellW(), h = getCellH(), gap = 5.0 * u, text = 22.0 * u;
	const int columns = getColumns();
	for(unsigned int i = 0; i < m_Pictures.size(); i++)
	{
		const float x = getLeft() + (i % columns) * w, y = m_H + m_ScrollPosition - (i / columns + 1.0f) * h;
		if(y > m_H || y < -h) continue;
		const bool selected = i == m_Selected;
		uiRoundRect(x + 1.0 * u, y + 1.0 * u, w - 2.0 * u, h - 2.0 * u, 6.0 * u, selected ? uiAccentColor : uiPanelColor);
		drawPicture(m_Pictures[i], x + gap, y + text + 1.0 * u, w - 2.0 * gap, h - text - gap - 1.0 * u);

		const bool current = m_Pictures[i].file == m_Current;
		const float used = current ? uiTextWidth(_("in use"), 11.0 * u) + 8.0 * u : 0.0;
		uiTextFit(x + gap + 3.0 * u, y + 0.5 * text + 1.0 * u, 13.0 * u, getPictureName(m_Pictures[i].file), uiTextColor, w - 2.0 * gap - 6.0 * u - used);
		if(current) uiText(x + w - gap - 3.0 * u, y + 0.5 * text + 1.0 * u, 11.0 * u, _("in use"), uiHighlightColor, eUIRight);
	}
	uiEnd();
	drawScrollbar();
	return 0;
}
