/***************************************************************************
                          carrulestatus.cpp  -  Rule status of a racing car
                             -------------------
    begin                : wo apr 6 2005
    copyright            : (C) 2005 by CJP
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

#include <cstdio>

#include <algorithm>

#include "lconfig.h"
#include "debug.h"

#include "carrulestatus.h"
#include "world.h"
#include "cstring.h"

static const CCarRuleStatus::SDamageModel damageModels[] = {
	{"easy", 8.0, 70.0, 0.2, 25.0, 0.15},
	{"normal", 6.0, 45.0, 0.4, 25.0, 0.3},
	{"hard", 5.0, 25.0, 0.6, 25.0, 0.5},
	{"classic", 10.0, 10.0, 0.0, 30.0, 1.0} //like the original game: every crash is fatal
};

//Collisions within this time (s) belong together
#define IMPACT_TIME 0.3

//The engine loses power when there is more damage than this
#define POWER_LOSS_DAMAGE 0.3

static const CCarRuleStatus::SDamageModel *getDamageModel()
{
	CString cnf = theMainConfig->getValue("simulation", "difficulty");

	//Older configuration files only have this setting
	if(cnf == "" && theMainConfig->getValue("simulation", "cars_can_crash") == "false")
		cnf = "off";

	if(cnf == "off") return nullptr;

	for(unsigned int i = 0; i < sizeof(damageModels) / sizeof(damageModels[0]); i++)
		if(cnf == damageModels[i].name)
			return damageModels + i;

	return damageModels + 1; //default: normal
}

CCarRuleStatus::CCarRuleStatus()
{
	m_DamageModel = getDamageModel();
	m_Damage = 0.0;
	m_ImpactTime = -1000.0;
	m_ImpactDamage = 0.0;

	float t = 0.0; //theWorld->m_LastTime;

	startTime = t; //time when it started racing
	penaltyTime = 0.0; //penalty time accumulated while playing
	finishTime = t; //time when it finished racing

	//maxTileTime = 0.0;


	state = eNotStarted;
}

CCarRuleStatus::~CCarRuleStatus()
{
}

bool CCarRuleStatus::start()
{
	float t = theWorld->m_LastTime;

	startTime = t; //time when it started racing
	penaltyTime = 0.0; //penalty time accumulated while playing
	finishTime = t; //time when it finished racing

	//maxTileTime = 0.0;

	m_Damage = 0.0;
	m_ImpactTime = -1000.0;
	m_ImpactDamage = 0.0;

	state = eRacing;

	lastPosition.resize(theWorld->getTrack()->m_Routes.size());
	for(unsigned int i = 0; i < lastPosition.size(); i++)
		lastPosition[i] = -1;
	lastPosition[0] = 0;
	currentRoute = 0;
	currentTile = 0;

	return true;
}

bool CCarRuleStatus::finish()
{
	if(state == eRacing)
	{
		finishTime = theWorld->m_LastTime; //time when it finished racing
		state = eFinished;

		debugPrint(
			"YOU FINISHED!\n"
			"Driving time: %s\n"
			"Penalty time: %s\n"
			"\n"
			"Total time:   %s\n",
			CString().fromTime(finishTime - startTime).c_str(),
			CString().fromTime(penaltyTime).c_str(),
			CString().fromTime(finishTime - startTime + penaltyTime).c_str());

		return true;
	}

	return false;
}

bool CCarRuleStatus::crash()
{
	/*
	It sounds weird to be able to crash when not started, but
	allowing this is necessary for network games, because
	the state is transferred in an incomplete way
	*/
	if(state == eRacing || state == eNotStarted)
	{
		finishTime = theWorld->m_LastTime; //time when it finished racing
		state = eCrashed;
		m_Damage = 1.0;
		return true;
	}

	return false;
}

bool CCarRuleStatus::addImpact(float speed, float time)
{
	if(m_DamageModel == nullptr || speed <= m_DamageModel->minSpeed) return false;
	if(state != eRacing && state != eNotStarted) return false;

	//The damage depends on the kinetic energy
	float v0 = m_DamageModel->minSpeed, v1 = m_DamageModel->wreckSpeed;
	float damage = 1.0;
	if(speed < v1)
		damage = (speed * speed - v0 * v0) / (v1 * v1 - v0 * v0);

	//Only count the part that is worse than what we already had in this collision
	if(time < m_ImpactTime || time > m_ImpactTime + IMPACT_TIME)
	{
		m_ImpactDamage = 0.0;
		m_ImpactTime = time;
	}
	if(damage <= m_ImpactDamage) return false;

	m_Damage += damage - m_ImpactDamage;
	m_ImpactDamage = damage;

	if(m_Damage < 1.0) return false;
	return crash();
}

//Fast cars end the jumps of normal tracks with up to 36 m/s; 43 m/s is a fall of 45 m
float CCarRuleStatus::getLandingImpact(float speed, float cosAngle) const
{
	if(m_DamageModel == nullptr) return 0.0;

	//If it lands on its side or on its roof, the wheels don't help
	const float wheels = std::max(0.0f, std::min(1.0f, 2.0f * (cosAngle - 0.3f)));
	return 1.3 * (speed - m_DamageModel->softLanding * wheels);
}

bool CCarRuleStatus::addWater(float part)
{
	if(m_DamageModel == nullptr || state != eRacing) return false;
	m_Damage += part * m_DamageModel->waterDamage;
	return m_Damage >= 1.0 && crash();
}

float CCarRuleStatus::getPowerFactor() const
{
	if(m_DamageModel == nullptr || m_Damage <= POWER_LOSS_DAMAGE) return 1.0;

	return 1.0 - m_DamageModel->powerLoss * (m_Damage - POWER_LOSS_DAMAGE) / (1.0 - POWER_LOSS_DAMAGE);
}

bool CCarRuleStatus::addPenalty(float time)
{
	if(state == eRacing)
	{
		debugPrint("PENALTY TIME: %.2f s\n", time);
		penaltyTime += time; //penalty time accumulated while playing
		return true;
	}

	return false;
}
