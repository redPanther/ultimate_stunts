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

#include <cmath>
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
	if(!CTexture::load(filename, list)) return false;

	m_ShowGradient = theMainConfig->getValue("graphics", "shadows_smooth") == "true";

	m_SkyColor = m_ParamList.getValue("skycol", "0,0,0").toVector();
	m_HorizonSkyColor = m_ParamList.getValue("horizonskycol", "0,0,0").toVector();
	m_FogColor = m_ParamList.getValue("fogcol", "0,0,0").toVector();
	m_EnvironmentColor = m_ParamList.getValue("envcol", "0,0,0").toVector();

	m_Retro = isRetroStyle();
	if(m_Retro) m_ShowGradient = false;

	if(!m_Retro && theMainConfig->getValue("graphics", "realistic_sky") != "false" &&
		theMainConfig->getValue("graphics", "shaders") != "false")
	{
		if(!m_Sky) m_Sky = std::make_unique<CSky>();
		if(m_Sky->init())
			m_Sky->setEnvironment(
				m_ParamList.getValue("lightdir", "0,-1,0").toVector(),
				m_HorizonSkyColor, m_FogColor,
				m_ParamList.getValue("night", "false") == "true",
				m_ParamList.getValue("cloudcover", "0.0").toFloat());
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
