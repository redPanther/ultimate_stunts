/***************************************************************************
                          raceeffects.cpp  -  Skid marks, sparks and dents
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
#include <cstdlib>

#include "raceeffects.h"
#include "world.h"

#define MAX_MARKS 4000
#define MIN_SKID 0.25 //skid volume that leaves a mark
#define MARK_LENGTH 0.4 //m
#define MARK_WIDTH 0.11 //m, half of it
#define MAX_SPARKS 300
#define MAX_DROPS 900
#define SOFT_ROLL 4.0 //rolling resistance of grass, sand and dirt

CRaceEffects::CRaceEffects()
{
	m_NextMark = 0;
}

float CRaceEffects::random()
{
	return 2.0 * rand() / RAND_MAX - 1.0;
}

void CRaceEffects::reset()
{
	m_Marks.clear();
	m_NextMark = 0;
	m_Sparks.clear();
	m_Drops.clear();

	SCarState state;
	for(int i = 0; i < 4; i++) state.wheels[i].active = false;
	state.damage = 0.0;
	m_Cars.assign(theWorld->getNumObjects(CDataObject::eMovingObject), state);
}

void CRaceEffects::goBack(float time)
{
	//In the order of their age, so that the oldest ones are replaced first
	std::sort(m_Marks.begin(), m_Marks.end(), [](const SMark &a, const SMark &b)
		{ return a.time < b.time; });
	while(!m_Marks.empty() && m_Marks.back().time > time) m_Marks.pop_back();
	m_NextMark = 0;
	m_Sparks.clear();
	m_Drops.clear();

	for(unsigned int i = 0; i < m_Cars.size() && i < theWorld->getNumObjects(CDataObject::eMovingObject); i++)
	{
		const CMovingObject *mo = theWorld->getMovingObject(i);
		if(mo->getType() != CMessageBuffer::car) continue;
		SCarState &state = m_Cars[i];
		for(SWheelTrack &w : state.wheels) w.active = false;
		state.inWater = theWorld->m_Detector.getWaterDepth(mo->m_Position) > 0.0;
		state.waterFill = ((const CCar *)mo)->m_WaterFill;
		state.damage = ((const CCar *)mo)->m_RuleStatus.m_Damage;
		for(unsigned int d = state.dents.size(); d-- > 0;)
		{
			if(state.dentDamage[d] <= state.damage) continue;
			state.dents.erase(state.dents.begin() + d);
			state.dentDamage.erase(state.dentDamage.begin() + d);
		}
	}
}

const std::vector<CSceneShader::SDent> &CRaceEffects::getDents(unsigned int movObj) const
{
	static const std::vector<CSceneShader::SDent> none;
	return movObj < m_Cars.size() ? m_Cars[movObj].dents : none;
}

void CRaceEffects::update(bool showEffects)
{
	if(theWorld->m_Paused) return;

	for(unsigned int i = 0; i < m_Cars.size() && i < theWorld->getNumObjects(CDataObject::eMovingObject); i++)
	{
		const CMovingObject *mo = theWorld->getMovingObject(i);
		if(mo->getType() != CMessageBuffer::car || mo->m_Ghost) continue;
		const CCar *car = (const CCar *)mo;
		updateWaterFill(car, m_Cars[i]);
		if(!showEffects) continue;
		updateSkidMarks(car, m_Cars[i]);
		updateSparks(car);
		updateWater(car, m_Cars[i]);
		updateDents(car, m_Cars[i]);
	}

	for(std::vector<SSpark> *list : {&m_Sparks, &m_Drops}) fly(*list);
}

void CRaceEffects::fly(std::vector<SSpark> &list)
{
	const float dt = theWorld->m_Lastdt;
	for(unsigned int i = 0; i < list.size();)
	{
		SSpark &s = list[i];
		s.age += dt;
		if(s.age > s.life)
		{
			s = list.back();
			list.pop_back();
			continue;
		}
		s.velocity += dt * CVector(0.0, -9.81, 0.0);
		s.position += dt * s.velocity;
		i++;
	}
}

/*
----------------------------------------
   SKID MARKS
----------------------------------------
*/

