/***************************************************************************
                          opponents.cpp  -  The characters of the computer players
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

#include <cctype>

#include "translate.h"
#include "opponents.h"


const std::vector<SCharacter> &getCharacters()
{
	static const std::vector<SCharacter> characters = {
		{"Bernie", "bernie", N_("still practises, and takes many corners too fast"), {"dunefox", "subaruimpreza", "ferrari512bb"},
			N_("Brakes are for cowards!"), N_("I had it under control. Almost."), -0.16, 0.2, 0.0, 0.6, false, 0.9, 0.0},
		{"Otto", "otto", N_("is fast on flat roads, but afraid of heights"), {"porsche911", "ferrarispider", "db4gt"},
			N_("And now you stay behind me."), N_("Well driven!"), 0.01, 0.3, 1.0, 0.0, false, 1.0, -0.20},
		{"Joe", "joe", N_("is good in corners, but careful on straight roads"), {"db4gt", "blitzgt", "maseratibora"},
			N_("Too slow!"), N_("Well driven!"), 0.04, 0.1, 0.0, 0.0, false, 0.75, 0.0},
		{"Cherry", "cherry", N_("loves full speed and barrel rolls, but no corners"), {"countach", "ferrarif40", "porsche911"},
			N_("Watch this!"), N_("See you on the next straight!"), -0.10, 0.5, 0.2, 0.0, true, 1.0, 0.0},
		{"Helen", "helen", N_("pushes everybody out of the way"), {"diablo", "monster", "maseratibora"},
			N_("Out of my way!"), N_("Just you wait!"), 0.0, 1.0, 0.3, 0.2, false, 1.0, 0.0},
		{"Skid", "skid", N_("is the best of all, and knows it"), {"ferrarif40", "ferrarispider", "porsche911"},
			N_("Excuse me, may I?"), N_("How did you do that?"), 0.08, 0.4, 0.5, 0.0, false, 1.0, 0.0}};
	return characters;
}

const SCharacter *findCharacter(const CString &name)
{
	auto isSame = [](const CString &a, const CString &b)
	{
		bool same = a.length() == b.length();
		for(unsigned int i = 0; same && i < a.length(); i++)
			same = tolower((unsigned char)a[i]) == tolower((unsigned char)b[i]);
		return same;
	};
	for(const SCharacter &c : getCharacters())
		if(isSame(name, c.name)) return &c;
	return nullptr;
}
