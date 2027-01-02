/***************************************************************************
                          gamerenderer.cpp  -  Renderer using world object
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
#include "usgl.h"
#include "glextensions.h"
#include <cstdio>
#include <algorithm>
#include <map>
#include <cmath>
#include "lconfig.h"
#include "pi.h"

#include "holiday.h"
#include "gamerenderer.h"
#include "console.h"

#include "world.h"
#include "uidraw.h"

#include "translate.h"

#include "timer.h"

#define MENU_PLACES 75.0f //m; the holiday decoration at the start also fits to the road of the menu

//TODO: remove this when not debugging
CTimer _DebugTimer;

CGameRenderer::CGameRenderer()
{
	m_GraphicWorld = new CGraphicWorld();
	m_NumCameras = 1;
	m_ShowReplayTitle = false;
	m_Shader = nullptr;
	m_ShowEffects = true;
	m_ShowCoDriver = theMainConfig->getValue("simulation", "co_driver") != "false";
	m_UseSignpost = theMainConfig->getValue("simulation", "signpost") != "false";
	m_ShaderShadowSize = 0;
	updateShader();
	updateRetroScreen();

	m_UpdateBodyReflection = -1;
}

bool CGameRenderer::reloadConfiguration()
{
	if(!CRenderer::reloadConfiguration()) return false;

	if(!m_GraphicWorld->reloadConfiguration()) return false;
	m_ShowEffects = theMainConfig->getValue("animation", "effects") != "false";
	m_ShowCoDriver = theMainConfig->getValue("simulation", "co_driver") != "false";
	m_UseSignpost = theMainConfig->getValue("simulation", "signpost") != "false";

	updateShader();
	updateRetroScreen();

	return true;
}

CGameRenderer::~CGameRenderer()
{
	if(!m_MirrorTextures.empty()) glDeleteTextures(m_MirrorTextures.size(), m_MirrorTextures.data());
	unloadTrackData();
	delete m_GraphicWorld;
	delete m_Shader;
}

//Create or delete the shader, depending on the settings
void CGameRenderer::updateShader()
{
	if(m_Shader != nullptr && m_Settings.m_Shaders && m_ShaderShadowSize == m_Settings.m_ShadowMapSize)
		return;

	delete m_Shader;
	m_Shader = nullptr;
	if(!m_Settings.m_Shaders) return;

	m_Shader = new CSceneShader;
	m_ShaderShadowSize = m_Settings.m_ShadowMapSize;
	if(!m_Shader->init(m_ShaderShadowSize))
	{
		printf("   Shaders are not supported: using simple lighting\n");
		delete m_Shader;
		m_Shader = nullptr;
		m_Settings.m_Shaders = false;
	}
}

void CGameRenderer::updateRetroScreen()
{
	if(m_Shader != nullptr) m_Shader->setFlat(m_Settings.m_Retro);
	if(m_Settings.m_Retro == (m_RetroScreen != nullptr)) return;

	m_RetroScreen.reset();
	m_RetroMirror.reset();
	if(!m_Settings.m_Retro) return;
	m_RetroScreen = std::make_unique<CRetroScreen>();
	if(!m_RetroScreen->init()) m_RetroScreen.reset();
	m_RetroMirror = std::make_unique<CRetroScreen>();
	if(!m_RetroMirror->init()) m_RetroMirror.reset();
}

bool CGameRenderer::loadTrackData()
{
	if(!m_GraphicWorld->loadWorld())
		return false;

	{
		CVector cc = m_GraphicWorld->m_Background->getClearColor();
		glClearColor(cc.x, cc.y, cc.z, 1.0);

		CVector fc = m_GraphicWorld->m_Background->getFogColor();
		m_FogColor[0] = fc.x;
		m_FogColor[1] = fc.y;
		m_FogColor[2] = fc.z;
		m_FogColor[3] = 1.0;
		if(m_Settings.m_FogMode >= 0)
			glFogfv(GL_FOG_COLOR, m_FogColor);
	}

	//Fog and rain make it impossible to see far
	{
		const CTrack::SEnv &env = theWorld->getTrack()->m_Environment;
		float distance = TILESIZE * m_Settings.m_VisibleTiles * env.m_FogDistance;
		glFogf(GL_FOG_END, distance);
		glFogf(GL_FOG_DENSITY, 2.0 / distance);
		if(m_Settings.m_Retro)
		{
			//The dashboard etc. enable the fog again, if there is a mode
			m_Settings.m_FogMode = env.m_FogDistance < 1.0 ? GL_LINEAR : -1;
			if(m_Settings.m_FogMode >= 0) glEnable(GL_FOG);
			else glDisable(GL_FOG);
		}
	}

	//Lighting:
	CTrack *theTrack = theWorld->getTrack();
	CVector lightCol = theTrack->m_Environment.m_LightColor;
	CVector ambCol = theTrack->m_Environment.m_AmbientColor;

	GLfloat light_color[] = {lightCol.x, lightCol.y, lightCol.z, 1.0};
	GLfloat specular_color[] = {3.0f * lightCol.x, 3.0f * lightCol.y, 3.0f * lightCol.z, 1.0f};
	GLfloat ambient_color[] = {ambCol.x, ambCol.y, ambCol.z, 1.0};

	glLightfv(GL_LIGHT0, GL_DIFFUSE, light_color);
	glLightfv(GL_LIGHT0, GL_SPECULAR, specular_color);
	glLightfv(GL_LIGHT1, GL_AMBIENT, ambient_color);
	setGroundColor(ambCol, lightCol);

	return true;
}

void CGameRenderer::unloadTrackData()
{
	m_MenuRoad.clear();
	m_GraphicWorld->unloadWorld();
}

bool CGameRenderer::loadObjData()
{
	m_Effects.reset();
	m_Signs.reset();
	m_Fence.reset();
	m_Holiday.reset();
	for(CCoDriver &c : m_CoDrivers) c.reset();
	for(CSignpost &s : m_Signposts) s.reset();
	m_RoofHeight.clear();
	return m_GraphicWorld->loadObjects();
}

void CGameRenderer::unloadObjData()
{
	//TODO
}

void CGameRenderer::setCameras(CGameCamera **cams, unsigned int num)
{
	m_Cameras = cams;
	m_NumCameras = num;
}

void CGameRenderer::update()
{
	if(!m_Overview)
	{
		updateView();
		return;
	}

	//Everything is visible, without fog
	const SGraphicSettings settings = m_Settings;
	m_Settings.m_VisibleTiles = 200;
	m_Settings.m_TrackDisplayList = false;
	m_Settings.m_UseBackground = true;
	glPushAttrib(GL_FOG_BIT);
	if(m_Settings.m_FogMode >= 0)
	{
		m_Settings.m_FogMode = GL_LINEAR;
		glFogi(GL_FOG_MODE, GL_LINEAR);
		glFogf(GL_FOG_START, 1.0e6);
		glFogf(GL_FOG_END, 2.0e6);
	}

	//At noon, so that the shape of the track is clear
	glPushAttrib(GL_LIGHTING_BIT);
	if(!theWorld->getTrack()->m_Environment.m_Night)
	{
		const GLfloat light[] = {0.85, 0.82, 0.76, 1.0}, ambient[] = {0.45, 0.47, 0.50, 1.0};
		glLightfv(GL_LIGHT0, GL_DIFFUSE, light);
		glLightfv(GL_LIGHT1, GL_AMBIENT, ambient);
	}
	updateView();
	glPopAttrib();
	glPopAttrib();
	m_Settings = settings;
}

void CGameRenderer::updateView()
{
	if(m_UpdateBodyReflection >= 0)
	{
		//Reflections only show what is near, see CDynamicReflection::update
		const int visibleTiles = m_Settings.m_VisibleTiles;
		m_Settings.m_VisibleTiles = std::min(visibleTiles, 2 + int(REFLECTION_RANGE / TILESIZE));
		clearScreen();
		renderScene();
		m_Settings.m_VisibleTiles = visibleTiles;
	}
	else
	{
		//float tstart = _DebugTimer.getTime();

		updateShadows();
		updateParticleSystems();
		m_Effects.update(m_ShowEffects);
		m_Signs.update();
		updateReflections();
		//fprintf(stderr, "Update reflections: %.5f\n\n\n", _DebugTimer.getTime() - tstart);

		clearScreen();
		for(unsigned int i = 0; i < m_NumCameras; i++)
		{
			//float tcam = _DebugTimer.getTime();
			m_CurrentCamera = i;

			//3D part
			selectCamera(i);
			updateSignpost(i);
			updateShadowMaps();
			updateMirrors();
			const int height = theWinSystem->getHeight();
			bool retro = m_RetroScreen != nullptr && m_RetroScreen->begin(m_Overview ? height / 600 : getRetroPixelSize(height));
			renderScene();
			if(retro) m_RetroScreen->end();

			//2D part
			selectCamera(i, false);
			if(m_ShowDashboards && !m_ShowReplayTitle) viewWindscreen(m_Cameras[i]->getTrackedObject());
			if(m_ShowNames) viewDriverNames();
			if(m_ShowReplayTitle) viewReplayTitle();
			else if(m_ShowDashboards)
			{
				viewMirrors(); //after the names, which would be visible in the glass
				viewDashboard(m_Cameras[i]->getTrackedObject());
				if(m_ShowCoDriver) viewCoDriver(i);
				viewMessageLine(i);
				viewSignpostArrow(m_Signposts[i]);
				viewPowerGear(m_Cameras[i]->getTrackedObject());
			}
			//fprintf(stderr, "Viewport output: %.5f\n\n\n", _DebugTimer.getTime() - tcam);
		}

		//fprintf(stderr, "Rendering: %.5f\n\n\n", _DebugTimer.getTime() - tstart);
	}
}

void CGameRenderer::clearScreen()
{
	if(m_Settings.m_ZBuffer)
		glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
	else
		glClear(GL_COLOR_BUFFER_BIT);
}

void CGameRenderer::updateShadows()
{
	if(m_Settings.m_ShadowSize <= 4 || m_Shader != nullptr) return;

	CVector lightDir = theWorld->getTrack()->m_Environment.m_LightDirection;
	CVector lightColor = theWorld->getTrack()->m_Environment.m_LightColor;
	CVector ambientColor = theWorld->getTrack()->m_Environment.m_AmbientColor;

	CVector totalColor = 1.4 * lightColor + ambientColor;

	CVector shadowColor(
		lightColor.x / totalColor.x,
		lightColor.y / totalColor.y,
		lightColor.z / totalColor.z);

	for(unsigned int i = 0; i < m_GraphicWorld->getNumObjects(CDataObject::eMovingObject); i++)
	{
		if(theWorld->getMovingObject(i)->m_Ghost) continue;
		CDynamicShadow *shadow = m_GraphicWorld->getMovObjShadow(i);
		shadow->setLightSource(lightDir, shadowColor);
		shadow->update(&m_Settings, theWorld->m_LastTime);
	}
}

//The shadows of the track and the moving objects, for the current camera
void CGameRenderer::updateShadowMaps()
{
	if(m_Shader == nullptr || !m_Shader->hasShadows()) return;

	const CTrack *track = theWorld->getTrack();

	glEnableClientState(GL_VERTEX_ARRAY);
	glEnableClientState(GL_NORMAL_ARRAY);
	glEnableClientState(GL_TEXTURE_COORD_ARRAY);

	for(unsigned int cascade = 0; cascade < CSceneShader::NUM_CASCADES; cascade++)
	{
		m_Shader->beginShadowMap(cascade, *m_Camera, track->m_Environment.m_LightDirection);

		//Distance from the center to the middle of a tile. High tiles can throw their
		//shadow from further away.
		CVector center = m_Shader->getShadowCenter();
		CVector dir = track->m_Environment.m_LightDirection.normal();
		float range = 1.5 * m_Shader->getShadowRadius() + 0.75 * TILESIZE;
		int tiles = 1 + int((range + 2 * TILESIZE) / TILESIZE);
		int cx = int(0.5 + center.x / TILESIZE), cz = int(0.5 + center.z / TILESIZE);

		const bool menuRoad = isMenuRoadVisible();
		if(menuRoad) m_MenuRoad.draw(*m_GraphicWorld, m_Settings, nullptr, center, range, cascade == 0 ? 1 : 3);
		for(int x = std::max(0, cx - tiles); !menuRoad && x <= std::min(track->m_L - 1, cx + tiles); x++)
			for(int z = std::max(0, cz - tiles); z <= std::min(track->m_W - 1, cz + tiles); z++)
				for(int h = 0; h < track->m_H; h++)
				{
					const STile &tile = track->m_Track[h + track->m_H * (z + track->m_W * x)];
					if(tile.m_Model == 0) break;

					CVector pos(x * TILESIZE, tile.m_Z * VERTSIZE, z * TILESIZE);
					CVector diff = pos - center;
					diff -= diff.component(dir); //as seen from the light
					if(diff.abs() > range) continue;

					glPushMatrix();
					glTranslatef(pos.x, pos.y, pos.z);
					glRotatef(90 * tile.m_R, 0, 1, 0);
					m_GraphicWorld->getTile(tile.m_Model)->draw(&m_Settings, nullptr, cascade == 0 ? 1 : 3, theWorld->m_LastTime);
					glPopMatrix();
				}

		for(unsigned int i = 0; i < theWorld->getNumObjects(CDataObject::eMovingObject); i++)
		{
			CMovingObject *mo = theWorld->getMovingObject(i);
			if(mo->m_Ghost) continue;
			for(unsigned int j = 0; j < mo->m_Bodies.size(); j++)
			{
				CBody &b = mo->m_Bodies[j];
				if((b.m_Position - center).abs() > 1.5 * m_Shader->getShadowRadius()) continue;

				glPushMatrix();
				glTranslatef(b.m_Position.x, b.m_Position.y, b.m_Position.z);
				glMultMatrixf(b.m_OrientationMatrix.gl_mtr());
				m_GraphicWorld->getMovObjBound(b.m_Body)->draw(
					&m_Settings, nullptr, 1, theWorld->m_LastTime);
				glPopMatrix();
			}
		}

		const float places = 1.5 * m_Shader->getShadowRadius();
		if(!menuRoad) m_Signs.draw(center, places);
		m_Holiday.drawPlaces(center, menuRoad ? std::min(places, MENU_PLACES) : places);

		m_Shader->endShadowMap();
	}

	glDisableClientState(GL_TEXTURE_COORD_ARRAY);
	glDisableClientState(GL_NORMAL_ARRAY);
	glDisableClientState(GL_VERTEX_ARRAY);
}

void CGameRenderer::updateReflections()
{
	static int currentSide = 0;
	static int currentObject = 0;
	currentSide++;
	if(currentSide >= 6) currentSide = 0;

	if(currentSide == 0 || m_Settings.m_UpdRefAllSides)
		currentObject++;

	/*
	The following lines are OUTSIDE the previous if, because the number of
	objects can decrease, e.g. between different game sessions.
	*/
	if(currentObject >= (int)(m_NumCameras * theWorld->getNumObjects(CDataObject::eMovingObject)))
		currentObject = 0;


	/*
	//initialising reflections if they don't exist
	unsigned int numRequired = m_NumCameras * m_World->getNumObjects(CDataObject::eMovingObject);
	unsigned int numPresent = m_MovingObjectReflections.size();
	if(numPresent < numRequired)
		for(unsigned int i=0; i< (numRequired - numPresent); i++)
		{
			CDynamicReflection r(m_Settings.m_ReflectionSize);
			m_MovingObjectReflections.push_back(r);
		}
	*/

	//Updating the reflection images
	if(m_Settings.m_UpdRefAllObjs)
	{
		for(unsigned int cam = 0; cam < m_NumCameras; cam++)
		{
			m_CurrentCamera = cam;

			for(unsigned int obj = 0; obj < theWorld->getNumObjects(CDataObject::eMovingObject); obj++)
			{
				CMovingObject *mo = theWorld->getMovingObject(obj);
				if(mo->m_Ghost) continue;
				CVector pos = mo->m_Position;

				//we don't have to update a reflection that is not visible
				if((pos - m_Cameras[cam]->getPosition()).abs() > m_Settings.m_ReflectionDist) continue;

				//camera
				CCamera front;
				pos += mo->m_OrientationMatrix * mo->getCameraPos();
				front.setPosition(pos);
				front.setOrientation(m_Cameras[cam]->getOrientation());

				//update reflection
				m_UpdateBodyReflection = obj;

				CDynamicReflection *theRefl = m_GraphicWorld->getMovObjReflection(obj, cam);
				//unsigned int index = cam + m_NumCameras * obj;
				//CDynamicReflection *theRefl = m_MovingObjectReflections[index];

				if(m_Settings.m_UpdRefAllSides)
				{
					theRefl->update(this, &front);
				}
				else
				{
					theRefl->update(this, &front, currentSide);
				}
			}
		}
	}
	else
	{
		unsigned int obj = currentObject / m_NumCameras;
		unsigned int cam = currentObject - m_NumCameras * obj;
		m_CurrentCamera = cam;

		CMovingObject *mo = theWorld->getMovingObject(obj);
		CVector pos = mo->m_Position;

		//we don't have to update a reflection that is not visible
		if(!mo->m_Ghost && (pos - m_Cameras[cam]->getPosition()).abs() <= m_Settings.m_ReflectionDist)
		{
			//camera
			CCamera front;
			pos += mo->m_OrientationMatrix * mo->getCameraPos();
			front.setPosition(pos);
			front.setOrientation(m_Cameras[cam]->getOrientation());

			//update reflection
			m_UpdateBodyReflection = obj;

			CDynamicReflection *theRefl = m_GraphicWorld->getMovObjReflection(obj, cam);
			//unsigned int index = cam + m_NumCameras * obj;
			//CDynamicReflection *theRefl = m_MovingObjectReflections[index];

			if(m_Settings.m_UpdRefAllSides)
			{
				theRefl->update(this, &front);
			}
			else
			{
				theRefl->update(this, &front, currentSide);
			}
		}
	}

	m_UpdateBodyReflection = -1;
}

