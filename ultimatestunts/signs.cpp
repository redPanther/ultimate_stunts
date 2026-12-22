/***************************************************************************
                          signs.cpp  -  Draws the road signs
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

#include <cmath>

#include "signs.h"
#include "car.h"
#include "lconfig.h"
#include "sceneshader.h"
#include "texture.h"
#include "usgl.h"
#include "world.h"

//Larger than real ones, because everything is faster here (m)
#define SIGN_SIZE 3.0
#define PLATE_SIZE 1.9
#define SIGN_HEIGHT 2.7 //of the lower edge
#define BOARD_SIZE 2.6
#define BOARD_HEIGHT 0.7
#define POST_SIZE 0.09
#define MAX_FALL_ANGLE 1.45 //rad

#define COLUMNS 8
#define ROWS 4
#define BACK_SIGN 14
#define BACK_BOARD 15
#define BACK_PLATE 31

CSigns::CSigns()
{
	m_Texture = nullptr;
}

CSigns::~CSigns()
{
	delete m_Texture;
}

void CSigns::loadTexture()
{
	if(m_Texture != nullptr) return;

	CParamList plist;
	SParameter p;
	p.name = "sizex";
	p.value = 2048;
	plist.push_back(p);
	p.name = "sizey";
	p.value = 1024;
	plist.push_back(p);
	m_Texture = new CTexture(nullptr);
	m_Texture->load("misc/signs.png", plist);
	m_Texture->draw(); //binds the texture
	CTexture::setMipmapFilter();
}

void CSigns::reset()
{
	m_Signs.clear();
	if(theMainConfig->getValue("simulation", "road_signs") == "false") return;

	for(const SRoadSign &sign : createRoadSigns())
	{
		SState s;
		s.sign = sign;
		m_Signs.push_back(s);
	}
	loadTexture();
}

void CSigns::update()
{
	if(theWorld->m_Paused) return;

	for(SState &s : m_Signs)
	{
		if(s.falling)
		{
			if(s.angle < MAX_FALL_ANGLE) s.angle += (1.5 + 5.0 * s.angle) * theWorld->m_Lastdt;
			if(s.angle > MAX_FALL_ANGLE) s.angle = MAX_FALL_ANGLE;
			continue;
		}

		for(unsigned int i = 0; i < theWorld->getNumObjects(CDataObject::eMovingObject); i++)
		{
			const CMovingObject *mo = theWorld->getMovingObject(i);
			CVector diff = mo->m_Position - s.sign.position, v = mo->m_Velocity;
			if(mo->m_Ghost || fabsf(diff.y) > 2.0) continue;
			diff.y = v.y = 0.0;
			if(diff.abs2() > 1.7 * 1.7 || v.abs2() < 4.0) continue;
			s.falling = true;
			s.fallDirection = v.normal();
		}
	}
}

//A rectangle around a point; right and up are half of its size
static void drawPicture(int picture, const CVector &center, const CVector &right, const CVector &up, const CVector &normal)
{
	const float border = 0.002; //don't use the neighbours
	float u = float(picture % COLUMNS) / COLUMNS, v = 1.0 - float(picture / COLUMNS + 1) / ROWS;
	float u0 = u + border, u1 = u + 1.0 / COLUMNS - border, v0 = v + border, v1 = v + 1.0 / ROWS - border;
	CVector p[4] = {center - right - up, center + right - up, center + right + up, center - right + up};

	glNormal3f(normal.x, normal.y, normal.z);
	glTexCoord2f(u0, v0);
	glVertex3f(p[0].x, p[0].y, p[0].z);
	glTexCoord2f(u1, v0);
	glVertex3f(p[1].x, p[1].y, p[1].z);
	glTexCoord2f(u1, v1);
	glVertex3f(p[2].x, p[2].y, p[2].z);
	glTexCoord2f(u0, v1);
	glVertex3f(p[3].x, p[3].y, p[3].z);
}

//The picture for a speed
static int getPlate(int speed, bool recommended)
{
	if(recommended) return 2 * COLUMNS + (speed <= 110 ? 12 : (speed <= 130 ? 13 : 14));
	return 2 * COLUMNS + (speed - 30) / 10;
}

void CSigns::drawFlat(int picture, float x, float y, float size, float alpha)
{
	loadTexture();
	m_Texture->draw();
	glColor4f(1.0, 1.0, 1.0, alpha);
	glBegin(GL_QUADS);
	drawPicture(picture, CVector(x, y, 0.0), CVector(0.5 * size, 0.0, 0.0), CVector(0.0, 0.5 * size, 0.0), CVector(0.0, 0.0, 1.0));
	glEnd();
}

void CSigns::drawIcon(SRoadSign::eType type, float x, float y, float size, float alpha)
{
	drawFlat(type, x, y, size, alpha);
}

void CSigns::drawSpeedIcon(int speed, bool recommended, float x, float y, float size, float alpha)
{
	drawFlat(getPlate(speed, recommended), x, y, size, alpha);
}

void CSigns::drawSign(const SState &s) const
{
	const SRoadSign &sign = s.sign;
	CVector up(0, 1, 0), front = sign.facing;
	if(s.angle > 0.0)
	{
		//Towards the fall direction
		CMatrix rotation;
		rotation.setRotation(s.angle * up.crossProduct(s.fallDirection));
		if((rotation * up).dotProduct(s.fallDirection) < 0.0) rotation.setRotation(-s.angle * up.crossProduct(s.fallDirection));
		up = rotation * up;
		front = rotation * front;
	}
	CVector right = up.crossProduct(front); //as seen by the driver

	auto plate = [&](int picture, int back, float height, float size)
	{
		CVector center = sign.position + (height + 0.5 * size) * up + (POST_SIZE + 0.03) * front;
		drawPicture(picture, center, 0.5 * size * right, 0.5 * size * up, front);
		drawPicture(back, center - 0.02 * front, -0.5 * size * right, 0.5 * size * up, -1.0 * front);
	};

	float height = SIGN_HEIGHT + 0.86 * SIGN_SIZE;
	if(sign.isChevron())
	{
		height = BOARD_HEIGHT + 0.95 * BOARD_SIZE;
		plate(sign.type, BACK_BOARD, BOARD_HEIGHT, BOARD_SIZE);
	}
	else
	{
		plate(sign.type, BACK_SIGN, SIGN_HEIGHT, SIGN_SIZE);
		if(sign.speed > 0)
		{
			plate(getPlate(sign.speed, sign.recommended), BACK_PLATE, SIGN_HEIGHT + 0.12 * SIGN_SIZE - PLATE_SIZE, PLATE_SIZE);
		}
	}

	//The post
	CVector middle = sign.position + 0.5 * (height - 0.5) * up;
	for(int side = 0; side < 4; side++)
	{
		CVector normal = side == 0 ? front : (side == 1 ? right : (side == 2 ? -1.0 * front : -1.0 * right));
		drawPicture(BACK_BOARD, middle + POST_SIZE * normal, POST_SIZE * up.crossProduct(normal), 0.5 * (height + 0.5) * up, normal);
	}
}

void CSigns::draw(const CVector &center, float range)
{
	if(m_Signs.empty()) return;

	glPushAttrib(GL_ENABLE_BIT | GL_COLOR_BUFFER_BIT | GL_LIGHTING_BIT | GL_CURRENT_BIT | GL_TEXTURE_BIT);
	glEnable(GL_CULL_FACE);
	glEnable(GL_ALPHA_TEST);
	glAlphaFunc(GL_GREATER, 0.4);
	const float white[] = {1.0, 1.0, 1.0, 1.0}, black[] = {0.0, 0.0, 0.0, 1.0};
	glMaterialfv(GL_FRONT_AND_BACK, GL_AMBIENT_AND_DIFFUSE, white);
	glMaterialfv(GL_FRONT_AND_BACK, GL_SPECULAR, black);

	//They reflect light in all directions, so they can also be read in the shadow
	float glow = theWorld->getTrack()->m_Environment.m_Night ? 0.16 : 0.42;
	const float emission[] = {glow, glow, glow, 1.0};
	glMaterialfv(GL_FRONT_AND_BACK, GL_EMISSION, emission);
	glColor3f(1, 1, 1);
	glEnable(GL_TEXTURE_2D);
	m_Texture->draw();
	if(CSceneShader::getActive() != nullptr) CSceneShader::getActive()->setTextured(true);

	glBegin(GL_QUADS);
	for(const SState &s : m_Signs)
		if((s.sign.position - center).abs2() < range * range) drawSign(s);
	glEnd();
	glPopAttrib();
}
