/***************************************************************************
                          medals.cpp  -  Medals for good times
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
#include <cmath>
#include <zlib.h>

#include "conditions.h"
#include "datafile.h"
#include "medals.h"
#include "season.h"
#include "trackgenerator.h"

#define HEADER "MEDALS 1"
#define MAX_TIME 900.0 //s; there are no medals for longer tracks
#define GOLD_SKILL 1.1f
#define SILVER_SKILL 0.9

/*
----------------------------------------
   TIMES
----------------------------------------
*/

//The times are shown with two decimals, without rounding; so the same applies here
static int getHundredths(float time)
{
	return int(floorf(100.0 * time + 0.01));
}

EMedal SMedalTimes::getMedal(float time) const
{
	if(!exist() || time < 0.0) return eNoMedal;
	for(EMedal m : {eGoldMedal, eSilverMedal, eBronzeMedal})
		if(getHundredths(time) <= getHundredths(getTime(m))) return m;
	return eNoMedal;
}

float SMedalTimes::getTime(EMedal medal) const
{
	return medal == eGoldMedal ? gold : (medal == eSilverMedal ? silver : (medal == eBronzeMedal ? bronze : 0.0f));
}

SMedalTimes SMedalTimes::calculate(const CString &track, const CString &car, const CString &conditions)
{
	SMedalTimes ret;
	float normal = CTrackGenerator::test(track, MAX_TIME, car, SILVER_SKILL, conditions);
	if(normal <= 0.0) normal = 0.95 * CTrackGenerator::test(track, MAX_TIME, car, SILVER_SKILL - 0.1, conditions); //more careful
	if(normal <= 0.0) return ret;

	//On some tracks, going faster in the corners doesn't help much, or it's too fast
	float fast = CTrackGenerator::test(track, MAX_TIME, car, GOLD_SKILL, conditions);
	if(fast <= 0.0 || fast > 0.97 * normal) fast = 0.97 * normal;

	auto round = [](float time)
	{ return ceilf(100.0 * time) / 100.0; };
	ret.gold = round(fast);
	ret.silver = round(normal);
	ret.bronze = round(1.15 * normal);
	return ret;
}

/*
----------------------------------------
   MEDALS
----------------------------------------
*/

static CString getVariant(const CString &handling, const CString &conditions)
{
	SConditions c;
	c.setText(conditions);
	return handling + (c.weather == "rain" ? "-rain" : "");
}

static unsigned int getChecksum(const CString &track)
{
	if(!dataFileExists(track)) return 0;
	const CBinBuffer data = readTrackWithoutSeason(track);
	return crc32(0, data.data(), data.size());
}

int CMedals::find(const CString &track, const CString &car, const CString &variant) const
{
	for(unsigned int i = 0; i < m_Entries.size(); i++)
	{
		const SEntry &e = m_Entries[i];
		if(e.track == track && e.car == car && e.variant == variant) return i;
	}
	return -1;
}

SMedalTimes CMedals::getKnownTimes(const CString &track, const CString &car, const CString &handling, const CString &conditions) const
{
	const int i = find(track, car, getVariant(handling, conditions));
	return i < 0 || m_Entries[i].checksum != getChecksum(track) ? SMedalTimes() : m_Entries[i].times;
}

SMedalTimes CMedals::getTimes(const CString &track, const CString &car, const CString &handling, const CString &conditions)
{
	const CString variant = getVariant(handling, conditions);
	const unsigned int checksum = getChecksum(track);
	int i = find(track, car, variant);
	if(i >= 0 && m_Entries[i].checksum == checksum) return m_Entries[i].times;

	SEntry e;
	e.track = track;
	e.car = car;
	e.variant = variant;
	e.checksum = checksum;
	e.times = SMedalTimes::calculate(track, car, conditions);
	if(i >= 0) m_Entries[i] = e;
	else m_Entries.push_back(e);
	return e.times;
}

bool CMedals::isSuitable(const CString &track, const CString &car, const CString &handling, const CString &conditions, float power, float grip)
{
	const bool weaker = power < 1.0f || grip < 1.0f;
	if(!weaker && getTimes(track, car, handling, conditions).exist()) return true;

	//A weak car needs all its speed for some hills and ramps, so a brave driver can have more success than a careful one
	std::vector<float> skills = {1.0f, GOLD_SKILL, 0.95f};
	if(power != 1.0f || grip != 1.0f) skills.insert(skills.begin(), {0.9f, 0.8f}); //the times are for the normal car
	for(float skill : skills)
		if(CTrackGenerator::test(track, MAX_TIME, car, skill, conditions, power, grip) > 0.0) return true;

	for(const char *strong : {"cars/ferrarispider.conf", "cars/f1.conf"})
		if((car != strong || weaker) && getTimes(track, strong, handling, conditions).exist()) return false;
	return true; //there is something wrong with the track, or it is too long
}

