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

#include "opponents.h"

#define N_(String) String

const std::vector<SCharacter> &getCharacters()
{
	static const std::vector<SCharacter> characters = {
		{"Nina", N_("drives cleanly and never makes mistakes"), {"porsche911", "db4gt", "porsche928"},
			N_("Excuse me, may I?"), N_("Well driven!"), 0.01, 0.1, 0.0, 0.0, false},
		{"Marek", N_("pushes everybody out of the way"), {"diablo", "ferrari512bb", "maseratibora"},
			N_("Out of my way!"), N_("Just you wait!"), 0.0, 1.0, 0.3, 0.2, false},
		{"Lucia", N_("doesn't let anybody pass"), {"ferrarif40", "ferrarispider", "ferrari512bb"},
			N_("And now you stay behind me."), N_("How did you do that?"), -0.01, 0.4, 1.0, 0.1, false},
		{"Jonas", N_("always takes too many risks"), {"subaruimpreza", "countach", "porsche928"},
			N_("Brakes are for cowards!"), N_("I had it under control. Almost."), 0.02, 0.5, 0.0, 1.0, false},
		{"Aiko", N_("can't jump without a barrel roll"), {"countach", "ferrarispider", "porsche911"},
			N_("Watch this!"), N_("But my jumps are nicer."), 0.0, 0.3, 0.2, 0.3, true}
	};
	return characters;
}

const SCharacter *findCharacter(const CString &name)
{
	for(const SCharacter &c : getCharacters())
		if(name == c.name) return &c;
	return nullptr;
}
