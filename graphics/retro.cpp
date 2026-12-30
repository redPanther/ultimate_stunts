/***************************************************************************
                          retro.cpp  -  Graphics like in 1990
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

#include "glextensions.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <vector>

#include "lconfig.h"
#include "retro.h"
#include "sceneshader.h"

bool isRetroStyle()
{
	return theMainConfig->getValue("graphics", "style") == "1990";
}

int getRetroPixelSize(int screenHeight)
{
	const CString pixels = theMainConfig->getValue("graphics", "retro_pixels");
	if(pixels == "large") return std::max(1, screenHeight / 200); //the original had 200 lines
	if(pixels == "small") return std::max(1, screenHeight / 720);
	return std::max(2, screenHeight / 540);
}

bool hasOldCockpit()
{
	return isRetroStyle() && theMainConfig->getValue("graphics", "retro_pixels") == "large";
}

/*
----------------------------------------
   TEXTURES
----------------------------------------
*/

namespace
{
struct SColor
{
	float r, g, b;
	float weight; //number of pixels
};
}

static float difference(const SColor &a, const SColor &b)
{
	float dr = a.r - b.r, dg = a.g - b.g, db = a.b - b.b;
	return sqrtf((dr * dr + dg * dg + db * db) / 3.0);
}

static unsigned int nearest(const std::vector<SColor> &colors, const SColor &c)
{
	unsigned int ret = 0;
	for(unsigned int i = 1; i < colors.size(); i++)
		if(difference(colors[i], c) < difference(colors[ret], c)) ret = i;
	return ret;
}

//The most important colors of the pixels
static std::vector<SColor> findColors(const std::vector<SColor> &pixels, float maxDifference, unsigned int maxColors = 8)
{
	std::vector<SColor> colors;

	//Start with colors that are far away from each other
	colors.push_back(pixels[0]);
	while(colors.size() < maxColors)
	{
		float distance = 0.0;
		const SColor *next = nullptr;
		for(const SColor &p : pixels)
		{
			float d = difference(p, colors[nearest(colors, p)]);
			if(d > distance)
			{
				distance = d;
				next = &p;
			}
		}
		if(next == nullptr || distance < 0.25 * maxDifference) break;
		colors.push_back(*next);
	}

	//Move them to the middle of the pixels that look like them
	for(int iteration = 0; iteration < 8; iteration++)
	{
		std::vector<SColor> sum(colors.size(), SColor{0.0, 0.0, 0.0, 0.0});
		for(const SColor &p : pixels)
		{
			SColor &s = sum[nearest(colors, p)];
			s.r += p.r;
			s.g += p.g;
			s.b += p.b;
			s.weight += 1.0;
		}
		colors.clear();
		for(const SColor &s : sum)
			if(s.weight > 0.0) colors.push_back({s.r / s.weight, s.g / s.weight, s.b / s.weight, s.weight});
	}

	//Join similar and rare colors
	while(colors.size() > 1)
	{
		unsigned int first = 0, second = 1;
		float best = -1.0;
		for(unsigned int i = 0; i < colors.size(); i++)
			for(unsigned int j = i + 1; j < colors.size(); j++)
			{
				float d = difference(colors[i], colors[j]);
				if(std::min(colors[i].weight, colors[j].weight) < 0.01 * pixels.size()) d *= 0.3;
				if(best >= 0.0 && d >= best) continue;
				best = d;
				first = i;
				second = j;
			}
		if(best > maxDifference) break;

		SColor &a = colors[first];
		const SColor b = colors[second];
		float w = a.weight + b.weight;
		a = {(a.r * a.weight + b.r * b.weight) / w, (a.g * a.weight + b.g * b.weight) / w,
			(a.b * a.weight + b.b * b.weight) / w, w};
		colors.erase(colors.begin() + second);
	}
	return colors;
}

//The part of the pixels that has another color than the next one
static float getEdges(const std::vector<unsigned char> &index, const std::vector<bool> &visible, int w, int h)
{
	int edges = 0;
	for(int y = 0; y < h; y++)
		for(int x = 0; x < w; x++)
		{
			const int here = x + w * y;
			for(int next : {x + 1 < w ? here + 1 : here, y + 1 < h ? here + w : here})
				if(visible[here] && visible[next] && index[here] != index[next]) edges++;
		}
	return 0.5 * edges / (w * h);
}

