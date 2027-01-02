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

#include <algorithm>
#include <cmath>

#include "translate.h"
#include "debug.h"

#include "apriljoke.h"
#include "holiday.h"
#include "uscore.h"
#include "lconfig.h"

#include "car.h"
#include "replayer.h"
#include "uidraw.h"
#include "SDL.h"

CUSCore::CUSCore(CGameWinSystem *winsys, CSound *soundsys)
{
	m_WinSys = winsys;
	m_SoundSystem = soundsys;

	debugPrint("---Renderer\n");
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
	debugPrint("---Renderer\n");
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

	debugPrint("Setting cameras\n");
	m_Renderer->setCameras(m_Cameras, m_NumCameras);
	m_SoundSystem->setCamera(m_Cameras[0]); //first camera

	//A replay is known completely, so the user can go to every moment of it
	if(m_GameType == eReplayGame)
	{
		float time;
		while(m_Recorder->readFrame(time, true))
			if(time > 0.0) m_Frames.add(time);
		m_Recorder->rewind();
	}

	m_FPS = 0.0; //to begin with
	m_ContinueTime = m_CountdownEnd = -1.0;
	m_ShowSongs = theMainConfig->getValue("sound", "show_song") != "false";
	m_Radio.hide();
	theAprilJoke.start(m_Jokes && m_GameType == eLocalGame && !m_Demo && isAprilFoolsDay());
	return true;
}

bool CUSCore::update()
{
	if(m_Rewinding || (!m_PanelOpen && m_CountdownEnd < 0.0 && startRewind()))
	{
		updateRewind();
		return true;
	}
	if(m_Highlights.isPlaying())
	{
		updateHighlights();
		return true;
	}
	if(m_PanelOpen) return updatePanel();
	if(m_CountdownEnd >= 0.0) return updateCountdown();

	theAprilJoke.update(theWorld->m_LastTime);

	//Simulation update
	if(!CGameCore::update())
	{
		if(m_GameType != eReplayGame) return false;
		openPanel(m_Frames.getEnd()); //the end of a replay: look at it again?
		return true;
	}
	if(m_GameType == eLocalGame && theWorld->m_LastTime > 0.0 && !theWorld->m_Paused) m_Frames.add(theWorld->m_LastTime);

	//Only once in a race, or it would become annoying
	if(!m_RewindHint && canRewind() && ((const CCar *)theWorld->getMovingObject(m_Cameras[0]->m_PrimaryTarget))->m_RuleStatus.state == CCarRuleStatus::eCrashed)
	{
		m_RewindHint = true;
		CChatMessage m;
		m.m_Message.format(_("Hold %s: turn back time"), 100, m_WinSys->getKeyLabel(eRewind).c_str());
		m.m_ToMovingObject = m_Cameras[0]->m_PrimaryTarget;
		theWorld->m_ChatSystem.sendMessage(m);
	}

	bool retval = true;

	//Escape:
	retval = retval && (!(m_WinSys->globalKeyWasPressed(eQuit)));

	//Not in network games, because the others don't wait
	if(m_WinSys->globalKeyWasPressed(ePause) && theWorld->m_LastTime > 0.0 && m_GameType != eNetworkGame)
		openPanel(theWorld->m_LastTime);

	//Cameras:
	for(unsigned int i = 0; i < m_NumCameras; i++)
	{
		CGameCamera *theCam = (CGameCamera *)m_Cameras[i];
		if(m_WinSys->playerKeyWasPressed(eCameraChange, i)) theCam->swithCameraMode(m_Renderer->hasCockpit(i));
		if(m_WinSys->playerKeyWasPressed(eCameraToggle, i)) theCam->switchTrackedObject();
		m_Cameras[i]->update();
	}

	//Next song:
	if(m_WinSys->globalKeyWasPressed(eNextSong)) m_SoundSystem->nextSong();

	//Debug messages
	theWorld->printDebug = m_WinSys->getKeyState('d');

	//Debugging and text output display:
	m_Console->clear();
	m_Console->print(CString().format(_("Frame rate: %.1f FPS"), 80, m_FPS));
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
	m_Renderer->m_ShowSignpost = !m_Demo && (m_GameType == eLocalGame || m_GameType == eNetworkGame);
	m_Renderer->update();
	if(theAprilJoke.getBorder() > 0.0) drawJokeBorder();
	SSongInfo song;
	CString source;
	if(theWorld->m_LastTime > 0.5 && m_ShowSongs && m_SoundSystem->isNewSong(song, source)) m_Radio.show(song, source);
	drawRadio();
	m_Console->draw();
	m_SoundSystem->update();
	if(theAprilJoke.hasEnded())
	{
		CChatMessage m;
		m.m_Message = _("April fool!");
		m.m_ToMovingObject = -1;
		theWorld->m_ChatSystem.sendMessage(m);
	}

	if(canShowHighlights() && m_Highlights.record((const CCar *)theWorld->getMovingObject(m_Cameras[0]->m_PrimaryTarget)))
	{
		setPause(true);
		m_RewindInHighlight = canRewind(); //later, the car has the state of an earlier moment
		m_Highlights.begin();
		m_HighlightTime = m_Timer.getTime();
		wasSkipped(); //forget older key presses
	}

	return retval;
}

