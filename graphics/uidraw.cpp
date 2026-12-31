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

#include "holiday.h"
#include "usgl.h"
#include <cmath>
#include <vector>

#include <algorithm>
#include <cmath>
#include <map>
#include <memory>

#include "retro.h"
#include "texture.h"
#include "uidraw.h"
#include "uifontmetrics.h"
#include "utf8.h"
#include "winsystem.h"

const SUIColor uiPanelColor(0.02, 0.05, 0.10, 0.78);
const SUIColor uiSelectedColor(0.15, 0.35, 0.65, 0.55);
const SUIColor uiAccentColor(0.16, 0.50, 0.95, 1.0);
const SUIColor uiControlColor(0.17, 0.22, 0.31, 1.0);
const SUIColor uiTextColor(0.88, 0.92, 0.97, 1.0);
const SUIColor uiDimTextColor(0.58, 0.66, 0.77, 1.0);
const SUIColor uiHighlightColor(1.0, 0.85, 0.20, 1.0);

float uiUnit()
{
	float x = theWinSystem->getWidth() / 800.0, y = theWinSystem->getHeight() / 600.0;
	return x < y ? x : y;
}

static CTexture *loadUIFont()
{
	static CTexture *font = nullptr;
	if(font != nullptr) return font;

	CParamList plist;
	SParameter p;
	p.name = "sizex";
	p.value = 2048;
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

void uiBeginOverlay()
{
	glPushAttrib(GL_ENABLE_BIT);
	glDisable(GL_DEPTH_TEST);
	glDisable(GL_FOG);
	glDisable(GL_LIGHTING);
	glEnable(GL_TEXTURE_2D);
	int w = theWinSystem->getWidth(), h = theWinSystem->getHeight();
	glViewport(0, 0, w, h);
	glMatrixMode(GL_PROJECTION);
	glLoadIdentity();
	glOrtho(0, w, 0, h, -1, 1);
	glMatrixMode(GL_MODELVIEW);
	glLoadIdentity();
	uiBegin();
}

void uiEndOverlay()
{
	uiEnd();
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
	for(unsigned int i = 0; i < n; i++)
		glVertex2f(points[2 * i] - 0.5 * normals[2 * i], points[2 * i + 1] - 0.5 * normals[2 * i + 1]);
	glEnd();

	glBegin(GL_QUAD_STRIP);
	for(unsigned int j = 0; j <= n; j++)
	{
		unsigned int i = j % n;
		glColor4f(color.r, color.g, color.b, color.a);
		glVertex2f(points[2 * i] - 0.5 * normals[2 * i], points[2 * i + 1] - 0.5 * normals[2 * i + 1]);
		glColor4f(color.r, color.g, color.b, 0.0);
		glVertex2f(points[2 * i] + 0.5 * normals[2 * i], points[2 * i + 1] + 0.5 * normals[2 * i + 1]);
	}
	glEnd();
}

void uiRoundRect(float x, float y, float w, float h, float radius, const SUIColor &color)
{
	if(w <= 0.0 || h <= 0.0) return;
	if(radius > 0.5 * w) radius = 0.5 * w;
	if(radius > 0.5 * h) radius = 0.5 * h;

	const int steps = 8; //per corner
	std::vector<float> points, normals;
	for(int corner = 0; corner < 4; corner++)
	{
		float cx = (corner == 0 || corner == 3) ? x + w - radius : x + radius;
		float cy = (corner < 2) ? y + h - radius : y + radius;
		for(int i = 0; i <= steps; i++)
		{
			float angle = 0.5 * M_PI * (corner + float(i) / steps);
			float nx = std::cos(angle), ny = std::sin(angle);
			points.push_back(cx + radius * nx);
			points.push_back(cy + radius * ny);
			normals.push_back(nx);
			normals.push_back(ny);
		}
	}
	drawSmoothShape(points, normals, color);
}

void uiStar(float x, float y, float size, const SUIColor &color, bool filled)
{
	auto point = [&](int number, float part)
	{
		const float a = M_PI * (0.5 + 0.2 * number), r = part * size * (number % 2 == 0 ? 0.5 : 0.21);
		return std::make_pair(x + r * cosf(a), y + r * sinf(a));
	};
	for(int i = 0; i < 10; i += 2)
	{
		const auto a = point(i - 1, 1.0), b = point(i, 1.0), c = point(i + 1, 1.0);
		if(filled) uiPolygon({x, y, a.first, a.second, b.first, b.second, c.first, c.second}, color);
		else
		{
			const auto d = point(i - 1, 0.72), e = point(i, 0.72), f = point(i + 1, 0.72);
			uiPolygon({d.first, d.second, a.first, a.second, b.first, b.second, e.first, e.second}, color);
			uiPolygon({e.first, e.second, b.first, b.second, c.first, c.second, f.first, f.second}, color);
		}
	}
}

void uiMedal(float x, float y, float size, const SUIColor &color)
{
	const float r = 0.5 * size, w = 0.30 * size;
	const float alpha = color.a;
	//Two ends of the ribbon
	uiPolygon({x - 1.5f * w, y + 1.75f * r, x - 0.25f * w, y + 0.6f * r, x + 0.65f * w, y + 0.6f * r, x - 0.5f * w, y + 1.75f * r}, SUIColor(0.82, 0.16, 0.18, alpha));
	uiPolygon({x + 0.5f * w, y + 1.75f * r, x - 0.65f * w, y + 0.6f * r, x + 0.25f * w, y + 0.6f * r, x + 1.5f * w, y + 1.75f * r}, SUIColor(0.18, 0.36, 0.80, alpha));
	uiRoundRect(x - r, y - r, size, size, r, SUIColor(0.62 * color.r, 0.62 * color.g, 0.62 * color.b, alpha));
	uiRoundRect(x - 0.84 * r, y - 0.84 * r, 0.84 * size, 0.84 * size, r, color);
	uiRoundRect(x - 0.62 * r, y - 0.62 * r, 0.62 * size, 0.62 * size, r, SUIColor(0.82 * color.r, 0.82 * color.g, 0.82 * color.b, alpha));
	uiRoundRect(x - 0.45 * r, y + 0.05 * r, 0.30 * size, 0.22 * size, r, SUIColor(1, 1, 1, 0.35 * alpha));
}

void uiPolygon(const std::vector<float> &points, const SUIColor &color)
{
	//The normal of a corner is between those of its edges
	unsigned int n = points.size() / 2;
	std::vector<float> normals;
	for(unsigned int i = 0; i < n; i++)
	{
		unsigned int a = (i + n - 1) % n, b = (i + 1) % n;
		float x = points[2 * b + 1] - points[2 * a + 1], y = points[2 * a] - points[2 * b];
		float length = sqrtf(x * x + y * y) + 1e-6;
		normals.push_back(x / length);
		normals.push_back(y / length);
	}
	drawSmoothShape(points, normals, color);
}

void uiHazardStripes(float x, float y, float w, float h, float shift)
{
	uiRoundRect(x, y, w, h, 0.0, SUIColor(0.05, 0.05, 0.05));
	const float period = 2.6 * h;
	glBindTexture(GL_TEXTURE_2D, 0);
	glColor3f(0.98, 0.78, 0.08);
	glBegin(GL_QUADS);
	for(float p = (shift - floorf(shift) - 2.0) * period; p < w; p += period)
	{
		//A sloping stripe, without the parts outside
		auto vertex = [&](float px, float py)
		{ glVertex2f(x + std::clamp(px, 0.0f, w), y + py); };
		vertex(p, 0);
		vertex(p + 0.5 * period, 0);
		vertex(p + 0.5 * period + h, h);
		vertex(p + h, h);
	}
	glEnd();
}

void uiShade(float x, float y, float w, float h, float alpha)
{
	glBindTexture(GL_TEXTURE_2D, 0);
	glBegin(GL_QUADS);
	glColor4f(0.0, 0.01, 0.03, alpha);
	glVertex2f(x, y);
	glVertex2f(x + w, y);
	glColor4f(0.0, 0.01, 0.03, 0.0);
	glVertex2f(x + w, y + h);
	glVertex2f(x, y + h);
	glEnd();
}

//A red hat with a white edge; x, y: the middle of the edge
static void drawHat(float x, float y, float size, float alpha)
{
	const float angle = -0.28;
	auto shape = [&](std::vector<float> p, const SUIColor &color)
	{
		for(unsigned int i = 0; i < p.size(); i += 2)
		{
			const float px = size * p[i], py = size * p[i + 1];
			p[i] = x + px * cosf(angle) - py * sinf(angle);
			p[i + 1] = y + px * sinf(angle) + py * cosf(angle);
		}
		uiPolygon(p, color);
	};
	auto ball = [&](float cx, float cy, float r, const SUIColor &color)
	{
		std::vector<float> p;
		for(int i = 0; i < 18; i++)
		{
			p.push_back(cx + r * cosf(2.0 * M_PI * i / 18));
			p.push_back(cy + r * sinf(2.0 * M_PI * i / 18));
		}
		shape(p, color);
	};
	const SUIColor outline(0.05, 0.05, 0.08, alpha), red(0.84, 0.10, 0.12, alpha), dark(0.66, 0.05, 0.08, alpha), white(0.97, 0.97, 0.99, alpha);
	//The tip hangs down at the right side
	shape({-0.50, 0.0, 0.50, 0.0, 0.47, 0.30, 0.30, 0.66, 0.02, 0.76, -0.28, 0.52}, outline);
	shape({0.02, 0.76, 0.02, 0.46, 0.60, 0.30, 0.80, 0.34, 0.52, 0.62, 0.30, 0.72}, outline);
	shape({-0.45, 0.04, 0.45, 0.04, 0.42, 0.29, 0.27, 0.61, 0.03, 0.71, -0.24, 0.49}, red);
	shape({0.05, 0.70, 0.10, 0.50, 0.58, 0.35, 0.74, 0.37, 0.50, 0.58, 0.28, 0.67}, dark);
	ball(0.78, 0.30, 0.165, outline);
	ball(0.78, 0.30, 0.125, white);
	shape({-0.60, -0.11, 0.60, -0.11, 0.64, 0.0, 0.60, 0.13, -0.60, 0.13, -0.64, 0.0}, outline);
	shape({-0.56, -0.07, 0.56, -0.07, 0.60, 0.0, 0.56, 0.09, -0.56, 0.09, -0.60, 0.0}, white);
}

//An ellipse that is turned by an angle; counterclockwise
static void ellipse(float x, float y, float rx, float ry, float angle, const SUIColor &color)
{
	std::vector<float> p;
	for(int i = 0; i < 28; i++)
	{
		const float a = 2.0 * M_PI * i / 28, px = rx * cosf(a), py = ry * sinf(a);
		p.push_back(x + px * cosf(angle) - py * sinf(angle));
		p.push_back(y + px * sinf(angle) + py * cosf(angle));
	}
	uiPolygon(p, color);
}

//The ears of a hare; x,y is between them
static void drawEars(float x, float y, float size, float alpha)
{
	const SUIColor outline(0.10, 0.07, 0.05, alpha), fur(0.80, 0.68, 0.52, alpha), inside(0.96, 0.70, 0.70, alpha);
	for(float side : {-1.0f, 1.0f})
	{
		const float angle = side > 0.0 ? -0.42 : 0.14, cx = x + side * 0.17 * size - 0.52 * size * sinf(angle), cy = y + 0.50 * size * cosf(angle);
		ellipse(cx, cy, 0.185 * size, 0.60 * size, angle, outline);
		ellipse(cx, cy, 0.145 * size, 0.555 * size, angle, fur);
		ellipse(cx, cy - 0.04 * size, 0.075 * size, 0.42 * size, angle, inside);
	}
}

//x,y is the middle of its lower side
static void drawPumpkin(float x, float y, float size, float alpha)
{
	const SUIColor outline(0.12, 0.05, 0.02, alpha), dark(0.85, 0.36, 0.03, alpha), light(0.98, 0.52, 0.08, alpha), glow(1.0, 0.88, 0.35, alpha), green(0.22, 0.42, 0.14, alpha);
	const float cy = y + 0.38 * size;
	uiPolygon({x - 0.05f * size, cy + 0.34f * size, x + 0.07f * size, cy + 0.34f * size, x + 0.16f * size, cy + 0.58f * size, x + 0.04f * size, cy + 0.60f * size}, green);
	for(float r : {0.03f, 0.0f})
		for(float part : {-1.0f, 1.0f, 0.0f})
			ellipse(x + 0.24 * part * size, cy, (0.29 + r) * size, (0.385 + r) * size, 0.0, r > 0.0 ? outline : (part == 0.0 ? light : dark));
	const float s = size;
	for(float side : {-1.0f, 1.0f})
		uiPolygon({x + side * 0.20f * s - 0.10f * s, cy + 0.05f * s, x + side * 0.20f * s + 0.10f * s, cy + 0.05f * s, x + side * 0.20f * s, cy + 0.22f * s}, glow);
	//The mouth, with two teeth
	uiPolygon({x - 0.32f * s, cy - 0.04f * s, x - 0.18f * s, cy - 0.20f * s, x + 0.18f * s, cy - 0.20f * s, x + 0.32f * s, cy - 0.04f * s, x + 0.12f * s, cy - 0.09f * s, x - 0.12f * s, cy - 0.09f * s}, glow);
	uiPolygon({x - 0.13f * s, cy - 0.15f * s, x - 0.04f * s, cy - 0.15f * s, x - 0.04f * s, cy - 0.07f * s, x - 0.13f * s, cy - 0.07f * s}, light);
	uiPolygon({x + 0.06f * s, cy - 0.21f * s, x + 0.15f * s, cy - 0.21f * s, x + 0.15f * s, cy - 0.13f * s, x + 0.06f * s, cy - 0.13f * s}, light);
}

void uiHelmet(float x, float y, float r, const SUIColor &color)
{
	const SUIColor edge(0.85, 0.88, 0.92), dark(0.07, 0.08, 0.10);
	uiRoundRect(x - 1.08 * r, y - 1.08 * r, 2.16 * r, 2.16 * r, r, edge); //dark colors need it on a dark road
	uiRoundRect(x - r, y - r, 2.0 * r, 2.0 * r, 0.92 * r, color);
	uiRoundRect(x - 0.15 * r, y - 0.28 * r, 1.27 * r, 0.62 * r, 0.2 * r, dark);
	uiRoundRect(x + 0.02 * r, y + 0.06 * r, 0.85 * r, 0.14 * r, 0.07 * r, SUIColor(0.45, 0.60, 0.80));
}

void uiPicture(const CString &file, float x, float y, float w, float h, float alpha)
{
	static std::map<std::string, std::unique_ptr<CTexture>> pictures; //all that were shown until now
	const bool retro = isRetroStyle();
	const CString name = file + (retro ? "_retro.png" : ".jpg");
	std::unique_ptr<CTexture> &picture = pictures[name];
	if(picture == nullptr)
	{
		CParamList plist;
		for(const char *size : {"sizex", "sizey"})
		{
			SParameter p;
			p.name = size;
			p.value = 2048;
			plist.push_back(p);
		}
		SParameter p;
		p.name = "smooth";
		p.value = retro ? "false" : "true";
		plist.push_back(p);
		picture = std::make_unique<CTexture>(nullptr);
		if(picture->load(name, plist) && !retro)
		{
			picture->draw(); //binds the texture
			CTexture::setMipmapFilter();
		}
	}
	if(!picture->isLoaded()) return;

	picture->draw();
	glColor4f(1.0, 1.0, 1.0, alpha);
	const float wanted = w / h, real = float(picture->getSizeX()) / picture->getSizeY();
	const float tw = std::min(1.0f, wanted / real), th = std::min(1.0f, real / wanted), left = 0.5 * (1.0 - tw);
	glBegin(GL_QUADS);
	glTexCoord2f(left, 1.0 - th);
	glVertex2f(x, y);
	glTexCoord2f(left + tw, 1.0 - th);
	glVertex2f(x + w, y);
	glTexCoord2f(left + tw, 1.0);
	glVertex2f(x + w, y + h);
	glTexCoord2f(left, 1.0);
	glVertex2f(x, y + h);
	glEnd();
}

void uiLogo(float x, float y, float w, float alpha)
{
	static CTexture *logo = nullptr;
	if(logo == nullptr)
	{
		CParamList plist;
		SParameter p;
		p.name = "sizex";
		p.value = 2048;
		plist.push_back(p);
		p.name = "sizey";
		p.value = 512;
		plist.push_back(p);
		logo = new CTexture(nullptr);
		logo->load("misc/logo.png", plist);
		logo->draw(); //binds the texture
		CTexture::setMipmapFilter();
	}
	logo->draw();
	glColor4f(1.0, 1.0, 1.0, alpha);
	float h = UI_LOGO_RATIO * w;
	const EHoliday holiday = getHoliday();
	const float left = isAprilFoolsDay() ? 1.0 : 0.0, right = 1.0 - left; //upside down on April 1
	glBegin(GL_QUADS);
	glTexCoord2f(left, left);
	glVertex2f(x, y);
	glTexCoord2f(right, left);
	glVertex2f(x + w, y);
	glTexCoord2f(right, right);
	glVertex2f(x + w, y + h);
	glTexCoord2f(left, right);
	glVertex2f(x, y + h);
	glEnd();
	if(holiday == eChristmas) drawHat(x + 0.872 * w, y + 0.625 * h, 0.105 * w, alpha);
	if(holiday == eEaster && !isAprilFoolsDay()) drawEars(x + 0.880 * w, y + 0.600 * h, 0.115 * w, alpha);
	if(holiday == eHalloween) drawPumpkin(x + 0.880 * w, y + 0.60 * h, 0.10 * w, alpha);
}

void uiArrow(float x, float y, float size, const SUIColor &color)
{
	float s = fabsf(size), dir = size > 0.0 ? 1.0 : -1.0;
	const float shape[] = {0.45, 0.0, -0.35, 0.5, -0.35, -0.5};
	const float normal[] = {1.0, 0.0, -0.7, 0.7, -0.7, -0.7};

	std::vector<float> points, normals;
	for(int i = 0; i < 3; i++)
	{
		points.push_back(x + dir * s * shape[2 * i]);
		points.push_back(y + s * shape[2 * i + 1]);
		normals.push_back(dir * normal[2 * i]);
		normals.push_back(normal[2 * i + 1]);
	}
	drawSmoothShape(points, normals, color);
}

void uiNeedle(float length, float tail, float halfWidth, const SUIColor &color)
{
	//Counterclockwise, with a narrow point
	const float w = halfWidth, tip = 0.25 * halfWidth;
	const std::vector<float> points = {-1.3f * w, -tail, 1.3f * w, -tail, tip, length, -tip, length};
	const std::vector<float> normals = {-1.0, -1.0, 1.0, -1.0, 1.0, 1.0, -1.0, 1.0};
	drawSmoothShape(points, normals, color);
}

//The place of a character in the font. The first one is a box, for characters that are missing.
static unsigned int findGlyph(unsigned int code)
{
	const unsigned int *end = uiFontCode + uiFontGlyphs, *i = std::lower_bound(uiFontCode, end, code);
	return i != end && *i == code ? i - uiFontCode : 0;
}

float uiTextWidth(const CString &text, float size)
{
	float ret = 0.0;
	for(size_t pos = 0; pos < text.length();)
		ret += uiFontWidth[findGlyph(utf8Next(text, pos))];
	return ret * size;
}

void uiTextFit(float x, float y, float size, const CString &text,
	const SUIColor &color, float maxWidth, eUIAlign align)
{
	const float smallest = 0.75 * size;
	CString shown = text;
	float width = uiTextWidth(text, size);
	if(width > maxWidth) size *= maxWidth / width;
	if(size < smallest)
	{
		size = smallest;
		while(shown != "" && uiTextWidth(shown + "...", size) > maxWidth) shown = utf8Left(shown, utf8Length(shown) - 1);
		shown += "...";
	}
	uiText(x, y, size, shown, color, align);
}

void uiText(float x, float y, float size, const CString &text,
	const SUIColor &color, eUIAlign align)
{
	if(align == eUICenter) x -= 0.5 * uiTextWidth(text, size);
	if(align == eUIRight) x -= uiTextWidth(text, size);

	//The middle of upper case letters is 0.36 above the base line
	x = floorf(x + 0.5);
	y = floorf(y - 0.36 * size + 0.5) - uiFontDescent * size;

	loadUIFont()->draw();
	glColor4f(color.r, color.g, color.b, color.a);
	glBegin(GL_QUADS);
	const float du = 1.0 / uiFontColumns, dv = 1.0 / uiFontRows;
	for(size_t pos = 0; pos < text.length();)
	{
		unsigned int glyph = findGlyph(utf8Next(text, pos));
		float u = (glyph % uiFontColumns) * du, v = 1.0 - (glyph / uiFontColumns + 1) * dv;
		float x0 = x - uiFontLeft * size, cell = uiFontCell * size;
		glTexCoord2f(u, v);
		glVertex2f(x0, y);
		glTexCoord2f(u + du, v);
		glVertex2f(x0 + cell, y);
		glTexCoord2f(u + du, v + dv);
		glVertex2f(x0 + cell, y + cell);
		glTexCoord2f(u, v + dv);
		glVertex2f(x0, y + cell);
		x += uiFontWidth[glyph] * size;
	}
	glEnd();
}

std::vector<CString> uiWrap(const CString &text, float size, float width)
{
	std::vector<CString> ret(1);
	CString rest = text;
	while(rest != "")
	{
		int pos = rest.inStr(' ');
		CString word = pos < 0 ? rest : rest.mid(0, pos);
		rest = pos < 0 ? CString("") : rest.mid(pos + 1);
		CString longer = ret.back() == "" ? word : ret.back() + " " + word;
		if(ret.back() != "" && uiTextWidth(longer, size) > width)
			ret.push_back(word);
		else
			ret.back() = longer;
	}
	return ret;
}

void uiDialog(float w, float h, const CString &title)
{
	float u = uiUnit(), size = 15.0 * u;
	uiRoundRect(0, 0, w, h, 12.0 * u, SUIColor(0.10, 0.28, 0.55, 1.0));
	uiRoundRect(2.0 * u, 2.0 * u, w - 4.0 * u, h - 4.0 * u, 10.0 * u, SUIColor(0.03, 0.07, 0.13, 1.0));

	std::vector<CString> lines = uiWrap(title, size, w - 30.0 * u);
	for(unsigned int i = 0; i < lines.size(); i++)
		uiText(0.5 * w, h - (24.0 + 20.0 * i) * u, size, lines[i], uiTextColor, eUICenter);
}

void uiButton(float x, float y, float w, float h, const CString &label, bool selected)
{
	float u = uiUnit();
	uiRoundRect(x, y, w, h, 6.0 * u, selected ? uiAccentColor : uiControlColor);
	uiText(x + 0.5 * w, y + 0.5 * h, 14.0 * u, label, uiTextColor, eUICenter);
}
