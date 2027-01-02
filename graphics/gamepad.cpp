/***************************************************************************
                          gamepad.cpp  -  Gamepads, joysticks and steering wheels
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

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>

#include "gamepad.h"
#include "debug.h"

//An axis counts as a pressed button above PRESS, until it is below RELEASE
#define PRESS_LEVEL 0.6
#define RELEASE_LEVEL 0.4

CGamepads::CGamepads()
{
	m_DeadZone = 0.15;
}

CGamepads::~CGamepads()
{
	closeAll();
}

/*
----------------------------------------
   DEVICES
----------------------------------------
*/

void CGamepads::openAll()
{
	for(int i = 0; i < SDL_NumJoysticks(); i++)
		open(i);
}

void CGamepads::closeAll()
{
	for(unsigned int i = 0; i < m_Devices.size(); i++)
		if(m_Devices[i].joystick != nullptr)
			close(SDL_JoystickInstanceID(m_Devices[i].joystick));
}

void CGamepads::open(int deviceIndex)
{
	//Devices that are present at startup are reported a second time by an event
	if(find(SDL_JoystickGetDeviceInstanceID(deviceIndex)) >= 0) return;

	SDevice d;
	d.controller = nullptr;
	if(SDL_IsGameController(deviceIndex))
		d.controller = SDL_GameControllerOpen(deviceIndex);
	d.joystick = d.controller != nullptr ?
		SDL_GameControllerGetJoystick(d.controller) :
		SDL_JoystickOpen(deviceIndex);
	if(d.joystick == nullptr)
	{
		printf("   Couldn't open joystick: %s\n", SDL_GetError());
		return;
	}
	memset(d.down, 0, sizeof(d.down));
	memset(d.wasPressed, 0, sizeof(d.wasPressed));

	//Pedals and triggers of unknown devices can rest at the end of the axis
	if(d.controller == nullptr)
		for(int i = 0; i < SDL_JoystickNumAxes(d.joystick); i++)
		{
			Sint16 value = 0;
			SDL_JoystickGetAxisInitialState(d.joystick, i, &value);
			d.restValue.push_back(value < -24000 ? -1.0 : (value > 24000 ? 1.0 : 0.0));
		}

	//Use the place of a disconnected device, so that a reconnected one keeps working
	unsigned int i = 0;
	while(i < m_Devices.size() && m_Devices[i].joystick != nullptr) i++;
	if(i == MAX_NUM_JOYSTICKS)
	{
		printf("   Too many joysticks\n");
		if(d.controller != nullptr) SDL_GameControllerClose(d.controller);
		else SDL_JoystickClose(d.joystick);
		return;
	}
	if(i == m_Devices.size()) m_Devices.push_back(d);
	else m_Devices[i] = d;

	debugPrint("   Opened %s %u: %s\n", d.controller != nullptr ? "gamepad" : "joystick",
		i, getDeviceName(i).c_str());
}

void CGamepads::close(SDL_JoystickID id)
{
	int i = find(id);
	if(i < 0) return;

	SDevice &d = m_Devices[i];
	if(d.controller != nullptr) SDL_GameControllerClose(d.controller);
	else SDL_JoystickClose(d.joystick);
	d.controller = nullptr;
	d.joystick = nullptr;
	memset(d.down, 0, sizeof(d.down));
	memset(d.wasPressed, 0, sizeof(d.wasPressed));
	debugPrint("   Joystick %d was disconnected\n", i);
}

int CGamepads::find(SDL_JoystickID id) const
{
	for(unsigned int i = 0; i < m_Devices.size(); i++)
		if(m_Devices[i].joystick != nullptr && SDL_JoystickInstanceID(m_Devices[i].joystick) == id)
			return i;
	return -1;
}

CString CGamepads::getDeviceName(unsigned int joystick) const
{
	if(!isConnected(joystick)) return "";
	const char *name = SDL_JoystickName(m_Devices[joystick].joystick);
	return name != nullptr ? name : "?";
}

void CGamepads::rumble(unsigned int joystick, float low, float high, float seconds)
{
	if(!isConnected(joystick)) return;
	auto level = [](float strength)
	{ return Uint16(65535.0 * std::clamp(strength, 0.0f, 1.0f)); };
	SDL_JoystickRumble(m_Devices[joystick].joystick, level(low), level(high), Uint32(1000.0 * seconds));
}

