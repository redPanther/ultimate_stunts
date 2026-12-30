/***************************************************************************
                          racestatus.cpp  -  Position in the race, wrong way, split times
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


#include "racestatus.h"
#include <algorithm>

#include "usmacros.h"
#include "world.h"

//Split times are given after every quarter of the track
#define NUM_SPLITS 4

#define MIN_JUMP_TIME 0.4 //s; not for every bump

#define WRONG_WAY_SPEED 5.0 //m/s
#define WRONG_WAY_TIME 1.5 //s; longer than the top of a looping takes

CVector CRaceStatus::tilePosition(const CTrack::CCheckpoint &c)
{
	return CVector(c.x * TILESIZE, c.y * VERTSIZE, c.z * TILESIZE);
}

void CRaceStatus::reset()
{
	STracker t;
	t.route = t.tile = 0;
	t.wrongTime = 0.0;
	t.numSplits = 0;
	m_Trackers.assign(theWorld->getNumObjects(CDataObject::eMovingObject), t);
}

void CRaceStatus::update()
{
	if(theWorld->m_Paused || theWorld->m_LastTime <= 0.0) return;
	if(m_Trackers.size() != theWorld->getNumObjects(CDataObject::eMovingObject)) return;

	for(unsigned int i = 0; i < m_Trackers.size(); i++)
	{
		CMovingObject *mo = theWorld->getMovingObject(i);
		if(mo->getType() == CMessageBuffer::car && !mo->m_Ghost) updateStatistics((CCar *)mo);
	}

	if(theWorld->getTrack()->m_Routes.empty() || theWorld->getTrack()->m_Routes[0].size() < 2) return;

	for(unsigned int i = 0; i < m_Trackers.size(); i++)
	{
		CMovingObject *mo = theWorld->getMovingObject(i);
		if(mo->getType() != CMessageBuffer::car || mo->m_Ghost) continue;
		updateProgress((CCar *)mo, m_Trackers[i]);
		updateSplits((CCar *)mo, m_Trackers[i]);
	}
	updatePlaces();
}

void CRaceStatus::updateStatistics(CCar *car)
{
	CCar::SRace &r = car->m_Race;
	if(car->m_RuleStatus.state == CCarRuleStatus::eCrashed && r.impactSpeed == 0.0f) r.impactSpeed = r.lastSpeed;
	if(car->m_RuleStatus.state != CCarRuleStatus::eRacing) return;

	const float speed = car->m_Velocity.abs(), dt = theWorld->m_Lastdt;
	r.lastSpeed = speed; //the accident has already changed the speed when we notice it
	r.topSpeed = std::max(r.topSpeed, speed);
	r.distance += dt * speed;
	if(car->m_SimState == CCar::eFlying)
	{
		if(r.airTime < MIN_JUMP_TIME && r.airTime + dt >= MIN_JUMP_TIME) r.numJumps++;
		r.airTime += dt;
	}
	else
		r.airTime = 0.0;
}

void CRaceStatus::updateProgress(CCar *car, STracker &t)
{
	const std::vector<CTrack::CRoute> &routes = theWorld->getTrack()->m_Routes;
	const CVector &pos = car->m_Position;

	CTrack::CCheckpoint here;
	here.x = (int)(0.5 + pos.x / TILESIZE);
	here.y = (int)(pos.y / VERTSIZE);
	if(pos.y < 0) here.y--;
	here.z = (int)(0.5 + pos.z / TILESIZE);

	//First look close to the last position, because the track can cross itself
	bool found = false;
	for(int distance = 0; distance <= 10 && !found; distance++)
		for(int sign = 1; sign >= -1 && !found; sign -= 2)
		{
			int tile = t.tile + sign * distance;
			if(tile >= 0 && tile < (int)routes[t.route].size() && routes[t.route][tile] == here)
			{
				t.tile = tile;
				found = true;
			}
		}
	for(unsigned int r = 0; r < routes.size() && !found; r++)
		for(unsigned int i = 0; i < routes[r].size() && !found; i++)
			if(routes[r][i] == here)
			{
				t.route = r;
				t.tile = i;
				found = true;
			}
	if(!found)
	{
		t.wrongTime = 0.0;
		car->m_Race.wrongWay = false;
		return;
	}

	const CTrack::CRoute &route = routes[t.route];
	int next = t.tile + 1 < (int)route.size() ? t.tile + 1 : t.tile;
	int previous = t.tile > 0 ? t.tile - 1 : 0;
	CVector direction = tilePosition(route[next]) - tilePosition(route[previous]);
	if(direction.abs2() < 1.0) return;
	direction = direction.normal();

	//Position on the main route, in tiles
	float along = (pos - tilePosition(route[t.tile])).dotProduct(direction) / TILESIZE;
	if(along > 0.5) along = 0.5;
	if(along < -0.5) along = -0.5;
	float progress = t.tile + along;
	if(t.route > 0)
	{
		float from = route.startRoute == 0 ? route.startTile : 0;
		float to = route.finishRoute == 0 ? route.finishTile : from;
		progress = from + (to - from) * progress / (route.size() - 1);
	}
	progress /= routes[0].size() - 1;
	car->m_Race.progress = progress < 0.0f ? 0.0f : (progress > 1.0f ? 1.0f : progress);

	//Reversing in the right direction is allowed
	CVector nose = car->m_OrientationMatrix * CVector(0, 0, -1);
	bool wrong = !theWorld->m_StuntMode && car->m_Velocity.dotProduct(direction) < -WRONG_WAY_SPEED && nose.dotProduct(direction) < -0.3;
	t.wrongTime = wrong ? t.wrongTime + theWorld->m_Lastdt : 0.0;
	car->m_Race.wrongWay = t.wrongTime > WRONG_WAY_TIME;
}

void CRaceStatus::updateSplits(CCar *car, STracker &t)
{
	if(t.numSplits + 1 >= NUM_SPLITS) return;
	float target = float(t.numSplits + 1) / NUM_SPLITS;

	//A big jump means that something is wrong, e.g. a crossing track
	if(car->m_Race.progress < target || car->m_Race.progress > target + 0.2) return;

	t.numSplits++;
	car->m_Race.split = t.numSplits;
	car->m_Race.splitTime = theWorld->m_LastTime - car->m_RuleStatus.startTime;
	car->m_Race.hasSplitDelta = car->m_HasGhostDelta;
	car->m_Race.splitDelta = car->m_GhostDelta;
}

bool CRaceStatus::isAhead(const CCar *a, const CCar *b)
{
	if(theWorld->m_StuntMode && a->m_Stunts.points != b->m_Stunts.points)
		return a->m_Stunts.points > b->m_Stunts.points;

	const CCarRuleStatus &sa = a->m_RuleStatus, &sb = b->m_RuleStatus;
	bool finishedA = sa.state == CCarRuleStatus::eFinished, finishedB = sb.state == CCarRuleStatus::eFinished;
	if(finishedA && finishedB)
		return sa.finishTime - sa.startTime + sa.penaltyTime < sb.finishTime - sb.startTime + sb.penaltyTime;
	if(finishedA != finishedB) return finishedA;

	bool wreckedA = sa.state == CCarRuleStatus::eCrashed, wreckedB = sb.state == CCarRuleStatus::eCrashed;
	if(wreckedA != wreckedB) return wreckedB;

	return a->m_Race.progress > b->m_Race.progress;
}

void CRaceStatus::updatePlaces()
{
	std::vector<CCar *> cars;
	for(unsigned int i = 0; i < m_Trackers.size(); i++)
	{
		CMovingObject *mo = theWorld->getMovingObject(i);
		if(mo->getType() == CMessageBuffer::car && !mo->m_Ghost) cars.push_back((CCar *)mo);
	}

	for(CCar *car : cars)
	{
		car->m_Race.numCars = cars.size();
		car->m_Race.place = 1;
		for(const CCar *other : cars)
			if(other != car && isAhead(other, car)) car->m_Race.place++;
	}
}
