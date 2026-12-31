/***************************************************************************
                          driverprofile.h  -  Page with everything about a driver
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

#ifndef DRIVERPROFILE_H
#define DRIVERPROFILE_H

#include <vector>

#include "cstring.h"
#include "vector.h"
#include "widget.h"

class CDriverProfile : public CWidget
{
public:
	CString m_Name, m_Info; //info: the car and so on
	CVector m_Color;

	struct SLine
	{
		CString label, value;
	};
	std::vector<SLine> m_Lines; //career and so on
	unsigned int m_Races = 0, m_Wins = 0, m_Gold = 0, m_Silver = 0, m_Bronze = 0;
	CString m_Distance;

	struct SOpponent
	{
		CString name, picture;
		unsigned int won = 0, lost = 0;
	};
	std::vector<SOpponent> m_Opponents;

	std::vector<CString> m_Buttons;
	int m_Button = 0; //after the end of the page: what the user wants

	int onKeyPress(int key) override;
	int onMouseMove(int x, int y, unsigned int buttons) override;
	int onMouseClick(int x, int y, unsigned int buttons) override;
	int onRedraw() override;

private:
	int findButton(int x, int y) const; //-1 = none
	float getButtonWidth() const;
};

#endif