void flattenImage(RGBImageRec &image, float maxDifference)
{
	const int w = image.sizeX, h = image.sizeY, size = image.format == 1 ? 4 : 3;
	if(w < 1 || h < 1 || image.data == nullptr) return;

	//Remove the noise: the average of 3x3 visible pixels. Textures are repeated at the edges.
	std::vector<SColor> smooth(w * h);
	std::vector<bool> visible(w * h, true);
	for(int y = 0; y < h; y++)
		for(int x = 0; x < w; x++)
		{
			SColor sum = {0.0, 0.0, 0.0, 0.0};
			for(int dy = -1; dy <= 1; dy++)
				for(int dx = -1; dx <= 1; dx++)
				{
					const unsigned char *p = image.data + size * ((x + dx + w) % w + w * ((y + dy + h) % h));
					if(size == 4 && p[3] < 128) continue;
					sum.r += p[0];
					sum.g += p[1];
					sum.b += p[2];
					sum.weight += 1.0;
				}
			if(sum.weight > 0.0) smooth[x + w * y] = {sum.r / sum.weight, sum.g / sum.weight, sum.b / sum.weight, 1.0};
			if(size == 4) visible[x + w * y] = image.data[size * (x + w * y) + 3] >= 128;
		}

	//A part of the pixels is enough to find the colors
	std::vector<SColor> pixels;
	const int step = std::max(1, w * h / 4096) | 1; //odd, so it doesn't stay in the same columns
	for(int i = 0; i < w * h; i += step)
		if(visible[i]) pixels.push_back(smooth[i]);
	for(int i = 0; i < w * h && pixels.empty(); i++)
		if(visible[i]) pixels.push_back(smooth[i]);
	if(pixels.empty()) return; //nothing can be seen

	std::vector<SColor> colors;
	std::vector<unsigned char> index(w * h);
	auto flatten = [&](float difference)
	{
		colors = findColors(pixels, difference);
		for(int i = 0; i < w * h; i++) index[i] = smooth[i].weight > 0.0 ? nearest(colors, smooth[i]) : 0;
		return getEdges(index, visible, w, h);
	};

	if(maxDifference > 0.0)
		flatten(maxDifference);
	else if(flatten(40.0) > 0.05 && flatten(55.0) > 0.06 && flatten(80.0) > 0.05)
		flatten(40.0); //The spots are not noise, but a picture, like the start line

	for(int i = 0; i < w * h; i++)
	{
		unsigned char *p = image.data + size * i;
		const SColor &c = colors[index[i]];
		p[0] = (unsigned char)(c.r + 0.5);
		p[1] = (unsigned char)(c.g + 0.5);
		p[2] = (unsigned char)(c.b + 0.5);
		if(size == 4) p[3] = visible[i] ? 255 : 0;
	}
}

void pixelateImage(RGBImageRec &image, int width)
{
	const int size = image.format == 1 ? 4 : 3, step = std::max(1, image.sizeX / std::max(1, width));
	const int w = image.sizeX / step, h = image.sizeY / step;
	if(w < 1 || h < 1 || image.data == nullptr) return;

	//One pixel in the middle of each part, not the average: that keeps the contrast of trees and rocks
	std::vector<SColor> pixels(w * h), visible;
	for(int y = 0; y < h; y++)
		for(int x = 0; x < w; x++)
		{
			const unsigned char *p = image.data + size * (step * x + step / 2 + image.sizeX * (step * y + step / 2));
			SColor &c = pixels[x + w * y];
			c = {float(p[0]), float(p[1]), float(p[2]), size == 4 && p[3] < 128 ? 0.0f : 1.0f};
			if(c.weight > 0.0) visible.push_back(c);
		}
	if(visible.empty()) return;

	//Stronger differences to what is around it
	auto sharpen = [&](int x, int y)
	{
		SColor sum = {0.0, 0.0, 0.0, 0.0};
		for(int dy = -2; dy <= 2; dy++)
			for(int dx = -2; dx <= 2; dx++)
			{
				if(y + dy < 0 || y + dy >= h) continue;
				const SColor &c = pixels[(x + dx + w) % w + w * (y + dy)];
				sum = {sum.r + c.weight * c.r, sum.g + c.weight * c.g, sum.b + c.weight * c.b, sum.weight + c.weight};
			}
		const SColor &c = pixels[x + w * y];
		auto change = [&](float value, float total) { return std::clamp(value + 0.9f * (value - total / sum.weight), 0.0f, 255.0f); };
		return SColor{change(c.r, sum.r), change(c.g, sum.g), change(c.b, sum.b), 1.0};
	};
	const std::vector<SColor> colors = findColors(visible, 9.0, 16);
	for(int y = 0; y < h; y++)
		for(int x = 0; x < w; x++)
		{
			//The new image is smaller, so this never overwrites what is still needed
			unsigned char *p = image.data + size * (x + w * y);
			const bool show = pixels[x + w * y].weight > 0.0;
			const SColor c = show ? colors[nearest(colors, sharpen(x, y))] : colors[0];
			p[0] = (unsigned char)(c.r + 0.5);
			p[1] = (unsigned char)(c.g + 0.5);
			p[2] = (unsigned char)(c.b + 0.5);
			if(size == 4) p[3] = show ? 255 : 0;
		}
	image.sizeX = w;
	image.sizeY = h;
}

