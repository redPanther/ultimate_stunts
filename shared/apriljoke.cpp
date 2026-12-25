/***************************************************************************
                          apriljoke.cpp  -  Gas and brake change places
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



#include <algorithm>
#include <random>

#include "apriljoke.h"

CAprilJoke theAprilJoke;

//Not rand(), because the computer players use that
static float getRandom(float from, float to)
{
	static std::mt19937 generator{std::random_device{}()};
	return from + (to - from) * ((generator() >> 8) / 16777216.0f);
}

void CAprilJoke::start(bool enabled)
{
	m_Enabled = enabled;
	m_Swapped = m_Ended = false;
	m_Border = 0.0;
	m_Next = getRandom(10.0, 20.0);
}

void CAprilJoke::update(float time)
{
	if(!m_Enabled) return;
	const float t = time - m_Next, end = WARNING + LENGTH;
	const bool before = m_Swapped;
	m_Swapped = t >= WARNING && t < end;
	m_Ended = m_Ended || (before && !m_Swapped);
	m_Border = std::clamp(std::min(t / FADE, 1.0f - (t - end) / FADE), 0.0f, 1.0f);
	if(t > end + FADE) m_Next = time + getRandom(18.0, 35.0);
}

bool CAprilJoke::hasEnded()
{
	const bool ret = m_Ended;
	m_Ended = false;
	return ret;
}