void CRaceEffects::updateSkidMarks(const CCar *car, SCarState &state)
{
	for(int i = 0; i < 4; i++)
	{
		SWheelTrack &track = state.wheels[i];
		float skid = car->m_Wheel[i].m_SkidVolume;
		if(skid < MIN_SKID || car->m_Velocity.abs2() < 1.0)
		{
			track.active = false;
			continue;
		}

		const CVector &wheel = car->m_Bodies[i + 1].m_Position;
		const CCollisionFace *ground = theWorld->m_Detector.getGroundFace(wheel);
		if(ground == nullptr || ground->isWater)
		{
			track.active = false;
			continue;
		}

		//The contact point; not when the wheel is in the air
		float height = wheel.dotProduct(ground->nor) - ground->d;
		if(height > car->m_Wheel[i].m_Radius + 0.15)
		{
			track.active = false;
			continue;
		}
		CVector contact = wheel - (height - 0.015) * ground->nor;

		CVector side = car->m_Velocity.crossProduct(ground->nor);
		if(side.abs2() < 0.01) continue;
		side = MARK_WIDTH * side.normal();

		float strength = (skid - MIN_SKID) / (1.0 - MIN_SKID);
		if(strength > 1.0) strength = 1.0;
		strength = 0.25 + 0.5 * strength;

		if(!track.active)
		{
			track.active = true;
			track.left = contact - side;
			track.right = contact + side;
			track.strength = 0.0; //fades in
			continue;
		}

		float distance = (contact - 0.5 * (track.left + track.right)).abs();
		if(distance < MARK_LENGTH) continue;

		if(distance < 8.0) //otherwise the car has been moved
		{
			SMark mark;
			mark.corners[0] = track.left;
			mark.corners[1] = track.right;
			mark.corners[2] = contact + side;
			mark.corners[3] = contact - side;
			mark.strength[0] = track.strength;
			mark.strength[1] = strength;
			mark.time = theWorld->m_LastTime;
			mark.soft = ground->material != nullptr && ground->material->m_Roll > SOFT_ROLL;
			if(m_Marks.size() < MAX_MARKS)
				m_Marks.push_back(mark);
			else
			{
				m_Marks[m_NextMark] = mark;
				m_NextMark = (m_NextMark + 1) % MAX_MARKS;
			}
		}
		track.left = contact - side;
		track.right = contact + side;
		track.strength = strength;
	}
}

void CRaceEffects::drawSkidMarks(const CVector &camera, float maxDistance) const
{
	if(m_Marks.empty()) return;

	glPushAttrib(GL_ENABLE_BIT | GL_CURRENT_BIT | GL_DEPTH_BUFFER_BIT | GL_COLOR_BUFFER_BIT | GL_POLYGON_BIT);
	glDisable(GL_LIGHTING);
	glDisable(GL_CULL_FACE);
	glDisable(GL_FOG); //they fade out below
	glEnable(GL_BLEND);
	glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
	glDepthMask(GL_FALSE);
	glEnable(GL_POLYGON_OFFSET_FILL);
	glPolygonOffset(-2.0, -4.0);
	glBindTexture(GL_TEXTURE_2D, 0); //no texture

	const bool winter = theWorld->getTrack()->m_Environment.m_Winter;
	if(maxDistance > 150.0) maxDistance = 150.0;
	glBegin(GL_QUADS);
	for(const SMark &mark : m_Marks)
	{
		float distance = (mark.corners[0] - camera).abs();
		if(distance > maxDistance) continue;
		float visible = 1.0 - distance / maxDistance;

		//Earth on grass, pressed snow in winter, rubber on the road
		const CVector color = !mark.soft ? CVector(0.02, 0.02, 0.02) : (winter ? CVector(0.42, 0.47, 0.56) : CVector(0.09, 0.07, 0.04));
		const float r = color.x, g = color.y, b = color.z;
		glColor4f(r, g, b, visible * mark.strength[0]);
		glVertex3f(mark.corners[0].x, mark.corners[0].y, mark.corners[0].z);
		glVertex3f(mark.corners[1].x, mark.corners[1].y, mark.corners[1].z);
		glColor4f(r, g, b, visible * mark.strength[1]);
		glVertex3f(mark.corners[2].x, mark.corners[2].y, mark.corners[2].z);
		glVertex3f(mark.corners[3].x, mark.corners[3].y, mark.corners[3].z);
	}
	glEnd();
	glPopAttrib();
}

