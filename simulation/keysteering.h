/***************************************************************************
                          keysteering.h  -  Steering with keys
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



#ifndef KEYSTEERING_H
#define KEYSTEERING_H

#include "routefinder.h"

/*
A key is only up or down, but a stick can also be moved a bit. So a key would always mean to steer as
much as possible, which is far too much on a fast road. Here, a key steers a bit more than the road
needs at this place: a tap on a straight road is a small correction, and in a corner, the key can be held.
After some time, it becomes the full steering. At low speeds, with the handbrake, and against a slide,
there is more of it at once. Without a key, the car never steers.

Setting simulation:key_help
*/
class CKeySteering
{
public:
	//key: -1.0 (left), 0.0 or 1.0 (right). Returns the input for the car, with the same sign.
	float update(float key, const CCar &car, bool handbrake, float dt);

private:
	CRouteFinder m_Routes;
	bool m_Started = false;
	float m_Side = 0.0; //the key in the previous frame
	float m_Time = 0.0; //since it is down
};

#endif