//A car with more damage than this starts to smoke
#define SMOKE_DAMAGE 0.5

void CGameRenderer::updateParticleSystems()
{
	for(unsigned int i = 0; i < m_GraphicWorld->getNumObjects(CDataObject::eMovingObject); i++)
	{
		CMovingObject *mo = theWorld->getMovingObject(i);
		CGraphicMovObj *gmo = m_GraphicWorld->getMovObj(i);

		//Crash smoke
		if(m_Settings.m_CrashSmoke)
		{
			CSmoke &smoke = gmo->m_CrashSmoke;

			if(mo->getType() != CMessageBuffer::car) continue;

			CCar *theCar = (CCar *)mo;
			bool crashed = theCar->m_RuleStatus.state == CCarRuleStatus::eCrashed;

			//First set members
			float damage = theCar->m_RuleStatus.m_Damage;
			smoke.m_Enabled = crashed || damage > SMOKE_DAMAGE;
			smoke.m_Density = crashed ? 1.0 : 0.5 * (damage - SMOKE_DAMAGE) / (1.0 - SMOKE_DAMAGE);
			smoke.m_SourcePosition = mo->m_Bodies[0].m_Position;

			//Then update the particles
			smoke.update(theWorld->m_Lastdt, true);
		}
	}
}

void CGameRenderer::getViewport(unsigned int n, unsigned int &x, unsigned int &y, unsigned int &w, unsigned int &h) const
{
	unsigned int sw = theWinSystem->getWidth();
	unsigned int sh = theWinSystem->getHeight();

	//default for 1 camera:
	x = y = 0;
	w = sw;
	h = sh;

	if(m_NumCameras == 2)
	{
		if(n == 0) y = sh / 2;
		h = sh / 2;
	}
	if(m_NumCameras > 2)
	{
		if(n == 0 || n == 1) y = sh / 2;
		if(n == 1 || n == 3) x = sw / 2;

		w = sw / 2;
		h = sh / 2;
	}
}

CDashboard *CGameRenderer::getDashboard(const CGameCamera &camera)
{
	CDashboard *ret = m_GraphicWorld->getMovObjDashboard(camera.getTrackedObject());
	ret->setOnlyGauges(camera.showsOnlyGauges());
	return ret;
}

bool CGameRenderer::hasCockpit(unsigned int n)
{
	const int object = m_Cameras[n]->getTrackedObject();
	if(object < 0 || object >= int(theWorld->getNumObjects(CDataObject::eMovingObject))) return false;
	unsigned int x, y, w, h;
	getViewport(n, x, y, w, h);
	return m_GraphicWorld->getMovObjDashboard(object)->hasFullView(w, h);
}

void CGameRenderer::selectCamera(unsigned int n, bool threed)
{
	unsigned int x, y, w, h;
	getViewport(n, x, y, w, h);

	//Set up openGL viewport + frustum stuff to window size

	float ratio = (float)w / (float)h;
	GLfloat near = m_Overview ? 10.0 : 1.0; //far away, the depth buffer is less precise
	GLfloat far = TILESIZE * m_Settings.m_VisibleTiles;
	m_FieldOfView = ((const CGameCamera *)m_Cameras[n])->getFieldOfView();
	float hor_mul = near * m_FieldOfView;
	GLfloat xs = ratio * hor_mul;
	GLfloat ys = 1.0 * hor_mul;

	glViewport(x, y, w, h);
	m_ViewportW = w;
	m_ViewportH = h;

	glMatrixMode(GL_PROJECTION);
	glLoadIdentity();

	if(threed)
	{
		glFrustum(-xs, xs, -ys * (1.0 + m_CoveredPart), ys * (1.0 - m_CoveredPart), near, far);
	}
	else
	{
		glOrtho(0, w, 0, h, -1, 1);
	}

	glMatrixMode(GL_MODELVIEW);
	glLoadIdentity();

	setCamera(m_Cameras[n]);
}

