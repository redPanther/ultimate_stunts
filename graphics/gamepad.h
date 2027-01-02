/***************************************************************************
                          gamepad.h  -  Gamepads, joysticks and steering wheels
                             -------------------
    copyright            : (C) 2026 by the Ultimate Stunts developers
 ***************************************************************************/

/***************************************************************************
 *                                                                         *
 *   This program is free software; you can redistribute it and/or modify  *
 *   it under the terms of the GNU General Public License as published by  *
 *   the Free Software Foundation; either version 2 of the License, or     *
 *   (at your option) any later version.                                   *
 *                                                                         *
 ***************************************************************************/

#ifndef GAMEPAD_H
#define GAMEPAD_H

#include <vector>

#include "SDL.h"

#include "cstring.h"

/*
Every button and every direction of an axis has a code, that can be used like a
key code: SDL key codes are either a unicode character or a scan code with bit 30
set, and these codes start at bit 29.

Devices that SDL knows as a game controller always have the same layout, whatever
the brand is: the numbers of buttons and axes are those of SDL_GameControllerButton
and SDL_GameControllerAxis. For all other devices, they are the raw numbers.

The names in the configuration file are joyNleft, joyNright, joyNup, joyNdown (axis
0 and 1), joyNbuttonM, joyNaxisM+, joyNaxisM- and joyNhatMup etc.
*/

#define JOYSTICK (1 << 29)
#define JOY_NUMCODES (256) //per device
#define MAX_NUM_JOYSTICKS (8)

#define JOY_LEFT (0)
#define JOY_RIGHT (1)
#define JOY_UP (2)
#define JOY_DOWN (3)
#define JOY_BTN (4)
#define MAX_NUM_JOYBUTTONS (128)
#define JOY_AXIS (JOY_BTN + MAX_NUM_JOYBUTTONS) //2 per axis: positive, negative
#define MAX_NUM_JOYAXES (16)
#define JOY_HAT (JOY_AXIS + 2 * MAX_NUM_JOYAXES) //4 per hat: up, right, down, left
#define MAX_NUM_JOYHATS (4)

class CGamepads
{
public:
	CGamepads();
	~CGamepads();

	//Has to be called for all events. Returns the code of a newly pressed
	//button or direction, or 0.
	unsigned int handleEvent(const SDL_Event &event);

	void openAll(); //the devices that are present at startup
	void closeAll();

	float getValue(unsigned int code) const; //0.0 .. 1.0
	bool isPressed(unsigned int code) const
	{ return getValue(code) > 0.5; }
	bool wasPressed(unsigned int code); //since the last call
	void clearPresses();

	bool isConnected(unsigned int joystick) const
	{ return joystick < m_Devices.size() && m_Devices[joystick].joystick != nullptr; }
	CString getDeviceName(unsigned int joystick) const; //"" if not connected

	void rumble(unsigned int joystick, float low, float high, float seconds);

	void setDeadZone(float deadZone)
	{ m_DeadZone = deadZone; }

	//What a code means in menus: SDLK_UP, SDLK_RETURN etc., or 0
	unsigned int getMenuKey(unsigned int code) const;

	static bool isCode(unsigned int code)
	{ return code >= JOYSTICK && code < JOYSTICK + JOY_NUMCODES * MAX_NUM_JOYSTICKS; }
	static unsigned int getJoystick(unsigned int code)
	{ return (code - JOYSTICK) / JOY_NUMCODES; }
	//The same button on another device
	static unsigned int onJoystick(unsigned int code, unsigned int joystick)
	{ return JOYSTICK + joystick * JOY_NUMCODES + (code - JOYSTICK) % JOY_NUMCODES; }

	//For the configuration file
	static CString code2name(unsigned int code);
	static unsigned int name2code(const CString &name); //0 if it's not a valid name

	//For the user, with the names of the buttons of a game controller
	static CString getControllerLabel(unsigned int code);

private:
	struct SDevice
	{
		SDL_Joystick *joystick = nullptr; //nullptr if disconnected
		SDL_GameController *controller = nullptr; //nullptr if unknown to SDL
		std::vector<float> restValue; //of the axes; not 0 for e.g. pedals
		bool down[JOY_NUMCODES];
		bool wasPressed[JOY_NUMCODES];
	};
	std::vector<SDevice> m_Devices;
	float m_DeadZone;

	void open(int deviceIndex);
	void close(SDL_JoystickID id);
	int find(SDL_JoystickID id) const; //-1 if not found

	float getAxis(const SDevice &device, int axis) const; //-1.0 .. 1.0
	static int axisCode(int axis, bool positive);

	unsigned int updateDown(unsigned int joystick, int offset, bool down);
	unsigned int updateAxis(unsigned int joystick, int axis);
};

#endif
