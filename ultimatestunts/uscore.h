/***************************************************************************
                          uscore.h  -  Game core plus graphics, sound and input
                             -------------------
    begin                : vr okt 15 2004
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

#ifndef USCORE_H
#define USCORE_H

#include "gamecore.h"
#include "timer.h"

//Graphics stuff
#include "gamewinsystem.h"
#include "gamerenderer.h"
#include "gamecamera.h"
#include "highlights.h"
#include "carradio.h"
#include "pausepanel.h"
#include "raceframes.h"
#include "scenecamera.h"
#include "console.h"

//Sound stuff
#include "sound.h"

/**
  *@author CJP
  */

class CUSCore : public CGameCore
{
public:
	CUSCore(CGameWinSystem *winsys, CSound *soundsys);
	~CUSCore() override;

	virtual bool reloadConfiguration();

	bool addCamera(unsigned int objid);

	bool m_Jokes = false; //on April 1; only for races where nothing important can be lost

	bool update() override; //true = continue false = leave

	bool readyAndLoad(LoadStatusCallback callBackFun = nullptr) override;

	/*
	A race between computer players, filmed by a camera team. First initialise a local game
	with m_Demo, and add the players. updateDemo returns false when it's over.
	*/
	void startDemo();
	bool updateDemo();

	/*
	Something to look at behind a menu: a track, with a car at the start that doesn't
	move. It stays there until the next game is initialised.
	*/
	bool loadScene(const CString &trackfile, const CObjectChoice &car);
	bool hasScene() const { return m_HasScene; }
	enum eSceneView
	{
		eBehindCar,
		eWholeTrack
	};
	//shiftX, shiftY: see CSceneCamera::viewTrack
	void drawScene(eSceneView view, float shiftX = 0.0, float shiftY = 0.0);

	//Position on the screen of something in the scene; false if it's behind the camera
	bool getScenePosition(const CVector &pos, float &x, float &y) const;

	CGraphicWorld *getGraphicWorld();

	/*
	The user can drive on from a moment of a replay. After such a replay has ended, this returns true. Then prepare the
	race like it's described at initContinuedGame, and start it with startContinued instead of setStartTime.
	*/
	bool wantsToContinue(float &time, unsigned int &car) const;
	bool startContinued(float time);

protected:
	float m_ContinueTime = -1.0;
	unsigned int m_ContinueCar = 0;
	float m_CountdownEnd = -1.0; //real time; the race stands still until then
	bool updateCountdown(); //false = leave the race
	void onContinuedFrame() override;

	void drawRadio();
	void drawJokeBorder() const;
	CGameWinSystem *m_WinSys;
	CSound *m_SoundSystem;
	CGameRenderer *m_Renderer;
	CConsole *m_Console;

	CGameCamera *m_Cameras[4]; //max. 4 cameras should be enough
	unsigned int m_NumCameras;

	CDemoCamera m_DemoCamera;
	CSceneCamera m_SceneCamera;
	bool m_HasScene = false, m_LoadingScene = false;
	float m_DemoTime = 0.0;
	void renderWith(CGameCamera &camera); //instead of the first camera of the players

	//Looking back during a pause
	CRaceFrames m_Frames;
	CCarRadio m_Radio;
	bool m_ShowSongs = true;
	CPausePanel m_PausePanel;
	SRaceFrame m_BeforePause;
	bool m_PanelOpen = false;
	float m_PanelTime = 0.0; //real time of the last update
	void openPanel(float time);
	bool updatePanel(); //false = leave the race

	//Going back in time, as long as the key is held
	bool m_Rewinding = false, m_RewindHint = false, m_RewindInHighlight = false;
	float m_RewindKeyTime = -1.0, m_RewindTime = 0.0, m_RewindFrom = 0.0, m_RewindSpeed = 0.0;
	bool startRewind(); //if the key is held long enough
	void updateRewind();

	CHighlights m_Highlights;
	bool canShowHighlights() const;
	void updateHighlights();
	bool wasSkipped();
	float m_HighlightTime; //real time of the last update

	bool loadTrackData() override;
	bool loadMovObjData() override;
	void unloadData() override;
};

#endif