//Reflections are drawn with a simple camera, that doesn't follow an object
const CGameCamera *CGameRenderer::getGameCamera() const
{
	return m_UpdateBodyReflection >= 0 || m_MirrorObject >= 0 ? nullptr : (const CGameCamera *)m_Camera;
}

/*
The mirrors of a dashboard. What is behind the car is first drawn on the screen, and copied from there to a
texture. Later the glass is drawn, and then the dashboard, which has holes there.
*/
void CGameRenderer::updateMirrors()
{
	m_Mirrors.clear();
	if(!m_ShowDashboards || m_ShowReplayTitle || m_Overview) return;
	const CGameCamera *gcam = getGameCamera();
	if(gcam->getCameraMode() != CGameCamera::In) return;
	const int object = gcam->getTrackedObject();
	if(object < 0 || object >= int(theWorld->getNumObjects(CDataObject::eMovingObject))) return;
	m_Mirrors = getDashboard(*gcam)->getMirrors(m_ViewportW, m_ViewportH);
	if(m_Mirrors.empty()) return;

	const CMovingObject *mo = theWorld->getMovingObject(object);
	const SGraphicSettings settings = m_Settings;
	const int maxTiles = 8;
	m_Settings.m_VisibleTiles = std::min(m_Settings.m_VisibleTiles, maxTiles);
	m_Settings.m_TrackDisplayList = false; //there is only one for every camera
	const CCamera *const camera = m_Camera;
	m_MirrorObject = object;

	GLint viewport[4];
	glGetIntegerv(GL_VIEWPORT, viewport);
	glPushAttrib(GL_VIEWPORT_BIT | GL_SCISSOR_BIT | GL_POLYGON_BIT);
	glFrontFace(GL_CW); //because left and right are swapped
	glEnable(GL_SCISSOR_TEST);
	glMatrixMode(GL_PROJECTION);
	glPushMatrix();
	for(unsigned int i = 0; i < m_Mirrors.size(); i++)
	{
		const CDashboard::SMirror &m = m_Mirrors[i];

		//Outside mirrors are next to the car, and also show a bit of what is beside it
		CMatrix orientation;
		orientation.rotY(M_PI - 0.10 * m.side);
		orientation *= mo->m_OrientationMatrix;
		CCamera back;
		back.setPosition(camera->getPosition() + mo->m_OrientationMatrix * CVector(0.8 * m.side, 0.0, 0.0));
		back.setOrientation(orientation);
		setCamera(&back);

		glViewport(viewport[0] + m.x, viewport[1] + m.y, m.w, m.h);
		glScissor(viewport[0] + m.x, viewport[1] + m.y, m.w, m.h);
		glMatrixMode(GL_PROJECTION);
		glLoadIdentity();
		const float near = 1.0, xs = near * (m.side == 0 ? 0.42 : 0.32), ys = xs * m.h / m.w;
		glFrustum(xs, -xs, -ys, ys, near, TILESIZE * m_Settings.m_VisibleTiles);
		glMatrixMode(GL_MODELVIEW);
		glLoadIdentity();

		const bool retro = m_RetroMirror != nullptr && m_RetroMirror->begin(getRetroPixelSize(theWinSystem->getHeight()));
		if(!retro) clearScreen();
		renderScene();
		if(retro) m_RetroMirror->end();

		if(i >= m_MirrorTextures.size())
		{
			m_MirrorTextures.push_back(0);
			glGenTextures(1, &m_MirrorTextures[i]);
		}
		glBindTexture(GL_TEXTURE_2D, m_MirrorTextures[i]);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST); //the size is the same
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
		glCopyTexImage2D(GL_TEXTURE_2D, 0, GL_RGB8, viewport[0] + m.x, viewport[1] + m.y, m.w, m.h, 0);
		clearScreen(); //only this part
	}
	glMatrixMode(GL_PROJECTION);
	glPopMatrix();
	glMatrixMode(GL_MODELVIEW);
	glPopAttrib();

	m_MirrorObject = -1;
	m_Settings = settings;
	setCamera(camera);
}

void CGameRenderer::viewWindscreen(unsigned int n)
{
	if(((CGameCamera *)m_Camera)->getCameraMode() != CGameCamera::In) return;

	glPushAttrib(GL_ENABLE_BIT | GL_CURRENT_BIT);
	glDisable(GL_DEPTH_TEST);
	glDisable(GL_LIGHTING);
	glDisable(GL_FOG);
	glDisable(GL_ALPHA_TEST);
	glEnable(GL_TEXTURE_2D);
	glLoadIdentity();
	getDashboard(*m_Cameras[m_CurrentCamera])->drawWindscreen(m_ViewportW, m_ViewportH, m_Effects.getWaterFill(n));
	glPopAttrib();
}

void CGameRenderer::viewMirrors()
{
	if(m_Mirrors.empty()) return;

	glPushAttrib(GL_ENABLE_BIT | GL_CURRENT_BIT);
	glDisable(GL_DEPTH_TEST);
	glDisable(GL_LIGHTING);
	glDisable(GL_FOG);
	glLoadIdentity();
	uiBegin();
	for(const CDashboard::SMirror &m : m_Mirrors)
	{
		if(m.frame <= 0) continue;
		const SUIColor color(0.13, 0.14, 0.16);
		if(m_Settings.m_Retro) //the same steps as the glass
			for(const CDashboard::SMirror::SRow &r : m.rows)
				uiPolygon({r.x0 - m.frame, r.y0 - m.frame, r.x1 + m.frame, r.y0 - m.frame, r.x1 + m.frame, r.y1 + m.frame, r.x0 - m.frame, r.y1 + m.frame}, color);
		else
			uiRoundRect(m.x - m.frame, m.y - m.frame, m.w + 2 * m.frame, m.h + 2 * m.frame, 0.3 * m.h + m.frame, color);
	}
	uiEnd();
	glPopAttrib();

	glPushAttrib(GL_ENABLE_BIT | GL_CURRENT_BIT);
	glDisable(GL_DEPTH_TEST);
	glDisable(GL_LIGHTING);
	glDisable(GL_FOG);
	glDisable(GL_CULL_FACE);
	glDisable(GL_BLEND);
	glDisable(GL_ALPHA_TEST);
	glEnable(GL_TEXTURE_2D);
	glColor3f(1, 1, 1);
	glLoadIdentity();
	for(unsigned int i = 0; i < m_Mirrors.size(); i++)
	{
		const CDashboard::SMirror &m = m_Mirrors[i];
		glBindTexture(GL_TEXTURE_2D, m_MirrorTextures[i]);
		glBegin(GL_QUADS);
		for(const CDashboard::SMirror::SRow &r : m.rows)
		{
			const float s0 = (r.x0 - m.x) / m.w, s1 = (r.x1 - m.x) / m.w, t0 = (r.y0 - m.y) / m.h, t1 = (r.y1 - m.y) / m.h;
			glTexCoord2f(s0, t0);
			glVertex2f(r.x0, r.y0);
			glTexCoord2f(s1, t0);
			glVertex2f(r.x1, r.y0);
			glTexCoord2f(s1, t1);
			glVertex2f(r.x1, r.y1);
			glTexCoord2f(s0, t1);
			glVertex2f(r.x0, r.y1);
		}
		glEnd();
	}
	glPopAttrib();
}

