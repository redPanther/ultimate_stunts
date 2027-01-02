/***************************************************************************
                          gamegui.cpp  -  The Game menu interface
                             -------------------
    begin                : do okt 14 2004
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
#include <set>
#include <cstdio>
#include <functional>
#include <cstdlib>
#include <unistd.h>

#include "translate.h"
#include "debug.h"

#include "SDL.h"

//Generic stuff
#include "gamestyle.h"
#include "lconfig.h"
#include "usmacros.h"
#include "usmisc.h"
#include "datafile.h"

#include "metaserver.h"

//Track editor stuff
#include "trackdocument.h"
#include "package.h"
#include "trackimport.h"
#include "tegui.h"

//GUI elements
#include "gamegui.h"
#include "uidraw.h"
#include "usgl.h"
#include "menu.h"
#include "longmenu.h"
#include "label.h"
#include "renderwidget.h"

//Simulation data
#include "car.h"
#include "carimport.h"
#include "carperformance.h"
#include "objectchoice.h"
#include "aiplayercar.h"
#include "humanplayer.h"
#include "hiscorefile.h"

#define MEDALS_FILE "medals.txt"
#define DRIVERS_FILE "drivers.txt"
#define TRACKGROUPS_FILE "tracklist.txt"

CUSCore *_USGameCore = nullptr;
CGUIPage *_LoadingPage = nullptr;

bool game_mainloop()
{
	return _USGameCore->update();
}

bool loadingCallback(const CString &status, float /*progress*/)
{
	CMenu *menu = (CMenu *)(_LoadingPage->m_Widgets[0]);

	if(status != "")
		menu->m_Lines[0] = _("Status: ") + status;

	//TODO: progress bar

	_LoadingPage->onRedraw();
	theWinSystem->swapBuffers();

	//Check for escape key
	bool exit = false;
	{
		SDL_Event event;
		while(SDL_PollEvent(&event))
		{
			unsigned int code = theWinSystem->handleSystemEvent(event);
			if((event.type == SDL_KEYUP && event.key.keysym.sym == SDLK_ESCAPE) ||
				theWinSystem->m_Gamepads.getMenuKey(code) == SDLK_ESCAPE)
			{
				exit = true;
			}
		}
	}

	if(exit) debugPrint("EXIT!!!!!!!\n");

	return !exit;
}

//The area inside the frame of the background image
#define AREA_X 0.145
#define AREA_Y 0.155
#define AREA_W 0.71
#define AREA_H 0.58

template <class T>
static T *addWidget(CGUIPage &page, T *widget, float x, float y, float w, float h)
{
	//relative to the area above
	widget->m_Xrel = AREA_X + x * AREA_W;
	widget->m_Yrel = AREA_Y + y * AREA_H;
	widget->m_Wrel = w * AREA_W;
	widget->m_Hrel = h * AREA_H;
	page.m_Widgets.push_back(widget);
	return widget;
}

//All opponents together, in the credits
class CDriversPicture : public CWidget
{
public:
	int onRedraw() override
	{
		enterArea();
		uiBegin();
		const float u = uiUnit(), ratio = 1152.0 / 768.0;
		const float w = std::min(float(m_W), (m_H - 60.0f * u) * ratio), h = w / ratio;
		const float x = 0.5 * (m_W - w), y = 0.5 * (m_H - h) + 14.0 * u;
		uiRoundRect(x, y - 34.0 * u, w, h + 34.0 * u, 4.0 * u, SUIColor(0.95, 0.96, 0.97));
		uiPicture("misc/opponents/all", x + 6.0 * u, y, w - 12.0 * u, h - 6.0 * u);

		//Who is who, below everybody
		const struct
		{
			const char *name;
			float x;
		} names[] = {{"Otto", 0.155}, {"Joe", 0.30}, {"Cherry", 0.43}, {"Bernie", 0.565}, {"Skid", 0.71}, {"Helen", 0.845}};
		for(const auto &n : names)
			uiTextFit(x + n.x * w, y - 17.0 * u, 13.0 * u, n.name, SUIColor(0.10, 0.12, 0.16), 0.13 * w, eUICenter);
		uiEnd();
		return 0;
	}
};

static CMenu *addMenu(CGUIPage &page, CMenu *menu, float x, float y, float w, float h, bool alignLeft = true)
{
	menu->m_AlignLeft = alignLeft;
	return addWidget(page, menu, x, y, w, h);
}

//Texts in brackets, and labels with a colon, are shown in a separate column
static CString strip(CString text)
{
	while(text.length() > 0 && CString(" [:").inStr(text[0]) >= 0) text = text.mid(1);
	while(text.length() > 0 && CString(" ]:").inStr(text[text.length() - 1]) >= 0) text = text.mid(0, text.length() - 1);
	return text;
}

static CString withInfo(const CString &label, const CString &info)
{
	return strip(label) + "\t" + strip(info);
}

/*
Shows the car that is selected in a menu
*/
class CCarPreview : public CRenderWidget
{
public:
	CCarPreview(bool enabled) : CRenderWidget(true, false, enabled) {}

	CMenu *m_Menu = nullptr;
	std::function<void(unsigned int)> m_Load;
	std::function<CString(unsigned int)> m_Info;

	void reset(unsigned int car) { m_Shown = m_Wanted = car; }

	int onIdle() override
	{
		//Not immediately, because loading takes some time
		if(m_Menu != nullptr && m_Renderer != nullptr)
		{
			if(m_Menu->m_Selected != m_Wanted)
			{
				m_Wanted = m_Menu->m_Selected;
				m_ChangeTime = SDL_GetTicks();
			}
			if(m_Wanted != m_Shown && SDL_TICKS_PASSED(SDL_GetTicks(), m_ChangeTime + 200))
			{
				m_Shown = m_Wanted;
				m_Load(m_Shown);
			}
		}
		return CRenderWidget::onIdle();
	}

	int onRedraw() override
	{
		CRenderWidget::onRedraw();
		if(m_Info)
		{
			enterArea();
			uiBegin();
			CString info = m_Info(m_Menu != nullptr ? m_Menu->m_Selected : m_Shown);
			float u = uiUnit(), w = uiTextWidth(info, 13.0 * u) + 20.0 * u;
			uiRoundRect(0.5 * (m_W - w), 6.0 * u, w, 22.0 * u, 6.0 * u, SUIColor(0.02, 0.05, 0.10, 0.85));
			uiText(0.5 * m_W, 17.0 * u, 13.0 * u, info, uiTextColor, eUICenter);
			uiEnd();
		}
		return 0;
	}

private:
	unsigned int m_Shown = 0, m_Wanted = 0;
	Uint32 m_ChangeTime = 0;
};

/*
Small convenience class to add some functionality
to the track editor
*/
class CTEGUI_InGameGUI : public CTEGUI
{
public:
	CTEGUI_InGameGUI(CWinSystem *winsys, CSound *soundsys, std::function<void(const CString &)> drive) : CTEGUI(winsys)
	{
		m_SoundSystem = soundsys;
		m_Drive = drive;
		m_MainPage.enableTestDrive();
	}

	int onKeyPress(int key) override
	{
		CGameWinSystem *winsys = (CGameWinSystem *)m_WinSys;
		if((unsigned int)key == winsys->getKeyFromGlobalKey(eNextSong))
			m_SoundSystem->nextSong();

		return CTEGUI::onKeyPress(key);
	}

	int onIdle() override
	{
		m_SoundSystem->update();
		return CTEGUI::onIdle();
	}

protected:
	void testDrive() override
	{
		const CString file = "tracks/testdrive.track";
		if(!theTrackDocument->saveCopy(file))
		{
			showMessageBox(_("There must be a complete route from the start to the finish first."));
			return;
		}
		leave2DMode();
		m_Drive(file);
		enter2DMode();
	}

	std::function<void(const CString &)> m_Drive;
	CSound *m_SoundSystem;
};

CGameGUI::CGameGUI(CGameWinSystem *winsys) : CGUI(winsys)
{
	debugPrint("---Sound system\n");
	m_SoundSystem = new CSound;


	m_GameCore = new CUSCore(winsys, m_SoundSystem);

	m_Server = nullptr;

	m_ChildWidget = &m_MainPage;

	//Car file cache:
	std::vector<CString> theCarFiles = getDataDirContents("cars", ".conf");
	for(unsigned int i = 0; i < theCarFiles.size(); i++)
		addCarFile("cars/" + theCarFiles[i]);

	//default values:
	m_GameType = LocalGame;
	m_TrackFile = "tracks/default.track";
	m_ReplayFile = "tracks/default.repl";
	m_HostName = "localhost";
	m_HostPort = DEFAULTPORT;
	m_MinPlayers = 2;
	m_ServerName = "Ultimate Stunts"; //note the space in the name! (problem in windows command lines?)

	//Default players:
	SPlayerDescr pd;
	pd.name = _("Anonymous");
	pd.isHuman = true;
	pd.driver = 1;
	pd.carColor = CVector(1, 0, 0); //default: red
	pd.automaticGearbox = true;
	for(unsigned int i = 0; i < m_CarFiles.size(); i++)
		if(m_CarFiles[i].filename == "cars/ferrarispider.conf")
		{
			pd.carIndex = i;
			break;
		}
	m_PlayerDescr.push_back(pd);
	m_SelectedPlayer = 0;
	loadPlayers();

	//Load an initial state
	m_GameCore->initLocalGame(m_TrackFile);

	CMenu *menu = nullptr;
	//setting up the menus:
	auto addFullPage = [](CGUIPage &page, CWidget *widget)
	{
		widget->m_Wrel = widget->m_Hrel = 1.0;
		page.m_Widgets.push_back(widget);
		page.m_DrawBackground = false;
	};
	m_SceneMenu = new CSceneMenu;
	addFullPage(m_MainPage, m_SceneMenu);
	m_SceneMenu->m_DrawScene = [this](float &x, float &y)
	{
		if(!m_GameCore->hasScene()) return false;
		drawScene(CUSCore::eBehindCar, 0.0, 0.0);
		const CCar *car = (const CCar *)theWorld->getMovingObject(0);
		return m_GameCore->getScenePosition(car->m_Position + car->m_OrientationMatrix * CVector(0, -0.02, 0.5 * car->getBodySize().z + 0.6), x, y);
	};
	addMenu(m_LanguagePage, new CMenu, 0.3, 0.1, 0.4, 0.7, false);
	addMenu(m_GameTypePage, new CMenu, 0.0, 0.0, 1.0, 1.0);
	addMenu(m_SelectServerPage, new CMenu, 0.0, 0.0, 1.0, 1.0);

	m_TrackSelect = new CTrackSelect;
	addFullPage(m_TrackPage, m_TrackSelect);
	m_TrackSelect->m_AcceptsFiles = true;
	m_TrackSelect->m_SetFavorite = [this](const CString &track, bool favorite)
	{
		m_TrackGroups.setFavorite(track, favorite);
		saveTrackData();
	};
	m_TrackSelect->m_DrawPicture = [this]()
	{ if(m_GameCore->hasScene()) drawScene(CUSCore::eWholeTrack, CSelectPage::getListWidth(), -0.08); };
	m_TrackSelect->m_DrawRoute = [this](float x, float y, float w, float h)
	{ drawRoute(x, y, w, h); };
	m_TrackSelect->m_Load = [this](unsigned int line)
	{
		m_TrackFile = "tracks/" + m_TrackSelect->m_Lines[line] + ".track";
		prepareScene();
		updateTrackSelect();
	};

	addWidget(m_RandomTrackPage, new CTrackPreview, 0.0, 0.0, 0.52, 1.0);
	addMenu(m_RandomTrackPage, new CMenu, 0.54, 0.0, 0.46, 1.0);

	addMenu(m_ReplayPage, new CLongMenu, 0.0, 0.0, 1.0, 1.0);
	m_StartGrid = new CStartGrid;
	addFullPage(m_StartGridPage, m_StartGrid);
	m_DriverProfile = new CDriverProfile;
	addFullPage(m_DriverProfilePage, m_DriverProfile);

	//The player and car pages have a view of the car
	m_CarViewer = new CCarViewer(m_GameCore->getGraphicWorld());
	bool showCars = theMainConfig->getValue("graphics", "car_preview") == "true";
	CCarPreview *carPreview = addWidget(m_PlayerPage, new CCarPreview(showCars), 0.50, 0.0, 0.50, 1.0);
	carPreview->m_Renderer = showCars ? m_CarViewer : nullptr;
	addMenu(m_PlayerPage, new CMenu, 0.0, 0.0, 0.48, 1.0);

	m_CarSelect = new CCarSelect;
	addFullPage(m_CarPage, m_CarSelect);
	m_CarSelect->m_AcceptsFiles = true;
	m_CarSelect->m_DrawPicture = [this]()
	{
		if(theMainConfig->getValue("graphics", "car_preview") != "true") return;
		leave2DMode();
		glEnable(GL_SCISSOR_TEST);
		m_CarViewer->m_X = m_CarViewer->m_Y = 0;
		m_CarViewer->m_W = m_W;
		m_CarViewer->m_H = m_H;
		m_CarViewer->m_ShiftX = CSelectPage::getListWidth();
		m_CarViewer->m_ShiftY = (CCarSelect::getSheetHeight() + 20.0 * uiUnit()) / m_H;
		m_CarViewer->update();
		m_CarViewer->m_ShiftX = m_CarViewer->m_ShiftY = 0.0;
		enter2DMode();
	};
	m_CarSelect->m_Load = [this](unsigned int car)
	{
		getSelectedPlayer().carIndex = car;
		getSelectedPlayer().carColor = m_CarFiles[car].defaultColor;
		showCar(car, m_CarFiles[car].defaultColor);
	};
	m_CarSelect->m_GetPerformance = [this](unsigned int car)
	{ return CCarPerformance::calculate(m_CarFiles[car].filename); };

	m_Settings = new CGameSettings((CGameWinSystem *)m_WinSys);
	m_Settings->m_Wrel = m_Settings->m_Hrel = 1.0;
	m_OptionsPage.m_Widgets.push_back(m_Settings);

	m_RaceSetup = new CRaceSetup;
	m_RaceSetup->m_Wrel = m_RaceSetup->m_Hrel = 1.0;
	m_RaceSetupPage.m_Widgets.push_back(m_RaceSetup);

	addMenu(m_CupPage, new CMenu, 0.0, 0.0, 1.0, 1.0);
	menu = addMenu(m_ChampionshipPage, new CMenu, 0.0, 0.26, 1.0, 0.74);
	menu->m_Selectable = false;
	menu->m_Columns = {0.0, 0.08, 0.38, 0.72, 0.86};
	addMenu(m_ChampionshipPage, new CMenu, 0.0, 0.0, 1.0, 0.24);

	carPreview = addWidget(m_CareerPage, new CCarPreview(showCars), 0.50, 0.0, 0.50, 1.0);
	carPreview->m_Renderer = showCars ? m_CarViewer : nullptr;
	carPreview->m_Load = [this](unsigned int line)
	{
		if(line < m_CareerCars.size() && m_CareerCars[line] >= 0)
			showCar(m_CareerCars[line], m_CarFiles[m_CareerCars[line]].defaultColor);
	};
	carPreview->m_Info = [this](unsigned int line)
	{ return line < m_CareerCars.size() && m_CareerCars[line] >= 0 ? getCarInfo(m_CareerCars[line]) : CString(""); };
	carPreview->m_Menu = addMenu(m_CareerPage, new CLongMenu, 0.0, 0.0, 0.48, 1.0);
	addMenu(m_CareerRacesPage, new CMenu, 0.0, 0.0, 1.0, 1.0)->m_Columns = {0.0, 0.26, 0.50, 0.80};
	m_CareerLeague = 0;
	loadDriver();
	m_Medals.load(MEDALS_FILE);
	m_DriverStats.load(DRIVERS_FILE);
	m_TrackGroups.load(TRACKGROUPS_FILE);

	addWidget(m_CreditsPage, new CDriversPicture, 0.0, 0.0, 0.52, 1.0);
	addMenu(m_CreditsPage, new CLongMenu, 0.54, 0.0, 0.46, 1.0);

	addMenu(m_LoadingPage, new CMenu, 0.0, 0.0, 1.0, 1.0, false)->m_Lines.push_back("...");
	((CMenu *)m_LoadingPage.m_Widgets[0])->m_Selectable = false;

	menu = addMenu(m_HiscorePage, new CMenu, 0.0, 0.48, 1.0, 0.52);
	menu->m_Selectable = false;
	menu->m_Columns = {0.0, 0.07, 0.32, 0.72};
	m_RaceSummary = addWidget(m_HiscorePage, new CRaceSummary, 0.0, 0.375, 1.0, 0.09);
	m_MedalPanel = addWidget(m_HiscorePage, new CMedalPanel, 0.50, 0.0, 0.50, 0.36);
	addMenu(m_HiscorePage, new CMenu, 0.0, 0.0, 0.48, 0.36); //the last one gets the keys

	updateMenuTexts();
}

