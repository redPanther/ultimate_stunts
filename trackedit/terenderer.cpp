/***************************************************************************
                          terenderer.cpp  -  Rendering class of the track editor
                             -------------------
    begin                : ma mei 23 2005
    copyright            : (C) 2005 by CJP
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
#include <algorithm>
#include <cmath>
#include <cstdio>

#include "terenderer.h"
#include "tecamera.h"
#include "usmacros.h"
#include "datafile.h"

#include "terrain.h"
#include "trackdocument.h"

CTERenderer::CTERenderer()
{
	camx = camy = camz = 0;
	tgtx = tgty = tgtz = 0;

	m_X = m_Y = m_W = m_H = 0;
	m_TrackCache = nullptr;

	m_Settings.m_VisibleTiles = 100; //make sure that a lot of tiles are visible

	m_RouteErrorMarker = new CGraphObj(nullptr, CDataObject::eGraphObj);
	m_RouteErrorMarker->load("misc/routeerror.glb", CParamList());

	m_Shader = nullptr;
	if(m_Settings.m_Shaders)
	{
		m_Shader = new CSceneShader;
		if(!m_Shader->init(m_Settings.m_ShadowMapSize))
		{
			delete m_Shader;
			m_Shader = nullptr;
		}
	}
}

CTERenderer::~CTERenderer()
{
	delete m_RouteErrorMarker;
	delete m_Shader;
}

void CTERenderer::updateScreenSize()
{
	; //Don't update screen size: it is filled in from the outside
}

void CTERenderer::update()
{
	m_TrackCache = theTrackDocument->getDisplayedTrack();
	if(m_TrackCache == nullptr) return; //error: don't continue

	setLights();
	updateShadowMaps();

	//set up viewport
	CRenderer::update();
	const CTECamera *view = (const CTECamera *)m_Camera;
	if(view->isTopView())
	{
		//Without perspective; high tiles can also be above the camera
		const float up = 0.5 * view->getViewHeight(), right = up * m_W / m_H, deep = 100.0 * TILESIZE;
		glMatrixMode(GL_PROJECTION);
		glLoadIdentity();
		glOrtho(-right, right, -up, up, -deep, 2.5 * view->getViewHeight() + deep);
		glMatrixMode(GL_MODELVIEW);
	}
	drawSky();

	//Set the camera
	const CMatrix &cammat = m_Camera->getOrientation();
	glLoadMatrixf(cammat.transpose().gl_mtr());
	const CVector &camera = m_Camera->getPosition();
	glTranslatef(-camera.x, -camera.y, -camera.z);

	camx = (int)(0.5 + (camera.x) / TILESIZE);
	camy = (int)(0.5 + (camera.y) / VERTSIZE);
	camz = (int)(0.5 + (camera.z) / TILESIZE);
	tgtx = theTrackDocument->getCursorX();
	tgty = theTrackDocument->getCursorY();
	tgtz = theTrackDocument->getCursorZ();
	//printf ("x,y,z = %d,%d,%d\n",camx,camy,camz);

	glColor3f(1, 1, 1);
	const CVector &lightDir = m_TrackCache->m_Environment.m_LightDirection;
	GLfloat light_direction[] = {-lightDir.x, -lightDir.y, -lightDir.z, 0.0};
	glLightfv(GL_LIGHT0, GL_POSITION, light_direction);

	//Draw the track
	glDisable(GL_FOG);
	glEnableClientState(GL_VERTEX_ARRAY);
	glEnableClientState(GL_NORMAL_ARRAY);
	glEnableClientState(GL_TEXTURE_COORD_ARRAY);
	if(m_Shader != nullptr) m_Shader->begin(*m_Camera);
	drawTrack();
	if(m_Shader != nullptr) m_Shader->end();
	glDisableClientState(GL_TEXTURE_COORD_ARRAY);
	glDisableClientState(GL_NORMAL_ARRAY);
	glDisableClientState(GL_VERTEX_ARRAY);

	//Draw the markers:
	std::vector<CEditTrack::SMarker> &markers = m_TrackCache->m_Markers;
	for(unsigned int i = 0; i < markers.size(); i++)
	{
		glPushMatrix();
		glTranslatef(
			TILESIZE * markers[i].pos.x,
			VERTSIZE * markers[i].pos.y,
			TILESIZE * markers[i].pos.z);

		m_RouteErrorMarker->draw(&m_Settings, nullptr, 1, 0.0);

		glPopMatrix();
	}

	//Some line graphics
	float color[] = {1.0, 1.0, 1.0, 1.0};
	glMaterialfv(GL_FRONT_AND_BACK, GL_AMBIENT_AND_DIFFUSE, color);
	glDisable(GL_TEXTURE_2D);
	glDisable(GL_LIGHTING);

	if(m_ShowGrid) drawGrid();

	//The routes; also visible behind hills
	glDisable(GL_DEPTH_TEST);
	glLineWidth(2.5);
	std::vector<CTrack::CRoute> &routes = m_TrackCache->m_Routes;
	for(unsigned int r = 0; r < routes.size(); r++)
	{
		if(routes[r].size() < 2) continue;

		color[2] = 1.0 * !(r & 1);
		color[0] = 1.0 * !(r & 2);
		color[1] = 1.0 * !(r & 4);
		glColor3f(color[0], color[1], color[2]);

		glBegin(GL_LINES);

		for(unsigned int i = 1; i < routes[r].size(); i++)
		{
			CVector pos1(
				TILESIZE * routes[r][i - 1].x, VERTSIZE * routes[r][i - 1].y, TILESIZE * routes[r][i - 1].z);
			CVector pos2(
				TILESIZE * routes[r][i].x, VERTSIZE * routes[r][i].y, TILESIZE * routes[r][i].z);

			pos1 += CVector(0.0, 0.5 * VERTSIZE, 0.0); //in the middle of the tile
			pos2 += CVector(0.0, 0.5 * VERTSIZE, 0.0); //in the middle of the tile

			glVertex3f(pos1.x, pos1.y, pos1.z);
			glVertex3f(pos2.x, pos2.y, pos2.z);

			glVertex3f(pos2.x - 2.0, pos2.y, pos2.z);
			glVertex3f(pos2.x + 2.0, pos2.y, pos2.z);
			glVertex3f(pos2.x, pos2.y - 2.0, pos2.z);
			glVertex3f(pos2.x, pos2.y + 2.0, pos2.z);
			glVertex3f(pos2.x, pos2.y, pos2.z - 2.0);
			glVertex3f(pos2.x, pos2.y, pos2.z + 2.0);
		}

		glEnd();
	}

	glColor3f(1.0, 0.85, 0.2);
	glLineWidth(3.5);

	//The active tile
	int length = m_TrackCache->m_L;
	int width = m_TrackCache->m_W;
	if(tgtx >= 0 && tgtx < length && tgtz >= 0 && tgtz < width)
	{
		int height = m_TrackCache->m_H;
		int pillarIndex = height * tgtz + height * width * tgtx;

		int ymin = 1000, ymax = -1000;
		for(int i = 0; i < height; i++) //bottom to top
		{
			STile temp = m_TrackCache->m_Track[pillarIndex + i]; //which tile?

			if(temp.m_Model == 0) break; //0 = empty tile

			if(temp.m_Z > ymax) ymax = temp.m_Z;
			if(temp.m_Z < ymin) ymin = temp.m_Z;
		}
		ymax++;

		if(ymax < ymin) //no tiles on this place
		{
			ymin = ymax = 0;
		}

		glPushMatrix();
		glTranslatef(TILESIZE * tgtx, 0.0, TILESIZE * tgtz);

		glBegin(GL_LINE_LOOP);

		glVertex3f(-TILESIZE / 2, VERTSIZE * ymin, -TILESIZE / 2);
		glVertex3f(-TILESIZE / 2, VERTSIZE * ymin, TILESIZE / 2);
		glVertex3f(TILESIZE / 2, VERTSIZE * ymin, TILESIZE / 2);
		glVertex3f(TILESIZE / 2, VERTSIZE * ymin, -TILESIZE / 2);

		glEnd();

		glBegin(GL_LINE_LOOP);

		glVertex3f(-TILESIZE / 2, VERTSIZE * ymax, -TILESIZE / 2);
		glVertex3f(-TILESIZE / 2, VERTSIZE * ymax, TILESIZE / 2);
		glVertex3f(TILESIZE / 2, VERTSIZE * ymax, TILESIZE / 2);
		glVertex3f(TILESIZE / 2, VERTSIZE * ymax, -TILESIZE / 2);

		glEnd();

		glBegin(GL_LINES);

		glVertex3f(-TILESIZE / 2, VERTSIZE * ymin, -TILESIZE / 2);
		glVertex3f(-TILESIZE / 2, VERTSIZE * ymax, -TILESIZE / 2);
		glVertex3f(-TILESIZE / 2, VERTSIZE * ymin, TILESIZE / 2);
		glVertex3f(-TILESIZE / 2, VERTSIZE * ymax, TILESIZE / 2);
		glVertex3f(TILESIZE / 2, VERTSIZE * ymin, TILESIZE / 2);
		glVertex3f(TILESIZE / 2, VERTSIZE * ymax, TILESIZE / 2);
		glVertex3f(TILESIZE / 2, VERTSIZE * ymin, -TILESIZE / 2);
		glVertex3f(TILESIZE / 2, VERTSIZE * ymax, -TILESIZE / 2);

		glEnd();

		glPopMatrix();
	}

	glLineWidth(1.0);
	glColor3f(1, 1, 1); //back to white
	glEnable(GL_DEPTH_TEST);
	glEnable(GL_LIGHTING);
	glEnable(GL_TEXTURE_2D);
}

//The same light as during a race
void CTERenderer::setLights()
{
	const CTrack::SEnv &env = m_TrackCache->m_Environment;
	const CVector &light = env.m_LightColor, &ambient = env.m_AmbientColor;
	GLfloat lightColor[] = {light.x, light.y, light.z, 1.0};
	GLfloat specularColor[] = {light.x, light.y, light.z, 1.0};
	//Everything must be visible, also on tracks where it is night
	GLfloat ambientColor[] = {ambient.x + 0.15f, ambient.y + 0.15f, ambient.z + 0.15f, 1.0f};
	glLightfv(GL_LIGHT0, GL_DIFFUSE, lightColor);
	glLightfv(GL_LIGHT0, GL_SPECULAR, specularColor);
	glLightfv(GL_LIGHT1, GL_AMBIENT, ambientColor);
}

void CTERenderer::drawSky()
{
	const CTrack::SEnv &env = m_TrackCache->m_Environment;
	glPushAttrib(GL_ENABLE_BIT | GL_CURRENT_BIT | GL_DEPTH_BUFFER_BIT);
	glDisable(GL_DEPTH_TEST);
	glDisable(GL_LIGHTING);
	glDisable(GL_TEXTURE_2D);
	glDisable(GL_CULL_FACE);
	glDepthMask(GL_FALSE);
	glMatrixMode(GL_PROJECTION);
	glPushMatrix();
	glLoadIdentity();
	glMatrixMode(GL_MODELVIEW);
	glLoadIdentity();
	glBegin(GL_QUADS);
	glColor3f(env.m_HorizonSkyColor.x, env.m_HorizonSkyColor.y, env.m_HorizonSkyColor.z);
	glVertex2f(-1, -1);
	glVertex2f(1, -1);
	glColor3f(env.m_SkyColor.x, env.m_SkyColor.y, env.m_SkyColor.z);
	glVertex2f(1, 1);
	glVertex2f(-1, 1);
	glEnd();
	glMatrixMode(GL_PROJECTION);
	glPopMatrix();
	glMatrixMode(GL_MODELVIEW);
	glPopAttrib();
}

//Thin lines between the tiles, that follow the hills
void CTERenderer::drawGrid()
{
	const int length = m_TrackCache->m_L, width = m_TrackCache->m_W;
	const std::vector<SLandHeights> heights = getLandHeights(*m_TrackCache, *theTrackDocument->m_DataManager);
	auto line = [&](int x, int z, int from, int to)
	{
		static const float cornerX[] = {-0.5, 0.5, 0.5, -0.5}, cornerZ[] = {-0.5, -0.5, 0.5, 0.5};
		const SLandHeights &h = heights[z + width * x];
		for(int i : {from, to}) glVertex3f(TILESIZE * (x + cornerX[i]), h.corners[i], TILESIZE * (z + cornerZ[i]));
	};

	glPushAttrib(GL_ENABLE_BIT | GL_CURRENT_BIT | GL_DEPTH_BUFFER_BIT | GL_COLOR_BUFFER_BIT | GL_LINE_BIT);
	glEnable(GL_BLEND);
	glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
	glDepthMask(GL_FALSE);
	glLineWidth(1.0);
	//The closer the lines are to each other, the weaker
	const float tilePixels = m_H * TILESIZE / ((const CTECamera *)m_Camera)->getViewHeight();
	const float alpha = std::clamp(0.2f + 0.0018f * tilePixels, 0.22f, 0.45f);
	if(m_TrackCache->m_Environment.m_Winter) glColor4f(0.05, 0.1, 0.25, alpha);
	else glColor4f(1.0, 1.0, 1.0, alpha);

	//A bit above the land, or parts of the lines would be hidden by it
	glPushMatrix();
	glTranslatef(0.0, 0.2 + 0.004 * ((const CTECamera *)m_Camera)->getViewHeight(), 0.0);
	glBegin(GL_LINES);
	for(int x = 0; x < length; x++)
		for(int z = 0; z < width; z++)
		{
			const SLandHeights &h = heights[z + width * x];
			if(h.empty) continue;
			line(x, z, 0, 1);
			line(x, z, 3, 0);

			//The next tile draws the same line, unless there is a step
			const SLandHeights *right = x + 1 < length ? &heights[z + width * (x + 1)] : nullptr;
			const SLandHeights *below = z + 1 < width ? &heights[z + 1 + width * x] : nullptr;
			if(right == nullptr || right->empty || right->corners[0] != h.corners[1] || right->corners[3] != h.corners[2]) line(x, z, 1, 2);
			if(below == nullptr || below->empty || below->corners[0] != h.corners[3] || below->corners[1] != h.corners[2]) line(x, z, 2, 3);
		}
	glEnd();
	glPopMatrix();
	glPopAttrib();
}

void CTERenderer::updateShadowMaps()
{
	if(m_Shader == nullptr || !m_Shader->hasShadows()) return;

	glDisable(GL_SCISSOR_TEST);
	glDisable(GL_FOG);
	glEnableClientState(GL_VERTEX_ARRAY);
	glEnableClientState(GL_NORMAL_ARRAY);
	glEnableClientState(GL_TEXTURE_COORD_ARRAY);

	//The camera can be far away: the shadows are needed around the cursor
	CCamera camera;
	CVector forward = m_Camera->getOrientation() * CVector(0, 0, -1);
	forward.y = 0.0;
	camera.setPosition(((const CTECamera *)m_Camera)->getTargetPos() - 40.0 * forward);
	camera.setOrientation(m_Camera->getOrientation());

	for(unsigned int cascade = 0; cascade < CSceneShader::NUM_CASCADES; cascade++)
	{
		m_Shader->beginShadowMap(cascade, camera, m_TrackCache->m_Environment.m_LightDirection);
		CVector center = m_Shader->getShadowCenter();
		int tiles = 2 + int(1.5 * m_Shader->getShadowRadius() / TILESIZE);
		int cx = int(0.5 + center.x / TILESIZE), cz = int(0.5 + center.z / TILESIZE);
		for(int x = std::max(0, cx - tiles); x <= std::min(m_TrackCache->m_L - 1, cx + tiles); x++)
			for(int z = std::max(0, cz - tiles); z <= std::min(m_TrackCache->m_W - 1, cz + tiles); z++)
				for(int h = 0; h < m_TrackCache->m_H; h++)
				{
					const STile &tile = m_TrackCache->m_Track[h + m_TrackCache->m_H * (z + m_TrackCache->m_W * x)];
					if(tile.m_Model == 0) break;
					glPushMatrix();
					glTranslatef(x * TILESIZE, tile.m_Z * VERTSIZE, z * TILESIZE);
					glRotatef(90 * tile.m_R, 0, 1, 0);
					theTrackDocument->m_DataManager->getTile(tile.m_Model)->draw(&m_Settings, nullptr, 2, 0.0);
					glPopMatrix();
				}
		m_Shader->endShadowMap();
	}

	glDisableClientState(GL_TEXTURE_COORD_ARRAY);
	glDisableClientState(GL_NORMAL_ARRAY);
	glDisableClientState(GL_VERTEX_ARRAY);
	glEnable(GL_SCISSOR_TEST);
}

bool CTERenderer::getTileAt(int x, int y, int &tileX, int &tileZ) const
{
	if(m_W == 0 || m_H == 0) return false;

	CVector position;
	const float level = VERTSIZE * theTrackDocument->getCursorY();
	if(!((const CTECamera *)m_Camera)->getPointAt(2.0 * x / m_W - 1.0, 2.0 * y / m_H - 1.0, float(m_W) / m_H, level, position)) return false;

	tileX = int(floorf(0.5 + position.x / TILESIZE));
	tileZ = int(floorf(0.5 + position.z / TILESIZE));
	const CTrack *track = theTrackDocument->getCurrentTrack();
	return tileX >= 0 && tileZ >= 0 && tileX < track->m_L && tileZ < track->m_W;
}

void CTERenderer::drawTrack()
{
	glPushMatrix();

	//The drawing starts here
	int length = m_TrackCache->m_L;
	int width = m_TrackCache->m_W;

	//Only draw what is close enough, for a higher speed
	/*
	int xmin = (camx-m_Settings.m_VisibleTiles < 0)? 0 : camx-m_Settings.m_VisibleTiles;
	int xmax = (camx+m_Settings.m_VisibleTiles > length)? length : camx+m_Settings.m_VisibleTiles;
	int zmin = (camz-m_Settings.m_VisibleTiles < 0)? 0 : camz-m_Settings.m_VisibleTiles;
	int zmax = (camz+m_Settings.m_VisibleTiles > width)? width : camz+m_Settings.m_VisibleTiles;
	*/
	int xmin = 0;
	int xmax = length;
	int zmin = 0;
	int zmax = width;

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

	glPopMatrix();
}

