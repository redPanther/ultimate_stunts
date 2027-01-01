/***************************************************************************
                          soundworld.cpp  -  All the sound data
                             -------------------
    begin                : ma aug 11 2003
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

#include "car.h"
#include "retro.h"
#include "soundworld.h"
#include "datafile.h"
#include "holiday.h"
#include "lconfig.h"

#include <cstdio>

CSoundWorld::CSoundWorld()
{
}

CSoundWorld::~CSoundWorld()
{
}

bool CSoundWorld::loadObjects()
{
	std::vector<CDataObject *> sounds = theWorld->getObjectArray(CDataObject::eSample);
	for(unsigned int i = 0; i < sounds.size(); i++)
	{
		//TODO: check ID
		loadObject(sounds[i]->getFilename(), CParamList(), CDataObject::eSample);
	}

	//By default, the sounds fit to the graphics
	const CString style = theMainConfig->getValue("sound", "style");
	m_Retro = style == "1990" || (style != "modern" && isRetroStyle());
	auto load = [this](const char *modern, const char *retro)
	{ return loadObject(m_Retro ? retro : modern, CParamList(), CDataObject::eSample); };

	//In the order of CCollisionData::eSurface
	const int impactIDs[] = {
		load("sounds/impact_stone.wav", "sounds/1990/impact_stone.wav"),
		load("sounds/impact_metal.wav", "sounds/1990/impact_metal.wav"),
		load("sounds/impact_wood.wav", "sounds/1990/impact_wood.wav"),
		load("sounds/impact_soft.wav", "sounds/1990/impact_soft.wav")};
	for(int i = 0; i < 4; i++) m_Impacts[i] = (CSndSample *)getObject(CDataObject::eSample, impactIDs[i]);
	unsigned int fatalcrashsoundID = load("sounds/crash.wav", "sounds/1990/crash.wav");
	unsigned int landingsoundID = load("sounds/landing.wav", "sounds/1990/landing.wav");
	unsigned int skidsoundID = load("cars/generic/skid.wav", "sounds/1990/skid.wav");
	unsigned int metalskidsoundID = load("cars/generic/skid_metal.wav", "sounds/1990/scrape.wav");
	unsigned int hornsoundID = isAprilFoolsDay() ? loadObject("sounds/quack.wav", CParamList(), CDataObject::eSample) : load("sounds/horn.wav", "sounds/1990/horn.wav");
	unsigned int splashsoundID = load("sounds/splash.wav", "sounds/1990/splash.wav");
	unsigned int generatorsoundID = loadObject("sounds/electric_brake.wav", CParamList(), CDataObject::eSample);
	unsigned int retroEngineID = m_Retro ? loadObject("sounds/1990/engine.wav", CParamList(), CDataObject::eSample) : 0;

	if(theWorld->m_Conditions.rain > 0.0 && !theWorld->getTrack()->m_Environment.m_Winter) //snow is silent
	{
		int rain = loadObject("environment/rain.wav", CParamList(), CDataObject::eSample);
		CSoundObj *so = new CSoundObj(0);
		so->setSample((CSndSample *)getObject(CDataObject::eSample, rain));
		so->m_SoundType = CSoundObj::eRain;
		m_Channels.push_back(so);
	}

	if(theMainConfig->getValue("graphics", "speed_effect") != "off" && !m_Retro)
	{
		int wind = loadObject("environment/wind.wav", CParamList(), CDataObject::eSample);
		CSoundObj *so = new CSoundObj(0);
		so->setSample((CSndSample *)getObject(CDataObject::eSample, wind));
		so->m_SoundType = CSoundObj::eWind;
		so->setVolume(0);
		m_Channels.push_back(so);
	}

	for(unsigned int i = 0; i < theWorld->getNumObjects(CDataObject::eMovingObject); i++)
	{
		const CMovingObject *mo = theWorld->getMovingObject(i);
		if(mo->m_Ghost) continue;

		{ //engine sound
			CSoundObj *so = new CSoundObj(i);
			const bool retro = m_Retro && mo->getType() == CMessageBuffer::car && !((const CCar *)mo)->isElectric();
			so->setSample((CSndSample *)getObject(CDataObject::eSample, retro ? retroEngineID : mo->m_Sounds[0]));
			so->setPosVel(CVector(0, 0, 0), CVector(0, 0, 0));
			so->m_SoundType = CSoundObj::eEngine;
			m_Channels.push_back(so);
		}
		if(mo->getType() == CMessageBuffer::car && ((const CCar *)mo)->isElectric())
		{ //the motor as a generator
			CSoundObj *so = new CSoundObj(i);
			so->setSample((CSndSample *)getObject(CDataObject::eSample, generatorsoundID));
			so->setPosVel(CVector(0, 0, 0), CVector(0, 0, 0));
			so->setVolume(0);
			so->m_SoundType = CSoundObj::eGenerator;
			m_Channels.push_back(so);
		}
		{ //skid sound
			CSoundObj *so = new CSoundObj(i);
			so->setSample((CSndSample *)getObject(CDataObject::eSample, skidsoundID));
			so->setPosVel(CVector(0, 0, 0), CVector(0, 0, 0));
			so->m_SoundType = CSoundObj::eSkid;
			m_Channels.push_back(so);
		}
		{ //wall skid sound
			CSoundObj *so = new CSoundObj(i);
			so->setSample((CSndSample *)getObject(CDataObject::eSample, metalskidsoundID));
			so->setPosVel(CVector(0, 0, 0), CVector(0, 0, 0));
			so->m_SoundType = CSoundObj::eWallSkid;
			m_Channels.push_back(so);
		}
		{ //landing; before the crash sound, which is silent then
			CSoundObj *so = new CSoundObj(i, false);
			so->setSample((CSndSample *)getObject(CDataObject::eSample, landingsoundID));
			so->setPosVel(CVector(0, 0, 0), CVector(0, 0, 0));
			so->m_SoundType = CSoundObj::eLanding;
			m_Channels.push_back(so);
		}
		{ //crash sound
			CSoundObj *so = new CSoundObj(i, false);
			so->setSample(m_Impacts[0]);
			so->setPosVel(CVector(0, 0, 0), CVector(0, 0, 0));
			so->m_SoundType = CSoundObj::eCrash;
			m_Channels.push_back(so);
		}
		{ //fatal crash sound
			CSoundObj *so = new CSoundObj(i, false);
			so->setSample((CSndSample *)getObject(CDataObject::eSample, fatalcrashsoundID));
			so->setPosVel(CVector(0, 0, 0), CVector(0, 0, 0));
			so->m_SoundType = CSoundObj::eFatalCrash;
			m_Channels.push_back(so);
		}

		if(mo->getType() == CMessageBuffer::car)
		{ //horn and splash
			CSoundObj *so = new CSoundObj(i, false);
			so->setSample((CSndSample *)getObject(CDataObject::eSample, hornsoundID));
			so->setPosVel(CVector(0, 0, 0), CVector(0, 0, 0));
			so->m_SoundType = CSoundObj::eHorn;
			m_Channels.push_back(so);

			so = new CSoundObj(i, false);
			so->setSample((CSndSample *)getObject(CDataObject::eSample, splashsoundID));
			so->setPosVel(CVector(0, 0, 0), CVector(0, 0, 0));
			so->m_SoundType = CSoundObj::eSplash;
			m_Channels.push_back(so);
		}
	}

	return true;
}

void CSoundWorld::unloadObjects()
{

	for(unsigned int i = 0; i < m_Channels.size(); i++)
		delete m_Channels[i];

	m_Channels.clear();

	unloadAll();
}

CDataObject *CSoundWorld::createObject(const CString &filename, const CParamList &plist, CDataObject::eDataType type)
{
	CDataObject *obj = CDataManager::createObject(filename, plist, type);
	if(obj != nullptr) return obj;

	if(type == CDataObject::eSample)
		return new CSndSample(this);

	return nullptr; //to be overloaded
}
