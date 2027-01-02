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

#include "cstring.h"
#include "texture.h"
#include "vector.h"

/*
The pictures come from tools/makecockpits.py, which tells what is in them. The sizes here have to fit to it.
They are fractions of the width of a window with 4:3, from the middle and from the lower edge: a wider window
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
		float steer = 0.0; //-1.0 .. 1.0
		int gear = 0; //0: reverse
		bool crashed = false;
	};
	void draw(unsigned int w, unsigned int h, const SState &state) const;

	static float getHeight(unsigned int h) { return 0.236 * h / 0.75; } //in the middle

private:
	std::unique_ptr<CTexture> m_Paint, m_Inside, m_Meter;
	bool m_Retro = false;

	static std::unique_ptr<CTexture> loadPicture(const CString &file, bool smooth);
};

#endif
