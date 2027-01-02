/***************************************************************************
                          drivingline.h  -  The best way over a track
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

#ifndef DRIVINGLINE_H
#define DRIVINGLINE_H

#include <functional>
#include <vector>

#include "vector.h"

class CCar;

struct SLinePoint
{
	//What the track is like here
	enum ePiece
	{
		eNormal,
		eLooping,
		eCorkscrew,
		eBlockedPipe,
		eSlalom,
		eMedian, //an obstacle in the middle of the road
		eJump,
		eGap //a jump without a road below
	};

	CVector pos;
	float mu = 0.0; //friction of the road surface
	float maxSpeed = 0.0; //limit of the track piece; <= 0 if there is none
	float minSpeed = 0.0; //for getting over a gap or through a looping; 0.0 = any speed is enough
	float speed = 0.0; //planned speed, including braking for what comes next
	int crest = 0; //how much the slope decreases here: the car can come loose from the road
	ePiece piece;
	bool roof = false; //a car that flies could land on top of it
};

/*
The line that the computer players follow over the main route of the track. It's
also used to find out what a human player has to expect.
*/
class CDrivingLine : public std::vector<SLinePoint>
{
public:
	float m_ObstacleSpeed = 1.0; //part of the normal speed around obstacles, for cars that steer slowly

	//route 0 is the main one. The other ones include a part of the route where they start and end.
	void create(unsigned int route = 0);

	//The speed for a car, with a skill (1.0 = as fast as possible) for every point.
	//cornersOnly: without the limits for jumps and other special track pieces.
	void planSpeed(const CCar &car, const std::function<float(unsigned int)> &getSkill, bool cornersOnly = false);

	//How far a car flies after a crest, if it goes at a certain speed
	static float getFlight(int crest, float speed);
	static float getSpeedForFlight(int crest, float distance);

	//Moves linePos to the closest point
	void updatePosition(unsigned int &linePos, const CVector &pos) const;
	unsigned int getAhead(unsigned int i, float distance) const;

	//Input of the steering wheel that brings the car to the target.
	//previousNose: direction of the car in the previous frame; it is updated.
	static float getSteering(const CCar &car, const CVector &target, CVector &previousNose);

	//The same with a known turning: 1/radius of what the car is doing now, negative to the left
	static float getSteering(const CCar &car, const CVector &target, float turning);

	//1/radius at a point, negative to the left. Ignores height differences.
	float getCurvature(unsigned int i) const;

	//Direction of the road, without its slope
	CVector getDirection(unsigned int i) const;

protected:
	SLinePoint::ePiece m_Piece = SLinePoint::eNormal; //of the points that are added now
	bool m_Roof = false; //the same

	void planGap(unsigned int edge);

	void addPoint(const CVector &pos, float mu, float maxSpeed = 0.0);
	void addCurve(CVector p1, const CVector &dir1, const CVector &p2, const CVector &dir2,
		float mu, float maxSpeed = 0.0);
};

#endif
