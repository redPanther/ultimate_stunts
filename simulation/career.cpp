/***************************************************************************
                          career.cpp  -  Money, cars and leagues of a player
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

#include <cstdio>

#include "career.h"
#include "datafile.h"

#define N_(String) String

#define START_MONEY 10000
#define PLACES_NEEDED 3 //among the first three, to open the next league
#define WRECK_DAMAGE 0.6 //a car with more damage can't start

const std::vector<CCareer::SCarType> &CCareer::getCarTypes()
{
	static const std::vector<SCarType> types = {
		{"tford",          2500, 0}, {"chrysler_tc_46",  6000, 0}, {"alfa6c_2500",    7500, 0},
		{"allardk",        8000, 0}, {"jeep",            9000, 0}, {"frazernash",    14000, 0},
		{"dunefox",       22000, 1}, {"subaruimpreza", 26000, 1}, {"porsche911",     30000, 1}, {"porsche928",    34000, 1},
		{"maserati5000gt",38000, 1}, {"maseratibora",   40000, 1},
		{"db4gt",         55000, 2}, {"ferrari512bb",   62000, 2}, {"ferrarispider", 70000, 2},
		{"monster",       78000, 2}, {"countach",      85000, 2},
		{"ferrarif40",   130000, 3}, {"diablo",        160000, 3}, {"blitzgt",       190000, 3}, {"f1",           400000, 3}
	};
	return types;
}

const CCareer::SCarType *CCareer::findCarType(const CString &file)
{
	for(const SCarType &t : getCarTypes())
		if(file == t.file) return &t;
	return nullptr;
}

const std::vector<CCareer::SLeague> &CCareer::getLeagues()
{
	static const std::vector<SLeague> leagues = {
		{N_("Amateur league"), {4000, 2500, 1500}, 0.62, {
			{"pinewood", "track", "clear", false}, {"downhill", "morning", "clear", false},
			{"nightcity", "track", "clear", false}, {"corners", "track", "cloudy", false},
			{"pinewood", "track", "clear", true}}},
		{N_("Sports league"), {11000, 7000, 4500}, 0.76, {
			{"serge", "track", "clear", false}, {"palmbeach", "track", "clear", false},
			{"clifftest", "track", "fog", false}, {"icerun", "track", "clear", false},
			{"stuntpark", "track", "clear", true}, {"hill", "evening", "clear", false}}},
		{N_("Professional league"), {28000, 18000, 11000}, 0.88, {
			{"dustbowl", "track", "clear", false}, {"stuntpark", "evening", "clear", false},
			{"oleg_sup", "track", "rain", false}, {"default", "night", "clear", false},
			{"dustbowl", "track", "clear", true}, {"sunset", "track", "clear", false}}},
		{N_("Masters league"), {70000, 45000, 28000}, 0.98, {
			{"showdown", "track", "clear", false}, {"mountain", "track", "clear", false},
			{"icerun", "night", "clear", false}, {"andr2", "track", "clear", true},
			{"sunset", "track", "rain", false}, {"andr4", "track", "clear", false}}}
	};
	return leagues;
}

void CCareer::reset()
{
	m_Active = false;
	m_Money = START_MONEY;
	m_Cars.clear();
	m_CurrentCar = 0;
	m_Places.clear();
	for(const SLeague &l : getLeagues()) m_Places.push_back(std::vector<int>(l.events.size(), 0));
}

void CCareer::start()
{
	reset();
	m_Active = true;
}

/*
----------------------------------------
   FILE
----------------------------------------
*/

#define HEADER "Ultimate Stunts career 1"

void CCareer::load(const CString &filename)
{
	reset();
	if(!dataFileExists(filename, true)) return;

	CDataFile f(filename);
	if(f.readl() != HEADER) return;
	while(true)
	{
		CString line = f.readl();
		if(line == "END" || line == "" || line == "\n") break;

		int a = 0, b = 0, c = 0;
		float d = 0.0;
		char name[100];
		if(sscanf(line.c_str(), "money %d", &a) == 1)
			{m_Money = a > 0 ? a : 0;}
		else if(sscanf(line.c_str(), "current %d", &a) == 1)
			{m_CurrentCar = a > 0 ? a : 0;}
		else if(sscanf(line.c_str(), "car %99s %f %d %d", name, &d, &a, &b) == 4)
		{
			SCar car;
			car.file = name;
			if(findCarType(car.file) == nullptr) continue;
			car.damage = d < 0.0 ? 0.0 : d > 1.0 ? 1.0 : d;
			car.engine = a < 0 ? 0 : a > maxLevel ? maxLevel : a;
			car.tires  = b < 0 ? 0 : b > maxLevel ? maxLevel : b;
			m_Cars.push_back(car);
		}
		else if(sscanf(line.c_str(), "place %d %d %d", &a, &b, &c) == 3)
		{
			if(a >= 0 && a < int(m_Places.size()) && b >= 0 && b < int(m_Places[a].size()) && c > 0)
				m_Places[a][b] = c;
		}
	}
	if(m_CurrentCar >= m_Cars.size()) m_CurrentCar = 0;
	m_Active = true;
}

bool CCareer::save(const CString &filename) const
{
	CDataFile f;
	if(!f.open(filename, true)) return false;
	f.writel(HEADER);
	f.writel(CString().format("money %d", 40, m_Money));
	f.writel(CString().format("current %d", 40, m_CurrentCar));
	for(const SCar &c : m_Cars)
		f.writel(CString().format("car %s %.3f %d %d", 200, c.file.c_str(), c.damage, c.engine, c.tires));
	for(unsigned int l=0; l < m_Places.size(); l++)
		for(unsigned int e=0; e < m_Places[l].size(); e++)
			if(m_Places[l][e] > 0) f.writel(CString().format("place %d %d %d", 60, l, e, m_Places[l][e]));
	f.writel("END");
	f.close();
	return true;
}

