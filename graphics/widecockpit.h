/***************************************************************************
                          widecockpit.h  -  A cockpit that fills the whole width of the screen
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

#ifndef WIDECOCKPIT_H
#define WIDECOCKPIT_H

#include <memory>
#include <vector>

#include "cstring.h"
#include "texture.h"
#include "uidraw.h"
#include "vector.h"

class CLConfig;

/*
The pictures come from tools/makecockpits.py, which tells what is in them. The file NAME.conf tells where the
needles and other moving parts are; see doc/cars.md.
All sizes are fractions of the width of a window with 4:3, from the middle and from the lower edge: a wider window
shows more at the sides.
*/
class CWideCockpit
{
public:
	//In wider and narrower parts of a split screen, there are only the gauges
	static bool isPossible(unsigned int w, unsigned int h) { return w >= 1.1 * h && w <= 2.56 * h; }

	bool load(const CString &name); //without extension. false: there is no such cockpit

	struct SState
	{
		CVector paint; //of the car, 0.0 .. 1.0
		float speed = 0.0; //m/s
		float engine = 0.0; //rad/s
		float gas = 0.0; //0.0 .. 1.0
		float steer = 0.0; //-1.0 .. 1.0
		int gear = 0; //0: reverse
		bool crashed = false;
		float time = 0.0; //s, for movements
	};
	void draw(unsigned int w, unsigned int h, const SState &state);

	//A place in the board for CMessageLine; pixels from the lower left corner
	struct SDisplay
	{
		float x = 0.0, y = 0.0, w = 0.0, h = 0.0;
		SUIColor color = SUIColor(1, 1, 1);
	};
	bool getDisplay(unsigned int w, unsigned int h, SDisplay &display) const; //false: this car has none

	static float getHeight(unsigned int h) { return 0.236 * h / 0.75; } //in the middle

private:
	bool m_Retro = false;

	//The left half is a mirror image of the right one, if it has no own picture. Left ones are stored mirrored too.
	std::unique_ptr<CTexture> m_Paint, m_Inside, m_InsideLeft;
	std::unique_ptr<CTexture> m_Meter, m_Wheel, m_Knob, m_Gate; //not every car has them
	CVector m_MeterPos, m_MeterSize;
	CVector m_DisplayPos, m_DisplaySize; //its middle
	SUIColor m_DisplayColor = SUIColor(1, 1, 1);

	struct SNeedle
	{
		float x = 0.0, y = 0.0, length = 0.0; //no length: there is no such needle
		float angle0 = 0.0, angle1 = 0.0; //rad, clockwise from the top
		float max = 1.0; //at angle1
		SUIColor color = SUIColor(1, 1, 1);
	};
	SNeedle m_Speed, m_Engine, m_Boost; //km/h, rpm, 0.0 .. 1.0
	SNeedle m_Throttle; //not a needle, but a lever with a knob; 0.0 .. 1.0
	static SNeedle loadNeedle(const CLConfig &conf, const CString &section);

	//A wheel is a picture that turns, or only a mark on a wheel in the other pictures
	float m_WheelX = 0.0, m_WheelY = 0.0, m_WheelRadius = 0.0, m_WheelAngle = 0.0;
	std::vector<unsigned char> m_WheelPixels, m_TurnedPixels; //for large pixels, which can't simply be turned
	GLuint m_TurnedTexture = 0;
	float m_TurnedAngle = -100.0;

	//Numbers; size 0.0: none
	float m_SpeedX = 0.0, m_GearX = 0.0, m_NumberY = 0.0, m_NumberSize = 0.0;
	int m_Digits = 3; //of the speed
	bool m_HasGearNumber = false, m_HasUnit = false;
	SUIColor m_NumberColor = SUIColor(1, 1, 1);

	//R and D; size 0.0: none
	float m_ReverseX = 0.0, m_ForwardX = 0.0, m_LetterY = 0.0, m_LetterSize = 0.0;
	SUIColor m_LetterColor = SUIColor(1, 1, 1);

	//A row of bars that follows the gas: only the ones that are on, because the picture shows all of them dark
	struct SBars
	{
		int count = 0; //0: none
		float x = 0.0, y = 0.0, step = 0.0, width = 0.0; //of the first one
		float height0 = 0.0, height1 = 0.0; //of the first and of the last one
		SUIColor color = SUIColor(1, 1, 1);
	} m_Power;

	//The gate of the gears: three columns and rows. Gear 0 is reverse
	float m_GateX = 0.0, m_GateColumn = 0.0, m_GateMiddle = 0.0, m_GateRow = 0.0, m_KnobSize = 0.0;
	float m_KnobX = 0.0, m_KnobY = 0.0; //of the knob now
	void moveKnob(float distance, int gear);

	//As in the original, the gate comes up from the lower edge when the gear changes, and disappears again
	float m_GateHeight = 0.0; //1.0: completely visible
	int m_LastGear = -1;
	float m_GearTime = 0.0; //s; of the last change

	float m_LastTime = -100.0, m_BoostValue = 0.0, m_ThrottleValue = 0.0;
	void updateTime(const SState &state);

	//What is drawn with the large pixels of the pictures
	struct SGrid
	{
		float middle, unit, pixel;
	};
	void drawNeedle(const SGrid &g, const SNeedle &n, float value) const;
	void drawLever(const SGrid &g, const SNeedle &n, float value) const;
	void drawBars(const SGrid &g, const SBars &bars, float value) const;
	void drawWheel(const SGrid &g, float angle);
	void drawBlock(const SGrid &g, float x, float y, float size, const SUIColor &color) const;

	static std::unique_ptr<CTexture> loadPicture(const CString &file, bool smooth);

public:
	CWideCockpit() = default;
	~CWideCockpit();
	CWideCockpit(const CWideCockpit &) = delete;
	CWideCockpit &operator=(const CWideCockpit &) = delete;
};

#endif
