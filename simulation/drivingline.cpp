/***************************************************************************
                          drivingline.cpp  -  The best way over a track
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

#include "drivingline.h"
#include "car.h"
#include "tilemodel.h"
#include "track.h"
#include "usmacros.h"
#include "world.h"

#define GRAVITY 9.81
#define POINT_DISTANCE 3.0 //distance between the points of the driving line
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
#define GAP_SPEED 37.0 //lands on the ramp at the other side
#define SLOPE (float(VERTSIZE) / TILESIZE)
#define MIN_CREST_SPEED 13.0
#define CREST_SPEED 38.0

//The part of the available grip that is used for cornering and braking
#define CORNER_GRIP 0.65
#define BRAKE_GRIP 0.5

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

void CDrivingLine::addPoint(const CVector &pos, float mu, float maxSpeed)
{
	SLinePoint p;
	p.pos = pos;
	p.mu = mu;
	p.maxSpeed = maxSpeed;
	p.speed = 0.0;
	p.crest = 0;
	p.piece = m_Piece;
	push_back(p);
}

//Cubic Bezier curve; for a right angle, this is almost exactly a quarter circle.
//The start point is not added. It is a copy, because it's often a part of the line.
void CDrivingLine::addCurve(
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

//A side route, together with the tiles before it, and the way to the finish
#define TILES_BEFORE_ROUTE 3
static CTrack::CRoute getCompleteRoute(const CTrack &track, unsigned int number)
{
	CTrack::CRoute ret = track.m_Routes[number];
	if(number == 0) return ret;

	const CTrack::CRoute &start = track.m_Routes[ret.startRoute], &finish = track.m_Routes[ret.finishRoute];
	bool toFinish = ret.finishRoute == 0 && ret.finishTile == 0; //it has its own finish
	unsigned int from = ret.startTile > TILES_BEFORE_ROUTE ? ret.startTile - TILES_BEFORE_ROUTE : 0;
	vector<CTrack::CCheckpoint> after;
	if(!toFinish) after.assign(finish.begin() + ret.finishTile + 1, finish.end());
	ret.insert(ret.begin(), start.begin() + from, start.begin() + ret.startTile);
	ret.insert(ret.end(), after.begin(), after.end());
	return ret;
}

void CDrivingLine::create(unsigned int routeNumber)
{
	const CTrack &track = *(theWorld->getTrack());
	CTrack::CRoute route = getCompleteRoute(track, routeNumber);
	//A wide corner only touches this tile, so the way goes diagonally past its middle
	for(unsigned int i = 1; i + 1 < route.size(); i++)
	{
		const CTrack::CCheckpoint &a = route[i - 1], &b = route[i + 1];
		if(abs(a.x - b.x) == 1 && abs(a.z - b.z) == 1 && isTile(findTile(track, route[i]), "corner2x2_midsplit"))
			route.erase(route.begin() + i);
	}
	const CVector up(0, 1, 0);

	clear();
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
			back().crest = getSlope(track, route, i - 1) - getSlope(track, route, i);

		CVector center = gridToWorld(route[i]);
		CVector right = dir.crossProduct(up);
		const STile *tile = findTile(track, route[i]);
		float mu = getFriction(tile);
		m_Piece = SLinePoint::eNormal;

		if(i + 3 < route.size() && isTile(tile, "looping-bottom") &&
			isTile(findTile(track, route[i + 1]), "looping-top"))
		{
			m_Piece = SLinePoint::eLooping;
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
			m_Piece = SLinePoint::eCorkscrew;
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
			m_Piece = SLinePoint::eBlockedPipe;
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
			m_Piece = SLinePoint::eSlalom;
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
			if(getSideOffset(tile) > 0.1) m_Piece = SLinePoint::eMedian;
			CVector end = center + 0.5 * TILESIZE * dir;
			if(i + 1 < route.size()) end.y = 0.5 * (center.y + VERTSIZE * route[i + 1].y);

			float maxSpeed = 0.0;
			if(gap)
			{
				maxSpeed = GAP_SPEED;
				m_Piece = SLinePoint::eGap;
			}
			else if(isTile(tile, "pipein") && i > 0 &&
				isTile(findTile(track, route[i - 1]), "blockedpipe"))
				maxSpeed = PIPE_BLOCK_SPEED; //leaving the pipe while coming down from its side
			else if(i + 1 < route.size() &&
				(isTile(tile, "jump1") || isTile(tile, "roaddiag") || isTile(tile, "climb")))
			{
				maxSpeed = CREST_SPEED;
				if(isTile(tile, "jump") && getSlope(track, route, i) > 0) m_Piece = SLinePoint::eJump;
			}

			//Pass obstacles in the middle of the road at the right side
			float offset = getSideOffset(tile);
			float offsetBefore = (i == 0) ? 0.0 : getSideOffset(findTile(track, route[i - 1]));
			float offsetAfter = (i + 1 >= route.size()) ? 0.0 : getSideOffset(findTile(track, route[i + 1]));
			if(offset < 0.1 && (offsetBefore > 0.1 || offsetAfter > 0.1))
			{
				//In "hroade" and "heroade", the obstacle starts halfway the tile
				bool halfway = isTile(tile, "roade.");
				if(offsetAfter > 0.1) m_Piece = SLinePoint::eMedian;
				CVector middle = 0.5 * (pos + end);
				if(offsetAfter > 0.1)
				{
					CVector target = end + offsetAfter * right;
					if(halfway)
						addCurve(pos, dir, middle + offsetAfter * right, dir, mu, MEDIAN_SPEED);
					addCurve(back().pos, dir, target, dir, mu, MEDIAN_SPEED);
				}
				else
				{
					CVector center = end;
					if(halfway)
						addCurve(back().pos, dir, middle + offsetBefore * right, dir, mu, MEDIAN_SPEED);
					addCurve(back().pos, dir, center, dir, mu, MEDIAN_SPEED);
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
	m_Piece = SLinePoint::eNormal;
	addCurve(pos, dir, pos + 5 * TILESIZE * dir, dir, 1.0);
}

void CDrivingLine::planSpeed(const CCar &car, const std::function<float(unsigned int)> &getSkill, bool cornersOnly)
{
	float carMu = car.m_Wheel[0].m_Mu;
	if(car.m_Wheel[2].m_Mu < carMu) carMu = car.m_Wheel[2].m_Mu;

	carMu *= theWorld->m_Conditions.grip;

	//High and narrow cars roll over before they lose their grip
	const CCarWheel &wheel = car.m_Wheel[0];
	float height = wheel.m_Radius - wheel.m_NeutralPos.y; //of the center of mass
	float rollLimit = 0.7 * fabsf(wheel.m_NeutralPos.x) / height; //the suspension makes it worse
	if(height > 0.0 && rollLimit < carMu) carMu = rollLimit;

	for(unsigned int i = 0; i < size(); i++)
	{
		SLinePoint &p = (*this)[i];
		p.speed = 100.0;
		if(p.maxSpeed > 0.0 && !cornersOnly)
		{
			p.speed = p.maxSpeed;
			continue;
		}
		if(i < 2 || i + 2 >= size()) continue;

		float curvature = fabsf(getCurvature(i));
		if(curvature == 0.0f) continue;

		float skill = getSkill(i);
		float grip = skill * skill * CORNER_GRIP * GRAVITY * carMu * p.mu;
		if(curvature > 1e-5) p.speed = min(p.speed, sqrtf(grip / curvature));

		//The car must be able to steer sharply enough
		float wheelBase = fabsf(car.m_Wheel[0].m_NeutralPos.z - car.m_Wheel[2].m_NeutralPos.z);
		float needed = atanf(wheelBase * curvature) / car.getMaxSteeringAngle();
		if(needed > 0.5) p.speed = min(p.speed, 12.0f / needed);
	}

	vector<float> cornerSpeed(size());
	for(unsigned int i = 0; i < size(); i++) cornerSpeed[i] = (*this)[i].speed;

	//Backward, because the speed at every point depends on what comes after it
	for(int i = int(size()) - 2; i >= 0; i--)
	{
		SLinePoint &p = (*this)[i];

		//Brake in time
		float distance = ((*this)[i + 1].pos - p.pos).abs();
		float grip = BRAKE_GRIP * GRAVITY * carMu * p.mu;
		grip = min(grip, 0.8f * car.getMaxBrakeDeceleration());
		float next = (*this)[i + 1].speed;
		p.speed = min(p.speed, sqrtf(next * next + 2.0f * grip * distance));

		if(p.crest <= 0) continue;

		//Find the highest speed for which the car lands before it has to steer or brake
		float v = cornersOnly ? p.speed : min(p.speed, (float)CREST_SPEED);
		for(; v > MIN_CREST_SPEED; v -= 1.0)
		{
			float flight = getFlight(p.crest, v);
			bool ok = true;
			unsigned int j = i + 1;
			for(float d = 0.0; ok && d < flight && j < size(); j++)
			{
				d += ((*this)[j].pos - (*this)[j - 1].pos).abs();
				ok = cornerSpeed[j] > 1.5 * v || (*this)[j].maxSpeed > 0.0;
			}
			if(ok && (j >= size() || (*this)[j].speed >= v)) break;
		}
		p.speed = min(p.speed, v);
	}
}

float CDrivingLine::getFlight(int crest, float speed)
{
	return 2.0 * SLOPE * crest * speed * speed / GRAVITY;
}

float CDrivingLine::getSpeedForFlight(int crest, float distance)
{
	return sqrtf(distance * GRAVITY / (2.0 * SLOPE * crest));
}

float CDrivingLine::getCurvature(unsigned int i) const
{
	if(i < 2 || i + 2 >= size()) return 0.0;

	//From the change of direction
	CVector a = (*this)[i].pos - (*this)[i - 2].pos, b = (*this)[i + 2].pos - (*this)[i].pos;
	a.y = b.y = 0.0;
	float length = 0.5 * (a.abs() + b.abs());
	if(length < 0.1) return 0.0;
	return -a.normal().crossProduct(b.normal()).y / length;
}

CVector CDrivingLine::getDirection(unsigned int i) const
{
	unsigned int next = i + 1 < size() ? i + 1 : i, previous = i > 0 ? i - 1 : 0;
	CVector dir = (*this)[next].pos - (*this)[previous].pos;
	dir.y = 0.0;
	return dir.abs2() < 0.01 ? CVector(0, 0, 0) : dir.normal();
}

void CDrivingLine::updatePosition(unsigned int &linePos, const CVector &pos) const
{
	//Only search nearby, because the track can cross itself
	int from = int(linePos) - 10, to = int(linePos) + 20;
	if(from < 0) from = 0;
	if(((*this)[linePos].pos - pos).abs2() > 50.0 * 50.0) from = 0; //after a reset
	if(to > int(size()) - 1) to = int(size()) - 1;

	float best = ((*this)[linePos].pos - pos).abs2();
	for(int i = from; i <= to; i++)
	{
		float dist = ((*this)[i].pos - pos).abs2();
		if(dist < best)
		{
			best = dist;
			linePos = i;
		}
	}
}

unsigned int CDrivingLine::getAhead(unsigned int i, float distance) const
{
	while(i + 1 < size() && distance > 0.0)
	{
		distance -= ((*this)[i + 1].pos - (*this)[i].pos).abs();
		i++;
	}
	return i;
}

float CDrivingLine::getSteering(const CCar &car, const CVector &target, CVector &previousNose)
{
	CVector nose = car.m_OrientationMatrix * CVector(0, 0, -1);
	float speed = car.m_Velocity.abs();
	float dt = theWorld->m_Lastdt;

	//Without a previous direction, there is nothing to correct
	float turning = NAN;
	if(speed > 5.0 && dt > 0.0001 && previousNose.abs2() > 0.5)
		turning = nose.crossProduct(previousNose).dotProduct(car.m_OrientationMatrix * CVector(0, 1, 0)) / (dt * speed);
	previousNose = nose;
	return getSteering(car, target, turning);
}

float CDrivingLine::getSteering(const CCar &car, const CVector &target, float turning)
{
	//In the coordinate system of the car, so that it also works in a looping
	CVector diff = target - car.m_Position;
	float x = diff.dotProduct(car.m_OrientationMatrix * CVector(1, 0, 0));
	float z = diff.dotProduct(car.m_OrientationMatrix * CVector(0, 0, -1));

	//Behind us: turn around
	if(z < 0.0) return x > 0.0 ? 1.0 : -1.0;

	//The circle through the target that starts in the current direction
	float curvature = 2.0 * x / (x * x + z * z + 0.01);
	float wheelBase = fabsf(car.m_Wheel[0].m_NeutralPos.z - car.m_Wheel[2].m_NeutralPos.z);
	float steer = atanf(wheelBase * curvature);

	//Correct for the difference with how fast the car is really turning
	if(std::isfinite(turning)) steer += 1.0 * wheelBase * (curvature - turning);

	steer = car.getSteerInput(steer);
	if(steer > 1.0) steer = 1.0;
	if(steer < -1.0) steer = -1.0;
	return steer;
}
