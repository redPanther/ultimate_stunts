/***************************************************************************
                          soundobj.h  -  A sound channel object
                             -------------------
    begin                : di feb 25 2003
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

#ifndef SOUNDOBJ_H
#define SOUNDOBJ_H

/**
  *@author CJP
  */

#ifdef HAVE_CONFIG_H
#include <config.h>
#endif

#include "cstring.h"
#include "landingwatcher.h"
#include "vector.h"
#include "sndsample.h"

class CSoundObj
{
public:
	CSoundObj(int movingobjectID, bool looping = true);
	~CSoundObj();
	int setSample(CSndSample *s);

	void setPos(CVector p);
	void setVel(CVector v);
	void setPosVel(CVector p, CVector v);

	void setFrequency(float f); //1.0 = original sound
	void setVolume(int v); //0 - 255
	int getVolume() const; //0 - 255

	void playOnce(); //for non-looping channels
	float getPlayTime() const;

	int getMovingObjectID()
	{ return m_MovingObjectID; }

	//a hint to CSound about its identity:
	enum
	{
		eEngine,
		eGenerator, //an electric car that brakes
		eSkid,
		eWallSkid,
		eLanding,
		eCrash,
		eFatalCrash,
		eHorn,
		eSplash,
		eRain,
		eWind
	} m_SoundType;

	bool m_Pressed = false; //of a horn. Or of a splash: the car is in the water
	CLandingWatcher m_Landing;
	float m_SmoothPitch = 0.0, m_SmoothVolume = 0.0; //of an engine

protected:
	CVector m_Pos;
	CVector m_Vel;
	int m_Volume = 0;
	int m_MovingObjectID;
	bool m_Looping;

	float m_PlayStartTime;

	CSndSample *m_CurrentSample;

#ifdef HAVE_LIBOPENAL
	bool m_WorkaroundPitchBug;

	unsigned int m_Source = 0;
#endif
};

#endif
