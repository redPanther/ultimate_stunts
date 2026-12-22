/***************************************************************************
                          uidraw.h  -  Smooth 2D shapes and text for the user interface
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

#ifndef UIDRAW_H
#define UIDRAW_H

#include "cstring.h"

/*
All coordinates are in pixels, with y upwards, relative to the current modelview
matrix. Call the drawing functions between uiBegin() and uiEnd().
*/

struct SUIColor
{
	float r, g, b, a;
	SUIColor(float red, float green, float blue, float alpha=1.0) :
		r(red), g(green), b(blue), a(alpha) {}
};

void uiBegin();
void uiEnd();

//radius is limited to half of the size, so a large radius gives a pill or a circle
void uiRoundRect(float x, float y, float w, float h, float radius, const SUIColor &color);

//An arrow head around x,y; pointing to the right, or to the left if size is negative
void uiArrow(float x, float y, float size, const SUIColor &color);

enum eUIAlign {eUILeft, eUICenter, eUIRight};

float uiTextWidth(const CString &text, float size);

//y is the vertical middle of the text
void uiText(float x, float y, float size, const CString &text,
	const SUIColor &color, eUIAlign align=eUILeft);

#endif
