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

#include <cctype>
#include <cmath>
#include <cstdio>

#include "retro.h"
#include "translate.h"

#include "SDL.h"

#include "gamestyle.h"
#include "lconfig.h"
#include "mediaplayer.h"
#include "settings.h"
#include "utf8.h"

CGameSettings::CGameSettings(CGameWinSystem *winsys)
{
	m_WinSys = winsys;
	m_KeySet = 0;
	m_ShowGamepad = false;
	update();
}

void CGameSettings::open()
{
	reset();
	selectDevice();
	update();
}

void CGameSettings::selectDevice()
{
	m_ShowGamepad = m_KeySet < 4 && m_WinSys->getPlayerGamepad(m_KeySet) >= 0;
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

std::vector<SSettingOption> getLanguages()
{
	//Every language in its own words. ISO 8859-1, like the font
	return {{"en", "English"}, {"de_DE", "Deutsch"}, {"fr_FR", "Fran\347ais"}, {"hu_HU", "Magyar"},
		{"nl_NL", "Nederlands"}, {"pt_BR", "Portugu\352s Brasileiro"}};
}

std::vector<SSettingOption> getGearboxes()
{
	return {{"automatic", _("Automatic"), _("The gears change by themselves.")},
		{"manual", _("Manual"), _("You change the gears. Reverse is below the first gear.")}};
}

CString getGameStyleName(const CString &style)
{
	return style == "modern" ? _("Modern") : (style == "retro" ? _("Retro") : (style == "classic" ? _("Pure 1990") : _("Custom")));
}

void CGameSettings::addSizes(int from, int to)
{
	addOption("0", _("Off"));
	for(int size = from; size <= to; size *= 2)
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

int CGameSettings::onResize(int x, int y, int w, int h)
{
	update();
	return CSettingsMenu::onResize(x, y, w, h);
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
	add(SSetting::eChoice, "", "gamestyle", "modern", _("Game style"),
		_("Sets many settings at once, but not how the cars drive. F2 in the main menu changes it too."));
	addOption("modern", getGameStyleName("modern"), _("Everything that this game can do."));
	addOption("retro", getGameStyleName("retro"), _("The look and sound of 1990, with all help."));
	addOption("classic", getGameStyleName("classic"), _("Large pixels, always a clear day, and no map, mirrors, ghost car or other help."));
	if(hasCustomGameStyle()) addOption("custom", getGameStyleName("custom"), _("Your own settings. They are kept when you choose another style."));
	add(SSetting::eChoice, "user_interface", "language", "system", _("Language"));
	addOption("system", _("System default"));
	for(const SSettingOption &language : getLanguages())
		addOption(language.value, language.label);
	add(SSetting::eChoice, "simulation", "difficulty", "normal", _("Difficulty"));
	addOption("off", _("Indestructible"), _("Collisions do no damage at all."));
	addOption("easy", _("Easy"), _("Only very hard collisions wreck the car."));
	addOption("normal", _("Normal"), _("Collisions damage the car, and the engine loses power."));
	addOption("hard", _("Hard"), _("A few collisions wreck the car."));
	addOption("classic", _("Classic"), _("Every real collision wrecks the car, like in the original game."));
	add(SSetting::eChoice, "simulation", "handling", "sport", _("Driving physics"));
	addOption("classic", _("Classic"), _("Like in older versions: the cars almost never slide."));
	addOption("arcade", _("Arcade"), _("Much grip, and drifts that are easy to control."));
	addOption("sport", _("Sport"), _("Realistic tires with some help. Pull the handbrake to drift."));
	addOption("simulation", _("Simulation"), _("No driving aids: the wheels can lock and spin."));
	add(SSetting::eSwitch, "simulation", "power_gear", "false", _("Power gear"),
		_("As in 1990: in the highest gear, a hill makes you even faster."));
	add(SSetting::eChoice, "simulation", "gearbox", "automatic", _("Gearbox"));
	for(const SSettingOption &gearbox : getGearboxes())
		addOption(gearbox.value, gearbox.label, gearbox.hint);
	addSlider("simulation", "global_t_accel", "1.2", 0.5, 2.0, 0.1,
		_("Game speed"), _("1.0 is real time."));
	add(SSetting::eChoice, "simulation", "time_of_day", "track", _("Time of day"));
	addOption("track", _("Like the track"));
	addOption("morning", _("Morning"));
	addOption("day", _("Day"));
	addOption("evening", _("Evening"));
	addOption("night", _("Night"), _("With headlights."));
	addOption("random", _("Random"));
	add(SSetting::eChoice, "simulation", "weather", "track", _("Weather"));
	addOption("track", _("Like the track"));
	addOption("clear", _("Clear"));
	addOption("cloudy", _("Cloudy"));
	addOption("fog", _("Fog"));
	addOption("rain", _("Rain"), _("The road is slippery."));
	addOption("random", _("Random"));
	add(SSetting::eSwitch, "simulation", "allow_reset", "true", _("Back to the road"),
		_("A key puts your car back on the road. See Controls."));
	add(SSetting::eChoice, "simulation", "corner_help", "auto", _("Help in corners"));
	addOption("auto", _("Like the difficulty"), _("Full help if the difficulty is easy, otherwise none."));
	addOption("off", _("Off"));
	addOption("brakes", _("Brakes"), _("The car brakes when it is too fast for the next corner."));
	addOption("full", _("Full"), _("The car brakes early, and helps you to steer."));
	add(SSetting::eSwitch, "simulation", "key_help", "true", _("Easy steering with keys"),
		_("A key only steers as much as the corner needs."));
	add(SSetting::eSwitch, "simulation", "road_signs", "true", _("Road signs"),
		_("They warn of corners and stunts. Blue ones show the speed that you need."));
	add(SSetting::eSwitch, "simulation", "co_driver", "true", _("Co-driver"),
		_("Shows the next corner and its speed. Red means that you are too fast."));
	add(SSetting::eSwitch, "simulation", "signpost", "true", _("Signpost"),
		_("Shows the way after a spin, or when you have left the road."));
	add(SSetting::eSwitch, "simulation", "ghost", "true", _("Ghost car"),
		_("Race against your own best time on every track."));
	add(SSetting::eSwitch, "simulation", "stunt_points", "true", _("Show stunt points"),
		_("Points for jumps, rolls, loopings and drifts."));
	add(SSetting::eSwitch, "simulation", "slow_motion", "true", _("Slow motion replays"),
		_("Shows crashes, and the best stunt after the finish. Only with one player."));
	add(SSetting::eChoice, "graphics", "speed_effect", "normal", _("Feeling of speed"),
		_("At high speeds, the view gets wider, and you hear the wind."));
	addOption("off", _("Off"));
	addOption("normal", _("Normal"));
	addOption("strong", _("Strong"));
	add(SSetting::eSwitch, "graphics", "driver_names", "true", _("Names above the cars"));
	add(SSetting::eChoice, "graphics", "draw_map", "true", _("Track map"), _("The place and the points are on the other side."));
	addOption("true", _("Left"));
	addOption("right", _("Right"));
	addOption("false", _("Off"));
	add(SSetting::eSwitch, "graphics", "car_preview", "true", _("3D pictures in the menu"));
	add(SSetting::eSwitch, "user_interface", "demo", "true", _("Demo race"),
		_("At the start, and when nobody uses the menu."));
	add(SSetting::eChoice, "user_interface", "holidays", "on", _("Holidays"));
	addOption("on", _("On the day"), _("Some decoration on holidays."));
	addOption("off", _("Off"));
	addOption("christmas", _("Christmas"), _("Every day."));
	addOption("newyear", _("New Year"), _("Every day."));
	addOption("easter", _("Easter"), _("Every day."));
	addOption("april", _("April 1"), _("Every day."));
	addOption("halloween", _("Halloween"), _("Every day."));
	add(SSetting::eSwitch, "user_interface", "opengl_mousecursor", "true", _("Colored mouse cursor"),
		_("Switch this off if the mouse feels slow in the menus."));

	//GRAPHICS
	addTab(_("Graphics"));
	add(SSetting::eChoice, "graphics", "style", "modern", _("Graphics style"));
	addOption("modern", _("Modern"));
	addOption("1990", _("Retro"), _("Large pixels, plain colors and no shadows."));
	if(isRetroStyle())
	{
		add(SSetting::eChoice, "graphics", "retro_pixels", "medium", _("Size of the pixels"));
		addOption("large", _("Large"), _("As in the original, with 200 lines."));
		addOption("medium", _("Medium"));
		addOption("small", _("Small"), _("Only the colors are like in 1990."));
	}
	add(SSetting::eChoice, "", "quality", "high", _("Graphics quality"),
		_("Sets many of the graphics settings and effects at once."));
	addOption("low", _("Low"), _("For slow computers."));
	addOption("medium", _("Medium"));
	addOption("high", _("High"), _("The default. For most computers with a graphics card."));
	addOption("maximum", _("Maximum"), _("Everything at full quality, for fast graphics cards."));
	if(getQuality() == "custom") addOption("custom", _("Custom"), _("You have changed single settings."));
	const unsigned int fullscreen = m_Tabs.back().settings.size();
	add(SSetting::eSwitch, "display", "fullscreen", "false", _("Full screen"), _("F11 switches it everywhere, also in a race."));
	add(SSetting::eChoice, "display", "resolution", "800x600", _("Resolution"));
	if(getValue(m_Tabs.back().settings[fullscreen]) == "true")
	{
		m_Tabs.back().settings.back().defaultValue = "desktop";
		addOption("desktop", _("Like the desktop"));
		std::vector<CString> modes = m_WinSys->getFullscreenModes();
		for(unsigned int i = modes.size(); i > 0; i--) //smallest first
			addOption(modes[i - 1], modes[i - 1]);
	}
	else
	{
		static const int sizes[][2] = {{800, 600}, {1024, 768}, {1280, 720}, {1280, 960},
			{1366, 768}, {1600, 900}, {1600, 1200}, {1920, 1080}, {2560, 1440}};
		SDL_DisplayMode desktop;
		bool known = SDL_GetDesktopDisplayMode(0, &desktop) == 0;
		for(unsigned int i = 0; i < sizeof(sizes) / sizeof(sizes[0]); i++)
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
	add(SSetting::eChoice, "graphics", "vsync", "on", _("Vertical sync"),
		_("Synchronizes the frame rate with the monitor."));
	addOption("off", _("Off"), _("As many frames as possible; the picture can tear."));
	addOption("on", _("On"));
	addOption("adaptive", _("Adaptive"), _("Less stutter when the computer is too slow. Not on every graphics card."));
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
	add(SSetting::eSwitch, "graphics", "realistic_sky", "true", _("Realistic sky"),
		_("Moving clouds, sun and stars. Needs modern lighting."));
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
	add(SSetting::eSwitch, "graphics", "mirrors", "true", _("Rear mirrors"),
		_("When you see the road from inside the car, and there are other cars."));
	add(SSetting::eSwitch, "graphics", "lensflare_enable", "true", _("Lens flare"));
	add(SSetting::eSwitch, "animation", "effects", "true", _("Sparks, dents, skid marks"),
		_("Dents need modern lighting."));
	add(SSetting::eSwitch, "animation", "crashsmoke", "true", _("Smoke from damaged cars"));
	add(SSetting::eSwitch, "animation", "enable", "true", _("Moving scenery"));
	addSlider("animation", "watertesselation", "10", 1, 20, 1, _("Water detail"),
		_("Higher values are slower."));

	//SOUND
	addTab(_("Sound"));
	addSlider("sound", "musicvolume", "128", 0, 255, 5.1, _("Music"));
	m_Tabs.back().settings.back().percent = true;
	addSlider("sound", "enginevolume", "128", 0, 255, 5.1, _("Engines"));
	m_Tabs.back().settings.back().percent = true;
	addSlider("sound", "soundvolume", "128", 0, 255, 5.1, _("Sound effects"));
	m_Tabs.back().settings.back().percent = true;
	if(CMediaPlayer::isSupported())
	{
		add(SSetting::eChoice, "sound", "music_source", "game", _("Music from"));
		addOption("game", _("The game"));
		addOption("computer", _("Other programs"), _("Spotify, a browser etc., if something is playing there."));
	}
	add(SSetting::eSwitch, "sound", "show_song", "true", _("Song title"),
		_("Shows the title when another song starts."));
	add(SSetting::eChoice, "sound", "style", "graphics", _("Sound style"));
	addOption("graphics", _("Like the graphics"), _("Retro sounds with the retro graphics."));
	addOption("modern", _("Modern"));
	addOption("1990", _("Retro"), _("Engines and crashes like on an old sound card."));

	//CONTROLS
	addTab(_("Controls"));
	add(SSetting::eChoice, "", "keyset", "0", _("Keys for"), _("Every player has separate keys."));
	for(int i = 0; i < 4; i++)
	{
		CString name;
		name.format(_("Player %d"), 40, i + 1);
		addOption(i, name);
	}
	addOption("4", _("Everybody"));
	if(m_KeySet == 4)
	{
		addKey("input_global", "nextsong", "f1", _("Next song"));
		addKey("input_global", "pause", "p", _("Pause"));
		addKey("input_global", "rewind", "b", _("Turn back time"));
	}
	else
	{
		static const char *fields[] = {"up", "down", "left", "right", "handbrake", "reset",
			"shiftup", "shiftdown", "horn", "camerachange", "cameratoggle"};
		static const char *defaults[4][11] = {
			{"up", "down", "left", "right", "space", "backspace", ".", ",", "enter", "rshift", "rctrl"},
			{"w", "s", "a", "d", "f", "r", "e", "q", "lalt", "lctrl", "lshift"},
			{"kp8", "kp5", "kp4", "kp6", "kp1", "kp+", "kp9", "kp7", "kp0", "kpenter", "kp."},
			{"joy3up", "joy3down", "joy3left", "joy3right", "joy3button5", "joy3button9", "joy3button0",
				"joy3button1", "kp-", "joy3button2", "joy3button3"}};
		const char *labels[] = {_("Accelerate"), _("Brake / reverse"), _("Left"), _("Right"),
			_("Handbrake"), _("Back to the road"), _("Gear up"), _("Gear down"), _("Horn"),
			_("Change the camera"), _("Watch another car")};
		CString section = CString("input_player") + CString(m_KeySet);

		add(SSetting::eChoice, "", "device", "false", _("Device"), _("Both work at the same time."));
		addOption("false", _("Keyboard"));
		addOption("true", _("Gamepad"));

		if(m_ShowGamepad)
			addGamepadSettings(section);
		else
			for(int i = 0; i < 11; i++)
				addKey(section, fields[i], defaults[m_KeySet][i], labels[i]);
	}

	//EXPERT
	addTab(_("Expert"));
	add(SSetting::eChoice, "simulation", "tire_slip_model", "square", _("Tire grip"),
		_("Only for the classic driving physics."));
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
	for(unsigned int i = 0; i < m_Tabs.size(); i++)
		for(unsigned int j = 0; j < m_Tabs[i].settings.size(); j++)
		{
			SSetting &s = m_Tabs[i].settings[j];
			s.value = getValue(s);
		}
}

void CGameSettings::addGamepadSettings(const CString &section)
{
	add(SSetting::eChoice, section.c_str(), "gamepad", CString(m_KeySet + 1).c_str(), _("Gamepad"),
		_("Which gamepad this player uses."));
	addOption("0", _("None"));
	for(int i = 0; i < 4; i++)
	{
		CString name = m_WinSys->m_Gamepads.getDeviceName(i), label = CString(i + 1) + ": ";
		if(name == "")
			label += _("not connected");
		else
			label += utf8Length(name) > 22 ? utf8Left(name, 20) + "..." : name;
		addOption(i + 1, label);
	}

	const char *labels[] = {_("Accelerate"), _("Brake / reverse"), _("Left"), _("Right"),
		_("Gear up"), _("Gear down"), _("Horn"), _("Change the camera"), _("Watch another car"),
		_("Back to the road"), _("Pause"), _("End the race"), _("Handbrake"), _("Turn back time")};
	for(unsigned int i = 0; i < CGameWinSystem::m_NumGamepadActions; i++)
	{
		const SGamepadAction &action = CGameWinSystem::m_GamepadActions[i];
		SSetting &s = add(SSetting::eKey, "gamepad", action.field, action.defaultValue, labels[i],
			_("Press Enter or click, then a button of the gamepad. For all players."));
		s.valueLabel = CGamepads::getControllerLabel(CGamepads::name2code(getValue(s)));
	}
	addSlider("input_global", "deadzone", "15", 0, 50, 1, _("Dead zone"),
		_("In percent. Higher values help if the car steers by itself."));
	add(SSetting::eSwitch, "gamepad", "rumble", "true", _("Vibration"), _("Feel collisions, landings and the ground."));
}

/*
----------------------------------------
   VALUES
----------------------------------------
*/

//What the levels of the graphics quality mean. "high" has the values of new installations.
//Not in here: the style, everything about the monitor, the fog, and what the race needs.
struct SQualitySetting
{
	const char *section, *field;
	const char *values[4];
};

static const char *qualityLevels[] = {"low", "medium", "high", "maximum"};

static const SQualitySetting qualitySettings[] = {
	{"graphics", "antialiasing", {"0", "2", "4", "8"}},
	{"graphics", "visible_tiles", {"5", "6", "7", "20"}},
	{"graphics", "texture_maxsize", {"128", "256", "512", "4096"}},
	{"graphics", "background_size", {"256", "512", "512", "4096"}},
	{"graphics", "texture_smooth", {"true", "true", "true", "true"}},
	{"graphics", "shaders", {"false", "true", "true", "true"}},
	{"graphics", "realistic_sky", {"false", "true", "true", "true"}},
	{"graphics", "shadow_map_size", {"1024", "1024", "2048", "4096"}},
	{"graphics", "shadow_size", {"64", "128", "256", "512"}},
	{"graphics", "shadows_smooth", {"true", "true", "true", "true"}},
	{"graphics", "transparency", {"blend", "blend", "blend", "blend"}},
	{"graphics", "movingobjectlod", {"-1", "-3", "-3", "-3"}},
	{"graphics", "reflectiondist", {"0", "100", "200", "500"}},
	{"graphics", "reflection_size", {"128", "128", "256", "512"}}, //has to fit into the window
	{"graphics", "updatereflection", {"false", "true", "true", "true"}},
	{"graphics", "updatereflectionallsides", {"false", "false", "true", "true"}},
	{"graphics", "updatereflectionallobjects", {"false", "false", "false", "false"}}, //slow, and hardly visible
	{"graphics", "reflectiondrawmovingobjects", {"false", "false", "false", "true"}},
	{"graphics", "mirrors", {"false", "true", "true", "true"}},
	{"graphics", "lensflare_enable", {"false", "true", "true", "true"}},
	{"animation", "crashsmoke", {"false", "true", "true", "true"}},
	{"animation", "enable", {"false", "true", "true", "true"}},
	{"animation", "watertesselation", {"1", "5", "10", "20"}}};

#define DEFAULT_QUALITY 2

static bool isSameValue(const CString &a, const CString &b)
{
	if(a == b) return true;
	bool number = b != "" && (isdigit((unsigned char)b[0]) || b[0] == '-');
	return number && a != "" && fabsf(CString(a).toFloat() - CString(b).toFloat()) < 0.001; //200 and 200.0
}

CString CGameSettings::getQuality()
{
	for(unsigned int level = 0; level < 4; level++)
	{
		bool same = true;
		for(const SQualitySetting &s : qualitySettings)
		{
			CString value = theMainConfig->getValue(s.section, s.field);
			if(CString("mirrors") == s.field) continue; //the game style changes them too
			if(value == "") value = s.values[DEFAULT_QUALITY]; //missing in older configuration files
			if(!isSameValue(value, s.values[level])) same = false;
		}
		if(same) return qualityLevels[level];
	}
	return "custom";
}

void CGameSettings::setQuality(const CString &quality)
{
	for(unsigned int level = 0; level < 4; level++)
	{
		if(quality != qualityLevels[level]) continue;
		CString samples = theMainConfig->getValue("graphics", "antialiasing");
		const bool classic = getGameStyle() == "classic"; //has no mirrors at any quality
		for(const SQualitySetting &s : qualitySettings)
			if(!classic || CString("mirrors") != s.field) theMainConfig->setValue(s.section, s.field, s.values[level]);
		if(!isSameValue(samples, theMainConfig->getValue("graphics", "antialiasing")))
			m_Notice = _("Smooth edges change after restarting the game.");
	}
}

CString CGameSettings::getValue(const SSetting &setting) const
{
	if(setting.field == "quality") return getQuality();
	if(setting.field == "gamestyle") return getGameStyle();
	if(setting.field == "keyset") return m_KeySet;
	if(setting.field == "device") return m_ShowGamepad;

	if(setting.section == "display")
	{
		//window[:WxH] or fullscreen[:WxH]
		CString display = theMainConfig->getValue("graphics", "display");
		if(setting.field == "fullscreen")
			return CString(display.mid(0, 10) == "fullscreen");

		int pos = display.inStr(':');
		if(pos >= 0) return display.mid(pos + 1);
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
	{
		m_KeySet = CString(value).toInt();
		selectDevice();
	}
	else if(setting.field == "device")
	{
		m_ShowGamepad = value == "true";
	}
	else if(setting.field == "quality")
	{
		setQuality(value);
	}
	else if(setting.field == "gamestyle")
	{
		setGameStyle(value);
	}
	else if(setting.field == "fullscreen")
	{
		if(value == getValue(setting)) return; //keep the resolution
		theMainConfig->setValue("graphics", "display", value == "true" ? "fullscreen" : "window:800x600");
	}
	else if(setting.field == "resolution")
	{
		CString mode = theMainConfig->getValue("graphics", "display").mid(0, 10) == "fullscreen" ?
			"fullscreen" :
			"window";
		if(value != "desktop") mode = mode + ":" + value;
		theMainConfig->setValue("graphics", "display", mode);
	}
	else
	{
		theMainConfig->setValue(setting.section, setting.field, value);
		if(setting.field == "language")
			theMainConfig->setValue("user_interface", "language_chosen", "true"); //no need to ask for it
	}
}

void CGameSettings::setKey(const SSetting &setting, int key)
{
	CString oldName = getValue(setting), newName = m_WinSys->key2name(key);

	//A key can only do one thing: exchange the keys if it was already in use
	static const char *fields[] = {"up", "down", "left", "right", "handbrake", "reset", "shiftup",
		"shiftdown", "horn", "camerachange", "cameratoggle", "nextsong", "pause", "rewind"};
	for(int set = 0; set <= 4; set++)
	{
		CString section = set == 4 ? CString("input_global") : CString("input_player") + CString(set);
		for(unsigned int i = 0; i < sizeof(fields) / sizeof(fields[0]); i++)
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
					newName.c_str(), set + 1, oldName.c_str());
		}
	}

	theMainConfig->setValue(setting.section, setting.field, newName);
}

void CGameSettings::setGamepadButton(const SSetting &setting, int code)
{
	if(!CGamepads::isCode(code))
	{
		m_Notice = _("Please press a button of a gamepad here.");
		return;
	}

	//The settings are for the first gamepad, but they can be made with every gamepad
	CString oldName = getValue(setting);
	CString newName = CGamepads::code2name(CGamepads::onJoystick(code, 0));
	for(unsigned int i = 0; i < settings().size(); i++)
	{
		const SSetting &other = settings()[i];
		if(other.type != SSetting::eKey || other.field == setting.field || getValue(other) != newName)
			continue;
		theMainConfig->setValue("gamepad", other.field, oldName);
		m_Notice.format(_("\"%s\" was in use for \"%s\". The buttons are exchanged."), 200,
			CGamepads::getControllerLabel(code).c_str(), other.label.c_str());
	}
	theMainConfig->setValue("gamepad", setting.field, newName);
}

void CGameSettings::applyChange()
{
	SSetting setting = settings()[m_Changed]; //a copy: update() replaces the settings
	if(setting.type == SSetting::eKey && setting.section == "gamepad")
		setGamepadButton(setting, m_NewValue.toInt());
	else if(setting.type == SSetting::eKey)
		setKey(setting, m_NewValue.toInt());
	else
		setValue(setting, m_NewValue);
	update();
}

void CGameSettings::applyDefaults()
{
	std::vector<SSetting> list = settings();
	for(unsigned int i = 0; i < list.size(); i++)
		if(list[i].section != "") setValue(list[i], list[i].defaultValue);
	update();
}
