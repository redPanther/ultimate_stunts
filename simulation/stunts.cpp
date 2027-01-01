/***************************************************************************
                          stunts.cpp  -  Recognises stunts, and gives points for them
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

#include "translate.h"

#include "stunts.h"
#include "world.h"

#define MIN_JUMP_TIME 0.7 //s
#define LANDING_TIME 0.4 //s; without damage in this time, a landing is good
#define BAD_LANDING_ANGLE 0.9 //rad between the car and the ground
#define COMBO_TIME 4.0 //s between the stunts of a combination
#define MAX_COMBO 5
#define MIN_DRIFT_ANGLE 0.26 //rad
#define MIN_DRIFT_SPEED 9.0 //m/s
#define DRIFT_PAUSE 0.35 //s; shorter pauses don't end a drift, e.g. when changing direction
#define MIN_DRIFT_TIME 0.8 //s
#define TURN 6.2832

CString CStunts::getName(eType type)
{
	switch(type)
	{
		case CCar::SStunts::eJump: return _("Jump");
		case CCar::SStunts::eAirRoll: return _("Barrel roll");
		case CCar::SStunts::eFlip: return _("Flip");
		case CCar::SStunts::eSpin: return _("Air spin");
		case CCar::SStunts::eLoop: return _("Looping");
		case CCar::SStunts::eCorkscrew: return _("Corkscrew");
		case CCar::SStunts::eWallRide: return _("Wall ride");
		case CCar::SStunts::eDrift: return _("Drift");
		default: return "";
	}
}

void CStunts::reset()
{
	m_Trackers.assign(theWorld->getNumObjects(CDataObject::eMovingObject), STracker());
}

void CStunts::update()
{
	float now = theWorld->m_LastTime, dt = theWorld->m_Lastdt;
	if(theWorld->m_Paused || now <= 0.0 || m_Trackers.size() != theWorld->getNumObjects(CDataObject::eMovingObject)) return;

	for(unsigned int i = 0; i < m_Trackers.size(); i++)
	{
		CMovingObject *mo = theWorld->getMovingObject(i);
		if(mo->getType() != CMessageBuffer::car || mo->m_Ghost) continue;
		CCar *car = (CCar *)mo;
		STracker &t = m_Trackers[i];
		if(car->m_RuleStatus.state != CCarRuleStatus::eRacing)
		{
			t.pending.clear();
			car->m_Stunts.airTime = 0.0;
			continue;
		}

		//Start again after a reset to the road
		CVector moved = car->m_Position - t.lastPosition;
		t.lastPosition = car->m_Position;
		if(moved.abs() > 5.0 + 2.0 * dt * car->m_Velocity.abs())
		{
			t = STracker();
			t.lastPosition = car->m_Position;
			car->m_Stunts.combo = 0;
		}

		//Bad landings and collisions make the last stunt worthless
		float damage = car->m_RuleStatus.m_Damage - t.damage;
		t.damage = car->m_RuleStatus.m_Damage;
		bool collision = damage > 0.02;
		for(const CCollisionData &c : car->m_AllCollisions)
			if(c.getRadVel() > 8.0) collision = true;
		if(collision)
		{
			t.pending.clear();
			t.driftStart = -1.0;
			car->m_Stunts.combo = 0;
		}

		if(car->m_Flooded)
		{
			//It doesn't fly any more, and this was no landing
			t = STracker();
			t.lastPosition = car->m_Position;
			t.damage = car->m_RuleStatus.m_Damage;
			car->m_Stunts.airTime = 0.0;
			car->m_Stunts.driftPoints = 0.0;
			car->m_Stunts.combo = 0;
			continue;
		}

		//Rotation since the last update, around the axes of the car
		CVector rotation = dt * (car->m_OrientationMatrix.transpose() * car->m_AngularVelocity);

		updateAir(car, t, now, rotation);
		updateTilt(car, t, now, rotation);
		updateDrift(car, t, now);

		//One by one, so that the driver can read them
		if(!t.pending.empty() && !t.flying && now > t.landTime + LANDING_TIME && now > t.awardTime + 0.6)
		{
			award(car, t.pending[0], now);
			t.pending.erase(t.pending.begin());
			t.awardTime = now;
		}
	}
}

void CStunts::updateAir(CCar *car, STracker &t, float now, const CVector &rotation)
{
	bool flying = car->m_SimState == CCar::eFlying;
	if(flying && !t.flying)
	{
		t.flyStart = now;
		t.flyRotation = CVector(0, 0, 0);
	}
	if(flying) t.flyRotation += rotation;
	car->m_Stunts.airTime = flying ? now - t.flyStart : 0.0;

	if(!flying && t.flying)
	{
		t.landTime = now;
		float time = now - t.flyStart;
		if(car->m_LandingAngle > BAD_LANDING_ANGLE)
		{
			t.pending.clear();
			if(time > MIN_JUMP_TIME) car->m_Stunts.combo = 0;
		}
		else if(time > MIN_JUMP_TIME)
		{
			float good = car->m_LandingAngle < 0.2 ? 1.25 : 1.0;
			t.pending.push_back({CCar::SStunts::eJump, time, good * 150.0f * time * time, t.flyStart});

			//Almost a complete turn is enough
			float rolls = floorf(fabsf(t.flyRotation.z) / TURN + 0.2);
			float flips = floorf(fabsf(t.flyRotation.x) / TURN + 0.2);
			float spins = floorf(fabsf(t.flyRotation.y) / TURN + 0.2);
			if(rolls > 0.0) t.pending.push_back({CCar::SStunts::eAirRoll, rolls, 500.0f * rolls * rolls, t.flyStart});
			if(flips > 0.0) t.pending.push_back({CCar::SStunts::eFlip, flips, 800.0f * flips * flips, t.flyStart});
			if(spins > 0.0) t.pending.push_back({CCar::SStunts::eSpin, spins, 400.0f * spins * spins, t.flyStart});
		}
	}
	t.flying = flying;
}

//Driving on walls and upside down
void CStunts::updateTilt(CCar *car, STracker &t, float now, const CVector &rotation)
{
	float up = (car->m_OrientationMatrix * CVector(0, 1, 0)).y;
	bool tilted = t.tilted ? up < 0.9 : up < 0.75;
	if(t.flying && !t.tilted) tilted = false; //that is a jump

	if(tilted && !t.tilted)
	{
		t.tiltStart = now;
		t.tiltRotation = CVector(0, 0, 0);
		t.tiltUp = 1.0;
	}
	if(tilted) t.tiltRotation += rotation;
	if(up < t.tiltUp) t.tiltUp = up;

	if(!tilted && t.tilted && !t.flying)
	{
		float time = now - t.tiltStart;
		SStunt s = {CCar::SStunts::eNone, 1.0, 0.0, t.tiltStart};
		//The parts at the beginning and the end are missing
		if(t.tiltUp < -0.7 && t.tiltRotation.abs() > 0.65 * TURN)
		{
			bool loop = fabsf(t.tiltRotation.x) > fabsf(t.tiltRotation.z);
			s.type = loop ? CCar::SStunts::eLoop : CCar::SStunts::eCorkscrew;
			s.points = 400.0;
		}
		else if(time > 0.8 && t.tiltUp < 0.35 && car->m_Velocity.abs() > 8.0)
		{
			s.type = CCar::SStunts::eWallRide;
			s.value = time;
			s.points = 100.0 * time;
		}
		if(s.type != CCar::SStunts::eNone)
		{
			t.pending.push_back(s);
			t.landTime = now;
		}
	}
	t.tilted = tilted;
}

void CStunts::updateDrift(CCar *car, STracker &t, float now)
{
	float angle = fabsf(car->getSlipAngle()), speed = car->m_Velocity.abs();
	if(!t.flying && !t.tilted && angle > MIN_DRIFT_ANGLE && speed > MIN_DRIFT_SPEED)
	{
		if(t.driftStart < 0.0)
		{
			t.driftStart = now;
			t.driftPoints = t.driftAngle = 0.0;
		}
		t.driftPoints += 18.0 * angle * speed * theWorld->m_Lastdt;
		if(angle > t.driftAngle) t.driftAngle = angle;
		t.driftEnd = now;
	}
	car->m_Stunts.driftPoints = t.driftStart >= 0.0 && now > t.driftStart + 0.4 ? t.driftPoints : 0.0;

	if(t.driftStart >= 0.0 && now > t.driftEnd + DRIFT_PAUSE)
	{
		//Spinning around is not a drift
		if(t.driftEnd - t.driftStart > MIN_DRIFT_TIME && t.driftAngle < 1.4)
			award(car, {CCar::SStunts::eDrift, t.driftEnd - t.driftStart, t.driftPoints, t.driftStart}, now);
		t.driftStart = -1.0;
	}
}

void CStunts::award(CCar *car, const SStunt &stunt, float now)
{
	CCar::SStunts &s = car->m_Stunts;
	s.combo = s.combo > 0 && stunt.begin < s.lastTime + COMBO_TIME ? s.combo + 1 : 1;
	if(s.combo > MAX_COMBO) s.combo = MAX_COMBO;

	s.lastType = stunt.type;
	s.lastValue = stunt.value;
	s.lastPoints = 10 * int(0.1 * stunt.points * s.combo + 0.5);
	s.lastBegin = stunt.begin;
	s.lastTime = now;
	s.points += s.lastPoints;
	s.number++;
}
