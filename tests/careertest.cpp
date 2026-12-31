/*
The rules of the career: money, damage, tuning, leagues, and the file.

usage: careertest --conf=FILE
*/
#include <cmath>
#include <cstdio>

#include "career.h"
#include "championship.h"
#include "datafile.h"
#include "opponents.h"
#include "usmisc.h"

static int failures = 0;

static void check(bool ok, const char *what)
{
	fprintf(stderr, "%s %s\n", ok ? "ok  " : "FAIL", what);
	if(!ok) failures++;
}

int main(int argc, char *argv[])
{
	shared_main(argc, argv);

	bool found = true;
	for(const CCareer::SCarType &t : CCareer::getCarTypes())
		if(!dataFileExists(CString("cars/") + t.file + ".conf")) found = false;
	for(const SCharacter &c : getCharacters())
		for(const char *car : c.cars)
			if(CCareer::findCarType(car) == nullptr) found = false;
	check(found, "all cars exist");
	found = getCharacters().size() == 6;
	for(const SCharacter &c : getCharacters())
		for(const char *extension : {".jpg", "_retro.png"})
			if(!dataFileExists(CString("misc/opponents/") + c.picture + extension)) found = false;
	check(found, "all opponents have pictures");
	check(findCharacter("skid") == findCharacter("Skid") && findCharacter("Skid") != nullptr && findCharacter("Ski") == nullptr, "opponents are found by name");
	found = true;
	for(const CCareer::SLeague &l : CCareer::getLeagues())
		for(const CCareer::SEvent &e : l.events)
			if(!dataFileExists(CString("tracks/") + e.track + ".track")) found = false;
	check(found, "all tracks exist");

	CCareer c;
	check(!c.isActive(), "is not active at first");
	c.start();
	int money = c.getMoney();
	check(c.isActive() && c.getCars().empty() && !c.canDrive(0), "starts without a car");
	check(!c.buyCar("diablo") && c.getMoney() == money, "expensive cars can't be bought");
	check(c.buyCar("jeep") && c.getMoney() == money - 9000 && c.canDrive(0), "a cheap car can be bought");
	check(!c.buyCar("jeep"), "nobody needs the same car twice");
	check(c.isOpen(0) && !c.isOpen(1), "only the first league is open");

	money = c.getMoney();
	CCareer::SResult r = c.addResult(0, 0, 1, 1000, 0.3);
	check(r.prize == 4000 && r.stuntMoney == 200 && c.getMoney() == money + 4200, "a victory gives money");
	check(std::abs(c.getCars()[0].damage - 0.3) < 0.001, "the damage stays");
	check(c.addResult(0, 0, 1, 0, 0.3).prize == 2000, "the second time, it's half of it");
	check(c.addResult(0, 1, 0, 5000, 1.0).prize == 0 && c.getBestPlace(0, 1) == 0, "nothing without finishing");
	check(!c.canDrive(0), "a wreck can't start");
	int price = c.getRepairPrice(0);
	money = c.getMoney();
	check(price > 0 && c.repairCar(0) && c.getMoney() == money - price && c.canDrive(0), "repairs cost money");
	price = c.getTuningPrice(0, 0);
	check(c.tuneEngine(0) && c.getMoney() == money - c.getRepairPrice(0) - 1080 - price && c.getCars()[0].engine == 1, "tuning costs money");
	while(c.tuneTires(0)) {}
	c.addResult(0, 1, 3, 0, 0.0);
	check(!c.isOpen(1), "two good places are not enough");
	check(c.addResult(0, 2, 2, 0, 0.1).newLeague && c.isOpen(1), "three good places open the next league");
	check(!c.isOpen(2), "but not the one after it");

	check(c.save("career.txt"), "can be saved");
	CCareer d;
	d.load("career.txt");
	check(d.isActive() && d.getMoney() == c.getMoney() && d.getCars().size() == 1 &&
			d.getCars()[0].file == "jeep" && d.getCars()[0].engine == 1 && d.getCars()[0].tires == c.getCars()[0].tires &&
			std::abs(d.getCars()[0].damage - 0.1) < 0.002 && d.getBestPlace(0, 2) == 2 && d.isOpen(1),
		"is the same after loading");

	//Without any money
	while(d.getMoney() > 0)
	{
		d.addResult(0, 0, 0, 0, 1.0);
		d.repairCar(0);
	}
	d.addResult(0, 0, 0, 0, 1.0);
	d.repairCar(0);
	check(d.canDrive(0) && d.getMoney() == 0, "it's always possible to go on");
	unsigned int number = d.getCars().size();
	d.sellCar(0);
	check(d.getCars().size() == number - 1 && d.getMoney() > 0, "cars can be sold");

	//A championship can be continued, too
	CChampionship cup;
	std::vector<CChampionship::SDriver> drivers(2);
	drivers[0].name = "A B";
	drivers[0].car = "Car One";
	drivers[1].name = "C";
	drivers[1].car = "Car Two";
	cup.start(1, drivers);
	cup.addResults({2, 1});
	check(cup.save("championship.txt"), "a championship can be saved");
	CChampionship cup2;
	cup2.load("championship.txt");
	check(cup2.isActive() && cup2.getRace() == 1 && cup2.getTrackFile() == cup.getTrackFile() &&
			cup2.getDrivers().size() == 2 && cup2.getDrivers()[0].name == "A B" && cup2.getDrivers()[1].car == "Car Two" &&
			cup2.getDrivers()[1].points == 10 && cup2.getDrivers()[0].places == std::vector<unsigned int>({2}),
		"it is the same after loading");
	cup2.stop();
	cup2.save("championship.txt");
	cup.load("championship.txt");
	check(!cup.isActive(), "a finished one is not continued");

	return failures == 0 ? 0 : 1;
}
