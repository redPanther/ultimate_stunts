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

#include <vector>

#include "cstring.h"

/*
All coordinates are in pixels, with y upwards, relative to the current modelview
matrix. Call the drawing functions between uiBegin() and uiEnd().
*/

struct SUIColor
{
	float r, g, b, a;
	SUIColor(float red, float green, float blue, float alpha = 1.0) :
		r(red), g(green), b(blue), a(alpha) {}
};

//The common look of all menus
extern const SUIColor uiPanelColor, uiSelectedColor, uiAccentColor, uiControlColor,
	uiTextColor, uiDimTextColor, uiHighlightColor;

//1.0 for a window of 800x600; multiply all sizes with this
float uiUnit();

void uiBegin();
void uiEnd();

//The same on top of a 3D picture, for the whole window
void uiBeginOverlay();
void uiEndOverlay();

//radius is limited to half of the size, so a large radius gives a pill or a circle
void uiRoundRect(float x, float y, float w, float h, float radius, const SUIColor &color);

//An arrow head around x,y; pointing to the right, or to the left if size is negative
void uiArrow(float x, float y, float size, const SUIColor &color);

enum eUIAlign
{
	eUILeft,
	eUICenter,
	eUIRight
};

float uiTextWidth(const CString &text, float size);

//y is the vertical middle of the text
void uiText(float x, float y, float size, const CString &text,
	const SUIColor &color, eUIAlign align = eUILeft);

//A star with five points; not filled: only its outline
void uiStar(float x, float y, float size, const SUIColor &color, bool filled = true);

//A medal with a ribbon around x,y; size is the diameter of the disc
void uiMedal(float x, float y, float size, const SUIColor &color);

//Any convex shape: x,y pairs, counterclockwise
void uiPolygon(const std::vector<float> &points, const SUIColor &color);

//Yellow and black stripes; shift moves them (1.0 = one pair of stripes)
void uiHazardStripes(float x, float y, float w, float h, float shift = 0.0);

//A dark fringe that gets transparent upwards (h > 0) or downwards (h < 0)
void uiShade(float x, float y, float w, float h, float alpha);

//The name of the game, with a given width; y is its lower edge
void uiLogo(float x, float y, float w, float alpha = 1.0);
#define UI_LOGO_RATIO 0.305 //height / width

//A picture that fills this area; what doesn't fit is cut off at the sides or below.
//file: without extension. There are two of them: .jpg, and _retro.png with large pixels.
void uiPicture(const CString &file, float x, float y, float w, float h, float alpha = 1.0);

//A driver without a picture; r: radius
void uiHelmet(float x, float y, float r, const SUIColor &color);

//The needle of a meter: from the origin upwards, and a shorter part downwards
void uiNeedle(float length, float tail, float halfWidth, const SUIColor &color);

//Smaller, and shortened if necessary, when it is wider than maxWidth
void uiTextFit(float x, float y, float size, const CString &text,
	const SUIColor &color, float maxWidth, eUIAlign align = eUILeft);

//Splits a text into lines that are not wider than the given width
std::vector<CString> uiWrap(const CString &text, float size, float width);

//Background and title (at the top) of a dialog box
void uiDialog(float w, float h, const CString &title);
void uiButton(float x, float y, float w, float h, const CString &label, bool selected);

#endif
