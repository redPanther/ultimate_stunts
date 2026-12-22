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

#include <GL/gl.h>

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cmath>

#include "lconfig.h"
#include "usmacros.h"
#include "timer.h"

#include "mousecursor.h"

#include "winsystem.h"

CWinSystem *theWinSystem = nullptr;

bool dummy_loopfunc()
{return false;} //exit immediately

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
		case '0':  return SDL_SCANCODE_0;
		case '-':  return SDL_SCANCODE_MINUS;
		case '=':  return SDL_SCANCODE_EQUALS;
		case '[':  return SDL_SCANCODE_LEFTBRACKET;
		case ']':  return SDL_SCANCODE_RIGHTBRACKET;
		case '\\': return SDL_SCANCODE_BACKSLASH;
		case ';':  return SDL_SCANCODE_SEMICOLON;
		case '\'': return SDL_SCANCODE_APOSTROPHE;
		case '`':  return SDL_SCANCODE_GRAVE;
		case ',':  return SDL_SCANCODE_COMMA;
		case '.':  return SDL_SCANCODE_PERIOD;
		case '/':  return SDL_SCANCODE_SLASH;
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

//Converts UTF-8 to ISO 8859-1; characters missing in our font are left out
static vector<int> textToKeys(const char *text)
{
	vector<int> ret;
	const unsigned char *p = (const unsigned char *)text;
	while(*p != 0)
	{
		if(*p < 0x80)
			{ret.push_back(*p);}
		else if((*p == 0xC2 || *p == 0xC3) && (p[1] & 0xC0) == 0x80)
		{
			ret.push_back(((*p & 0x03) << 6) | (p[1] & 0x3F));
			p++;
		}
		p++;
	}
	return ret;
}

CWinSystem::CWinSystem(const CString &caption)
{
	theWinSystem = this;

	//Default values:
	m_W = 0; m_H = 0;
	m_VisibleTiles = 20;
	m_OpenGLCursor = true;
	m_Window = nullptr;
	m_GLContext = nullptr;

	//Otherwise, SDL turns ctrl+C and "kill" into an event that menus can ignore
	SDL_SetHint(SDL_HINT_NO_SIGNAL_HANDLERS, "1");

	if(SDL_Init(SDL_INIT_VIDEO | SDL_INIT_JOYSTICK | SDL_INIT_TIMER) != 0)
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

	//Not every driver supports anti-aliasing: if it fails, try again without it
	for(; m_GLContext == nullptr && numSamples >= 0; numSamples = (numSamples > 1) ? 0 : -1)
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

	m_KeyState = SDL_GetKeyboardState(nullptr);
	clearKeyPresses();

	//virtual, but the derived version isn't available yet in the constructor
	CWinSystem::reloadConfiguration();

	SDL_JoystickEventState(SDL_ENABLE);
	printf("   Found %d joysticks\n", SDL_NumJoysticks());
	for(int i=0; i < SDL_NumJoysticks(); i++)
		openJoystick(i);

	setTextInput(true);

	runLoop(dummy_loopfunc, true); //catch startup-events
	clearKeyPresses();
}

bool CWinSystem::reloadConfiguration()
{
	CLConfig &conf = *theMainConfig;

	CString cnf = conf.getValue("graphics","display");
	printf("   Display variable: \"%s\"\n", cnf.c_str());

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
	}
	updateSize();
	printf("   ...Now working at %dx%d\n", m_W, m_H);

	//visible_tiles variable
	cnf = conf.getValue("graphics", "visible_tiles");
	if(cnf != "")
		m_VisibleTiles = cnf.toInt();

	//OpenGL cursor
	cnf = conf.getValue("user_interface", "opengl_mousecursor");
	if(cnf != "")
		m_OpenGLCursor = (cnf== "true");

	SDL_ShowCursor(m_OpenGLCursor ? SDL_DISABLE : SDL_ENABLE);

	return true;
}