bool CGameGUI::reloadConfiguration()
{
	if(!m_WinSys->reloadConfiguration()) return false;
	if(!m_SoundSystem->reloadConfiguration()) return false;

	leave2DMode();
	if(!m_GameCore->reloadConfiguration()) return false;
	if(!m_CarViewer->reloadConfiguration()) return false;
	enter2DMode();

	//Set car preview
	bool showCars = theMainConfig->getValue("graphics", "car_preview") == "true";
	for(CGUIPage *page : {&m_PlayerPage, &m_CareerPage})
	{
		CRenderWidget *render = (CRenderWidget *)(page->m_Widgets[0]);
		render->setIdleRedraw(showCars);
		render->m_Renderer = showCars ? m_CarViewer : nullptr;
	}

	//First check the validity of the datadir, before changing it
	{
		CString DataDir = expandDir(theMainConfig->getValue("files", "datadir"));
		if(inDevelopmentTree())
			DataDir = "./data/";

		CString testfile = DataDir + "misc/menufont.png";
		if(!fileExists(testfile)) return false;
	}

	//The default name changes together with the language
	CString oldName = _("Anonymous");
	update_shared_configuration(); //sets data dir and language
	for(SPlayerDescr &p : m_PlayerDescr)
		if(p.name == oldName) p.name = _("Anonymous");

	updateMenuTexts();

	return true;
}

CGameGUI::~CGameGUI()
{
	delete m_GameCore;
	delete m_SoundSystem;
	delete m_CarViewer;

	if(m_Server != nullptr)
	{
		sleep(1);
		delete m_Server;
		m_Server = nullptr;
	}
}

int CGameGUI::onKeyPress(int key)
{
	CGameWinSystem *winsys = (CGameWinSystem *)m_WinSys;
	if((unsigned int)key == winsys->getKeyFromGlobalKey(eNextSong))
		m_SoundSystem->nextSong();

	return CGUI::onKeyPress(key);
}

int CGameGUI::onIdle()
{
	m_SoundSystem->update();

	return CGUI::onIdle();
}

CString CGameGUI::key2name(int key) const
{
	CGameWinSystem *winsys = (CGameWinSystem *)m_WinSys;
	return winsys->key2name(key);
}

int CGameGUI::name2key(const CString &name) const
{
	CGameWinSystem *winsys = (CGameWinSystem *)m_WinSys;
	return winsys->name2key(name);
}

void CGameGUI::updateMenuTexts()
{
	//some texts that are used more than one time:
	//setting up the menus:
	//MAIN MENU
	m_MainPage.m_Title = "";
	CString trackName = strip(m_TrackFile.mid(7, m_TrackFile.length() - 13)), gameType = _(" [Local Game]");
	if(m_GameType == NewNetwork)
		gameType.format(_(" [Running server %s]"), 120, m_ServerName.c_str());
	else if(m_GameType == JoinNetwork)
	{
		gameType.format(_(" [Joining game on server %s]"), 80, m_ServerName.c_str());
		trackName = strip(_(" [server will choose one]"));
	}
	CString drivers;
	for(const SPlayerDescr &p : m_PlayerDescr)
		if(p.isHuman) drivers += (drivers == "" ? CString("") : CString(", ")) + p.name;
	CSceneMenu::SText *texts = m_SceneMenu->m_Texts;
	texts[CSceneMenu::eDrive] = {_("Drive!"), m_GameType == LocalGame ? getRaceText() : strip(gameType)};
	texts[CSceneMenu::eRace] = {_("Race"), ""};
	texts[CSceneMenu::eCareer] = {_("Career"), m_Career.isActive() ? getMoneyText(m_Career.getMoney()) : CString("")};
	texts[CSceneMenu::eChampionship] = {_("Championship"), m_Championship.isActive() ? _(m_Championship.getCup().name) : ""};
	texts[CSceneMenu::eTrack] = {_("Track"), trackName};
	texts[CSceneMenu::ePlayers] = {_("Drivers"), drivers};
	texts[CSceneMenu::eCar] = {_("Car"), m_CarFiles[m_PlayerDescr[0].carIndex].fullname};
	texts[CSceneMenu::eSettings] = {_("Settings"), "F2: " + getGameStyleName(getGameStyle())};
	texts[CSceneMenu::eReplay] = {_("Replays"), ""};
	texts[CSceneMenu::eCredits] = {_("Credits"), ""};
	texts[CSceneMenu::eExit] = {_("Exit"), ""};
	CMenu *menu = nullptr;

	//GAMETYPE MENU
	m_GameTypePage.m_Title = _("Select the game type:");
	menu = (CMenu *)(m_GameTypePage.m_Widgets[0]);
	menu->m_Lines.clear();
	menu->m_Lines.push_back(_("Local game"));
	menu->m_Lines.push_back(_("Join an existing LAN/network game"));
	menu->m_Lines.push_back(_("Start a new LAN/network game"));
	menu->m_Lines.push_back(_("Join an existing online game"));
	menu->m_Lines.push_back(_("Start a new online game"));

	//SELECT SERVER MENU
	m_SelectServerPage.m_Title = _("Select a server:");
	menu = (CMenu *)(m_SelectServerPage.m_Widgets[0]);
	menu->m_Lines.clear();
	for(unsigned int i = 0; i < m_ServerList.size(); i++)
		menu->m_Lines.push_back(m_ServerList[i].hostName + " : " + m_ServerList[i].serverName);

	//TRACK MENU
	m_TrackPage.m_Title = "";
	m_TrackSelect->m_Title = _("Select a track");
	m_TrackSelect->m_Buttons = {_("Select"), _("Random track"), _("Edit track"), _("Import"), _("Best time replay"), _("Back")};

	//RANDOM TRACK MENU
	{
		const char *sizes[] = {_("Short"), _("Medium"), _("Long")};
		m_RandomTrackPage.m_Title = _("Random track");
		menu = (CMenu *)(m_RandomTrackPage.m_Widgets[1]);
		menu->m_Lines.clear();
		menu->m_Lines.push_back(_("Create a new track"));
		menu->m_Lines.push_back(withInfo(_("Length"), sizes[m_RandomTrack.size]));
		menu->m_Lines.push_back(withInfo(_("Stunts"), m_RandomTrack.stunts < 0.4 ? _("Few") : (m_RandomTrack.stunts < 0.65 ? _("Some") : _("Many"))));
		const char *themes[] = {_("Alps"), _("Beach in the evening"), _("City at night"), _("Ice"), _("Dust")};
		menu->m_Lines.push_back(withInfo(_("Landscape"), themes[m_RandomTrack.theme]));
		menu->m_Lines.push_back(_("Keep this track"));
		menu->m_Lines.push_back(_("Back"));
	}

	//REPLAY MENU
	m_ReplayPage.m_Title = _("Select a replay file:");
	menu = (CMenu *)(m_ReplayPage.m_Widgets[0]);
	menu->m_Lines = getDataDirContents("replays", ".repl");

	//PLAYER MENU
	m_PlayerPage.m_Title = _("Configure Player:");
	{
		loadGearbox();
		menu = (CMenu *)(m_PlayerPage.m_Widgets[1]);
		menu->m_Lines.clear();
		menu->m_Lines.push_back(withInfo(_("Name       : "), getSelectedPlayer().name));
		menu->m_Lines.push_back(withInfo(_("Car        : "), m_CarFiles[getSelectedPlayer().carIndex].fullname));
		menu->m_Lines.push_back(getGearboxText(getSelectedPlayer().automaticGearbox));
		menu->m_Lines.push_back(_("Choose a car color"));
		menu->m_Lines.push_back(_("Delete this player"));
		menu->m_Lines.push_back(_("Ready"));
	}

	//CAR MENU
	m_CarPage.m_Title = "";
	m_CarSelect->m_Title.format(_("Select a car for %s:"), 256, getSelectedPlayer().name.c_str());
	m_CarSelect->m_Lines.clear();
	for(const SCarFile &car : m_CarFiles) m_CarSelect->m_Lines.push_back(car.fullname);
	m_CarSelect->m_Buttons = {_("Select"), _("Choose a car color"),
		CString(_("Gearbox")) + ": " + (getSelectedPlayer().automaticGearbox ? _("Automatic") : _("Manual")), _("Import"), _("Back")};

	//OPTIONS MENU
	m_OptionsPage.m_Title = "";
	m_RaceSetupPage.m_Title = "";
	m_Settings->update();

	//CUP MENU
	m_CupPage.m_Title = _("Select a cup:");
	menu = (CMenu *)(m_CupPage.m_Widgets[0]);
	menu->m_Lines.clear();
	for(const CChampionship::SCup &cup : CChampionship::getCups())
	{
		CString tracks;
		for(const char *track : cup.tracks) tracks = tracks + (tracks == "" ? "" : ", ") + track;
		menu->m_Lines.push_back(CString(_(cup.name)) + "\t" + tracks);
	}

	//CREDITS MENU
	m_CreditsPage.m_Title = _("Credits and License");
	CLongMenu *lmenu = (CLongMenu *)(m_CreditsPage.m_Widgets[1]);
	lmenu->m_Lines = getCredits();

	//LOADING MENU
	m_LoadingPage.m_Title = _("Loading");

	//HISCORE MENU
	m_HiscorePage.m_Title = _("Hiscore: all cars");
	menu = (CMenu *)m_HiscorePage.m_Widgets.back();
	menu->m_Lines.clear();
	menu->m_Lines.push_back(_("View replay"));
	menu->m_Lines.push_back(_("Save replay"));
	menu->m_Lines.push_back(_("Play again"));
	menu->m_Lines.push_back(_("Return to main menu"));
}

void CGameGUI::start()
{
	enter2DMode();
	askLanguage();
	askName();

	CString section = theMainConfig->getValue("user_interface", "demo") == "false" ? "mainmenu" : "demo";
	while(true)
	{
		loadDriver();
		updateMenuTexts();

		if(section == "mainmenu")
			section = viewMainMenu();
		else if(section == "demo")
			section = viewDemo();
		else if(section == "startgrid")
			section = viewStartGrid();
		else if(section == "racesetup")
			section = viewRaceSetup();
		else if(section == "cupmenu")
			section = viewCupMenu();
		else if(section == "career")
			section = viewCareer();
		else if(section == "careerraces")
			section = viewCareerRaces();
		else if(section == "garage")
			section = viewGarage();
		else if(section == "cardealer")
			section = viewCarDealer();
		else if(section == "championship")
			section = viewChampionship();
		else if(section == "gametypemenu")
			section = viewGameTypeMenu();
		else if(section == "selectservermenu")
			section = viewSelectServerMenu();
		else if(section == "trackmenu")
			section = viewTrackMenu();
		else if(section == "edittrack")
			section = editTrack();
		else if(section == "randomtrackmenu")
			section = viewRandomTrackMenu();
		else if(section == "replaymenu")
			section = viewReplayMenu();
		else if(section == "viewreplay")
			section = viewReplay();
		else if(section == "playermenu")
			section = viewPlayerMenu();
		else if(section == "driverprofile")
			section = viewDriverProfile();
		else if(section == "carmenu")
			section = viewCarMenu();
		else if(section == "optionsmenu")
			section = viewOptionsMenu();
		else if(section == "creditsmenu")
			section = viewCreditsMenu();
		else if(section == "playgame")
		{
			m_GiveMedals = m_GameType == LocalGame && !m_GameCore->m_StuntMode;
			m_MedalPanel->m_Times = SMedalTimes();
			m_GameCore->m_Jokes = m_GameCore->m_AllowRewind = true;
			section = playGame();
			m_GameCore->m_Jokes = m_GameCore->m_AllowRewind = false;
			m_GiveMedals = false;
		}
		else if(section == "hiscore")
			section = viewHiscore();
		else
		{
			printf("Error: unknown menu\n");
		}
		savePlayers();

		if(section == "exit" || section == "")
		{
			if(showYNMessageBox(_("Do you really want to quit?")))
			{
				break;
			}
			else
			{
				section = "mainmenu";
			}
		}
	}

	leave2DMode();
}

#define PLAYERS_FILE "players.txt"
#define MAX_DRIVERS 4 //human players with an own part of the screen
#define MAX_PEOPLE 32 //as in playerlist.cpp

void CGameGUI::loadPlayers()
{
	m_AskName = !m_SavedPlayers.load(PLAYERS_FILE);
	if(m_AskName) return;

	const SPlayerDescr standard = m_PlayerDescr[0];
	m_PlayerDescr.clear();
	m_Bench.clear();
	for(const CPlayerList::SPlayer &p : m_SavedPlayers.m_Players)
	{
		SPlayerDescr d = standard;
		if(p.name != "") d.name = p.name;
		d.isHuman = p.isHuman;
		d.automaticGearbox = p.automaticGearbox;
		for(unsigned int i = 0; i < m_CarFiles.size(); i++)
			if(m_CarFiles[i].filename == p.car)
			{
				d.carIndex = i;
				d.carColor = p.color;
			}
		const SCharacter *character = d.isHuman ? nullptr : findCharacter(d.name);
		if(character != nullptr) d.name = character->name;
		d.driver = d.isHuman ? p.driver : 0;
		d.place = p.place;
		if(d.place < 0) d.place = m_PlayerDescr.size() + 1; //from an older version, where everybody took part

		bool ok = d.place > 0 && d.place <= CStartGrid::eNumPlaces && (!d.isHuman || getNumDrivers() < MAX_DRIVERS);
		for(const SPlayerDescr &other : m_PlayerDescr)
			if(other.place == d.place || (character != nullptr && !other.isHuman && other.name == d.name)) ok = false;
		if(ok)
		{
			//The human drivers are always the first ones in this list
			m_PlayerDescr.insert(d.isHuman ? m_PlayerDescr.begin() + getNumDrivers() : m_PlayerDescr.end(), d);
			continue;
		}
		d.place = 0;
		if(character == nullptr) m_Bench.push_back(d);
	}
	if(getNumDrivers() == 0)
	{
		SPlayerDescr d = standard;
		for(unsigned int i = 0; i < m_Bench.size(); i++)
			if(m_Bench[i].isHuman)
			{
				d = m_Bench[i];
				m_Bench.erase(m_Bench.begin() + i);
				break;
			}
		if(m_PlayerDescr.size() >= CStartGrid::eNumPlaces) m_PlayerDescr.pop_back();
		d.place = getFreePlace();
		m_PlayerDescr.insert(m_PlayerDescr.begin(), d);
	}
	//In a file of an older version, nobody has a number. The first driver gets the career and the medals from there
	std::set<unsigned int> numbers;
	for(std::vector<SPlayerDescr> *players : {&m_PlayerDescr, &m_Bench})
		for(SPlayerDescr &d : *players)
			if(d.isHuman && !numbers.insert(d.driver).second) d.driver = 0;
	for(std::vector<SPlayerDescr> *players : {&m_PlayerDescr, &m_Bench})
		for(SPlayerDescr &d : *players)
			if(d.isHuman && d.driver == 0) d.driver = getNewDriver();
	if(m_SavedPlayers.m_Track != "") m_TrackFile = m_SavedPlayers.m_Track;
}

