/***************************************************************************
                          winsystem.cpp  -  A window managing class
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

#include "usgl.h"
#include "debug.h"

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cmath>

#include <SDL_image.h>
#include "datafile.h"
#include "lconfig.h"
#include "usmacros.h"
#include "timer.h"

#include "mousecursor.h"
#include "uidraw.h"

#include "utf8.h"
#include "winsystem.h"

CWinSystem *theWinSystem = nullptr;

bool dummy_loopfunc()
{ return false; } //exit immediately

/*
Key codes follow the user's keyboard layout. Some keys of the default
configuration don't exist as a separate key on every layout (e.g. ';' and '/'
on a German keyboard). For those, use the position on a US keyboard.
*/
static SDL_Scancode keyToScancode(int key)
{
	SDL_Scancode code = SDL_GetScancodeFromKey(key);
	if(code != SDL_SCANCODE_UNKNOWN) return code;

	if(key >= 'a' && key <= 'z') return SDL_Scancode(SDL_SCANCODE_A + key - 'a');
	if(key >= '1' && key <= '9') return SDL_Scancode(SDL_SCANCODE_1 + key - '1');

	switch(key)
	{
		case '0': return SDL_SCANCODE_0;
		case '-': return SDL_SCANCODE_MINUS;
		case '=': return SDL_SCANCODE_EQUALS;
		case '[': return SDL_SCANCODE_LEFTBRACKET;
		case ']': return SDL_SCANCODE_RIGHTBRACKET;
		case '\\': return SDL_SCANCODE_BACKSLASH;
		case ';': return SDL_SCANCODE_SEMICOLON;
		case '\'': return SDL_SCANCODE_APOSTROPHE;
		case '`': return SDL_SCANCODE_GRAVE;
		case ',': return SDL_SCANCODE_COMMA;
		case '.': return SDL_SCANCODE_PERIOD;
		case '/': return SDL_SCANCODE_SLASH;
	}
	return SDL_SCANCODE_UNKNOWN;
}

static bool isLetter(int key)
{
	return key >= 'a' && key <= 'z';
}

//Whether SDL reports this key press (also) as a text input event
static bool producesText(const SDL_Keysym &keysym)
{
	if(!SDL_IsTextInputActive()) return false;
	if((keysym.mod & KMOD_CTRL) && !(keysym.mod & KMOD_ALT)) return false;
	return keysym.sym >= ' ' && keysym.sym != SDLK_DELETE &&
		!(keysym.sym & SDLK_SCANCODE_MASK);
}

//The icon of the window; Wayland takes it from the desktop entry
static void setWindowIcon(SDL_Window *window)
{
	CDataFile f("misc/icon.png");
	SDL_Surface *icon = IMG_Load(f.useExtern().c_str());
	if(icon == nullptr) return;
	SDL_SetWindowIcon(window, icon);
	SDL_FreeSurface(icon);
}

CWinSystem::CWinSystem(const CString &caption, const char *desktopEntry)
{
	theWinSystem = this;

	//Default values:
	m_W = 0;
	m_H = 0;
	m_VisibleTiles = 20;
	m_OpenGLCursor = true;
	m_Window = nullptr;
	m_GLContext = nullptr;

	//Otherwise, SDL turns ctrl+C and "kill" into an event that menus can ignore
	SDL_SetHint(SDL_HINT_NO_SIGNAL_HANDLERS, "1");

	SDL_setenv("SDL_VIDEO_X11_WMCLASS", desktopEntry, 0);
	SDL_setenv("SDL_VIDEO_WAYLAND_WMCLASS", desktopEntry, 0);

	if(SDL_Init(SDL_INIT_VIDEO | SDL_INIT_GAMECONTROLLER | SDL_INIT_TIMER) != 0)
	{
		printf("   Couldn't initialise SDL: %s\n", SDL_GetError());
		exit(2);
	}

	//This has to be called before window creation
	SDL_GL_SetAttribute(SDL_GL_RED_SIZE, 8);
	SDL_GL_SetAttribute(SDL_GL_GREEN_SIZE, 8);
	SDL_GL_SetAttribute(SDL_GL_BLUE_SIZE, 8);
	SDL_GL_SetAttribute(SDL_GL_DEPTH_SIZE, 24);
	SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1);

	CString samples = theMainConfig->getValue("graphics", "antialiasing");
	int numSamples = (samples == "") ? 4 : samples.toInt();

	//Not every driver supports anti-aliasing, or so much of it: if it fails, try again with less
	for(; m_GLContext == nullptr && numSamples >= 0; numSamples = (numSamples > 3) ? numSamples / 2 : ((numSamples > 0) ? 0 : -1))
	{
		SDL_GL_SetAttribute(SDL_GL_MULTISAMPLEBUFFERS, numSamples > 1);
		SDL_GL_SetAttribute(SDL_GL_MULTISAMPLESAMPLES, numSamples > 1 ? numSamples : 0);

		if(m_Window != nullptr) SDL_DestroyWindow(m_Window);
		m_Window = SDL_CreateWindow(caption.c_str(),
			SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, 800, 600,
			SDL_WINDOW_OPENGL | SDL_WINDOW_RESIZABLE);
		if(m_Window != nullptr)
			m_GLContext = SDL_GL_CreateContext(m_Window);
	}
	if(m_GLContext == nullptr)
	{
		printf("   Couldn't create an OpenGL window: %s\n", SDL_GetError());
		SDL_Quit();
		exit(2);
	}

	setWindowIcon(m_Window);

	m_KeyState = SDL_GetKeyboardState(nullptr);
	clearKeyPresses();

	//virtual, but the derived version isn't available yet in the constructor
	CWinSystem::reloadConfiguration();

	debugPrint("   Found %d joysticks\n", SDL_NumJoysticks());
	m_Gamepads.openAll();

	setTextInput(true);

	runLoop(dummy_loopfunc, true); //catch startup-events
	clearKeyPresses();
}

