/***************************************************************************
                          inputbox.cpp  -  Getting user input
                             -------------------
    begin                : di jan 11 2005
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

#include "SDL.h"
#include "usgl.h"

#include "inputbox.h"
#include "uidraw.h"
#include "utf8.h"

CInputBox::CInputBox()
{
	m_Text = "Text";
	m_Cancelled = false;
}

CInputBox::~CInputBox()
{
}

int CInputBox::onKeyPress(int key)
{
	if(key == SDLK_ESCAPE) m_Cancelled = true;

	if(key == SDLK_RETURN || key == SDLK_ESCAPE) return WIDGET_QUIT;

	if(key == SDLK_BACKSPACE)
	{
		if(m_Text != "") m_Text = utf8Left(m_Text, utf8Length(m_Text) - 1);
		return WIDGET_REDRAW;
	}

	//Keys without a character; those of gamepads are higher than all characters
	if(key < ' ' || key == SDLK_DELETE || key > 0x10FFFF) return 0;

	utf8Append(m_Text, key);

	return WIDGET_REDRAW;
}

int CInputBox::onMouseClick(int /*x*/, int /*y*/, unsigned int /*buttons*/)
{
	return WIDGET_QUIT;
}

int CInputBox::onRedraw()
{
	enterArea();
	uiBegin();
	uiDialog(m_W, m_H, m_Title);
	float u = uiUnit(), h = 32.0 * u, y = 0.16 * m_H;
	uiRoundRect(0.08 * m_W, y, 0.84 * m_W, h, 6.0 * u, uiControlColor);
	uiText(0.5 * m_W, y + 0.5 * h, 16.0 * u, m_Text, uiHighlightColor, eUICenter);
	float cursor = 0.5 * (m_W + uiTextWidth(m_Text, 16.0 * u)) + 2.0 * u;
	uiRoundRect(cursor, y + 7.0 * u, 2.0 * u, h - 14.0 * u, 1.0 * u, uiTextColor);
	uiEnd();
	return 0;
}
