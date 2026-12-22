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

#include <cstdio>
#include <cmath>

#include "aiplayercar.h"
#include "tilemodel.h"
#include "world.h"
#include "pi.h"

#include "translate.h"

#define GRAVITY 9.81
#define POINT_DISTANCE 3.0 //distance between the points of the driving line

//The part of the available grip that is used for cornering and braking
#define CORNER_GRIP 0.65
#define BRAKE_GRIP 0.5

#define SLALOM_SPEED 21.0
#define SLALOM_OFFSET 3.6
#define LOOP_SPEED 48.0
#define LOOP_RADIUS 27.0
#define LOOP_OFFSET 7.0
#define CORKSCREW_SPEED 32.0
#define PIPE_RADIUS 7.5
#define PIPE_BLOCK_ANGLE 1.15 //radians from the bottom of the pipe
#define PIPE_BLOCK_SPEED 22.0
#define MEDIAN_SPEED 21.0
#define OFFROAD_DISTANCE 7.0
#define OFFROAD_SPEED 9.0 //slow enough to survive a collision
#define GAP_SPEED 37.0 //lands on the ramp at the other side
#define SLOPE (float(VERTSIZE) / TILESIZE)
#define MIN_CREST_SPEED 13.0
#define CREST_SPEED 38.0

static float horizontalDistance(const CVector &a, const CVector &b)
{
	return sqrtf((a.x - b.x) * (a.x - b.x) + (a.z - b.z) * (a.z - b.z));
}

//From 0 to 1 with a horizontal start and end
static float smoothStep(float t)
{
	if(t <= 0.0) return 0.0;
	if(t >= 1.0) return 1.0;
	return t * t * (3.0 - 2.0 * t);
}

static CVector gridToWorld(const CTrack::CCheckpoint &c)
{
	return CVector(TILESIZE * c.x, VERTSIZE * c.y, TILESIZE * c.z);
}

//The tile that makes a route pass through a grid position
static const STile *findTile(const CTrack &track, const CTrack::CCheckpoint &c)
{
	if(c.x < 0 || c.z < 0 || c.x >= track.m_L || c.z >= track.m_W) return nullptr;

	const STile *ret = nullptr;
	for(int h = 0; h < track.m_H; h++)
	{
		const STile &tile = track.m_Track[h + track.m_H * (c.z + track.m_W * c.x)];
		if(tile.m_Model != 0 && (ret == nullptr || tile.m_Z == c.y)) ret = &tile;
	}
	return ret;
}

static bool isTile(const STile *tile, const char *name)
{
	return tile != nullptr &&
		theWorld->getTileModel(tile->m_Model)->getFilename().inStr(name) >= 0;
}

static float getFriction(const STile *tile)
{
	if(isTile(tile, "-ice")) return 0.3;
	if(isTile(tile, "-dirt")) return 0.7;
	return 1.0;
}

//Distance to keep from the middle of the road, for tiles that are blocked there
static float getSideOffset(const STile *tile)
{
	if(isTile(tile, "hroad.") || isTile(tile, "heroad.")) return 9.0;
	if(isTile(tile, "trench2")) return 5.7;
	return 0.0;
}

static bool isSlope(const STile *tile)
{
	return isTile(tile, "jump1") || isTile(tile, "roaddiag") || isTile(tile, "climb");
}

/*
Slope of the road in driving direction: 1 = up, 0 = flat, -1 = down. All slopes are
built such that they go up in the -z direction if they're not rotated.
*/
static int getSlope(const CTrack &track, const CTrack::CRoute &route, unsigned int i)
{
	if(i >= route.size()) return 0;
	const STile *tile = findTile(track, route[i]);
	if(!isSlope(tile)) return 0;

	unsigned int from = (i + 1 < route.size()) ? i : i - 1;
	int dx = route[from + 1].x - route[from].x, dz = route[from + 1].z - route[from].z;
	int along = 0;
	switch(tile->m_R)
	{
		case 0: along = -dz; break;
		case 1: along = -dx; break;
		case 2: along = dz; break;
		default: along = dx; break;
	}
	return (along > 0) - (along < 0);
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
		printf("AI Player %d is setting input of object %d\n", m_PlayerId, m_MovingObjectId);

		//Computers can't feel how a car starts to slide
		m_Car->m_Handling.abs = m_Car->m_Handling.tractionControl = true;

		createLine();
		planSpeed();
		m_FirstTime = false;
		return true; //input has changed
	}

	m_Carin->m_CarHorn = false;
	if(m_Line.empty()) return true;

	updateLinePos();

	float dt = theWorld->m_Lastdt;
	float speed = m_Car->m_Velocity.abs();

	//Look further ahead at higher speeds
	float ahead = 0.4 * speed;
	if(ahead < 7.0) ahead = 7.0;
	float maxSpeed = m_Line[m_LinePos].speed;
	updateLane(maxSpeed);
	steerTowards(getPointAhead(ahead));
	if(horizontalDistance(m_Car->m_Position, m_Line[m_LinePos].pos) > OFFROAD_DISTANCE)
		maxSpeed = min(maxSpeed, (float)OFFROAD_SPEED);
	setTargetSpeed(maxSpeed, m_Carin->m_Forward, m_Carin->m_Backward);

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