bool CWinSystem::reloadConfiguration()
{
	CLConfig &conf = *theMainConfig;

	CString cnf = conf.getValue("graphics", "display");
	debugPrint("   Display variable: \"%s\"\n", cnf.c_str());

	if(m_W == 0 || cnf != m_Display)
	{
		if(!applyDisplaySetting(cnf))
		{
			printf("   Couldn't set display mode: %s\n", SDL_GetError());

			//Try to restore the old mode
			if(m_W != 0) applyDisplaySetting(m_Display);
			updateSize();
			return false;
		}
		m_Display = cnf;
		m_WasWindow = false; //the settings tell the size
	}
	updateSize();
	debugPrint("   ...Now working at %dx%d\n", m_W, m_H);

	applyVSync();

	cnf = conf.getValue("input_global", "deadzone");
	if(cnf != "") m_Gamepads.setDeadZone(cnf.toFloat() / 100.0);

	//visible_tiles variable
	cnf = conf.getValue("graphics", "visible_tiles");
	if(cnf != "")
		m_VisibleTiles = cnf.toInt();

	//OpenGL cursor
	cnf = conf.getValue("user_interface", "opengl_mousecursor");
	if(cnf != "")
		m_OpenGLCursor = (cnf == "true");

	SDL_ShowCursor(m_OpenGLCursor ? SDL_DISABLE : SDL_ENABLE);

	return true;
}

void CWinSystem::applyVSync()
{
	CString cnf = theMainConfig->getValue("graphics", "vsync"); //default: on
	int interval = cnf == "off" ? 0 : (cnf == "adaptive" ? -1 : 1);

	//Not every driver supports the adaptive mode
	if(SDL_GL_SetSwapInterval(interval) != 0 && interval < 0)
	{
		interval = 1;
		SDL_GL_SetSwapInterval(interval);
	}

	//The driver can have its own opinion
	if(SDL_GL_GetSwapInterval() != interval)
		debugPrint("   The driver doesn't support this VSync setting\n");
}

//setting: window[:WxH] or fullscreen[:WxH]
bool CWinSystem::applyDisplaySetting(const CString &setting)
{
	int w = 0, h = 0;
	CString mode = setting;
	int pos = mode.inStr(':');
	if(pos > 0)
	{
		sscanf(mode.mid(pos + 1).c_str(), "%dx%d", &w, &h);
		mode = mode.mid(0, pos);
	}

	if(mode == "fullscreen")
	{
		SDL_DisplayMode desktop;
		if(SDL_GetDesktopDisplayMode(SDL_GetWindowDisplayIndex(m_Window), &desktop) != 0)
			return false;

		//Leave the monitor's resolution alone, unless a different one is requested
		if(w <= 0 || h <= 0 || (w == desktop.w && h == desktop.h))
			return SDL_SetWindowFullscreen(m_Window, SDL_WINDOW_FULLSCREEN_DESKTOP) == 0;

		SDL_DisplayMode wanted = {0, w, h, 0, nullptr}, closest;
		if(SDL_GetClosestDisplayMode(
			   SDL_GetWindowDisplayIndex(m_Window), &wanted, &closest) == nullptr)
			return false;

		//SDL ignores a changed mode while already in full screen
		return SDL_SetWindowFullscreen(m_Window, 0) == 0 &&
			SDL_SetWindowDisplayMode(m_Window, &closest) == 0 &&
			SDL_SetWindowFullscreen(m_Window, SDL_WINDOW_FULLSCREEN) == 0;
	}

	if(w <= 0 || h <= 0)
	{
		w = 1024;
		h = 768;
	}
	if(SDL_SetWindowFullscreen(m_Window, 0) != 0) return false;
	SDL_SetWindowSize(m_Window, w, h);
	SDL_SetWindowPosition(m_Window, SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED);
	return true;
}