void CGameRenderer::renderScene()
{
	//fprintf(stderr, "renderBackground start: %.3f\n", _DebugTimer.getTime());

	const CMatrix &cammat = m_Camera->getOrientation();
	//glLoadIdentity();
	glLoadMatrixf(cammat.transpose().gl_mtr());

	const bool wholeTrack = m_Overview && m_UpdateBodyReflection < 0;
	if(wholeTrack)
	{
		drawSkyColors(theWorld->getTrack()->m_Environment); //like in the track editor
	}
	else if(m_Settings.m_UseBackground)
	{
		viewBackground();
		if(m_Settings.m_ZBuffer)
			glClear(GL_DEPTH_BUFFER_BIT);
	}

	//fprintf(stderr, "renderTrack start: %.3f\n", _DebugTimer.getTime());

	//Lighting:
	CVector lightDir = m_Overview ? CVector(-0.5, -1.0, -0.35).normal() : theWorld->getTrack()->m_Environment.m_LightDirection;
	GLfloat light_direction[] = {-lightDir.x, -lightDir.y, -lightDir.z, 0.0};
	glLightfv(GL_LIGHT0, GL_POSITION, light_direction);
	if(m_Settings.m_Retro && !m_Overview) viewRetroGround();

	const CVector &camera = m_Camera->getPosition();

	glTranslatef(-camera.x, -camera.y, -camera.z);

	//Camera position in tile units
	camx = (int)(0.5 + (camera.x) / TILESIZE);
	camy = (int)(0.5 + (camera.y) / VERTSIZE);
	camz = (int)(0.5 + (camera.z) / TILESIZE);

	//Camera clipping plane
	m_CamPlaneNor = cammat * CVector(0.0, 0.0, -1.0);
	m_CamPlaneDist = camera.dotProduct(m_CamPlaneNor);

	glEnableClientState(GL_VERTEX_ARRAY);
	glEnableClientState(GL_NORMAL_ARRAY);
	glEnableClientState(GL_TEXTURE_COORD_ARRAY);

	updateLamps();
	if(m_Shader != nullptr) m_Shader->begin(*m_Camera);

	//Draw the track
	const float range = TILESIZE * m_Settings.m_VisibleTiles;
	const bool menuRoad = isMenuRoadVisible();
	if(menuRoad)
	{
		m_MenuRoad.draw(*m_GraphicWorld, m_Settings, m_GraphicWorld->m_EnvMap, camera, range, 0);
	}
	else if(m_Settings.m_TrackDisplayList)
	{
		viewTrack_displaylist();
	}
	else
	{
		viewTrack_normal();
	}

	if(m_UpdateBodyReflection < 0)
	{
		if(!menuRoad) m_Signs.draw(camera, range);
		if(!menuRoad && !m_Overview) m_Fence.draw(camera, range);
		if(!m_Overview) m_Holiday.drawPlaces(camera, menuRoad ? MENU_PLACES : range);
	}

	if(!m_Settings.m_ReflectionDrawMovingObjects && m_UpdateBodyReflection >= 0)
	{
		if(m_Shader != nullptr) m_Shader->end();
		return; //don't draw moving objects
	}

	if(m_UpdateBodyReflection < 0 && m_MirrorObject < 0 && !m_Overview && !m_Settings.m_Retro && m_Signposts[m_CurrentCamera].getStrength() > 0.0) //1990: only the arrow
	{
		if(m_Shader != nullptr) m_Shader->end();
		viewSignpostMarks(m_Signposts[m_CurrentCamera]);
		if(m_Shader != nullptr) m_Shader->begin(*m_Camera);
	}

	if(m_ShowEffects && m_UpdateBodyReflection < 0)
	{
		if(m_Shader != nullptr) m_Shader->end();
		m_Effects.drawSkidMarks(m_Camera->getPosition(), TILESIZE * m_Settings.m_VisibleTiles);
		if(m_Shader != nullptr) m_Shader->begin(*m_Camera);
	}

	//Draw the moving objects
	//float tobj = _DebugTimer.getTime();
	const CGameCamera *gcam = getGameCamera();
	int num_objs = theWorld->getNumObjects(CDataObject::eMovingObject);
	for(int i = 0; i < num_objs; i++)
	{
		if(i == m_UpdateBodyReflection)
			continue; //don't draw the object in its own reflection
		if(i == m_MirrorObject)
			continue; //this would only show the inside
		if(gcam != nullptr && i == gcam->getTrackedObject() && gcam->getCameraMode() == CGameCamera::In)
			continue; //don't draw the object in "In object" camera view
		if(!theWorld->getMovingObject(i)->m_Ghost) viewMovObj(i);
	}

	//Transparent, so after everything else
	if(m_UpdateBodyReflection < 0)
		for(int i = 0; i < num_objs; i++)
			if(theWorld->getMovingObject(i)->m_Ghost) viewGhost(i);

	if(m_Shader != nullptr) m_Shader->end();
	//fprintf(stderr, "Drawing moving objects: %.5f\n", _DebugTimer.getTime() - tobj);

	glDisableClientState(GL_TEXTURE_COORD_ARRAY);
	glDisableClientState(GL_NORMAL_ARRAY);
	glDisableClientState(GL_VERTEX_ARRAY);

	if(m_ShowEffects)
	{
		m_Effects.drawSparks();
		m_Effects.drawDrops();
	}
	viewRearLights();
	if(theWorld->getTrack()->m_Environment.m_Night) viewLamps();
	if(theWorld->m_Conditions.rain > 0.0) viewRain();
	if(m_UpdateBodyReflection < 0 && !m_Overview)
	{
		m_Holiday.drawBats(m_Camera->getPosition(), TILESIZE * m_Settings.m_VisibleTiles);
		if(!m_InMenu && m_MirrorObject < 0) m_Holiday.updateGoldenEgg();
	}
	if(m_UpdateBodyReflection < 0 && m_MirrorObject < 0 && !m_Overview && getHoliday() == eNewYear)
	{
		//In the menu, and for everybody who has finished
		const int tracked = getGameCamera()->getTrackedObject();
		const CMovingObject *mo = tracked >= 0 && tracked < num_objs ? theWorld->getMovingObject(tracked) : nullptr;
		if(m_InMenu || (mo != nullptr && mo->getType() == CMessageBuffer::car && ((const CCar *)mo)->m_RuleStatus.state == CCarRuleStatus::eFinished))
			m_Holiday.updateFireworks(camera, m_CamPlaneNor, !m_InMenu);
		m_Holiday.drawFireworks();
	}
}

bool CGameRenderer::hasLight(const CMovingObject *mo)
{
	return theWorld->getTrack()->m_Environment.m_Night && !mo->m_Ghost && mo->getType() == CMessageBuffer::car &&
		((const CCar *)mo)->m_RuleStatus.state != CCarRuleStatus::eCrashed;
}

//Where the headlights are; side: 1.0 = right, -1.0 = left
static CSceneShader::SLamp getLamp(const CCar *car, float side)
{
	CSceneShader::SLamp lamp;
	const CMatrix &orientation = car->m_Bodies[0].m_OrientationMatrix;
	CVector pos = car->m_LampPos;
	pos.x *= side;
	lamp.position = car->m_Bodies[0].m_Position + orientation * pos;
	lamp.direction = orientation * CVector(0.12 * side, -0.045, -1.0).normal(); //a bit outwards and down
	return lamp;
}

//The headlights of the closest cars light up the surroundings
void CGameRenderer::updateLamps()
{
	if(m_Shader == nullptr) return;
	m_Shader->setWetness(theWorld->m_Conditions.rain);

	std::vector<std::pair<float, const CCar *>> cars;
	for(unsigned int i = 0; i < theWorld->getNumObjects(CDataObject::eMovingObject); i++)
	{
		const CMovingObject *mo = theWorld->getMovingObject(i);
		if(hasLight(mo)) cars.push_back({(mo->m_Position - m_Camera->getPosition()).abs2(), (const CCar *)mo});
	}
	std::sort(cars.begin(), cars.end());

	std::vector<CSceneShader::SLamp> lamps;
	for(const auto &c : cars)
		for(float side : {1.0, -1.0}) lamps.push_back(getLamp(c.second, side));
	m_Shader->setLamps(lamps);
}

//The lamps themselves, for who looks at the front of a car
void CGameRenderer::viewLamps()
{
	const int steps = 16;
	const CMatrix &camera = m_Camera->getOrientation();
	CVector right = camera * CVector(1, 0, 0), up = camera * CVector(0, 1, 0);

	glPushAttrib(GL_ENABLE_BIT | GL_CURRENT_BIT | GL_DEPTH_BUFFER_BIT | GL_COLOR_BUFFER_BIT);
	glDisable(GL_LIGHTING);
	glDisable(GL_FOG);
	glDisable(GL_CULL_FACE);
	glEnable(GL_BLEND);
	glBlendFunc(GL_SRC_ALPHA, GL_ONE);
	glDepthMask(GL_FALSE);
	glBindTexture(GL_TEXTURE_2D, 0); //no texture

	for(unsigned int i = 0; i < theWorld->getNumObjects(CDataObject::eMovingObject); i++)
	{
		const CMovingObject *mo = theWorld->getMovingObject(i);
		if(!hasLight(mo)) continue;
		for(float side : {1.0, -1.0})
		{
			CSceneShader::SLamp lamp = getLamp((const CCar *)mo, side);
			CVector toCamera = m_Camera->getPosition() - lamp.position;
			float distance = toCamera.abs();
			if(distance < 0.5 || distance > 600.0) continue;
			toCamera /= distance;
			float facing = toCamera.dotProduct(lamp.direction);
			if(facing < 0.05) continue;

			//A bright spot with a halo, that doesn't get smaller as fast as the car
			CVector center = lamp.position + 0.12 * toCamera;
			float strength = facing * facing * facing;
			const float sizes[] = {0.11, 0.22f + 0.45f * strength + 0.010f * distance * strength};
			const float alphas[] = {0.35f + 0.65f * strength, 0.22f + 0.45f * strength};
			for(int part = 0; part < 2; part++)
			{
				glBegin(GL_TRIANGLE_FAN);
				glColor4f(1.0, 0.96, 0.84, alphas[part]);
				glVertex3f(center.x, center.y, center.z);
				glColor4f(1.0, 0.90, 0.70, part == 0 ? 0.6 * alphas[part] : 0.0);
				for(int k = 0; k <= steps; k++)
				{
					float a = 2.0 * M_PI * k / steps;
					CVector p = center + sizes[part] * (cosf(a) * right + sinf(a) * up);
					glVertex3f(p.x, p.y, p.z);
				}
				glEnd();
			}
		}
	}
	glPopAttrib();
}

void CGameRenderer::viewRearLights()
{
	for(unsigned int i = 0; i < theWorld->getNumObjects(CDataObject::eMovingObject); i++)
	{
		const CMovingObject *mo = theWorld->getMovingObject(i);
		if(mo->getType() == CMessageBuffer::car)
			m_RearLights.drawGlow((const CCar *)mo, theWorld->getTrack()->m_Environment.m_Night, *m_Camera);
	}
}

void CGameRenderer::viewRain()
{
	const int numDrops = 2200, numFlakes = 5000;
	const float size = 24.0, height = 14.0; //of the box around the camera
	const float cell = 1.5; //m, for the roofs
	static std::vector<float> random;
	if(random.empty())
		for(int i = 0; i < 3 * numFlakes; i++) random.push_back(float(rand() / (1.0 + RAND_MAX)));

	//The streaks point in the direction in which the drops move for the viewer
	const bool snow = theWorld->getTrack()->m_Environment.m_Winter;
	const CVector fall = snow ? CVector(0.8, -1.9, 0.5) : CVector(1.0, -11.0, 0.5);
	const CVector &camera = m_Camera->getPosition();
	const CGameCamera *gcam = getGameCamera();
	const CMovingObject *mo = theWorld->getMovingObject(gcam != nullptr ? gcam->getTrackedObject() : (m_MirrorObject >= 0 ? m_MirrorObject : m_UpdateBodyReflection));
	CVector streak = (snow ? 0.007 : 0.022) * (fall - mo->m_Velocity);
	float t = theWorld->m_LastTime;

	glPushAttrib(GL_ENABLE_BIT | GL_CURRENT_BIT | GL_DEPTH_BUFFER_BIT | GL_COLOR_BUFFER_BIT | GL_POINT_BIT | GL_LINE_BIT);
	glDisable(GL_LIGHTING);
	glDisable(GL_FOG);
	glEnable(GL_BLEND);
	glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
	glDepthMask(GL_FALSE);
	glBindTexture(GL_TEXTURE_2D, 0); //no texture

	float light = (theWorld->getTrack()->m_Environment.m_Night ? 0.35 : 0.85) + (snow ? 0.1 : 0.0);
	GLint viewport[4];
	glGetIntegerv(GL_VIEWPORT, viewport);
	if(snow)
	{
		glEnable(GL_POINT_SMOOTH);
		glEnable(GL_LINE_SMOOTH);
	}
	//A flake looks round, until the car is so fast that it becomes a line
	const bool points = snow && streak.abs() < 0.05;

	//The size of points and lines is the same for all of them that are drawn together, but near flakes are larger
	static const float distances[] = {0.0, 3.5, 6.0, 10.0, 100.0};
	for(int group = 0; group < (snow ? 4 : 1); group++)
	{
		if(snow)
		{
			float flake = 0.026 * viewport[3] / (distances[group] + 1.5);
			if(flake < 2.0) flake = 2.0;
			if(flake > 0.009 * viewport[3]) flake = 0.009 * viewport[3] + 1.0;
			glPointSize(flake);
			glLineWidth(0.6 * flake < 1.0 ? 1.0 : 0.6 * flake);
		}
		glBegin(points ? GL_POINTS : GL_LINES);
		for(int i = 0; i < (snow ? numFlakes : numDrops); i++)
		{
			CVector p(size * random[3 * i], height * random[3 * i + 1], size * random[3 * i + 2]);
			p += t * fall - camera;
			p.x -= size * (floorf(p.x / size) + 0.5);
			p.y -= height * (floorf(p.y / height) + 0.5);
			p.z -= size * (floorf(p.z / size) + 0.5);
			if(snow)
			{
				float distance = p.abs();
				if(distance < distances[group] || distance >= distances[group + 1]) continue;
			}
			p += camera;

			//Not in a tunnel or below a bridge
			int x = int(floorf(p.x / cell)), z = int(floorf(p.z / cell)), key = 16384 * (x + 1024) + (z + 1024);
			auto roof = m_RoofHeight.find(key);
			if(roof == m_RoofHeight.end())
				roof = m_RoofHeight.emplace(key, theWorld->m_Detector.getRoofHeight(cell * (x + 0.5), cell * (z + 0.5))).first;
			if(p.y < roof->second - 0.8) continue;

			glColor4f(light, light, 1.05 * light, snow ? 0.80 : 0.05);
			glVertex3f(p.x, p.y, p.z);
			if(points) continue;
			glColor4f(light, light, 1.05 * light, snow ? 0.80 : 0.50);
			glVertex3f(p.x + streak.x, p.y + streak.y, p.z + streak.z);
		}
		glEnd();
	}
	glPopAttrib();
}

