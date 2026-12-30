/***************************************************************************
                          texture.cpp  -  A texture class
                             -------------------
    begin                : Tue Jun 18 2002
    copyright            : (C) 2002 by CJP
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
#include "glextensions.h"
#include "texture.h"
#include "image.h"
#include "retro.h"
#include "datafile.h"
#include "season.h"

#include "usgl.h"
#include <cstdlib>
#include <cstdio>

CTexture::CTexture(CDataManager *manager) : CDataObject(manager, CDataObject::eMaterial)
{
	m_Color = CVector(0, 0, 0);
	m_TextureSmooth = true; //default

	m_Texture = 0;

	m_Sizex = m_Sizey = 256;
}

CTexture::~CTexture()
{
	unload();
}

static void addSnow(RGBImageRec &image, eSnow where)
{
	const float trees[] = {238.0, 243.0, 250.0}, ground[] = {170.0, 180.0, 199.0}; //like snow1.jpg
	const float *white = where == eSnowOnGrass ? ground : trees;
	const int bytes = image.format == 1 ? 4 : 3;
	const long pixels = long(image.sizeX) * image.sizeY;
	for(long i = 0; i < pixels; i++)
	{
		unsigned char *p = image.data + bytes * i;
		float snow;
		if(where == eSnowOnGrass)
			snow = p[1] > p[2] + 6 ? (p[1] - p[0] + 4) / 10.0 : 0.0; //gravel and earth are more red than green
		else
			snow = (0.30 * p[0] + 0.59 * p[1] + 0.11 * p[2] - 70.0) / 75.0;
		snow = snow < 0.0 ? 0.0 : (snow > 1.0 ? 1.0 : snow);
		for(int c = 0; c < 3; c++) p[c] = (unsigned char)(p[c] + 0.95 * snow * (white[c] - p[c]));
	}
}

bool CTexture::isWinter() const
{
	return m_ParamList.getValue("winter", "false") == "true";
}

bool CTexture::load(const CString &filename, const CParamList &list)
{
	CDataObject::load(filename, list);

	m_Sizex = m_ParamList.getValue("sizex", "256").toInt();
	m_Sizey = m_ParamList.getValue("sizey", "256").toInt();
	m_TextureSmooth = m_ParamList.getValue("smooth", "true") == "true";
	m_Flat = m_ParamList.getValue("flat", "false") == "true";

	const bool winter = isWinter();
	CDataFile f(winter ? getWinterPicture(m_Filename) : m_Filename);

	RGBImageRec *in_image = loadImage(f.useExtern());
	if(in_image == nullptr) return false;
	const bool snow = winter && getSnow(m_Filename) != eNoSnow, changed = snow || (winter && getWinterPicture(m_Filename) != m_Filename);
	if(snow) addSnow(*in_image, getSnow(m_Filename));
	if(m_Flat && (!changed || isPavedRoad(m_Filename)) && flattenSpecial(*in_image, m_Filename)) m_Flat = false; //done
	in_image = loadFromImage(in_image, m_Sizex, m_Sizey);
	freeImage(in_image);

	return true;
}

void CTexture::unload()
{
	if(!isLoaded()) return;

	glDeleteTextures(1, &m_Texture);
	m_Texture = 0;

	CDataObject::unload();
}

RGBImageRec *CTexture::loadImage(CString filename)
{
	return GenericImageLoad(filename.c_str());
}

/*
free's in_image
returns either a malloc'ed image, or NULL

Sometimes in_image is returned, and nothing is malloc'ed or free'd
*/
RGBImageRec *CTexture::loadFromImage(RGBImageRec *in_image, int xs, int ys)
{
	RGBImageRec *image;

	image = scaleImage(in_image, xs, ys);
	if(image == nullptr)
	{
		image = in_image; //in_image is not freed because we use it
	}
	else
	{
		freeImage(in_image); //no longer used because we have image
	}
	if(m_Flat) flattenImage(*image);

	glGenTextures(1, &m_Texture);
	glBindTexture(GL_TEXTURE_2D, m_Texture);

	if(image->format == 1) //RGBA
	{
		glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, image->sizeX, image->sizeY, 0, GL_RGBA, GL_UNSIGNED_BYTE, image->data);
	}
	else //Assume RGB
	{
		glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB8, image->sizeX, image->sizeY, 0, GL_RGB, GL_UNSIGNED_BYTE, image->data);
	}

	glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
	glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);

	if(m_TextureSmooth)
	{
		glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
		glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
	}
	else
	{
		glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
		glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
	}

	m_Sizex = image->sizeX;
	m_Sizey = image->sizeY;

	//determine color
	RGBImageRec *image2 = scaleImage(image, 1, 1);
	if(image2 == nullptr)
	{
		m_Color.x = (float)*(image->data) / 255;
		m_Color.y = (float)*(image->data + 1) / 255;
		m_Color.z = (float)*(image->data + 2) / 255;
	}
	else
	{
		m_Color.x = (float)*(image2->data) / 255;
		m_Color.y = (float)*(image2->data + 1) / 255;
		m_Color.z = (float)*(image2->data + 2) / 255;

		freeImage(image2);
	}

	return image;
}

