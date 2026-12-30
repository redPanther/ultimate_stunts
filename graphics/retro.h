/***************************************************************************
                          retro.h  -  Graphics like in 1990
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

#ifndef RETRO_H
#define RETRO_H

#include "usgl.h"

#include "cstring.h"
#include "image.h"

/*
The original Stunts had 320x200 pixels, and polygons with one color each. This style has:
- large pixels (their size is a setting) and few colors for the 3D scene (CRetroScreen). The instruments, names
  and menus stay sharp, because they have to be readable.
- textures that only consist of areas with one color (flattenImage)
- flat shading, one color for the sky, and no shadows or reflections (see the renderer)
The other graphics settings are not changed, so they are back when the style is switched off.
*/

bool isRetroStyle(); //from the settings

//How large the pixels of the scene are, in pixels of a screen with this height
int getRetroPixelSize(int screenHeight);

//Whether the dashboard of an imported car has the large pixels of the original
bool hasOldCockpit();

//Similar colors become one color, so grass is just green, but a road keeps its white lines.
//Transparency becomes on or off.
//maxDifference: two colors that differ less than this (0..255) are seen as similar.
//0: find a value that doesn't leave many small spots.
void flattenImage(RGBImageRec &image, float maxDifference = 0.0);

//The landscape at the horizon: large pixels with many different colors, like the painted one of the original.
//Makes the image smaller, so it has to be drawn with GL_NEAREST
void pixelateImage(RGBImageRec &image, int width);

//In 1990, roads had a yellow line in the middle, and none at the sides
bool isPavedRoad(const CString &filename); //has such lines
void flattenRoad(RGBImageRec &image); //instead of flattenImage()

//Grass, walls and curbs have the colors of 1990 too. false: use flattenImage()
bool flattenSpecial(RGBImageRec &image, const CString &filename);

//Draws the 3D scene with large pixels, in the current viewport
class CRetroScreen
{
public:
	CRetroScreen() {}
	~CRetroScreen();
	CRetroScreen(const CRetroScreen &) = delete;
	CRetroScreen &operator=(const CRetroScreen &) = delete;

	bool init(); //false: not supported

	//pixelSize: in pixels of the screen. Clears the picture.
	bool begin(int pixelSize);
	void end();

private:
	GLuint m_Program = 0, m_FrameBuffer = 0, m_Color = 0, m_Depth = 0;
	int m_W = 0, m_H = 0; //size of the textures
	int m_PixelSize = 1;
	GLint m_Viewport[4] = {0, 0, 0, 0}; //on the screen

	bool resize(int w, int h);
	void deleteTextures();
};

#endif