void CGameRenderer::viewBackground()
{
	//if(m_FogMode != -1)
	//	glDisable(GL_FOG);
	if(m_Settings.m_ZBuffer)
		glDisable(GL_DEPTH_TEST);

	m_GraphicWorld->m_Background->draw();

	//if(m_FogMode != -1)
	//	glEnable(GL_FOG);
	if(m_Settings.m_ZBuffer)
		glEnable(GL_DEPTH_TEST);
}

void CGameRenderer::viewTrack_displaylist()
{
	static std::vector<int> x;
	static std::vector<int> y;
	static std::vector<int> z;
	static std::vector<unsigned int> dispList;

	while(m_CurrentCamera >= x.size())
	{
		//generate new camera info
		x.push_back(-1);
		y.push_back(-1);
		z.push_back(-1);
		dispList.push_back(glGenLists(1));
	}

	unsigned int cam = m_CurrentCamera;
	//fprintf(stderr, "Camera %d\n", cam);

	if(camx != x[cam] || camy != y[cam] || camz != z[cam]) //the display list should be updated
	{
		x[cam] = camx;
		y[cam] = camy;
		z[cam] = camz;
		//float tstart = _DebugTimer.getTime();
		glNewList(dispList[cam], GL_COMPILE);
		viewTrack_normal();
		glEndList();
		//fprintf(stderr, "Updating dispList: %.5f\n", _DebugTimer.getTime() - tstart);
	}

	//float tstart = _DebugTimer.getTime();
	glCallList(dispList[cam]);
	//fprintf(stderr, "Calling dispList: %.5f\n", _DebugTimer.getTime() - tstart);

	//TODO: find some way to delete unused lists
}

//The most common tile on the ground, or 0. It is seen from far away or very large, and trees and roads
//would be very large too, so it should be flat, with only one material.
int CGameRenderer::findGroundTile(bool &plain) const
{
	auto isPlain = [](const CTileModel &tile)
	{
		if(tile.m_Faces.empty() || tile.m_OBB_max.y - tile.m_OBB_min.y > 0.1) return false;
		return std::all_of(tile.m_Faces.begin(), tile.m_Faces.end(), [&](const CCollisionFace &face)
			{ return face.material == tile.m_Faces.front().material; });
	};
	const CTrack *track = theWorld->getTrack();
	std::map<int, int> number;
	for(int i = 0; i < track->m_L * track->m_W; i++)
		if(track->m_Track[i * track->m_H].m_Model > 0) number[track->m_Track[i * track->m_H].m_Model]++;
	int model = 0;
	plain = false;
	for(const auto &n : number)
	{
		const bool p = isPlain(*theWorld->getTileModel(n.first));
		if(model != 0 && (p != plain ? plain : n.second <= number[model])) continue;
		model = n.first;
		plain = p;
	}
	return model;
}

//The land below the horizon looks like the ground of the track
void CGameRenderer::setGroundColor(const CVector &ambient, const CVector &light)
{
	bool plain;
	const int model = findGroundTile(plain);
	if(!plain) return; //then it has the color of the picture

	const CMaterial *material = theWorld->getTileModel(model)->m_Faces.front().material;
	for(unsigned int i = 0; i < theWorld->getNumObjects(CDataObject::eMaterial); i++)
		if(theWorld->getMaterial(i) == material)
		{
			const CVector c = ((const CTexture *)m_GraphicWorld->getObject(CDataObject::eMaterial, i))->getColor();
			const float height = std::max(0.0f, -theWorld->getTrack()->m_Environment.m_LightDirection.normal().y);
			const CVector l = 1.1 * (ambient + CVector(0.2, 0.2, 0.2)) + height * light; //like in the shader; 0.2 is the default of OpenGL
			m_GraphicWorld->m_Background->setGroundColor(CVector(c.x * l.x, c.y * l.y, c.z * l.z));
			return;
		}
}

void CGameRenderer::viewSurroundings()
{
	const CTrack *track = theWorld->getTrack();
	bool plain;
	const bool menu = isMenuRoadVisible();
	const int model = menu ? m_MenuRoad.getGroundModel() : findGroundTile(plain);
	if(model == 0) return;

	const float scale = 200.0;
	glPushMatrix();
	glTranslatef(0.5 * TILESIZE * track->m_L, (menu ? m_MenuRoad.getHeight() : 0.0) - 1.0, 0.5 * TILESIZE * track->m_W);
	glScalef(scale, 1.0, scale);
	m_GraphicWorld->getTile(model)->draw(&m_Settings, nullptr, 4, theWorld->m_LastTime);
	glPopMatrix();
}

//Without fog, there would be a gap between the last tiles and the horizon
void CGameRenderer::viewRetroGround()
{
	const CVector &camera = m_Camera->getPosition();
	GLfloat projection[16];
	glGetFloatv(GL_PROJECTION_MATRIX, projection);

	glMatrixMode(GL_PROJECTION);
	glPushMatrix();
	//The same view, but up to infinity
	projection[10] = -1.0;
	projection[14] = -2.0;
	glLoadMatrixf(projection);
	glMatrixMode(GL_MODELVIEW);
	glPushMatrix();
	glTranslatef(-camera.x, -camera.y, -camera.z);

	glEnableClientState(GL_VERTEX_ARRAY);
	glEnableClientState(GL_NORMAL_ARRAY);
	glEnableClientState(GL_TEXTURE_COORD_ARRAY);
	if(m_Shader != nullptr) m_Shader->begin(*m_Camera);
	viewSurroundings();
	if(m_Shader != nullptr) m_Shader->end();
	glDisableClientState(GL_TEXTURE_COORD_ARRAY);
	glDisableClientState(GL_NORMAL_ARRAY);
	glDisableClientState(GL_VERTEX_ARRAY);

	glMatrixMode(GL_PROJECTION);
	glPopMatrix();
	glMatrixMode(GL_MODELVIEW);
	glPopMatrix();
	glClear(GL_DEPTH_BUFFER_BIT);
}

void CGameRenderer::viewTrack_normal()
{
	glPushMatrix();

	//The drawing starts here
	int length = theWorld->getTrack()->m_L;
	int width = theWorld->getTrack()->m_W;

	//printf ("x,y,z = %d,%d,%d\n",camx,camy,camz);

	//Only draw what is close enough, for a higher speed
	int xmin = (camx - m_Settings.m_VisibleTiles < 0) ? 0 : camx - m_Settings.m_VisibleTiles;
	int xmax = (camx + m_Settings.m_VisibleTiles >= length) ? length : camx + m_Settings.m_VisibleTiles + 1;
	int zmin = (camz - m_Settings.m_VisibleTiles < 0) ? 0 : camz - m_Settings.m_VisibleTiles;
	int zmax = (camz + m_Settings.m_VisibleTiles >= width) ? width : camz + m_Settings.m_VisibleTiles + 1;

	//if(!m_ZBuffer)
	//always back to front (because of transparency)
	{
		if(camx >= 0) //left part
		{
			if(camz <= width) viewTrackPart(xmin, zmax - 1, camx, camz, 1, -1, camy); //back
			if(camz >= 0) viewTrackPart(xmin, zmin, camx, camz + 1, 1, 1, camy); //front and left strip
		}
		if(camx <= length) //right part
		{
			if(camz <= width) viewTrackPart(xmax - 1, zmax - 1, camx - 1, camz, -1, -1, camy); //back
			if(camz >= 0) viewTrackPart(xmax - 1, zmin, camx - 1, camz + 1, -1, 1, camy); //front and right strip
		}
	}
	/*
	else //zbuffer
	{
		//printf("Using z-buffering\n");
		viewTrackPart(xmin, zmin, xmax, zmax, 1, 1, camy);
	}
	*/

	glPopMatrix();
}

void CGameRenderer::viewTrackPart(
	int xmin, int ymin,
	int xmax, int ymax,
	int dx, int dy,
	int cur_zpos)
{
	int length = theWorld->getTrack()->m_L;
	int width = theWorld->getTrack()->m_W;

	glPushMatrix();
	glTranslatef(xmin * TILESIZE, 0, ymin * TILESIZE);

	if(xmin < 0) xmin = 0;
	if(ymin < 0) ymin = 0;
	if(xmin >= length) xmin = length - 1;
	if(ymin >= width) ymin = width - 1;
	if(xmax < -1) xmax = -1;
	if(ymax < -1) ymax = -1;
	if(xmax > length) xmax = length;
	if(ymax > width) ymax = width;

	for(int i = xmin; dx * i < dx * xmax; i += dx)
	{
		glPushMatrix();
		for(int j = ymin; dy * j < dy * ymax; j += dy)
		{
			viewPillar(i, j, cur_zpos);
			glTranslatef(0, 0, dy * TILESIZE);
		}
		glPopMatrix();
		glTranslatef(dx * TILESIZE, 0, 0);
	}

	glPopMatrix();
}