void CTexture::freeImage(RGBImageRec *image)
{
	if(image != nullptr)
	{
		if(image->data != nullptr) free(image->data);
		free(image);
	}
}

void CTexture::draw() const
{
	if(getSizeX() <= 4 || getSizeY() <= 4)
	{
		printf("   Error: trying to draw a too small texture:\n"
			   "   x=%d, y=%d\n",
			getSizeX(), getSizeY());
		return;
	}

	glBindTexture(GL_TEXTURE_2D, m_Texture);
}

int CTexture::getSizeX() const
{
	return m_Sizex;
}

int CTexture::getSizeY() const
{
	return m_Sizey;
}

CVector CTexture::getColor() const
{
	//printf("Returning texture color: %f,%f,%f\n", m_Color.x, m_Color.y, m_Color.z);
	return m_Color;
}

void CTexture::setMipmapFilter()
{
	CGLExtensions ext;
	if(!ext.hasFramebuffers) return;

	ext.glGenerateMipmap(GL_TEXTURE_2D);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
	if(ext.maxAnisotropy > 1.0)
		glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_MAX_ANISOTROPY_EXT,
			ext.maxAnisotropy < 8.0 ? ext.maxAnisotropy : 8.0);
}

/*
returns NULL when in already has the right size
*/
RGBImageRec *CTexture::scaleImage(RGBImageRec *in, int xs, int ys)
{
	int sizex, sizey;
	unsigned char *bitmapdata;
	RGBImageRec *out;

	if(xs < 1) xs = 1;
	if(ys < 1) ys = 1;

	sizex = (in->sizeX > xs) ? xs : in->sizeX;
	sizey = (in->sizeY > ys) ? ys : in->sizeY;

	if(sizex == in->sizeX && sizey == in->sizeY)
		return nullptr; //don't scale; use the same texture

	bitmapdata = (unsigned char *)malloc(4 * sizex * sizey * sizeof(unsigned char));
	out = (RGBImageRec *)malloc(sizeof(RGBImageRec));

	out->data = bitmapdata;
	out->sizeX = sizex;
	out->sizeY = sizey;
	out->format = in->format;

	int bsx;
	int bsy;
	int opp = 1;
	int i, j, x, y;
	int r, g, b, a;

	int pixsize = 3; //RGB
	if(in->format == 1) pixsize = 4; //RGBA

	bsx = in->sizeX / xs;
	bsy = in->sizeY / ys;

	if(bsx < 1) { bsx = 1; }
	if(bsy < 1) { bsy = 1; }
	opp = bsx * bsy;

	//printf("Original resolution: %dx%d\n",in->sizeX, in->sizeY);
	//printf("Resizing with blocksize %dx%d...\n",bsx,bsy);

	for(x = 0; x < sizex; x++)
		for(y = 0; y < sizey; y++)
		{
			r = g = b = a = 0;
			for(i = 0; i < bsx; i++)
				for(j = 0; j < bsy; j++)
				{
					r += *(in->data + pixsize * (bsx * x + i + in->sizeX * (bsy * y + j)));
					g += *(in->data + pixsize * (bsx * x + i + in->sizeX * (bsy * y + j)) + 1);
					b += *(in->data + pixsize * (bsx * x + i + in->sizeX * (bsy * y + j)) + 2);
					if(in->format == 1)
						a += *(in->data + pixsize * (bsx * x + i + in->sizeX * (bsy * y + j)) + 3);
				}

			*(bitmapdata + pixsize * (x + sizex * y)) = r / opp;
			*(bitmapdata + pixsize * (x + sizex * y) + 1) = g / opp;
			*(bitmapdata + pixsize * (x + sizex * y) + 2) = b / opp;
			if(in->format == 1)
				*(bitmapdata + pixsize * (x + sizex * y) + 3) = a / opp;
		}

	return out;
}
