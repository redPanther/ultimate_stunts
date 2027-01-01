/***************************************************************************
                          reflection.h  -  A dynamic reflection map
                             -------------------
    begin                : ma sep 20 2004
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

#ifndef REFLECTION_H
#define REFLECTION_H

#include "usgl.h"

#include "renderer.h"
#include "graphicsettings.h"

/**
  *@author CJP
  */

//ONLY USE DERIVED CLASSES (CStaticReflection and CDynamicReflection)
class CReflection
{
public:
	CReflection();
	~CReflection();

	void enable(const SGraphicSettings *settings);
	void disable();
	bool isSky() const { return m_IsSky; }

protected:
	bool m_IsSky = false; //only a picture, and not what is really around
	GLuint m_Texture = 0; //spheremap texture
	CVector m_Light = CVector(1.0, 1.0, 1.0); //the picture of the sky was made by day

	const SGraphicSettings *m_CurrentSettings = nullptr;

	float oldambient[4]; //temporary place to put the ambient color
};

#endif
