/***************************************************************************
                          label.cpp  -  A simple text label widget
                             -------------------
    begin                : za jun 9 2007
    copyright            : (C) 2007 by CJP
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

#include "uidraw.h"

#include "label.h"

CLabel::CLabel() : CWidget()
{
}


CLabel::~CLabel()
{
}

int CLabel::onRedraw()
{
	enterArea();
	uiBegin();
	float size = 14.0 * uiUnit(), width = uiTextWidth(m_Text, size), room = m_W - 12.0 * uiUnit();
	if(width > room) size *= room / width;
	uiText(0.5 * m_W, 0.5 * m_H, size, m_Text, uiTextColor, eUICenter);
	uiEnd();
	return 0;
}