void CGameGUI::savePlayers()
{
	CPlayerList list;
	list.m_Track = m_TrackFile;
	for(const std::vector<SPlayerDescr> *players : {&m_PlayerDescr, &m_Bench})
		for(const SPlayerDescr &d : *players)
		{
			CPlayerList::SPlayer p;
			if(d.name != _("Anonymous")) p.name = d.name; //in every language
			p.car = m_CarFiles[d.carIndex].filename;
			p.color = d.carColor;
			p.isHuman = d.isHuman;
			p.automaticGearbox = d.automaticGearbox;
			p.place = d.place;
			p.driver = d.driver;
			list.m_Players.push_back(p);
		}
	if(list == m_SavedPlayers) return;
	if(!list.save(PLAYERS_FILE)) printf("Error: the players could not be saved\n");
	m_SavedPlayers = list;
}

//For the best times. Without an answer, the player stays anonymous.
void CGameGUI::askName()
{
	if(!m_AskName) return;
	m_AskName = false;
	updateMenuTexts();
	prepareScene(true);
	m_SceneMenu->open();
	m_ChildWidget = &m_MainPage;
	bool cancelled = false;
	const CString name = showInputBox(_("What is your name?"), "", &cancelled);
	if(!cancelled && name != "") m_PlayerDescr[0].name = name;
	savePlayers();
}

void CGameGUI::askLanguage()
{
	if(theMainConfig->getValue("user_interface", "language_chosen") == "true") return;

	m_LanguagePage.m_Title = "Language"; //we don't know yet which one the player understands
	CMenu *menu = (CMenu *)m_LanguagePage.m_Widgets[0];
	const std::vector<SSettingOption> languages = getLanguages();
	menu->m_Lines.clear();
	menu->m_Selected = 0;
	for(unsigned int i = 0; i < languages.size(); i++)
	{
		menu->m_Lines.push_back(languages[i].label);
		if(languages[i].value.subStr(0, 2) == getCurrentLanguage()) menu->m_Selected = i; //what the system uses
	}
	m_ChildWidget = &m_LanguagePage;
	if(!m_WinSys->runLoop(this)) return; //ask again next time

	theMainConfig->setValue("user_interface", "language", languages[menu->m_Selected].value);
	theMainConfig->setValue("user_interface", "language_chosen", "true");
	reloadConfiguration();
	m_ChildWidget = &m_LanguagePage;
	saveSettings();
}

CString CGameGUI::viewMainMenu()
{
	prepareScene(true);
	m_SceneMenu->m_DemoEnabled = sceneAllowed() && theMainConfig->getValue("user_interface", "demo") != "false";
	m_SceneMenu->open();
	m_ChildWidget = &m_MainPage;
	if(!m_WinSys->runLoop(this))
		return "exit";

	if(m_SceneMenu->m_StyleKey)
	{
		changeConfiguration([]()
			{ setGameStyle(getNextGameStyle()); });
		saveSettings();
		return "mainmenu";
	}

	if(m_SceneMenu->m_DroppedFile != "")
	{
		//Then, the new car or track can be seen
		m_SelectedPlayer = 0;
		m_AfterTrackMenu = "mainmenu";
		const SImported imported = importFile(m_SceneMenu->m_DroppedFile, true);
		if(imported.cars == 0) return imported.tracks == 0 || m_GameType == JoinNetwork ? "mainmenu" : "trackmenu";
		m_AfterCarMenu = "mainmenu";
		return "carmenu";
	}

	switch(m_SceneMenu->m_Selected)
	{
		case CSceneMenu::eDrive:
			return startRace();
		case CSceneMenu::eRace:
		case CSceneMenu::ePlayers:
			m_StartGrid->open(m_SceneMenu->m_Selected == CSceneMenu::ePlayers);
			return "startgrid";
		case CSceneMenu::eCareer: return "career";
		case CSceneMenu::eChampionship: return m_Championship.isActive() ? "championship" : "cupmenu";
		case CSceneMenu::eTrack:
			if(m_GameType == JoinNetwork)
			{
				showMessageBox(_("The track must be selected on the server"));
				return "mainmenu";
			}
			m_AfterTrackMenu = "mainmenu";
			return "trackmenu";
		case CSceneMenu::eCar:
			m_SelectedPlayer = 0;
			m_AfterCarMenu = "mainmenu";
			return "carmenu";
		case CSceneMenu::eReplay: return "replaymenu";
		case CSceneMenu::eSettings: return "optionsmenu";
		case CSceneMenu::eCredits: return "creditsmenu";
		case CSceneMenu::eDemo: return "demo";
	}
	return "exit";
}

/*
----------------------------------------
   DEMO AND SCENES
----------------------------------------
*/

static bool demo_mainloop()
{
	return _USGameCore->updateDemo();
}

CString CGameGUI::viewDemo()
{
	if(!sceneAllowed()) return "mainmenu";

	//Not always the same, but the first one is the most famous one
	static unsigned int number = 0;
	std::vector<CString> tracks;
	for(const char *track : {"default", "sunset", "stuntpark", "palmbeach", "hill", "nightcity", "pinewood"})
		if(dataFileExists(CString("tracks/") + track + ".track")) tracks.push_back(CString("tracks/") + track + ".track");
	if(tracks.empty()) return "mainmenu";
	CString track = tracks[number++ % tracks.size()];

	//While loading
	uiBeginOverlay();
	uiRoundRect(0, 0, m_W, m_H, 0.0, SUIColor(0, 0, 0));
	uiEndOverlay();
	m_WinSys->swapBuffers();
	m_WinSys->showMouseCursor(false);
	leave2DMode();

	CString oldTime = theMainConfig->getValue("simulation", "time_of_day"), oldWeather = theMainConfig->getValue("simulation", "weather");
	theMainConfig->setValue("simulation", "time_of_day", "track");
	theMainConfig->setValue("simulation", "weather", "track");
	bool stunts = m_GameCore->m_StuntMode;
	m_GameCore->m_StuntMode = false;
	m_GameCore->m_Demo = true;
	m_GameCore->initLocalGame(track);
	theMainConfig->setValue("simulation", "time_of_day", oldTime == "" ? CString("track") : oldTime);
	theMainConfig->setValue("simulation", "weather", oldWeather == "" ? CString("track") : oldWeather);

	std::vector<CPlayer *> players;
	const std::vector<SCharacter> &characters = getCharacters();
	const unsigned int first = rand() % characters.size();
	for(unsigned int i = 0; i < 4 && i < characters.size(); i++)
	{
		const SCharacter &c = characters[(first + i) % characters.size()];
		int car = findCar(c.cars[rand() % 3]);
		if(car < 0) continue;
		CObjectChoice choice;
		choice.m_Filename = m_CarFiles[car].filename;
		choice.m_PlayerName = c.name;
		SParameter p;
		p.name = "color";
		p.value = m_CarFiles[car].defaultColor;
		choice.m_Parameters.push_back(p);

		CAIPlayerCar *ai = new CAIPlayerCar;
		ai->m_Skill = 0.9;
		ai->m_Character = c;
		if(m_GameCore->addPlayer(ai, choice)) players.push_back(ai);
		else delete ai;
	}

	bool closed = false;
	if(!players.empty() && m_GameCore->addCamera(0) && m_GameCore->readyAndLoad())
	{
		m_GameCore->startDemo();
		_USGameCore = m_GameCore;
		m_SoundSystem->setPlace(CSound::eIntro);
		closed = m_WinSys->runLoop(demo_mainloop, true);
		m_SoundSystem->setPlace(CSound::eMenu);
	}

	m_GameCore->m_Demo = false;
	m_GameCore->m_StuntMode = stunts;
	m_GameCore->initLocalGame(m_TrackFile);
	for(CPlayer *p : players) delete p;
	enter2DMode();
	m_WinSys->showMouseCursor(true);

	if(closed) //the menu asks whether the user really wants to quit
	{
		SDL_Event event;
		SDL_zero(event);
		event.type = SDL_QUIT;
		SDL_PushEvent(&event);
	}
	return "mainmenu";
}

//The game core can't do anything else then, like being connected to a server
bool CGameGUI::sceneAllowed() const
{
	return m_GameType == LocalGame && theMainConfig->getValue("graphics", "car_preview") != "false";
}

bool CGameGUI::prepareScene(bool background)
{
	if(!sceneAllowed()) return false;

	const SPlayerDescr &player = m_PlayerDescr[0];
	CString name = m_TrackFile + " " + CString(player.carIndex) + " " + CString(player.carColor) + " " +
		theMainConfig->getValue("simulation", "time_of_day") + " " + theMainConfig->getValue("simulation", "weather");
	const CString substitute = "substitute " + name;
	if(m_GameCore->hasScene() && (name == m_SceneName || (background && substitute == m_SceneName))) return true;

	m_SceneName = name;
	if(loadScene(m_TrackFile)) return true;
	m_SceneName = substitute;
	return background && loadScene("tracks/default.track");
}

bool CGameGUI::loadScene(const CString &trackfile)
{
	if(!dataFileExists(trackfile)) return false;

	const SPlayerDescr &player = m_PlayerDescr[0];
	CObjectChoice choice;
	choice.m_Filename = m_CarFiles[player.carIndex].filename;
	SParameter p;
	p.name = "color";
	p.value = player.carColor;
	choice.m_Parameters.push_back(p);

	leave2DMode();
	bool ok = m_GameCore->loadScene(trackfile, choice);
	enter2DMode();
	if(!ok) m_GameCore->initLocalGame(m_TrackFile);
	return ok;
}

void CGameGUI::drawScene(CUSCore::eSceneView view, float shiftX, float shiftY)
{
	leave2DMode();
	m_GameCore->drawScene(view, shiftX, shiftY);
	enter2DMode();
}

//Lights that run along the track
void CGameGUI::drawRoute(float x, float y, float w, float h)
{
	if(!m_GameCore->hasScene())
	{
		m_TrackInfo.drawRoute(x, y + 30.0 * uiUnit(), w, h - 140.0 * uiUnit());
		return;
	}

	const float u = uiUnit(), spacing = 0.25, length = 7.0; //in tiles
	const std::vector<CTrack::CRoute> &routes = theWorld->getTrack()->m_Routes;
	if(routes.empty() || routes[0].size() < 2) return;
	const CTrack::CRoute &route = routes[0];
	auto dot = [&](float pos, float size, const SUIColor &color)
	{
		if(pos < 0.0 || pos >= route.size() - 1) return;
		unsigned int i = int(pos);
		float f = pos - i, sx, sy;
		CVector a(route[i].x * TILESIZE, route[i].y * VERTSIZE + 2.0, route[i].z * TILESIZE);
		CVector b(route[i + 1].x * TILESIZE, route[i + 1].y * VERTSIZE + 2.0, route[i + 1].z * TILESIZE);
		if(m_GameCore->getScenePosition((1.0f - f) * a + f * b, sx, sy))
			uiRoundRect(sx - 0.5 * size, sy - 0.5 * size, size, size, size, color);
	};
	const float cycle = route.size() + length + 4.0, head = fmodf(0.001 * SDL_GetTicks() * 9.0, cycle);
	for(float d = length; d >= 0.0; d -= spacing)
	{
		float part = 1.0 - d / length;
		dot(head - d, (3.0 + 6.0 * part) * u, SUIColor(1.0, 0.85, 0.20, part * part));
	}

	//Start and finish
	const char *names[] = {_("Start"), _("Finish")};
	for(int i = 0; i < 2; i++)
	{
		const CTrack::CCheckpoint &c = i == 0 ? route.front() : route.back();
		float sx, sy;
		if(!m_GameCore->getScenePosition(CVector(c.x * TILESIZE, c.y * VERTSIZE + 8.0, c.z * TILESIZE), sx, sy)) continue;
		float size = 12.0 * u, tw = uiTextWidth(names[i], size) + 12.0 * u, ty = sy + (i == 0 ? 16.0 : 34.0) * u;
		uiRoundRect(sx - 0.8 * u, sy, 1.6 * u, ty - sy, 0.0, SUIColor(1, 1, 1, 0.8));
		uiRoundRect(sx - 0.5 * tw, ty, tw, 17.0 * u, 4.0 * u, i == 0 ? SUIColor(0.05, 0.50, 0.25, 0.92) : SUIColor(0.80, 0.10, 0.10, 0.92));
		uiText(sx, ty + 8.5 * u, size, names[i], SUIColor(1, 1, 1), eUICenter);
	}
}

//The first driver, and some of the computer players: every time others, with one of their favourite cars
std::vector<CGameGUI::SPlayerDescr> CGameGUI::getOpponents(unsigned int number) const
{
	std::vector<SPlayerDescr> players(1, m_PlayerDescr[0]);
	const std::vector<SCharacter> &characters = getCharacters();
	const unsigned int first = rand() % characters.size();
	for(unsigned int i = 0; i < number; i++)
	{
		const SCharacter &c = characters[(first + i) % characters.size()];
		players.push_back(createOpponent(c, rand() % 3));
	}
	for(unsigned int i = 0; i < players.size(); i++) players[i].place = i + 1;
	return players;
}

CGameGUI::SPlayerDescr CGameGUI::createOpponent(const SCharacter &character, unsigned int car) const
{
	SPlayerDescr d;
	d.name = character.name;
	d.isHuman = false;
	d.automaticGearbox = true;
	const int index = findCar(character.cars[car]);
	d.carIndex = index >= 0 ? index : 0;
	d.carColor = m_CarFiles[d.carIndex].defaultColor;
	d.place = 0;
	return d;
}

bool CGameGUI::saveSettings()
{
	if(theMainConfig->saveFile()) return true;
	showMessageBox(_("Saving failed"));
	return false;
}

unsigned int CGameGUI::addCarFile(const CString &filename)
{
	SCarFile cf;
	cf.filename = filename;
	CDataFile dfile(filename);
	CLConfig carconf(dfile.useExtern());
	cf.fullname = carconf.getValue("description", "fullname");
	cf.defaultColor = carconf.getValue("skin", "defaultcolor").toVector();

	//At the end, because the players have the numbers of their cars
	unsigned int i = 0;
	while(i < m_CarFiles.size() && m_CarFiles[i].filename != filename) i++;
	if(i == m_CarFiles.size()) m_CarFiles.push_back(cf);
	else m_CarFiles[i] = cf;
	return i;
}

//While something takes long
void CGameGUI::showProgress(const CString &text)
{
	CGUIPage *before = m_ChildWidget;
	m_ChildWidget = &m_LoadingPage;
	m_LoadingPage.m_Title = "";
	((CMenu *)m_LoadingPage.m_Widgets[0])->m_Lines.assign(1, text);
	onResize(0, 0, m_W, m_H);
	onRedraw();
	m_WinSys->swapBuffers();
	SDL_PumpEvents(); //otherwise, the system thinks that the game doesn't answer
	m_ChildWidget = before;
}

//Cars, tracks and tiles, of this game or of the original
//The best times of a track of the original that is here already
void CGameGUI::importTimes(const CString &file)
{
	const CHiscore times = readStuntsTimes(CFile(file).readBytes(4096));
	const CString wanted = (getTrackName(file) + ".track").toLower();
	for(const CString &track : getDataDirContents("tracks", ".track"))
	{
		CString lower = track;
		if(lower.toLower() != wanted || times.empty()) continue;
		importStuntsTimes(times, "tracks/" + track);
		showMessageBox(CString().format(_("The times of the original Stunts for %s have been imported."), 250, track.mid(0, track.length() - 6).c_str()));
		return;
	}
	showMessageBox(times.empty() ? _("There are no times in this file") : _("There is no track with the name of this file"));
}

