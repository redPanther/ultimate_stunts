/***************************************************************************
                          racesetup.h  -  Menu for the choices of a quick race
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


#ifndef RACESETUP_H
#define RACESETUP_H

#include "settingsmenu.h"
#include "trackpreview.h"

class CRaceSetup : public CSettingsMenu
{
public:
	//The choices that are not in the configuration file
	CString m_TrackFile;
	unsigned int m_Car;
	bool m_AutomaticGearbox;

	std::vector<CString> m_CarNames;

	void open();
	void update();      //creates all texts and values
	void applyChange(); //writes to the variables above or to theMainConfig

protected:
	CTrackPreview m_Preview;

	void drawSideBar(float x, float y, float w, float h) override;
	SSetting &add(SSetting::eType type, const char *section, const char *field,
		const CString &value, const CString &label, const CString &hint="");
};

#endif
