/***************************************************************************
                          keyinputbox.cpp  -  Asking the user to enter a key
                             -------------------
    begin                : do dec 23 2010
    copyright            : (C) 2010 by CJP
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

#include <GL/gl.h>

#include <libintl.h>
#define _(String) gettext (String)

#include "keyinputbox.h"
#include "uidraw.h"

CKeyInputBox::CKeyInputBox()
	: CMessageBox()
{
	m_Cancelled = false;
}


CKeyInputBox::~CKeyInputBox()
{
}


int CKeyInputBox::onKeyPress(int key)
{
	m_Key = key;
	return WIDGET_QUIT;
}

int CKeyInputBox::onMouseClick(int /*x*/, int /*y*/, unsigned int /*buttons*/)
{
	return 0;
}

int CKeyInputBox::onRedraw()
{
	enterArea();
	uiBegin();
	uiDialog(m_W, m_H, m_Title);
	uiText(0.5*m_W, 0.25*m_H, 16.0*uiUnit(), _("<press a key>"), uiHighlightColor, eUICenter);
	uiEnd();
	return 0;
}