CGameGUI::SImported CGameGUI::importFile(const CString &file, bool showsCars)
{
	SImported ret;
	if(file.length() > 4 && file.mid(file.length() - 4).toLower() == ".hig")
	{
		importTimes(file);
		return ret;
	}
	auto ask = [this](const CString &question)
	{ return showYNMessageBox(question); };
	const SPackage package = readPackage(file);
	if(package.error != "")
	{
		showMessageBox(package.error);
		return ret;
	}
	const std::vector<SStuntsCar> cars = package.isEmpty() ? readStuntsCars(file) : std::vector<SStuntsCar>();
	const std::vector<SStuntsTrack> tracks = package.isEmpty() ? readStuntsTracks(file) : std::vector<SStuntsTrack>();
	if(package.isEmpty() && cars.empty() && tracks.empty())
	{
		showMessageBox(_("There is no car and no track in this file"));
		return ret;
	}

	std::vector<CString> newCars, newTracks = installPackage(package, ask, [this](const CString &track)
									  {
			const CString name = track.mid(7, track.length() - 13);
			const bool favorite = m_TrackGroups.isFavorite(name);
			deleteTrackFiles(track);
			m_TrackGroups.setFavorite(name, favorite); }, &newCars);
	if(package.cars.empty() && package.tracks.empty() && !package.isEmpty())
		showMessageBox(_("The tiles have been installed. You can use them in the track editor."));

	//Only some of the names, because there can be hundreds of them
	struct SFailed
	{
		CString names;
		int number = 0;
		void add(const CString &name)
		{
			if(number++ < 5) names += (names == "" ? "" : ", ") + name;
		}
		CString getText() const { return number > 5 ? names + ", ... (" + number + ")" : names; }
	} failedCars, failedTracks, simplerTracks;
	for(const SStuntsCar &car : cars)
	{
		const CString name = importStuntsCar(car);
		if(name != "") newCars.push_back(name);
		else failedCars.add(car.id);
	}
	int existing = 0;
	for(const SStuntsTrack &t : tracks)
		if(dataFileExists("tracks/" + t.name + ".track")) existing++;
	bool overwrite = false;
	if(existing > 0)
		overwrite = ask(tracks.size() == 1 ? CString().format(_("File %s already exists. Overwrite?"), 200, tracks[0].name.c_str()) : CString().format(_("%d of these tracks already exist. Overwrite them?"), 200, existing));
	unsigned int lastProgress = 0;
	//Tracks that are already there also get the name of the pack, unless they belong to another one
	const CString pack = tracks.size() + package.tracks.size() > 1 ? CTrackGroups::getPackName(file) : CString("");
	auto addToPack = [&](const CString &track)
	{
		if(m_TrackGroups.getPack(track) == "" && isSavedDataFile("tracks/" + track + ".track")) m_TrackGroups.setPack(track, pack);
	};
	for(unsigned int i = 0; i < tracks.size(); i++)
	{
		const SStuntsTrack &t = tracks[i];
		if(tracks.size() > 20 && SDL_GetTicks() > lastProgress + 200)
		{
			showProgress(CString().format(_("Importing tracks: %d of %d"), 100, int(i + 1), int(tracks.size())));
			lastProgress = SDL_GetTicks();
		}
		const CString name = "tracks/" + t.name + ".track";
		if(existing > 0 && dataFileExists(name))
		{
			if(!overwrite)
			{
				addToPack(t.name);
				importStuntsTimes(t.times, name);
				continue;
			}
			const bool favorite = m_TrackGroups.isFavorite(t.name);
			deleteTrackFiles(name); //including the results
			m_TrackGroups.setFavorite(t.name, favorite);
		}
		if(importStuntsTrack(t.file, name))
		{
			newTracks.push_back(name);
			if(!t.file.m_LeftOut.isEmpty()) simplerTracks.add(t.name);
			importStuntsTimes(t.times, name);
		}
		else failedTracks.add(t.name);
	}

	for(const CString &t : newTracks) addToPack(t.mid(7, t.length() - 13));
	saveTrackData();
	if(pack != "" && !newTracks.empty()) m_TrackSelect->showPack(pack);

	ret.cars = newCars.size();
	ret.tracks = newTracks.size();
	SPlayerDescr &player = getSelectedPlayer();
	for(unsigned int i = 0; i < newCars.size(); i++)
	{
		const unsigned int index = addCarFile(newCars[i]);
		if(i > 0) continue;
		player.carIndex = index;
		player.carColor = m_CarFiles[index].defaultColor;
	}
	//In a network game, only the track selection may change the track
	if(!newTracks.empty() && (!showsCars || (newCars.empty() && m_GameType == LocalGame))) m_TrackFile = newTracks.front();
	m_SceneName = ""; //the car or the track could have been changed

	if(failedCars.number > 0) showMessageBox(CString().format(_("This car can't be read: %s"), 300, failedCars.getText().c_str()));
	if(failedTracks.number > 0) showMessageBox(CString().format(_("There is no way from the start to the finish: %s"), 300, failedTracks.getText().c_str()));
	if(simplerTracks.number == 1 && tracks.size() == 1)
		showMessageBox(CString().format(_("This game can't do everything that Stunts Online can. Different in %s: %s"), 500,
			tracks[0].name.c_str(), getLeftOutText(tracks[0].file.m_LeftOut).c_str()));
	else if(simplerTracks.number > 0)
		showMessageBox(CString().format(_("This game can't do everything that Stunts Online can. These tracks are simpler here: %s"), 500, simplerTracks.getText().c_str()));
	//One that is selected now doesn't need a message
	if(newCars.size() > 1 || (!newCars.empty() && !showsCars))
		showMessageBox(CString().format(_("Imported cars: %d"), 100, int(newCars.size())));
	if(newTracks.size() > 1 || (!newTracks.empty() && showsCars))
		showMessageBox(CString().format(_("Imported tracks: %d"), 100, int(newTracks.size())));
	return ret;
}

void CGameGUI::showCar(unsigned int car, const CVector &color)
{
	m_CarViewer->loadCar(m_CarFiles[car].filename, color);
}

CString CGameGUI::getCarInfo(unsigned int car) const
{
	if(car >= m_CarFiles.size()) return "";
	CDataFile dfile(m_CarFiles[car].filename);
	CLConfig conf(dfile.useExtern());
	float power = conf.getValue("engine", "maxpower").toFloat() / 735.5; //W -> hp
	float mass = conf.getValue("body", "mass").toFloat();
	return CString().format(_("%.0f hp, %.0f kg"), 80, power, mass);
}

//The choice of the first player is in the configuration file
void CGameGUI::loadGearbox()
{
	m_PlayerDescr[0].automaticGearbox = theMainConfig->getValue("simulation", "gearbox") != "manual";
}

void CGameGUI::changeGearbox()
{
	bool automatic = theMainConfig->getValue("simulation", "gearbox") != "manual";
	theMainConfig->setValue("simulation", "gearbox", automatic ? "manual" : "automatic");
	loadGearbox();
	saveSettings();
}

CString CGameGUI::getGearboxText(bool automatic) const
{
	return withInfo(_("Gearbox"), automatic ? _("Automatic") : _("Manual"));
}

/*
----------------------------------------
   STARTING GRID
----------------------------------------
*/

unsigned int CGameGUI::getNumDrivers() const
{
	return std::count_if(m_PlayerDescr.begin(), m_PlayerDescr.end(), [](const SPlayerDescr &p)
		{ return p.isHuman; });
}

bool CGameGUI::isOnlyDriver(unsigned int player) const
{
	return player < m_PlayerDescr.size() && m_PlayerDescr[player].isHuman && getNumDrivers() == 1;
}

int CGameGUI::getFreePlace() const
{
	for(int place = 1; place <= CStartGrid::eNumPlaces; place++)
		if(std::none_of(m_PlayerDescr.begin(), m_PlayerDescr.end(), [place](const SPlayerDescr &p)
			   { return p.place == place; })) return place;
	return 0;
}

CGameGUI::SPlayerDescr &CGameGUI::getSelectedPlayer()
{
	return m_SelectedPlayer < m_PlayerDescr.size() ? m_PlayerDescr[m_SelectedPlayer] : m_Bench[m_SelectedPlayer - m_PlayerDescr.size()];
}

//The gearbox of the first driver is in the configuration file
void CGameGUI::saveGearbox()
{
	theMainConfig->setValue("simulation", "gearbox", m_PlayerDescr[0].automaticGearbox ? "automatic" : "manual");
	saveSettings();
}

bool CGameGUI::joinRace(SPlayerDescr player)
{
	player.place = getFreePlace();
	if(player.place == 0)
	{
		showMessageBox(_("All places are taken"));
		return false;
	}
	if(player.isHuman && getNumDrivers() >= MAX_DRIVERS)
	{
		showMessageBox(CString().format(_("At most %d drivers can use this computer"), 200, MAX_DRIVERS));
		return false;
	}
	m_PlayerDescr.insert(player.isHuman ? m_PlayerDescr.begin() + getNumDrivers() : m_PlayerDescr.end(), player);
	return true;
}

void CGameGUI::leaveRace(unsigned int player)
{
	loadGearbox();
	SPlayerDescr p = m_PlayerDescr[player];
	p.place = 0;
	m_PlayerDescr.erase(m_PlayerDescr.begin() + player);
	m_Bench.push_back(p);
	if(player == 0) saveGearbox(); //somebody else is the first one now
}

//What "Drive!" does
CString CGameGUI::getRaceText() const
{
	if(theMainConfig->getValue("simulation", "game_mode") == "stunts") return _("Stunt points");
	if(m_PlayerDescr.size() == 1) return _("Time trial");
	CString names;
	for(const SPlayerDescr &p : m_PlayerDescr)
		if(&p != &m_PlayerDescr[0]) names += (names == "" ? CString("") : CString(", ")) + p.name;
	return CString().format(_("Against %s"), 1000, names.c_str());
}

CString CGameGUI::startRace()
{
	m_GameCore->m_StuntMode = m_GameType == LocalGame && theMainConfig->getValue("simulation", "game_mode") == "stunts";
	return "playgame";
}

CString CGameGUI::viewStartGrid()
{
	loadGearbox();

	//Everybody, and where to find them: in m_PlayerDescr, on the bench, or a computer player who isn't used now
	struct SSource
	{
		int player = -1;
		const SCharacter *character = nullptr;
	};
	std::vector<std::pair<CStartGrid::SPerson, SSource>> people;
	auto add = [this, &people](const SPlayerDescr &d, int player, const SCharacter *character)
	{
		CStartGrid::SPerson p;
		p.name = d.name;
		p.car = m_CarFiles[d.carIndex].fullname;
		p.info = character != nullptr ? CString(_(character->description)) : p.car;
		if(d.isHuman && player < int(m_PlayerDescr.size())) p.info += ", " + CString().format(_("controls of player %d"), 100, player + 1);
		if(character != nullptr) p.picture = character->picture;
		p.color = d.carColor;
		p.human = d.isHuman;
		p.editable = player >= 0;
		p.place = d.place;
		people.push_back({p, {player, character}});
	};
	for(const SCharacter &c : getCharacters())
	{
		int player = -1;
		for(unsigned int i = 0; i < m_PlayerDescr.size(); i++)
			if(!m_PlayerDescr[i].isHuman && m_PlayerDescr[i].name == c.name) player = i;
		add(player >= 0 ? m_PlayerDescr[player] : createOpponent(c, 0), player, &c);
	}
	const unsigned int numCharacters = people.size();
	for(unsigned int i = 0; i < m_PlayerDescr.size() + m_Bench.size(); i++)
	{
		const SPlayerDescr &d = i < m_PlayerDescr.size() ? m_PlayerDescr[i] : m_Bench[i - m_PlayerDescr.size()];
		if(d.isHuman || findCharacter(d.name) == nullptr) add(d, i, nullptr);
	}
	//They shouldn't move in the list when somebody joins the race
	std::stable_sort(people.begin() + numCharacters, people.end(), [](const auto &a, const auto &b)
		{ return a.first.name < b.first.name; });

	const bool network = m_GameType != LocalGame;
	m_StartGrid->m_People.clear();
	for(const auto &p : people) m_StartGrid->m_People.push_back(p.first);
	m_StartGrid->m_Track = {_("Track"), m_GameType == JoinNetwork ? strip(_(" [server will choose one]")) : m_TrackFile.mid(7, m_TrackFile.length() - 13)};
	m_StartGrid->m_Car = {_("Car"), m_CarFiles[m_PlayerDescr[0].carIndex].fullname};
	m_StartGrid->m_Conditions = {_("Rules"), m_RaceSetup->getSummary()};
	m_StartGrid->m_Network = {_("Network"), network ? m_ServerName : CString(_("Off"))};
	m_StartGrid->m_OpenForOthers = network;
	m_StartGrid->m_Start = {_("Start!"), getRaceText()};
	m_ChildWidget = &m_StartGridPage;
	m_WinSys->runLoop(this);

	const int number = m_StartGrid->m_Person;
	switch(m_StartGrid->m_Action)
	{
		case CStartGrid::eBack: return "mainmenu";
		case CStartGrid::eStart: return startRace();
		case CStartGrid::eToggle:
		{
			const SSource source = people[number].second;
			if(source.player < 0) joinRace(createOpponent(*source.character, 0));
			else if(source.player >= int(m_PlayerDescr.size()))
			{
				const unsigned int bench = source.player - m_PlayerDescr.size();
				if(joinRace(m_Bench[bench])) m_Bench.erase(m_Bench.begin() + bench);
			}
			else if(isOnlyDriver(source.player)) showMessageBox(_("Choose another driver first: somebody has to drive"));
			else
			{
				leaveRace(source.player);
				if(source.character != nullptr) m_Bench.pop_back(); //always in the list
			}
			break;
		}
		case CStartGrid::eMove: m_PlayerDescr[0].place = m_StartGrid->m_Place; break;
		case CStartGrid::eSwap:
		{
			const int place = m_StartGrid->m_Place;
			for(SPlayerDescr &p : m_PlayerDescr)
			{
				if(p.place == place) p.place = place - 1;
				else if(p.place == place - 1) p.place = place;
			}
			m_StartGrid->m_Place--;
			break;
		}
		case CStartGrid::eEdit:
			m_SelectedPlayer = people[number].second.player;
			m_AfterCarMenu = "startgrid";
			m_DriverProfile->m_Button = m_DriverProfile->m_Buttons.size() - 1;
			if(people[number].first.human) return "driverprofile";
			return people[number].second.character != nullptr ? "carmenu" : "playermenu";
		case CStartGrid::eNew: return addPerson(m_StartGrid->m_Drivers);
		case CStartGrid::eTrack:
			if(m_GameType == JoinNetwork)
			{
				showMessageBox(_("The track must be selected on the server"));
				break;
			}
			m_AfterTrackMenu = "startgrid";
			return "trackmenu";
		case CStartGrid::eCar:
			m_SelectedPlayer = 0;
			m_AfterCarMenu = "startgrid";
			return "carmenu";
		case CStartGrid::eConditions: return "racesetup";
		case CStartGrid::eNetwork: return "gametypemenu";
	}
	return "startgrid";
}

//They stay in the list, also when they don't take part
CString CGameGUI::addPerson(bool human)
{
	if(m_PlayerDescr.size() + m_Bench.size() >= MAX_PEOPLE)
	{
		showMessageBox(_("There are too many players already"));
		return "startgrid";
	}
	bool cancelled = false;
	const CString name = showInputBox(_("Enter the name:"), "", &cancelled);
	if(cancelled || name == "") return "startgrid";
	if(!human && findCharacter(name) != nullptr)
	{
		showMessageBox(_("There is somebody with this name already"));
		return "startgrid";
	}

	SPlayerDescr d = m_PlayerDescr[0];
	d.name = name;
	d.isHuman = human;
	d.driver = human ? getNewDriver() : 0;
	d.automaticGearbox = true;
	d.carColor = m_CarFiles[d.carIndex].defaultColor;
	d.place = 0;
	if(getFreePlace() > 0 && (!human || getNumDrivers() < MAX_DRIVERS) && joinRace(d))
		m_SelectedPlayer = human ? getNumDrivers() - 1 : m_PlayerDescr.size() - 1;
	else
	{
		m_Bench.push_back(d);
		m_SelectedPlayer = m_PlayerDescr.size() + m_Bench.size() - 1;
	}
	m_DriverProfile->m_Button = 1;
	return human ? "driverprofile" : "playermenu"; //to choose the car
}

CString CGameGUI::viewRaceSetup()
{
	m_RaceSetup->m_TrackFile = m_TrackFile;
	m_RaceSetup->open();

	bool start = false;
	while(true)
	{
		m_ChildWidget = &m_RaceSetupPage;
		if(!m_WinSys->runLoop(this) || m_RaceSetup->m_Action == CSettingsMenu::eBack) break;
		if(m_RaceSetup->m_Action == CSettingsMenu::eChange)
		{
			m_RaceSetup->applyChange();
			continue;
		}
		start = true;
		break;
	}
	saveSettings();
	return start ? startRace() : CString("startgrid");
}

