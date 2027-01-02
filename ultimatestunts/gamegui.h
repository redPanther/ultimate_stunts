/***************************************************************************
                          gamegui.h  -  The Game menu interface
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

#ifndef GAMEGUI_H
#define GAMEGUI_H

#include <functional>
#include <set>
#include <vector>

#include "playerlist.h"
#include "gamewinsystem.h"
#include "gui.h"
#include "guipage.h"
#include "carviewer.h"
#include "settings.h"
#include "career.h"
#include "championship.h"
#include "racesetup.h"
#include "scenemenu.h"
#include "selectpage.h"
#include "startgrid.h"
#include "driverprofile.h"
#include "driverstats.h"
#include "opponents.h"
#include "trackgenerator.h"
#include "medalview.h"
#include "trackgroups.h"
#include "trackpreview.h"

#include "uscore.h"
#include "player.h"

#include "usserver.h"


/**
  *@author CJP
  */

class CGameGUI : public CGUI
{
public:
	CGameGUI(CGameWinSystem *winsys);
	~CGameGUI() override;

	void start() override; //returns when an exit command is given

	virtual bool reloadConfiguration();
	bool changeConfiguration(const std::function<void()> &change);

	int onKeyPress(int key) override;
	int onIdle() override;

protected:
	CString key2name(int key) const override;
	int name2key(const CString &name) const override;

	//Core things that are to be managed
	CUSCore *m_GameCore;
	CSound *m_SoundSystem;
	std::vector<CPlayer *> m_Players;
	CUSServer *m_Server;

	//all data of the last times the menus were passed
	enum eGameType
	{
		LocalGame = 1,
		NewNetwork,
		JoinNetwork,
		ViewReplay
	} m_GameType;
	void initGameType(bool keepServerAlive = false, bool keepReplayFile = false);

	CString m_HostName;
	int m_HostPort;
	int m_MinPlayers;
	CString m_ServerName;
	bool m_OnlineServer = false;
	std::vector<CClientNet::SBroadcastResult> m_ServerList;
	CString m_TrackFile;
	CString m_ReplayFile;
	CTrackGenerator::SOptions m_RandomTrack;

	struct SPlayerDescr
	{
		CString name;
		bool isHuman = false;
		unsigned int carIndex = 0; //refers to m_CarFile
		CVector carColor;
		bool automaticGearbox = false;
		int place = 1; //at the start; 0 = on the bench
		unsigned int driver = 0; //the number of a human driver, which never changes

		//For races of the career
		float skill = -1.0; //of a computer player; negative = like in the settings
		float power = 1.0, grip = 1.0, damage = 0.0;
	};
	std::vector<SPlayerDescr> m_PlayerDescr; //who drives in the next race: first the human players, at least one
	std::vector<SPlayerDescr> m_Bench; //the others; not the computer players of the game itself

	//The players and the track are still there after the next start
	CPlayerList m_SavedPlayers;
	bool m_AskName = false; //at the first start
	void loadPlayers();
	void savePlayers(); //if something has changed
	void askName();
	unsigned int m_SelectedPlayer; //for player menus; after the ones in m_PlayerDescr, those on the bench are counted
	SPlayerDescr &getSelectedPlayer();
	unsigned int getNumDrivers() const; //human ones in the race
	bool isOnlyDriver(unsigned int player) const;
	int getFreePlace() const; //0 = none
	bool joinRace(SPlayerDescr player); //false after a message why it isn't possible
	void leaveRace(unsigned int player); //to the end of the bench
	CString addPerson(bool human);
	bool deleteSelectedPlayer();

	//Every human driver has own medals, statistics, career and championship
	CDriverStats m_DriverStats;
	unsigned int m_LoadedDriver = 0; //whose career and championship are loaded
	unsigned int getNewDriver() const;
	CString getDriverFile(const CString &name, unsigned int driver) const;
	void loadDriver();
	void saveDriverStats() const;
	void addDriverStats();
	bool m_CountRace = true;
	struct SRaceDriver
	{
		CString medalCar; //"" for computer players
		CString name;
		unsigned int driver; //0 for computer players
	};
	std::vector<SRaceDriver> m_RaceDrivers; //for every one in m_Players; empty in a race that began as a replay

	CGameSettings *m_Settings; //owned by m_OptionsPage

	//A cache for names of the cars, loaded by constructor
	struct SCarFile
	{
		CString filename;
		CString fullname;
		CVector defaultColor;
	};
	std::vector<SCarFile> m_CarFiles;
	unsigned int addCarFile(const CString &filename); //or reads it again; returns its index
	void showProgress(const CString &text);
	struct SImported
	{
		unsigned int cars = 0, tracks = 0;
	};
	void importTimes(const CString &file);
	SImported importFile(const CString &file, bool showsCars); //showsCars: the car selection comes next

	void updateMenuTexts();

	//Race of computer players, until somebody presses a key
	CString viewDemo();

	//The track with the car of the first player, behind some menus
	bool sceneAllowed() const;
	//False if it can't be shown. Only for a background, there can be another track instead of one that isn't finished
	bool prepareScene(bool background = false);
	bool loadScene(const CString &trackfile);
	CString m_SceneName; //what is loaded in the game core, as long as it has a scene
	void drawScene(CUSCore::eSceneView view, float shiftX, float shiftY);
	void drawRoute(float x, float y, float w, float h); //over the view of the whole track

