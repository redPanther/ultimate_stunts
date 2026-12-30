/***************************************************************************
                          medalview.h  -  Medals in the menus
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

#ifndef MEDALVIEW_H
#define MEDALVIEW_H

#include "gamecore.h"
#include "medals.h"
#include "uidraw.h"
#include "widget.h"

CString getMedalName(EMedal medal); //in the language of the user
CString getMedalTime(const SMedalTimes &times, EMedal medal);
SUIColor getMedalColor(EMedal medal, float alpha = 1.0);
void drawMedal(float x, float y, float size, EMedal medal, float alpha = 1.0);

//All three with their times, in one line around x,y. The ones that have not been won are dark.
void drawMedalTimes(float x, float y, float w, float size, const SMedalTimes &times, EMedal won);

//After a race: the medal, and what the next one needs
class CMedalPanel : public CWidget
{
public:
	SMedalTimes m_Times;
	EMedal m_Medal = eNoMedal, m_Best = eNoMedal; //of this race, and of all races with this car
	float m_Time = -1.0; //of this race, negative: not finished
	CString m_Car; //the medals are only for this one

	int onRedraw() override;
};

//After a race: how fast it was, as in the original Stunts
class CRaceSummary : public CWidget
{
public:
	CGameCore::SResult m_Result;
	bool m_Visible = false;

	int onRedraw() override;
};

#endif