CString CGameGUI::viewCupMenu()
{
	m_ChildWidget = &m_CupPage;
	if(!m_WinSys->runLoop(this)) return "mainmenu";

	std::vector<CChampionship::SDriver> drivers;
	for(const SPlayerDescr &p : getOpponents(5))
	{
		CChampionship::SDriver d;
		d.name = p.name;
		d.car = m_CarFiles[p.carIndex].fullname;
		drivers.push_back(d);
	}
	m_Championship.start(((CMenu *)m_CupPage.m_Widgets[0])->m_Selected, drivers);
	saveChampionship();
	return "championship";
}

CString CGameGUI::viewChampionship()
{
	const std::vector<CChampionship::SDriver> &drivers = m_Championship.getDrivers();
	bool finished = m_Championship.isFinished();

	CString cup = _(m_Championship.getCup().name);
	if(finished)
		m_ChampionshipPage.m_Title.format(_("%s: final result"), 120, cup.c_str());
	else
		m_ChampionshipPage.m_Title.format(_("%s: race %d of %d"), 120, cup.c_str(),
			m_Championship.getRace() + 1, m_Championship.getNumRaces());

	CMenu *table = (CMenu *)m_ChampionshipPage.m_Widgets[0];
	table->m_Lines.clear();
	std::vector<unsigned int> ranking = m_Championship.getRanking();
	for(unsigned int i = 0; i < ranking.size(); i++)
	{
		const CChampionship::SDriver &d = drivers[ranking[i]];
		CString last;
		if(!d.places.empty()) last.format("+%d", 20, d.lastPoints);
		table->m_Lines.push_back(CString(i + 1) + ".\t" + d.name + "\t" + d.car + "\t" + last + "\t" +
			CString().format(_("%d points"), 40, d.points));
	}

	CMenu *menu = (CMenu *)m_ChampionshipPage.m_Widgets[1];
	menu->m_Selected = m_ChampionshipLine;
	m_ChampionshipLine = 0;
	menu->m_Lines.clear();
	if(finished)
		menu->m_Lines = {_("Return to main menu")};
	else
	{
		loadGearbox();
		menu->m_Lines = {withInfo(_("Next race"), m_Championship.getCup().tracks[m_Championship.getRace()]),
			getGearboxText(m_PlayerDescr[0].automaticGearbox), _("Return to main menu"), _("Give up")};
	}

	if(finished && ranking[0] == 0) //the human player is always the first driver
	{
		m_ChildWidget = &m_ChampionshipPage;
		showMessageBox(CString().format(_("Congratulations! You have won the %s!"), 200, cup.c_str()));
	}

	m_ChildWidget = &m_ChampionshipPage;
	bool ok = m_WinSys->runLoop(this);
	if(finished)
	{
		if(ranking[0] == 0)
		{
			m_DriverStats.addCup(m_LoadedDriver);
			saveDriverStats();
		}
		m_Championship.stop();
		saveChampionship();
		return "mainmenu";
	}
	if(!ok || menu->m_Selected == 2) return "mainmenu"; //it can be continued later
	if(menu->m_Selected == 1)
	{
		changeGearbox();
		m_ChampionshipLine = 1; //stay on this line
		return "championship";
	}
	if(menu->m_Selected == 3)
	{
		if(!showYNMessageBox(_("Do you really want to give up?"))) return "championship";
		m_Championship.stop();
		saveChampionship();
		return "mainmenu";
	}

	const std::vector<SPlayerDescr> oldPlayers = m_PlayerDescr;
	restoreChampionshipPlayers();

	CString oldTrack = m_TrackFile;
	m_TrackFile = m_Championship.getTrackFile();
	m_GameCore->m_StuntMode = false;
	m_GameType = LocalGame;
	m_GameCore->m_ShowGhost = false;
	initGameType();
	m_CheckCar = true;
	playGame();
	m_CheckCar = false;
	m_GameCore->m_ShowGhost = true;
	SPlayerDescr human = oldPlayers[0];
	if(m_ChooseOtherCar)
	{
		const unsigned int oldCar = m_PlayerDescr[0].carIndex;
		viewCarMenu();
		if(m_PlayerDescr[0].carIndex != oldCar)
		{
			human.carIndex = m_PlayerDescr[0].carIndex;
			human.carColor = m_PlayerDescr[0].carColor;
			m_Championship.setCar(0, m_CarFiles[human.carIndex].fullname);
			saveChampionship();
		}
	}
	else if(!m_GameCore->getPlaces().empty()) //otherwise it was cancelled before the start
	{
		m_Championship.addResults(m_GameCore->getPlaces());
		saveChampionship();
	}
	m_TrackFile = oldTrack;
	m_PlayerDescr = oldPlayers;
	m_PlayerDescr[0] = human;
	initGameType(false, true);
	return "championship";
}

void CGameGUI::saveChampionship()
{
	if(!m_Championship.save(getDriverFile("championship", m_LoadedDriver))) showMessageBox(_("Saving failed"));
}

//They could have been changed in the meantime, or the game has been started again
void CGameGUI::restoreChampionshipPlayers()
{
	const std::vector<CChampionship::SDriver> &drivers = m_Championship.getDrivers();
	std::vector<SPlayerDescr> players;
	for(unsigned int i = 0; i < drivers.size(); i++)
	{
		//The first one is the human player
		SPlayerDescr d = i < m_PlayerDescr.size() ? m_PlayerDescr[i] : m_PlayerDescr[0];
		bool changed = i >= m_PlayerDescr.size() || d.carIndex >= m_CarFiles.size() ||
			m_CarFiles[d.carIndex].fullname != drivers[i].car;
		d.isHuman = i == 0;
		d.driver = i == 0 ? m_PlayerDescr[0].driver : 0;
		if(i > 0) d.automaticGearbox = true;
		d.place = i + 1;
		d.name = drivers[i].name;
		for(unsigned int j = 0; changed && j < m_CarFiles.size(); j++)
			if(m_CarFiles[j].fullname == drivers[i].car)
			{
				d.carIndex = j;
				d.carColor = m_CarFiles[j].defaultColor;
			}
		players.push_back(d);
	}
	m_PlayerDescr = players;
	m_SelectedPlayer = 0;
}

/*
----------------------------------------
   CAREER
----------------------------------------
*/

void CGameGUI::saveCareer()
{
	if(!m_Career.save(getDriverFile("career", m_LoadedDriver))) showMessageBox(_("Saving failed"));
}

//With a space after every three digits
CString CGameGUI::getMoneyText(int money) const
{
	CString digits = money, ret;
	for(unsigned int i = 0; i < digits.length(); i++)
	{
		if(i > 0 && (digits.length() - i) % 3 == 0) ret += " ";
		ret += digits.mid(i, 1);
	}
	return ret + " $";
}

int CGameGUI::findCar(const CString &name) const
{
	for(unsigned int i = 0; i < m_CarFiles.size(); i++)
		if(m_CarFiles[i].filename == "cars/" + name + ".conf") return i;
	return -1;
}

int CGameGUI::runCareerMenu(const CString &title, const std::vector<CString> &lines, const std::vector<int> &cars, unsigned int selected)
{
	m_CareerPage.m_Title = title;
	m_CareerCars = cars;
	CMenu *menu = (CMenu *)m_CareerPage.m_Widgets[1];
	menu->m_Lines = lines;
	menu->m_Selected = selected < lines.size() ? selected : 0;

	((CCarPreview *)m_CareerPage.m_Widgets[0])->reset(menu->m_Selected);
	for(int car : cars)
		if(car >= 0)
		{
			car = cars[menu->m_Selected] >= 0 ? cars[menu->m_Selected] : car;
			showCar(car, m_CarFiles[car].defaultColor);
			break;
		}

	m_ChildWidget = &m_CareerPage;
	if(!m_WinSys->runLoop(this)) return -1;
	return menu->m_Selected;
}

CString CGameGUI::viewCareer()
{
	if(!m_Career.isActive())
	{
		m_Career.start();
		saveCareer();
		m_ChildWidget = &m_MainPage;
		showMessageBox(CString().format(_("You start your career with %s. First, buy a car!"), 200,
			getMoneyText(m_Career.getMoney()).c_str()));
	}

	int car = -1;
	CString garage = _("Empty");
	if(!m_Career.getCars().empty())
	{
		car = findCar(m_Career.getCars()[m_Career.getCurrentCar()].file);
		garage = car >= 0 ? m_CarFiles[car].fullname : CString("");
	}
	CString title = CString(_("Career")) + ": " + getMoneyText(m_Career.getMoney());
	loadGearbox();
	std::vector<CString> lines = {_("Races"), withInfo(_("Garage"), garage), _("Buy a car"),
		getGearboxText(m_PlayerDescr[0].automaticGearbox), _("Start a new career"), _("Return to main menu")};
	static int first = 0;
	int selected = runCareerMenu(title, lines, std::vector<int>(lines.size(), car), first > 0 ? first : (car < 0 ? 2 : 0));
	first = 0;
	switch(selected)
	{
		case 0: return "careerraces";
		case 1: return "garage";
		case 2: return "cardealer";
		case 3:
			changeGearbox();
			first = 3; //stay on this line
			return "career";
		case 4:
			if(showYNMessageBox(_("Your money and all cars will be lost. Do you really want to start a new career?")))
			{
				m_Career.start();
				m_CareerLeague = 0;
				saveCareer();
			}
			return "career";
	}
	return "mainmenu";
}

CString CGameGUI::viewCarDealer()
{
	std::vector<CString> lines;
	std::vector<int> cars;
	std::vector<const CCareer::SCarType *> types;
	for(const CCareer::SCarType &t : CCareer::getCarTypes())
	{
		int car = findCar(t.file);
		if(car < 0 || m_Career.ownsCar(t.file)) continue;
		lines.push_back(withInfo(m_CarFiles[car].fullname, getMoneyText(t.price)));
		cars.push_back(car);
		types.push_back(&t);
	}
	lines.push_back(_("Back"));
	cars.push_back(-1);
	int selected = runCareerMenu(CString(_("Buy a car")) + ": " + getMoneyText(m_Career.getMoney()), lines, cars);
	if(selected < 0 || selected >= int(types.size())) return "career";

	const CCareer::SCarType &type = *types[selected];
	CString name = m_CarFiles[cars[selected]].fullname, league = _(CCareer::getLeagues()[type.league].name);
	if(type.price > m_Career.getMoney())
	{
		showMessageBox(_("You don't have enough money for this car."));
		return "cardealer";
	}
	if(!showYNMessageBox(CString().format(_("Buy %s for %s? It can take part from this league on: %s."), 300,
		   name.c_str(), getMoneyText(type.price).c_str(), league.c_str()))) return "cardealer";
	m_Career.buyCar(type.file);
	saveCareer();
	return "career";
}

CString CGameGUI::viewGarage()
{
	if(m_Career.getCars().empty())
	{
		showMessageBox(_("You don't have a car yet."));
		return "career";
	}

	std::vector<CString> lines;
	std::vector<int> cars;
	for(unsigned int i = 0; i < m_Career.getCars().size(); i++)
	{
		const CCareer::SCar &c = m_Career.getCars()[i];
		int car = findCar(c.file);
		CString info = c.damage > 0.005 ? CString().format(_("%d%% damage"), 60, int(100.0 * c.damage + 0.5)) : CString("");
		if(i == m_Career.getCurrentCar()) info = info == "" ? CString(_("in use")) : info + ", " + _("in use");
		lines.push_back(withInfo(car >= 0 ? m_CarFiles[car].fullname : c.file, info));
		cars.push_back(car);
	}
	lines.push_back(_("Back"));
	cars.push_back(-1);
	int selected = runCareerMenu(CString(_("Garage")) + ": " + getMoneyText(m_Career.getMoney()), lines, cars,
		m_Career.getCurrentCar());
	if(selected < 0 || selected >= int(m_Career.getCars().size())) return "career";

	m_Career.selectCar(selected);
	saveCareer();
	viewWorkshop(selected);
	return "career";
}

void CGameGUI::viewWorkshop(unsigned int car)
{
	int selected = 0;
	while(true)
	{
		const CCareer::SCar &c = m_Career.getCars()[car];
		int file = findCar(c.file);
		CString name = file >= 0 ? m_CarFiles[file].fullname : c.file;

		auto tuning = [this, car](const char *label, int level)
		{
			CString text = CString(label) + " (" + CString(level) + "/" + CString(CCareer::maxLevel) + ")";
			return withInfo(text, level < CCareer::maxLevel ? getMoneyText(m_Career.getTuningPrice(car, level)) : CString(_("complete")));
		};
		std::vector<CString> lines = {
			withInfo(CString().format(_("Repair (%d%% damage)"), 80, int(100.0 * c.damage + 0.5)),
				c.damage > 0.0 ? getMoneyText(m_Career.getRepairPrice(car)) : CString("-")),
			tuning(_("Tune the engine"), c.engine), tuning(_("Better tires"), c.tires),
			withInfo(_("Sell this car"), getMoneyText(m_Career.getSellPrice(car))), _("Ready")};
		selected = runCareerMenu(name + ": " + getMoneyText(m_Career.getMoney()), lines,
			std::vector<int>(lines.size(), file), selected);

		bool ok = true;
		switch(selected)
		{
			case 0:
				if(c.damage > 0.0 && m_Career.getRepairPrice(car) > m_Career.getMoney())
					showMessageBox(_("The money is not enough. Friends help you with the most important repairs."));
				m_Career.repairCar(car);
				break;
			case 1: ok = c.engine >= CCareer::maxLevel || m_Career.tuneEngine(car); break;
			case 2: ok = c.tires >= CCareer::maxLevel || m_Career.tuneTires(car); break;
			case 3:
				if(showYNMessageBox(CString().format(_("Sell %s for %s?"), 200, name.c_str(),
					   getMoneyText(m_Career.getSellPrice(car)).c_str())))
				{
					m_Career.sellCar(car);
					saveCareer();
					return;
				}
				break;
			default:
				return;
		}
		if(!ok) showMessageBox(_("You don't have enough money for this."));
		saveCareer();
	}
}

CString CGameGUI::viewCareerRaces()
{
	const std::vector<CCareer::SLeague> &leagues = CCareer::getLeagues();
	const CCareer::SLeague &league = leagues[m_CareerLeague];
	bool open = m_Career.isOpen(m_CareerLeague);

	m_CareerRacesPage.m_Title = CString(_(league.name)) + ": " + getMoneyText(m_Career.getMoney());
	CMenu *menu = (CMenu *)m_CareerRacesPage.m_Widgets[0];
	menu->m_Lines.clear();
	for(unsigned int i = 0; i < league.events.size(); i++)
	{
		const CCareer::SEvent &e = league.events[i];
		static const char *times[][2] = {{"morning", N_("Morning")}, {"evening", N_("Evening")}, {"night", N_("Night")},
			{"cloudy", N_("Cloudy")}, {"fog", N_("Fog")}, {"rain", N_("Rain")}};
		CString conditions;
		for(const auto &t : times)
			if(CString(e.time) == t[0] || CString(e.weather) == t[0])
				conditions = conditions + (conditions == "" ? "" : ", ") + _(t[1]);

		int place = m_Career.getBestPlace(m_CareerLeague, i);
		CString best = place > 0 ? CString().format(_("Best place: %d"), 60, place) : CString("-");
		menu->m_Lines.push_back(CString(e.track) + "\t" + (e.stunts ? _("Stunt points") : _("Race")) + "\t" +
			conditions + "\t" + best);
	}
	menu->m_Lines.push_back(CString(_("Prizes")) + "\t" + getMoneyText(league.prizes[0]) + " / " +
		getMoneyText(league.prizes[1]) + " / " + getMoneyText(league.prizes[2]));
	unsigned int next = (m_CareerLeague + 1) % leagues.size();
	menu->m_Lines.push_back(CString(_("Other league")) + "\t" + _(leagues[next].name));
	menu->m_Lines.push_back(_("Back"));
	if(menu->m_Selected >= menu->m_Lines.size()) menu->m_Selected = 0;

	m_ChildWidget = &m_CareerRacesPage;
	if(!m_WinSys->runLoop(this)) return "career";

	unsigned int event = menu->m_Selected;
	if(event == league.events.size()) return "careerraces";
	if(event == league.events.size() + 1)
	{
		m_CareerLeague = next;
		menu->m_Selected = 0;
		return "careerraces";
	}
	if(event > league.events.size()) return "career";

	if(m_Career.getCars().empty())
	{
		showMessageBox(_("You need a car first."));
		return "cardealer";
	}
	if(!open)
	{
		showMessageBox(_("This league is still closed. You need a place among the first three in three events of the league before it."));
		return "careerraces";
	}
	if(!m_Career.canDrive(m_CareerLeague))
	{
		bool damaged = m_Career.getCars()[m_Career.getCurrentCar()].damage > 0.6;
		showMessageBox(damaged ? _("Your car is too badly damaged. Have it repaired in the garage.") : _("Your car is too strong for this league."));
		return damaged ? "garage" : "careerraces";
	}
	driveCareerRace(m_CareerLeague, event);
	if(m_ChooseOtherCar) return m_Career.getCars().size() > 1 ? "garage" : "cardealer";
	return "careerraces";
}