void CWinSystem::toggleFullscreen()
{
	const bool toWindow = (SDL_GetWindowFlags(m_Window) & SDL_WINDOW_FULLSCREEN) != 0;
	if(toWindow)
	{
		if(m_Display.mid(0, 10) == "fullscreen") m_FullscreenSetting = m_Display;
	}
	else
	{
		//The player can have changed it with the mouse
		int w, h;
		SDL_GetWindowSize(m_Window, &w, &h);
		int top = 0, left = 0;
		SDL_GetWindowPosition(m_Window, &m_WindowX, &m_WindowY);
		SDL_GetWindowBordersSize(m_Window, &top, &left, nullptr, nullptr);
		m_WindowX -= left;
		m_WindowY -= top;
		m_WindowSetting.format("window:%dx%d", 80, w, h);
	}

	const CString wanted = toWindow ? m_WindowSetting : m_FullscreenSetting;
	if(!(toWindow && m_WasWindow ? SDL_SetWindowFullscreen(m_Window, 0) == 0 : applyDisplaySetting(wanted)))
	{
		printf("   Couldn't set display mode: %s\n", SDL_GetError());
		applyDisplaySetting(m_Display);
		updateSize();
		return;
	}
	//With X11, SDL forgets the frame in full screen, and the window would move down by its title every time
	if(toWindow && m_WasWindow && CString(SDL_GetCurrentVideoDriver()) == "x11") SDL_SetWindowPosition(m_Window, m_WindowX, m_WindowY);
	m_WasWindow = !toWindow;
	m_Display = wanted;
	updateSize();
	theMainConfig->setValue("graphics", "display", wanted);
	theMainConfig->saveFile();
}

//It belongs to the window, so neither menus nor the game get it
static bool isFullscreenKey(const SDL_Event &event)
{
	return (event.type == SDL_KEYDOWN || event.type == SDL_KEYUP) && event.key.keysym.sym == SDLK_F11;
}

void CWinSystem::updateSize()
{
	int w, h;
	SDL_GL_GetDrawableSize(m_Window, &w, &h);
	m_W = w;
	m_H = h;
}

std::vector<CString> CWinSystem::getFullscreenModes() const
{
	std::vector<CString> ret;
	int display = SDL_GetWindowDisplayIndex(m_Window);
	for(int i = 0; i < SDL_GetNumDisplayModes(display); i++)
	{
		SDL_DisplayMode mode;
		if(SDL_GetDisplayMode(display, i, &mode) != 0) continue;

		CString name;
		name.format("%dx%d", 80, mode.w, mode.h);

		//The same size is listed once for every refresh rate
		if(std::find(ret.begin(), ret.end(), name) == ret.end())
			ret.push_back(name);
	}
	return ret;
}

CWinSystem::~CWinSystem()
{
	m_Gamepads.closeAll();

	SDL_GL_DeleteContext(m_GLContext);
	SDL_DestroyWindow(m_Window);
	SDL_Quit();
}

void CWinSystem::setTextInput(bool enable)
{
	if(enable)
		SDL_StartTextInput();
	else
		SDL_StopTextInput();
}

unsigned int CWinSystem::handleSystemEvent(const SDL_Event &event)
{
	if(event.type == SDL_WINDOWEVENT && event.window.event == SDL_WINDOWEVENT_SIZE_CHANGED)
		updateSize();
	if(isFullscreenKey(event) && event.type == SDL_KEYDOWN && !event.key.repeat) toggleFullscreen();
	return m_Gamepads.handleEvent(event);
}

