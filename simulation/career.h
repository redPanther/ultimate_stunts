/***************************************************************************
                          career.h  -  Money, cars and leagues of a player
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

#ifndef CAREER_H
#define CAREER_H

#include <vector>

#include "cstring.h"

/*
The player starts with some money, buys cars, and earns more in the races of four
leagues. Damage stays until it is repaired. Everything is saved automatically.
*/
class CCareer
{
public:
	struct SCarType
	{
		const char *file; //without directory and extension
		int price, league; //the league for which it is made; it can drive in that one and higher ones
	};
	static const std::vector<SCarType> &getCarTypes();
	static const SCarType *findCarType(const CString &file);

	struct SEvent
	{
		const char *track;
		const char *time, *weather; //as in the settings
		bool stunts;
	};
	struct SLeague
	{
		const char *name; //to be translated
		int prizes[3]; //for the first three places
		float skill; //of the opponents
		std::vector<SEvent> events;
	};
	static const std::vector<SLeague> &getLeagues();

	struct SCar
	{
		CString file;
		float damage = 0.0;
		int engine = 0, tires = 0; //levels
	};
	static const int maxLevel = 3;
	static float getEngineFactor(int level) { return 1.0 + 0.07 * level; }
	static float getTireFactor(int level) { return 1.0 + 0.04 * level; }

	bool isActive() const { return m_Active; }
	void start();
	void load(const CString &filename);
	bool save(const CString &filename) const;

	int getMoney() const { return m_Money; }
	const std::vector<SCar> &getCars() const { return m_Cars; }
	unsigned int getCurrentCar() const { return m_CurrentCar; }
	void selectCar(unsigned int car);
	bool ownsCar(const CString &file) const;

	bool buyCar(const CString &file); //false if there is not enough money
	int getSellPrice(unsigned int car) const;
	void sellCar(unsigned int car);
	int getRepairPrice(unsigned int car) const;
	bool repairCar(unsigned int car); //repairs as much as the player can pay; false if nothing
	int getTuningPrice(unsigned int car, int level) const; //to get from this level to the next one
	bool tuneEngine(unsigned int car);
	bool tuneTires(unsigned int car);

	//The next league is open after a place among the first three in most events
	bool isOpen(unsigned int league) const;
	int getBestPlace(unsigned int league, unsigned int event) const; //0 = none
	bool canDrive(unsigned int league) const; //with the current car
	bool isChampion() const; //won everything in the last league

	struct SResult
	{
		int prize, stuntMoney;
		bool newLeague;
	};
	//place = 0: not finished
	SResult addResult(unsigned int league, unsigned int event, unsigned int place, int stuntPoints, float damage);

private:
	bool m_Active = false;
	int m_Money = 0;
	std::vector<SCar> m_Cars;
	unsigned int m_CurrentCar = 0;
	std::vector<std::vector<int>> m_Places; //the best ones

	void reset();
	bool pay(int amount);
};

#endif
