/***************************************************************************
                          rearlights.cpp  -  Rear and brake lights of the cars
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

#include "usgl.h"

#include <algorithm>
#include <cmath>

#include "camera.h"
#include "car.h"
#include "glbfile.h"
#include "rearlights.h"
#include "sceneshader.h"
#include "world.h"

static const float NIGHT_BRIGHTNESS = 0.3; //when the driver doesn't brake

float CRearLights::getBrightness(const CCar *car, bool night)
{
	if(car->m_Ghost || car->m_RuleStatus.state == CCarRuleStatus::eCrashed) return 0.0;
	return std::max(car->m_BrakeLight, night ? NIGHT_BRIGHTNESS : 0.0f);
}

const CRearLights::SLights &CRearLights::getLights(const CCar *car)
{
	auto known = m_Cars.find(car->getFilename());
	if(known != m_Cars.end()) return known->second;
	SLights &ret = m_Cars[car->getFilename()];

	//Names of parts, separated by semicolons
	std::vector<CString> names;
	for(CString rest = car->m_RearLamps.parts; rest != "";)
	{
		int pos = rest.inStr(';');
		names.push_back((pos < 0 ? rest : rest.mid(0, pos)).Trim());
		rest = pos < 0 ? CString("") : rest.mid(pos + 1);
	}

	CGLBFile file;
	const CDataObject *body = theWorld->getObject(CDataObject::eBound, car->m_Bodies[0].m_Body);
	if(!names.empty() && file.load(body->getFilename()))
		for(const CGLBFile::SPrimitive &p : file.m_Primitives)
		{
			if((p.material.LODs & 1) == 0 || std::find(names.begin(), names.end(), p.Name) == names.end()) continue;
			for(unsigned int i : p.index)
			{
				ret.vertices.push_back(p.vertex[i].pos);
				ret.normals.push_back(p.vertex[i].nor);
			}
		}

	const CVector &pos = car->m_RearLamps.pos;
	if(ret.vertices.empty() && pos.z > 0.0)
		for(float side : {1.0, -1.0})
		{
			const int steps = 14;
			CVector center(side * pos.x, pos.y, pos.z);
			for(int i = 0; i < steps; i++)
			{
				ret.vertices.push_back(center);
				for(int j : {i, i + 1})
				{
					float a = 2.0 * M_PI * j / steps;
					ret.vertices.push_back(center + car->m_RearLamps.radius * CVector(cosf(a), sinf(a), 0.0));
				}
			}
			if(pos.x < 0.01) break; //only one, in the middle
		}
	ret.normals.resize(ret.vertices.size(), CVector(0, 0, 1));

	const bool middle = std::all_of(ret.vertices.begin(), ret.vertices.end(), [](const CVector &v)
		{ return fabsf(v.x) < 0.25; });
	for(float side : {1.0, -1.0})
	{
		CVector low(1e6, 1e6, 1e6), high(-1e6, -1e6, -1e6);
		for(const CVector &v : ret.vertices)
		{
			if(!middle && side * v.x < 0.0) continue;
			low = CVector(std::min(low.x, v.x), std::min(low.y, v.y), std::min(low.z, v.z));
			high = CVector(std::max(high.x, v.x), std::max(high.y, v.y), std::max(high.z, v.z));
		}
		if(low.x > high.x) continue;
		ret.centers.push_back(CVector(0.5 * (low.x + high.x), 0.5 * (low.y + high.y), high.z));
		ret.size = std::clamp(0.5f * (high.y - low.y), 0.04f, 0.15f);
		if(middle) break;
	}
	return ret;
}

void CRearLights::drawLights(const CCar *car, bool night)
{
	const float brightness = getBrightness(car, night);
	if(brightness < 0.02) return;
	const SLights &lights = getLights(car);
	if(lights.vertices.empty()) return;

	glPushAttrib(GL_ENABLE_BIT | GL_LIGHTING_BIT | GL_CURRENT_BIT | GL_TEXTURE_BIT | GL_POLYGON_BIT);
	glEnable(GL_POLYGON_OFFSET_FILL);
	glPolygonOffset(-1.0, -4.0);
	glDisable(GL_CULL_FACE); //some models have these parts inside out
	glDisable(GL_TEXTURE_2D);
	if(CSceneShader::getActive() != nullptr) CSceneShader::getActive()->setTextured(false);

	//Very bright lights look lighter, and so they can also be seen on a red car
	const float red[] = {1.0, 0.05f + 0.09f * brightness, 0.03f + 0.07f * brightness, 1.0}, black[] = {0.0, 0.0, 0.0, 1.0};
	const float light = 0.2 + 1.5 * brightness, emission[] = {light, light, light, 1.0};
	const float glowing[] = {red[0] * light, red[1] * light, red[2] * light, 1.0};
	glMaterialfv(GL_FRONT_AND_BACK, GL_AMBIENT_AND_DIFFUSE, red);
	glMaterialfv(GL_FRONT_AND_BACK, GL_SPECULAR, black);
	//The shader multiplies it with the color
	glMaterialfv(GL_FRONT_AND_BACK, GL_EMISSION, CSceneShader::getActive() != nullptr ? emission : glowing);
	glColor3f(red[0], red[1], red[2]);

	glBegin(GL_TRIANGLES);
	for(unsigned int i = 0; i < lights.vertices.size(); i++)
	{
		const CVector &v = lights.vertices[i], &n = lights.normals[i];
		glNormal3f(n.x, n.y, n.z);
		glVertex3f(v.x, v.y, v.z);
	}
	glEnd();
	glPopAttrib();
}

void CRearLights::drawGlow(const CCar *car, bool night, const CCamera &camera)
{
	const int steps = 16;
	const float brightness = getBrightness(car, night);
	if(brightness < 0.02) return;

	const CBody &body = car->m_Bodies[0];
	const CVector right = camera.getOrientation() * CVector(1, 0, 0), up = camera.getOrientation() * CVector(0, 1, 0);
	const CVector back = body.m_OrientationMatrix * CVector(0, 0, 1);
	const SLights &lights = getLights(car);

	glPushAttrib(GL_ENABLE_BIT | GL_CURRENT_BIT | GL_DEPTH_BUFFER_BIT | GL_COLOR_BUFFER_BIT);
	glDisable(GL_LIGHTING);
	glDisable(GL_FOG);
	glDisable(GL_CULL_FACE);
	glEnable(GL_BLEND);
	glBlendFunc(GL_SRC_ALPHA, GL_ONE);
	glDepthMask(GL_FALSE);
	glBindTexture(GL_TEXTURE_2D, 0); //no texture

	for(const CVector &c : lights.centers)
	{
		CVector position = body.m_Position + body.m_OrientationMatrix * c;
		CVector toCamera = camera.getPosition() - position;
		float distance = toCamera.abs();
		if(distance < 0.5 || distance > 600.0) continue;
		toCamera /= distance;
		float facing = toCamera.dotProduct(back);
		if(facing < 0.05) continue;

		//It doesn't get smaller as fast as the car
		CVector center = position + 0.12 * toCamera;
		float size = 2.0 * lights.size + (0.12 + 0.006 * distance) * brightness;
		float alpha = (night ? 0.60 : 0.55) * brightness * std::min(1.0f, 2.0f * facing);
		glBegin(GL_TRIANGLE_FAN);
		glColor4f(1.0, 0.18, 0.12, alpha);
		glVertex3f(center.x, center.y, center.z);
		glColor4f(1.0, 0.10, 0.04, 0.0);
		for(int k = 0; k <= steps; k++)
		{
			float a = 2.0 * M_PI * k / steps;
			CVector p = center + size * (cosf(a) * right + sinf(a) * up);
			glVertex3f(p.x, p.y, p.z);
		}
		glEnd();
	}
	glPopAttrib();
}
