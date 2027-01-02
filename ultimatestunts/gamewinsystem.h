/***************************************************************************
                          gamewinsystem.h  -  Window managing with game key settings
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

#ifndef GAMEWINSYSTEM_H
#define GAMEWINSYSTEM_H

#include <vector> //STL vector template

#include "winsystem.h"
#include "cstring.h"

/**
  *@author CJP
  */

enum ePlayerKey
{
	eShiftUp = 0,
	eShiftDown = 1,
	eHorn = 2,
	eCameraChange = 3,
	eCameraToggle = 4,
	eReset = 5 //put the car back on the road
};

enum ePlayerControl
{
	eUp = 0,
	eDown = 1,
	eLeft = 2,
	eRight = 3,
	eHandbrake = 4
};

enum eGlobalKey
{
	eNextSong = 0,
	ePause = 1,
	eQuit = 2, //end the race
	eRewind = 3 //as long as it is held
};

/*
All gamepads have the same layout. Every player can have one gamepad, that works
together with the keys of that player.
*/
struct SGamepadAction
{
	const char *field; //in section "gamepad" of the configuration file
	const char *defaultValue; //for the first gamepad
};

class CGameWinSystem : public CWinSystem
{
public:
	CGameWinSystem(const CString &caption);
	~CGameWinSystem() override;

	bool reloadConfiguration() override;

	//-1.0 (left) .. 1.0 (right). keys: they only come from keys or the D-pad, not from a stick
	float getPlayerSteering(unsigned int player, bool &keys);
	float getPlayerControlState(ePlayerControl ctl, unsigned int player);
	bool playerKeyWasPressed(ePlayerKey key, unsigned int player);
	bool globalKeyWasPressed(eGlobalKey key);
	bool globalKeyIsDown(eGlobalKey key);
	CString getKeyLabel(eGlobalKey key) const; //on the gamepad, if that was used last

	//The gamepad of a player, for rumble; -1 if there is none
	int getPlayerGamepad(unsigned int player) const;
	void rumble(unsigned int player, float low, float high, float seconds); //the slow and the fast motor, 0.0 - 1.0

	static const SGamepadAction m_GamepadActions[];
	static const unsigned int m_NumGamepadActions;

	//For use in e.g. the menu interface
	unsigned int getKeyFromGlobalKey(eGlobalKey key);

	CString key2name(unsigned int key) const;
	unsigned int name2key(const CString &name) const;

protected:
	/*
	Key codes are a general way to point to boolean input resources
	They have nothing implementation specific
	except that you should not rely on specific meanings of values
	*/

	unsigned int getGlobalKeyCode(eGlobalKey key);
	unsigned int getPlayerKeyCode(ePlayerKey key, unsigned int player);
	unsigned int getPlayerControlCode(ePlayerControl ctl, unsigned int player);

	bool keyCodeWasPressed(unsigned int code);
	float getControlCodeState(unsigned int code);

private:
	static void initKeyNameTranslationTable();
	struct SKeyName
	{
		SKeyName(int k, const CString &n) : key(k), name(n)
		{
		}

		int key;
		CString name;
	};
	static std::vector<SKeyName> m_KeyNames;

	//user-defined key codes
	typedef std::vector<unsigned int> tCodeArray;
	std::vector<tCodeArray> m_PlayerKeyCode;
	std::vector<tCodeArray> m_PlayerControlCode;
	tCodeArray m_GlobalKeyCode;

	tCodeArray m_GamepadCode; //same order as m_GamepadActions; for the first gamepad
	std::vector<int> m_PlayerGamepad; //-1: none
	bool m_Rumble;
	unsigned int getGamepadCode(const char *field, unsigned int gamepad) const;

	void setupKeys(const CString &section, unsigned int player);
};

#endif
