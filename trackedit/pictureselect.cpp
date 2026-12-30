/***************************************************************************
                          pictureselect.cpp  -  A dialog to choose a picture for the scenery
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

#include <cmath>

#include "SDL.h"
#include "usgl.h"

#include "pictureselect.h"
#include "translate.h"
#include "uidraw.h"

#define BORDER 14.0 //of the list; all in units of uiUnit()
#define TITLE_HEIGHT 44.0
#define BUTTON_WIDTH 150.0
#define BUTTON_HEIGHT 30.0
#define FOOTER_HEIGHT 50.0

CPictureSelect::CPictureSelect(const CString &title, ePictureUse use, const CTrack::SEnv &environment) :
	m_List(use, environment),
	m_Title(title)
{
}

bool CPictureSelect::isOnCancel(int x, int y) const
{
	const float u = uiUnit();
	return fabsf(x - m_X - 0.5 * m_W) < 0.5 * BUTTON_WIDTH * u && fabsf(y - m_Y - 0.5 * FOOTER_HEIGHT * u) < 0.5 * BUTTON_HEIGHT * u;
}

int CPictureSelect::onKeyPress(int key)
{
	if(key == SDLK_ESCAPE)
	{
		m_Cancelled = true;
		return WIDGET_QUIT;
	}
	if(key == SDLK_RETURN || key == ' ') return WIDGET_QUIT;
	return m_List.onKeyPress(key);
}

int CPictureSelect::onMouseMove(int x, int y, unsigned int buttons)
{
	m_CancelSelected = isOnCancel(x, y);
	return WIDGET_REDRAW | m_List.onMouseMove(x, y, buttons);
}

int CPictureSelect::onMouseClick(int x, int y, unsigned int buttons)
{
	if(isOnCancel(x, y))
	{
		m_Cancelled = true;
		return WIDGET_QUIT;
	}
	return m_List.onMouseClick(x, y, buttons);
}

int CPictureSelect::onMouseWheel(int dy)
{
	return m_List.onMouseWheel(dy);
}

int CPictureSelect::onResize(int x, int y, int w, int h)
{
	const float u = uiUnit();
	return CWidget::onResize(x, y, w, h) |
		m_List.onResize(int(x + BORDER * u), int(y + FOOTER_HEIGHT * u), int(w - 2.0 * BORDER * u), int(h - (FOOTER_HEIGHT + TITLE_HEIGHT) * u));
}

int CPictureSelect::onRedraw()
{
	const float u = uiUnit();
	enterArea();
	uiBegin();
	uiDialog(m_W, m_H, m_Title);
	uiButton(0.5 * (m_W - BUTTON_WIDTH * u), 0.5 * (FOOTER_HEIGHT - BUTTON_HEIGHT) * u, BUTTON_WIDTH * u, BUTTON_HEIGHT * u, _("Cancel"), m_CancelSelected);
	uiEnd();
	return m_List.onRedraw();
}
