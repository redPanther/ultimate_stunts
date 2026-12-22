/***************************************************************************
                          uidraw.cpp  -  Smooth 2D shapes and text for the user interface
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

#include <GL/gl.h>
#include <cmath>
#include <vector>

#include "texture.h"
#include "uidraw.h"
#include "uifontmetrics.h"

static CTexture *loadUIFont()
{
	static CTexture *font = nullptr;
	if(font != nullptr) return font;

	CParamList plist;
	SParameter p;
	p.name = "sizex";
	p.value = 1024;
	plist.push_back(p);
	p.name = "sizey";
	p.value = 1024;
	plist.push_back(p);

	font = new CTexture(nullptr);
	font->load("misc/menufont.png", plist);
	font->draw(); //binds the texture
	CTexture::setMipmapFilter();
	return font;
}

void uiBegin()
{
	loadUIFont();

	//These depend on the graphics settings, but we always need them
	glPushAttrib(GL_ENABLE_BIT | GL_COLOR_BUFFER_BIT | GL_LIGHTING_BIT | GL_CURRENT_BIT);
	glEnable(GL_BLEND);
	glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
	glShadeModel(GL_SMOOTH);
	glDisable(GL_CULL_FACE); //arrows to the left are mirrored
}

void uiEnd()
{
	glPopAttrib();
}

//Draws a convex shape with smooth edges, also when there is no anti-aliasing.
//The normals point outwards.
static void drawSmoothShape(const std::vector<float> &points, const std::vector<float> &normals,
	const SUIColor &color)
{
	unsigned int n = points.size() / 2;

	glBindTexture(GL_TEXTURE_2D, 0); //no texture
	glColor4f(color.r, color.g, color.b, color.a);
	glBegin(GL_POLYGON);
	for(unsigned int i=0; i < n; i++)
		glVertex2f(points[2*i] - 0.5*normals[2*i], points[2*i+1] - 0.5*normals[2*i+1]);
	glEnd();

	glBegin(GL_QUAD_STRIP);
	for(unsigned int j=0; j <= n; j++)
	{
		unsigned int i = j % n;
		glColor4f(color.r, color.g, color.b, color.a);
		glVertex2f(points[2*i] - 0.5*normals[2*i], points[2*i+1] - 0.5*normals[2*i+1]);
		glColor4f(color.r, color.g, color.b, 0.0);
		glVertex2f(points[2*i] + 0.5*normals[2*i], points[2*i+1] + 0.5*normals[2*i+1]);
	}
	glEnd();
}

void uiRoundRect(float x, float y, float w, float h, float radius, const SUIColor &color)
{
	if(w <= 0.0 || h <= 0.0) return;
	if(radius > 0.5*w) radius = 0.5*w;
	if(radius > 0.5*h) radius = 0.5*h;

	const int steps = 8; //per corner
	std::vector<float> points, normals;
	for(int corner=0; corner < 4; corner++)
	{
		float cx = (corner == 0 || corner == 3) ? x + w - radius : x + radius;
		float cy = (corner < 2) ? y + h - radius : y + radius;
		for(int i=0; i <= steps; i++)
		{
			float angle = 0.5*M_PI * (corner + float(i)/steps);
			float nx = cos(angle), ny = sin(angle);
			points.push_back(cx + radius*nx);
			points.push_back(cy + radius*ny);
			normals.push_back(nx);
			normals.push_back(ny);
		}
	}
	drawSmoothShape(points, normals, color);
}

void uiArrow(float x, float y, float size, const SUIColor &color)
{
	float s = fabsf(size), dir = size > 0.0 ? 1.0 : -1.0;
	const float shape[] = {0.45, 0.0,  -0.35, 0.5,  -0.35, -0.5};
	const float normal[] = {1.0, 0.0,  -0.7, 0.7,  -0.7, -0.7};

	std::vector<float> points, normals;
	for(int i=0; i < 3; i++)
	{
		points.push_back(x + dir*s*shape[2*i]);
		points.push_back(y + s*shape[2*i+1]);
		normals.push_back(dir*normal[2*i]);
		normals.push_back(normal[2*i+1]);
	}
	drawSmoothShape(points, normals, color);
}

float uiTextWidth(const CString &text, float size)
{
	float ret = 0.0;
	for(unsigned int i=0; i < text.length(); i++)
		ret += uiFontWidth[(unsigned char)text[i]];
	return ret * size;
}

void uiText(float x, float y, float size, const CString &text,
	const SUIColor &color, eUIAlign align)
{
	if(align == eUICenter) x -= 0.5 * uiTextWidth(text, size);
	if(align == eUIRight)  x -= uiTextWidth(text, size);

	//The middle of upper case letters is 0.36 above the base line
	x = floorf(x + 0.5);
	y = floorf(y - 0.36*size + 0.5) - uiFontDescent*size;

	loadUIFont()->draw();
	glColor4f(color.r, color.g, color.b, color.a);
	glBegin(GL_QUADS);
	for(unsigned int i=0; i < text.length(); i++)
	{
		unsigned char c = text[i];
		float u = (c % 16) / 16.0, v = 1.0 - (c / 16 + 1) / 16.0, d = 1.0/16.0;
		float x0 = x - uiFontLeft*size, cell = uiFontCell*size;
		glTexCoord2f(u  , v  ); glVertex2f(x0     , y);
		glTexCoord2f(u+d, v  ); glVertex2f(x0+cell, y);
		glTexCoord2f(u+d, v+d); glVertex2f(x0+cell, y+cell);
		glTexCoord2f(u  , v+d); glVertex2f(x0     , y+cell);
		x += uiFontWidth[c] * size;
	}
	glEnd();
}
