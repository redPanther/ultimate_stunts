/***************************************************************************
                          settings.cpp  -  The settings menu of the game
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

#include <cstdio>

//I18n
#include <libintl.h>
#define _(String) gettext (String)

#include "SDL.h"

#include "lconfig.h"
#include "settings.h"

CGameSettings::CGameSettings(CGameWinSystem *winsys)
{
	m_WinSys = winsys;
	m_KeySet = 0;
	update();
}

/*
----------------------------------------
   THE LIST OF SETTINGS
----------------------------------------
*/

void CGameSettings::addTab(const char *label)
{
	SSettingsTab tab;
	tab.label = label;
	m_Tabs.push_back(tab);
}

SSetting &CGameSettings::add(SSetting::eType type, const char *section, const char *field,
	const char *deflt, const char *label, const char *hint)
{
	std::vector<SSetting> &list = m_Tabs.back().settings;
	list.push_back(SSetting(type, section, field, deflt, label, hint));
	return list.back();
}

void CGameSettings::addOption(const CString &value, const CString &label, const CString &hint)
{
	m_Tabs.back().settings.back().options.push_back(SSettingOption(value, label, hint));
}

void CGameSettings::addSizes(int from, int to)
{
	addOption("0", _("Off"));
	for(int size=from; size <= to; size *= 2)
		addOption(size, size);
}

void CGameSettings::addSlider(const char *section, const char *field, const char *deflt,
	float min, float max, float step, const char *label, const char *hint)
{
	SSetting &s = add(SSetting::eSlider, section, field, deflt, label, hint);
	s.min = min;
	s.max = max;
	s.step = step;
}

void CGameSettings::addKey(const CString &section, const char *field, const char *deflt, const char *label)
{
	add(SSetting::eKey, section.c_str(), field, deflt, label,
		_("Press Enter or click, and then press the new key. Esc cancels."));
}

