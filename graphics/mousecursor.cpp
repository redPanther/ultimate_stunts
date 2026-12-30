/***************************************************************************
                          mousecursor.cpp  -  A mouse cursor texture
                             -------------------
    begin                : zo aug 26 2007
    copyright            : (C) 2007 by CJP
    email                : cornware-cjp@users.sourceforge.net
 ***************************************************************************/

/***************************************************************************
 *                                                                         *
 *   This program is free software; you can redistribute it and/or modify  *
 *   it under the terms of the GNU General Public License as published by  *
 *   the Free Software Foundation; either version 2 of the License, or     *
 *   (at your option) any later version.                                   *
 *                                                                         *
 ***************************************************************************/
#include <cstdio>
#include "usgl.h"
#include "debug.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <vector>

#include "mousecursor.h"

#define SIZE 128 //pixels of the texture
#define BORDER 1.6 //units; the arrow has a height of 20

struct SPoint
{
	float x, y;
};
//The tip is at 0,0; y goes down
static const SPoint arrow[] = {{0, 0}, {0, 16.6}, {3.9, 12.9}, {6.7, 19.4}, {9.7, 18.1}, {6.9, 11.8}, {12.2, 11.8}};
#define NUM_POINTS int(sizeof(arrow) / sizeof(arrow[0]))

//Negative inside the arrow
static float getDistance(float x, float y)
{
	float ret = 1000.0;
	bool inside = false;
	for(int i = 0; i < NUM_POINTS; i++)
	{
		const SPoint &a = arrow[i], &b = arrow[(i + 1) % NUM_POINTS];
		const float dx = b.x - a.x, dy = b.y - a.y;
		const float t = std::clamp(((x - a.x) * dx + (y - a.y) * dy) / (dx * dx + dy * dy), 0.0f, 1.0f);
		ret = std::min(ret, hypotf(x - a.x - t * dx, y - a.y - t * dy));
		if((a.y > y) != (b.y > y) && x < a.x + (y - a.y) * dx / dy) inside = !inside;
	}
	return inside ? -ret : ret;
}

CMouseCursor::CMouseCursor() : CTexture(nullptr)
{
	debugPrint("Creating OpenGL mouse cursor\n");

	//sets m_Loaded -> texture unloads properly
	CDataObject::load("<MouseCursor>", CParamList());

	//White with a dark border, so it can be seen everywhere
	std::vector<unsigned char> data(4 * SIZE * SIZE);
	const float pixel = float(UNITS) / SIZE;
	for(int y = 0; y < SIZE; y++)
		for(int x = 0; x < SIZE; x++)
		{
			const float distance = getDistance((x + 0.5) * pixel - MARGIN, (y + 0.5) * pixel - MARGIN) / pixel;
			const float white = std::clamp(0.5f - distance, 0.0f, 1.0f);
			const float border = std::clamp(0.5f - distance + float(BORDER) / pixel, 0.0f, 1.0f);
			unsigned char *out = &data[4 * (x + SIZE * y)];
			out[0] = out[1] = out[2] = (unsigned char)(20.0 + 235.0 * white);
			out[3] = (unsigned char)(255.0 * border);
		}

	glGenTextures(1, &m_Texture);
	glBindTexture(GL_TEXTURE_2D, m_Texture);
	glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, SIZE, SIZE, 0, GL_RGBA, GL_UNSIGNED_BYTE, data.data());
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
	setMipmapFilter();
}

CMouseCursor::~CMouseCursor()
{
}
