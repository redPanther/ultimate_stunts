/***************************************************************************
                          lodtexture.h  -  Texture with multiple Levels Of Detail
                             -------------------
    begin                : do okt 28 2004
    copyright            : (C) 2004 by CJP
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

#ifndef LODTEXTURE_H
#define LODTEXTURE_H

#include "usgl.h"

#include "texture.h"

/**
  *@author CJP
  */

class CLODTexture : public CTexture
{
public:
	CLODTexture(CDataManager *manager);
	~CLODTexture() override;

	void unload() override;

	int getSizeX(int i) const;
	int getSizeY(int i) const;
	void draw(int lod) const;

	unsigned int getTextureID(int lod) const; //only for low-level hacking to make things faster
protected:
	GLuint m_Texture2;
	GLuint m_Texture3;
	GLuint m_Texture4;

	int sizex2 = 0, sizey2 = 0,
		sizex3 = 0, sizey3 = 0,
		sizex4 = 0, sizey4 = 0;

	RGBImageRec *loadFromImage(RGBImageRec *in_image, int xs, int ys) override;
};

#endif
