/***************************************************************************
                          colorselect.cpp  -  A Color Selection tool
                             -------------------
    begin                : di sep 05 2006
    copyright            : (C) 2006 by CJP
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

#include "SDL.h"
#include <GL/gl.h>

#include "translate.h"

#include "colorselect.h"
#include "uidraw.h"

CColorSelect::CColorSelect()
{
	m_Cancelled = false;
	m_Title = "Title";
	m_Selected = eNone;
}

CColorSelect::~CColorSelect()
{
}

void CColorSelect::setTitle(const CString &title)
{
	m_Title = title;
}

int CColorSelect::onKeyPress(int key)
{
	if(key == SDLK_ESCAPE) m_Cancelled = true;

	if(key == SDLK_RETURN || key == SDLK_ESCAPE) return WIDGET_QUIT;

	return WIDGET_REDRAW;
}

int CColorSelect::onMouseMove(int x, int y, unsigned int buttons)
{
	if(y - m_Y < 0.3 * m_H)
	{
		if(x - m_X < m_W / 2)
		{
			m_Selected = eOK;
		}
		else
		{
			m_Selected = eCancel;
		}
	}
	else
	{
		m_Selected = eNone;

		if(buttons & SDL_BUTTON(1))
		{
			float yrel = y - m_Y - m_H / 2;
			float value = (x - m_X - 0.1 * m_W) / (0.8 * m_W);

			if(yrel > 0.125 * m_H)
			{
				m_Color.x = value;
			}
			else if(yrel < -0.025 * m_H)
			{
				m_Color.z = value;
			}
			else
			{
				m_Color.y = value;
			}

			if(m_Color.x > 1.0) m_Color.x = 1.0;
			if(m_Color.y > 1.0) m_Color.y = 1.0;
			if(m_Color.z > 1.0) m_Color.z = 1.0;
			if(m_Color.x < 0.0) m_Color.x = 0.0;
			if(m_Color.y < 0.0) m_Color.y = 0.0;
			if(m_Color.z < 0.0) m_Color.z = 0.0;
		}
	}

	return WIDGET_REDRAW;
}

int CColorSelect::onMouseClick(int x, int y, unsigned int buttons)
{
	onMouseMove(x, y, buttons);

	if(m_Selected == eOK)
	{
		m_Cancelled = false;
		return WIDGET_QUIT;
	}
	if(m_Selected == eCancel)
	{
		m_Cancelled = true;
		return WIDGET_QUIT;
	}

	return 0;
}

int CColorSelect::onRedraw()
{
	enterArea();
	uiBegin();
	uiDialog(m_W, m_H, m_Title);

	//The three color sliders; every one shows what it would do
	const float u = uiUnit(), left = 0.1 * m_W, width = 0.8 * m_W;
	const float values[] = {m_Color.x, m_Color.y, m_Color.z};
	const float height[] = {0.70f * m_H, 0.55f * m_H, 0.40f * m_H};
	for(int i = 0; i < 3; i++)
	{
		const int steps = 32;
		for(int j = 0; j < steps; j++)
		{
			float c[] = {values[0], values[1], values[2]};
			c[i] = (j + 0.5) / steps;
			uiRoundRect(left + width * j / steps - 0.5, height[i] - 5.0 * u, width / steps + 1.0, 10.0 * u, 0.0, SUIColor(c[0], c[1], c[2]));
		}
		float x = left + values[i] * width;
		uiRoundRect(x - 9.0 * u, height[i] - 9.0 * u, 18.0 * u, 18.0 * u, 18.0 * u, SUIColor(0.95, 0.97, 1.0));
		uiRoundRect(x - 6.5 * u, height[i] - 6.5 * u, 13.0 * u, 13.0 * u, 13.0 * u, SUIColor(values[0], values[1], values[2]));
	}

	float h = 30.0 * u, y = 0.10 * m_H;
	uiRoundRect(0.42 * m_W, y, 0.16 * m_W, h, 6.0 * u, SUIColor(values[0], values[1], values[2]));
	uiButton(0.06 * m_W, y, 0.32 * m_W, h, _("OK"), m_Selected == eOK);
	uiButton(0.62 * m_W, y, 0.32 * m_W, h, _("Cancel"), m_Selected == eCancel);
	uiEnd();
	return 0;
}
