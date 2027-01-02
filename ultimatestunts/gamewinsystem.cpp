/***************************************************************************
                          gamewinsystem.cpp  -  Window managing with game key settings
                             -------------------
    begin                : do sep 16 2004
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

#include <algorithm>
#include <cstdio>

#include "SDL.h"

#include "lconfig.h"

#include "gamewinsystem.h"

//The numbers of the buttons and axes are explained in gamepad.h
const SGamepadAction CGameWinSystem::m_GamepadActions[] = {
	{"up", "joy0axis5+"}, //right trigger
	{"down", "joy0axis4+"}, //left trigger
	{"left", "joy0left"}, //left stick
	{"right", "joy0right"},
	{"shiftup", "joy0button10"}, //right shoulder
	{"shiftdown", "joy0button9"}, //left shoulder
	{"horn", "joy0button2"}, //X
	{"camerachange", "joy0button3"}, //Y
	{"cameratoggle", "joy0button8"}, //right stick click
	{"reset", "joy0button1"}, //B
	{"pause", "joy0button6"}, //start
	{"quit", "joy0button4"}, //back
	{"handbrake", "joy0button0"}, //A
	{"rewind", "joy0button12"} //D-pad down
};
const unsigned int CGameWinSystem::m_NumGamepadActions =
	sizeof(m_GamepadActions) / sizeof(m_GamepadActions[0]);

std::vector<CGameWinSystem::SKeyName> CGameWinSystem::m_KeyNames;

CGameWinSystem::CGameWinSystem(const CString &caption) : CWinSystem(caption)
{
	//allocate the keycode arrays
	for(unsigned int p = 0; p < 4; p++)
	{
		tCodeArray keys(10), controls(5);
		m_PlayerGamepad.push_back(-1);
		m_PlayerKeyCode.push_back(keys);
		m_PlayerControlCode.push_back(controls);
	}
	m_GlobalKeyCode = tCodeArray(10);
	m_GamepadCode = tCodeArray(m_NumGamepadActions);
	m_Rumble = true;

	reloadConfiguration();
}

bool CGameWinSystem::reloadConfiguration()
{
	if(!CWinSystem::reloadConfiguration()) return false;

	CLConfig &conf = *theMainConfig;

	//set default values
	m_GlobalKeyCode[eNextSong] = name2key(conf.getValue("input_global", "nextsong"));
	m_GlobalKeyCode[ePause] = name2key(conf.getValue("input_global", "pause"));

	CString rewind = conf.getValue("input_global", "rewind"); //missing in older configuration files
	m_GlobalKeyCode[eRewind] = name2key(rewind == "" ? "b" : rewind);
	m_GlobalKeyCode[eQuit] = SDLK_ESCAPE;

	for(unsigned int i = 0; i < m_NumGamepadActions; i++)
	{
		CString name = conf.getValue("gamepad", m_GamepadActions[i].field);
		m_GamepadCode[i] = CGamepads::name2code(name == "" ? m_GamepadActions[i].defaultValue : name);
	}
	m_Rumble = conf.getValue("gamepad", "rumble") != "false";

	setupKeys("input_player0", 0);
	setupKeys("input_player1", 1);
	setupKeys("input_player2", 2);
	setupKeys("input_player3", 3);

	return true;
}

CGameWinSystem::~CGameWinSystem()
{
}

void CGameWinSystem::setupKeys(const CString &section, unsigned int player)
{
	CLConfig &conf = *theMainConfig;

	//The default keys of older versions don't exist on every keyboard, e.g. German ones
	static const char *oldKeys[][3] = {{"shiftup", ";", "."}, {"shiftdown", "/", ","}};
	for(const auto &k : oldKeys)
		if(conf.getValue(section, k[0]) == k[1] && SDL_GetScancodeFromKey(k[1][0]) == SDL_SCANCODE_UNKNOWN)
			conf.setValue(section, k[0], k[2]);

	m_PlayerKeyCode[player][eShiftUp] = name2key(conf.getValue(section, "shiftup"));
	m_PlayerKeyCode[player][eShiftDown] = name2key(conf.getValue(section, "shiftdown"));
	m_PlayerKeyCode[player][eHorn] = name2key(conf.getValue(section, "horn"));
	m_PlayerKeyCode[player][eCameraChange] = name2key(conf.getValue(section, "camerachange"));
	m_PlayerKeyCode[player][eCameraToggle] = name2key(conf.getValue(section, "cameratoggle"));
	//These are missing in older configuration files
	static const char *resetKeys[] = {"backspace", "r", "kp+", "joy3button9"};
	CString cnf = conf.getValue(section, "reset");
	m_PlayerKeyCode[player][eReset] = name2key(cnf == "" ? resetKeys[player] : cnf);
	static const char *handbrakeKeys[] = {"space", "f", "kp1", "joy3button5"};
	cnf = conf.getValue(section, "handbrake");
	m_PlayerControlCode[player][eHandbrake] = name2key(cnf == "" ? handbrakeKeys[player] : cnf);
	cnf = conf.getValue(section, "gamepad"); //1 = the first one, 0 = none
	m_PlayerGamepad[player] = cnf == "" ? int(player) : cnf.toInt() - 1;

	m_PlayerControlCode[player][eUp] = name2key(conf.getValue(section, "up"));
	m_PlayerControlCode[player][eDown] = name2key(conf.getValue(section, "down"));
	m_PlayerControlCode[player][eLeft] = name2key(conf.getValue(section, "left"));
	m_PlayerControlCode[player][eRight] = name2key(conf.getValue(section, "right"));
}


// Public interface:

float CGameWinSystem::getPlayerControlState(ePlayerControl ctl, unsigned int player)
{
	float ret = getControlCodeState(getPlayerControlCode(ctl, player));

	int gamepad = getPlayerGamepad(player);
	if(gamepad < 0) return ret;

	static const char *fields[] = {"up", "down", "left", "right", "handbrake"};
	float value = getControlCodeState(getGamepadCode(fields[ctl], gamepad));
	if(value > ret) ret = value;

	//The D-pad can always be used for steering, unless it has another function
	if(ctl == eLeft || ctl == eRight)
	{
		unsigned int code = JOYSTICK + JOY_BTN +
			(ctl == eLeft ? SDL_CONTROLLER_BUTTON_DPAD_LEFT : SDL_CONTROLLER_BUTTON_DPAD_RIGHT);
		bool used = false;
		for(unsigned int i = 0; i < m_GamepadCode.size(); i++)
			if(m_GamepadCode[i] == code) used = true;
		if(!used && m_Gamepads.isPressed(CGamepads::onJoystick(code, gamepad))) ret = 1.0;
	}
	return ret;
}

float CGameWinSystem::getPlayerSteering(unsigned int player, bool &keys)
{
	float stick = 0.0;
	for(ePlayerControl ctl : {eLeft, eRight})
	{
		static const char *fields[] = {"up", "down", "left", "right"};
		const unsigned int code = getPlayerControlCode(ctl, player);
		if(CGamepads::isCode(code)) stick = std::max(stick, getControlCodeState(code));
		const int gamepad = getPlayerGamepad(player);
		if(gamepad >= 0) stick = std::max(stick, getControlCodeState(getGamepadCode(fields[ctl], gamepad)));
	}
	keys = stick < 0.05;
	return getPlayerControlState(eRight, player) - getPlayerControlState(eLeft, player);
}

bool CGameWinSystem::playerKeyWasPressed(ePlayerKey key, unsigned int player)
{
	bool ret = keyCodeWasPressed(getPlayerKeyCode(key, player));

	static const char *fields[] = {"shiftup", "shiftdown", "horn", "camerachange", "cameratoggle", "reset"};
	int gamepad = getPlayerGamepad(player);
	if(gamepad >= 0 && keyCodeWasPressed(getGamepadCode(fields[key], gamepad))) ret = true;
	return ret;
}

bool CGameWinSystem::globalKeyWasPressed(eGlobalKey key)
{
	bool ret = keyCodeWasPressed(getGlobalKeyCode(key));

	if(key == ePause || key == eQuit)
		for(unsigned int player = 0; player < m_PlayerGamepad.size(); player++)
		{
			int gamepad = getPlayerGamepad(player);
			if(gamepad >= 0 && keyCodeWasPressed(getGamepadCode(key == ePause ? "pause" : "quit", gamepad)))
				ret = true;
		}
	return ret;
}

bool CGameWinSystem::globalKeyIsDown(eGlobalKey key)
{
	if(getControlCodeState(getGlobalKeyCode(key)) > 0.5) return true;
	if(key != eRewind) return false;
	for(unsigned int player = 0; player < m_PlayerGamepad.size(); player++)
		if(getPlayerGamepad(player) >= 0 && getControlCodeState(getGamepadCode("rewind", getPlayerGamepad(player))) > 0.5) return true;
	return false;
}

CString CGameWinSystem::getKeyLabel(eGlobalKey key) const
{
	if(m_UsesGamepad && key == eRewind) return CGamepads::getControllerLabel(getGamepadCode("rewind", 0));
	CString ret = key2name(m_GlobalKeyCode[key]);
	ret.toUpper();
	return ret;
}

unsigned int CGameWinSystem::getKeyFromGlobalKey(eGlobalKey key)
{
	return getGlobalKeyCode(key);
}

void CGameWinSystem::initKeyNameTranslationTable()
{
	m_KeyNames.clear();

	//single character key names:
	CString c = " ";
	for(char i = 'a'; i <= 'z'; i++)
	{
		c[0] = i;
		m_KeyNames.push_back(SKeyName(i, c));
	}
	for(char i = '0'; i <= '9'; i++)
	{
		c[0] = i;
		m_KeyNames.push_back(SKeyName(i, c));
	}
	c = "`~!@#$%^&*()-=_+[]{}\\|;\':\",./<>?";
	for(unsigned int i = 0; i < c.length(); i++)
	{
		m_KeyNames.push_back(SKeyName(c[i], c.mid(i, 1)));
	}

	//misc keys
	m_KeyNames.push_back(SKeyName(SDLK_RETURN, "return"));
	m_KeyNames.push_back(SKeyName(SDLK_RETURN, "enter")); //used in the default configuration
	m_KeyNames.push_back(SKeyName(' ', "space"));
	m_KeyNames.push_back(SKeyName(SDLK_TAB, "tab"));
	m_KeyNames.push_back(SKeyName(SDLK_ESCAPE, "escape"));
	m_KeyNames.push_back(SKeyName(SDLK_BACKSPACE, "backspace"));

	//modifier keys
	m_KeyNames.push_back(SKeyName(SDLK_LCTRL, "lctrl"));
	m_KeyNames.push_back(SKeyName(SDLK_RCTRL, "rctrl"));
	m_KeyNames.push_back(SKeyName(SDLK_LSHIFT, "lshift"));
	m_KeyNames.push_back(SKeyName(SDLK_RSHIFT, "rshift"));
	m_KeyNames.push_back(SKeyName(SDLK_LALT, "lalt"));
	m_KeyNames.push_back(SKeyName(SDLK_RALT, "ralt"));
	m_KeyNames.push_back(SKeyName(SDLK_LGUI, "lmeta"));
	m_KeyNames.push_back(SKeyName(SDLK_RGUI, "rmeta"));

	//keypad
	m_KeyNames.push_back(SKeyName(SDLK_KP_0, "kp0"));
	m_KeyNames.push_back(SKeyName(SDLK_KP_1, "kp1"));
	m_KeyNames.push_back(SKeyName(SDLK_KP_2, "kp2"));
	m_KeyNames.push_back(SKeyName(SDLK_KP_3, "kp3"));
	m_KeyNames.push_back(SKeyName(SDLK_KP_4, "kp4"));
	m_KeyNames.push_back(SKeyName(SDLK_KP_5, "kp5"));
	m_KeyNames.push_back(SKeyName(SDLK_KP_6, "kp6"));
	m_KeyNames.push_back(SKeyName(SDLK_KP_7, "kp7"));
	m_KeyNames.push_back(SKeyName(SDLK_KP_8, "kp8"));
	m_KeyNames.push_back(SKeyName(SDLK_KP_9, "kp9"));
	m_KeyNames.push_back(SKeyName(SDLK_KP_ENTER, "kpenter"));
	m_KeyNames.push_back(SKeyName(SDLK_KP_DIVIDE, "kp/"));
	m_KeyNames.push_back(SKeyName(SDLK_KP_MULTIPLY, "kp*"));
	m_KeyNames.push_back(SKeyName(SDLK_KP_PLUS, "kp+"));
	m_KeyNames.push_back(SKeyName(SDLK_KP_MINUS, "kp-"));
	m_KeyNames.push_back(SKeyName(SDLK_KP_PERIOD, "kp."));
	m_KeyNames.push_back(SKeyName(SDLK_KP_EQUALS, "kp="));

	//navigation island
	m_KeyNames.push_back(SKeyName(SDLK_INSERT, "insert"));
	m_KeyNames.push_back(SKeyName(SDLK_DELETE, "delete"));
	m_KeyNames.push_back(SKeyName(SDLK_HOME, "home"));
	m_KeyNames.push_back(SKeyName(SDLK_END, "end"));
	m_KeyNames.push_back(SKeyName(SDLK_PAGEUP, "pageup"));
	m_KeyNames.push_back(SKeyName(SDLK_PAGEDOWN, "pagedown"));

	m_KeyNames.push_back(SKeyName(SDLK_PAUSE, "pause"));

	//function keys
	m_KeyNames.push_back(SKeyName(SDLK_F1, "f1"));
	m_KeyNames.push_back(SKeyName(SDLK_F2, "f2"));
	m_KeyNames.push_back(SKeyName(SDLK_F3, "f3"));
	m_KeyNames.push_back(SKeyName(SDLK_F4, "f4"));
	m_KeyNames.push_back(SKeyName(SDLK_F5, "f5"));
	m_KeyNames.push_back(SKeyName(SDLK_F6, "f6"));
	m_KeyNames.push_back(SKeyName(SDLK_F7, "f7"));
	m_KeyNames.push_back(SKeyName(SDLK_F8, "f8"));
	m_KeyNames.push_back(SKeyName(SDLK_F9, "f9"));
	m_KeyNames.push_back(SKeyName(SDLK_F10, "f10"));
	m_KeyNames.push_back(SKeyName(SDLK_F11, "f11"));
	m_KeyNames.push_back(SKeyName(SDLK_F12, "f12"));

	//cursor keys
	m_KeyNames.push_back(SKeyName(SDLK_UP, "up"));
	m_KeyNames.push_back(SKeyName(SDLK_DOWN, "down"));
	m_KeyNames.push_back(SKeyName(SDLK_LEFT, "left"));
	m_KeyNames.push_back(SKeyName(SDLK_RIGHT, "right"));
}

CString CGameWinSystem::key2name(unsigned int key) const
{
	if(CGamepads::isCode(key)) return CGamepads::code2name(key);

	if(m_KeyNames.size() == 0) initKeyNameTranslationTable();

	for(unsigned int i = 0; i < m_KeyNames.size(); i++)
		if(m_KeyNames[i].key == (int)key)
			return m_KeyNames[i].name;

	//Keys without a name of their own, e.g. national characters
	return CString().format("key%d", 32, key);
}

unsigned int CGameWinSystem::name2key(const CString &name) const
{
	unsigned int code = CGamepads::name2code(name);
	if(code != 0) return code;

	if(m_KeyNames.size() == 0) initKeyNameTranslationTable();

	for(unsigned int i = 0; i < m_KeyNames.size(); i++)
		if(m_KeyNames[i].name == name)
			return m_KeyNames[i].key;

	unsigned int key = 0;
	if(sscanf(name.c_str(), "key%u", &key) == 1)
		return key;

	return 0; //not found
}


//Enum to keycode conversion

unsigned int CGameWinSystem::getGlobalKeyCode(eGlobalKey key)
{
	return m_GlobalKeyCode[key];
}

unsigned int CGameWinSystem::getPlayerKeyCode(ePlayerKey key, unsigned int player)
{
	return m_PlayerKeyCode[player][key];
}

unsigned int CGameWinSystem::getPlayerControlCode(ePlayerControl ctl, unsigned int player)
{
	return m_PlayerControlCode[player][ctl];
}


//Get state from keycode

bool CGameWinSystem::keyCodeWasPressed(unsigned int code)
{
	return CGamepads::isCode(code) ? m_Gamepads.wasPressed(code) : wasPressed(code);
}

float CGameWinSystem::getControlCodeState(unsigned int code)
{
	return CGamepads::isCode(code) ? m_Gamepads.getValue(code) : float(getKeyState(code));
}


//Gamepads

unsigned int CGameWinSystem::getGamepadCode(const char *field, unsigned int gamepad) const
{
	for(unsigned int i = 0; i < m_NumGamepadActions; i++)
		if(CString(field) == CString(m_GamepadActions[i].field) && m_GamepadCode[i] != 0)
			return CGamepads::onJoystick(m_GamepadCode[i], gamepad);
	return 0;
}

int CGameWinSystem::getPlayerGamepad(unsigned int player) const
{
	int ret = m_PlayerGamepad[player];
	return ret >= 0 && m_Gamepads.isConnected(ret) ? ret : -1;
}

void CGameWinSystem::rumble(unsigned int player, float low, float high, float seconds)
{
	int gamepad = getPlayerGamepad(player);
	if(m_Rumble && gamepad >= 0) m_Gamepads.rumble(gamepad, low, high, seconds);
}
