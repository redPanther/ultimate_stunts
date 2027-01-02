/***************************************************************************
                          settings.h  -  The settings menu of the game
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

#ifndef SETTINGS_H
#define SETTINGS_H

#include "gamewinsystem.h"
#include "settingsmenu.h"

/*
Connects the settings menu to the configuration file. Some settings here don't
have the same form as in the file: the display mode is split into two settings,
and the keys are shown for one player at a time.
*/
//The languages of the game, each with its value for the settings
std::vector<SSettingOption> getLanguages();

std::vector<SSettingOption> getGearboxes();

//What a style is called in the menus, see gamestyle.h
CString getGameStyleName(const CString &style);

class CGameSettings : public CSettingsMenu
{
public:
	CGameSettings(CGameWinSystem *winsys);

	//To be called when the menu is opened
	void open();

	//(Re)creates all texts and values
	void update();
	int onResize(int x, int y, int w, int h) override; //with F11, the resolutions are others

	//These write to theMainConfig. The caller should make the program use the result.
	void applyChange();
	void applyDefaults(); //of the visible tab

protected:
	CGameWinSystem *m_WinSys;
	int m_KeySet; //whose keys are shown: player 0..3, or 4 for the global keys
	bool m_ShowGamepad; //show the buttons of the gamepad instead of the keys

	CString getValue(const SSetting &setting) const;
	void setValue(const SSetting &setting, const CString &value);
	static CString getQuality(); //the level that fits to the settings, or "custom"
	void setQuality(const CString &quality); //changes many settings
	void setKey(const SSetting &setting, int key);
	void setGamepadButton(const SSetting &setting, int code);
	void addGamepadSettings(const CString &section);
	void selectDevice(); //the one that the selected player probably uses
	SSetting &add(SSetting::eType type, const char *section, const char *field,
		const char *deflt, const char *label, const char *hint = "");
	void addOption(const CString &value, const CString &label, const CString &hint = "");
	void addSizes(int from, int to); //powers of two; 0 = off
	void addSlider(const char *section, const char *field, const char *deflt,
		float min, float max, float step, const char *label, const char *hint = "");
	void addKey(const CString &section, const char *field, const char *deflt, const char *label);
	void addTab(const char *label);
};

#endif
