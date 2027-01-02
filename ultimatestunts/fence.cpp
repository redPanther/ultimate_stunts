/***************************************************************************
                          fence.cpp  -  The fence around the track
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

#include <algorithm>
#include <cmath>

#include "fence.h"
#include "retro.h"
#include "sceneshader.h"
#include "texture.h"
#include "tilemodel.h"
#include "usgl.h"
#include "usmacros.h"
#include "world.h"

#define PARTS 6 //with a post, for each tile
#define FENCE_HEIGHT 4.2 //m, and the part above it that leans to the inside:
#define TOP_HEIGHT 1.1
#define TOP_WIDTH 1.2
#define MESH_SIZE 1.6 //m of one picture
#define POST_SIZE 0.07 //half of it

CFence::CFence() = default;
CFence::~CFence() = default;

//Of the land or the water, but not of a bridge above it
static float getGroundHeight(const CTrack &track, int x, int z, CVector place)
{
	const STile &tile = track.m_Track[track.m_H * (z + track.m_W * x)];
	for(int i = 0; i < ((4 - tile.m_R) & 3); i++) place = CVector(place.z, 0.0, -place.x);
	float ret = -1000.0;
	for(const CCollisionFace &face : theWorld->getTileModel(tile.m_Model)->m_Faces)
	{
		if((!face.isSurface && !face.isWater) || face.nor.y < 0.3) continue;
		place.y = (face.d - place.x * face.nor.x - place.z * face.nor.z) / face.nor.y;
		if(face.isInside(place)) ret = std::max(ret, place.y);
	}
	return (ret > -999.0 ? ret : 0.0) + tile.m_Z * VERTSIZE;
}

void CFence::reset()
{
	m_Parts.clear();
	const CTrack &track = *theWorld->getTrack();

	auto addSide = [&](int x, int z, const CVector &inside)
	{
		const CVector along(-inside.z, 0.0, inside.x), middle(x * TILESIZE, 0.0, z * TILESIZE);
		CVector last;
		for(int i = 0; i <= PARTS; i++)
		{
			const float place = (float(i) / PARTS - 0.5) * TILESIZE;
			//A bit inside the tile, where its faces are
			const CVector r = -0.5 * TILESIZE * inside + place * along;
			CVector p = middle + r;
			p.y = getGroundHeight(track, x, z, 0.9995 * r);
			if(i > 0) m_Parts.push_back({last, p, inside});
			last = p;
		}
	};
	for(int x = 0; x < track.m_L; x++)
	{
		addSide(x, 0, CVector(0, 0, 1));
		addSide(x, track.m_W - 1, CVector(0, 0, -1));
	}
	for(int z = 0; z < track.m_W; z++)
	{
		addSide(0, z, CVector(1, 0, 0));
		addSide(track.m_L - 1, z, CVector(-1, 0, 0));
	}

	if(m_Texture != nullptr) return;
	CParamList plist;
	for(const char *name : {"sizex", "sizey"})
	{
		SParameter p;
		p.name = name;
		p.value = 256;
		plist.push_back(p);
	}
	m_Texture = std::make_unique<CTexture>(nullptr);
	m_Texture->load("misc/mesh.png", plist);
	m_Texture->draw(); //binds the texture
	CTexture::setMipmapFilter();
}

static void drawCorner(const CVector &p, float u, float v)
{
	glTexCoord2f(u, v);
	glVertex3f(p.x, p.y, p.z);
}

//Posts stand at the begin of a part
static void drawBar(const CVector &from, const CVector &to, const CVector &a, const CVector &b)
{
	const CVector sides[] = {a, b, -1.0 * a, -1.0 * b};
	for(int i = 0; i < 4; i++)
	{
		const CVector p = POST_SIZE * (sides[i] + sides[(i + 1) % 4]), q = POST_SIZE * (sides[i] - sides[(i + 1) % 4]), &n = sides[i];
		glNormal3f(n.x, n.y, n.z);
		for(const CVector &c : {from + p, from + q, to + q, to + p}) glVertex3f(c.x, c.y, c.z);
	}
}

void CFence::draw(const CVector &center, float range)
{
	if(m_Parts.empty()) return;
	std::vector<const SPart *> visible;
	for(const SPart &p : m_Parts)
	{
		CVector diff = p.from - center;
		diff.y = 0.0;
		if(diff.abs2() < range * range) visible.push_back(&p);
	}
	if(visible.empty()) return;

	const bool retro = isRetroStyle();
	const CVector up(0, FENCE_HEIGHT, 0);
	CSceneShader *shader = CSceneShader::getActive();

	glPushAttrib(GL_ENABLE_BIT | GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT | GL_LIGHTING_BIT | GL_CURRENT_BIT | GL_TEXTURE_BIT | GL_POLYGON_STIPPLE_BIT | GL_POLYGON_BIT);
	glDisable(GL_CULL_FACE);
	const float white[] = {0.9, 0.9, 0.9, 1.0}, dark[] = {0.27, 0.27, 0.28, 1.0}, black[] = {0.0, 0.0, 0.0, 1.0}, glow[] = {0.15, 0.15, 0.15, 1.0};
	glMaterialfv(GL_FRONT_AND_BACK, GL_SPECULAR, black);
	glMaterialfv(GL_FRONT_AND_BACK, GL_EMISSION, glow);

	//The posts
	glDisable(GL_TEXTURE_2D);
	if(shader != nullptr) shader->setTextured(false);
	glMaterialfv(GL_FRONT_AND_BACK, GL_AMBIENT_AND_DIFFUSE, white);
	glColor3fv(white);
	glBegin(GL_QUADS);
	for(const SPart *p : visible)
	{
		const CVector along(-p->inside.z, 0.0, p->inside.x);
		const CVector knee = p->from + up, top = knee + TOP_WIDTH * p->inside + CVector(0, TOP_HEIGHT, 0);
		drawBar(p->from, knee, along, p->inside);
		drawBar(knee, top, along, (top - knee).normal().crossProduct(along));
	}
	glEnd();

	//The mesh is transparent, and there is nothing behind it that is drawn later
	glDepthMask(GL_FALSE);
	if(retro)
	{
		//Every second pixel, as in the original
		GLubyte pattern[128];
		for(int i = 0; i < 128; i++) pattern[i] = (i / 4) % 2 == 0 ? 0xAA : 0x55;
		glPolygonStipple(pattern);
		glEnable(GL_POLYGON_STIPPLE);
		glMaterialfv(GL_FRONT_AND_BACK, GL_AMBIENT_AND_DIFFUSE, dark);
		glColor3fv(dark);
	}
	else
	{
		glEnable(GL_TEXTURE_2D);
		m_Texture->draw();
		if(shader != nullptr) shader->setTextured(true);
		glDisable(GL_ALPHA_TEST); //far away, all of it is a bit transparent
		glEnable(GL_BLEND);
		glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
		const float full[] = {1.0, 1.0, 1.0, 1.0};
		glMaterialfv(GL_FRONT_AND_BACK, GL_AMBIENT_AND_DIFFUSE, full);
		glColor3fv(full);
	}
	glBegin(GL_QUADS);
	for(const SPart *p : visible)
	{
		const CVector lean = TOP_WIDTH * p->inside + CVector(0, TOP_HEIGHT, 0);
		const float u = (p->to - p->from).abs() / MESH_SIZE, v = FENCE_HEIGHT / MESH_SIZE, w = v + lean.abs() / MESH_SIZE;
		glNormal3f(p->inside.x, p->inside.y, p->inside.z);
		drawCorner(p->from, 0.0, 0.0);
		drawCorner(p->to, u, 0.0);
		drawCorner(p->to + up, u, v);
		drawCorner(p->from + up, 0.0, v);
		const CVector n = CVector(0, TOP_WIDTH, 0) - TOP_HEIGHT * p->inside;
		glNormal3f(n.x, n.y, n.z);
		drawCorner(p->from + up, 0.0, v);
		drawCorner(p->to + up, u, v);
		drawCorner(p->to + up + lean, u, w);
		drawCorner(p->from + up + lean, 0.0, w);
	}
	glEnd();
	glPopAttrib();
}