/*
----------------------------------------
   STATE
----------------------------------------
*/

float CGamepads::getAxis(const SDevice &d, int axis) const
{
	float value;
	if(d.controller != nullptr)
	{
		if(axis >= SDL_CONTROLLER_AXIS_MAX) return 0.0;
		value = SDL_GameControllerGetAxis(d.controller, SDL_GameControllerAxis(axis)) / 32767.0;
	}
	else
	{
		if(axis >= int(d.restValue.size())) return 0.0;
		value = SDL_JoystickGetAxis(d.joystick, axis) / 32767.0;
		//-1..1 becomes 0..1 if it rests at -1, and -1..0 if it rests at 1
		if(d.restValue[axis] != 0.0f) value = 0.5f * (value - d.restValue[axis]);
	}

	float size = fabsf(value);
	if(size <= m_DeadZone) return 0.0;
	size = (size - m_DeadZone) / (1.0f - m_DeadZone);
	if(size > 1.0f) size = 1.0;
	return value < 0.0f ? -size : size;
}

int CGamepads::axisCode(int axis, bool positive)
{
	if(axis == 0) return positive ? JOY_RIGHT : JOY_LEFT;
	if(axis == 1) return positive ? JOY_DOWN : JOY_UP;
	return JOY_AXIS + 2 * axis + (positive ? 0 : 1);
}

float CGamepads::getValue(unsigned int code) const
{
	if(!isCode(code) || !isConnected(getJoystick(code))) return 0.0;

	const SDevice &d = m_Devices[getJoystick(code)];
	int offset = (code - JOYSTICK) % JOY_NUMCODES;

	if(offset >= JOY_HAT)
	{
		static const int masks[] = {SDL_HAT_UP, SDL_HAT_RIGHT, SDL_HAT_DOWN, SDL_HAT_LEFT};
		int hat = (offset - JOY_HAT) / 4;
		if(d.controller != nullptr || hat >= SDL_JoystickNumHats(d.joystick)) return 0.0;
		return (SDL_JoystickGetHat(d.joystick, hat) & masks[(offset - JOY_HAT) % 4]) ? 1.0 : 0.0;
	}

	if(offset >= JOY_BTN && offset < JOY_AXIS)
	{
		int button = offset - JOY_BTN;
		if(d.controller != nullptr)
			return button < SDL_CONTROLLER_BUTTON_MAX &&
				SDL_GameControllerGetButton(d.controller, SDL_GameControllerButton(button));
		return button < SDL_JoystickNumButtons(d.joystick) &&
			SDL_JoystickGetButton(d.joystick, button);
	}

	int axis;
	bool positive;
	if(offset < JOY_BTN)
	{
		axis = (offset == JOY_LEFT || offset == JOY_RIGHT) ? 0 : 1;
		positive = offset == JOY_RIGHT || offset == JOY_DOWN;
	}
	else
	{
		axis = (offset - JOY_AXIS) / 2;
		positive = (offset - JOY_AXIS) % 2 == 0;
	}
	float value = getAxis(d, axis);
	if(!positive) value = -value;
	return value > 0.0f ? value : 0.0f;
}

unsigned int CGamepads::updateDown(unsigned int joystick, int offset, bool down)
{
	SDevice &d = m_Devices[joystick];
	bool pressed = down && !d.down[offset];
	d.down[offset] = down;
	if(!pressed) return 0;

	d.wasPressed[offset] = true;
	return JOYSTICK + JOY_NUMCODES * joystick + offset;
}

unsigned int CGamepads::updateAxis(unsigned int joystick, int axis)
{
	if(axis >= MAX_NUM_JOYAXES) return 0;

	float value = getAxis(m_Devices[joystick], axis);
	unsigned int ret = 0;
	for(int i = 0; i < 2; i++)
	{
		int offset = axisCode(axis, i == 0);
		float level = i == 0 ? value : -value;
		bool wasDown = m_Devices[joystick].down[offset];
		unsigned int code = updateDown(joystick, offset, level > (wasDown ? RELEASE_LEVEL : PRESS_LEVEL));
		if(code != 0) ret = code;
	}
	return ret;
}

