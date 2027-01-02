/***************************************************************************
                          messageline.h  -  One line for everything that is good to know, but not urgent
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

#ifndef MESSAGELINE_H
#define MESSAGELINE_H

#include <deque>
#include <vector>

#include "cstring.h"
#include "songinfo.h"
#include "uidraw.h"
#include "widecockpit.h"

class CCar;

/*
Messages, split times and the title of a new song share one line below the clock or the mirror. Only one of them
is visible: messages come first, and the song waits until there is nothing else. What a driver has to see at once,
such as "Wrong way!", is still drawn in the middle of the screen by CDashboard.
*/
class CMessageLine
{
public:
	//song: what this line should show when it has time for it; seconds is how long that still takes
	struct SSong
	{
		SSongInfo info;
		float seconds = 0.0;
	};
	void update(const CCar &car, float dt, SSong *song);

	//middle and top: of the line, in pixels. belowTop: a lower place, if it is wider than maxWidth there
	void draw(float middle, float top, float belowTop, float maxWidth, float unit) const;

	//The same in the board of a car. When there is nothing to tell, it shows the song or the name of the car
	void drawDisplay(const CWideCockpit::SDisplay &display, const CString &carName) const;

	enum eKind
	{
		eNothing,
		eMessage,
		eSplit,
		eSong
	};
	eKind getKind() const { return m_Kind; }
	CString getText() const; //all parts together

private:
	struct SPart
	{
		CString text;
		SUIColor color;
	};
	eKind m_Kind = eNothing;
	std::vector<SPart> m_Parts;
	float m_Age = 0.0, m_Left = 0.0; //s; since it is visible, and until it ends

	struct SMessage
	{
		CString text;
		float seconds;
	};
	std::deque<SMessage> m_Messages; //the first one is visible
	SSongInfo m_LastSong; //no title: there was none
	int m_Car = -1;
	float m_Time = 0.0, m_Newest = -1000.0; //of the game now, and of the newest message that is known
};

#endif
