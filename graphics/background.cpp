/***************************************************************************
                          background.cpp  -  A sky box
                             -------------------
    begin                : di feb 4 2003
    copyright            : (C) 2003 by CJP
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

#include "usgl.h"

#include <algorithm>
#include <cmath>
#include <vector>
#include "pi.h"

#include "lconfig.h"

#include "datafile.h"

#include "background.h"
#include "retro.h"

CBackground::CBackground(CDataManager *manager) : CTexture(manager)
{
}

CBackground::~CBackground()
{
}

//The average color of the lowest row
static CVector getGroundColor(const RGBImageRec &image)
{
	const int size = image.format == 1 ? 4 : 3;
	CVector ret(0, 0, 0);
	for(int x = 0; x < image.sizeX; x++)
	{
		const unsigned char *c = image.data + x * size;
		ret += CVector(c[0], c[1], c[2]);
	}
	return ret / (255.0 * image.sizeX);
}

bool CBackground::load(const CString &filename, const CParamList &list)
{
	//The normal clouds are calculated in the realistic sky, which looks better than their picture
	const bool isNormalSky = filename == "environment/clouds.rgba";

	//Other pictures need more pixels than the background, because they fill the whole sky
	CParamList skyList = list;
	if(!isNormalSky && list.getValue("sizex", "256").toInt() == 512)
	{
		skyList.setValue("sizex", "1024");
		skyList.setValue("sizey", "1024");
	}
	if(!CTexture::load(filename, skyList)) return false;

	m_ShowGradient = theMainConfig->getValue("graphics", "shadows_smooth") == "true";

	m_SkyColor = m_ParamList.getValue("skycol", "0,0,0").toVector();
	m_HorizonSkyColor = m_ParamList.getValue("horizonskycol", "0,0,0").toVector();
	m_FogColor = m_ParamList.getValue("fogcol", "0,0,0").toVector();
	m_EnvironmentColor = m_ParamList.getValue("envcol", "0,0,0").toVector();

	m_Retro = isRetroStyle();
	if(m_Retro) m_ShowGradient = false;
	if(!isNormalSky && !m_Retro && m_TextureSmooth)
	{
		glBindTexture(GL_TEXTURE_2D, m_Texture);
		setMipmapFilter(); //far away clouds would become single dots
	}

	//The original always had the same sky. In the morning and in the evening, the horizon is yellow or red
	if(m_Retro && m_ParamList.getValue("night", "false") != "true" && m_ParamList.getValue("cloudcover", "0.0").toFloat() <= 0.0 &&
		m_SkyColor.z > 0.6 && m_HorizonSkyColor.x - m_HorizonSkyColor.z < 0.15)
	{
		m_SkyColor = CVector(0.49, 0.94, 0.94); //gets stronger in CRetroScreen
		loadRetroClouds();
	}

	if(!m_Retro && theMainConfig->getValue("graphics", "realistic_sky") != "false" &&
		theMainConfig->getValue("graphics", "shaders") != "false")
	{
		if(!m_Sky) m_Sky = std::make_unique<CSky>();
		if(m_Sky->init())
		{
			const bool usePicture = !isNormalSky && getSizeX() > 4 && getSizeY() > 4;
			m_Sky->setCloudPicture(usePicture ? m_Texture : 0);
			m_Sky->setEnvironment(
				m_ParamList.getValue("lightdir", "0,-1,0").toVector(),
				m_HorizonSkyColor, m_FogColor,
				m_ParamList.getValue("night", "false") == "true",
				m_ParamList.getValue("cloudcover", "0.0").toFloat());
		}
		else
			m_Sky.reset();
	}
	else
		m_Sky.reset();

	//Far away things disappear in the fog
	float distance = m_ParamList.getValue("fogdistance", "1.0").toFloat();
	m_HorizonAlpha = distance < 1.0 ? 1.4 * (distance - 0.3) : 1.0;

	RGBImageRec *image = nullptr;
	{
		CDataFile f(m_ParamList.getValue("horizon", "[NO HORIZON FILENAME PROVIDED]"));
		RGBImageRec *in_image = loadImage(f.useExtern());
		if(in_image == nullptr) return false;

		int sx = list.getValue("sizex", "256").toInt();
		int sy = list.getValue("sizey", "256").toInt();

		m_ShowTextures = sx > 4 && sy > 4;

		image = scaleImage(in_image, sx, sy);
		if(image == nullptr)
		{
			image = in_image; //in_image is not freed because we use it
		}
		else
		{
			freeImage(in_image); //no longer used because we have image
		}
		//It is visible 8 times around the world
		if(m_Retro) pixelateImage(*image, theMainConfig->getValue("graphics", "retro_pixels") == "large" ? 256 : 512);
		const CVector c = getGroundColor(*image), &e = m_EnvironmentColor;
		m_GroundColor = CVector(c.x * e.x, c.y * e.y, c.z * e.z);
	}

	glGenTextures(1, &m_HorizonTex);
	glBindTexture(GL_TEXTURE_2D, m_HorizonTex);

	if(image->format == 1) //RGBA
	{
		glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, image->sizeX, image->sizeY, 0, GL_RGBA, GL_UNSIGNED_BYTE, image->data);
	}
	else //Assume RGB
	{
		glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB8, image->sizeX, image->sizeY, 0, GL_RGB, GL_UNSIGNED_BYTE, image->data);
	}

	glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
	glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);

	if(m_TextureSmooth && !m_Retro)
	{
		glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
		glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
	}
	else
	{
		glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
		glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
	}

	freeImage(image);

	return true;
}

void CBackground::unload()
{
	if(!isLoaded()) return;

	glDeleteTextures(1, &m_HorizonTex);
	m_HorizonTex = 0;
	if(m_RetroCloudTex != 0) glDeleteTextures(1, &m_RetroCloudTex);
	m_RetroCloudTex = 0;

	CTexture::unload();
}

//The fog should disappear in the sky
CVector CBackground::getFogColor() const
{
	if(m_Sky) return 0.35 * m_FogColor + 0.65 * m_Sky->getHorizonColor();
	return m_FogColor;
}

CVector CBackground::getClearColor() const
{
	if(m_Sky) return m_Sky->getHorizonColor();
	if(m_Retro) return m_HorizonAlpha < 1.0 ? m_FogColor : m_SkyColor; //in fog and rain, the sky is gray
	return 0.5 * (m_HorizonSkyColor + m_SkyColor);
}


void CBackground::draw() const
{
	if(!m_ShowTextures && !m_ShowGradient && !m_Sky) return;

	glDisable(GL_LIGHTING);
	glDisable(GL_CULL_FACE);

	bool fogEnabled = glIsEnabled(GL_FOG);
	glDisable(GL_FOG);

	if(m_Sky)
		m_Sky->draw(m_Timer.getTime());
	else if(m_ShowGradient)
		drawSkybox();

	if(m_ShowTextures)
	{
		glColor3f(m_EnvironmentColor.x, m_EnvironmentColor.y, m_EnvironmentColor.z);

		if(!m_Sky && !m_Retro) drawClouds();
		if(m_RetroCloudTex != 0) drawRetroClouds();
		drawGround();
		glColor4f(m_EnvironmentColor.x, m_EnvironmentColor.y, m_EnvironmentColor.z, m_HorizonAlpha);
		drawHorizon();

		glColor3f(1, 1, 1);
	}

	if(fogEnabled) glEnable(GL_FOG);

	glEnable(GL_CULL_FACE);
	glEnable(GL_LIGHTING);
}

void CBackground::drawSkybox() const
{
	float vmax = 10.0;
	float hmax = 10.0 * vmax;

	glBindTexture(GL_TEXTURE_2D, 0);

	glBegin(GL_TRIANGLE_FAN);

	glColor3f(m_SkyColor.x, m_SkyColor.y, m_SkyColor.z);
	glVertex3f(0.0, vmax, 0.0);

	glColor3f(m_HorizonSkyColor.x, m_HorizonSkyColor.y, m_HorizonSkyColor.z);

	glVertex3f(0.0, 0.0, -hmax);
	glVertex3f(-hmax, 0.0, -hmax);
	glVertex3f(-hmax, 0.0, 0.0);
	glVertex3f(-hmax, 0.0, hmax);
	glVertex3f(0.0, 0.0, hmax);
	glVertex3f(hmax, 0.0, hmax);
	glVertex3f(hmax, 0.0, 0.0);
	glVertex3f(hmax, 0.0, -hmax);
	glVertex3f(0.0, 0.0, -hmax);

	glEnd();
}

void CBackground::drawClouds() const
{
	float vmax = 10.0;
	float hmax = 100.0 * vmax;
	float tiling = 10.0;

	float t = 0.01 * m_Timer.getTime();
	float drift = t - (float)((int)t);

	CTexture::draw();

	glNormal3f(0.0, -1.0, 0.0); //not really necessary, because there's no lighting

	glBegin(GL_TRIANGLE_FAN);

	glTexCoord2f(drift, drift);
	glVertex3f(0.0, vmax, 0.0);

	glTexCoord2f(drift, -tiling + drift);
	glVertex3f(0.0, vmax, -hmax);

	glTexCoord2f(-tiling + drift, -tiling + drift);
	glVertex3f(-hmax, vmax, -hmax);

	glTexCoord2f(-tiling + drift, drift);
	glVertex3f(-hmax, vmax, 0.0);

	glTexCoord2f(-tiling + drift, tiling + drift);
	glVertex3f(-hmax, vmax, hmax);

	glTexCoord2f(drift, tiling + drift);
	glVertex3f(0.0, vmax, hmax);

	glTexCoord2f(tiling + drift, tiling + drift);
	glVertex3f(hmax, vmax, hmax);

	glTexCoord2f(tiling + drift, drift);
	glVertex3f(hmax, vmax, 0.0);

	glTexCoord2f(tiling + drift, -tiling + drift);
	glVertex3f(hmax, vmax, -hmax);

	glTexCoord2f(drift, -tiling + drift);
	glVertex3f(0.0, vmax, -hmax);

	glEnd();
}

//Three white clouds with a gray lower side, one above the other in the picture
#define NUM_CLOUD_SHAPES 3
void CBackground::loadRetroClouds()
{
	struct SBall
	{
		float x, y, r; //the width is 1.0, the height 0.5
	};
	static const std::vector<SBall> shapes[NUM_CLOUD_SHAPES] = {
		{{0.17, 0.17, 0.10}, {0.33, 0.25, 0.14}, {0.52, 0.29, 0.16}, {0.70, 0.24, 0.13}, {0.85, 0.17, 0.09}},
		{{0.14, 0.15, 0.08}, {0.28, 0.20, 0.11}, {0.44, 0.17, 0.09}, {0.62, 0.25, 0.15}, {0.80, 0.20, 0.11}, {0.90, 0.15, 0.07}},
		{{0.26, 0.19, 0.11}, {0.42, 0.27, 0.15}, {0.60, 0.23, 0.13}, {0.74, 0.17, 0.08}}};
	const int w = theMainConfig->getValue("graphics", "retro_pixels") == "large" ? 32 : 64, h = w / 2;
	const float bottom = 0.14, gray = 0.06;

	std::vector<unsigned char> pixels(4 * w * h * NUM_CLOUD_SHAPES, 0);
	for(int s = 0; s < NUM_CLOUD_SHAPES; s++)
	{
		auto isCloud = [&](float x, float y)
		{
			return y > bottom && std::any_of(shapes[s].begin(), shapes[s].end(), [&](const SBall &b)
				{ return (x - b.x) * (x - b.x) + (y - b.y) * (y - b.y) < b.r * b.r; });
		};
		for(int i = 0; i < w * h; i++)
		{
			const float x = (i % w + 0.5) / w, y = (i / w + 0.5) / w;
			unsigned char *p = pixels.data() + 4 * (i + s * w * h);
			const bool white = isCloud(x, y);
			if(!white && !isCloud(x + 0.5 * gray, y + gray)) continue;
			p[0] = white ? 255 : 178;
			p[1] = white ? 255 : 174;
			p[2] = white ? 255 : 168;
			p[3] = 255;
		}
	}

	if(m_RetroCloudTex == 0) glGenTextures(1, &m_RetroCloudTex);
	glBindTexture(GL_TEXTURE_2D, m_RetroCloudTex);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
	glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, w, h * NUM_CLOUD_SHAPES, 0, GL_RGBA, GL_UNSIGNED_BYTE, pixels.data());
}

//Around the world, in different heights
void CBackground::drawRetroClouds() const
{
	static const struct
	{
		float angle, height, width; //degrees; relative to the distance
		int shape;
	} clouds[] = {{12, 0.088, 0.085, 0}, {35, 0.066, 0.09, 1}, {58, 0.095, 0.07, 2}, {83, 0.070, 0.085, 0}, {106, 0.092, 0.09, 1},
		{131, 0.064, 0.075, 2}, {154, 0.086, 0.08, 1}, {181, 0.068, 0.09, 0}, {207, 0.094, 0.075, 2}, {232, 0.063, 0.085, 1},
		{258, 0.080, 0.08, 0}, {286, 0.066, 0.09, 1}, {311, 0.095, 0.075, 2}, {337, 0.070, 0.085, 0}}; //the mountains are up to 0.05 high
	const float distance = 10.0;

	glBindTexture(GL_TEXTURE_2D, m_RetroCloudTex);
	glBegin(GL_QUADS);
	for(const auto &c : clouds)
	{
		const float a = c.angle * M_PI / 180.0, w = 0.5 * c.width * distance, y = c.height * distance;
		const float x = distance * sinf(a), z = -distance * cosf(a), dx = w * cosf(a), dz = w * sinf(a);
		const float t0 = float(c.shape) / NUM_CLOUD_SHAPES, t1 = float(c.shape + 1) / NUM_CLOUD_SHAPES;
		glTexCoord2f(0, t0);
		glVertex3f(x - dx, y, z - dz);
		glTexCoord2f(1, t0);
		glVertex3f(x + dx, y, z + dz);
		glTexCoord2f(1, t1);
		glVertex3f(x + dx, y + w, z + dz);
		glTexCoord2f(0, t1);
		glVertex3f(x - dx, y + w, z - dz);
	}
	glEnd();
}

//Below the picture: high above the ground, on a slope or at the edge of the track, there would be sky
void CBackground::drawGround() const
{
	const float vmax = 10.0, top = -0.05 * vmax, fade = -0.085 * vmax, row = 0.12;
	static const float corners[4][2] = {{-1, -1}, {1, -1}, {1, 1}, {-1, 1}};
	const CVector &e = m_EnvironmentColor;

	glBindTexture(GL_TEXTURE_2D, 0);
	glColor4f(m_GroundColor.x, m_GroundColor.y, m_GroundColor.z, m_HorizonAlpha);
	glBegin(GL_TRIANGLES);
	for(int i = 0; i < 4; i++)
	{
		const float *a = corners[i], *b = corners[(i + 1) % 4];
		glVertex3f(vmax * a[0], top, vmax * a[1]);
		glVertex3f(vmax * b[0], top, vmax * b[1]);
		glVertex3f(0.0, -vmax, 0.0);
	}
	glEnd();
	if(m_Retro) return;

	//The lowest rows of the picture, upside down, change into that color, or there would be an edge
	glBindTexture(GL_TEXTURE_2D, m_HorizonTex);
	glBegin(GL_QUADS);
	for(int i = 0; i < 4; i++)
	{
		const float *a = corners[i], *b = corners[(i + 1) % 4];
		glColor4f(e.x, e.y, e.z, m_HorizonAlpha);
		glTexCoord2f(0, 0);
		glVertex3f(vmax * a[0], top, vmax * a[1]);
		glTexCoord2f(2, 0);
		glVertex3f(vmax * b[0], top, vmax * b[1]);
		glColor4f(e.x, e.y, e.z, 0.0);
		glTexCoord2f(2, row);
		glVertex3f(vmax * b[0], fade, vmax * b[1]);
		glTexCoord2f(0, row);
		glVertex3f(vmax * a[0], fade, vmax * a[1]);
	}
	glEnd();
}

void CBackground::drawHorizon() const
{
	float vmax = 10.0;
	//float hmax = 100.0*vmax;

	glBindTexture(GL_TEXTURE_2D, m_HorizonTex);

	glBegin(GL_QUADS);

	//North
	glTexCoord2f(0, 0);
	glVertex3f(-vmax, -0.05 * vmax, -vmax);
	glTexCoord2f(2, 0);
	glVertex3f(vmax, -0.05 * vmax, -vmax);
	glTexCoord2f(2, 1);
	glVertex3f(vmax, 0.05 * vmax, -vmax);
	glTexCoord2f(0, 1);
	glVertex3f(-vmax, 0.05 * vmax, -vmax);

	//South
	glTexCoord2f(0, 0);
	glVertex3f(vmax, -0.05 * vmax, vmax);
	glTexCoord2f(2, 0);
	glVertex3f(-vmax, -0.05 * vmax, vmax);
	glTexCoord2f(2, 1);
	glVertex3f(-vmax, 0.05 * vmax, vmax);
	glTexCoord2f(0, 1);
	glVertex3f(vmax, 0.05 * vmax, vmax);

	//West
	glTexCoord2f(0, 0);
	glVertex3f(-vmax, -0.05 * vmax, vmax);
	glTexCoord2f(2, 0);
	glVertex3f(-vmax, -0.05 * vmax, -vmax);
	glTexCoord2f(2, 1);
	glVertex3f(-vmax, 0.05 * vmax, -vmax);
	glTexCoord2f(0, 1);
	glVertex3f(-vmax, 0.05 * vmax, vmax);

	//East
	glTexCoord2f(0, 0);
	glVertex3f(vmax, -0.05 * vmax, -vmax);
	glTexCoord2f(2, 0);
	glVertex3f(vmax, -0.05 * vmax, vmax);
	glTexCoord2f(2, 1);
	glVertex3f(vmax, 0.05 * vmax, vmax);
	glTexCoord2f(0, 1);
	glVertex3f(vmax, 0.05 * vmax, -vmax);

	glEnd();
}