void CGameRenderer::viewPillar(int x, int y, int /*cur_zpos*/)
{
	int width = theWorld->getTrack()->m_W;
	int height = theWorld->getTrack()->m_H;

	CVector tilepos;


	glPushMatrix();

	int lod;
	int dx = std::abs(camx - x);
	int dy = std::abs(camz - y); //This (camz) is not a typo!!!

	int d = dx;
	if(dy > d) d = dy; //d is the largest of the 2

	if(d > 7)
		lod = 4;
	else if(d > 3)
		lod = 3;
	else if(d > 1)
		lod = 2;
	else
		lod = 1;

	if(m_Overview) lod = 3;

	float dist = TILESIZE * std::sqrt((double)(dx * dx + dy * dy));
	CReflection *refl = nullptr;
	if(dist < m_Settings.m_ReflectionDist)
		refl = m_GraphicWorld->m_EnvMap;

	//The edges of some models are up to 12 mm away from the edge of the tile, and the ground was visible there for moments
	const float overlap = 1.0005; //15 mm at every side
	glScalef(overlap, 1.0, overlap);

	int pillarIndex = height * y + height * width * x;
	int ynu = 0;
	int rnu = 0;

	for(int i = 0; i < height; i++) //bottom to top
	{
		STile temp = theWorld->getTrack()->m_Track[pillarIndex + i]; //which tile?

		if(temp.m_Model == 0) break; //0 = empty tile

		//right height
		int ystrax = temp.m_Z;

		tilepos = CVector(x * TILESIZE, ystrax * VERTSIZE, y * TILESIZE);
		if(tilepos.dotProduct(m_CamPlaneNor) < m_CamPlaneDist - TILESIZE)
			continue; //behind clipping plane

		if(ystrax >= camy)
		{
			for(int j = height - 1; j >= i; j--) //top to bottom
			{
				temp = theWorld->getTrack()->m_Track[pillarIndex + j]; //which tile?

				if(temp.m_Model > 0) //0 = empty tile
				{
					//right height
					ystrax = temp.m_Z;

					tilepos = CVector(x * TILESIZE, ystrax * VERTSIZE, y * TILESIZE);
					if(tilepos.dotProduct(m_CamPlaneNor) < m_CamPlaneDist - TILESIZE)
						continue; //behind clipping plane

					glTranslatef(0, VERTSIZE * (ystrax - ynu), 0);
					ynu = ystrax;

					//right orientation
					int rstrax = temp.m_R;
					if(rstrax != rnu)
					{
						glRotatef(90 * (rstrax - rnu), 0, 1, 0);
						rnu = rstrax;
					}

					//draw the model
					m_GraphicWorld->getTile(temp.m_Model)->draw(&m_Settings, refl, lod, theWorld->m_LastTime);
				}
			}
			break;
		}

		glTranslatef(0, VERTSIZE * (ystrax - ynu), 0);
		ynu = ystrax;

		//right orientation
		int rstrax = temp.m_R;
		if(rstrax != rnu)
		{
			glRotatef(90 * (rstrax - rnu), 0, 1, 0);
			rnu = rstrax;
		}

		//draw
		m_GraphicWorld->getTile(temp.m_Model)->draw(&m_Settings, refl, lod, theWorld->m_LastTime);
	}

	glPopMatrix();
}

