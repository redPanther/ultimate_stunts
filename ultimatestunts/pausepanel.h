/***************************************************************************
                          pausepanel.h  -  The buttons for looking at a race during a pause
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

#ifndef PAUSEPANEL_H
#define PAUSEPANEL_H

#include "cstring.h"

class CCar;
class CWinSystem;

class CPausePanel
{
public:
	enum eAction
	{
		eNothing,
		eContinue,
		eCamera,
		eStop, //leave the race
		eDrive //on from the moment that is shown, only in a replay
	};

	//replay: it is only being watched
	void open(float time, float end, bool replay);

	eAction update(CWinSystem &winsys, float dt);

	//The moment that is shown. After the user has moved it, it isn't the end of the race anymore
	float getTime() const { return m_Time; }
	bool wasMoved() const { return m_Moved; }
	bool isAtEnd() const { return m_Time >= m_End - 0.05; }

	void draw(const CCar *car) const;

	static float getHeight(); //fraction of the window that is covered

private:
	enum eButton
	{
		eToStart,
		eRewind,
		ePlay,
		eForward,
		eToEnd,
		eChangeCamera,
		eGoOn,
		eLeave,
		eDriveOn, //only in a replay
		eNumButtons,
		eTimeLine = eNumButtons
	};

	float m_Time = 0.0, m_End = 0.0, m_Speed = 0.0;
	bool m_Moved = false, m_Replay = false, m_Dragging = false, m_WasDown = false;
	int getNumButtons() const { return m_Replay ? eNumButtons : eDriveOn; }
	int m_Selected = eGoOn, m_MouseX = 0, m_MouseY = 0;

	struct SArea
	{
		float x, y, w, h;
		bool contains(float px, float py) const { return px >= x && px < x + w && py >= y && py < y + h; }
	};
	SArea getPanel() const;
	SArea getArea(int button) const; //also of eTimeLine

	eAction press(int button);
	void setTime(float time);
};

#endif