//At the lower edge, where it doesn't hide the gauges; see CDashboard::draw
void CUSCore::drawRadio()
{
	const float w = m_WinSys->getWidth(), h = m_WinSys->getHeight();
	if(m_NumCameras == 3) m_Radio.draw(0.75 * w, 0.0); //nobody uses this part of the screen
	else if(m_NumCameras == 4 && h < 0.6 * w) m_Radio.draw(0.5 * w, 0.5 * 0.17 * w); //above those in the middle
	else m_Radio.draw(0.5 * w, 0.0);
}

//Crooked, and in all colors
void CUSCore::drawJokeBorder() const
{
	const float w = m_WinSys->getWidth(), h = m_WinSys->getHeight(), now = theWorld->m_LastTime;
	const float width = 46.0 * uiUnit() * theAprilJoke.getBorder();
	const int parts = 28; //of every side
	auto point = [&](int number, bool inside)
	{
		//Around the window, counterclockwise from the lower left corner
		const int side = number / parts % 4;
		const float part = float(number % parts) / parts, a = 2.0 * M_PI * number / parts;
		const float depth = inside ? width * (0.75 + 0.35 * sinf(3.0 * a + 5.0 * now) + 0.20 * sinf(7.0 * a - 8.0 * now)) : 0.0;
		const float along[] = {part * w, w - depth, (1.0f - part) * w, depth}, up[] = {depth, part * h, h - depth, (1.0f - part) * h};
		return CVector(along[side], up[side], 0);
	};
	uiBeginOverlay();
	for(int i = 0; i < 4 * parts; i++)
	{
		auto color = [&](float shift)
		{ return 0.55f + 0.45f * sinf(2.0 * M_PI * (3.0 * i / parts + shift) + 4.0 * now); };
		const CVector a = point(i, false), b = point(i + 1, false), c = point(i + 1, true), d = point(i, true);
		uiPolygon({a.x, a.y, b.x, b.y, c.x, c.y, d.x, d.y}, SUIColor(color(0.0), color(0.333), color(0.667), 0.92));
	}
	uiEndOverlay();
}

void CUSCore::openPanel(float time)
{
	setPause(true);
	m_BeforePause = SRaceFrame::get();
	m_PanelOpen = true;
	m_PanelTime = m_Timer.getTime();
	m_PausePanel.open(time, m_GameType == eReplayGame ? m_Frames.getEnd() : time, m_GameType == eReplayGame);
	m_WinSys->showMouseCursor(true);

	//Forget older presses
	wasSkipped();
	for(int key : {SDLK_LEFT, SDLK_RIGHT, SDLK_UP, SDLK_DOWN, SDLK_RETURN, SDLK_ESCAPE, SDLK_SPACE, SDLK_PAGEUP, SDLK_PAGEDOWN})
		m_WinSys->menuKeyWasPressed(key);
	m_WinSys->mouseWasClicked();
}