	//Only at the first start
	void askLanguage();

	//The menu starters:
	CString viewMainMenu();
	void loadGearbox();
	void changeGearbox();
	CString getGearboxText(bool automatic) const;
	void saveGearbox();
	CString getRaceText() const;
	CString startRace();
	CString viewStartGrid();
	CString viewRaceSetup();
	CString viewCupMenu();
	CString viewCareer();
	CString viewCareerRaces();
	CString viewGarage();
	void viewWorkshop(unsigned int car);
	CString viewCarDealer();
	void driveCareerRace(unsigned int league, unsigned int event);
	CString viewChampionship();
	CString playGame();
	bool load();
	void unload();
	CString viewGameTypeMenu();
	CString viewSelectServerMenu();
	CString viewTrackMenu();
	CString editTrack();
	CString viewRandomTrackMenu();
	CString createRandomTrack();
	void keepRandomTrack();
	void testDrive(const CString &trackFile);
	void deleteTrackFiles(const CString &trackFile);
	CString viewReplayMenu();
	CString viewReplay();
	bool continueReplay(); //after viewReplay, if the user wants it; false if not
	bool addContinuedPlayers();
	CPlayer *createComputerPlayer(const CString &name, float skill) const;
	float m_ContinueTime = -1.0; //< 0.0: this isn't a race that began as a replay
	unsigned int m_ContinueCar = 0;
	CString viewPlayerMenu(); //for own opponents
	CString viewDriverProfile();
	CString viewCarMenu();
	CString viewOptionsMenu();
	CString viewCreditsMenu();
	CString viewHiscore();

	//The menu pages:
	CGUIPage m_LanguagePage;
	CGUIPage m_MainPage;
	CGUIPage m_GameTypePage;
	CGUIPage m_SelectServerPage;
	CGUIPage m_TrackPage;
	CGUIPage m_RandomTrackPage;
	CGUIPage m_ReplayPage;
	CGUIPage m_StartGridPage;
	CGUIPage m_DriverProfilePage;
	CGUIPage m_PlayerPage;
	CGUIPage m_CarPage;
	CGUIPage m_OptionsPage;
	CGUIPage m_RaceSetupPage;
	CGUIPage m_CupPage;
	CGUIPage m_ChampionshipPage;
	CGUIPage m_CareerPage; //with a view of a car
	CGUIPage m_CareerRacesPage;
	CGUIPage m_CreditsPage;
	CGUIPage m_LoadingPage;
	CGUIPage m_HiscorePage;

	CCarViewer *m_CarViewer;

	CSceneMenu *m_SceneMenu; //owned by m_MainPage
	CStartGrid *m_StartGrid; //owned by m_StartGridPage
	CDriverProfile *m_DriverProfile; //owned by m_DriverProfilePage
	CTrackSelect *m_TrackSelect; //owned by m_TrackPage
	CTrackPreview m_TrackInfo;

	//Medals: only in the races of the main menu, because the career has tuned cars
	CTrackGroups m_TrackGroups;
	void saveTrackData() const; //favorites, packs and medals
	CMedals m_Medals;
	bool m_GiveMedals = false;
	CString m_MedalConditions;
	CMedalPanel *m_MedalPanel;
	CRaceSummary *m_RaceSummary;
	bool prepareMedals(CMenu *loadingMenu); //false if somebody wants to take another car
	bool confirmCar(unsigned int player); //asks if the car can't drive on this track
	std::set<CString> m_ConfirmedCars; //together with the track, so the same question doesn't come again
	bool m_CheckCar = false; //also without medals: in the career and the championship
	bool m_ChooseOtherCar = false; //the result of the last race that was started
	void giveMedals();
	CString getCarName(const CString &file) const; //the file if it isn't known
	void updateTrackSelect();
	CCarSelect *m_CarSelect; //owned by m_CarPage
	CString m_AfterCarMenu, m_AfterTrackMenu = "mainmenu"; //name of the menu where the user came from

	CRaceSetup *m_RaceSetup; //owned by m_RaceSetupPage
	CChampionship m_Championship;
	void saveChampionship();
	void restoreChampionshipPlayers();

	CCareer m_Career;
	unsigned int m_CareerLeague;
	int m_ChampionshipLine = 0; //selected at the start
	std::vector<int> m_CareerCars; //the car for every line of the menu; -1 = none
	void saveCareer();
	int findCar(const CString &name) const; //"cars/name.conf"; -1 = not found
	//Returns the selected line, or -1. Shows a car beside the menu.
	int runCareerMenu(const CString &title, const std::vector<CString> &lines, const std::vector<int> &cars, unsigned int selected = 0);
	CString getMoneyText(int money) const;
	bool playSingleRace(const std::vector<SPlayerDescr> &players, const CString &track, bool stunts);

	std::vector<SPlayerDescr> getOpponents(unsigned int number) const; //with the first driver
	SPlayerDescr createOpponent(const SCharacter &character, unsigned int car) const; //car: which one of the favourites
	bool saveSettings();
	void showCar(unsigned int car, const CVector &color);
	CString getCarInfo(unsigned int car) const;
};

#endif