void CGameSettings::update()
{
	m_DefaultsLabel = _("Defaults");
	m_BackLabel = _("Back");
	m_OnLabel = _("On");
	m_OffLabel = _("Off");
	m_PressKeyLabel = _("Press a key...");

	m_Tabs.clear();

	//GAME
	addTab(_("Game"));
	add(SSetting::eChoice, "simulation", "difficulty", "normal", _("Difficulty"));
	addOption("off", _("Indestructible"), _("Collisions do no damage at all."));
	addOption("easy", _("Easy"), _("Only very hard collisions wreck the car."));
	addOption("normal", _("Normal"), _("Collisions damage the car, and the engine loses power."));
	addOption("hard", _("Hard"), _("A few collisions wreck the car."));
	addOption("classic", _("Classic"), _("Every real collision wrecks the car, like in the original game."));
	addSlider("simulation", "global_t_accel", "1.2", 0.5, 2.0, 0.1,
		_("Game speed"), _("1.0 is real time."));
	add(SSetting::eSwitch, "graphics", "draw_map", "true", _("Show track map"));
	add(SSetting::eSwitch, "graphics", "car_preview", "true", _("Car preview in the menu"));
	add(SSetting::eSwitch, "user_interface", "opengl_mousecursor", "true", _("Colored mouse cursor"),
		_("Switch this off if the mouse feels slow in the menus."));
	add(SSetting::eChoice, "user_interface", "language", "system", _("Language"));
	addOption("system", _("System default"));
	addOption("de_DE", "Deutsch");
	addOption("en", "English");
	addOption("fr_FR", "Fran\347ais");
	addOption("hu_HU", "Magyar");
	addOption("nl_NL", "Nederlands");
	addOption("pt_BR", "Portugu\352s Brasileiro");

	//GRAPHICS
	addTab(_("Graphics"));
	add(SSetting::eSwitch, "display", "fullscreen", "false", _("Full screen"));
	add(SSetting::eChoice, "display", "resolution", "800x600", _("Resolution"));
	if(getValue(m_Tabs.back().settings[0]) == "true")
	{
		m_Tabs.back().settings.back().defaultValue = "desktop";
		addOption("desktop", _("Like the desktop"));
		vector<CString> modes = m_WinSys->getFullscreenModes();
		for(unsigned int i = modes.size(); i > 0; i--) //smallest first
			addOption(modes[i-1], modes[i-1]);
	}
	else
	{
		static const int sizes[][2] = {{800, 600}, {1024, 768}, {1280, 720}, {1280, 960},
			{1366, 768}, {1600, 900}, {1600, 1200}, {1920, 1080}, {2560, 1440}};
		SDL_DisplayMode desktop;
		bool known = SDL_GetDesktopDisplayMode(0, &desktop) == 0;
		for(unsigned int i=0; i < sizeof(sizes) / sizeof(sizes[0]); i++)
		{
			if(known && (sizes[i][0] > desktop.w || sizes[i][1] > desktop.h)) continue;
			CString size;
			size.format("%dx%d", 80, sizes[i][0], sizes[i][1]);
			addOption(size, size);
		}
	}
	add(SSetting::eChoice, "graphics", "antialiasing", "4", _("Smooth edges"),
		_("Anti-aliasing. Works after restarting the game."));
	addOption("0", _("Off"));
	addOption("2", "2x");
	addOption("4", "4x");
	addOption("8", "8x");
	addSlider("graphics", "visible_tiles", "7", 3, 20, 1, _("Viewing distance"),
		_("In track tiles. Lower values are faster."));
	add(SSetting::eChoice, "graphics", "texture_maxsize", "512", _("Texture size"),
		_("Higher values are sharper, but need more memory."));
	addSizes(64, 4096);
	add(SSetting::eChoice, "graphics", "background_size", "512", _("Background size"));
	addSizes(64, 4096);
	add(SSetting::eSwitch, "graphics", "texture_smooth", "true", _("Smooth textures"));

	//EFFECTS
	addTab(_("Effects"));
	add(SSetting::eSwitch, "graphics", "shaders", "true", _("Modern lighting"),
		_("Uses shaders for better light and shadows."));
	add(SSetting::eChoice, "graphics", "shadow_map_size", "2048", _("Shadow quality"),
		_("With modern lighting."));
	addSizes(1024, 4096);
	add(SSetting::eChoice, "graphics", "shadow_size", "256", _("Simple shadows"),
		_("Without modern lighting."));
	addSizes(64, 1024);
	add(SSetting::eChoice, "graphics", "fogmode", "linear", _("Fog"),
		_("Hides the end of the viewing distance."));
	addOption("off", _("Off"));
	addOption("linear", _("Linear"));
	addOption("exp", _("Thick"));
	addOption("exp2", _("Soft"));
	addSlider("graphics", "reflectiondist", "200.0", 0, 500, 25, _("Reflection distance"),
		_("Up to which distance cars reflect their environment."));
	add(SSetting::eSwitch, "graphics", "updatereflection", "true", _("Moving reflections"));
	add(SSetting::eSwitch, "graphics", "lensflare_enable", "true", _("Lens flare"));
	add(SSetting::eSwitch, "animation", "crashsmoke", "true", _("Smoke from damaged cars"));
	add(SSetting::eSwitch, "animation", "enable", "true", _("Moving scenery"));
	addSlider("animation", "watertesselation", "10", 1, 20, 1, _("Water detail"),
		_("Higher values are slower."));

	//SOUND
	addTab(_("Sound"));
	addSlider("sound", "musicvolume", "128", 0, 255, 5.1, _("Music"));
	m_Tabs.back().settings.back().percent = true;
	addSlider("sound", "soundvolume", "128", 0, 255, 5.1, _("Sound effects"));
	m_Tabs.back().settings.back().percent = true;

	//CONTROLS
	addTab(_("Controls"));
	add(SSetting::eChoice, "", "keyset", "0", _("Keys for"), _("Every player has separate keys."));
	for(int i=0; i < 4; i++)
	{
		CString name;
		name.format(_("Player %d"), 40, i+1);
		addOption(i, name);
	}
	addOption("4", _("Everybody"));
	if(m_KeySet == 4)
	{
		addKey("input_global", "nextsong", "f1", _("Next song"));
		addKey("input_global", "pause", "p", _("Pause"));
	}
	else
	{
		static const char *fields[] = {"up", "down", "left", "right",
			"shiftup", "shiftdown", "horn", "camerachange", "cameratoggle"};
		static const char *defaults[4][9] = {
			{"up", "down", "left", "right", ";", "/", "enter", "rshift", "rctrl"},
			{"w", "s", "a", "d", "e", "q", "lalt", "lctrl", "lshift"},
			{"kp8", "kp5", "kp4", "kp6", "kp9", "kp7", "kp0", "kpenter", "kp."},
			{"joy0up", "joy0down", "joy0left", "joy0right", "joy0button0", "joy0button1",
				"kp-", "joy0button2", "joy0button3"}};
		const char *labels[] = {_("Accelerate"), _("Brake / reverse"), _("Left"), _("Right"),
			_("Gear up"), _("Gear down"), _("Horn"), _("Change the camera"), _("Watch another car")};
		CString section = CString("input_player") + CString(m_KeySet);
		for(int i=0; i < 9; i++)
			addKey(section, fields[i], defaults[m_KeySet][i], labels[i]);
	}

	//EXPERT
	addTab(_("Expert"));
	add(SSetting::eChoice, "simulation", "tire_slip_model", "square", _("Tire grip"),
		_("How braking and steering influence each other."));
	addOption("square", _("Arcade"), _("Full grip for braking and steering at the same time."));
	addOption("circleproportional", _("Realistic"), _("Braking and steering share the grip."));
	addOption("circlepriority", _("Steering first"), _("Braking gets the grip that steering doesn't use."));
	addSlider("simulation", "dtmin", "0.005", 0.001, 0.02, 0.001, _("Simulation time step"),
		_("In seconds. Smaller steps are more accurate, but slower."));
	addSlider("simulation", "Nmax", "50", 5, 100, 5, _("Maximum steps per frame"));
	add(SSetting::eSwitch, "graphics", "shadows_smooth", "true", _("Smooth shading"));
	add(SSetting::eChoice, "graphics", "transparency", "blend", _("Transparency"));
	addOption("off", _("Off"));
	addOption("blend", _("On"));
	add(SSetting::eSwitch, "graphics", "zbuffer", "true", _("Z-buffer"),
		_("Keep this on, except for very old computers."));
	addSlider("graphics", "movingobjectlod", "-3", -3, 3, 1, _("Simpler car models"),
		_("Higher values are faster, but uglier."));
	add(SSetting::eChoice, "graphics", "reflection_size", "256", _("Reflection quality"));
	addSizes(64, 1024);
	add(SSetting::eSwitch, "graphics", "updatereflectionallsides", "true",
		_("Reflections: all sides"), _("Update all sides in every frame."));
	add(SSetting::eSwitch, "graphics", "updatereflectionallobjects", "false",
		_("Reflections: all cars"), _("Update all cars in every frame."));
	add(SSetting::eSwitch, "graphics", "reflectiondrawmovingobjects", "false",
		_("Reflections show cars"));
	add(SSetting::eSwitch, "graphics", "trackdisplaylist", "false", _("Display lists"),
		_("Can be faster on some computers."));
	add(SSetting::eSwitch, "graphics", "compiledvertexarray", "true", _("Compiled vertex arrays"),
		_("Can be faster on some computers."));
	addSlider("workaround", "openal_008_dopplerfactor", "1.0", 0.0, 1.0, 0.1, _("Doppler effect"),
		_("Changes the pitch of passing cars."));
	add(SSetting::eSwitch, "workaround", "openal_008_pitch", "false", _("Old OpenAL: limit pitch"),
		_("Only for problems with OpenAL 0.0.8."));
	add(SSetting::eSwitch, "workaround", "dri_i815_pixeltransfer", "false", _("Intel i815 workaround"),
		_("Only for problems with this very old graphics card."));

	//Get all values
	for(unsigned int i=0; i < m_Tabs.size(); i++)
		for(unsigned int j=0; j < m_Tabs[i].settings.size(); j++)
		{
			SSetting &s = m_Tabs[i].settings[j];
			s.value = getValue(s);
		}
}

