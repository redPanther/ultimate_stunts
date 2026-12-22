/***************************************************************************
                          listbox.cpp  -  A List Box
                             -------------------
    begin                : za mrt 8 2008
    copyright            : (C) 2008 by CJP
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

#include <libintl.h>
#define _(String) gettext (String)

#include "uidraw.h"
#include "listbox.h"

CListBox::CListBox()
{
	m_Title = "Title";
	m_Cancelled = false;
}


CListBox::~CListBox()
{
}

void CListBox::setTitle(const CString &title)
{
	m_Title = title;
}

void CListBox::setOptions(const vector<CString> &options)
{
	m_Menu.m_Lines = options;
}

void CListBox::setSelected(unsigned int sel)
{
	m_Menu.m_Selected = sel;
}

unsigned int CListBox::getSelected() const
{
	return m_Menu.m_Selected;
}

int CListBox::onResize(int x, int y, int w, int h)
{
	int ret = CWidget::onResize(x, y, w, h);

	ret = ret | m_Menu.onResize(int(x + 0.1*w), int(y + 0.2*h), int(0.8*w), int(0.5*h));

	return ret;
}

int CListBox::onKeyPress(int key)
{
	int ret = m_Menu.onKeyPress(key);

	if(ret & WIDGET_CANCELLED) m_Cancelled = true;

	return ret;
}

int CListBox::onMouseClick(int x, int y, unsigned int buttons)
{
	if(m_Menu.isInWidget(x, y))
	{
		int ret = m_Menu.onMouseClick(x, y, buttons);
		if(ret & WIDGET_CANCELLED) m_Cancelled = true;
		return ret;
	}

	if(y < m_Menu.getY())
	{
		m_Cancelled = true;
		return WIDGET_CANCELLED | WIDGET_QUIT;
	}

	return 0;
}

int CListBox::onMouseMove(int x, int y, unsigned int buttons)
{
	if(m_Menu.isInWidget(x, y))
		return m_Menu.onMouseMove(x, y, buttons);

	return 0;
}

int CListBox::onRedraw()
{
	enterArea();
	uiBegin();
	uiDialog(m_W, m_H, m_Title);
	uiButton(0.3*m_W, 0.04*m_H, 0.4*m_W, 0.12*m_H, _("Cancel"), false);
	uiEnd();
	return m_Menu.onRedraw();
}