void CGameRenderer::viewGhost(unsigned int n)
{
	CMovingObject *mo = theWorld->getMovingObject(n);
	if((m_Camera->getPosition() - mo->m_Position).abs() > TILESIZE * m_Settings.m_VisibleTiles) return;

	//Don't get in the way of the player's own car
	const CGameCamera *gcam = getGameCamera();
	float dist = (theWorld->getMovingObject(gcam != nullptr ? gcam->getTrackedObject() : m_MirrorObject)->m_Position - mo->m_Position).abs();
	float alpha = 0.55 * (dist - 1.5) / 8.0;
	if(alpha < 0.03) return;
	if(alpha > 0.55) alpha = 0.55;
	CGLExtensions ext;
	if(ext.glBlendColor == nullptr) return;

	//The model must not change the blending
	SGraphicSettings settings = m_Settings;
	settings.m_Transparency = SGraphicSettings::off;

	glPushAttrib(GL_ENABLE_BIT | GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
	glEnable(GL_BLEND);
	ext.glBlendColor(1.0, 1.0, 1.0, alpha);
	glBlendFunc(GL_CONSTANT_ALPHA, GL_ONE_MINUS_CONSTANT_ALPHA);
	if(m_Shader != nullptr) m_Shader->setGhost(true);

	//First only the depth, so that only the outside is visible
	for(int pass = m_Settings.m_ZBuffer ? 0 : 1; pass < 2; pass++)
	{
		GLboolean color = pass == 1;
		glColorMask(color, color, color, color);
		glDepthFunc(GL_LEQUAL);

		for(unsigned int i = mo->m_Bodies.size(); i > 0; i--)
		{
			CBody &b = mo->m_Bodies[i - 1];
			glPushMatrix();
			glTranslatef(b.m_Position.x, b.m_Position.y, b.m_Position.z);
			glMultMatrixf(b.m_OrientationMatrix.gl_mtr());
			m_GraphicWorld->getMovObjBound(b.m_Body)->draw(&settings, nullptr, 1, theWorld->m_LastTime);
			glPopMatrix();
		}
	}

	if(m_Shader != nullptr) m_Shader->setGhost(false);
	glPopAttrib();
}

void CGameRenderer::viewMovObj(unsigned int n)
{
	CMovingObject *mo = theWorld->getMovingObject(n);
	CGraphicMovObj *gmo = m_GraphicWorld->getMovObj(n);

	//Determine lighting
	//TODO: cache the results of this for split screen
	bool inShadow = false;
	const bool shadowMaps = m_Shader != nullptr && m_Shader->hasShadows();
	if(!shadowMaps)
	{
		CVector lightdir = -(theWorld->getTrack()->m_Environment.m_LightDirection);

		//Check whether we are in the shadow of something
		CCollisionDetector &detector = theWorld->m_Detector;
		float colDist = detector.getLineCollision(mo->m_Position, lightdir);
		if(colDist > 0.0) inShadow = true;
	}

	if(inShadow) glDisable(GL_LIGHT0);

	for(unsigned int i = mo->m_Bodies.size(); i > 0; i--) //TODO: depth sorting?
	{
		CBody &b = mo->m_Bodies[i - 1];
		CVector r = b.m_Position;

		float dist = (m_Camera->getPosition() - r).abs();
		if(dist > TILESIZE * m_Settings.m_VisibleTiles) continue; //not visible

		int lod;
		if(dist > TILESIZE * 7)
			lod = 4;
		else if(dist > TILESIZE * 3)
			lod = 3;
		else if(dist > TILESIZE * 1)
			lod = 2;
		else
			lod = 1;

		lod += m_Settings.m_MovingObjectLOD;
		if(lod > 4) lod = 4;
		if(lod < 1) lod = 1;

		glPushMatrix();
		glTranslatef(r.x, r.y, r.z);
		glMultMatrixf(b.m_OrientationMatrix.gl_mtr());

		if(m_Shader != nullptr && m_ShowEffects && i == 1) m_Shader->setDents(m_Effects.getDents(n));

		//The model and the reflection
		if(dist < m_Settings.m_ReflectionDist)
		{
			CDynamicReflection &theRefl = gmo->m_Reflections[m_CurrentCamera];

			m_GraphicWorld->getMovObjBound(b.m_Body)->draw(
				&m_Settings, &theRefl, lod, theWorld->m_LastTime);
		}
		else
		{
			m_GraphicWorld->getMovObjBound(b.m_Body)->draw(
				&m_Settings, nullptr, lod, theWorld->m_LastTime);
		}

		if(i == 1) m_RearLights.drawLights((const CCar *)mo, theWorld->getTrack()->m_Environment.m_Night);
		if(m_Shader != nullptr && i == 1) m_Shader->setDents(std::vector<CSceneShader::SDent>());

		glPopMatrix();
	}

	if(inShadow) glEnable(GL_LIGHT0);


	//The shadow
	if(m_Shader == nullptr && !inShadow && m_Settings.m_ShadowSize > 4)
	{
		CVector r = mo->m_Bodies[0].m_Position;
		const CCollisionFace *plane = theWorld->m_Detector.getGroundFace(r);
		if(plane != nullptr)
		{
			CVector lightDir = theWorld->getTrack()->m_Environment.m_LightDirection.normal();
			float ldotn = lightDir.dotProduct(plane->nor);
			if(ldotn < -0.001) //plane is lighted
			{
				CVector difference = lightDir / ldotn;

				CDynamicShadow *shadow = gmo->m_Shadow;

				float ps = shadow->getPhysicalSize();
				CVector texcoords[] = {
					CVector(0, 0, 0),
					CVector(1, 0, 0),
					CVector(1, 1, 0),
					CVector(0, 1, 0)};
				CVector corners[4];
				for(unsigned int i = 0; i < 4; i++)
				{
					corners[i] = ps * (2 * texcoords[i] - CVector(1, 1, 0));
					corners[i] *= shadow->getLightOrientation();
					corners[i] += r;
					corners[i] -= difference * (corners[i].dotProduct(plane->nor) - plane->d - 0.01);
				}

				shadow->enable();

				glBegin(GL_QUADS);
				for(unsigned int i = 0; i < 4; i++)
				{
					glTexCoord2f(texcoords[i].x, texcoords[i].y);
					glVertex3f(corners[i].x, corners[i].y, corners[i].z);
				}
				glEnd();

				shadow->disable();
			}
		}
	}

	//Crash smoke
	if(m_Settings.m_CrashSmoke)
	{
		if(m_Shader != nullptr) m_Shader->end();
		gmo->m_CrashSmoke.draw(m_Camera->getOrientation());
		if(m_Shader != nullptr) m_Shader->begin(*m_Camera);
	}
}

//Above the cars nearby
void CGameRenderer::viewDriverNames()
{
	if(theMainConfig->getValue("graphics", "driver_names") == "false") return;

	if(m_Settings.m_ZBuffer) glDisable(GL_DEPTH_TEST);
	if(m_Settings.m_FogMode >= 0) glDisable(GL_FOG);
	glDisable(GL_LIGHTING);
	glLoadIdentity();
	uiBegin();
	CMatrix toCamera = m_Camera->getOrientation().transpose();
	float ratio = float(m_ViewportW) / m_ViewportH;
	int own = ((CGameCamera *)m_Camera)->getTrackedObject();
	for(int i = 0; i < int(theWorld->getNumObjects(CDataObject::eMovingObject)); i++)
	{
		const CMovingObject *mo = theWorld->getMovingObject(i);
		if(i == own || mo->m_Ghost || mo->getType() != CMessageBuffer::car) continue;
		const CString &name = ((const CCar *)mo)->m_DriverName;
		if(name == "") continue;

		CVector pos = toCamera * (mo->m_Position + CVector(0, 1.6, 0) - m_Camera->getPosition());
		float distance = -pos.z;
		if(distance < 4.0 || distance > 70.0) continue;
		float x = m_ViewportW * (0.5 + 0.5 * pos.x / (distance * ratio * m_FieldOfView));
		float y = m_ViewportH * (0.5 + 0.5 * m_CoveredPart + 0.5 * pos.y / (distance * m_FieldOfView));
		if(x < 0 || x > m_ViewportW || y < 0 || y > m_ViewportH) continue;

		float alpha = distance < 50.0 ? 0.85 : 0.85 * (70.0 - distance) / 20.0;
		float size = (distance < 25.0 ? 15.0 : 11.0) * uiUnit();
		uiText(x + 1, y - 1, size, name, SUIColor(0, 0, 0, 0.6 * alpha), eUICenter);
		uiText(x, y, size, name, SUIColor(1, 1, 1, alpha), eUICenter);
	}
	uiEnd();
	if(m_Settings.m_ZBuffer) glEnable(GL_DEPTH_TEST);
	if(m_Settings.m_FogMode >= 0) glEnable(GL_FOG);
	glEnable(GL_LIGHTING);
}

void CGameRenderer::viewReplayTitle()
{
	if(m_Settings.m_ZBuffer) glDisable(GL_DEPTH_TEST);
	if(m_Settings.m_FogMode >= 0) glDisable(GL_FOG);
	glDisable(GL_LIGHTING);
	glLoadIdentity();

	float w = m_ViewportW, h = m_ViewportH, u = uiUnit(), bar = 0.1 * h;
	uiBegin();
	uiRoundRect(0, 0, w, bar, 0, SUIColor(0, 0, 0));
	uiRoundRect(0, h - bar, w, bar, 0, SUIColor(0, 0, 0));
	if(m_RewoundTime >= 0.0)
	{
		const float y = h - 0.5 * bar, size = 9.0 * u;
		for(float x : {24.0f * u, 24.0f * u + 1.5f * size}) uiPolygon({x, y, x + 1.5f * size, y + size, x + 1.5f * size, y - size}, SUIColor(0.45, 0.75, 1.0));
		uiText(64.0 * u, y, 20.0 * u, _("Turn back time"), SUIColor(0.45, 0.75, 1.0));
		uiText(w - 24.0 * u, y, 20.0 * u, CString().format("-%.1f s", 20, m_RewoundTime), uiHighlightColor, eUIRight);
		uiTextFit(0.5 * w, 0.5 * bar, 13.0 * u, _("There are no best times or medals in this race any more."), uiDimTextColor, w - 48.0 * u, eUICenter);
	}
	else
	{
		uiText(24.0 * u, h - 0.5 * bar, 20.0 * u, _("Slow motion"), SUIColor(1.0, 0.45, 0.35));
		uiText(w - 24.0 * u, h - 0.5 * bar, 20.0 * u, m_ReplayTitle, uiHighlightColor, eUIRight);
		CString text = _("Enter or Esc: skip");
		if(m_ReplayHint != "") text += "     " + m_ReplayHint;
		uiTextFit(0.5 * w, 0.5 * bar, 13.0 * u, text, uiDimTextColor, w - 48.0 * u, eUICenter);
	}
	uiEnd();

	if(m_Settings.m_ZBuffer) glEnable(GL_DEPTH_TEST);
	if(m_Settings.m_FogMode >= 0) glEnable(GL_FOG);
	glEnable(GL_LIGHTING);
}

void CGameRenderer::viewPowerGear(unsigned int n)
{
	const CMovingObject *mo = theWorld->getMovingObject(n);
	if(mo->getType() != CMessageBuffer::car || !((const CCar *)mo)->m_PowerGear) return;

	if(m_Settings.m_ZBuffer) glDisable(GL_DEPTH_TEST);
	if(m_Settings.m_FogMode >= 0) glDisable(GL_FOG);
	glDisable(GL_LIGHTING);
	glLoadIdentity();

	uiBegin();
	float u = std::min(m_ViewportW / 800.0, m_ViewportH / 600.0), blink = 0.5 + 0.5 * sinf(12.0 * theWorld->m_LastTime);
	uiText(0.5 * m_ViewportW, 0.80 * m_ViewportH, 26.0 * u, _("POWER GEAR"),
		SUIColor(1.0, 0.45 + 0.45 * blink, 0.10), eUICenter);
	uiEnd();

	if(m_Settings.m_ZBuffer) glEnable(GL_DEPTH_TEST);
	if(m_Settings.m_FogMode >= 0) glEnable(GL_FOG);
	glEnable(GL_LIGHTING);
}

void CGameRenderer::updateSignpost(unsigned int n)
{
	const CMovingObject *mo = theWorld->getMovingObject(m_Cameras[n]->getTrackedObject());
	if(m_UseSignpost && m_ShowSignpost && m_ShowDashboards && !m_ShowReplayTitle && !m_Overview && !m_InMenu &&
		m_Cameras[n]->getTrackedObject() == int(m_Cameras[n]->m_PrimaryTarget) && mo->getType() == CMessageBuffer::car)
		m_Signposts[n].update(*(const CCar *)mo);
	else if(m_Signposts[n].getStrength() > 0.0)
		m_Signposts[n].reset();
}

//Arrows on the road; the light runs into the right direction
void CGameRenderer::viewSignpostMarks(const CSignpost &s)
{
	glPushAttrib(GL_ENABLE_BIT | GL_CURRENT_BIT | GL_DEPTH_BUFFER_BIT | GL_COLOR_BUFFER_BIT | GL_POLYGON_BIT);
	glDisable(GL_LIGHTING);
	glDisable(GL_CULL_FACE);
	glDisable(GL_FOG);
	glEnable(GL_BLEND);
	glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
	glDepthMask(GL_FALSE);
	glEnable(GL_POLYGON_OFFSET_FILL);
	glPolygonOffset(-3.0, -6.0);
	glBindTexture(GL_TEXTURE_2D, 0); //no texture

	const float width = 1.7, length = 3.4, thickness = 1.5; //m; long, because they are seen from a low position
	glBegin(GL_QUADS);
	for(unsigned int i = 0; i < s.getMarks().size(); i++)
	{
		const CSignpost::SMark &m = s.getMarks()[i];
		const CVector side = m.direction.crossProduct(m.normal), middle = m.position + 0.03 * m.normal;
		const float light = 0.5 + 0.5 * cosf(7.0 * theWorld->m_LastTime - 0.9 * i);
		glColor4f(1.0, 0.62 + 0.30 * light, 0.10 + 0.25 * light, s.getStrength() * (0.45 + 0.45 * light));
		for(float w : {-width, width})
			for(const CVector &p : {middle + 0.5 * length * m.direction, middle - 0.5 * length * m.direction + w * side,
					middle - (0.5 * length + thickness) * m.direction + w * side, middle + (0.5 * length - thickness) * m.direction})
				glVertex3f(p.x, p.y, p.z);
	}
	glEnd();
	glPopAttrib();
}

//White with a black edge, to the left, to the right or forwards, as in the original
static void drawRetroArrow(float x, float y, float size, float angle)
{
	const float ahead = 0.35; //radians; the driver only needs a direction for larger ones
	const bool forwards = std::fabs(angle) < ahead;
	const float side = angle < 0.0 ? -1.0 : 1.0;
	auto draw = [&](float edge, const SUIColor &color)
	{
		//Convex parts: along the arrow, across it
		const std::vector<std::vector<float>> parts = {
			{-0.5f - edge, -0.16f - edge, 0.1f, -0.16f - edge, 0.1f, 0.16f + edge, -0.5f - edge, 0.16f + edge},
			{0.1f - edge, -0.32f - 2.0f * edge, 0.5f + 1.5f * edge, 0.0f, 0.1f - edge, 0.32f + 2.0f * edge}};
		for(std::vector<float> p : parts)
		{
			for(unsigned int i = 0; i < p.size(); i += 2)
			{
				const float along = size * p[i], across = size * p[i + 1];
				p[i] = forwards ? x - across : x + side * along;
				p[i + 1] = forwards ? y + along : y + side * across;
			}
			uiPolygon(p, color);
		}
	};
	draw(0.05, SUIColor(0.0, 0.0, 0.0));
	draw(0.0, SUIColor(1.0, 1.0, 1.0));
}

//Like the needle of a compass that lies in front of the driver
void CGameRenderer::viewSignpostArrow(const CSignpost &s)
{
	if(s.getStrength() <= 0.0) return;
	const CVector way = s.getTarget() - m_Camera->getPosition();
	const CVector right = m_Camera->getOrientation() * CVector(1, 0, 0);
	CVector ahead = CVector(0, 1, 0).crossProduct(right);
	const float angle = atan2f(way.dotProduct(right), way.dotProduct(ahead));

	if(m_Settings.m_ZBuffer) glDisable(GL_DEPTH_TEST);
	if(m_Settings.m_FogMode >= 0) glDisable(GL_FOG);
	glDisable(GL_LIGHTING);
	glLoadIdentity();

	uiBegin();
	const float u = std::min(m_ViewportW / 800.0, m_ViewportH / 600.0), size = 36.0 * u;
	if(m_Settings.m_Retro) drawRetroArrow(0.5 * m_ViewportW, 0.62 * m_ViewportH, 60.0 * u, angle);
	else
	{
		const float x = 0.5 * m_ViewportW, y = 0.79 * m_ViewportH, c = cosf(angle), si = sinf(angle);
		auto draw = [&](float grow, float shift, const SUIColor &color)
		{
			//Convex parts of an arrow that points forwards
			const std::vector<std::vector<float>> parts = {
				{0.0f, 1.0f + 1.6f * grow, 0.72f + 1.5f * grow, 0.05f - grow, -0.72f - 1.5f * grow, 0.05f - grow},
				{0.28f + grow, 0.06f, 0.28f + grow, -0.85f - grow, -0.28f - grow, -0.85f - grow, -0.28f - grow, 0.06f}};
			for(std::vector<float> p : parts)
			{
				for(unsigned int i = 0; i < p.size(); i += 2)
				{
					const float px = c * p[i] + si * p[i + 1], py = c * p[i + 1] - si * p[i], scale = 1.0 - 0.22 * py;
					p[i] = x + size * scale * px;
					p[i + 1] = y + shift + 0.52 * size * scale * py;
				}
				uiPolygon(p, color);
			}
		};
		const float light = 0.5 + 0.5 * sinf(7.0 * theWorld->m_LastTime), alpha = s.getStrength();
		draw(0.10, -4.0 * u, SUIColor(0.0, 0.0, 0.0, 0.55 * alpha));
		draw(0.0, 0.0, SUIColor(1.0, 0.66 + 0.22 * light, 0.12 + 0.2 * light, alpha));
	}
	uiEnd();

	if(m_Settings.m_ZBuffer) glEnable(GL_DEPTH_TEST);
	if(m_Settings.m_FogMode >= 0) glEnable(GL_FOG);
	glEnable(GL_LIGHTING);
}

//The next corner, its speed and its distance, next to the clock
void CGameRenderer::viewCoDriver(unsigned int n)
{
	const CMovingObject *mo = theWorld->getMovingObject(m_Cameras[n]->getTrackedObject());
	if(mo->getType() != CMessageBuffer::car) return;
	const CCar *car = (const CCar *)mo;
	if(car->m_RuleStatus.state > CCarRuleStatus::eRacing) return;

	CCoDriver &driver = m_CoDrivers[n];
	driver.update(*car);
	if(driver.getCalls().empty()) return;

	if(m_Settings.m_ZBuffer) glDisable(GL_DEPTH_TEST);
	if(m_Settings.m_FogMode >= 0) glDisable(GL_FOG);
	glDisable(GL_LIGHTING);
	glLoadIdentity();

	uiBegin();
	float u = std::min(m_ViewportW / 800.0, m_ViewportH / 600.0);
	float right = 0.783 * m_ViewportW, top = m_ViewportH - 10.0 * u;
	if(m_Cameras[n]->getCameraMode() == CGameCamera::In)
		top = std::min(top, getDashboard(*m_Cameras[n])->getFreeTop(m_ViewportW, m_ViewportH, right - 148.0 * u, right));
	bool first = true;
	for(const CCoDriver::SCall &c : driver.getCalls())
	{
		//The other way at a junction is smaller, if there is something on both of them
		float s = first ? u : 0.72 * u, alpha = first ? 1.0 : 0.8;
		float h = 58.0 * s, w = 148.0 * s, x = right - w, y = top - h;

		SUIColor frame(0.75, 0.78, 0.82, 0.55 * alpha), panel(0.03, 0.05, 0.09, 0.62 * alpha), text(1.0, 1.0, 1.0, alpha);
		if(c.urgency == CCoDriver::eAttention) frame = text = SUIColor(1.0, 0.76, 0.20, alpha);
		if(c.urgency == CCoDriver::eUrgent)
		{
			float blink = 0.5 + 0.5 * sinf(16.0 * theWorld->m_LastTime);
			frame = SUIColor(1.0, 0.25, 0.18, alpha);
			panel = SUIColor(0.45 + 0.35 * blink, 0.03, 0.02, 0.80 * alpha);
		}
		uiRoundRect(x - 2.0 * s, y - 2.0 * s, w + 4.0 * s, h + 4.0 * s, 10.0 * s, frame);
		uiRoundRect(x, y, w, h, 8.0 * s, SUIColor(0.03, 0.04, 0.07, alpha));
		uiRoundRect(x, y, w, h, 8.0 * s, panel);

		m_Signs.drawIcon(c.type, x + 30.0 * s, y + 0.5 * h, 50.0 * s, alpha);
		float middle = x + 100.0 * s;
		if(c.speed > 0) m_Signs.drawSpeedIcon(c.speed, c.recommended, middle, y + 37.0 * s, 37.0 * s, alpha);

		CString label = CString(10 * int(0.1 * c.distance + 0.5)) + " m";
		if(c.urgency == CCoDriver::eUrgent) label = c.recommended ? _("Faster!") : _("Brake!");
		else if(c.distance < 5.0) label = _("Now");
		uiTextFit(middle, y + (c.speed > 0 ? 9.5 : 29.0) * s, 13.0 * s, label, text, 84.0 * s, eUICenter);

		top = y - 9.0 * u;
		first = false;
	}
	uiEnd();

	if(m_Settings.m_ZBuffer) glEnable(GL_DEPTH_TEST);
	if(m_Settings.m_FogMode >= 0) glEnable(GL_FOG);
	glEnable(GL_LIGHTING);
}

void CGameRenderer::showSong(const SSongInfo &song)
{
	m_Song.info = song;
	m_Song.seconds = 6.0;
}

void CGameRenderer::viewMessageLine(unsigned int n)
{
	const CMovingObject *mo = theWorld->getMovingObject(m_Cameras[n]->getTrackedObject());
	if(mo->getType() != CMessageBuffer::car) return;
	CMessageLine &line = m_MessageLines[n];
	line.update(*(const CCar *)mo, theWorld->m_Paused ? 0.0 : theWorld->m_Lastdt, n == 0 ? &m_Song : nullptr);

	if(m_Settings.m_ZBuffer) glDisable(GL_DEPTH_TEST);
	if(m_Settings.m_FogMode >= 0) glDisable(GL_FOG);
	glDisable(GL_LIGHTING);
	glLoadIdentity();

	const float u = CDashboard::getUnit(m_ViewportW, m_ViewportH), middle = 0.5 * m_ViewportW;
	float top = m_ViewportH - 76.0 * u; //below the clock and the damage
	if(m_Cameras[n]->getCameraMode() == CGameCamera::In)
		top = std::min(top, getDashboard(*m_Cameras[n])->getFreeTop(m_ViewportW, m_ViewportH, middle - 150.0 * u, middle + 150.0 * u));

	//Between the map and the signs of the co-driver, or below both signs; always the same place for the same text
	const float signs = m_ShowCoDriver ? 0.783 * m_ViewportW - 156.0 * std::min(m_ViewportW / 800.0, m_ViewportH / 600.0) : 0.78 * m_ViewportW;
	CWideCockpit::SDisplay display;
	if(m_Cameras[n]->getCameraMode() == CGameCamera::In && getDashboard(*m_Cameras[n])->getDisplay(m_ViewportW, m_ViewportH, display))
		line.drawDisplay(display, ((const CCar *)mo)->m_CarName);
	else line.draw(middle, top, m_ShowCoDriver ? top - 54.0 * u : top, 2.0 * (signs - middle), u);

	if(m_Settings.m_ZBuffer) glEnable(GL_DEPTH_TEST);
	if(m_Settings.m_FogMode >= 0) glEnable(GL_FOG);
	glEnable(GL_LIGHTING);
}

void CGameRenderer::viewDashboard(unsigned int n)
{
	if(m_Settings.m_ZBuffer) glDisable(GL_DEPTH_TEST);
	if(m_Settings.m_FogMode >= 0) glDisable(GL_FOG);
	glDisable(GL_LIGHTING);
	glHint(GL_PERSPECTIVE_CORRECTION_HINT, GL_FASTEST);

	if(((CGameCamera *)m_Camera)->getCameraMode() == CGameCamera::In)
	{
		getDashboard(*m_Cameras[m_CurrentCamera])->draw(m_ViewportW, m_ViewportH, CDashboard::eFull);
	}
	else
	{
		m_GraphicWorld->getMovObjDashboard(n)->draw(m_ViewportW, m_ViewportH, CDashboard::eGauges);
	}

	//Reflection debugging:
	/*
	glPushMatrix();
	glScalef(m_ViewportW, m_ViewportH, 1.0);
	glTranslatef(0.75, 0.75, 0.0);

	//glDisable(GL_BLEND);
	glColor4f(1,1,1,1);
	CDynamicReflection *theRefl = m_GraphicWorld->getMovObjReflection(0, 0);
	theRefl->enable(&m_Settings);
	theRefl->disable();

	glBegin(GL_QUADS);
	glTexCoord2f(0,0);
	glVertex2f(-0.2,-0.2);
	glTexCoord2f(1,0);
	glVertex2f( 0.2,-0.2);
	glTexCoord2f(1,1);
	glVertex2f( 0.2, 0.2);
	glTexCoord2f(0,1);
	glVertex2f(-0.2, 0.2);
	glEnd();

	//glEnable(GL_BLEND);
	glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA); //default blending function
	glPopMatrix();
	*/

	glLoadIdentity();
	viewLensFlare();

	glEnable(GL_LIGHTING);
	glHint(GL_PERSPECTIVE_CORRECTION_HINT, GL_NICEST);
	if(m_Settings.m_ZBuffer) glEnable(GL_DEPTH_TEST);
	if(m_Settings.m_FogMode >= 0) glEnable(GL_FOG);
}

void CGameRenderer::viewLensFlare()
{
	//No lens flare if no images are specified
	if(m_GraphicWorld->m_LensFlare.size() == 0) return;

	const CTrack::SEnv &env = theWorld->getTrack()->m_Environment;
	if(env.m_CloudCover > 0.3 || env.m_Night) return;

	CVector lightdir = -(theWorld->getTrack()->m_Environment.m_LightDirection);

	//Check whether we are in the shadow of something
	CCollisionDetector &detector = theWorld->m_Detector;
	float colDist = detector.getLineCollision(m_Camera->getPosition(), lightdir);
	if(colDist > 0.0) return; //collision: we are in a shadow

	CVector lightcol = theWorld->getTrack()->m_Environment.m_LightColor;
	const CMatrix &cammat = m_Camera->getOrientation();

	lightdir /= cammat;

	if(lightdir.z > -0.01) return; //behind camera
	lightdir.z = -lightdir.z;

	lightdir.x /= lightdir.z;
	lightdir.y /= lightdir.z;
	lightdir.z = 0.0;

	lightdir *= 0.5 / m_FieldOfView;
	lightdir.x *= float(m_ViewportH) / m_ViewportW;

	float distance = lightdir.abs();
	if(distance >= 2.0) return; //out of view
	float intensity = 0.5 * (2.0 - distance);

	float angle = atan2f(lightdir.y, lightdir.x) * (180.0 / M_PI);

	glBlendFunc(GL_SRC_ALPHA, GL_ONE); //additive blending

	glPushMatrix();
	glTranslatef(0.5 * m_ViewportW, 0.5 * m_ViewportH, 0.0);
	glScalef(m_ViewportW, m_ViewportW, 1.0);

	//Flare images
	for(unsigned int i = 0; i < m_GraphicWorld->m_LensFlare.size(); i++)
	{
		const CGraphicWorld::SLensFlare &flare = m_GraphicWorld->m_LensFlare[i];

		CVector flarepos = flare.distance * lightdir;

		float flaresize = flare.size;
		float flareintensity = intensity;
		//if(i > 0) flareintensity *= 0.5; //Everything half the intensity of the sun

		glColor4f(lightcol.x, lightcol.y, lightcol.z, flareintensity);
		flare.image->draw();

		glPushMatrix();
		glTranslatef(flarepos.x, flarepos.y, 0.0);
		glRotatef(2 * angle, 0.0, 0.0, 1.0);

		glBegin(GL_QUADS);
		glTexCoord2f(0, 0);
		glVertex2f(-flaresize, -flaresize);
		glTexCoord2f(1, 0);
		glVertex2f(flaresize, -flaresize);
		glTexCoord2f(1, 1);
		glVertex2f(flaresize, flaresize);
		glTexCoord2f(0, 1);
		glVertex2f(-flaresize, flaresize);
		glEnd();

		glPopMatrix();
	}

	//Whitening
	glColor4f(lightcol.x, lightcol.y, lightcol.z, 0.15 * intensity);
	glBindTexture(GL_TEXTURE_2D, 0); //no texture
	glRectf(-0.5, -0.5, 0.5, 0.5);

	glPopMatrix();

	glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA); //default blending function
	glColor4f(1, 1, 1, 1);
}
