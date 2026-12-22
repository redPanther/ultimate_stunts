/***************************************************************************
                          signs.h  -  Draws the road signs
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

#ifndef SIGNS_H
#define SIGNS_H

#include <vector>

#include "roadsigns.h"

class CTexture;

class CSigns
{
public:
	CSigns();
	~CSigns();

	void reset(); //for a new game; the track has to be loaded
	void update(); //cars can knock them over

	//Draws the ones that are closer than range
	void draw(const CVector &center, float range);

	//On the screen, between uiBegin() and uiEnd(): only the picture, or the plate with a speed
	void drawIcon(SRoadSign::eType type, float x, float y, float size, float alpha = 1.0);
	void drawSpeedIcon(int speed, bool recommended, float x, float y, float size, float alpha = 1.0);

protected:
	struct SState
	{
		SRoadSign sign;
		bool falling = false;
		CVector fallDirection;
		float angle = 0.0; //rad, 0.0 = upright
	};
	std::vector<SState> m_Signs;
	CTexture *m_Texture;

	void loadTexture();
	void drawSign(const SState &s) const;
	void drawFlat(int picture, float x, float y, float size, float alpha);
};

#endif