unsigned int CGamepads::handleEvent(const SDL_Event &event)
{
	switch(event.type)
	{
		case SDL_JOYDEVICEADDED:
			open(event.jdevice.which);
			break;
		case SDL_JOYDEVICEREMOVED:
			close(event.jdevice.which);
			break;

		//Known game controllers also send the events for joysticks. Ignore those.
		case SDL_CONTROLLERBUTTONDOWN:
		case SDL_CONTROLLERBUTTONUP:
		{
			int i = find(event.cbutton.which);
			if(i < 0 || event.cbutton.button >= MAX_NUM_JOYBUTTONS) break;
			return updateDown(i, JOY_BTN + event.cbutton.button, event.cbutton.state == SDL_PRESSED);
		}
		case SDL_CONTROLLERAXISMOTION:
		{
			int i = find(event.caxis.which);
			if(i < 0) break;
			return updateAxis(i, event.caxis.axis);
		}
		case SDL_JOYBUTTONDOWN:
		case SDL_JOYBUTTONUP:
		{
			int i = find(event.jbutton.which);
			if(i < 0 || m_Devices[i].controller != nullptr ||
				event.jbutton.button >= MAX_NUM_JOYBUTTONS) break;
			return updateDown(i, JOY_BTN + event.jbutton.button, event.jbutton.state == SDL_PRESSED);
		}
		case SDL_JOYAXISMOTION:
		{
			int i = find(event.jaxis.which);
			if(i < 0 || m_Devices[i].controller != nullptr) break;
			return updateAxis(i, event.jaxis.axis);
		}
		case SDL_JOYHATMOTION:
		{
			int i = find(event.jhat.which);
			if(i < 0 || m_Devices[i].controller != nullptr || event.jhat.hat >= MAX_NUM_JOYHATS) break;
			static const int masks[] = {SDL_HAT_UP, SDL_HAT_RIGHT, SDL_HAT_DOWN, SDL_HAT_LEFT};
			unsigned int ret = 0;
			for(int j = 0; j < 4; j++)
			{
				unsigned int code = updateDown(i, JOY_HAT + 4 * event.jhat.hat + j,
					(event.jhat.value & masks[j]) != 0);
				if(code != 0) ret = code;
			}
			return ret;
		}
	}
	return 0;
}

bool CGamepads::wasPressed(unsigned int code)
{
	if(!isCode(code) || !isConnected(getJoystick(code))) return false;

	bool &pressed = m_Devices[getJoystick(code)].wasPressed[(code - JOYSTICK) % JOY_NUMCODES];
	bool ret = pressed;
	pressed = false;
	return ret;
}

void CGamepads::clearPresses()
{
	for(unsigned int i = 0; i < m_Devices.size(); i++)
		memset(m_Devices[i].wasPressed, 0, sizeof(m_Devices[i].wasPressed));
}

unsigned int CGamepads::getMenuKey(unsigned int code) const
{
	if(!isCode(code) || !isConnected(getJoystick(code))) return 0;

	int offset = (code - JOYSTICK) % JOY_NUMCODES;
	switch(offset)
	{
		case JOY_LEFT: return SDLK_LEFT;
		case JOY_RIGHT: return SDLK_RIGHT;
		case JOY_UP: return SDLK_UP;
		case JOY_DOWN: return SDLK_DOWN;
		case JOY_HAT: return SDLK_UP;
		case JOY_HAT + 1: return SDLK_RIGHT;
		case JOY_HAT + 2: return SDLK_DOWN;
		case JOY_HAT + 3: return SDLK_LEFT;
	}

	if(m_Devices[getJoystick(code)].controller == nullptr)
	{
		if(offset == JOY_BTN) return SDLK_RETURN;
		if(offset == JOY_BTN + 1) return SDLK_ESCAPE;
		return 0;
	}

	switch(offset - JOY_BTN)
	{
		case SDL_CONTROLLER_BUTTON_A:
		case SDL_CONTROLLER_BUTTON_START: return SDLK_RETURN;
		case SDL_CONTROLLER_BUTTON_B:
		case SDL_CONTROLLER_BUTTON_BACK: return SDLK_ESCAPE;
		case SDL_CONTROLLER_BUTTON_DPAD_UP: return SDLK_UP;
		case SDL_CONTROLLER_BUTTON_DPAD_DOWN: return SDLK_DOWN;
		case SDL_CONTROLLER_BUTTON_DPAD_LEFT: return SDLK_LEFT;
		case SDL_CONTROLLER_BUTTON_DPAD_RIGHT: return SDLK_RIGHT;
		case SDL_CONTROLLER_BUTTON_LEFTSHOULDER: return SDLK_PAGEUP;
		case SDL_CONTROLLER_BUTTON_RIGHTSHOULDER: return SDLK_PAGEDOWN;
	}
	return 0;
}