bool CUSCore::updatePanel()
{
	float now = m_Timer.getTime(), dt = now - m_PanelTime;
	m_PanelTime = now;
	if(dt > 0.1) dt = 0.1;
	theWorld->m_Lastdt = dt; //for the cameras

	//The key for the pause also ends it; on a gamepad, that's the one for pressing a button
	bool pause = m_WinSys->wasPressed(m_WinSys->getKeyFromGlobalKey(ePause));
	float before = m_PausePanel.getTime();
	CPausePanel::eAction action = m_PausePanel.update(*m_WinSys, dt);
	if(pause) action = CPausePanel::eContinue;
	float time = m_PausePanel.getTime();

	if(action == CPausePanel::eDrive)
	{
		m_ContinueTime = time;
		m_ContinueCar = m_Cameras[0]->getTrackedObject();
		action = CPausePanel::eStop;
	}
	if(action == CPausePanel::eStop || action == CPausePanel::eContinue)
	{
		SRaceFrame::set(m_BeforePause, m_BeforePause, 0.0);
		m_PanelOpen = false;
		m_WinSys->showMouseCursor(false);
		if(action == CPausePanel::eStop) return false;
		setPause(false);
		if(m_GameType == eReplayGame)
		{
			if(m_PausePanel.isAtEnd()) setReplayTime(0.01);
			else if(m_PausePanel.wasMoved()) setReplayTime(time);
		}
		wasSkipped();
		m_WinSys->playerKeyWasPressed(eCameraChange, 0);
		return true;
	}

	if(m_PausePanel.wasMoved()) m_Frames.show(time);

	for(unsigned int i = 0; i < m_NumCameras; i++)
	{
		if(action == CPausePanel::eCamera || m_WinSys->playerKeyWasPressed(eCameraChange, i)) m_Cameras[i]->swithCameraMode();
		if(m_WinSys->playerKeyWasPressed(eCameraToggle, i)) m_Cameras[i]->switchTrackedObject();
		if(fabsf(time - before) > 0.3) m_Cameras[i]->setTrackedObject(m_Cameras[i]->getTrackedObject()); //a jump
		m_Cameras[i]->update();
	}

	m_Renderer->m_ShowDashboards = false;
	if(m_NumCameras == 1) m_Renderer->m_CoveredPart = CPausePanel::getHeight();
	m_Renderer->update();
	m_Renderer->m_CoveredPart = 0.0;
	m_Renderer->m_ShowDashboards = true;
	m_PausePanel.draw((const CCar *)theWorld->getMovingObject(m_Cameras[0]->getTrackedObject()));
	m_WinSys->drawCursor();
	m_SoundSystem->update();
	return true;
}

/*
----------------------------------------
   DRIVING ON FROM A REPLAY
----------------------------------------
*/

bool CUSCore::wantsToContinue(float &time, unsigned int &car) const
{
	time = m_ContinueTime;
	car = m_ContinueCar;
	return m_ContinueTime >= 0.0;
}

void CUSCore::onContinuedFrame()
{
	m_Frames.add(theWorld->m_LastTime); //for looking back during a pause
}

bool CUSCore::startContinued(float time)
{
	setStartTime();
	if(!continueReplay(time)) return false;
	m_Frames.goBack(theWorld->m_LastTime);
	setPause(true);
	m_PanelTime = m_Timer.getTime();
	m_CountdownEnd = m_PanelTime + 3.0;
	return true;
}