void CGameGUI::driveCareerRace(unsigned int leagueNr, unsigned int eventNr)
{
	const CCareer::SLeague &league = CCareer::getLeagues()[leagueNr];
	const CCareer::SEvent &event = league.events[eventNr];
	const CCareer::SCar car = m_Career.getCars()[m_Career.getCurrentCar()];

	std::vector<SPlayerDescr> players(1, m_PlayerDescr[0]);
	SPlayerDescr &human = players[0];
	human.isHuman = true;
	human.carIndex = findCar(car.file) >= 0 ? findCar(car.file) : 0;
	human.carColor = m_CarFiles[human.carIndex].defaultColor;
	human.power = CCareer::getEngineFactor(car.engine);
	human.grip = CCareer::getTireFactor(car.tires);
	human.damage = car.damage;
	human.place = 1;

	//All cars of the league that the computer players can handle; preferably their favourites
	std::vector<CString> cars;
	for(const CCareer::SCarType &t : CCareer::getCarTypes())
	{
		CString file = t.file;
		if(t.league == int(leagueNr) && file != "tford" && file != "chrysler_tc_46" && file != "f1" && findCar(file) >= 0)
			cars.push_back(file);
	}
	const unsigned int pause = (leagueNr + eventNr) % getCharacters().size(); //one of them doesn't take part
	for(const SCharacter &c : getCharacters())
	{
		if(&c == &getCharacters()[pause]) continue;
		SPlayerDescr d;
		d.name = c.name;
		d.isHuman = false;
		d.automaticGearbox = true;
		CString file = cars[rand() % cars.size()];
		for(const char *favourite : c.cars)
			for(const CString &f : cars)
				if(f == favourite) file = f;
		d.carIndex = findCar(file);
		d.carColor = m_CarFiles[d.carIndex].defaultColor;
		d.skill = league.skill;
		d.place = players.size() + 1;
		players.push_back(d);
	}

	CString oldTime = theMainConfig->getValue("simulation", "time_of_day"), oldWeather = theMainConfig->getValue("simulation", "weather");
	theMainConfig->setValue("simulation", "time_of_day", event.time);
	theMainConfig->setValue("simulation", "weather", event.weather);
	m_GameCore->m_ShowGhost = false;
	m_CheckCar = true;
	bool started = playSingleRace(players, CString("tracks/") + event.track + ".track", event.stunts);
	m_CheckCar = false;
	m_GameCore->m_ShowGhost = true;
	theMainConfig->setValue("simulation", "time_of_day", oldTime == "" ? CString("track") : oldTime);
	theMainConfig->setValue("simulation", "weather", oldWeather == "" ? CString("track") : oldWeather);
	if(!started || m_ChooseOtherCar) return;

	CGameCore::SResult result = m_GameCore->getResults()[0];
	unsigned int place = result.finished ? m_GameCore->getPlaces()[0] : 0;
	float damage = result.damage > car.damage ? result.damage : car.damage; //without damage in the settings, it stays the same
	CCareer::SResult r = m_Career.addResult(leagueNr, eventNr, place, result.stuntPoints, damage);
	saveCareer();

	m_ChildWidget = &m_CareerRacesPage;
	CString text;
	if(place == 0)
		text = _("You did not finish. There is no prize money.");
	else
		text.format(_("Place %d! Prize money: %s. For your stunts: %s."), 200, place,
			getMoneyText(r.prize).c_str(), getMoneyText(r.stuntMoney).c_str());
	if(damage > car.damage + 0.005)
		text += " " + CString().format(_("The repairs will cost %s."), 200, getMoneyText(m_Career.getRepairPrice(m_Career.getCurrentCar())).c_str());
	showMessageBox(text);
	if(r.newLeague)
	{
		m_ChildWidget = &m_CareerRacesPage;
		showMessageBox(CString().format(_("Congratulations! You have been promoted: %s."), 200,
			_(CCareer::getLeagues()[leagueNr + 1].name)));
	}
	if(place == 1 && leagueNr + 1 == CCareer::getLeagues().size() && m_Career.isChampion())
	{
		m_ChildWidget = &m_CareerRacesPage;
		showMessageBox(_("Congratulations! You have won everything. You are the champion of all leagues!"));
	}
}

CString CGameGUI::viewGameTypeMenu()
{
	m_ChildWidget = &m_GameTypePage;
	if(!m_WinSys->runLoop(this))
		return "startgrid";


	CMenu *menu = (CMenu *)(m_GameTypePage.m_Widgets[0]);

	//A 'safe' starting point:
	m_GameType = LocalGame;

	bool cancelled = false;
	switch(menu->m_Selected)
	{
		case 0:
			m_GameType = LocalGame;
			break;
		case 1:
			m_HostPort = showInputBox(_("Enter the port number:"), m_HostPort, &cancelled).toInt();
			if(cancelled) break;
			[[fallthrough]];

		case 3:
			//to kill our own server if we had one
			//(it should not be detected by the broadcast):
			initGameType();

			if(menu->m_Selected == 1)
			{
				m_ServerList = CClientNet::broadcast(m_HostPort);
			}
			else
			{
				CMetaServer meta;
				m_ServerList = meta.getServerList();
			}

			if(m_ServerList.size() == 1)
			{
				m_HostName = m_ServerList[0].hostName;
				m_ServerName = m_ServerList[0].serverName;
				m_GameType = JoinNetwork;

				CString msg;
				msg.format(_("Connected to server \"%s\""), 80, m_ServerName.c_str());
				showMessageBox(msg);
			}
			else if(m_ServerList.size() == 0)
			{
				if(!showYNMessageBox(_("Could not find a server. Do you want to set it manually?")))
					break;

				m_HostName = showInputBox(_("Enter the host name or IP number of the server:"),
					m_HostName, &cancelled);
				if(cancelled) break;

				m_ServerName = m_HostName + ":" + m_HostPort;
				m_GameType = JoinNetwork;
			}
			else //more than one server in the network
			{
				return "selectservermenu";
			}
			break;

		case 2:
		case 4:
			m_HostName = "localhost";
			m_HostPort = showInputBox(_("Enter the port number:"), m_HostPort, &cancelled).toInt();
			if(cancelled) break;
			m_ServerName = showInputBox(_("Enter a name for the server:"), "UStunts", &cancelled);
			if(cancelled) break;
			m_MinPlayers = showInputBox(_("Minimum number of players to wait for (including AI players):"),
				m_MinPlayers, &cancelled)
							   .toInt();
			if(cancelled) break;
			m_GameType = NewNetwork;
			m_OnlineServer = (menu->m_Selected == 4);

			break;
	}

	initGameType();

	return "startgrid";
}

CString CGameGUI::viewSelectServerMenu()
{
	m_ChildWidget = &m_SelectServerPage;
	if(!m_WinSys->runLoop(this))
	{
		m_GameType = LocalGame;
		initGameType();
		return "startgrid";
	}

	CMenu *menu = (CMenu *)(m_SelectServerPage.m_Widgets[0]);

	m_HostName = m_ServerList[menu->m_Selected].hostName;
	m_HostPort = m_ServerList[menu->m_Selected].port;
	m_ServerName = m_ServerList[menu->m_Selected].serverName;
	m_GameType = JoinNetwork;
	initGameType();

	return "startgrid";
}

void CGameGUI::updateTrackSelect()
{
	m_TrackInfo.setTrack(m_TrackFile);
	m_TrackSelect->m_Info.length = m_TrackInfo.getLength();
	m_TrackSelect->m_Info.time = m_TrackInfo.getBestTime();
	m_TrackSelect->m_Info.driver = m_TrackInfo.getBestDriver();
	m_TrackSelect->m_Info.originalTime = m_TrackInfo.getOriginalTime();
	m_TrackSelect->m_Info.ghost = m_TrackInfo.hasGhost();
	for(const SPlayerDescr &p : m_PlayerDescr)
	{
		if(!p.isHuman) continue;
		//Of the car that is chosen now, if somebody has driven there with it
		const CString &car = m_CarFiles[p.carIndex].filename, handling = SHandling::fromConfig().getFileSuffix();
		m_TrackSelect->m_Info.medalCar = m_CarFiles[p.carIndex].fullname;
		m_TrackSelect->m_Info.medalTimes = m_Medals.getKnownTimes(m_TrackFile, car, handling, "");
		m_TrackSelect->m_Info.medal = m_Medals.getMedal(m_TrackFile, car, handling, "", p.driver);
		m_TrackSelect->m_Info.bestMedal = m_Medals.getBestMedal(m_TrackFile, handling, p.driver);
		break;
	}
}

CString CGameGUI::viewTrackMenu()
{
	const CString oldTrack = m_TrackFile;
	const CString handling = SHandling::fromConfig().getFileSuffix();
	std::vector<CTrackSelect::STrack> tracks;
	for(const CString &file : getDataDirContents("tracks", ".track"))
	{
		CTrackSelect::STrack t;
		t.name = file.mid(0, file.length() - 6);
		t.pack = m_TrackGroups.getPack(t.name);
		t.medal = m_Medals.getBestMedal("tracks/" + file, handling, m_PlayerDescr[0].driver);
		t.favorite = m_TrackGroups.isFavorite(t.name);
		t.saved = isSavedDataFile("tracks/" + file);
		tracks.push_back(t);
	}
	if(tracks.empty()) return m_AfterTrackMenu;
	std::sort(tracks.begin(), tracks.end(), [](const CTrackSelect::STrack &a, const CTrackSelect::STrack &b)
		{ return CTrackGroups::isBefore(a.name, b.name); });
	prepareScene();
	updateTrackSelect();
	m_TrackSelect->setTracks(tracks, m_TrackFile.mid(7, m_TrackFile.length() - 13));
	m_ChildWidget = &m_TrackPage;

	//Leaves the menu with this track
	auto leave = [this](const CString &track)
	{
		m_TrackFile = track;
		if(m_GameType == NewNetwork && m_Server != nullptr) m_Server->set("track", m_TrackFile);
		if(!sceneAllowed()) initGameType(); //sets the track in local game mode
		return m_AfterTrackMenu;
	};
	if(!m_WinSys->runLoop(this)) return leave(oldTrack);
	m_TrackFile = "tracks/" + m_TrackSelect->m_Lines[m_TrackSelect->m_Selected] + ".track";

	if(m_TrackSelect->m_DroppedFile != "")
	{
		importFile(m_TrackSelect->m_DroppedFile, false);
		return "trackmenu";
	}

	switch(m_TrackSelect->m_Button)
	{
		case 0: return leave(m_TrackFile);
		case 1: return "randomtrackmenu";
		case 2: return "edittrack";
		case 3:
		{
			bool cancelled = false;
			CString file = showFileSelect(_("Import tracks (.zip, .trk, .tr2)"), ".trk,.tr2,.zip,.hig", &cancelled);
			if(!cancelled) importFile(file, false);
			return "trackmenu";
		}
		case 4:
			m_ReplayFile = m_TrackFile.mid(0, m_TrackFile.inStr(".track")) + ".repl";
			if(dataFileExists(m_ReplayFile)) viewReplay();
			else showMessageBox(_("The best time replay for this track does not exist"));
			return "trackmenu";
	}
	return leave(oldTrack);
}

CString CGameGUI::editTrack()
{
	if(m_GameCore->hasScene()) m_GameCore->initLocalGame(m_TrackFile); //its memory is not needed now
	theTrackDocument = new CTrackDocument(m_TrackFile);

	//The class that is used here, is defined in the
	//top part of this file.
	CTEGUI *gui = new CTEGUI_InGameGUI(m_WinSys, m_SoundSystem,
		[this](const CString &file)
		{ testDrive(file); });

	leave2DMode();
	m_SoundSystem->setPlace(CSound::eRace); //one short song would be boring during a long work
	gui->start();
	m_SoundSystem->setPlace(CSound::eMenu);
	enter2DMode();

	if(dataFileExists(theTrackDocument->m_Trackname))
		m_TrackFile = theTrackDocument->m_Trackname;

	delete gui;
	delete theTrackDocument;
	theTrackDocument = nullptr;

	return "trackmenu";
}

//Drives a race that has nothing to do with the settings of the main menu
bool CGameGUI::playSingleRace(const std::vector<SPlayerDescr> &players, const CString &track, bool stunts)
{
	CString oldTrack = m_TrackFile;
	eGameType oldType = m_GameType;
	std::vector<SPlayerDescr> oldPlayers = m_PlayerDescr;

	m_TrackFile = track;
	m_GameType = LocalGame;
	m_PlayerDescr = players;
	m_GameCore->m_StuntMode = stunts;
	initGameType();
	playGame();
	bool started = !m_GameCore->getPlaces().empty();

	m_TrackFile = oldTrack;
	m_GameType = oldType;
	m_PlayerDescr = oldPlayers;
	m_GameCore->m_StuntMode = false;
	initGameType(true, true);
	return started;
}

//The first player drives alone, and nothing is kept
void CGameGUI::testDrive(const CString &trackFile)
{
	std::vector<SPlayerDescr> players(1, m_PlayerDescr[0]);
	players[0].isHuman = true;
	enter2DMode();
	m_CountRace = false;
	playSingleRace(players, trackFile, false);
	m_CountRace = true;
	leave2DMode();
	deleteTrackFiles(trackFile);
	saveTrackData();
}

void CGameGUI::saveTrackData() const
{
	if(!m_Medals.save(MEDALS_FILE)) printf("Error: the medals could not be saved\n");
	if(!m_TrackGroups.save(TRACKGROUPS_FILE)) printf("Error: the favorites and packs could not be saved\n");
}

//Also the best times, ghosts and replay of the track
void CGameGUI::deleteTrackFiles(const CString &trackFile)
{
	CString base = trackFile.mid(0, trackFile.length() - 6);
	for(const char *handling : {"", "-arcade", "-sport", "-simulation"})
		for(const char *powerGear : {"", "-powergear"})
			for(const char *extension : {".high", "-stunts.high", ".ghost", "-rain.ghost"})
			{
				const CString file = base + handling + powerGear + extension;
				if(dataFileExists(file, true)) deleteDataFile(file);
			}
	for(const char *extension : {".repl", ".track", ORIGINAL_TIMES ".high"})
		if(dataFileExists(base + extension, true)) deleteDataFile(base + extension);
	m_Medals.removeTrack(trackFile);
	m_TrackGroups.removeTrack(base.mid(7)); //without "tracks/"
}

#define RANDOM_TRACK "tracks/random.track"

CString CGameGUI::viewRandomTrackMenu()
{
	((CTrackPreview *)(m_RandomTrackPage.m_Widgets[0]))->setTrack(dataFileExists(RANDOM_TRACK) ? CString(RANDOM_TRACK) : m_TrackFile);

	m_ChildWidget = &m_RandomTrackPage;
	if(!m_WinSys->runLoop(this)) return "trackmenu";

	switch(((CMenu *)(m_RandomTrackPage.m_Widgets[1]))->m_Selected)
	{
		case 0:
			return createRandomTrack();
		case 1:
			m_RandomTrack.size = (m_RandomTrack.size + 1) % 3;
			return "randomtrackmenu";
		case 2:
			m_RandomTrack.stunts = m_RandomTrack.stunts < 0.4 ? 0.5 : (m_RandomTrack.stunts < 0.65 ? 0.8 : 0.3);
			return "randomtrackmenu";
		case 3:
			m_RandomTrack.theme = CTrackGenerator::SOptions::eTheme((m_RandomTrack.theme + 1) % CTrackGenerator::SOptions::eNumThemes);
			return "randomtrackmenu";
		case 4:
			keepRandomTrack();
			return "randomtrackmenu";
	}
	return "trackmenu";
}

