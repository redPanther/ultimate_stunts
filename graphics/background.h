/***************************************************************************
                          background.h  -  A sky box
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

#ifndef BACKGROUND_H
#define BACKGROUND_H

#include "usgl.h"

#include <memory>

#include "sky.h"
#include "texture.h"
#include "timer.h"

/**
  *@author CJP
  */

class CBackground : public CTexture
{
public:
	CBackground(CDataManager *manager);
	~CBackground() override;

	bool load(const CString &filename, const CParamList &list) override;
	void unload() override;

	CVector getFogColor() const;

	CVector getClearColor() const;

	//The land below the horizon, with its light. Without a call after load, it is like the lower edge of the picture
	void setGroundColor(const CVector &color) { m_GroundColor = color; }


	void draw() const;

protected:
	CTimer m_Timer;

	GLuint m_HorizonTex = 0;
	GLuint m_RetroCloudTex = 0; //only on a clear day

	bool m_ShowTextures = false, m_ShowGradient = false;
	bool m_Retro = false; //one color for the sky, see retro.h

	std::unique_ptr<CSky> m_Sky; //empty if the old sky is used

	float m_HorizonAlpha = 0.0;
	CVector m_GroundColor;

	CVector m_SkyColor;
	CVector m_HorizonSkyColor;
	CVector m_FogColor;
	CVector m_EnvironmentColor;

	void drawSkybox() const;
	void drawClouds() const;
	void loadRetroClouds();
	void drawRetroClouds() const;
	void drawGround() const;
	void drawHorizon() const;
};

#endif
