/***************************************************************************
                          sky.h  -  A sky with moving clouds, sun, moon and stars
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


#ifndef SKY_H
#define SKY_H

#include "glextensions.h"
#include "vector.h"

/*
Calculates the sky for every pixel, from the position of the sun. The colors of
the track only have a small influence, for a special atmosphere.
*/
class CSky
{
public:
	CSky();
	~CSky();

	//False if the OpenGL driver can't do it. Requires an OpenGL context.
	bool init();

	void setEnvironment(const CVector &lightDir, const CVector &horizonColor,
		const CVector &fogColor, bool night, float cloudCover);

	//A picture for the clouds instead of calculated ones, or 0. It is repeated, and only used in clear weather
	void setCloudPicture(GLuint texture) { m_CloudPicture = texture; }

	//The average color just above the horizon, for the fog
	const CVector &getHorizonColor() const { return m_Horizon; }

	//The modelview matrix should only have the rotation of the camera
	void draw(float time) const;

private:
	GLuint m_Program, m_NoiseTexture;

	GLuint m_CloudPicture = 0;

	CVector m_ToSun, m_SunColor, m_Zenith, m_Horizon, m_SunGlow, m_CloudLight, m_CloudShadow;
	float m_Night, m_CloudCover;

	void createNoise();
	void setColors(const CVector &horizonColor);
	void setUniform(const char *name, const CVector &v) const;
};

#endif