/*
----------------------------------------
   SPARKS
----------------------------------------
*/

void CRaceEffects::updateSparks(const CCar *car)
{
	//Only the hardest collision of this frame
	const CCollisionData *worst = nullptr;
	float speed = 0.0;
	for(const CCollisionData &c : car->m_AllCollisions)
	{
		float v = c.getRadVel() + 0.35 * c.getTangVel();
		if(v > speed)
		{
			speed = v;
			worst = &c;
		}
	}
	if(speed < 4.0) return;

	int number = int(2.5 * speed);
	if(number > 90) number = 90;
	for(int i = 0; i < number && m_Sparks.size() < MAX_SPARKS; i++)
	{
		SSpark s;
		s.position = worst->pos + 0.3 * CVector(random(), random(), random());
		s.velocity = 0.5 * car->m_Velocity + (1.0 + 0.12 * speed) * (CVector(1.4 * random(), 1.1 + random(), 1.4 * random()) + 0.7 * worst->nor);
		s.age = 0.0;
		s.life = 0.7 + 0.35 * random();
		m_Sparks.push_back(s);
	}
}

void CRaceEffects::drawSparks() const
{
	if(m_Sparks.empty()) return;

	glPushAttrib(GL_ENABLE_BIT | GL_CURRENT_BIT | GL_DEPTH_BUFFER_BIT | GL_COLOR_BUFFER_BIT | GL_LINE_BIT);
	glDisable(GL_LIGHTING);
	glDisable(GL_FOG);
	glEnable(GL_BLEND);
	glBlendFunc(GL_SRC_ALPHA, GL_ONE);
	glDepthMask(GL_FALSE);
	glLineWidth(2.0);
	glBindTexture(GL_TEXTURE_2D, 0); //no texture

	glBegin(GL_LINES);
	for(const SSpark &s : m_Sparks)
	{
		//From white to red while cooling down
		float heat = 1.0 - s.age / s.life;
		CVector tail = s.position - 0.045 * s.velocity;
		glColor4f(1.0, 0.35 + 0.6 * heat, 0.1 + 0.6 * heat * heat, 0.3 + 0.7 * heat);
		glVertex3f(s.position.x, s.position.y, s.position.z);
		glColor4f(1.0, 0.4, 0.1, 0.0);
		glVertex3f(tail.x, tail.y, tail.z);
	}
	glEnd();
	glPopAttrib();
}

/*
----------------------------------------
   WATER
----------------------------------------
*/

void CRaceEffects::updateWaterFill(const CCar *car, SCarState &state)
{
	//Like in CRuleControl::updateWater
	const float depth = theWorld->m_Detector.getWaterDepth(car->m_Position);
	if(depth < (state.waterFill > 0.0 ? 0.4 : 1.0)) state.waterFill = 0.0;
	else state.waterFill = std::min<float>(1.0, state.waterFill + theWorld->m_Lastdt / WATER_FILL_TIME);
}

void CRaceEffects::updateWater(const CCar *car, SCarState &state)
{
	const float depth = theWorld->m_Detector.getWaterDepth(car->m_Position);
	const bool before = state.inWater;
	//The waves must not make it splash again and again
	state.inWater = depth > (before ? -1.0 : 0.0);
	if(!state.inWater || before) return;

	const CVector &v = car->m_Velocity;
	const float speed = std::min<float>(v.abs(), 40.0);
	const CVector surface = car->m_Position + CVector(0.0, depth, 0.0);
	const int number = std::min(60 + int(10.0 * speed), MAX_DROPS - int(m_Drops.size()));
	for(int i = 0; i < number; i++)
	{
		//A crown around the car, and what its movement takes along
		const float angle = M_PI * random(), ring = 1.5 + 0.9 * random();
		const CVector out(std::cos(angle), 0.0, std::sin(angle));
		SSpark s;
		s.position = surface + ring * out;
		s.velocity = (1.5 + 0.09 * speed * (1.0 + random())) * out + CVector(0.3 * v.x, 3.5 + 0.14 * speed * (1.0 + random()) + 1.5 * random(), 0.3 * v.z);
		s.age = 0.0;
		s.life = 2.0 * s.velocity.y / 9.81; //until it is back at the surface
		if(s.life > 0.1) m_Drops.push_back(s);
	}
}