//The car is already moving, so the driver needs some time to look
bool CUSCore::updateCountdown()
{
	const float now = m_Timer.getTime();
	theWorld->m_Lastdt = std::min(now - m_PanelTime, 0.1f); //for the cameras
	m_PanelTime = now;
	if(m_WinSys->globalKeyWasPressed(eQuit)) return false;
	if(now >= m_CountdownEnd)
	{
		m_CountdownEnd = -1.0;
		wasSkipped(); //forget older key presses
		setPause(false);
		return true;
	}

	for(unsigned int i = 0; i < m_NumCameras; i++)
	{
		if(m_WinSys->playerKeyWasPressed(eCameraChange, i)) m_Cameras[i]->swithCameraMode(m_Renderer->hasCockpit(i));
		m_Cameras[i]->jump();
		m_Cameras[i]->update();
	}
	m_Renderer->update();
	const float left = m_CountdownEnd - now, u = uiUnit();
	uiBeginOverlay();
	uiText(0.5 * m_WinSys->getWidth(), 0.42 * m_WinSys->getHeight(), (110.0 + 40.0 * (left - floorf(left))) * u, CString(int(ceilf(left))), uiHighlightColor, eUICenter);
	uiEndOverlay();
	m_SoundSystem->update();
	return true;
}

/*
----------------------------------------
   DEMO AND SCENES
----------------------------------------
*/

void CUSCore::renderWith(CGameCamera &camera)
{
	CGameCamera *old = m_Cameras[0];
	m_Cameras[0] = &camera;
	m_Renderer->m_ShowDashboards = false;
	m_Renderer->m_InMenu = true;
	m_Renderer->update();
	m_Renderer->m_InMenu = false;
	m_Renderer->m_ShowDashboards = true;
	m_Cameras[0] = old;
}

void CUSCore::startDemo()
{
	m_DemoCamera.start();
	m_SoundSystem->setCamera(&m_DemoCamera);
	m_DemoTime = 0.0;
	setStartTime();
}

bool CUSCore::updateDemo()
{
	const float length = 60.0, fade = 0.7;
	if(!CGameCore::update()) return false;
	m_DemoTime += theWorld->m_Lastdt;
	if(m_DemoTime > length || m_WinSys->anythingWasPressed()) return false;

	m_DemoCamera.update();
	renderWith(m_DemoCamera);
	m_SoundSystem->update();

	//The title, like at the beginning of a film
	uiBeginOverlay();
	float w = m_WinSys->getWidth(), h = m_WinSys->getHeight(), u = uiUnit(), bar = 0.075 * h;
	uiRoundRect(0, 0, w, bar, 0, SUIColor(0, 0, 0));
	uiRoundRect(0, h - bar, w, bar, 0, SUIColor(0, 0, 0));

	float big = std::clamp((5.0f - m_DemoTime) / 0.8f, 0.0f, 1.0f); //first in the middle, and then small in the corner
	big = big * big * (3.0 - 2.0 * big);
	float logo = (190.0 + 270.0 * big) * u, x = 18.0 * u + big * (0.5 * (w - logo) - 18.0 * u);
	float y = h - bar - 8.0 * u - UI_LOGO_RATIO * logo - big * 0.16 * h;
	uiLogo(x, y, logo, std::min(1.0f, m_DemoTime / 0.8f));

	if(m_DemoTime > 5.5)
	{
		const CCar *car = (const CCar *)theWorld->getMovingObject(m_DemoCamera.getTrackedObject());
		uiText(22.0 * u, 0.5 * bar, 15.0 * u, car->m_DriverName, uiHighlightColor);
		uiText(22.0 * u + uiTextWidth(car->m_DriverName + "  ", 15.0 * u), 0.5 * bar, 13.0 * u, car->m_CarName, uiTextColor);
	}
	float pulse = 0.65 + 0.35 * sinf(3.5 * m_DemoTime);
	uiText(w - 22.0 * u, 0.5 * bar, 14.0 * u, _("Press any key"), SUIColor(1.0, 1.0, 1.0, pulse), eUIRight);

	float dark = std::max(1.0f - m_DemoTime / fade, 1.0f - (length - m_DemoTime) / fade);
	if(dark > 0.0) uiRoundRect(0, 0, w, h, 0, SUIColor(0, 0, 0, dark));
	uiEndOverlay();
	return true;
}

