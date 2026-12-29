/***************************************************************************
                          ghost.cpp  -  Racing against your own best time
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

#include "signpost.h"
#include "world.h"

#define ROAD_DISTANCE 9.0 //m, from the middle; a bit more than half of the road
#define LOST_TIME 0.8 //s; not for every slide
#define FOUND_TIME 0.6 //s
#define FADE_TIME 0.35 //s
#define MARK_DISTANCE 8.0 //m
#define NUM_MARKS 9

void CSignpost::reset()
{
	*this = CSignpost();
}

void CSignpost::update(const CCar &car)
{
	if(!m_Ready)
	{
		m_Ready = true;
		m_LastTime = theWorld->m_LastTime;
		m_Routes.create();
	}
	const float dt = std::clamp(theWorld->m_LastTime - m_LastTime, 0.0f, 0.1f);
	m_LastTime = theWorld->m_LastTime;
	if(!m_Routes.isCreated()) return;
	m_Routes.update(car, car.m_DesiredSteering);

	const CRouteFinder::SRoute &r = m_Routes.getRoute();
	const CVector nose = car.m_OrientationMatrix * CVector(0, 0, -1), up = car.m_OrientationMatrix * CVector(0, 1, 0);
	CVector away = car.m_Position - r.line[r.pos].pos;
	const bool special = r.line[r.pos].piece != SLinePoint::eNormal || up.y < 0.6 || std::fabs(away.y) > 4.0; //loopings, jumps etc.
	away.y = 0.0;
	const float right = nose.dotProduct(r.line.getDirection(r.pos));

	const bool lost = !special && (right < -0.2 || away.abs() > ROAD_DISTANCE);
	const bool found = right > 0.7 && away.abs() < ROAD_DISTANCE;
	m_LostTime = lost ? m_LostTime + dt : 0.0;
	m_FoundTime = found ? m_FoundTime + dt : 0.0;

	//In a stunt game, everybody goes where he wants to
	const bool racing = car.m_RuleStatus.state == CCarRuleStatus::eRacing && !theWorld->m_StuntMode;
	if(m_LostTime > LOST_TIME || car.m_Race.wrongWay) m_Visible = true;
	if(m_FoundTime > FOUND_TIME || !racing) m_Visible = false;

	m_Strength = std::clamp(m_Strength + (m_Visible ? dt : -dt) / float(FADE_TIME), 0.0f, 1.0f);
	m_Marks.clear();
	if(m_Strength > 0.0) findWay(car);
}

void CSignpost::findWay(const CCar &car)
{
	const CRouteFinder::SRoute &r = m_Routes.getRoute();
	CVector away = car.m_Position - r.line[r.pos].pos;
	away.y = 0.0;

	//First back to the road, then along it
	m_Target = r.line[r.line.getAhead(r.pos, std::max(8.0f, 22.0f - away.abs()))].pos;

	for(int i = 0; i < NUM_MARKS; i++)
	{
		const unsigned int pos = r.line.getAhead(r.pos, MARK_DISTANCE * (i + 1));
		if(r.line[pos].piece != SLinePoint::eNormal || pos + 1 >= r.line.size()) break;
		const CCollisionFace *ground = theWorld->m_Detector.getGroundFace(r.line[pos].pos + CVector(0, 1.0, 0));
		if(ground == nullptr || ground->isWater || ground->nor.y < 0.3) continue;

		SMark m;
		m.normal = ground->nor;
		m.position = r.line[pos].pos;
		m.position.y = (ground->d - ground->nor.x * m.position.x - ground->nor.z * m.position.z) / ground->nor.y;
		if(std::fabs(m.position.y - r.line[pos].pos.y) > 2.0) continue;
		m.direction = r.line.getDirection(pos);
		m.direction -= m.direction.dotProduct(m.normal) * m.normal;
		m.direction = m.direction.normal();
		m_Marks.push_back(m);
	}
}
