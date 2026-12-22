/***************************************************************************
                          uscore.cpp  -  Game core plus graphics, sound and input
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

#include <cstdio>

#include <libintl.h>
#define _(String) gettext (String)

#include "uscore.h"
#include "lconfig.h"

#include "car.h"
#include "SDL.h"

CUSCore::CUSCore(CGameWinSystem *winsys, CSound *soundsys)
{
	m_WinSys = winsys;
	m_SoundSystem = soundsys;

	printf("---Renderer\n");
	m_Renderer = new CGameRenderer;
	m_Console = new CConsole(winsys);

	m_HighlightTime = 0.0;
	m_NumCameras = 0;
	m_Cameras[0] = nullptr;
	m_Cameras[1] = nullptr;
	m_Cameras[2] = nullptr;
	m_Cameras[3] = nullptr;
}

bool CUSCore::reloadConfiguration()
{
	if(!m_Renderer->reloadConfiguration()) return false;

	resetGame(); //to reload CPhysics etc.
	return true;
}

CUSCore::~CUSCore()
{
	printf("---Renderer\n");
	delete m_Renderer;
	delete m_Console;
}

CGraphicWorld *CUSCore::getGraphicWorld()
{
	return m_Renderer->m_GraphicWorld;
}

bool CUSCore::addCamera(unsigned int objid)
{
	if(m_NumCameras > 3) return false; //max 4 cameras

	CGameCamera *theCam = new CGameCamera;
	theCam->setTrackedObject(objid);
	theCam->m_PrimaryTarget = objid;
	*(m_Cameras + m_NumCameras) = theCam;
	m_NumCameras++;

	return true;
}

bool CUSCore::readyAndLoad(LoadStatusCallback callBackFun)
{
	if(!CGameCore::readyAndLoad(callBackFun)) return false;

	printf("Setting cameras\n");
	m_Renderer->setCameras(m_Cameras, m_NumCameras);
	m_SoundSystem->setCamera(m_Cameras[0]); //first camera

	m_FPS = 0.0; //to begin with
	return true;
}

bool CUSCore::update()
{
	if(m_Highlights.isPlaying())
	{
		updateHighlights();
		return true;
	}

	//Simulation update
	if(!CGameCore::update()) return false;

	bool retval = true;

	//Escape:
	retval = retval && ( !(m_WinSys->globalKeyWasPressed(eQuit)) );

	if(m_WinSys->globalKeyWasPressed(ePause))
		setPause(!m_World->m_Paused);

	//Cameras:
	for(unsigned int i=0; i < m_NumCameras; i++)
	{
		CGameCamera *theCam = (CGameCamera *)m_Cameras[i];
		if(m_WinSys->playerKeyWasPressed(eCameraChange, i)) theCam->swithCameraMode();
		if(m_WinSys->playerKeyWasPressed(eCameraToggle, i)) theCam->switchTrackedObject();
		m_Cameras[i]->update();
	}

	//Next song:
	if(m_WinSys->globalKeyWasPressed(eNextSong)) m_SoundSystem->playNextSong();

	//Debug messages
	theWorld->printDebug = m_WinSys->getKeyState('d');

	//Debugging and text output display:
	m_Console->clear();
	m_Console->print(CString().format( _("Frame rate: %.1f FPS"), 80, m_FPS ));
	/*
	for(unsigned int i=0; i<m_World->getNumObjects(CDataObject::eMovingObject); i++)
	{
		CMovingObject *mo = m_World->getMovingObject(i);
		if(mo->getType() == CMessageBuffer::car)
		{
			CCar * theCar = (CCar *)mo;
			float vel = theCar->m_Velocity.abs();
			if(vel > topspeed) topspeed = vel;
			float wEngine = theCar->m_Engine.getGearRatio() * theCar->m_Engine.m_MainAxisW;

			m_Console->print(
				CString().format( _("Car %d velocity %.1f km/h; gear %d; %.1f RPM"), 100,
					(int)i, (float)(vel * 3.6), (int)(theCar->m_Engine.m_Gear),
					(float)(60.0 * wEngine / 6.28) ));

			//m_Console->setMessage("test", 2.0);
		}
	}
	*/

	//Update the output:
	m_Renderer->update();
	m_Console->draw();
	m_SoundSystem->update();

	if(canShowHighlights() && m_Highlights.record((const CCar *)theWorld->getMovingObject(m_Cameras[0]->m_PrimaryTarget)))
	{
		setPause(true);
		m_Highlights.begin();
		m_HighlightTime = m_Timer.getTime();
		wasSkipped(); //forget older key presses
	}

	return retval;
}

//Only if there is one human player: the others don't want to wait
bool CUSCore::canShowHighlights() const
{
	if(m_GameType != eLocalGame || m_NumCameras != 1) return false;
	if(theMainConfig->getValue("simulation", "slow_motion") == "false") return false;
	for(const CPlayer *p : m_Players)
		if(p->isHuman()) return true;
	return false;
}

bool CUSCore::wasSkipped()
{
	//Ask for all of them, to forget them for the time after this
	bool ret = m_WinSys->globalKeyWasPressed(eQuit);
	ret = m_WinSys->globalKeyWasPressed(ePause) || ret;
	ret = m_WinSys->wasPressed(SDLK_RETURN) || ret;
	return m_WinSys->playerKeyWasPressed(eReset, 0) || ret;
}

void CUSCore::updateHighlights()
{
	float now = m_Timer.getTime(), dt = now - m_HighlightTime;
	m_HighlightTime = now;
	if(dt > 0.1) dt = 0.1;

	if(wasSkipped() || !m_Highlights.play(dt))
	{
		m_Highlights.end();
		setPause(false);
	}

	//Use the camera of the replay, just for this frame
	CGameCamera *camera = m_Cameras[0];
	if(m_Highlights.isPlaying()) m_Cameras[0] = m_Highlights.getCamera();
	m_Renderer->m_ShowReplayTitle = m_Highlights.isPlaying();
	m_Renderer->m_ReplayTitle = m_Highlights.getTitle();
	m_Renderer->update();
	m_Renderer->m_ShowReplayTitle = false;
	m_Cameras[0] = camera;
	m_SoundSystem->update();
}

void CUSCore::loadTrackData()
{
	CGameCore::loadTrackData();

	printf("---Graphics track data\n");
	m_Renderer->loadTrackData();
}

void CUSCore::loadMovObjData()
{
	CGameCore::loadMovObjData();

	m_Highlights.reset();

	printf("---Graphics object data\n");
	if(!m_Renderer->loadObjData())
		{printf("Error while loading object graphics\n");}

	printf("---Sound data\n");
	m_SoundSystem->load();
}

void CUSCore::unloadData()
{
	CGameCore::unloadData();

	printf("---Graphics data\n");
	m_Renderer->unloadTrackData();
	m_Renderer->unloadObjData();

	printf("---Sound data\n");
	m_SoundSystem->unload();

	printf("---Cameras\n");
	for(unsigned int i=0; i < m_NumCameras; i++)
		delete *(m_Cameras+i);
	m_NumCameras = 0;
}
