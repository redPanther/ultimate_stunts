/***************************************************************************
                          messagebox.h  -  A Message Box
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

#ifndef MESSAGEBOX_H
#define MESSAGEBOX_H

#include <vector>

#include "widget.h"
#include "cstring.h"

/**
  *@author CJP
  */

class CMessageBox : public CWidget
{
public:
	CMessageBox();
	~CMessageBox() override;

	int onKeyPress(int key) override;
	int onRedraw() override;
	int onResize(int x, int y, int w, int h) override; //h is the maximum if m_FitText is true
	int onMouseMove(int x, int y, unsigned int buttons) override;
	int onMouseClick(int x, int y, unsigned int buttons) override;

	void setTitle(const CString &title);

	enum
	{
		eYesNo,
		eOK
	} m_Type;
	unsigned int m_Selected;

	bool m_Cancelled;
	bool m_FitText = false; //only as high as the text needs

protected:
	CString m_Title; //the total text
};

#endif
