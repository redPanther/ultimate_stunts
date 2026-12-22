/***************************************************************************
                          menu.h  -  A menu GUI element
                             -------------------
    begin                : do dec 16 2004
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

#ifndef MENU_H
#define MENU_H

#include <vector>
namespace std {}
using namespace std;

#include "widget.h"
#include "cstring.h"

/**
  *@author CJP
  */

class CMenu : public CWidget  {
public: 
	CMenu();
	~CMenu() override;

	int onKeyPress(int key) override;
	int onMouseMove(int x, int y, unsigned int buttons) override;
	int onMouseClick(int x, int y, unsigned int buttons) override;
	int onRedraw() override;

	unsigned int m_Selected;
	/*
	A tab character splits a line into columns: the second one is at the right side
	(or at the positions in m_Columns, relative to the width)
	*/
	vector<CString> m_Lines;
	vector<float> m_Columns;
	bool m_AlignLeft;
	bool m_Selectable; //false: only shows information

	static int getRowHeight();

protected:
	virtual int getdy();
	void drawLine(const CString &line, float middle, float height, float width, bool selected);
	
};

#endif
