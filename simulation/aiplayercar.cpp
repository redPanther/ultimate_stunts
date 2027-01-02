/***************************************************************************
                          aiplayercar.cpp  -  An AI player for controlling cars
                             -------------------
    begin                : wo dec 18 2002
    copyright            : (C) 2002 by CJP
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
#include <cstdio>
#include <cmath>

#include "aiplayercar.h"
#include "debug.h"
#include "tilemodel.h"
#include "world.h"
#include "pi.h"

#include "translate.h"


#define GRAVITY 9.81
#define OFFROAD_DISTANCE 7.0
#define OFFROAD_SPEED 9.0 //slow enough to survive a collision

static float horizontalDistance(const CVector &a, const CVector &b)
{
	return sqrtf((a.x - b.x) * (a.x - b.x) + (a.z - b.z) * (a.z - b.z));
}

//Without progress for this time (s), the car is put back on the road
#define RESET_TIME 20.0

CAIPlayerCar::CAIPlayerCar() : CPlayer()
{
	m_Skill = 1.0;
	m_FirstTime = true;
	m_LinePos = 0;
	m_StuckTime = m_ReverseTime = 0.0;
	m_BestLinePos = 0;
	m_BestLineTime = 0.0;
	m_LaneOffset = 0.0;
	m_WasAhead = false;
	m_TalkTime = 0.0;
	m_Roll = -1.0;
}

CAIPlayerCar::~CAIPlayerCar()
{
}

bool CAIPlayerCar::update()
{

	if(m_MovingObjectId < 0) return false; //player not registered

	CMovingObject *object = theWorld->getMovingObject(m_MovingObjectId);
	CMovObjInput *input = object->m_InputData;

	//For now, assume that it's a car
	m_Car = (CCar *)object;
	m_Carin = (CCarInput *)input;

	if(m_FirstTime)
	{
		debugPrint("AI Player %d is setting input of object %d\n", m_PlayerId, m_MovingObjectId);

		//Computers can't feel how a car starts to slide
		m_Car->m_Handling.abs = m_Car->m_Handling.tractionControl = true;
		m_Car->m_Handling.powerGear = false; //they plan their speed without it

		if(m_IsOpponent) m_Line.m_ObstacleSpeed = std::clamp(sqrtf(m_Car->getSteeringRate() / 0.08f), 0.5f, 1.0f);
		m_Line.create();
		float corner = 0.0;
		m_Line.planSpeed(*m_Car, [this, &corner](unsigned int i)
			{
				//Some drivers think that they can be faster in one corner of three
				if(i % 30 == 0) corner = m_Character.risk > 0.0 && rand() % 3 == 0 ? 0.33 * m_Character.risk : 0.0;
				//Below a certain speed, it would be difficult to get up the hills
				const float height = m_Line[i].pos.y - m_Line[0].pos.y;
				const float skill = m_Skill + m_Character.speed + (height > 0.5 * VERTSIZE ? m_Character.heights : 0.0f);
				return std::max(skill, std::min(m_Skill, 0.55f)) + corner; });
		m_FirstTime = false;
		return true; //input has changed
	}

	m_Carin->m_CarHorn = false;
	if(m_Line.empty()) return true;

	m_Line.updatePosition(m_LinePos, m_Car->m_Position);

	float dt = theWorld->m_Lastdt;
	float speed = m_Car->m_Velocity.abs();

	//Look further ahead at higher speeds
	float ahead = 0.4 * speed;
	if(ahead < 7.0) ahead = 7.0;
	if(m_IsOpponent)
	{
		//Back to the line in a flat angle; otherwise some cars swing from one side to the other, more and more
		const float side = (m_Car->m_Position - m_Line[m_LinePos].pos).dotProduct(getRight(m_LinePos)) - m_LaneOffset;
		const SLinePoint::ePiece here = m_Line[m_LinePos].piece, next = m_Line[m_Line.getAhead(m_LinePos, 2.0 * ahead)].piece;
		auto isObstacle = [](SLinePoint::ePiece piece)
		{ return piece == SLinePoint::eSlalom || piece == SLinePoint::eMedian || piece == SLinePoint::eBlockedPipe; };
		if(!isObstacle(here) && !isObstacle(next)) ahead *= 1.0 + std::min(1.0, fabs(side) / 4.0);
	}
	float maxSpeed = m_Line[m_LinePos].speed;
	const float plannedSpeed = maxSpeed;
	updateLane(maxSpeed);
	updatePush(maxSpeed >= plannedSpeed);
	steerTowards(getPointAhead(ahead));
	if(horizontalDistance(m_Car->m_Position, m_Line[m_LinePos].pos) > OFFROAD_DISTANCE)
		maxSpeed = std::min(maxSpeed, (float)OFFROAD_SPEED);
	setTargetSpeed(maxSpeed, m_Carin->m_Forward, m_Carin->m_Backward);
	if(m_Character.straights < 1.0 && isEasyRoad()) m_Carin->m_Forward = std::min(m_Carin->m_Forward, m_Character.straights);

	//Reset the car if there is no progress for a long time
	m_Carin->m_Reset = false;
	if(m_LinePos > m_BestLinePos)
	{
		m_BestLinePos = m_LinePos;
		m_BestLineTime = theWorld->m_LastTime;
	}
	if(theWorld->m_LastTime > m_BestLineTime + RESET_TIME)
	{
		m_BestLineTime = theWorld->m_LastTime;
		m_StuckTime = m_ReverseTime = 0.0;
		m_Carin->m_Reset = true;
	}

	//Drive backwards for a while if we can't get forward
	if(theWorld->m_LastTime > 1.0 && speed < 1.0)
	{
		m_StuckTime += dt;
	}
	else
	{
		m_StuckTime = 0.0;
	}

	if(m_StuckTime > 1.5 && m_ReverseTime <= 0.0)
	{
		m_StuckTime = 0.0;
		m_ReverseTime = 2.5;
	}

	if(m_ReverseTime > 0.0)
	{
		m_ReverseTime -= dt;
		m_Carin->m_Forward = 0.0;
		m_Carin->m_Backward = 1.0;
		m_Carin->m_Right = -m_Carin->m_Right;
	}

	m_Carin->m_Gear = 1;
	setAutomaticGear(m_Carin->m_Forward, m_Carin->m_Backward);

	doTricks();
	talk();

	return true; //input has changed
}

#define PUSH_DISTANCE 130.0 //m
#define MAX_PUSH 14.0 //m/s2
#define MAX_LIFT 16.0 //m/s2
#define FLOATING 0.6 //with more lift than this part of the weight, a flight looks wrong
void CAIPlayerCar::updatePush(bool isFree)
{
	m_Car->m_Push = CVector(0, 0, 0);
	if(!m_IsOpponent) return;
	const CVector &pos = m_Car->m_Position;
	const float speed = m_Car->m_Velocity.abs();
	if(m_Car->m_SimState == CCar::eFlying)
	{
		//Over a gap: just high enough for the ramp at the other side
		if(m_Line[m_LinePos].piece != SLinePoint::eGap) return;
		unsigned int end = m_LinePos;
		while(end + 1 < m_Line.size() && m_Line[end + 1].piece == SLinePoint::eGap) end++;
		CVector way = m_Line[end].pos - pos;
		const float height = way.y + 1.5;
		way.y = 0.0;
		const float distance = way.abs(), towards = distance > 1.0 ? m_Car->m_Velocity.dotProduct(way) / distance : 0.0;
		if(towards < 10.0 || height > 12.0) return;
		const float time = distance / towards;
		float lift = GRAVITY + 2.0 * (height - time * m_Car->m_Velocity.y) / (time * time);
		//From a flat edge, first a jump upwards, so that the rest is a curve. Otherwise the car would float on one level.
		if(lift > FLOATING * GRAVITY && time > 0.5) lift = MAX_LIFT;
		if(lift > 0.0) m_Car->m_Push.y = std::min(lift, (float)MAX_LIFT);
		return;
	}

	if(!isFree || m_ReverseTime > 0.0 || (pos - m_Line[m_LinePos].pos).abs() > 8.0) return;
	const unsigned int next = std::min(m_LinePos + 1, (unsigned int)m_Line.size() - 1);
	const CVector way = m_Line[next].pos - m_Line[next > 0 ? next - 1 : 0].pos;
	if(way.abs2() < 0.01 || m_Car->m_Velocity.dotProduct(way.normal()) < 0.9 * speed) return;

	//What is needed for everything that comes
	float distance = 1.0, push = 0.0;
	for(unsigned int i = m_LinePos; i + 1 < m_Line.size() && distance < PUSH_DISTANCE; i++)
	{
		const float needed = m_Line[i].minSpeed;
		if(needed > speed) push = std::max(push, (needed * needed - speed * speed) / (2.0f * distance));
		if(i > m_LinePos + 3 && m_Line[i].maxSpeed <= 0.0 && m_Line[i].speed < speed) break; //first, there is a corner
		distance += (m_Line[i + 1].pos - m_Line[i].pos).abs();
	}
	m_Car->m_Push = std::min(push, (float)MAX_PUSH) * (m_Car->m_OrientationMatrix * CVector(0, 0, -1));
}

//Nothing here or ahead needs a run-up
bool CAIPlayerCar::isEasyRoad() const
{
	if(m_Car->m_Velocity.abs() < 20.0) return false;
	const unsigned int last = m_Line.getAhead(m_LinePos, 200.0);
	for(unsigned int i = m_LinePos; i <= last && i < m_Line.size(); i++)
		if(m_Line[i].piece != SLinePoint::eNormal || m_Line[i].maxSpeed > 0.0 || fabsf(m_Line[i].pos.y - m_Line[m_LinePos].pos.y) > 1.0) return false;
	return true;
}

void CAIPlayerCar::setTargetSpeed(float v, float &gas, float &brake)
{
	float vnow = m_Car->m_Velocity.abs();
	float vdiff = v - vnow;

	gas = brake = 0.0;

	if(vdiff > 0.0)
	{
		gas = vdiff;
		if(gas > 1.0) gas = 1.0;
	}
	else
	{
		brake = -0.3 * vdiff;
		if(brake > 1.0) brake = 1.0;
	}
}

CVector CAIPlayerCar::getPointAhead(float distance) const
{
	unsigned int i = m_Line.getAhead(m_LinePos, distance);
	if(m_Line[i].maxSpeed > 0.0) return m_Line[i].pos; //there is only one way
	return m_Line[i].pos + m_LaneOffset * getRight(i);
}

CVector CAIPlayerCar::getRight(unsigned int linePos) const
{
	unsigned int next = linePos + 1 < m_Line.size() ? linePos + 1 : linePos;
	unsigned int previous = linePos > 0 ? linePos - 1 : 0;
	CVector dir = m_Line[next].pos - m_Line[previous].pos;
	dir.y = 0.0;
	if(dir.abs2() < 0.01) return CVector(0, 0, 0);
	return dir.normal().crossProduct(CVector(0, 1, 0));
}

//How far the cars can leave the driving line without leaving the road
#define MAX_LANE_OFFSET 3.2
#define CAR_WIDTH 2.6

//Overtaking, blocking and pushing
void CAIPlayerCar::updateLane(float &maxSpeed)
{
	float dt = theWorld->m_Lastdt, speed = m_Car->m_Velocity.abs();
	CVector right = getRight(m_LinePos);
	CVector forward = CVector(0, 1, 0).crossProduct(right);
	float own = (m_Car->m_Position - m_Line[m_LinePos].pos).dotProduct(right);

	float wanted = 0.0;
	//There is only one way through a looping or around the barriers
	bool isSpecial = false;
	for(unsigned int i = m_LinePos, last = m_Line.getAhead(m_LinePos, 60.0); i <= last; i++)
		isSpecial = isSpecial || (m_Line[i].maxSpeed > 0.0 && m_Line[i].piece != SLinePoint::eNormal) || m_Line[i].minSpeed > 0.0;
	if(right.abs2() > 0.5 && theWorld->m_LastTime > 3.0)
	{
		const CCar *ahead = nullptr, *beside = nullptr, *behind = nullptr;
		float distAhead = 8.0 + 0.9 * speed, distBehind = 18.0;
		for(unsigned int i = 0; i < theWorld->getNumObjects(CDataObject::eMovingObject); i++)
		{
			const CMovingObject *mo = theWorld->getMovingObject(i);
			if(mo == m_Car || mo->m_Ghost || mo->getType() != CMessageBuffer::car) continue;
			CVector diff = mo->m_Position - m_Car->m_Position;
			float along = diff.dotProduct(forward), sideways = diff.dotProduct(right);
			if(fabsf(diff.y) > 3.0 || fabsf(sideways) > 8.0) continue;
			if(fabsf(along) < 5.0) beside = (const CCar *)mo;
			else if(along > 0.0 && along < distAhead)
			{
				distAhead = along;
				ahead = (const CCar *)mo;
			}
			else if(along < 0.0 && -along < distBehind)
			{
				distBehind = -along;
				behind = (const CCar *)mo;
			}
		}

		float aggression = m_Character.aggression;
		if(ahead != nullptr)
		{
			//Choose the side with more room
			float other = (ahead->m_Position - m_Line[m_LinePos].pos).dotProduct(right);
			float otherSpeed = ahead->m_Velocity.dotProduct(forward);
			if(otherSpeed < maxSpeed)
			{
				float room = CAR_WIDTH + 0.8 * (1.0 - aggression);
				wanted = other > 0.0 || (other > -0.3 && own < other) ? other - room : other + room;
			}

			//Don't drive into it when there's no room; some are more patient than others
			float gap = distAhead - 5.0, sideGap = fabsf(own - other);
			if(sideGap < CAR_WIDTH - 0.4 && speed > otherSpeed)
			{
				float safe = otherSpeed + (0.6 + 1.0 * aggression) * (gap > 0.0 ? gap : 0.0) + 3.0 * aggression;
				if(safe < 3.0) safe = 3.0;
				if(safe < maxSpeed) maxSpeed = safe;
			}
		}
		else if(beside != nullptr)
		{
			//Keep some distance, or close the door
			float other = (beside->m_Position - m_Line[m_LinePos].pos).dotProduct(right);
			float side = other > own ? 1.0 : -1.0;
			wanted = aggression > 0.7 ? other - 0.7 * CAR_WIDTH * side : other - (CAR_WIDTH + 0.6) * side;
			if(aggression <= 0.7 && wanted * side > 0.0) wanted = 0.0; //there is enough room already
		}
		else if(behind != nullptr && m_Character.blocking > 0.0 &&
			behind->m_Velocity.dotProduct(forward) > speed - 1.0)
		{
			float other = (behind->m_Position - m_Line[m_LinePos].pos).dotProduct(right);
			wanted = m_Character.blocking * other;
		}
	}

	if(isSpecial) wanted = 0.0;
	if(wanted > MAX_LANE_OFFSET) wanted = MAX_LANE_OFFSET;
	if(wanted < -MAX_LANE_OFFSET) wanted = -MAX_LANE_OFFSET;
	float change = (2.0 + 1.5 * m_Character.aggression) * dt;
	float diff = wanted - m_LaneOffset;
	m_LaneOffset += fabsf(diff) < change ? diff : copysignf(change, diff);
}

//A barrel roll, if there is enough time for it
void CAIPlayerCar::doTricks()
{
	m_Carin->m_Handbrake = false;
	if(!m_Character.showOff || m_Car->m_Handling.classic) return;
	if(m_Car->m_SimState != CCar::eFlying)
	{
		m_Roll = -1.0;
		return;
	}

	if(m_Roll < 0.0)
	{
		//Time until the landing
		const CCollisionFace *ground = theWorld->m_Detector.getGroundFace(m_Car->m_Position);
		if(ground == nullptr || ground->nor.y < 0.5) return;
		float height = (m_Car->m_Position.dotProduct(ground->nor) - ground->d) / ground->nor.y - 0.5;
		//How fast the car gets closer to a sloping ground
		float vy = m_Car->m_Velocity.dotProduct(ground->nor) / ground->nor.y;
		if(height < 0.3) return;
		float time = (vy + sqrtf(vy * vy + 2.0 * GRAVITY * height)) / GRAVITY;
		if(time < 1.35 || time > 5.0) return;
		m_Roll = 0.0;
	}

	CVector nose = m_Car->m_OrientationMatrix * CVector(0, 0, -1);
	m_Roll += theWorld->m_Lastdt * fabsf(m_Car->m_AngularVelocity.dotProduct(nose));
	if(m_Roll < 2.0 * M_PI - 0.35)
	{
		m_Carin->m_Handbrake = true;
		m_Carin->m_Right = 1.0;
		m_Carin->m_Forward = m_Carin->m_Backward = 0.0;
	}
}

//Tells the human player something when one of them overtakes the other
void CAIPlayerCar::talk()
{
	float now = theWorld->m_LastTime;
	const CCar *human = nullptr;
	for(unsigned int i = 0; i < theWorld->getNumObjects(CDataObject::eMovingObject) && human == nullptr; i++)
	{
		const CMovingObject *mo = theWorld->getMovingObject(i);
		if(mo->getType() == CMessageBuffer::car && ((const CCar *)mo)->m_HumanDriver) human = (const CCar *)mo;
	}
	if(human == nullptr || m_Character.overtakes[0] == 0) return;

	bool ahead = m_Car->m_Race.place < human->m_Race.place;
	if(now < 8.0) m_WasAhead = ahead; //the start doesn't count
	if(ahead == m_WasAhead) return;
	m_WasAhead = ahead;
	if(now < m_TalkTime || (human->m_Position - m_Car->m_Position).abs() > 40.0 ||
		human->m_RuleStatus.state != CCarRuleStatus::eRacing) return;
	m_TalkTime = now + 20.0;

	CChatMessage m;
	m.m_Message = m_Car->m_DriverName + ": " + _(ahead ? m_Character.overtakes : m_Character.overtaken);
	m.m_ToMovingObject = human->getMovObjID();
	m.m_IsMinor = true;
	theWorld->m_ChatSystem.sendMessage(m);
}

void CAIPlayerCar::steerTowards(const CVector &target)
{
	m_Carin->m_Right = CDrivingLine::getSteering(*m_Car, target, m_PreviousNose);
}