void CAIPlayerCar::addPoint(const CVector &pos, float mu, float maxSpeed)
{
	SLinePoint p;
	p.pos = pos;
	p.mu = mu;
	p.maxSpeed = maxSpeed;
	p.speed = 0.0;
	p.crest = 0;
	m_Line.push_back(p);
}

//Cubic Bezier curve; for a right angle, this is almost exactly a quarter circle.
//The start point is not added. It is a copy, because it's often a part of m_Line.
void CAIPlayerCar::addCurve(
	CVector p1, const CVector &dir1,
	const CVector &p2, const CVector &dir2, float mu, float maxSpeed)
{
	float dist = (p2 - p1).abs();
	float handle = 0.3905 * dist; //= 0.5523 * radius for a quarter circle
	CVector c1 = p1 + handle * dir1;
	CVector c2 = p2 - handle * dir2;

	int n = int(1.1 * dist / POINT_DISTANCE) + 1;
	for(int i = 1; i <= n; i++)
	{
		float t = float(i) / n, r = 1.0 - t;
		addPoint(r * r * r * p1 + 3.0 * r * r * t * c1 + 3.0 * r * t * t * c2 + t * t * t * p2, mu, maxSpeed);
	}
}

void CAIPlayerCar::createLine()
{
	const CTrack &track = *(theWorld->getTrack());
	const CTrack::CRoute &route = track.m_Routes[0]; //the main route
	const CVector up(0, 1, 0);

	m_Line.clear();
	m_LinePos = 0;
	if(route.size() < 2) return;

	//Driving direction when entering the current tile
	CVector dir = gridToWorld(route[1]) - gridToWorld(route[0]);
	dir.y = 0.0;
	if(fabsf(dir.x) > fabsf(dir.z)) { dir.z = 0.0; }
	else
	{
		dir.x = 0.0;
	}
	dir.normalise();

	//Where the line enters the current tile
	CVector pos = gridToWorld(route[0]) - 0.5 * TILESIZE * dir;
	addPoint(pos, 1.0);

	float side = 1.0; //side of the pipe where we pass the last wall
	unsigned int i = 0;
	while(i < route.size())
	{
		//(a gap has a fixed speed)
		if(i > 0 && abs(route[i].x - route[i - 1].x) + abs(route[i].z - route[i - 1].z) == 1)
			m_Line.back().crest = getSlope(track, route, i - 1) - getSlope(track, route, i);

		CVector center = gridToWorld(route[i]);
		CVector right = dir.crossProduct(up);
		const STile *tile = findTile(track, route[i]);
		float mu = getFriction(tile);

		if(i + 3 < route.size() && isTile(tile, "looping-bottom") &&
			isTile(findTile(track, route[i + 1]), "looping-top"))
		{
			//Up at the right side in the next tile, down at the left side in this one
			CVector edge = center + 0.5 * TILESIZE * dir;
			CVector bottom = edge + LOOP_OFFSET * right;
			addCurve(pos, dir, bottom, dir, mu, LOOP_SPEED);
			for(int angle = 6; angle <= 360; angle += 6)
			{
				float a = angle * M_PI / 180.0;
				float side = LOOP_OFFSET * (1.0 - 2.0 * smoothStep((angle - 90.0) / 180.0));
				addPoint(edge + LOOP_RADIUS * sinf(a) * dir + side * right +
						LOOP_RADIUS * (1.0 - cosf(a)) * up,
					mu, LOOP_SPEED);
			}
			CVector end = edge + TILESIZE * dir;
			addCurve(edge - LOOP_OFFSET * right, dir, end, dir, mu, LOOP_SPEED);
			pos = end;
			i += 4;
			continue;
		}

		if(i + 1 < route.size() && isTile(tile, "corklr") &&
			isTile(findTile(track, route[i + 1]), "corklr"))
		{
			//Once around the inside of the pipe, starting at the right side
			CVector start = center - 0.5 * TILESIZE * dir;
			for(float d = POINT_DISTANCE; d < 2 * TILESIZE + 0.1; d += POINT_DISTANCE)
			{
				float a = 2.0 * M_PI * smoothStep((d - 10.0) / 100.0);
				addPoint(start + d * dir + PIPE_RADIUS * sinf(a) * right +
						PIPE_RADIUS * (1.0 - cosf(a)) * up,
					mu, CORKSCREW_SPEED);
			}
			pos = start + 2 * TILESIZE * dir;
			i += 2;
			continue;
		}

		if(isTile(tile, "blockedpipe"))
		{
			//Drive over the side of the pipe to pass the wall in the middle of this tile
			CVector start = center - 0.5 * TILESIZE * dir;
			bool blockedBefore = i > 0 && isTile(findTile(track, route[i - 1]), "blockedpipe");
			bool blockedAfter = i + 1 < route.size() &&
				isTile(findTile(track, route[i + 1]), "blockedpipe");
			//If there are several of them, swing from one side to the other
			side = blockedBefore ? -side : 1.0;
			for(float d = POINT_DISTANCE; d < TILESIZE + 0.1; d += POINT_DISTANCE)
			{
				float part = d / TILESIZE;
				float height;
				if(part < 0.5)
					height = blockedBefore ? sinf(M_PI * part) : smoothStep(2.0 * part);
				else
					height = blockedAfter ? sinf(M_PI * part) : smoothStep((1.0 - part) / 0.42);
				float a = side * PIPE_BLOCK_ANGLE * height;
				addPoint(start + d * dir + PIPE_RADIUS * sinf(a) * right +
						PIPE_RADIUS * (1.0 - cosf(a)) * up,
					mu, PIPE_BLOCK_SPEED);
			}
			pos = start + TILESIZE * dir;
			i++;
			continue;
		}

		if(isTile(tile, "slalom"))
		{
			//The first barrier is at the left side, the second one at the right side
			CVector p1 = center - 0.25 * TILESIZE * dir + SLALOM_OFFSET * right;
			CVector p2 = center + 0.25 * TILESIZE * dir - SLALOM_OFFSET * right;
			CVector end = center + 0.5 * TILESIZE * dir;
			addCurve(pos, dir, p1, dir, mu, SLALOM_SPEED);
			addCurve(p1, dir, p2, dir, mu, SLALOM_SPEED);
			addCurve(p2, dir, end, dir, mu);
			pos = end;
			i++;
			continue;
		}

		//Direction towards the next tile
		CVector step = dir;
		bool gap = false;
		if(i + 1 < route.size())
		{
			step = gridToWorld(route[i + 1]) - center;
			step.y = 0.0;
			gap = step.abs() > 1.9 * TILESIZE;
		}
		float forward = step.dotProduct(dir);
		CVector sideways = step - forward * dir;

		if(sideways.abs() < 1.0)
		{
			//Straight ahead
			CVector end = center + 0.5 * TILESIZE * dir;
			if(i + 1 < route.size()) end.y = 0.5 * (center.y + VERTSIZE * route[i + 1].y);

			float maxSpeed = 0.0;
			if(gap)
				maxSpeed = GAP_SPEED;
			else if(isTile(tile, "pipein") && i > 0 &&
				isTile(findTile(track, route[i - 1]), "blockedpipe"))
				maxSpeed = PIPE_BLOCK_SPEED; //leaving the pipe while coming down from its side
			else if(i + 1 < route.size() &&
				(isTile(tile, "jump1") || isTile(tile, "roaddiag") || isTile(tile, "climb")))
				maxSpeed = CREST_SPEED;

			//Pass obstacles in the middle of the road at the right side
			float offset = getSideOffset(tile);
			float offsetBefore = (i == 0) ? 0.0 : getSideOffset(findTile(track, route[i - 1]));
			float offsetAfter = (i + 1 >= route.size()) ? 0.0 : getSideOffset(findTile(track, route[i + 1]));
			if(offset < 0.1 && (offsetBefore > 0.1 || offsetAfter > 0.1))
			{
				//In "hroade" and "heroade", the obstacle starts halfway the tile
				bool halfway = isTile(tile, "roade.");
				CVector middle = 0.5 * (pos + end);
				if(offsetAfter > 0.1)
				{
					CVector target = end + offsetAfter * right;
					if(halfway)
						addCurve(pos, dir, middle + offsetAfter * right, dir, mu, MEDIAN_SPEED);
					addCurve(m_Line.back().pos, dir, target, dir, mu, MEDIAN_SPEED);
				}
				else
				{
					CVector center = end;
					if(halfway)
						addCurve(m_Line.back().pos, dir, middle + offsetBefore * right, dir, mu, MEDIAN_SPEED);
					addCurve(m_Line.back().pos, dir, center, dir, mu, MEDIAN_SPEED);
				}
			}
			else
			{
				addCurve(pos + offset * right, dir, end + offset * right, dir, mu, maxSpeed);
			}

			if(gap)
			{
				CVector other = end + (forward - TILESIZE) * dir;
				addCurve(end, dir, other, dir, mu, maxSpeed);
				end = other;
			}
			pos = end;
			i++;
		}
		else
		{
			CVector newDir = sideways;
			newDir.normalise();

			if(fabsf(forward) < 1.0)
			{
				//Corner within a tile
				CVector end = center + 0.5 * TILESIZE * newDir;
				addCurve(pos, dir, end, newDir, mu);
				pos = end;
				dir = newDir;
				i++;
			}
			else
			{
				//Corner or S-bend covering several tiles: the route goes diagonally to its last tile
				CVector last = gridToWorld(route[i + 1]);
				CVector outDir = newDir;
				if(i + 2 < route.size())
				{
					CVector outStep = gridToWorld(route[i + 2]) - last;
					if(outStep.dotProduct(dir) > fabsf(outStep.dotProduct(newDir)))
						outDir = dir;
				}
				CVector end = last + 0.5 * TILESIZE * outDir;
				addCurve(pos, dir, end, outDir, mu);
				pos = end;
				dir = outDir;
				i += 2;
			}
		}
	}

	//Keep going after the finish
	addCurve(pos, dir, pos + 5 * TILESIZE * dir, dir, 1.0);
}