bool CWinSystem::runLoop(bool(CALLBACKFUN *loopfunc)(), bool swp)
{
	bool quit = false, closed = false;
	m_Gamepads.clearPresses(); //buttons that were used in the menus
	m_AnythingPressed = m_MouseClicked = false;

	//if loopfunc want to quit for some reason, then is returns false
	while(!quit)
	{
		SDL_Event event;

		while(SDL_PollEvent(&event))
		{
			if(handleSystemEvent(event) != 0) m_AnythingPressed = true;
			if(isFullscreenKey(event)) continue;

			switch(event.type)
			{
				//Quitting
				case SDL_QUIT:
					quit = closed = true;
					break;

				//Keyboard
				case SDL_KEYDOWN:
					registerKeyPress(event.key);
					if(!event.key.repeat) m_AnythingPressed = true;
					break;

				//Not when pressing: the menu would get the rest of the click
				case SDL_MOUSEBUTTONUP:
					m_AnythingPressed = true;
					if(event.button.button == SDL_BUTTON_LEFT) m_MouseClicked = true;
					break;
			}
		}

		quit = quit || !loopfunc();

		if(swp)
			swapBuffers();
	}

	return closed;
}

//A direction of a gamepad that is held in a menu is repeated, like a key
#define REPEAT_DELAY 400
#define REPEAT_INTERVAL 100

bool CWinSystem::runLoop(CWidget *widget)
{
	unsigned int repeatCode = 0;
	Uint32 repeatTime = 0;

	int widgetmessages = widget->onResize(0, 0, m_W, m_H) | widget->onRedraw();
	drawCursor();
	swapBuffers();

	while(!(widgetmessages & WIDGET_QUIT))
	{
		widgetmessages = 0;

		SDL_Event event;

		while(SDL_PollEvent(&event))
		{
			unsigned int code = handleSystemEvent(event);
			if(isFullscreenKey(event)) continue;
			if(code != 0)
			{
				m_UsesGamepad = true;
				//Text input is off when a key binding is changed: then we want the button itself
				unsigned int key = m_Gamepads.getMenuKey(code);
				int handled = 0;
				if(!SDL_IsTextInputActive())
					widgetmessages |= widget->onKeyPress(code);
				else if((handled = widget->onGamepadButton(code)) != 0)
					widgetmessages |= handled;
				else if(key != 0)
				{
					widgetmessages |= widget->onKeyPress(key);
					bool direction = key == SDLK_UP || key == SDLK_DOWN || key == SDLK_LEFT || key == SDLK_RIGHT;
					repeatCode = direction ? code : 0;
					repeatTime = SDL_GetTicks() + REPEAT_DELAY;
				}
			}

			if(event.type == SDL_KEYDOWN || event.type == SDL_MOUSEMOTION || event.type == SDL_MOUSEBUTTONUP) m_UsesGamepad = false;

			switch(event.type)
			{
				case SDL_WINDOWEVENT:
					if(event.window.event == SDL_WINDOWEVENT_SIZE_CHANGED)
						widgetmessages |= widget->onResize(0, 0, m_W, m_H) | WIDGET_REDRAW;
					else if(event.window.event == SDL_WINDOWEVENT_EXPOSED)
						widgetmessages |= WIDGET_REDRAW;
					break;

				//Quitting
				case SDL_QUIT:
					widgetmessages |= WIDGET_QUIT | WIDGET_CANCELLED;
					break;

				//Keyboard
				case SDL_KEYDOWN:
					//The key that opened a key binding dialog must not be bound by its repeats
					if(event.key.repeat && !SDL_IsTextInputActive()) break;

					if(!producesText(event.key.keysym))
						widgetmessages |= widget->onKeyPress(event.key.keysym.sym);
					break;
				case SDL_TEXTINPUT:
				{
					const std::string text = event.text.text;
					for(size_t pos = 0; pos < text.length();)
						widgetmessages |= widget->onKeyPress(utf8Next(text, pos));
					break;
				}

				//Mouse
				case SDL_MOUSEMOTION:
					widgetmessages |= widget->onMouseMove(
						event.motion.x, m_H - event.motion.y, event.motion.state);
					if(m_OpenGLCursor) widgetmessages |= WIDGET_REDRAW;
					break;

				case SDL_MOUSEBUTTONUP:
					widgetmessages |= widget->onMouseClick(event.button.x, m_H - event.button.y, event.button.button);
					break;

				case SDL_MOUSEWHEEL:
					widgetmessages |= widget->onMouseWheel(event.wheel.y);
					break;

				case SDL_DROPFILE:
					widgetmessages |= widget->onDropFile(event.drop.file);
					SDL_free(event.drop.file);
					break;
			}
		}

		if(repeatCode != 0 && !m_Gamepads.isPressed(repeatCode)) repeatCode = 0;
		if(repeatCode != 0 && SDL_IsTextInputActive() && SDL_TICKS_PASSED(SDL_GetTicks(), repeatTime))
		{
			widgetmessages |= widget->onKeyPress(m_Gamepads.getMenuKey(repeatCode));
			repeatTime = SDL_GetTicks() + REPEAT_INTERVAL;
		}

		widgetmessages |= widget->onIdle();

		if(widgetmessages & WIDGET_REDRAW)
		{
			widgetmessages |= widget->onRedraw();
			drawCursor();
			swapBuffers();
		}
		else
		{
			SDL_Delay(5);
		} //nothing to do: don't keep the CPU busy
	}

	if(widgetmessages & WIDGET_CANCELLED)
		return false;

	return true;
}

