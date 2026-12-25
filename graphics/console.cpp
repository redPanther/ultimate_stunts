/***************************************************************************
                          console.cpp  -  Basic text I/O (using e.g. openGL)
                             -------------------
    begin                : ma okt 25 2004
    copyright            : (C) 2004 by CJP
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

#include "console.h"
#include "uidraw.h"

static const float LINE_HEIGHT = 20.0; //pixels

CConsole::CConsole(CWinSystem *winsys)
{
	m_WinSystem = winsys;
}

void CConsole::print(const CString &str)
{
	CString s = str;
	while(true)
	{
		int pos = s.inStr('\n');
		if(pos < 0)
		{
			m_ScreenContent.push_back(s);
			break;
		}
		m_ScreenContent.push_back(s.mid(0, pos));
		s = s.mid(pos + 1);
	}

	while(LINE_HEIGHT * (1 + m_ScreenContent.size()) > m_WinSystem->getHeight())
		m_ScreenContent.erase(m_ScreenContent.begin());
}

void CConsole::clear()
{
	m_ScreenContent.clear();
}

void CConsole::draw()
{
	uiBeginOverlay();
	for(unsigned int i = 0; i < m_ScreenContent.size(); i++)
		uiText(2.0, m_WinSystem->getHeight() - (i + 0.5) * LINE_HEIGHT, 13.0, m_ScreenContent[i], uiTextColor);
	uiEndOverlay();
}
