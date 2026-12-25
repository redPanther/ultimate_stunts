/***************************************************************************
                          holidayscene.h  -  Decoration of the track on holidays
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



#ifndef HOLIDAYSCENE_H
#define HOLIDAYSCENE_H

#include <vector>

#include "vector.h"

class CHolidayScene
{
public:
	void reset(); //for the track that is loaded in theWorld

	//Decorated firs next to the road at Christmas. Nobody can crash into them.
	void drawTrees(const CVector &center, float range);

	//Fireworks at New Year, in front of the camera. low: earlier and lower, to see them out of a car
	void updateFireworks(const CVector &camera, const CVector &direction, bool low);
	void drawFireworks() const;

private:
	struct STree
	{
		CVector position;
		float height, angle;
	};
	std::vector<STree> m_Trees;
	bool m_TreesFound = false;
	void findTrees();

	struct SRocket
	{
		CVector place; //where it explodes
		CVector color, color2;
		float start; //s
		float size; //m
		std::vector<CVector> directions; //of the sparks
	};
	std::vector<SRocket> m_Rockets;
	float m_NextRocket = 0.0, m_LastTime = 0.0;
};

#endif