CString CGameGUI::createRandomTrack()
{
	m_GameCore->initLocalGame(m_TrackFile); //nothing may be loaded during the test

	deleteTrackFiles(RANDOM_TRACK); //including the results
	saveTrackData();

	CMenu *status = (CMenu *)m_LoadingPage.m_Widgets[0];
	m_LoadingPage.m_Title = _("Random track");
	m_ChildWidget = &m_LoadingPage;

	bool ok = false;
	for(int tests = 0, attempts = 0; tests < 10 && attempts < 1000 && !ok; attempts++)
	{
		CTrackGenerator generator;
		if(!generator.generate(rand(), m_RandomTrack)) continue;
		tests++;
		if(!generator.save(RANDOM_TRACK)) break;

		status->m_Lines.assign(1, _("A computer player is testing the track..."));
		onResize(0, 0, m_W, m_H);
		onRedraw();
		m_WinSys->swapBuffers();
		ok = CTrackGenerator::test(RANDOM_TRACK, 600.0) > 0.0;
	}
	if(!ok)
	{
		showMessageBox(_("Creating a track failed"));
		return "randomtrackmenu";
	}

	m_TrackFile = RANDOM_TRACK;
	initGameType();
	return "randomtrackmenu";
}

void CGameGUI::keepRandomTrack()
{
	if(!dataFileExists(RANDOM_TRACK)) return;

	bool cancelled = false;
	CString name = showInputBox(_("Enter a name for the track:"), "", &cancelled);
	if(cancelled || name == "") return;
	if(name.inStr('/') >= 0)
	{
		showMessageBox(_("This name is not possible"));
		return;
	}
	if(name.mid(name.length() > 6 ? name.length() - 6 : 0) != ".track") name += ".track";
	CString file = "tracks/" + name;
	if(dataFileExists(file) && !showYNMessageBox(CString().format(_("File %s already exists. Overwrite?"), 200, name.c_str())))
		return;
	if(!copyDataFile(RANDOM_TRACK, file))
	{
		showMessageBox(_("Saving failed"));
		return;
	}
	m_TrackFile = file;
	initGameType();
}

CString CGameGUI::viewReplayMenu()
{
	m_ChildWidget = &m_ReplayPage;
	if(!m_WinSys->runLoop(this))
		return "mainmenu";

	CMenu *menu = (CMenu *)(m_ReplayPage.m_Widgets[0]);

	m_ReplayFile = CString("replays/") + menu->m_Lines[menu->m_Selected];

	return "viewreplay";
}

//A new number for a human driver
unsigned int CGameGUI::getNewDriver() const
{
	unsigned int ret = 1;
	for(const std::vector<SPlayerDescr> *players : {&m_PlayerDescr, &m_Bench})
		for(const SPlayerDescr &d : *players) ret = std::max(ret, d.driver + 1);
	return ret;
}

//The first driver has the files that were there before there were several ones
CString CGameGUI::getDriverFile(const CString &name, unsigned int driver) const
{
	return driver <= 1 ? name + ".txt" : name + "-" + CString(driver) + ".txt";
}

//The career and the championship of the first driver
void CGameGUI::loadDriver()
{
	if(m_LoadedDriver == m_PlayerDescr[0].driver) return;
	m_LoadedDriver = m_PlayerDescr[0].driver;
	m_Career.load(getDriverFile("career", m_LoadedDriver));
	m_Championship.load(getDriverFile("championship", m_LoadedDriver));
	m_CareerLeague = 0;
}

//Asks the user. False if the player is still there
bool CGameGUI::deleteSelectedPlayer()
{
	if(isOnlyDriver(m_SelectedPlayer))
	{
		showMessageBox(_("Can't delete: there needs to be at least one player"));
		return false;
	}
	const SPlayerDescr player = getSelectedPlayer();
	if(!showYNMessageBox(player.isHuman ? CString().format(_("Delete %s, with the career, medals and statistics?"), 1000, player.name.c_str()) : CString(_("Delete this player?"))))
		return false;

	const bool isBench = m_SelectedPlayer >= m_PlayerDescr.size();
	if(!isBench) leaveRace(m_SelectedPlayer);
	//Who has left the race, is the last one on the bench
	if(isBench) m_Bench.erase(m_Bench.begin() + (m_SelectedPlayer - m_PlayerDescr.size()));
	else m_Bench.pop_back();
	m_SelectedPlayer = 0;
	if(player.isHuman)
	{
		for(const char *name : {"career", "championship"})
		{
			const CString file = getDriverFile(name, player.driver);
			if(dataFileExists(file, true)) deleteDataFile(file);
		}
		m_Medals.removeDriver(player.driver);
		m_DriverStats.remove(player.driver);
		saveTrackData();
		saveDriverStats();
	}
	return true;
}

void CGameGUI::saveDriverStats() const
{
	if(!m_DriverStats.save(DRIVERS_FILE)) printf("Error: the statistics could not be saved\n");
}

//After every local race that isn't a test
void CGameGUI::addDriverStats()
{
	const std::vector<CGameCore::SResult> &results = m_GameCore->getResults();
	if(!m_CountRace || m_GameType != LocalGame || results.size() != m_RaceDrivers.size()) return;
	std::vector<CDriverStats::SResult> list;
	for(unsigned int i = 0; i < results.size(); i++)
	{
		const CGameCore::SResult &r = results[i];
		CDriverStats::SResult d;
		d.driver = m_RaceDrivers[i].driver;
		if(d.driver == 0 && findCharacter(m_RaceDrivers[i].name) != nullptr) d.name = m_RaceDrivers[i].name;
		d.finished = r.finished;
		d.crashed = r.crashed;
		d.place = r.place;
		d.distance = r.distance;
		d.topSpeed = r.topSpeed;
		d.numJumps = r.numJumps;
		list.push_back(d);
	}
	m_DriverStats.addRace(list, !m_GameCore->wasRewound());
	saveDriverStats();
}

CString CGameGUI::viewDriverProfile()
{
	loadGearbox();
	SPlayerDescr &player = getSelectedPlayer();
	const CDriverStats::SDriver stats = m_DriverStats.get(player.driver);
	CDriverProfile &p = *m_DriverProfile;
	p.m_Name = player.name;
	p.m_Info = m_CarFiles[player.carIndex].fullname;
	if(m_SelectedPlayer < m_PlayerDescr.size()) p.m_Info += ", " + CString().format(_("controls of player %d"), 100, m_SelectedPlayer + 1);
	p.m_Color = player.carColor;
	p.m_Races = stats.races;
	p.m_Wins = stats.wins;
	p.m_Distance = CString().format("%.0f km", 60, 0.001 * stats.distance);
	p.m_Gold = m_Medals.count(eGoldMedal, player.driver);
	p.m_Silver = m_Medals.count(eSilverMedal, player.driver);
	p.m_Bronze = m_Medals.count(eBronzeMedal, player.driver);

	CCareer career;
	career.load(getDriverFile("career", player.driver));
	CString careerText = _("Not started yet");
	if(career.isActive())
	{
		unsigned int league = 0;
		while(league + 1 < CCareer::getLeagues().size() && career.isOpen(league + 1)) league++;
		careerText = CString(_(CCareer::getLeagues()[league].name)) + ", " + getMoneyText(career.getMoney());
	}
	p.m_Lines = {{_("Career"), careerText}, {_("Won championships"), stats.cups}, {_("Top speed"), CString().format("%.0f km/h", 60, 3.6 * stats.topSpeed)},
		{_("Jumps / wrecked cars"), CString(stats.jumps) + " / " + CString(stats.wrecks)}};
	p.m_Opponents.clear();
	for(const SCharacter &c : getCharacters())
	{
		const auto score = stats.opponents.find(c.name);
		if(score == stats.opponents.end()) p.m_Opponents.push_back({c.name, c.picture, 0, 0});
		else p.m_Opponents.push_back({c.name, c.picture, score->second.won, score->second.lost});
	}
	p.m_Buttons = {_("Rename"), _("Car"), player.automaticGearbox ? _("Automatic") : _("Manual"), _("Delete"), _("Back")};
	p.m_Button = std::clamp(p.m_Button, 0, int(p.m_Buttons.size()) - 1);

	m_ChildWidget = &m_DriverProfilePage;
	if(!m_WinSys->runLoop(this)) return "startgrid";
	switch(p.m_Button)
	{
		case 0:
		{
			bool cancelled = false;
			const CString name = showInputBox(_("Enter the name:"), player.name, &cancelled);
			if(!cancelled && name != "") player.name = name;
			return "driverprofile";
		}
		case 1:
			m_AfterCarMenu = "driverprofile";
			return "carmenu";
		case 2:
			if(m_SelectedPlayer == 0) changeGearbox();
			else player.automaticGearbox ^= true;
			return "driverprofile";
		case 3: return deleteSelectedPlayer() ? "startgrid" : "driverprofile";
	}
	return "startgrid";
}

CString CGameGUI::viewPlayerMenu()
{
	m_CarViewer->loadCar(
		m_CarFiles[getSelectedPlayer().carIndex].filename,
		getSelectedPlayer().carColor);

	m_ChildWidget = &m_PlayerPage;
	if(!m_WinSys->runLoop(this)) //cancelling returns false
		return "startgrid";

	//the rest is done when there is no cancelling

	CMenu *menu = (CMenu *)(m_PlayerPage.m_Widgets[1]);

	switch(menu->m_Selected)
	{
		case 0: //name
		{
			CString original = getSelectedPlayer().name;
			bool cancelled = false;
			getSelectedPlayer().name =
				showInputBox(_("Enter the name:"), "", &cancelled);
			if(cancelled) getSelectedPlayer().name = original;
		}
			return "playermenu";
		case 1: //car
			m_AfterCarMenu = "playermenu";
			return "carmenu";
		case 2: //Gearbox
			getSelectedPlayer().automaticGearbox ^= true;
			if(m_SelectedPlayer == 0) changeGearbox();
			return "playermenu";
		case 3: //car color
			//getSelectedPlayer().carColor = showInputBox(_("Enter the car color:"),
			//	getSelectedPlayer().carColor).toVector();
			getSelectedPlayer().carColor = showColorSelect(_("Car color:"),
				getSelectedPlayer().carColor);
			return "playermenu";
		case 4: //delete
			if(deleteSelectedPlayer()) return "startgrid";
			return "playermenu";
		case 5: //return
			return "startgrid";
	}

	return "startgrid";
}

CString CGameGUI::viewCarMenu()
{
	const SPlayerDescr old = getSelectedPlayer();
	SPlayerDescr &player = getSelectedPlayer();
	m_CarSelect->open(player.carIndex);
	while(true)
	{
		updateMenuTexts(); //the gearbox
		showCar(player.carIndex, player.carColor);
		m_ChildWidget = &m_CarPage;
		const bool chosen = m_WinSys->runLoop(this);
		if(m_CarSelect->m_DroppedFile == "" && (!chosen || m_CarSelect->m_Button == 4))
		{
			player.carIndex = old.carIndex;
			player.carColor = old.carColor;
			break;
		}
		if(player.carIndex != m_CarSelect->m_Selected) //its picture has not been loaded yet
		{
			player.carIndex = m_CarSelect->m_Selected;
			player.carColor = m_CarFiles[player.carIndex].defaultColor;
		}

		const unsigned int button = m_CarSelect->m_Button;
		CString file = m_CarSelect->m_DroppedFile;
		if(file != "" || button == 3)
		{
			bool cancelled = false;
			if(file == "") file = showFileSelect(_("Import cars (.zip), also of the original Stunts (.res)"), ".zip,.res,.pre", &cancelled);
			if(!cancelled) importFile(file, true);
			m_CarSelect->open(player.carIndex);
			continue;
		}
		if(button == 0) break;
		if(button == 1) player.carColor = showColorSelect(_("Car color:"), player.carColor);
		else if(m_SelectedPlayer == 0) changeGearbox();
		else player.automaticGearbox ^= true;
		m_CarSelect->open(player.carIndex);
		m_CarSelect->m_Button = button; //stay on this button
	}
	return m_AfterCarMenu;
}

//Uses the new values, or goes back to the old ones if that isn't possible
bool CGameGUI::changeConfiguration(const std::function<void()> &change)
{
	CLConfig backup = *theMainConfig;
	change();
	if(reloadConfiguration()) return true;

	*theMainConfig = backup;
	reloadConfiguration();
	m_Settings->m_Notice = "";
	showMessageBox(_("Applying the new value failed"));
	return false;
}

CString CGameGUI::viewOptionsMenu()
{
	m_Settings->open();
	m_ChildWidget = &m_OptionsPage;

	bool changed = false;
	while(true)
	{
		//false: cancelled
		if(!m_WinSys->runLoop(this) || m_Settings->m_Action == CSettingsMenu::eBack)
			break;

		if(m_Settings->m_Action == CSettingsMenu::eDefaults &&
			!showYNMessageBox(_("Restore the default values on this page?")))
			continue;

		if(changeConfiguration([this]()
			   {
				   if(m_Settings->m_Action == CSettingsMenu::eChange)
					   m_Settings->applyChange();
				   else
					   m_Settings->applyDefaults(); }))
			changed = true;
	}

	if(changed) saveSettings();

	return "mainmenu";
}

CString CGameGUI::viewCreditsMenu()
{
	m_ChildWidget = &m_CreditsPage;
	m_WinSys->runLoop(this);

	return "mainmenu";
}

CString CGameGUI::viewHiscore()
{
	CHiscore hiscore = m_GameCore->getHiscore();
	m_ReplayFile = m_GameCore->getReplayFile();

	//add hiscore data to the menu; only as much as there is room for
	CMenu *table = (CMenu *)m_HiscorePage.m_Widgets[0];
	table->m_Lines.clear();
	for(unsigned int i = 0; i < hiscore.size() && i < 10; i++)
	{
		CString time = m_GameCore->m_StuntMode ?
			CString().format(_("%d points"), 60, int(hiscore[i].time)) :
			CString().fromTime(hiscore[i].time);
		if(hiscore[i].isNew) time += _("  (this race)");
		table->m_Lines.push_back(CString(i + 1) + ".\t" + hiscore[i].name + "\t" + hiscore[i].carname + "\t" + time);
	}

	m_ChildWidget = &m_HiscorePage;
	if(!m_WinSys->runLoop(this))
		return "mainmenu";


	CMenu *menu = (CMenu *)m_HiscorePage.m_Widgets.back();

	switch(menu->m_Selected)
	{
		case 0:
			viewReplay();
			return "hiscore";
			break;
		case 1:
		{
			bool cancelled = false;
			CString newFN = showInputBox(_("Enter the replay filename:"), "abc.repl", &cancelled);
			if(cancelled) return "hiscore"; //and don't save

			//check extension
			if(newFN.mid(newFN.length() - 5) != ".repl")
				newFN += ".repl";

			//The real datadir filename
			CString fn = "replays/" + newFN;

			//Check if we overwrite something
			if(dataFileExists(fn, true)) //search only locally
			{
				CString q;
				q.format(_("File %s already exists. Overwrite?"), 120, newFN.c_str());
				if(!showYNMessageBox(q)) return "hiscore"; //and don't save
			}

			//Then the final copying
			copyDataFile(m_ReplayFile, fn);

			return "hiscore";
		}
		break;
		case 2:
			return "playgame";
			break;
		case 3:
			return "mainmenu";
			break;
	}

	return "";
}

/*
----------------------------------------
   THE NON-MENU FUNCTIONS
----------------------------------------
*/

