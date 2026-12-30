/***************************************************************************
                          messagebox.cpp  -  A Message Box
                             -------------------
    begin                : wo jan 12 2005
    copyright            : (C) 2005 by CJP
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

#include <algorithm>

#include "SDL.h"
#include "usgl.h"

#include "translate.h"

#include "messagebox.h"
#include "uidraw.h"

#define BUTTON_HEIGHT 30.0
#define BUTTON_BOTTOM 20.0

CMessageBox::CMessageBox()
{
	m_Type = eOK;
	m_Selected = 0;
	m_Title = "Title";
	m_Cancelled = false;
}

CMessageBox::~CMessageBox()
{
}

void CMessageBox::setTitle(const CString &title)
{
	m_Title = title;
}

int CMessageBox::onKeyPress(int key)
{
	if(key == SDLK_ESCAPE) m_Cancelled = true;
	if(key == SDLK_RETURN || key == SDLK_ESCAPE) return WIDGET_QUIT;

	switch(m_Type)
	{
		case eOK:
			break;
		case eYesNo:
			switch(key)
			{
				case SDLK_TAB:
					m_Selected = 1 - m_Selected;
					break;
				case SDLK_RIGHT:
					m_Selected = 1;
					break;
				case SDLK_LEFT:
					m_Selected = 0;
					break;
			}
			break;
	}

	return WIDGET_REDRAW;
}

int CMessageBox::onMouseMove(int x, int y, unsigned int /*buttons*/)
{
	switch(m_Type)
	{
		case eOK:
			return 0;
		case eYesNo:

			if(y - m_Y < m_H / 2)
			{
				if(x - m_X < m_W / 2)
				{
					m_Selected = 0;
				}
				else
				{
					m_Selected = 1;
				}

				return WIDGET_REDRAW;
			}
	}

	return 0;
}

int CMessageBox::onMouseClick(int x, int y, unsigned int buttons)
{
	onMouseMove(x, y, buttons);
	return WIDGET_QUIT;
}

int CMessageBox::onResize(int x, int y, int w, int h)
{
	if(m_FitText)
	{
		//The same distances as in uiDialog(), and the button
		const float u = uiUnit();
		const int lines = uiWrap(m_Title, 15.0 * u, w - 30.0 * u).size();
		const int needed = std::min(h, int((24.0 + 20.0 * lines + 16.0 + BUTTON_HEIGHT + BUTTON_BOTTOM) * u));
		y += (h - needed) / 2;
		h = needed;
	}
	return CWidget::onResize(x, y, w, h);
}

int CMessageBox::onRedraw()
{
	enterArea();
	uiBegin();
	uiDialog(m_W, m_H, m_Title);
	float h = BUTTON_HEIGHT * uiUnit(), y = BUTTON_BOTTOM * uiUnit();
	if(m_Type == eOK)
		uiButton(0.32 * m_W, y, 0.36 * m_W, h, _("OK"), true);
	else
	{
		uiButton(0.08 * m_W, y, 0.38 * m_W, h, _("Yes"), m_Selected == 0);
		uiButton(0.54 * m_W, y, 0.38 * m_W, h, _("No"), m_Selected == 1);
	}
	uiEnd();
	return 0;
}