void CWinSystem::swapBuffers()
{
	SDL_GL_SwapWindow(m_Window);
}

void CWinSystem::showMouseCursor(bool show)
{
	if(show && !m_OpenGLCursor)
	{
		SDL_ShowCursor(SDL_ENABLE);
	}
	else
	{
		SDL_ShowCursor(SDL_DISABLE);
	}
}

void CWinSystem::drawCursor()
{
	if(!m_OpenGLCursor) return;

	static CMouseCursor cursor;

	int x, y;
	SDL_GetMouseState(&x, &y);

	//On a large screen, it would be hard to find with a fixed size
	const float unit = std::max(1.1f, 1.1f * uiUnit());
	const float low = -CMouseCursor::MARGIN * unit, high = low + CMouseCursor::UNITS * unit;

	uiBeginOverlay(); //in the pause, there is still the light of the race
	glPushMatrix();
	glTranslatef(x, m_H - y, 0);

	glScissor(0, 0, m_W, m_H);

	//the rectangle
	glColor3f(1, 1, 1);
	cursor.draw();
	glBegin(GL_QUADS);
	glTexCoord2f(0, 1);
	glVertex2f(low, -high);
	glTexCoord2f(1, 1);
	glVertex2f(high, -high);
	glTexCoord2f(1, 0);
	glVertex2f(high, -low);
	glTexCoord2f(0, 0);
	glVertex2f(low, -low);
	glEnd();
	glPopMatrix();
	uiEndOverlay();
}

bool CWinSystem::getKeyState(int c) const
{
	return m_KeyState[keyToScancode(c)] != 0;
}

void CWinSystem::registerKeyPress(const SDL_KeyboardEvent &event)
{
	if(event.repeat) return;

	if((event.keysym.mod & KMOD_SHIFT) && isLetter(event.keysym.sym))
		m_WasPressedShifted[event.keysym.scancode] = true;
	else
		m_WasPressed[event.keysym.scancode] = true;
}

void CWinSystem::clearKeyPresses()
{
	for(int i = 0; i < SDL_NUM_SCANCODES; i++)
		m_WasPressed[i] = m_WasPressedShifted[i] = false;
	m_Gamepads.clearPresses();
}

bool CWinSystem::menuKeyWasPressed(int key)
{
	bool ret = wasPressed(key);
	for(unsigned int code = JOYSTICK; CGamepads::isCode(code); code++)
		if(int(m_Gamepads.getMenuKey(code)) == key && m_Gamepads.wasPressed(code)) ret = true;
	return ret;
}

bool CWinSystem::menuKeyIsDown(int key) const
{
	if(getKeyState(key)) return true;
	for(unsigned int code = JOYSTICK; CGamepads::isCode(code); code++)
		if(int(m_Gamepads.getMenuKey(code)) == key && m_Gamepads.isPressed(code)) return true;
	return false;
}

bool CWinSystem::anythingWasPressed()
{
	bool ret = m_AnythingPressed;
	m_AnythingPressed = false;
	return ret;
}

bool CWinSystem::mouseWasClicked()
{
	bool ret = m_MouseClicked;
	m_MouseClicked = false;
	return ret;
}

void CWinSystem::getMouse(int &x, int &y, bool &down) const
{
	down = SDL_GetMouseState(&x, &y) & SDL_BUTTON(SDL_BUTTON_LEFT);
	y = m_H - y;
}

//Upper case letters are for the letter together with shift
bool CWinSystem::wasPressed(int c)
{
	bool shifted = c >= 'A' && c <= 'Z';
	SDL_Scancode code = keyToScancode(shifted ? c + 'a' - 'A' : c);
	if(code == SDL_SCANCODE_UNKNOWN) return false;

	bool &pressed = shifted ? m_WasPressedShifted[code] : m_WasPressed[code];
	bool ret = pressed;
	pressed = false;
	return ret;
}