void CTERenderer::viewTrackPart(
	int xmin, int ymin,
	int xmax, int ymax,
	int dx, int dy,
	int cur_zpos)
{
	int length = m_TrackCache->m_L;
	int width = m_TrackCache->m_W;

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

void CTERenderer::viewPillar(int x, int y, int /*cur_zpos*/)
{
	int width = m_TrackCache->m_W;
	int height = m_TrackCache->m_H;

	glPushMatrix();

	int lod;
	int d = std::abs(camx - x);
	int dy = std::abs(camz - y); //This (camz) is not a typing error!
	if(dy > d) d = dy; //d is the larger one of the two

	if(d > 7)
		lod = 4;
	else if(d > 3)
		lod = 3;
	else if(d > 1)
		lod = 2;
	else
		lod = 1;

	//One LOD closer in the track editor:
	if(lod > 1) lod--;

	int pillarIndex = height * y + height * width * x;
	int ynu = 0;
	int rnu = 0;

	for(int i = 0; i < height; i++) //bottom to top
	{
		STile temp = m_TrackCache->m_Track[pillarIndex + i]; //which tile?

		if(temp.m_Model == 0) break; //0 = empty tile

		//right height
		int ystrax = temp.m_Z;

		if(ystrax >= camy)
		{
			for(int j = height - 1; j >= i; j--) //top to bottom
			{
				temp = m_TrackCache->m_Track[pillarIndex + j]; //which tile?

				if(temp.m_Model > 0) //0 = empty tile
				{
					//right height
					ystrax = temp.m_Z;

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
					theTrackDocument->m_DataManager->getTile(temp.m_Model)->draw(&m_Settings, nullptr, lod, 0.0);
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
		theTrackDocument->m_DataManager->getTile(temp.m_Model)->draw(&m_Settings, nullptr, lod, 0.0);
	}

	glPopMatrix();
}
