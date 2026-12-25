/***************************************************************************
                          trackmap.h  -  A small map with the cars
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

#ifndef TRACKMAP_H
#define TRACKMAP_H

class CMovingObject;

/*
The routes of the loaded track from above, with all cars, on a panel of its own: so it can be
seen in every weather and at every time of the day. Call it between uiBegin() and uiEnd().
The panel is as large as possible within w and h, and touches the upper edge and x, which is its left or
its right edge.
*/
void drawTrackMap(float x, bool fromRight, float top, float w, float h, const CMovingObject *own);

//The same with a panel of a fixed size, for other panels
void drawTrackMapInside(float x, float y, float w, float h, const CMovingObject *own);

#endif