bool isPavedRoad(const CString &filename)
{
	for(const char *road : {"textures/road1.jpg", "textures/road2.jpg", "textures/splits1.jpg", "textures/roadgrid.png"})
		if(filename == road) return true;
	return false;
}

void flattenRoad(RGBImageRec &image)
{
	const int w = image.sizeX, h = image.sizeY, size = image.format == 1 ? 4 : 3;
	if(w < 1 || h < 1 || image.data == nullptr) return;

	//Gravel and snow have more color than the lines
	auto isGray = [&](const unsigned char *p)
	{ return std::max({p[0], p[1], p[2]}) - std::min({p[0], p[1], p[2]}) < 25; };
	float road[3] = {0.0, 0.0, 0.0};
	int numRoad = 0;
	for(int i = 0; i < w * h; i++)
	{
		const unsigned char *p = image.data + size * i;
		if(!isGray(p) || p[0] > 100) continue;
		for(int c = 0; c < 3; c++) road[c] += p[c];
		numRoad++;
	}
	if(numRoad == 0)
	{
		flattenImage(image);
		return;
	}

	//The grass begins at the asphalt, without gravel between them
	const unsigned char yellow[3] = {255, 240, 70};
	for(int i = 0; i < w * h; i++)
	{
		unsigned char *p = image.data + size * i;
		const bool line = isGray(p) && p[0] > 200 && std::abs(i % w - w / 2) < 0.04 * w;
		for(int c = 0; c < 3; c++) p[c] = line ? yellow[c] : (unsigned char)(road[c] / numRoad);
		if(size == 4) p[3] = p[3] >= 128 ? 255 : 0;
	}
}

bool flattenSpecial(RGBImageRec &image, const CString &filename)
{
	struct SPlain
	{
		const char *filename;
		unsigned char left[3], right[3];
	};
	static const SPlain plain[] = {
		{"textures/grass2.jpg", {47, 93, 46}, {47, 93, 46}}, //the scene shader looks for this color, and makes it light on hills
		{"textures/bricks1.jpg", {226, 194, 158}, {226, 194, 158}},
		{"textures/cornerblocks.jpg", {226, 72, 66}, {236, 234, 226}}};
	if(isPavedRoad(filename))
	{
		flattenRoad(image);
		return true;
	}
	for(const SPlain &p : plain)
	{
		if(filename != p.filename) continue;
		const int w = image.sizeX, size = image.format == 1 ? 4 : 3;
		for(int i = 0; i < w * image.sizeY; i++)
			for(int c = 0; c < 3; c++) image.data[size * i + c] = i % w < w / 2 ? p.left[c] : p.right[c];
		return true;
	}
	return false;
}

/*
----------------------------------------
   SCREEN
----------------------------------------
*/

static const char *vertexShader = R"(#version 120
varying vec2 texCoord;

void main()
{
	texCoord = gl_MultiTexCoord0.xy;
	gl_Position = gl_Vertex;
}
)";

//Bright colors, and only a few of them
static const char *fragmentShader = R"(#version 120
varying vec2 texCoord;
uniform sampler2D tex;

void main()
{
	vec3 color = texture2D(tex, texCoord).rgb;
	//Gray stays gray, also after rounding
	float brightest = max(color.r, max(color.g, color.b));
	float saturation = brightest - min(color.r, min(color.g, color.b));
	float gray = dot(color, vec3(0.30, 0.59, 0.11));
	color = mix(vec3(gray), color, 1.45 * smoothstep(0.08, 0.20, saturation / max(brightest, 0.01)));
	color = floor(clamp(color, 0.0, 1.0) * 15.0 + 0.5) / 15.0;
	gl_FragColor = vec4(color, 1.0);
}
)";