/*
----------------------------------------
   VALUES
----------------------------------------
*/

CString CGameSettings::getValue(const SSetting &setting) const
{
	if(setting.field == "keyset") return m_KeySet;

	if(setting.section == "display")
	{
		//window[:WxH] or fullscreen[:WxH]
		CString display = theMainConfig->getValue("graphics", "display");
		if(setting.field == "fullscreen")
			return CString(display.mid(0, 10) == "fullscreen");

		int pos = display.inStr(':');
		if(pos >= 0) return display.mid(pos+1);
		return display == "fullscreen" ? "desktop" : "1024x768";
	}

	CString ret = theMainConfig->getValue(setting.section, setting.field);
	if(ret != "") return ret;

	//Missing in older configuration files
	if(setting.field == "difficulty" &&
		theMainConfig->getValue("simulation", "cars_can_crash") == "false")
			return "off";
	return setting.defaultValue;
}

void CGameSettings::setValue(const SSetting &setting, const CString &value)
{
	if(setting.field == "keyset")
		{m_KeySet = CString(value).toInt();}
	else if(setting.field == "fullscreen")
	{
		if(value == getValue(setting)) return; //keep the resolution
		theMainConfig->setValue("graphics", "display", value == "true" ? "fullscreen" : "window:800x600");
	}
	else if(setting.field == "resolution")
	{
		CString mode = theMainConfig->getValue("graphics", "display").mid(0, 10) == "fullscreen" ?
			"fullscreen" : "window";
		if(value != "desktop") mode = mode + ":" + value;
		theMainConfig->setValue("graphics", "display", mode);
	}
	else
		theMainConfig->setValue(setting.section, setting.field, value);
}