bool CUSCore::loadScene(const CString &trackfile, const CObjectChoice &car)
{
	m_Demo = m_LoadingScene = true;
	initLocalGame(trackfile);
	bool ok = addCar(car) && addCamera(0) && CGameCore::readyAndLoad();
	m_Demo = m_LoadingScene = false;
	if(!ok) return false;

	m_Renderer->setCameras(m_Cameras, m_NumCameras);
	m_SceneCamera.setTrackedObject(0);

	//The car is placed at the start, and comes to rest on its wheels
	theWorld->m_Lastdt = 0.01;
	theWorld->m_LastTime = -0.01;
	for(int i = 0; i < 100; i++)
	{
		for(CSimulation *s : m_Simulations) s->update();
		theWorld->m_LastTime += theWorld->m_Lastdt;
	}
	theWorld->m_ChatSystem.loopBack();
	theWorld->m_Paused = true;

	//In the middle of the road instead of on its lane, so that the picture is symmetric.
	//A bit further, so that the gate of the start is behind the camera
	CCar *own = (CCar *)theWorld->getMovingObject(0);
	m_Renderer->m_MenuRoad.place(*own, 12);
	const CVector right = own->m_OrientationMatrix * CVector(1, 0, 0);
	const CVector tile(TILESIZE * roundf(own->m_Position.x / TILESIZE), 0, TILESIZE * roundf(own->m_Position.z / TILESIZE));
	own->m_Position += (tile - own->m_Position).dotProduct(CVector(right.x, 0, right.z)) * CVector(right.x, 0, right.z);
	own->m_Position += own->m_OrientationMatrix * CVector(0, 0, -9.0);
	own->resetBodyPositions();

	m_DemoTime = m_Timer.getTime();
	m_HasScene = true;
	return true;
}

void CUSCore::drawScene(eSceneView view, float shiftX, float shiftY)
{
	float now = m_Timer.getTime() - m_DemoTime;
	theWorld->m_Lastdt = std::clamp(now - theWorld->m_LastTime, 0.001f, 0.1f);
	theWorld->m_LastTime = now; //water, clouds etc.

	const CCar *car = (const CCar *)theWorld->getMovingObject(0);
	if(view == eBehindCar) m_SceneCamera.viewFromBehind(*car);
	else m_SceneCamera.viewTrack(now, float(m_WinSys->getWidth()) / m_WinSys->getHeight(), shiftX, shiftY);

	m_Renderer->m_ShowNames = false;
	m_Renderer->m_Overview = view == eWholeTrack;
	m_Renderer->m_ShowMenuRoad = view == eBehindCar;
	renderWith(m_SceneCamera);
	m_Renderer->m_Overview = m_Renderer->m_ShowMenuRoad = false;
	m_Renderer->m_ShowNames = true;
}

bool CUSCore::getScenePosition(const CVector &pos, float &x, float &y) const
{
	CVector p = m_SceneCamera.getOrientation().transpose() * (pos - m_SceneCamera.getPosition());
	if(p.z > -1.0) return false;
	float w = m_WinSys->getWidth(), h = m_WinSys->getHeight(), view = -p.z * m_SceneCamera.getFieldOfView();
	x = 0.5 * w + 0.5 * h * p.x / view;
	y = 0.5 * h + 0.5 * h * p.y / view;
	return true;
}