CRetroScreen::~CRetroScreen()
{
	deleteTextures();
	CGLExtensions ext;
	if(m_Program != 0) ext.glDeleteProgram(m_Program);
}

bool CRetroScreen::init()
{
	CGLExtensions ext;
	if(!ext.hasShaders || !ext.hasFramebuffers) return false;
	if(m_Program == 0) m_Program = CSceneShader::compileProgram(vertexShader, fragmentShader);
	return m_Program != 0;
}

void CRetroScreen::deleteTextures()
{
	if(m_FrameBuffer == 0) return;
	CGLExtensions ext;
	ext.glDeleteFramebuffers(1, &m_FrameBuffer);
	glDeleteTextures(1, &m_Color);
	glDeleteTextures(1, &m_Depth);
	m_FrameBuffer = m_Color = m_Depth = 0;
	m_W = m_H = 0;
}

bool CRetroScreen::resize(int w, int h)
{
	if(m_FrameBuffer != 0 && w == m_W && h == m_H) return true;
	deleteTextures();

	CGLExtensions ext;
	GLuint *textures[] = {&m_Color, &m_Depth};
	for(int i = 0; i < 2; i++)
	{
		glGenTextures(1, textures[i]);
		glBindTexture(GL_TEXTURE_2D, *textures[i]);
		if(i == 0)
			glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB8, w, h, 0, GL_RGB, GL_UNSIGNED_BYTE, nullptr);
		else
			glTexImage2D(GL_TEXTURE_2D, 0, GL_DEPTH_COMPONENT24, w, h, 0, GL_DEPTH_COMPONENT, GL_UNSIGNED_INT, nullptr);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
	}
	glBindTexture(GL_TEXTURE_2D, 0);

	ext.glGenFramebuffers(1, &m_FrameBuffer);
	ext.glBindFramebuffer(GL_FRAMEBUFFER, m_FrameBuffer);
	ext.glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, m_Color, 0);
	ext.glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_TEXTURE_2D, m_Depth, 0);
	bool ok = ext.glCheckFramebufferStatus(GL_FRAMEBUFFER) == GL_FRAMEBUFFER_COMPLETE;
	ext.glBindFramebuffer(GL_FRAMEBUFFER, 0);
	if(!ok)
	{
		deleteTextures();
		return false;
	}
	m_W = w;
	m_H = h;
	return true;
}

bool CRetroScreen::begin(int pixelSize)
{
	m_PixelSize = std::max(1, pixelSize);
	glGetIntegerv(GL_VIEWPORT, m_Viewport);
	int w = (m_Viewport[2] + m_PixelSize - 1) / m_PixelSize, h = (m_Viewport[3] + m_PixelSize - 1) / m_PixelSize;
	if(m_Program == 0 || w < 1 || h < 1 || !resize(w, h)) return false;

	CGLExtensions ext;
	ext.glBindFramebuffer(GL_FRAMEBUFFER, m_FrameBuffer);
	glPushAttrib(GL_SCISSOR_BIT);
	glDisable(GL_SCISSOR_TEST);
	glViewport(0, 0, w, h);
	glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
	return true;
}

void CRetroScreen::end()
{
	CGLExtensions ext;
	ext.glBindFramebuffer(GL_FRAMEBUFFER, 0);
	glPopAttrib();
	glViewport(m_Viewport[0], m_Viewport[1], m_Viewport[2], m_Viewport[3]);

	glPushAttrib(GL_ENABLE_BIT | GL_DEPTH_BUFFER_BIT | GL_TEXTURE_BIT);
	glDisable(GL_DEPTH_TEST);
	glDisable(GL_BLEND);
	glDisable(GL_CULL_FACE);
	glDisable(GL_ALPHA_TEST);
	glDepthMask(GL_FALSE);
	glBindTexture(GL_TEXTURE_2D, m_Color);
	ext.glUseProgram(m_Program);

	//All pixels have the same size, so the last ones can be partly outside
	float x = 2.0 * m_W * m_PixelSize / m_Viewport[2] - 1.0, y = 2.0 * m_H * m_PixelSize / m_Viewport[3] - 1.0;
	glBegin(GL_QUADS);
	glTexCoord2f(0, 0);
	glVertex2f(-1, -1);
	glTexCoord2f(1, 0);
	glVertex2f(x, -1);
	glTexCoord2f(1, 1);
	glVertex2f(x, y);
	glTexCoord2f(0, 1);
	glVertex2f(-1, y);
	glEnd();

	ext.glUseProgram(0);
	glPopAttrib();
}
