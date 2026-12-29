/***************************************************************************
                          roadsigns.h  -  Where the road signs are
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

#ifndef ROADSIGNS_H
#define ROADSIGNS_H

#include <vector>

#include "drivingline.h"
#include "vector.h"

struct SRoadSign
{
	//The order is that of the pictures in misc/signs.png
	enum eType
	{
		eCornerLeft,
		eCornerRight,
		eSharpLeft,
		eSharpRight,
		eDoubleLeft, //first to the left
		eDoubleRight,
		eLooping,
		eJump,
		eCorkscrew,
		eSlalom,
		eDanger,
		eSlippery,
		eChevronLeft, //boards at the outside of a corner
		eChevronRight
	};
	eType type;

	CVector position; //on the ground
	CVector facing; //towards the driver, horizontal
	float height = 0.0; //m, of the lower edge; only for boards, which are higher behind walls
	int speed = 0; //km/h, 0 = none
	bool recommended = false; //go at least this fast, instead of at most

	bool isChevron() const { return type == eChevronLeft || type == eChevronRight; }
};

//What comes next on a route
struct SPaceNote
{
	unsigned int begin, end; //points of the line
	SRoadSign::eType type;
	int speed; //km/h, 0 = none
	bool recommended; //go at least this fast, instead of at most
	bool isCorner;

	bool isWide() const { return isCorner && speed > 140; } //not worth a warning
};

//Corners that follow each other are one note
std::vector<SPaceNote> createPaceNotes(const CDrivingLine &line);
float getLineLength(const CDrivingLine &line, unsigned int from, unsigned int to);

//For all routes of the track that is loaded in theWorld
std::vector<SRoadSign> createRoadSigns();

#endif