//Only if there is one human player: the others don't want to wait
//A short press does nothing: it could be a mistake, and the race would not count any more
bool CUSCore::startRewind()
{
	const float now = m_Timer.getTime();
	if(!m_WinSys->globalKeyIsDown(eRewind))
	{
		m_RewindKeyTime = -1.0;
		return false;
	}
	if(m_RewindKeyTime < 0.0) m_RewindKeyTime = now;
	if(now < m_RewindKeyTime + 0.25) return false;

	if(!canRewind()) return false;
	if(m_Highlights.isPlaying())
	{
		m_Highlights.end();
		setPause(false);
	}
	if(!canRewind()) return false; //while it's shown again, the car hasn't finished yet

	setPause(true);
	m_Rewinding = true;
	m_RewindTime = m_RewindFrom = theWorld->m_LastTime;
	m_RewindSpeed = 1.5;
	m_PanelTime = now;
	return true;
}

void CUSCore::updateRewind()
{
	const float now = m_Timer.getTime(), dt = std::min(now - m_PanelTime, 0.1f);
	m_PanelTime = now;
	theWorld->m_Lastdt = dt; //for the cameras

	const bool ready = !m_WinSys->globalKeyIsDown(eRewind);
	if(ready)
	{
		m_Rewinding = false;
		setPause(false);
		const float time = goBack(m_RewindTime);
		m_Frames.goBack(time);
		m_Highlights.goBack(time);
		m_Renderer->goBack(time);
		m_RewindKeyTime = -1.0;
		wasSkipped(); //forget older key presses
		m_WinSys->playerKeyWasPressed(eReset, 0);
	}
	else
	{
		m_RewindSpeed = std::min(m_RewindSpeed + 2.5f * dt, 6.0f);
		m_RewindTime = std::max(getOldestTime(), m_RewindTime - m_RewindSpeed * dt);
		m_Frames.show(m_RewindTime);
	}

	for(unsigned int i = 0; i < m_NumCameras; i++)
	{
		m_Cameras[i]->jump(); //it can't follow a car that is so fast
		m_Cameras[i]->update();
	}
	m_Renderer->m_ShowReplayTitle = !ready;
	m_Renderer->m_RewoundTime = m_RewindFrom - m_RewindTime;
	m_Renderer->update();
	m_Renderer->m_ShowReplayTitle = false;
	m_Renderer->m_RewoundTime = -1.0;
	m_SoundSystem->update();
}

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
	m_Renderer->m_ReplayHint = m_RewindInHighlight ? CString().format(_("Hold %s: turn back time"), 100, m_WinSys->getKeyLabel(eRewind).c_str()) : CString();
	m_Renderer->update();
	m_Renderer->m_ShowReplayTitle = false;
	m_Cameras[0] = camera;
	m_SoundSystem->update();
}

bool CUSCore::loadTrackData()
{
	if(!CGameCore::loadTrackData()) return false;

	if(m_LoadingScene) m_Renderer->m_MenuRoad.loadTiles();
	debugPrint("---Graphics track data\n");
	m_Renderer->loadTrackData();
	return true;
}

bool CUSCore::loadMovObjData()
{
	if(!CGameCore::loadMovObjData()) return false;

	m_Highlights.reset();
	m_Rewinding = m_RewindHint = false;
	m_RewindKeyTime = -1.0;
	m_Frames.clear();
	m_PanelOpen = false;

	debugPrint("---Graphics object data\n");
	if(!m_Renderer->loadObjData())
	{
		printf("Error while loading object graphics\n");
	}

	if(m_LoadingScene) return true; //without sound
	debugPrint("---Sound data\n");
	m_SoundSystem->load();
	return true;
}

void CUSCore::unloadData()
{
	m_HasScene = false;
	CGameCore::unloadData();

	debugPrint("---Graphics data\n");
	m_Renderer->unloadTrackData();
	m_Renderer->unloadObjData();

	debugPrint("---Sound data\n");
	m_SoundSystem->unload();

	debugPrint("---Cameras\n");
	for(unsigned int i = 0; i < m_NumCameras; i++)
		delete *(m_Cameras + i);
	m_NumCameras = 0;
}