/*
----------------------------------------
   NAMES
----------------------------------------
*/

static const char *directionNames[] = {"left", "right", "up", "down"};
static const char *hatNames[] = {"up", "right", "down", "left"};

CString CGamepads::code2name(unsigned int code)
{
	if(!isCode(code)) return "";

	unsigned int joystick = getJoystick(code);
	int offset = (code - JOYSTICK) % JOY_NUMCODES;
	CString ret;
	if(offset < JOY_BTN)
		ret.format("joy%u%s", 40, joystick, directionNames[offset]);
	else if(offset < JOY_AXIS)
		ret.format("joy%ubutton%d", 40, joystick, offset - JOY_BTN);
	else if(offset < JOY_HAT)
		ret.format("joy%uaxis%d%c", 40, joystick, (offset - JOY_AXIS) / 2, (offset - JOY_AXIS) % 2 ? '-' : '+');
	else if(offset < JOY_HAT + 4 * MAX_NUM_JOYHATS)
		ret.format("joy%uhat%d%s", 40, joystick, (offset - JOY_HAT) / 4, hatNames[(offset - JOY_HAT) % 4]);
	return ret;
}

unsigned int CGamepads::name2code(const CString &name)
{
	if(name.mid(0, 3) != "joy" || name.length() < 5 || name[3] < '0' || name[3] >= '0' + MAX_NUM_JOYSTICKS)
		return 0;

	unsigned int base = JOYSTICK + JOY_NUMCODES * (name[3] - '0');
	CString rest = name.mid(4);

	for(int i = 0; i < 4; i++)
		if(rest == CString(directionNames[i])) return base + i;

	int number = -1;
	char sign = 0;
	if(sscanf(rest.c_str(), "button%d", &number) == 1)
		return number >= 0 && number < MAX_NUM_JOYBUTTONS ? base + JOY_BTN + number : 0;

	if(sscanf(rest.c_str(), "axis%d%c", &number, &sign) == 2)
		return number >= 0 && number < MAX_NUM_JOYAXES && (sign == '+' || sign == '-') ?
			base + axisCode(number, sign == '+') :
			0;

	char direction[8] = "";
	if(sscanf(rest.c_str(), "hat%d%7s", &number, direction) == 2 && number >= 0 && number < MAX_NUM_JOYHATS)
		for(int i = 0; i < 4; i++)
			if(strcmp(direction, hatNames[i]) == 0) return base + JOY_HAT + 4 * number + i;

	return 0;
}

CString CGamepads::getControllerLabel(unsigned int code)
{
	if(!isCode(code)) return "";

	int offset = (code - JOYSTICK) % JOY_NUMCODES;
	switch(offset)
	{
		case JOY_LEFT: return "LS \253";
		case JOY_RIGHT: return "LS \273";
		case JOY_UP: return "LS +";
		case JOY_DOWN: return "LS -";
	}

	if(offset >= JOY_BTN && offset < JOY_BTN + SDL_CONTROLLER_BUTTON_DPAD_RIGHT + 1)
	{
		static const char *names[] = {"A", "B", "X", "Y", "Back", "Guide", "Start",
			"LS click", "RS click", "LB", "RB", "D-pad +", "D-pad -", "D-pad \253", "D-pad \273"};
		return names[offset - JOY_BTN];
	}

	if(offset == JOY_AXIS + 2 * SDL_CONTROLLER_AXIS_RIGHTX) return "RS \273";
	if(offset == JOY_AXIS + 2 * SDL_CONTROLLER_AXIS_RIGHTX + 1) return "RS \253";
	if(offset == JOY_AXIS + 2 * SDL_CONTROLLER_AXIS_RIGHTY) return "RS -";
	if(offset == JOY_AXIS + 2 * SDL_CONTROLLER_AXIS_RIGHTY + 1) return "RS +";
	if(offset == JOY_AXIS + 2 * SDL_CONTROLLER_AXIS_TRIGGERLEFT) return "LT";
	if(offset == JOY_AXIS + 2 * SDL_CONTROLLER_AXIS_TRIGGERRIGHT) return "RT";

	return code2name(code).mid(4);
}