/*
----------------------------------------
   CARS
----------------------------------------
*/

bool CCareer::pay(int amount)
{
	if(amount > m_Money) return false;
	m_Money -= amount;
	return true;
}

void CCareer::selectCar(unsigned int car)
{
	if(car < m_Cars.size()) m_CurrentCar = car;
}

bool CCareer::ownsCar(const CString &file) const
{
	for(const SCar &c : m_Cars) if(c.file == file) return true;
	return false;
}

bool CCareer::buyCar(const CString &file)
{
	const SCarType *type = findCarType(file);
	if(type == nullptr || ownsCar(file) || !pay(type->price)) return false;

	SCar car;
	car.file = file;
	m_Cars.push_back(car);
	m_CurrentCar = m_Cars.size() - 1;
	return true;
}

int CCareer::getSellPrice(unsigned int car) const
{
	const SCar &c = m_Cars[car];
	float value = findCarType(c.file)->price * (0.7 + 0.05*c.engine + 0.05*c.tires);
	return 100 * int(0.01 * (value - 1.2 * getRepairPrice(car)));
}

void CCareer::sellCar(unsigned int car)
{
	if(car >= m_Cars.size()) return;
	m_Money += getSellPrice(car);
	m_Cars.erase(m_Cars.begin() + car);
	if(m_CurrentCar >= car && m_CurrentCar > 0) m_CurrentCar--;
}

int CCareer::getRepairPrice(unsigned int car) const
{
	const SCar &c = m_Cars[car];
	return 10 * int(0.1 * 0.12 * findCarType(c.file)->price * c.damage + 0.99);
}

bool CCareer::repairCar(unsigned int car)
{
	if(car >= m_Cars.size() || m_Cars[car].damage <= 0.0) return false;

	int price = getRepairPrice(car);
	if(price <= m_Money)
	{
		m_Money -= price;
		m_Cars[car].damage = 0.0;
		return true;
	}

	//Friends help, so that a player without money can always go on
	float paid = float(m_Money) / price, left = m_Cars[car].damage * (1.0 - paid);
	m_Money = 0;
	if(left > 0.5 * WRECK_DAMAGE) left = 0.5 * WRECK_DAMAGE;
	bool better = left < m_Cars[car].damage - 0.001;
	m_Cars[car].damage = left;
	return better;
}

int CCareer::getTuningPrice(unsigned int car, int level) const
{
	return 100 * int(0.01 * 0.10 * (level + 1) * findCarType(m_Cars[car].file)->price);
}

bool CCareer::tuneEngine(unsigned int car)
{
	SCar &c = m_Cars[car];
	if(c.engine >= maxLevel || !pay(getTuningPrice(car, c.engine))) return false;
	c.engine++;
	return true;
}

bool CCareer::tuneTires(unsigned int car)
{
	SCar &c = m_Cars[car];
	if(c.tires >= maxLevel || !pay(getTuningPrice(car, c.tires))) return false;
	c.tires++;
	return true;
}

/*
----------------------------------------
   RACES
----------------------------------------
*/

int CCareer::getBestPlace(unsigned int league, unsigned int event) const
{
	return m_Places[league][event];
}

bool CCareer::isOpen(unsigned int league) const
{
	if(league == 0) return true;
	int good = 0;
	for(int place : m_Places[league-1]) if(place >= 1 && place <= 3) good++;
	return good >= PLACES_NEEDED && isOpen(league-1);
}

bool CCareer::canDrive(unsigned int league) const
{
	if(m_CurrentCar >= m_Cars.size()) return false;
	const SCar &car = m_Cars[m_CurrentCar];
	return car.damage <= WRECK_DAMAGE && findCarType(car.file)->league <= int(league);
}

bool CCareer::isChampion() const
{
	for(int place : m_Places.back()) if(place != 1) return false;
	return true;
}

CCareer::SResult CCareer::addResult(unsigned int league, unsigned int event, unsigned int place,
	int stuntPoints, float damage)
{
	SResult ret = {0, 0, false};
	if(m_CurrentCar >= m_Cars.size()) return ret;

	m_Cars[m_CurrentCar].damage = damage < 0.0 ? 0.0 : damage > 1.0 ? 1.0 : damage;

	bool nextWasOpen = league+1 >= m_Places.size() || isOpen(league+1);
	const SLeague &l = getLeagues()[league];
	int &best = m_Places[league][event];
	if(place >= 1 && place <= 3)
	{
		ret.prize = l.prizes[place-1];
		if(best >= 1 && int(place) >= best) ret.prize /= 2; //the public wants to see something new
	}
	else if(place > 3)
		ret.prize = l.prizes[2] / 5;

	//The public likes stunts
	if(place > 0)
	{
		ret.stuntMoney = 10 * (stuntPoints / 50);
		if(ret.stuntMoney > l.prizes[0] / 3) ret.stuntMoney = 10 * (l.prizes[0] / 30);
	}

	if(place > 0 && (best == 0 || int(place) < best)) best = place;
	m_Money += ret.prize + ret.stuntMoney;
	ret.newLeague = !nextWasOpen && isOpen(league+1);
	return ret;
}