void CRaceEffects::drawDrops() const
{
	if(m_Drops.empty()) return;

	glPushAttrib(GL_ENABLE_BIT | GL_CURRENT_BIT | GL_DEPTH_BUFFER_BIT | GL_COLOR_BUFFER_BIT | GL_LINE_BIT);
	glDisable(GL_LIGHTING);
	glDisable(GL_FOG);
	glEnable(GL_BLEND);
	glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
	glDepthMask(GL_FALSE);
	glLineWidth(3.0);
	glBindTexture(GL_TEXTURE_2D, 0); //no texture

	const float light = theWorld->getTrack()->m_Environment.m_Night ? 0.45 : 1.0;
	glBegin(GL_LINES);
	for(const SSpark &s : m_Drops)
	{
		const float visible = 0.85 * std::min<float>(1.0, 3.0 * (1.0 - s.age / s.life));
		const CVector tail = s.position - 0.05 * s.velocity;
		glColor4f(0.88 * light, 0.95 * light, light, visible);
		glVertex3f(s.position.x, s.position.y, s.position.z);
		glColor4f(0.65 * light, 0.82 * light, 0.95 * light, 0.3 * visible);
		glVertex3f(tail.x, tail.y, tail.z);
	}
	glEnd();
	glPopAttrib();
}

/*
----------------------------------------
   DENTS
----------------------------------------
*/

static float limit(float value, float max)
{
	return value > max ? max : (value < -max ? -max : value);
}

void CRaceEffects::updateDents(const CCar *car, SCarState &state)
{
	float increase = car->m_RuleStatus.m_Damage - state.damage;
	state.damage = car->m_RuleStatus.m_Damage;
	if(increase < 0.015 || (state.inWater && car->m_AllCollisions.empty())) return; //water makes no dents

	const CCollisionData *worst = nullptr;
	for(const CCollisionData &c : car->m_AllCollisions)
		if(worst == nullptr || c.getRadVel() > worst->getRadVel()) worst = &c;

	//To the coordinates of the car body. Replays don't know the place: use the front
	const CBody &body = car->m_Bodies[0];
	CVector position(0.0, 0.0, -10.0), direction(0.0, 0.0, 1.0);
	if(worst != nullptr && (worst->pos - car->m_Position).abs2() > 0.0001)
	{
		position = body.m_OrientationMatrix / (worst->pos - body.m_Position);
		direction = body.m_OrientationMatrix / worst->nor;
	}

	//On the outside of the car, on the side of the collision
	CVector half = 0.5 * car->getBodySize();
	if(fabsf(direction.x) * half.z > fabsf(direction.z) * half.x)
		position.x = direction.x > 0.0 ? -half.x : half.x;
	else
		position.z = direction.z > 0.0 ? -half.z : half.z;
	position.x = limit(position.x, half.x);
	position.y = limit(position.y, 0.4 * half.y);
	position.z = limit(position.z, half.z);

	CSceneShader::SDent dent;
	dent.position = position;
	dent.direction = direction.normal();
	dent.radius = 0.75 + 0.5 * increase;
	dent.depth = 0.08 + 0.35 * increase;

	//The same place again: deeper
	for(CSceneShader::SDent &old : state.dents)
		if((old.position - dent.position).abs() < 0.5)
		{
			old.depth += 0.6 * dent.depth;
			old.radius += 0.1;
			if(old.depth > 0.45) old.depth = 0.45;
			if(old.radius > 1.4) old.radius = 1.4;
			return;
		}

	if(state.dents.size() < CSceneShader::MAX_DENTS)
	{
		state.dents.push_back(dent);
		state.dentDamage.push_back(state.damage);
		return;
	}
	unsigned int smallest = 0;
	for(unsigned int i = 1; i < state.dents.size(); i++)
		if(state.dents[i].depth < state.dents[smallest].depth) smallest = i;
	if(dent.depth > state.dents[smallest].depth)
	{
		state.dents[smallest] = dent;
		state.dentDamage[smallest] = state.damage;
	}
}
