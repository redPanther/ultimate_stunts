/***************************************************************************
                          gamerenderer.h  -  Renderer using world object
                             -------------------
    begin                : di apr 8 2003
    copyright            : (C) 2003 by CJP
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

#ifndef GAMERENDERER_H
#define GAMERENDERER_H

#include <memory>
#include <unordered_map>

#include "raceeffects.h"
#include "rearlights.h"
#include "holidayscene.h"
#include "menuroad.h"
#include "messageline.h"
#include "fence.h"
#include "signs.h"
#include "codriver.h"
#include "signpost.h"
#include "renderer.h"
#include "retro.h"
#include "gamecamera.h"
#include "sceneshader.h"

#include "graphicworld.h"
#include "movingobject.h"

/**
  *@author CJP
  */

class CGameRenderer : public CRenderer
{
public:
	CGameRenderer();
	~CGameRenderer() override;

	bool reloadConfiguration() override;

	bool loadTrackData();
	void unloadTrackData();
	bool loadObjData();
	void unloadObjData();

	//DON't use setCamera with CGameRenderer, use this instead!
	void setCameras(CGameCamera **cams, unsigned int num);

	void update() override;

	//Instead of the dashboards, show that this is a replay
	bool m_ShowReplayTitle;

	//What is drawn over the 3D picture
	bool m_ShowDashboards = true, m_ShowNames = true;
	bool m_InMenu = false; //the scene behind the main menu, or the demo

	//The whole track is seen from far away
	bool m_Overview = false;

	//This road is shown instead of the track
	CMenuRoad m_MenuRoad;
	bool m_ShowMenuRoad = false;

	//Something covers this part of the picture at the lower side, so the middle is higher
	float m_CoveredPart = 0.0;
	CString m_ReplayTitle, m_ReplayHint;

	void showSong(const SSongInfo &song);
	void hideSong() { m_Song.seconds = 0.0; }
	float m_RewoundTime = -1.0; //s; >= 0.0: show this instead of the title of a replay
	bool m_ShowSignpost = false; //somebody drives a car now
	void goBack(float time) { m_Effects.goBack(time); } //the race goes on at an earlier time

	//Whether a camera in a car shows more than the gauges
	bool hasCockpit(unsigned int n);

	CGraphicWorld *m_GraphicWorld; //TODO: place in CUSCore

protected:
	CGameCamera **m_Cameras = nullptr;
	unsigned int m_NumCameras;
	unsigned int m_CurrentCamera = 0;
	int camx = 0, camy = 0, camz = 0;

	//Clipping plane of active camera
	//Used for faster, object-level clipping
	//(compared to OpenGL face-based clipping)
	CVector m_CamPlaneNor;
	float m_CamPlaneDist = 0.0;

	void updateView();
	void clearScreen();
	void updateShadows();
	void updateShadowMaps();
	void updateShader();
	CSceneShader *m_Shader; //NULL: use the fixed OpenGL lighting
	int m_ShaderShadowSize;
	std::unique_ptr<CRetroScreen> m_RetroScreen, m_RetroMirror; //empty: normal pixels
	void updateRetroScreen();
	void updateReflections();
	void updateParticleSystems();
	void selectCamera(unsigned int n, bool threed = true);
	void getViewport(unsigned int n, unsigned int &x, unsigned int &y, unsigned int &w, unsigned int &h) const;
	CDashboard *getDashboard(const CGameCamera &camera); //as this camera shows it
	const CGameCamera *getGameCamera() const; //nullptr while drawing a reflection or a mirror
	void renderScene();
	void updateMirrors(); //of the current camera
	void viewWindscreen(unsigned int n);
	void viewMirrors();
	std::vector<CDashboard::SMirror> m_Mirrors;
	std::vector<GLuint> m_MirrorTextures;
	int m_MirrorObject = -1; //whose mirror is drawn now, -1: none

	void viewBackground();
	void viewMovObj(unsigned int n);
	void viewGhost(unsigned int n);
	void viewRain();
	std::unordered_map<int, float> m_RoofHeight; //of the places where it has rained, see viewRain()
	CRaceEffects m_Effects;
	CSigns m_Signs;
	CFence m_Fence;
	CHolidayScene m_Holiday;
	bool m_ShowEffects;
	void updateLamps();
	static bool hasLight(const CMovingObject *mo); //are the headlights on?
	void viewLamps();
	CRearLights m_RearLights;
	void viewRearLights(); //the glow

	void viewDashboard(unsigned int n);
	void viewReplayTitle();
	void viewCoDriver(unsigned int n);
	void viewMessageLine(unsigned int n);
	CMessageLine m_MessageLines[4]; //one for every camera
	CMessageLine::SSong m_Song;
	void viewPowerGear(unsigned int n);
	bool m_ShowCoDriver;
	CCoDriver m_CoDrivers[4]; //one for every camera

	CSignpost m_Signposts[4]; //the same
	bool m_UseSignpost;
	void updateSignpost(unsigned int n);
	void viewSignpostMarks(const CSignpost &s);
	void viewSignpostArrow(const CSignpost &s);
	void viewDriverNames();
	void viewLensFlare();

	void viewTrack_normal();
	int findGroundTile(bool &plain) const;
	void setGroundColor(const CVector &ambient, const CVector &light);
	bool isMenuRoadVisible() const { return m_ShowMenuRoad && m_MenuRoad.isPlaced(); }
	void viewSurroundings(); //the land outside the track
	void viewRetroGround(); //up to the horizon
	void viewTrack_displaylist();

	void viewTrackPart(
		int xmin, int ymin,
		int xmax, int ymax,
		int dx, int dy,
		int cur_zpos);
	void viewPillar(int x, int y, int cur_zpos);

	int m_UpdateBodyReflection;

	int m_ViewportW = 0, m_ViewportH = 0; //pixel size of the current viewport
	float m_FieldOfView = 0.25; //of the current viewport, see CGameCamera
};

#endif
