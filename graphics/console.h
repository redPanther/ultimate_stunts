/***************************************************************************
                          console.h  -  Basic text I/O (using e.g. openGL)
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

#ifndef CONSOLE_H
#define CONSOLE_H

#include <vector>
namespace std
{
}
using namespace std;

#include "cstring.h"
#include "winsystem.h"

/**
  *@author CJP
  */

//Lines of text at the top left of the window, on top of everything else
class CConsole
{
public:
	CConsole(CWinSystem *winsys);

	void print(const CString &str);
	void clear();
	void draw();

protected:
	CWinSystem *m_WinSystem;
	vector<CString> m_ScreenContent;
};

#endif
