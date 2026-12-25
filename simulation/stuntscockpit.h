/***************************************************************************
                          stuntscockpit.h  -  Dashboards of the original Stunts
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

#ifndef STUNTSCOCKPIT_H
#define STUNTSCOCKPIT_H

#include <map>
#include <utility>
#include <vector>

#include "binbuffer.h"
#include "cstring.h"

/*
Draws the view out of a car of the original, from the files of the car: stda*.vsh (pictures),
stdb*.vsh (small parts that move) and car*.res (where they are). This doesn't use OpenGL.
The formats are described on https://wiki.stunts.hu (Resource file format, Car parameters)
*/
class CStuntsCockpit
{
public:
	//The picture of the original, which filled a screen of 4:3
	static constexpr int eWidth = 320, eHeight = 200;
	//More of the same at both sides, for wide screens
	static constexpr int eBorder = 60, eFullWidth = eWidth + 2 * eBorder;

	//useMirrors: the glass of the mirrors becomes transparent, so something can be drawn behind it
	bool load(const CBinBuffer &pictures, const CBinBuffer &parts, const CBinBuffer &data, bool useMirrors = false); //false if something is missing or damaged

	//The original only had painted mirrors
	struct SMirror
	{
		int x, y, w, h; //the smallest rectangle around the glass, in the pixels of getPixels
		int side; //-1 = outside at the left, 0 = in the car, 1 = outside at the right
		std::vector<std::pair<int, int>> rows; //first and last x of the glass, for every y
	};
	const std::vector<SMirror> &getMirrors() const { return m_Mirrors; }

	struct SState
	{
		float steer = 0.0; //-1.0 (left) .. 1.0 (right)
		float speed = 0.0; //m/s
		float engine = 0.0; //rad/s
		int gear = 1; //0 = reverse
		float time = 0.0; //s
	};
	bool update(const SState &state); //Whether the picture has changed

	//RGBA, eFullWidth * eHeight pixels, the first row is at the top
	const std::vector<unsigned char> &getPixels() const { return m_Pixels; }

	//The same with 4 times as many pixels in both directions: lines without large steps.
	//Only makes what has changed since the last time: rows first <= y < last of the result.
	static constexpr int eFineScale = 4;
	const std::vector<unsigned char> &getFinePixels(int &first, int &last);

private:
	struct SBitmap
	{
		int width = 0, height = 0;
		int centerX = 0, centerY = 0, x = 0, y = 0;
		std::vector<unsigned char> pixels; //numbers of colors
	};
	std::map<CString, SBitmap> m_Bitmaps;
	void loadBitmaps(const CBinBuffer &file);
	const SBitmap *get(const CString &name) const;

	struct SPoint
	{
		int x = 0, y = 0;
		bool operator==(const SPoint &p) const { return x == p.x && y == p.y; }
		bool operator!=(const SPoint &p) const { return !(*this == p); }
	};
	struct SMeter
	{
		SPoint center;
		std::vector<SPoint> tips; //of the needle
	};
	SMeter m_Speed, m_Engine;
	std::vector<SPoint> m_Digits; //instead of a needle
	std::vector<SPoint> m_Dots; //on the steering wheel, from the middle to the right
	std::vector<SPoint> m_Gears;
	int m_GearMiddle = 0;

	std::vector<unsigned char> m_Base, m_Pixels;
	std::vector<unsigned char> m_FineSource, m_Fine[2]; //what the fine pixels were made of; 2 and 4 times as fine
	void setPixel(int x, int y, unsigned int color);
	void draw(const SBitmap *bitmap, int x, int y, const SBitmap *mask = nullptr);
	void drawNeedle(const SMeter &meter, int number, const SPoint &pos);
	void makeBorders();

	struct SGlass
	{
		int x, y;
		unsigned int color; //of the painted picture
	};
	std::vector<SGlass> m_Glass;
	std::vector<SMirror> m_Mirrors;
	void findMirrors(const SBitmap &bitmap, const SBitmap *mask);
	void clearGlass();

	//The gears are only visible while they are changed
	int m_Gear = -1;
	float m_GearTime = -100.0, m_LastTime = 0.0;
	SPoint m_Knob;
	void moveKnob(int steps);

	std::vector<int> m_Shown; //what is in the picture now
};

#endif