void CAIPlayerCar::planSpeed()
{
	float carMu = m_Car->m_Wheel[0].m_Mu;
	if(m_Car->m_Wheel[2].m_Mu < carMu) carMu = m_Car->m_Wheel[2].m_Mu;

	carMu *= theWorld->m_Conditions.grip;

	//High and narrow cars roll over before they lose their grip
	const CCarWheel &wheel = m_Car->m_Wheel[0];
	float height = wheel.m_Radius - wheel.m_NeutralPos.y; //of the center of mass
	float rollLimit = 0.7 * fabsf(wheel.m_NeutralPos.x) / height; //the suspension makes it worse
	if(height > 0.0 && rollLimit < carMu) carMu = rollLimit;

	float corner = 0.0;
	for(unsigned int i = 0; i < m_Line.size(); i++)
	{
		SLinePoint &p = m_Line[i];
		p.speed = 100.0;
		if(p.maxSpeed > 0.0)
		{
			p.speed = p.maxSpeed;
			continue;
		}
		if(i < 2 || i + 2 >= m_Line.size()) continue;

		//Curvature from the change of direction, ignoring height differences
		CVector a = p.pos - m_Line[i - 2].pos, b = m_Line[i + 2].pos - p.pos;
		a.y = b.y = 0.0;
		float length = 0.5 * (a.abs() + b.abs());
		if(length < 0.1) continue;
		float curvature = fabsf(a.normal().crossProduct(b.normal()).y) / length;

		//Some drivers think that they can be faster in one corner of three
		float skill = m_Skill + m_Character.speed;
		if(i % 30 == 0) corner = m_Character.risk > 0.0 && rand() % 3 == 0 ? 0.33 * m_Character.risk : 0.0;
		skill += corner;
		float grip = skill * skill * CORNER_GRIP * GRAVITY * carMu * p.mu;
		if(curvature > 1e-5) p.speed = min(p.speed, sqrtf(grip / curvature));

		//The car must be able to steer sharply enough
		float wheelBase = fabsf(m_Car->m_Wheel[0].m_NeutralPos.z - m_Car->m_Wheel[2].m_NeutralPos.z);
		float needed = atanf(wheelBase * curvature) / m_Car->getMaxSteeringAngle();
		if(needed > 0.5) p.speed = min(p.speed, 12.0f / needed);
	}

	vector<float> cornerSpeed(m_Line.size());
	for(unsigned int i = 0; i < m_Line.size(); i++) cornerSpeed[i] = m_Line[i].speed;

	//Backward, because the speed at every point depends on what comes after it
	for(int i = int(m_Line.size()) - 2; i >= 0; i--)
	{
		SLinePoint &p = m_Line[i];

		//Brake in time
		float distance = (m_Line[i + 1].pos - p.pos).abs();
		float grip = BRAKE_GRIP * GRAVITY * carMu * p.mu;
		grip = min(grip, 0.8f * m_Car->getMaxBrakeDeceleration());
		float next = m_Line[i + 1].speed;
		p.speed = min(p.speed, sqrtf(next * next + 2.0f * grip * distance));

		if(p.crest <= 0) continue;

		//Find the highest speed for which the car lands before it has to steer or brake
		float v = min(p.speed, (float)CREST_SPEED);
		for(; v > MIN_CREST_SPEED; v -= 1.0)
		{
			float flight = 2.0 * SLOPE * p.crest * v * v / GRAVITY;
			bool ok = true;
			unsigned int j = i + 1;
			for(float d = 0.0; ok && d < flight && j < m_Line.size(); j++)
			{
				d += (m_Line[j].pos - m_Line[j - 1].pos).abs();
				ok = cornerSpeed[j] > 1.5 * v || m_Line[j].maxSpeed > 0.0;
			}
			if(ok && (j >= m_Line.size() || m_Line[j].speed >= v)) break;
		}
		p.speed = min(p.speed, v);
	}
}