EMedal CMedals::addTime(const CString &track, const CString &car, const CString &handling, const CString &conditions, float time, unsigned int driver)
{
	const int i = find(track, car, getVariant(handling, conditions));
	if(i < 0) return eNoMedal;
	const EMedal medal = m_Entries[i].times.getMedal(time);
	if(medal > m_Entries[i].getMedal(driver)) m_Entries[i].medals[driver] = medal;
	return medal;
}

EMedal CMedals::getMedal(const CString &track, const CString &car, const CString &handling, const CString &conditions, unsigned int driver) const
{
	const int i = find(track, car, getVariant(handling, conditions));
	return i < 0 ? eNoMedal : m_Entries[i].getMedal(driver);
}

EMedal CMedals::getBestMedal(const CString &track, const CString &handling, unsigned int driver) const
{
	EMedal ret = eNoMedal;
	for(const SEntry &e : m_Entries)
		if(e.track == track && (e.variant == handling || e.variant == handling + "-rain")) ret = std::max(ret, e.getMedal(driver));
	return ret;
}

unsigned int CMedals::count(EMedal medal, unsigned int driver) const
{
	return std::count_if(m_Entries.begin(), m_Entries.end(), [medal, driver](const SEntry &e)
		{ return e.getMedal(driver) == medal; });
}

void CMedals::removeDriver(unsigned int driver)
{
	for(SEntry &e : m_Entries) e.medals.erase(driver);
}

void CMedals::removeTrack(const CString &track)
{
	m_Entries.erase(std::remove_if(m_Entries.begin(), m_Entries.end(), [&track](const SEntry &e)
						{ return e.track == track; }),
		m_Entries.end());
}

/*
----------------------------------------
   FILE
----------------------------------------
*/

bool CMedals::load(const CString &filename)
{
	m_Entries.clear();
	if(!dataFileExists(filename, true)) return false;
	CDataFile f(filename);
	if(f.readl() != HEADER) return false;

	bool valid = false; //the last line with times
	const int maxLines = 100000;
	for(int i = 0; i < maxLines; i++)
	{
		CString line = f.readl();
		if(line == "END" || line == "\n") break;
		std::vector<CString> parts;
		for(int tab = line.inStr('\t'); tab >= 0; tab = line.inStr('\t'))
		{
			parts.push_back(line.mid(0, tab));
			line = line.mid(tab + 1);
		}
		parts.push_back(line);

		//The other drivers. Older versions ignore these lines
		if(parts.size() == 3 && parts[0] == "medal")
		{
			const int driver = parts[1].toInt(), won = parts[2].toInt();
			if(valid && driver > 1 && won > eNoMedal && won <= eGoldMedal) m_Entries.back().medals[driver] = EMedal(won);
			continue;
		}
		valid = false;
		if(parts.size() != 8) continue;

		SEntry e;
		e.track = parts[0];
		e.car = parts[1];
		e.variant = parts[2];
		e.checksum = strtoul(parts[3].c_str(), nullptr, 16);
		e.times.gold = parts[4].toFloat();
		e.times.silver = parts[5].toFloat();
		e.times.bronze = parts[6].toFloat();
		const int medal = parts[7].toInt();
		const SMedalTimes &t = e.times;
		if(!(t.gold > 0.0 && t.gold <= t.silver && t.silver <= t.bronze && t.bronze < 1e5) || medal < eNoMedal || medal > eGoldMedal) continue;
		if(medal != eNoMedal) e.medals[1] = EMedal(medal);
		m_Entries.push_back(e);
		valid = true;
	}
	return true;
}

bool CMedals::save(const CString &filename) const
{
	CDataFile f;
	if(!f.open(filename, true)) return false;
	f.writel(HEADER);
	for(const SEntry &e : m_Entries)
	{
		//A newer version could find a way to the finish, so it tries that again
		if(!e.times.exist()) continue;
		f.writel(e.track + "\t" + e.car + "\t" + e.variant + "\t" +
			CString().format("%08x\t%.2f\t%.2f\t%.2f\t%d", 100, e.checksum, e.times.gold, e.times.silver, e.times.bronze, int(e.getMedal(1))));
		for(const auto &[driver, medal] : e.medals)
			if(driver != 1) f.writel(CString().format("medal\t%u\t%d", 60, driver, int(medal)));
	}
	f.writel("END");
	f.close();
	return true;
}
