/*
Checks how collisions damage a car at the different difficulty settings.
*/
#include <cmath>
#include <cstdio>
#include <cstdlib>

#include "carrulestatus.h"
#include "gamecore.h"
#include "lconfig.h"

static int failures = 0;

static void check(bool ok, const char *difficulty, const char *what)
{
	fprintf(stderr, "%s %-8s %s\n", ok ? "ok  " : "FAIL", difficulty, what);
	if(!ok) failures++;
}

//Number of separate collisions at the given speed that a car survives; at most 100
static int survived(float speed)
{
	CCarRuleStatus status;
	for(int i = 0; i < 100; i++)
		if(status.addImpact(speed, i)) return i;
	return 100;
}

static void setDifficulty(const char *name)
{
	delete theMainConfig;
	theMainConfig = new CLConfig;
	theMainConfig->setValue("simulation", "difficulty", name);
}

int main()
{
	theMainConfig = new CLConfig;
	CGameCore game; //creates theWorld

	setDifficulty("classic");
	check(survived(9.0) == 100, "classic", "survives slow collisions");
	check(survived(10.5) == 0, "classic", "is wrecked by a single collision");

	setDifficulty("off");
	check(survived(200.0) == 100, "off", "is indestructible");

	const char *names[] = {"easy", "normal", "hard"};
	int previous = 100;
	for(int i = 0; i < 3; i++)
	{
		setDifficulty(names[i]);
		int n = survived(20.0);
		check(survived(4.0) == 100, names[i], "survives slow collisions");
		check(n >= 1 && n < previous, names[i], "survives fewer collisions than the easier one");
		check(survived(80.0) == 0, names[i], "is wrecked by an extreme collision");
		previous = n;

		CCarRuleStatus status;
		status.addImpact(15.0, 1.0);
		float damage = status.m_Damage;
		status.addImpact(15.0, 1.0);
		status.addImpact(12.0, 1.1);
		check(damage > 0.0 && damage == status.m_Damage, names[i], "counts one collision only once");
		status.addImpact(15.0, 2.0);
		check(fabsf(status.m_Damage - 2.0f * damage) < 0.001f, names[i], "adds up damage");

		status.m_Damage = 0.0;
		check(status.getPowerFactor() == 1.0, names[i], "has full power without damage");
		status.m_Damage = 0.99;
		check(status.getPowerFactor() < 1.0 && status.getPowerFactor() > 0.3,
			names[i], "loses some power by damage");
	}

	//Older configuration files
	delete theMainConfig;
	theMainConfig = new CLConfig;
	theMainConfig->setValue("simulation", "cars_can_crash", "false");
	check(survived(200.0) == 100, "(old)", "cars_can_crash = false still works");

	//Changing a setting that is missing in the file must be saved, too
	const char *filename = "damagetest.conf";
	FILE *f = fopen(filename, "w");
	fprintf(f, "[simulation]\ncars_can_crash = true\n[sound]\nmusicvolume = 1\n");
	fclose(f);
	CLConfig conf(filename);
	conf.setValue("simulation", "difficulty", "hard");
	conf.setValue("sound", "musicvolume", "2");
	check(conf.saveFile(), "(file)", "is saved");
	CLConfig reloaded(filename);
	check(reloaded.getValue("simulation", "difficulty") == "hard", "(file)", "contains new settings");
	check(reloaded.getValue("sound", "musicvolume") == "2", "(file)", "contains changed settings");
	remove(filename);

	return failures == 0 ? 0 : 1;
}
