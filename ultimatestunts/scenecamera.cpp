/***************************************************************************
                          scenecamera.cpp  -  Views of cars and tracks for the demo and the menus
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

#include "car.h"
#include "scenecamera.h"
#include "usmacros.h"
#include "world.h"

void CSceneCamera::lookAt(const CVector &from, const CVector &to)
{
	m_Position = from;
	m_Orientation.targetZ(from - to, true);
}

void CSceneCamera::viewFromBehind(const CCar &car, float time)
{
	//A bit of movement, as if somebody holds the camera
	CVector forward = car.m_OrientationMatrix * CVector(0, 0, -1), right = car.m_OrientationMatrix * CVector(1, 0, 0);
	CVector from = car.m_Position - 9.6 * forward + (0.55 * sinf(0.31 * time)) * right + CVector(0, 2.2 + 0.12 * sinf(0.43 * time), 0);
	lookAt(from, car.m_Position + 14.0 * forward + CVector(0, 0.15, 0));
	setFieldOfView(0.36);
}

void CSceneCamera::viewTrack(float time, float ratio, float shiftX, float shiftY)
{
	CVector low(1e6, 0, 1e6), high(-1e6, 0, -1e6);
	for(const CTrack::CRoute &route : theWorld->getTrack()->m_Routes)
		for(const CTrack::CCheckpoint &c : route)
		{
			low = CVector(std::min(low.x, float(c.x)), 0, std::min(low.z, float(c.z)));
			high = CVector(std::max(high.x, float(c.x)), 0, std::max(high.z, float(c.z)));
		}
	CVector middle = 0.5 * TILESIZE * (low + high);
	float sizeX = TILESIZE * (high.x - low.x + 2.0), sizeZ = TILESIZE * (high.z - low.z + 2.0);

	//Swinging around the view that shows the longest side from left to right
	float angle = 0.5 * sinf(0.12 * time) + (sizeZ > sizeX ? 0.5 * M_PI : 0.0), height = 0.75;
	float width = fabsf(cosf(angle)) * sizeX + fabsf(sinf(angle)) * sizeZ;
	float depth = fabsf(sinf(angle)) * sizeX + fabsf(cosf(angle)) * sizeZ;
	const float view = 0.30;
	setFieldOfView(view);
	float roomX = view * ratio * (1.0 - fabsf(shiftX)), roomY = view * (1.0 - fabsf(shiftY));
	float distance = std::max(0.5f * width / roomX, 0.5f * depth * sinf(height) / roomY) + 0.52 * depth * cosf(height);

	CVector back(sinf(angle) * cosf(height), sinf(height), cosf(angle) * cosf(height));
	CVector right(cosf(angle), 0, -sinf(angle)), up = back.crossProduct(right);
	CVector target = middle - (distance * view * ratio * shiftX) * right - (distance * view * shiftY) * up;
	lookAt(target + distance * back, target);
}

const CCar &CDemoCamera::getCar() const
{
	return *(const CCar *)theWorld->getMovingObject(m_Id);
}

void CDemoCamera::start()
{
	setCameraMode(UserDefined);
	setTrackedObject(0);
	m_Line.clear();
	m_Line.create();
	m_Shot = eGrid;
	m_ShotTime = 0.0;
	m_ShotLength = 5.2;
}

bool CDemoCamera::canSee(const CVector &from, const CVector &to)
{
	CVector view = to - from;
	float hit = theWorld->m_Detector.getLineDistance(from, view.normal());
	return hit < 0.0 || hit > view.abs() - 0.5;
}

//Beside the road, where the car will be in a few seconds
bool CDemoCamera::findRoadside()
{
	const CCar &car = getCar();
	unsigned int pos = 0;
	m_Line.updatePosition(pos, car.m_Position);
	float speed = std::clamp(car.m_Velocity.abs(), 15.0f, 70.0f);
	unsigned int there = m_Line.getAhead(pos, 2.6 * speed);
	if(there + 2 >= m_Line.size()) return false;

	CVector direction = m_Line.getDirection(there), side = direction.crossProduct(CVector(0, 1, 0));
	float best = 0.0;
	for(float distance : {7.5f, 11.0f})
		for(float sign : {m_Sign, -m_Sign})
			for(float height : {1.4f, 3.5f, 7.0f})
			{
				CVector place = m_Line[there].pos + sign * distance * side + CVector(0, height, 0);
				const CCollisionFace *ground = theWorld->m_Detector.getGroundFace(place);
				if(ground == nullptr || ground->nor.y < 0.3) continue;
				float y = (ground->d - ground->nor.x * place.x - ground->nor.z * place.z) / ground->nor.y;
				place.y = std::max(place.y, y + 1.2f);

				float score = 0.0;
				for(int i = 0; i <= 8; i++)
				{
					unsigned int p = pos + (there - pos) * i / 6;
					if(p < m_Line.size() && canSee(place, m_Line[p].pos + CVector(0, 1, 0))) score += 1.0;
				}
				if(score > best)
				{
					best = score;
					m_Place = place;
				}
			}
	return best >= 6.0;
}

void CDemoCamera::nextShot()
{
	//Somebody who still drives, preferably another one
	unsigned int number = theWorld->getNumObjects(CDataObject::eMovingObject);
	unsigned int first = rand() % number;
	for(unsigned int i = 0; i < number; i++)
	{
		const CCar *car = (const CCar *)theWorld->getMovingObject((first + i) % number);
		if(car->m_Ghost || car->m_RuleStatus.state != CCarRuleStatus::eRacing || car->m_Velocity.abs() < 6.0) continue;
		m_Id = car->getMovObjID();
		break;
	}

	m_Sign = rand() % 2 == 0 ? 1.0 : -1.0;
	m_ShotTime = m_SlowTime = 0.0;
	m_ShotLength = 4.5 + 0.01 * (rand() % 200);
	eShot last = m_Shot;
	do m_Shot = eShot(eRoadside + rand() % (eNumShots - eRoadside));
	while(m_Shot == last && m_Shot != eRoadside);

	const CCar &car = getCar();
	if(m_Shot == eRoadside)
	{
		if(findRoadside()) m_ShotLength = 7.0;
		else m_Shot = eChase;
	}
	//Not in a tunnel
	if(m_Shot == eHelicopter && !canSee(car.m_Position + CVector(0, 25, 0), car.m_Position + CVector(0, 1.5, 0))) m_Shot = eFront;
}

void CDemoCamera::update()
{
	float dt = theWorld->m_Lastdt;
	m_ShotTime += dt;
	const CVector up(0, 1, 0);

	if(m_Shot != eGrid)
	{
		m_SlowTime = getCar().m_Velocity.abs() < 4.0 ? m_SlowTime + dt : 0.0;
		if(m_SlowTime > 1.5) m_ShotTime = m_ShotLength;
	}
	if(m_ShotTime >= m_ShotLength) nextShot();

	const CCar &car = getCar();
	const CMatrix &o = car.m_OrientationMatrix;
	CVector middle = car.m_Position + CVector(0, 0.4, 0), from, to = middle;
	float view = 0.30;
	switch(m_Shot)
	{
		case eGrid:
		{
			float f = std::min(1.0f, m_ShotTime / m_ShotLength);
			f = f * f * (3.0 - 2.0 * f);
			float angle = 1.9 * (1.0 - f) + 0.35, distance = 75.0 * (1.0 - f) + 9.0;
			from = o * CVector(distance * sinf(angle), 0, -distance * cosf(angle));
			from.y = 34.0 * (1.0 - f) + 1.3;
			from += car.m_Position;
			break;
		}
		case eRoadside:
		{
			from = m_Place;
			float distance = (middle - from).abs();
			view = std::clamp(4.6f / distance, 0.05f, 0.34f); //zoom
			//The car has passed
			if((middle - from).dotProduct(car.m_Velocity) > 0.0 && distance > 45.0) m_ShotTime = m_ShotLength;
			break;
		}
		case eHelicopter:
		{
			float angle = m_Sign * (0.6 + 0.22 * m_ShotTime);
			from = car.m_Position + CVector(20.0 * sinf(angle), 9.0, 20.0 * cosf(angle));
			break;
		}
		case eFront:
			from = car.m_Position + o * CVector(1.9 * m_Sign, 0.75, -7.0);
			break;
		default:
			from = car.m_Position + o * CVector(0.8 * m_Sign, 1.3, 7.5);
			to = car.m_Position + o * CVector(0, 0.9, 0);
	}

	//Something is between the car and the camera
	if(m_Shot != eGrid && m_Shot != eRoadside)
	{
		CVector direction = from - middle;
		float length = direction.abs(), hit = theWorld->m_Detector.getLineDistance(middle + CVector(0, 0.6, 0), direction.normal());
		if(hit > 0.0 && hit < length + 1.0) from = middle + (std::max(3.5f, hit - 1.0f) / length) * direction + CVector(0, 0.6, 0);
	}

	//Smooth movement; a new picture starts at the right place
	bool moving = m_Shot == eHelicopter || m_Shot == eFront || m_Shot == eChase;
	if(moving && m_ShotTime > dt)
	{
		CVector predicted = m_Position + dt * car.m_Velocity;
		from = predicted + (1.0f - expf(-7.0f * dt)) * (from - predicted);
	}
	m_Velocity = moving ? car.m_Velocity : CVector();
	lookAt(from, to);
	setFieldOfView(view);
}
