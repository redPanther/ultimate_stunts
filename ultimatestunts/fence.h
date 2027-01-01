/***************************************************************************
                          fence.h  -  The fence around the track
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


#ifndef FENCE_H
#define FENCE_H

#include <memory>
#include <vector>

#include "vector.h"

class CTexture;

//Cars can't leave the area of the track. As in the original, one can see why: there is a high fence.
class CFence
{
public:
	CFence();
	~CFence();

	void reset(); //for a new game; the track has to be loaded

	//Draws the parts that are closer than range
	void draw(const CVector &center, float range);

protected:
	struct SPart
	{
		CVector from, to; //on the ground
		CVector inside; //the direction to the track
	};
	std::vector<SPart> m_Parts;
	std::unique_ptr<CTexture> m_Texture;
};

#endif
