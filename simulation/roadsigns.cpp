/***************************************************************************
                          roadsigns.cpp  -  Where the road signs are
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

#include "roadsigns.h"
#include "collisiondetector.h"
#include "usmacros.h"
#include "world.h"

#define SIGN_DISTANCE 115.0 //m before a corner, if there is enough room
#define MIN_DISTANCE 25.0
#define GOOD_DISTANCE 70.0 //if there is no place this far before a corner, look further away
#define MORE_DISTANCE 90.0 //for example in front of a tunnel
#define MIN_CURVATURE (1.0 / 160.0)
#define MIN_ANGLE 0.45 //rad; less is not a corner
#define DOUBLE_DISTANCE 25.0 //between two corners with one sign
#define SLOW_SPEED 70 //km/h; for these corners, there are signs at both sides, and further away
#define SLOW_DISTANCE 160.0
#define CREST_DISTANCE 100.0 //m between a crest and a corner that belong together
#define CREST_FLIGHT 12.0 //m; the car can fly this far into a corner without leaving the road
#define MIN_CREST_SPEED 40 //km/h
#define BOARD_HEIGHT 0.7 //m, of the lower edge

//Height of the ground at the place of a position, close to its own height
static const CCollisionFace *findGround(const CVector &pos, float &height)
{
	const CCollisionFace *face = theWorld->m_Detector.getGroundFace(pos + CVector(0, 1.0, 0));
	if(face == nullptr || face->nor.y < 0.5) return nullptr;
	height = (face->d - face->nor.x * pos.x - face->nor.z * pos.z) / face->nor.y;
	return face;
}

//Can the driver see it from a point of the line?
static bool isVisible(const CVector &from, const CVector &to)
{
	CVector eye = from + CVector(0, 1.3, 0), diff = to + CVector(0, 3.0, 0) - eye;
	float distance = diff.abs();
	if(distance < 1.0) return true;
	float hit = theWorld->m_Detector.getLineDistance(eye, diff.normal());
	return hit < 0.0 || hit > distance - 0.5;
}

//Are there no walls where the picture of a sign will be? side: to its edge. low: of the lowest part
static bool hasRoom(const CVector &pos, const CVector &side, float low)
{
	for(float height : {low, 3.3f, 4.2f, 5.4f})
		for(float sign : {1.0, -1.0}) //walls can only be seen from one side
		{
			const float distance = theWorld->m_Detector.getLineDistance(pos + CVector(0, height, 0) - sign * side, sign * side.normal());
			if(distance >= 0.0 && distance < 2.0 * side.abs()) return false;
		}
	return true;
}

//Next to the road at a point of the line. side: 1.0 = right, -1.0 = left
//wall: only for signs, not for boards. It becomes true if there is a place, but with a wall or a ceiling
static bool findRoadside(const std::vector<CDrivingLine> &all, const CDrivingLine &line, unsigned int i, float side, CVector &result, bool *wall = nullptr)
{
	CVector center = line[i].pos;
	CVector right = side * line.getDirection(i).crossProduct(CVector(0, 1, 0));
	if(right.abs2() < 0.5) return false;

	float height = center.y;
	const CCollisionFace *road = nullptr;
	for(float above : {0.0, 2.0, 4.0, 7.0}) //the line can be below the surface of ramps and banked corners
		if(road == nullptr) road = findGround(center + CVector(0, above, 0), height);
	if(road == nullptr || road->material == nullptr) return false;
	CMaterial::eSurface surface = road->material->m_Surface;

	CVector edge = center + 3.0 * right;
	edge.y = height;
	bool found = false;
	for(float offset = 3.0; offset < 16.0 && !found; offset += 0.5)
	{
		CVector pos = center + offset * right;
		pos.y = edge.y;
		float y = pos.y;
		const CCollisionFace *ground = findGround(pos, y);
		if(ground == nullptr || ground->isWater || fabsf(y - edge.y) > 1.2)
		{
			//A bridge: at its edge
			result = edge;
			found = true;
		}
		else if(ground->material != nullptr && ground->material->m_Surface != surface)
		{
			result = pos + 1.6 * right;
			result.y = y;
			ground = findGround(result, y);
			if(ground == nullptr || ground->isWater || fabsf(y - pos.y) > 1.2) result = pos;
			else result.y = y;
			found = true;
		}
		pos.y = y;
		edge = pos;
	}
	if(!found) return false;

	//Not in a tunnel, and not on another part of the road. Below 2.3 m, there can be the railing of a bridge.
	//Boards can also stand behind the higher one of a corkscrew
	float ceiling = theWorld->m_Detector.getLineDistance(result + CVector(0, 1.0, 0), CVector(0, 1, 0));
	if((ceiling >= 0.0 && ceiling < 14.0) || !hasRoom(result, 1.6 * right, wall != nullptr ? 2.3 : 3.3))
	{
		if(wall != nullptr) *wall = true;
		return false;
	}
	for(const CDrivingLine &other : all)
		for(const SLinePoint &p : other)
		{
			CVector diff = p.pos - result;
			if(fabsf(diff.y) > 8.0) continue;
			diff.y = 0.0;
			if(diff.abs() < 4.2) return false;
		}
	return true;
}

static int toSpeed(float speed)
{
	return 10 * int(0.36 * speed);
}

//A car that comes loose from the road at a crest can't steer: it has to land before the corner
static int getCrestSpeed(const CDrivingLine &line, unsigned int begin, unsigned int end)
{
	float distance = 0.0, speed = 1000.0;
	for(unsigned int i = begin; i < (begin + end) / 2; i++) //a crest in the corner
		if(line[i].crest > 0) speed = std::min(speed, CDrivingLine::getSpeedForFlight(line[i].crest, CREST_FLIGHT));
	for(unsigned int i = begin; i > 0 && distance < CREST_DISTANCE; i--)
	{
		if(line[i].crest > 0)
			speed = std::min(speed, CDrivingLine::getSpeedForFlight(line[i].crest, distance + CREST_FLIGHT));
		distance += (line[i].pos - line[i - 1].pos).abs();
	}
	return std::max(MIN_CREST_SPEED, toSpeed(speed));
}

static std::vector<SPaceNote> findEvents(const CDrivingLine &line)
{
	std::vector<SPaceNote> ret;
	unsigned int size = line.size() > 90 ? line.size() - 90 : 0; //not the part after the finish

	for(unsigned int i = 1; i < size; i++)
	{
		SLinePoint::ePiece piece = line[i].piece;
		if(piece != SLinePoint::eNormal)
		{
			if(piece == line[i - 1].piece) continue;
			SPaceNote e = {i, i, SRoadSign::eDanger, 0, false, false};
			while(e.end + 1 < size && line[e.end + 1].piece == piece) e.end++;
			switch(piece)
			{
				case SLinePoint::eLooping:
					e.type = SRoadSign::eLooping;
					e.speed = 170;
					e.recommended = true;
					break;
				case SLinePoint::eCorkscrew:
					e.type = SRoadSign::eCorkscrew;
					e.speed = 110;
					e.recommended = true;
					break;
				case SLinePoint::eGap:
					e.type = SRoadSign::eJump;
					e.speed = 130;
					e.recommended = true;
					break;
				case SLinePoint::eJump: e.type = SRoadSign::eJump; break;
				case SLinePoint::eSlalom:
					e.type = SRoadSign::eSlalom;
					e.speed = 70;
					break;
				default: break;
			}
			ret.push_back(e);
			continue;
		}

		//Another surface
		if(line[i].mu < 0.5 && line[i - 1].mu >= 0.5) ret.push_back({i, i, SRoadSign::eSlippery, 0, false, false});

		float curvature = line.getCurvature(i);
		if(fabsf(curvature) < MIN_CURVATURE) continue;
		if(!ret.empty() && ret.back().isCorner && i <= ret.back().end) continue;

		unsigned int end = i;
		float angle = 0.0, strongest = 0.0, speed = 1000.0;
		while(end < size && line[end].piece == SLinePoint::eNormal && line.getCurvature(end) * curvature > 0.0 &&
			fabsf(line.getCurvature(end)) >= MIN_CURVATURE)
		{
			float c = fabsf(line.getCurvature(end));
			angle += c * (line[end].pos - line[end - 1].pos).abs();
			strongest = std::max(strongest, c);
			speed = std::min(speed, sqrtf(0.8f * 1.7f * 9.81f * theWorld->m_Conditions.grip * line[end].mu / c));
			end++;
		}
		if(angle > MIN_ANGLE)
		{
			bool left = curvature < 0.0, sharp = strongest > 1.0 / 50.0;
			int kmh = std::min(std::max(30, toSpeed(speed)), getCrestSpeed(line, i, end));
			SPaceNote e = {i, end, SRoadSign::eCornerLeft, kmh, false, true};
			if(sharp) e.type = left ? SRoadSign::eSharpLeft : SRoadSign::eSharpRight;
			else e.type = left ? SRoadSign::eCornerLeft : SRoadSign::eCornerRight;
			ret.push_back(e);
		}
		i = end;
	}
	return ret;
}

float getLineLength(const CDrivingLine &line, unsigned int from, unsigned int to)
{
	float ret = 0.0;
	for(unsigned int i = from + 1; i <= to && i < line.size(); i++) ret += (line[i].pos - line[i - 1].pos).abs();
	return ret;
}

//Different routes share parts of the road, but one sign is enough
static void addSign(const SRoadSign &sign, std::vector<SRoadSign> &signs)
{
	for(const SRoadSign &s : signs)
	{
		if(s.facing.dotProduct(sign.facing) < 0.5) continue;
		float distance = (s.position - sign.position).abs();
		if(distance < 6.0 || (distance < 40.0 && !sign.isChevron() && s.type == sign.type && fabsf((s.position - sign.position).dotProduct(sign.facing)) > 1.0)) return; //not the other side of the road
	}
	signs.push_back(sign);
}

//Is there something in the picture of a board at this height, or directly in front of it?
static bool isBoardHidden(const SRoadSign &s, float height)
{
	const CVector middle = s.position + CVector(0, height, 0), side = 1.3 * s.facing.crossProduct(CVector(0, 1, 0)).normal();
	auto isWall = [](const CVector &a, const CVector &b)
	{
		for(const auto &[from, to] : {std::make_pair(a, b), std::make_pair(b, a)}) //walls can only be seen from one side
		{
			const float distance = theWorld->m_Detector.getLineDistance(from, (to - from).normal());
			if(distance >= 0.0 && distance < (to - from).abs()) return true;
		}
		return false;
	};
	if(isWall(middle - side, middle + side)) return true;
	for(float x : {-1.0, 0.0, 1.0})
		if(isWall(middle + x * side, middle + x * side + 3.0 * s.facing)) return true;
	return false;
}

static float getBoardHeight(const SRoadSign &s)
{
	const float step = 0.1, highest = 3.3; //there is always room above this, see findRoadside
	if(!isBoardHidden(s, BOARD_HEIGHT)) return BOARD_HEIGHT;
	float ret = BOARD_HEIGHT + step;
	while(ret < highest && isBoardHidden(s, ret)) ret += step;
	return ret + step;
}

//The boards at the outside of a corner
static void addChevrons(const std::vector<CDrivingLine> &all, const CDrivingLine &line, const SPaceNote &e, std::vector<SRoadSign> &signs)
{
	bool left = line.getCurvature((e.begin + e.end) / 2) < 0.0;
	float radius = 1.0 / std::max(0.001f, fabsf(line.getCurvature((e.begin + e.end) / 2)));
	float spacing = radius < 50.0 ? 10.0 : 20.0, next = 0.3 * radius, distance = 0.0;
	for(unsigned int i = e.begin + 1; i < e.end; i++)
	{
		distance += (line[i].pos - line[i - 1].pos).abs();
		if(distance < next) continue;
		next += spacing;

		SRoadSign s;
		s.type = left ? SRoadSign::eChevronLeft : SRoadSign::eChevronRight;
		s.speed = 0;
		s.recommended = false;
		unsigned int before = i > 5 ? i - 5 : 0;
		if(!findRoadside(all, line, i, left ? 1.0 : -1.0, s.position) || !isVisible(line[before].pos, s.position)) continue;
		CVector view = line[before].pos - s.position;
		view.y = 0.0;
		s.facing = view.normal();
		s.height = getBoardHeight(s);
		addSign(s, signs);
	}
}

//Several corners, one sign. n becomes the number of the last one
static SPaceNote joinCorners(const CDrivingLine &line, const std::vector<SPaceNote> &events, unsigned int &n)
{
	SPaceNote e = events[n];
	bool left = line.getCurvature((e.begin + e.end) / 2) < 0.0;
	while(n + 1 < events.size() && events[n + 1].isCorner &&
		getLineLength(line, e.end, events[n + 1].begin) < DOUBLE_DISTANCE)
	{
		n++;
		if((line.getCurvature((events[n].begin + events[n].end) / 2) < 0.0) != left)
			e.type = left ? SRoadSign::eDoubleLeft : SRoadSign::eDoubleRight;
		e.speed = std::min(e.speed, events[n].speed);
		e.end = events[n].end;
	}
	return e;
}

std::vector<SPaceNote> createPaceNotes(const CDrivingLine &line)
{
	std::vector<SPaceNote> events = findEvents(line), ret;
	for(unsigned int n = 0; n < events.size(); n++)
		ret.push_back(events[n].isCorner ? joinCorners(line, events, n) : events[n]);
	return ret;
}

static void addSigns(const std::vector<CDrivingLine> &all, const CDrivingLine &line, std::vector<SRoadSign> &ret)
{
	std::vector<SPaceNote> events = findEvents(line);

	unsigned int free = 7; //the first point where a sign can be: just after the start
	for(unsigned int n = 0; n < events.size(); n++)
	{
		SPaceNote e = events[n];
		unsigned int end = e.end;
		if(e.isCorner)
		{
			unsigned int first = n;
			e = joinCorners(line, events, n);
			end = e.end;
			for(unsigned int i = first; i <= n; i++) addChevrons(all, line, events[i], ret);
		}

		//As far away as possible, but after the previous corner
		int last = int(e.begin), first = last;
		float distance = 0.0;
		bool slow = e.isCorner && e.speed <= SLOW_SPEED;
		while(first > int(free) && distance < (slow ? SLOW_DISTANCE : SIGN_DISTANCE))
		{
			distance += (line[first].pos - line[first - 1].pos).abs();
			first--;
		}
		bool wall = false;
		auto place = [&](int i)
		{
			if(line[i].piece != SLinePoint::eNormal || fabsf(line.getCurvature(i)) > MIN_CURVATURE) return false;
			SRoadSign s;
			s.type = e.type;
			s.speed = e.speed;
			s.recommended = e.recommended;
			s.facing = -1.0 * line.getDirection(i);
			unsigned int before = i > 12 ? i - 12 : 0;
			bool found = false;
			for(float side : {1.0, -1.0})
			{
				if((found && !slow) || !findRoadside(all, line, i, side, s.position, &wall) || !isVisible(line[before].pos, s.position)) continue;
				addSign(s, ret);
				found = true;
			}
			return found;
		};
		bool found = e.isWide();
		int i = first;
		for(; i < last && !found && getLineLength(line, i, last) >= GOOD_DISTANCE; i += 2) found = place(i);
		for(int j = first - 2; wall && j >= int(free) && !found && getLineLength(line, j, first) < MORE_DISTANCE; j -= 2) found = place(j);
		for(; i < last && !found && getLineLength(line, i, last) >= MIN_DISTANCE; i += 2) found = place(i);
		for(; wall && i < last && !found; i += 2) found = place(i); //a tunnel that ends just before the corner
		free = std::max(free, end + 2);
	}
}

std::vector<SRoadSign> createRoadSigns()
{
	std::vector<SRoadSign> ret;
	if(theWorld->getTrack() == nullptr) return ret;

	std::vector<CDrivingLine> lines(theWorld->getTrack()->m_Routes.size());
	for(unsigned int i = 0; i < lines.size(); i++) lines[i].create(i);
	for(const CDrivingLine &line : lines) addSigns(lines, line, ret);
	return ret;
}