void CAIPlayerCar::updateLinePos()
{
	//Only search nearby, because the track can cross itself
	const CVector &pos = m_Car->m_Position;
	int from = int(m_LinePos) - 10, to = int(m_LinePos) + 20;
	if(from < 0) from = 0;
	if((m_Line[m_LinePos].pos - pos).abs2() > 50.0 * 50.0) from = 0; //after a reset
	if(to > int(m_Line.size()) - 1) to = int(m_Line.size()) - 1;

	float best = (m_Line[m_LinePos].pos - pos).abs2();
	for(int i = from; i <= to; i++)
	{
		float dist = (m_Line[i].pos - pos).abs2();
		if(dist < best)
		{
			best = dist;
			m_LinePos = i;
		}
	}
}

CVector CAIPlayerCar::getPointAhead(float distance) const
{
	unsigned int i = m_LinePos;
	while(i + 1 < m_Line.size() && distance > 0.0)
	{
		distance -= (m_Line[i + 1].pos - m_Line[i].pos).abs();
		i++;
	}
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
	theWorld->m_ChatSystem.sendMessage(m);
}

void CAIPlayerCar::steerTowards(const CVector &target)
{
	//In the coordinate system of the car, so that it also works in a looping
	CVector nose = m_Car->m_OrientationMatrix * CVector(0, 0, -1);
	CVector right = m_Car->m_OrientationMatrix * CVector(1, 0, 0);
	CVector diff = target - m_Car->m_Position;
	float x = diff.dotProduct(right), z = diff.dotProduct(nose);
	float speed = m_Car->m_Velocity.abs();

	if(z < 0.0)
	{
		//Behind us: turn around
		m_Carin->m_Right = (x > 0.0) ? 1.0 : -1.0;
		m_PreviousNose = nose;
		return;
	}

	//The circle through the target that starts in the current direction
	float curvature = 2.0 * x / (x * x + z * z + 0.01);
	float wheelBase = fabsf(m_Car->m_Wheel[0].m_NeutralPos.z - m_Car->m_Wheel[2].m_NeutralPos.z);
	float steer = atanf(wheelBase * curvature);

	//Correct for the difference with how fast the car is really turning
	float dt = theWorld->m_Lastdt;
	if(speed > 5.0 && dt > 0.0001 && m_PreviousNose.abs2() > 0.5)
	{
		float turning = nose.crossProduct(m_PreviousNose).dotProduct(m_Car->m_OrientationMatrix * CVector(0, 1, 0)) / (dt * speed);
		steer += 1.0 * wheelBase * (curvature - turning);
	}
	m_PreviousNose = nose;

	steer = m_Car->getSteerInput(steer);
	if(steer > 1.0) steer = 1.0;
	if(steer < -1.0) steer = -1.0;
	m_Carin->m_Right = steer;
}
