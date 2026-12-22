/***************************************************************************
                          winsystem.h  -  A window managing class
                             -------------------
    begin                : wo jan 15 2003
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

#ifndef WINSYSTEM_H
#define WINSYSTEM_H

#include <vector> //STL vector template
namespace std {}
using namespace std;

#include "SDL.h"

#include "cstring.h"
#include "usmacros.h"
#include "widget.h"

/**
  *@author CJP
  */

class CWinSystem {
public: 
	CWinSystem(const CString &caption);
	virtual ~CWinSystem();

	int runLoop( bool (CALLBACKFUN *loopfunc)(), bool swp = false);
	bool runLoop(CWidget *widget);

	virtual bool reloadConfiguration();

	void swapBuffers();

	bool getKeyState(int c) const;
	bool wasPressed(int c);
	bool joyBtnWasPressed(int js, int c);

	void showMouseCursor(bool show=true);

	/*
	Text input on (default): printable keys arrive in CWidget::onKeyPress as the
	character they produce on the user's keyboard layout (ISO 8859-1).
	Text input off: every key arrives as its raw key code, for key bindings.
	*/
	void setTextInput(bool enable);

	//Resolutions for full screen mode, formatted as WxH, largest first
	vector<CString> getFullscreenModes() const;

	/*
	Processes window and joystick events that must not get lost.
	To be called for every event by every loop that polls SDL events.
	*/
	void handleSystemEvent(const SDL_Event &event);

	unsigned int getWidth() const
		{return m_W;}
	unsigned int getHeight() const
		{return m_H;}

protected:
	void drawCursor();

	bool m_OpenGLCursor;

	unsigned int m_W, m_H;
	CString m_Display; //the display setting that is currently in use

	int m_VisibleTiles;

	SDL_Window *m_Window;
	SDL_GLContext m_GLContext;

	bool applyDisplaySetting(const CString &setting);
	void updateSize();

	//keyboard, indexed by scan code
	const Uint8 *m_KeyState;
	bool m_WasPressed[SDL_NUM_SCANCODES];
	bool m_WasPressedShifted[SDL_NUM_SCANCODES]; //letters pressed together with shift

	void registerKeyPress(const SDL_KeyboardEvent &event);
	void clearKeyPresses();

	//joystick
	struct SJoystick
	{
		SDL_Joystick *joystick; //NULL if disconnected
		vector<char> buttonWasPressed;
	};
	vector<SJoystick> m_Joysticks;

	void openJoystick(int deviceIndex);
	void closeJoystick(SDL_JoystickID id);
	int findJoystick(SDL_JoystickID id) const; //-1 if not found

	/*
	Emulation of normal keys for joystick buttons.
	Actual implementation is only in CGameWinsystem.
	*/
	virtual unsigned int getJoystickKeyCode(unsigned int joystick, unsigned int button);
	virtual unsigned int getJoystickAxisCode(unsigned int joystick, unsigned int axis, bool positive);
};

extern CWinSystem *theWinSystem;

#endif
