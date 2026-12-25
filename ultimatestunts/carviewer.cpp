/***************************************************************************
                          carviewer.cpp  -  Viewing cars
                             -------------------
    begin                : ma okt 30 2006
    copyright            : (C) 2006 by CJP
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
#include <cmath>

#include "pi.h"

#include "carviewer.h"

#include "datafile.h"
#include "bound.h"
#include "lconfig.h"
#include "timer.h"

#define STAGE_RADIUS 15.0
#define FLOOR_HEIGHT -0.32
#define TABLE_RADIUS 3.0

CCarViewer::CCarViewer(CDataManager *world) : CObjectViewer(world)
{
	CObjectViewer::m_Camera = &m_Camera;
	setReflection("environment/spheremap.rgb");
	CCarViewer::reloadConfiguration();
}

CCarViewer::~CCarViewer()
{
	delete m_Shader;
}

bool CCarViewer::reloadConfiguration()
{
	if(!CObjectViewer::reloadConfiguration()) return false;

	if(!m_Settings.m_Shaders)
	{
		delete m_Shader;
		m_Shader = nullptr;
	}
	else if(m_Shader == nullptr)
	{
		m_Shader = new CSceneShader;
		if(!m_Shader->init(2048))
		{
			delete m_Shader;
			m_Shader = nullptr;
		}
	}
	return true;
}

//A dark hall with lamps in the wall, that shine on the floor
void CCarViewer::drawStage() const
{
	const int parts = 48;
	auto direction = [&](float i)
	{ float a = 2.0 * M_PI * i / parts; return CVector(sinf(a), 0, cosf(a)); };
	auto vertex = [](const CVector &d, float r, float y)
	{ glVertex3f(r * d.x, y, r * d.z); };

	glDisable(GL_CULL_FACE);
	glBegin(GL_QUADS);
	for(int i = 0; i < parts; i++)
	{
		CVector a = direction(i), b = direction(i + 1);

		//Wall
		glColor4f(0.075, 0.125, 0.22, 1.0);
		vertex(a, STAGE_RADIUS, FLOOR_HEIGHT);
		vertex(b, STAGE_RADIUS, FLOOR_HEIGHT);
		glColor4f(0.020, 0.033, 0.065, 1.0);
		vertex(b, STAGE_RADIUS, 9.0);
		vertex(a, STAGE_RADIUS, 9.0);

		//Floor: lighter around the car
		glColor4f(0.20, 0.23, 0.29, 1.0);
		vertex(a, 0.7 * TABLE_RADIUS, FLOOR_HEIGHT);
		vertex(b, 0.7 * TABLE_RADIUS, FLOOR_HEIGHT);
		glColor4f(0.050, 0.070, 0.115, 1.0);
		vertex(b, STAGE_RADIUS, FLOOR_HEIGHT);
		vertex(a, STAGE_RADIUS, FLOOR_HEIGHT);
	}

	glEnd();

	glBegin(GL_QUADS);
	for(int i = 0; i < parts; i += 4)
	{
		//A lamp, its glow, and its reflection
		const float r = STAGE_RADIUS - 0.05;
		CVector a = direction(i + 0.42), b = direction(i + 0.58), a2 = direction(i - 0.6), b2 = direction(i + 1.6), m = direction(i + 0.5);
		bool yellow = i % 8 == 0;
		CVector c = yellow ? CVector(1.0, 0.72, 0.15) : CVector(0.35, 0.65, 1.0);
		for(int side = 0; side < 2; side++)
		{
			const CVector &outside = side == 0 ? a2 : b2;
			glColor4f(c.x, c.y, c.z, 0.28);
			vertex(m, r, FLOOR_HEIGHT + 0.5);
			vertex(m, r, 5.5);
			glColor4f(c.x, c.y, c.z, 0.0);
			vertex(outside, r, 5.5);
			vertex(outside, r, FLOOR_HEIGHT + 0.5);

			glColor4f(c.x, c.y, c.z, 0.30);
			vertex(m, r, FLOOR_HEIGHT + 0.01);
			glColor4f(c.x, c.y, c.z, 0.0);
			vertex(outside, r, FLOOR_HEIGHT + 0.01);
			vertex(outside, 0.5 * r, FLOOR_HEIGHT + 0.01);
			vertex(m, 0.45 * r, FLOOR_HEIGHT + 0.01);
		}
		glColor4f(0.6 + 0.4 * c.x, 0.6 + 0.4 * c.y, 0.6 + 0.4 * c.z, 1.0);
		vertex(a, r - 0.05, FLOOR_HEIGHT + 0.5);
		vertex(b, r - 0.05, FLOOR_HEIGHT + 0.5);
		vertex(b, r - 0.05, 5.5);
		vertex(a, r - 0.05, 5.5);
	}

	glEnd();

	//The edge of the turntable, with a stripe of light and black and yellow marks
	glBegin(GL_QUADS);
	for(int i = 0; i < 2 * parts; i++)
	{
		CVector a = direction(0.5 * i), b = direction(0.5 * i + 0.5);
		if(i % 4 < 2) glColor4f(0.95, 0.72, 0.06, 1.0);
		else glColor4f(0.05, 0.05, 0.06, 1.0);
		vertex(a, TABLE_RADIUS + 0.06, FLOOR_HEIGHT);
		vertex(b, TABLE_RADIUS + 0.06, FLOOR_HEIGHT);
		vertex(b, TABLE_RADIUS + 0.02, -0.08);
		vertex(a, TABLE_RADIUS + 0.02, -0.08);
		glColor4f(0.75, 0.88, 1.0, 1.0);
		vertex(a, TABLE_RADIUS + 0.02, -0.08);
		vertex(b, TABLE_RADIUS + 0.02, -0.08);
		vertex(b, TABLE_RADIUS, 0.0);
		vertex(a, TABLE_RADIUS, 0.0);
	}
	glEnd();
	glEnable(GL_CULL_FACE);
}

void CCarViewer::drawTurntable() const
{
	const int parts = 96;
	glBegin(GL_TRIANGLE_FAN);
	glNormal3f(0, 1, 0);
	glVertex3f(0, 0, 0);
	for(int i = 0; i <= parts; i++)
		glVertex3f(TABLE_RADIUS * sinf(2.0 * M_PI * i / parts), 0, TABLE_RADIUS * cosf(2.0 * M_PI * i / parts));
	glEnd();
}

void CCarViewer::update()
{
	static CTimer timer;
	const float angle = fmodf(24.0 * timer.getTime(), 360.0);

	//Further away if the view is narrow
	const float ratio = float(m_W) / m_H;
	float view = 0.23;
	const float room = std::min(ratio * (1.0 - fabsf(m_ShiftX)), 1.55 * (1.0 - fabsf(m_ShiftY)));
	float distance = 3.5 / (view * std::max(0.3f, room));
	const float maxDistance = STAGE_RADIUS - 2.0;
	if(distance > maxDistance)
	{
		//Stay inside the hall, and look at a larger part of it instead
		view *= distance / maxDistance;
		distance = maxDistance;
	}
	const CVector target(0, 0.35, 0), from = target + distance * CVector(0, 0.15, 0.989);
	CMatrix ori;
	ori.targetZ(from - target, true);
	m_Camera.setPosition(from);
	m_Camera.setOrientation(ori);

	glViewport(m_X, m_Y, m_W, m_H);
	glMatrixMode(GL_PROJECTION);
	glLoadIdentity();
	const float xs = view * ratio, ys = view;
	glFrustum(-xs * (1.0 + m_ShiftX), xs * (1.0 - m_ShiftX), -ys * (1.0 + m_ShiftY), ys * (1.0 - m_ShiftY), 1.0, 100.0);
	glMatrixMode(GL_MODELVIEW);
	glLoadMatrixf(ori.transpose().gl_mtr());

	glPushAttrib(GL_ENABLE_BIT | GL_LIGHTING_BIT | GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
	glEnable(GL_DEPTH_TEST);
	glDepthFunc(GL_LEQUAL);
	glDisable(GL_FOG);
	glEnable(GL_BLEND);
	glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

	//The light comes from above, over the shoulder of the viewer
	const CVector toLight = CVector(-0.45, 1.0, 0.75).normal();
	GLfloat light_color[] = {1.05, 1.02, 0.96, 1.0}, specular_color[] = {2.5, 2.5, 2.5, 1.0}, ambient_color[] = {0.42, 0.45, 0.52, 1.0};
	GLfloat light_direction[] = {toLight.x, toLight.y, toLight.z, 0.0};
	glEnable(GL_LIGHTING);
	glLightfv(GL_LIGHT0, GL_DIFFUSE, light_color);
	glLightfv(GL_LIGHT0, GL_SPECULAR, specular_color);
	glLightfv(GL_LIGHT0, GL_POSITION, light_direction);
	glLightfv(GL_LIGHT1, GL_AMBIENT, ambient_color);

	auto viewCar = [&](bool reflection)
	{
		glPushMatrix();
		if(reflection) glScalef(1.0, -1.0, 1.0);
		glRotatef(angle, 0, 1, 0);
		viewObjects(reflection);
		glPopMatrix();
	};

	if(m_Shader != nullptr)
	{
		glDisable(GL_SCISSOR_TEST);
		for(unsigned int cascade = 0; cascade < CSceneShader::NUM_CASCADES; cascade++)
		{
			m_Shader->beginShadowMap(cascade, m_Camera, -1.0 * toLight);
			viewCar(false);
			m_Shader->endShadowMap();
		}
		glEnable(GL_SCISSOR_TEST);
	}
	glTranslatef(-from.x, -from.y, -from.z);

	//First the mirror image of the car
	glClear(GL_DEPTH_BUFFER_BIT);
	glColor4f(1, 1, 1, 1);
	glCullFace(GL_FRONT);
	viewCar(true);
	glCullFace(GL_BACK);

	//Only the turntable is a mirror, so the surroundings are drawn over the rest
	glClear(GL_DEPTH_BUFFER_BIT);
	glDisable(GL_LIGHTING);
	glDisable(GL_TEXTURE_2D);
	glColorMask(GL_FALSE, GL_FALSE, GL_FALSE, GL_FALSE);
	drawTurntable();
	glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
	drawStage();
	glEnable(GL_LIGHTING);

	if(m_Shader != nullptr)
	{
		m_Shader->begin(m_Camera);
		m_Shader->setTextured(false);
	}
	const float table[] = {0.17, 0.19, 0.23, 0.80}, black[] = {0.0, 0.0, 0.0, 1.0};
	glMaterialfv(GL_FRONT_AND_BACK, GL_AMBIENT_AND_DIFFUSE, table);
	glMaterialfv(GL_FRONT_AND_BACK, GL_SPECULAR, black);
	drawTurntable();
	glEnable(GL_TEXTURE_2D);
	if(m_Shader != nullptr) m_Shader->setTextured(true);

	viewCar(false);
	if(m_Shader != nullptr) m_Shader->end();
	glPopAttrib();
}

void CCarViewer::loadCar(const CString &carfile, CVector color)
{
	CDataFile dfile(carfile);
	CLConfig carconf(dfile.useExtern());

	m_Textures.clear();

	addTexture(carconf.getValue("skin", "texture"));
	int texID = m_Textures[0].textureID;

	CString frontGeometry, rearGeometry;
	CVector frontPos, rearPos;
	frontGeometry = carconf.getValue("frontwheels", "geometry");
	frontPos = carconf.getValue("frontwheels", "position").toVector();
	rearGeometry = carconf.getValue("rearwheels", "geometry");
	rearPos = carconf.getValue("rearwheels", "position").toVector();

	//Determine wheel heights
	float frontRadius = 0.35, rearRadius = 0.35;
	{
		CBound wheel(nullptr);

		wheel.load(frontGeometry, CParamList());
		frontRadius = wheel.m_CylinderRadius;

		wheel.load(rearGeometry, CParamList());
		rearRadius = wheel.m_CylinderRadius;
	}

	CVector hOffset(0.0, 0.5 * (frontRadius - frontPos.y + rearRadius - rearPos.y), 0.0);

	CParamList params;
	SParameter p;
	p.name = "color";
	p.value = color;
	params.push_back(p);
	p.name = "subset";
	p.value = texID;
	params.push_back(p);

	CMatrix mleft, mright;
	mright.rotY(M_PI);
	CVector pos;

	//Body:
	addObject(
		carconf.getValue("body", "geometry"), params, hOffset,
		CMatrix(), true, CDataObject::eBound, 0);

	//Right front wheel
	pos = frontPos + hOffset;
	addObject(frontGeometry, params, pos, mright, true, CDataObject::eBound, 1);

	//Left front wheel
	pos.x = -pos.x;
	addObject(frontGeometry, params, pos, mleft, true, CDataObject::eBound, 2);

	//Right rear wheel
	pos = rearPos + hOffset;
	addObject(rearGeometry, params, pos, mright, true, CDataObject::eBound, 3);

	//Left rear wheel
	pos.x = -pos.x;
	addObject(rearGeometry, params, pos, mleft, true, CDataObject::eBound, 4);
}

void CCarViewer::reloadData()
{
	int texID = m_World->loadObject(
		m_Textures[0].filename, CParamList(), CDataObject::eMaterial);

	for(unsigned int i = 0; i < m_Objects.size(); i++)
	{
		for(unsigned int j = 0; j < m_Objects[i].parameters.size(); j++)
			if(m_Objects[i].parameters[j].name == "subset")
				m_Objects[i].parameters[j].value = texID;
	}

	CObjectViewer::reloadData();
}