//setting: window[:WxH] or fullscreen[:WxH]
bool CWinSystem::applyDisplaySetting(const CString &setting)
{
	int w = 0, h = 0;
	CString mode = setting;
	int pos = mode.inStr(':');
	if(pos > 0)
	{
		sscanf(mode.mid(pos+1).c_str(), "%dx%d", &w, &h);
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

	if(w <= 0 || h <= 0) {w = 1024; h = 768;}
	if(SDL_SetWindowFullscreen(m_Window, 0) != 0) return false;
	SDL_SetWindowSize(m_Window, w, h);
	SDL_SetWindowPosition(m_Window, SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED);
	return true;
}

void CWinSystem::updateSize()
{
	int w, h;
	SDL_GL_GetDrawableSize(m_Window, &w, &h);
	m_W = w;
	m_H = h;
}

vector<CString> CWinSystem::getFullscreenModes() const
{
	vector<CString> ret;
	int display = SDL_GetWindowDisplayIndex(m_Window);
	for(int i=0; i < SDL_GetNumDisplayModes(display); i++)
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
	for(unsigned int i=0; i < m_Joysticks.size(); i++)
		if(m_Joysticks[i].joystick != nullptr)
			SDL_JoystickClose(m_Joysticks[i].joystick);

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

void CWinSystem::handleSystemEvent(const SDL_Event &event)
{
	switch(event.type)
	{
		case SDL_WINDOWEVENT:
			if(event.window.event == SDL_WINDOWEVENT_SIZE_CHANGED)
				updateSize();
			break;
		case SDL_JOYDEVICEADDED:
			openJoystick(event.jdevice.which);
			break;
		case SDL_JOYDEVICEREMOVED:
			closeJoystick(event.jdevice.which);
			break;
	}
}

int CWinSystem::runLoop( bool (CALLBACKFUN *loopfunc)(), bool swp)
{
	bool quit = false;

	//if loopfunc want to quit for some reason, then is returns false
	while(!quit)
	{
		SDL_Event event;

		while ( SDL_PollEvent(&event) )
		{
			handleSystemEvent(event);

			switch(event.type)
			{
				//Quitting
				case SDL_QUIT:
					quit = true;
					break;

				//Keyboard
				case SDL_KEYDOWN:
					registerKeyPress(event.key);
					break;

				//Joystick
				case SDL_JOYBUTTONDOWN:
				{
					int js = findJoystick(event.jbutton.which);
					if(js >= 0 && event.jbutton.button < m_Joysticks[js].buttonWasPressed.size())
						m_Joysticks[js].buttonWasPressed[event.jbutton.button] = true;
					break;
				}
			}
		}

		quit = quit || !loopfunc();

		if(swp)
			swapBuffers();
	}

	return 0;
}

bool CWinSystem::runLoop(CWidget *widget)
{
	int widgetmessages = widget->onResize(0, 0, m_W, m_H) | widget->onRedraw();
	drawCursor();
	swapBuffers();

	while(!(widgetmessages & WIDGET_QUIT))
	{
		widgetmessages = 0;

		SDL_Event event;

		while ( SDL_PollEvent(&event) )
		{
			handleSystemEvent(event);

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
					vector<int> keys = textToKeys(event.text.text);
					for(unsigned int i=0; i < keys.size(); i++)
						widgetmessages |= widget->onKeyPress(keys[i]);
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

				//Joystick events, emulating key events:
				case SDL_JOYBUTTONDOWN:
				{
					int js = findJoystick(event.jbutton.which);
					if(js < 0) break;
					unsigned int keycode = getJoystickKeyCode(js, event.jbutton.button);
					if(keycode != 0)
						widgetmessages |= widget->onKeyPress(keycode);
					break;
				}
				case SDL_JOYAXISMOTION:
				{
					int js = findJoystick(event.jaxis.which);
					if(js < 0 || event.jaxis.axis > 1) break;

					static bool wasDown[2] = {false, false};
					bool &down = wasDown[event.jaxis.axis];
					float value = float(event.jaxis.value) / 32768.0;

					if(fabsf(value) <= 0.75)
						{down = false;}
					else if(!down)
					{
						down = true;
						unsigned int keycode = getJoystickAxisCode(
							js, event.jaxis.axis, value > 0.0);
						if(keycode != 0)
							widgetmessages |= widget->onKeyPress(keycode);
					}
					break;
				}
			}
		}

		widgetmessages |= widget->onIdle();

		if(widgetmessages & WIDGET_REDRAW)
		{
			widgetmessages |= widget->onRedraw();
			drawCursor();
			swapBuffers();
		}
		else
			{SDL_Delay(5);} //nothing to do: don't keep the CPU busy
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
		{SDL_ShowCursor(SDL_ENABLE);}
	else
		{SDL_ShowCursor(SDL_DISABLE);}
}

void CWinSystem::drawCursor()
{
	if(!m_OpenGLCursor) return;

	static CMouseCursor cursor;

	int x, y;
	SDL_GetMouseState(&x, &y);

	glLoadIdentity();
	glTranslatef(x, m_H-y, 0);

	glScissor(0, 0, m_W, m_H);

	//the rectangle
	glColor3f(1,1,1);
	cursor.draw();
	glBegin(GL_QUADS);
	glTexCoord2f(0,1); glVertex2f( 0,-31);
	glTexCoord2f(1,1); glVertex2f(31,-31);
	glTexCoord2f(1,0); glVertex2f(31, 0 );
	glTexCoord2f(0,0); glVertex2f( 0, 0 );
	glEnd();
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
	for(int i=0; i < SDL_NUM_SCANCODES; i++)
		m_WasPressed[i] = m_WasPressedShifted[i] = false;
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

void CWinSystem::openJoystick(int deviceIndex)
{
	//Joysticks that are present at startup are reported a second time by an event
	if(findJoystick(SDL_JoystickGetDeviceInstanceID(deviceIndex)) >= 0) return;

	SDL_Joystick *js = SDL_JoystickOpen(deviceIndex);
	if(js == nullptr)
	{
		printf("   Couldn't open joystick: %s\n", SDL_GetError());
		return;
	}

	//Use the place of a disconnected joystick, so that a reconnected one keeps working
	unsigned int i = 0;
	while(i < m_Joysticks.size() && m_Joysticks[i].joystick != nullptr) i++;
	if(i == m_Joysticks.size()) m_Joysticks.push_back(SJoystick());

	m_Joysticks[i].joystick = js;
	m_Joysticks[i].buttonWasPressed.assign(SDL_JoystickNumButtons(js), false);

	printf("   Opened joystick %d: %s (%d axes, %d buttons)\n", i,
		SDL_JoystickName(js), SDL_JoystickNumAxes(js), SDL_JoystickNumButtons(js));
}

void CWinSystem::closeJoystick(SDL_JoystickID id)
{
	int i = findJoystick(id);
	if(i < 0) return;

	printf("   Joystick %d was disconnected\n", i);
	SDL_JoystickClose(m_Joysticks[i].joystick);
	m_Joysticks[i].joystick = nullptr;
	m_Joysticks[i].buttonWasPressed.clear();
}

int CWinSystem::findJoystick(SDL_JoystickID id) const
{
	for(unsigned int i=0; i < m_Joysticks.size(); i++)
		if(m_Joysticks[i].joystick != nullptr &&
			SDL_JoystickInstanceID(m_Joysticks[i].joystick) == id)
				return i;
	return -1;
}

bool CWinSystem::joyBtnWasPressed(int js, int c)
{
	if(js < 0 || (unsigned int)js >= m_Joysticks.size() ||
		c < 0 || (unsigned int)c >= m_Joysticks[js].buttonWasPressed.size())
			return false;

	bool ret = m_Joysticks[js].buttonWasPressed[c];
	m_Joysticks[js].buttonWasPressed[c] = false;
	return ret;
}

unsigned int CWinSystem::getJoystickKeyCode(unsigned int /*joystick*/, unsigned int /*button*/)
{
	return 0; //to be overloaded in a derived class
}

unsigned int CWinSystem::getJoystickAxisCode(unsigned int /*joystick*/, unsigned int /*axis*/, bool /*positive*/)
{
	return 0; //to be overloaded in a derived class
}
