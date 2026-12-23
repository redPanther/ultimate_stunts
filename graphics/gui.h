/***************************************************************************
                          gui.h  -  The graphical user interface: menu's etc.
                             -------------------
    begin                : vr jan 31 2003
    copyright            : (C) 2003 by CJP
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

#ifndef GUI_H
#define GUI_H

#include <vector>
namespace std
{
}
using namespace std;

#include "widget.h"
#include "guipage.h"
#include "winsystem.h"
#include "vector.h"

/**
  *@author CJP
  */

class CGUI : public CWidget
{
public:
	CGUI(CWinSystem *winsys);
	~CGUI() override;

	int onMouseMove(int x, int y, unsigned int buttons) override;
	int onMouseClick(int x, int y, unsigned int buttons) override;
	int onMouseWheel(int dy) override;
	int onKeyPress(int key) override;
	int onGamepadButton(unsigned int code) override;
	int onDropFile(const CString &filename) override;
	int onResize(int x, int y, int w, int h) override;
	int onRedraw() override;
	int onIdle() override;

	virtual void start(); //returns when an exit command is given

protected:
	CWinSystem *m_WinSys;
	CGUIPage *m_ChildWidget;

	void enter2DMode();
	void leave2DMode();

	CString showInputBox(const CString &title, const CString &deflt = "", bool *cancelled = nullptr);
	CString showKeyInputBox(const CString &title, const CString &deflt = "", bool *cancelled = nullptr);
	CString showChoiceBox(const CString &title, const vector<CString> &options, const CString &deflt = "", bool *cancelled = nullptr);
	bool showYNMessageBox(const CString &title, bool *cancelled = nullptr);
	void showMessageBox(const CString &title);
	CVector showColorSelect(const CString &title, CVector deflt, bool *cancelled = nullptr);
	//extensions: lower case, with commas between them
	CString showFileSelect(const CString &title, CString extensions, bool *cancelled = nullptr);

	//To be implemented in a derived class.
	//Implementation is only required for correct
	//functioning of the key input box
	virtual CString key2name(int key) const;
	virtual int name2key(const CString &name) const;

private:
	bool m_in2DMode;
};

#endif
