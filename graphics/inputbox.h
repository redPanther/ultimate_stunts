/***************************************************************************
                          inputbox.h  -  Getting user input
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

#ifndef INPUTBOX_H
#define INPUTBOX_H

#include "messagebox.h"
#include "cstring.h"

/**
  *@author CJP
  */

class CInputBox : public CMessageBox  {
public: 
	CInputBox();
	~CInputBox() override;

	int onKeyPress(int key) override;
	int onRedraw() override;
	int onMouseClick(int x, int y, unsigned int buttons) override;

	CString m_Text;
	bool m_Cancelled;
};

#endif
