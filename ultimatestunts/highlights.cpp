/***************************************************************************
                          highlights.cpp  -  Shows crashes and the best stunt in slow motion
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

#include <libintl.h>
#define _(String) gettext (String)

#include "ghost.h"
#include "highlights.h"
#include "stunts.h"
#include "world.h"

#define FRAME_TIME 0.015     //s between the recorded frames
#define RECORD_TIME 12.0     //s
#define MAX_STUNT_TIME 6.0   //s
#define MIN_STUNT_POINTS 300 //less isn't worth looking at

CHighlights::CHighlights()
{
	reset();
	m_Camera.setCameraMode(CGameCamera::UserDefined);
}

void CHighlights::reset()
{
	m_Frames.clear();
	m_Best.clear();
	m_Show.clear();
	m_BestPoints = 0;
	m_NumStunts = m_Driver = 0;
	m_CrashShown = m_BestShown = m_Playing = false;
	m_Time = 0.0;
	m_Speed = 1.0;
}

CHighlights::SFrame CHighlights::getFrame()
{
	SFrame ret;
	ret.time = theWorld->m_LastTime;
	for(unsigned int i=0; i < theWorld->getNumObjects(CDataObject::eMovingObject); i++)
	{
		const CCar *car = (const CCar *)theWorld->getMovingObject(i);
		SCarState s;
		s.position = car->m_Position;
		s.velocity = car->m_Velocity;
		s.orientation = car->m_OrientationMatrix;
		for(int w=0; w < 4; w++)
		{
			s.steering[w] = car->m_Wheel[w].m_DesiredSt;
			s.rotation[w] = car->m_Wheel[w].m_a;
			s.height[w] = car->m_Wheel[w].m_Height;
		}
		ret.cars.push_back(s);
	}
	return ret;
}

void CHighlights::setFrame(const SFrame &a, const SFrame &b, float f)
{
	for(unsigned int i=0; i < a.cars.size() && i < theWorld->getNumObjects(CDataObject::eMovingObject); i++)
	{
		CCar *car = (CCar *)theWorld->getMovingObject(i);
		const SCarState &sa = a.cars[i], &sb = b.cars[i];
		float g = (sa.position - sb.position).abs() < 5.0 ? f : 0.0; //not after a reset
		car->m_Position = (1.0-g) * sa.position + g * sb.position;
		car->m_Velocity = sa.velocity;
		car->m_OrientationMatrix = g > 0.0 ? mixOrientation(sa.orientation, sb.orientation, g) : sa.orientation;
		for(int w=0; w < 4; w++)
		{
			car->m_Wheel[w].m_DesiredSt = sa.steering[w];
			car->m_Wheel[w].m_a = sa.rotation[w];
			car->m_Wheel[w].m_Height = (1.0-g) * sa.height[w] + g * sb.height[w];
		}
		car->resetBodyPositions();
	}
}

CHighlights::tFrames CHighlights::cut(const tFrames &frames, float from, float to)
{
	tFrames ret;
	for(const SFrame &f : frames)
		if(f.time >= from && f.time <= to) ret.push_back(f);
	return ret;
}

bool CHighlights::record(const CCar *driver)
{
	float now = theWorld->m_LastTime;
	if(theWorld->m_Paused || now <= 0.0) return false;

	if(m_Frames.empty() || now > m_Frames.back().time + FRAME_TIME) m_Frames.push_back(getFrame());
	while(!m_Frames.empty() && m_Frames.front().time < now - RECORD_TIME) m_Frames.pop_front();
	m_Driver = driver->getMovObjID();

	const CCar::SStunts &s = driver->m_Stunts;
	if(s.number != m_NumStunts)
	{
		m_NumStunts = s.number;
		if(s.lastPoints >= MIN_STUNT_POINTS && s.lastPoints > m_BestPoints)
		{
			float from = s.lastBegin - 0.6;
			if(from < now - MAX_STUNT_TIME) from = now - MAX_STUNT_TIME;
			m_BestPoints = s.lastPoints;
			m_Best = cut(m_Frames, from, now);
			m_BestTitle = CStunts::getName(s.lastType) + "  " + CString(s.lastPoints);
		}
	}

	const CCarRuleStatus &status = driver->m_RuleStatus;
	if(status.state == CCarRuleStatus::eCrashed && !m_CrashShown && now > status.finishTime + 1.2)
	{
		m_CrashShown = true;
		m_Show = cut(m_Frames, status.finishTime - 1.6, now);
		m_Title = "";
		return m_Show.size() > 10;
	}
	if(status.state == CCarRuleStatus::eFinished && !m_BestShown && now > status.finishTime + 1.5)
	{
		m_BestShown = true;
		m_Show = m_Best;
		m_Title = m_BestTitle;
		return m_Show.size() > 10;
	}
	return false;
}

void CHighlights::begin()
{
	m_Backup = getFrame();
	m_Playing = true;
	m_Time = m_Show.front().time;

	//Not longer than some seconds, but always slower than the reality
	m_Speed = (m_Show.back().time - m_Show.front().time) / 7.0;
	if(m_Speed < 0.35) m_Speed = 0.35;
	if(m_Speed > 0.7) m_Speed = 0.7;

	placeCamera();
	play(0.0);
}

//Besides the place where it happens, with a free view on the car
void CHighlights::placeCamera()
{
	const CVector from = m_Show.front().cars[m_Driver].position, to = m_Show.back().cars[m_Driver].position;
	const CVector middle = m_Show[m_Show.size() / 2].cars[m_Driver].position;
	CVector direction = to - from;
	direction.y = 0.0;
	float length = direction.abs();
	if(length < 1.0) {direction = CVector(0,0,-1); length = 1.0;}
	direction = direction.normal();
	CVector side = direction.crossProduct(CVector(0,1,0));

	float bestScore = -1.0;
	for(float distance : {0.28f*length + 9.0f, 9.0f})
		for(float sign : {1.0f, -1.0f})
			for(float height : {2.5f, 7.0f})
			{
				CVector base = 0.5*(from + to) + sign * distance * side;
				base.y = middle.y + height;
				const CCollisionFace *ground = theWorld->m_Detector.getGroundFace(base);
				if(ground != nullptr && ground->nor.y > 0.3)
				{
					float y = (ground->d - ground->nor.x*base.x - ground->nor.z*base.z) / ground->nor.y;
					if(base.y < y + 1.5) base.y = y + 1.5;
				}

				//From how many places can the car be seen?
				float score = 0.0;
				for(int i=0; i <= 8; i++)
				{
					CVector car = m_Show[(m_Show.size()-1) * i / 8].cars[m_Driver].position + CVector(0, 1, 0);
					CVector view = car - base;
					float hit = theWorld->m_Detector.getLineDistance(base, view.normal());
					if(hit < 0.0 || hit > view.abs() - 0.5) score += 1.0;
				}
				if(score > bestScore)
				{
					bestScore = score;
					m_CameraFrom = base - 0.12 * length * direction;
					m_CameraTo   = base + 0.12 * length * direction;
				}
			}
}

bool CHighlights::play(float dt)
{
	m_Time += m_Speed * dt;
	if(m_Time >= m_Show.back().time) return false;

	unsigned int i = 0;
	while(i + 2 < m_Show.size() && m_Show[i+1].time <= m_Time) i++;
	const SFrame &a = m_Show[i], &b = m_Show[i+1];
	float f = b.time > a.time ? (m_Time - a.time) / (b.time - a.time) : 0.0;
	setFrame(a, b, f < 0.0 ? 0.0 : f > 1.0 ? 1.0 : f);

	float part = (m_Time - m_Show.front().time) / (m_Show.back().time - m_Show.front().time);
	CVector position = (1.0-part) * m_CameraFrom + part * m_CameraTo;
	CMatrix orientation;
	orientation.targetZ(position - theWorld->getMovingObject(m_Driver)->m_Position - CVector(0, 0.5, 0), true);
	m_Camera.setPosition(position);
	m_Camera.setOrientation(orientation);
	m_Camera.setTrackedObject(m_Driver);
	return true;
}

void CHighlights::end()
{
	setFrame(m_Backup, m_Backup, 0.0);
	m_Show.clear();
	m_Playing = false;
}