void CGameGUI::initGameType(bool keepServerAlive, bool keepReplayFile)
{
	//Use this as a safe starting point
	m_GameCore->initLocalGame(m_TrackFile);

	//Start or stop the server
	if(m_GameType == NewNetwork)
	{
		if(m_Server == nullptr)
		{
			//start server if needed
			m_Server = new CUSServer(m_HostPort, m_ServerName);
		}

		if(!m_OnlineServer)
		{
			m_Server->offline();
		}

		//update server settings
		m_Server->set("port", m_HostPort);
		m_Server->set("serverName", m_ServerName);
		m_Server->set("minPlayers", m_MinPlayers);
		m_Server->set("track", m_TrackFile);
		m_Server->set("saveHiscore", "false"); //else, they would be saved twice on this computer
		sleep(1); //give the server some time to start

		if(m_OnlineServer)
		{
			m_Server->online();
		}
	}
	else
	{
		//stop server process if needed
		if(!keepServerAlive && m_Server != nullptr)
		{
			delete m_Server;
			m_Server = nullptr;
		}
	}


	if(m_GameType == ViewReplay)
	{
		m_GameCore->initReplayGame(m_ReplayFile);
	}
	else if(m_GameType == JoinNetwork || m_GameType == NewNetwork)
	{
		//connect to the server
		if(!(m_GameCore->initClientGame(m_HostName, m_HostPort, keepReplayFile)))
		{
			showMessageBox(_("Connecting to the server failed"));
			m_GameType = LocalGame;
		}
	}
}

CString CGameGUI::viewReplay()
{
	eGameType oldType = m_GameType;

	const bool oldStuntMode = m_GameCore->m_StuntMode;

	m_GameType = ViewReplay;
	initGameType(true, true);

	playGame(); //ignore its return value: we need to return here
	const bool continued = continueReplay();
	const bool showTimes = continued && m_GameCore->m_StuntMode == oldStuntMode;
	if(showTimes) m_TrackFile = m_GameCore->getTrackFile(); //for "Play again"

	m_GameCore->m_StuntMode = oldStuntMode;
	m_GameType = oldType;
	initGameType(true, true);

	return showTimes ? "hiscore" : "mainmenu";
}

//Such a race doesn't count, but there is a new replay of it
bool CGameGUI::continueReplay()
{
	if(!m_GameCore->wantsToContinue(m_ContinueTime, m_ContinueCar)) return false;
	bool ret = false;
	m_GameType = LocalGame;
	if(m_GameCore->initContinuedGame(m_ReplayFile))
	{
		m_GameCore->m_AllowRewind = true;
		ret = playGame() == "hiscore";
		m_GameCore->m_AllowRewind = false;
	}
	else showMessageBox(_("It is not possible to drive on from here"));
	m_ContinueTime = -1.0;
	return ret;
}

//The user drives the car that was in the picture. The others are driven by the computer from now on.
bool CGameGUI::addContinuedPlayers()
{
	const std::vector<CObjectChoice> cars = m_GameCore->getContinuedCars();
	if(m_ContinueCar >= cars.size()) return false;
	for(unsigned int i = 0; i < cars.size(); i++)
	{
		CPlayer *p;
		if(i == m_ContinueCar)
		{
			CHumanPlayer *hp = new CHumanPlayer((CGameWinSystem *)m_WinSys, 0);
			for(const SPlayerDescr &d : m_PlayerDescr)
				if(d.isHuman)
				{
					hp->m_AutomaticGear = d.automaticGearbox;
					break;
				}
			p = hp;
		}
		else p = createComputerPlayer(cars[i].m_PlayerName, -1.0);
		m_Players.push_back(p);
		if(!m_GameCore->addPlayer(p, cars[i])) return false;
	}
	m_GameCore->addCamera(m_ContinueCar);
	return true;
}

//skill < 0.0: like in the settings
CPlayer *CGameGUI::createComputerPlayer(const CString &name, float skill) const
{
	CAIPlayerCar *ai = new CAIPlayerCar();
	CString strength = theMainConfig->getValue("simulation", "opponent_strength");
	ai->m_Skill = strength == "easy" ? 0.65 : (strength == "hard" ? 1.0 : 0.83);
	if(skill > 0.0) ai->m_Skill = skill;
	ai->m_IsOpponent = true;
	const SCharacter *character = findCharacter(name);
	if(character != nullptr) ai->m_Character = *character;
	return ai;
}

CString CGameGUI::playGame()
{
	m_ChooseOtherCar = false;
	if(m_GameCore->hasScene()) m_GameCore->initLocalGame(m_TrackFile);
	if(!load())
	{
		const bool trackFailed = m_GameCore->m_TrackFailed && m_GameType == LocalGame;
		unload();
		if(m_ChooseOtherCar)
		{
			m_AfterCarMenu = "startgrid";
			return "carmenu";
		}
		if(trackFailed)
			showMessageBox(CString().format(_("There is no way from the start to the finish: %s"), 300, m_TrackFile.mid(7, m_TrackFile.length() - 13).c_str()));
		return "mainmenu";
	}

	m_WinSys->showMouseCursor(false);
	leave2DMode();

	_USGameCore = m_GameCore;
	const CSound::ePlace place = m_SoundSystem->getPlace(); //the menu, or the track editor
	m_SoundSystem->setPlace(CSound::eRace);
	m_WinSys->runLoop(game_mainloop, true); //true: swap buffers
	m_SoundSystem->setPlace(place);

	enter2DMode();
	m_WinSys->showMouseCursor(true);

	unload();

	return "hiscore";
}

bool CGameGUI::load()
{
	m_ChildWidget = &m_LoadingPage;
	onResize(0, 0, m_W, m_H);
	onRedraw();
	m_WinSys->swapBuffers();

	//Introduce the opponents
	CMenu *loadingMenu = (CMenu *)m_LoadingPage.m_Widgets[0];
	loadingMenu->m_Lines.assign(1, "...");
	if(m_GameType == LocalGame && m_ContinueTime < 0.0)
		for(const SPlayerDescr &p : m_PlayerDescr)
		{
			const SCharacter *character = p.isHuman ? nullptr : findCharacter(p.name);
			if(character == nullptr) continue;
			if(loadingMenu->m_Lines.size() == 1) loadingMenu->m_Lines.push_back("");
			loadingMenu->m_Lines.push_back(p.name + " " + _(character->description));
		}

	if(m_GiveMedals && !prepareMedals(loadingMenu)) return false;
	if(m_CheckCar)
	{
		m_MedalConditions = m_GameCore->getConditionsText();
		if(!confirmCar(0)) return false;
	}

	loadGearbox();
	if(m_ContinueTime >= 0.0)
	{
		if(!addContinuedPlayers()) return false;
	}
	else if(m_GameType != ViewReplay) //don't add players for a replay
	{
		//add players
		unsigned int numHumanPlayers = 0;
		std::vector<unsigned int> order;
		for(unsigned int i = 0; i < m_PlayerDescr.size(); i++) order.push_back(i);
		std::stable_sort(order.begin(), order.end(), [this](unsigned int a, unsigned int b)
			{ return m_PlayerDescr[a].place < m_PlayerDescr[b].place; });
		std::vector<int> cameras(m_PlayerDescr.size(), -1);
		for(unsigned int i : order)
		{
			if(m_GameType == NewNetwork && !(m_PlayerDescr[i].isHuman))
				continue; //AI players will be added on the server side

			//TODO: maybe use CObjectChoice class for m_PlayerDescr array
			CPlayer *p;
			CObjectChoice choice;
			choice.m_Filename = m_CarFiles[m_PlayerDescr[i].carIndex].filename;
			choice.m_PlayerName = m_PlayerDescr[i].name;
			{
				SParameter p;
				p.name = "color";
				p.value = m_PlayerDescr[i].carColor;
				choice.m_Parameters.push_back(p);
			}

			for(const auto &param : {std::make_pair("power", m_PlayerDescr[i].power),
					std::make_pair("grip", m_PlayerDescr[i].grip), std::make_pair("damage", m_PlayerDescr[i].damage)})
			{
				if(param.second == (param.first == CString("damage") ? 0.0f : 1.0f)) continue;
				SParameter p;
				p.name = param.first;
				p.value = param.second;
				choice.m_Parameters.push_back(p);
			}

			if(m_PlayerDescr[i].isHuman)
			{
				//The human drivers are the first ones in the list, so everybody keeps the same controls
				CHumanPlayer *hp = new CHumanPlayer((CGameWinSystem *)m_WinSys, i);
				hp->m_AutomaticGear = m_PlayerDescr[i].automaticGearbox;
				p = hp;
			}
			else
				p = createComputerPlayer(m_PlayerDescr[i].name, m_PlayerDescr[i].skill);

			if(!m_GameCore->addPlayer(p, choice))
			{
				showMessageBox(
					CString().format(_("Player %s was refused"), 80,
						m_PlayerDescr[i].name.c_str()));
				onRedraw();
				m_WinSys->swapBuffers();

				delete p;
				continue;
			}

			if(m_PlayerDescr[i].isHuman) //set a camera to this player:
			{
				cameras[i] = p->m_MovingObjectId;
				numHumanPlayers++;
			}

			m_Players.push_back(p);
			m_RaceDrivers.push_back({m_PlayerDescr[i].isHuman ? choice.m_Filename : CString(""), m_PlayerDescr[i].name, m_PlayerDescr[i].isHuman ? m_PlayerDescr[i].driver : 0});
		}
		for(int id : cameras)
			if(id >= 0) m_GameCore->addCamera(id);

		//add a camera for an AI player if there are no human players:
		if(numHumanPlayers == 0 || m_GameType == ViewReplay)
		{
			m_GameCore->addCamera(0); //ASSUMES that 0 is the first ID (which is the case)
		}
	}

	//add a camera for a replay game
	if(m_GameType == ViewReplay)
	{
		m_GameCore->addCamera(0); //ASSUMES that 0 is the first ID (which is the case)
	}

	if(m_GameType == NewNetwork)
	{
		//clear the AI list
		m_Server->clearai();

		//In a new network game, place the AI's on the server side
		for(unsigned int i = 0; i < m_PlayerDescr.size(); i++)
			if(!(m_PlayerDescr[i].isHuman))
				m_Server->addai(m_PlayerDescr[i].name, m_CarFiles[m_PlayerDescr[i].carIndex].filename);

		sleep(1); //To give messages some time to arive on server (TODO: remove when no longer needed)

		//start the game on the server side
		m_Server->start();
	}

	_LoadingPage = &m_LoadingPage;

	if(!m_GameCore->readyAndLoad(loadingCallback))
		return false; //Loading failed, or was cancelled

	if(m_ContinueTime >= 0.0)
	{
		if(m_GameCore->startContinued(m_ContinueTime)) return true;
		showMessageBox(_("It is not possible to drive on from here"));
		return false;
	}
	m_GameCore->setStartTime();
	return true;
}

//Calculates the times on the first race with a car on a track, and shows them while loading
bool CGameGUI::prepareMedals(CMenu *loadingMenu)
{
	const CString handling = SHandling::fromConfig().getFileSuffix();
	m_MedalConditions = m_GameCore->getConditionsText();
	bool first = true;
	for(unsigned int i = 0; i < m_PlayerDescr.size(); i++)
	{
		const SPlayerDescr &p = m_PlayerDescr[i];
		if(!p.isHuman) continue;
		const SMedalTimes times = m_Medals.getTimes(m_TrackFile, m_CarFiles[p.carIndex].filename, handling, m_MedalConditions);
		if(first && times.exist())
		{
			CString line = CString().format(_("Medals with this car: %s"), 250, m_CarFiles[p.carIndex].fullname.c_str());
			CString goals;
			for(EMedal m : {eGoldMedal, eSilverMedal, eBronzeMedal}) goals += CString(goals == "" ? "" : "   ") + getMedalName(m) + " " + getMedalTime(times, m);
			loadingMenu->m_Lines.insert(loadingMenu->m_Lines.begin() + 1, {"", line, goals});
		}
		first = false;
		if(!times.exist() && m_ContinueTime < 0.0 && !confirmCar(i)) return false;
	}
	return true;
}

bool CGameGUI::confirmCar(unsigned int player)
{
	const SPlayerDescr &p = m_PlayerDescr[player];
	const SCarFile &car = m_CarFiles[p.carIndex];
	CCarRuleStatus status;
	status.m_Damage = p.damage;
	const float power = p.power * status.getPowerFactor();
	const CString key = m_TrackFile + " " + car.filename + CString().format(" %.2f %.2f", 40, power, p.grip);
	if(m_ConfirmedCars.count(key) > 0) return true;

	//This can take up to half a minute for the slowest cars
	((CMenu *)m_LoadingPage.m_Widgets[0])->m_Lines[0] = _("The computer tests the track with this car...");
	onRedraw();
	m_WinSys->swapBuffers();
	if(m_Medals.isSuitable(m_TrackFile, car.filename, SHandling::fromConfig().getFileSuffix(), m_MedalConditions, power, p.grip))
	{
		m_ConfirmedCars.insert(key);
		return true;
	}

	CString text = CString().format(_("This track is probably too difficult for this car: %s. Even the computer doesn't reach the finish with it."), 400, car.fullname.c_str());
	const int speed = 3.6 * CCarPerformance::calculate(car.filename).topSpeed + 0.5;
	if(power < p.power && m_Medals.isSuitable(m_TrackFile, car.filename, SHandling::fromConfig().getFileSuffix(), m_MedalConditions, p.power, p.grip))
		text += " " + CString(_("It is damaged and has less power; a repair could help."));
	else if(speed < 150 && p.power == 1.0f) text += " " + CString().format(_("Its top speed is %d km/h, and many ramps need at least 120 km/h."), 200, speed);
	bool cancelled = false;
	if(showYNMessageBox(text + " " + _("Drive anyway?"), &cancelled) && !cancelled)
	{
		m_ConfirmedCars.insert(key);
		return true;
	}
	m_SelectedPlayer = player;
	m_ChooseOtherCar = true;
	return false;
}

CString CGameGUI::getCarName(const CString &file) const
{
	for(const SCarFile &c : m_CarFiles)
		if(c.filename == file) return c.fullname;
	return file;
}

void CGameGUI::giveMedals()
{
	const CString handling = SHandling::fromConfig().getFileSuffix();
	const CHiscore times = m_GameCore->getHiscore(true);
	bool first = true;
	for(unsigned int i = 0; i < m_RaceDrivers.size() && i < times.size(); i++)
	{
		const CString &car = m_RaceDrivers[i].medalCar;
		const unsigned int driver = m_RaceDrivers[i].driver;
		if(car == "") continue;
		const EMedal medal = m_Medals.addTime(m_TrackFile, car, handling, m_MedalConditions, times[i].time, driver);
		//With several players at one computer, the panel is for the best one
		if(first || medal > m_MedalPanel->m_Medal)
		{
			m_MedalPanel->m_Times = m_Medals.getKnownTimes(m_TrackFile, car, handling, m_MedalConditions);
			m_MedalPanel->m_Medal = medal;
			m_MedalPanel->m_Best = m_Medals.getMedal(m_TrackFile, car, handling, m_MedalConditions, driver);
			m_MedalPanel->m_Time = times[i].time;
			m_MedalPanel->m_Car = getCarName(car);
		}
		first = false;
	}
	saveTrackData();
}

void CGameGUI::unload()
{
	m_GameCore->stopGame();
	if(m_GameType != ViewReplay)
	{
		//A replay comes back to the page of the same race
		m_RaceSummary->m_Visible = false;
		const std::vector<CGameCore::SResult> &results = m_GameCore->getResults();
		for(unsigned int i = 0; i < results.size(); i++)
		{
			//The first driver doesn't have to be the first one at the start
			const bool isFirst = i < m_RaceDrivers.size() && m_RaceDrivers[i].driver == m_PlayerDescr[0].driver;
			if(!results[i].human || (m_RaceSummary->m_Visible && !isFirst)) continue;
			m_RaceSummary->m_Result = results[i];
			m_RaceSummary->m_Visible = true;
		}
	}
	if(m_GiveMedals) giveMedals();
	addDriverStats();
	m_RaceDrivers.clear();

	if(m_Server != nullptr)
		m_Server->stop();

	for(unsigned int i = 0; i < m_Players.size(); i++)
		delete m_Players[i];
	m_Players.clear();

	if(m_Server != nullptr)
	{
		//clear the AI list
		m_Server->clearai();
	}

	//do not yet unload the server: we might want to play again
}