void CGameSettings::setKey(const SSetting &setting, int key)
{
	CString oldName = getValue(setting), newName = m_WinSys->key2name(key);

	//A key can only do one thing: exchange the keys if it was already in use
	static const char *fields[] = {"up", "down", "left", "right", "shiftup",
		"shiftdown", "horn", "camerachange", "cameratoggle", "nextsong", "pause"};
	for(int set=0; set <= 4; set++)
	{
		CString section = set == 4 ? CString("input_global") : CString("input_player") + CString(set);
		for(unsigned int i=0; i < sizeof(fields) / sizeof(fields[0]); i++)
		{
			CString used = theMainConfig->getValue(section, fields[i]);
			if(used == "" || int(m_WinSys->name2key(used)) != key) continue;
			if(section == setting.section && setting.field == CString(fields[i])) continue;

			theMainConfig->setValue(section, fields[i], oldName);
			if(set == 4)
				m_Notice.format(_("Key \"%s\" was in use for everybody. It is exchanged with \"%s\"."), 200,
					newName.c_str(), oldName.c_str());
			else
				m_Notice.format(_("Key \"%s\" was in use for player %d. It is exchanged with \"%s\"."), 200,
					newName.c_str(), set+1, oldName.c_str());
		}
	}

	theMainConfig->setValue(setting.section, setting.field, newName);
}

void CGameSettings::applyChange()
{
	SSetting setting = settings()[m_Changed]; //a copy: update() replaces the settings
	if(setting.type == SSetting::eKey)
		setKey(setting, m_NewValue.toInt());
	else
		setValue(setting, m_NewValue);
	update();
}

void CGameSettings::applyDefaults()
{
	std::vector<SSetting> list = settings();
	for(unsigned int i=0; i < list.size(); i++)
		if(list[i].field != "keyset") setValue(list[i], list[i].defaultValue);
	update();
}
