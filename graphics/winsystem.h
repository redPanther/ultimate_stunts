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

#include "SDL.h"

#include "cstring.h"
#include "gamepad.h"
#include "usmacros.h"
#include "widget.h"

/**
  *@author CJP
  */

class CWinSystem
{
public:
	//desktopEntry: name of the file for the start menu, so that the desktop knows the icon
	CWinSystem(const CString &caption, const char *desktopEntry = "ultimatestunts");
	virtual ~CWinSystem();

	//Returns true if the window has been closed
	bool runLoop(bool(CALLBACKFUN *loopfunc)(), bool swp = false);
	bool runLoop(CWidget *widget);

	virtual bool reloadConfiguration();

	void swapBuffers();

	bool getKeyState(int c) const;
	bool wasPressed(int c);

	//For menus during a game. The keys are SDLK_LEFT, SDLK_RETURN etc.; also on every gamepad
	bool menuKeyWasPressed(int key);
	bool menuKeyIsDown(int key) const;
	bool anythingWasPressed(); //any key or button
	bool mouseWasClicked(); //the left button
	void getMouse(int &x, int &y, bool &down) const; //y is upwards
	void drawCursor();

	CGamepads m_Gamepads;
	bool m_UsesGamepad = false; //the last input in a menu came from one, so hints should be about it

	void showMouseCursor(bool show = true);

	/*
	Text input on (default): printable keys arrive in CWidget::onKeyPress as the
	character they produce on the user's keyboard layout (ISO 8859-1).
	Text input off: every key arrives as its raw key code, for key bindings.
	*/
	void setTextInput(bool enable);

	//Resolutions for full screen mode, formatted as WxH, largest first
	std::vector<CString> getFullscreenModes() const;

	//F11 does this everywhere. The window gets its old size and place back, and the settings are saved
	void toggleFullscreen();

	/*
	Processes window and joystick events that must not get lost.
	To be called for every event by every loop that polls SDL events.
	Returns the code of a newly pressed gamepad button (see gamepad.h), or 0.
	*/
	unsigned int handleSystemEvent(const SDL_Event &event);

	unsigned int getWidth() const
	{ return m_W; }
	unsigned int getHeight() const
	{ return m_H; }

protected:
	bool m_OpenGLCursor;

	unsigned int m_W, m_H;
	CString m_Display; //the display setting that is currently in use

	int m_VisibleTiles;

	SDL_Window *m_Window;
	SDL_GLContext m_GLContext;

	bool applyDisplaySetting(const CString &setting);
	void updateSize();

	//The other display setting, to go back to it
	CString m_WindowSetting = "window:1024x768", m_FullscreenSetting = "fullscreen";
	bool m_WasWindow = false; //before the full screen, so the system knows its size and place
	int m_WindowX = 0, m_WindowY = 0; //with its frame

	//keyboard, indexed by scan code
	const Uint8 *m_KeyState;
	bool m_WasPressed[SDL_NUM_SCANCODES];
	bool m_WasPressedShifted[SDL_NUM_SCANCODES]; //letters pressed together with shift

	bool m_AnythingPressed = false, m_MouseClicked = false;

	void registerKeyPress(const SDL_KeyboardEvent &event);
	void clearKeyPresses();

	void applyVSync();
};

extern CWinSystem *theWinSystem;

#endif
