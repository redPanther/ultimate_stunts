/***************************************************************************
                          carradio.h  -  Shows the title of a new song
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



#ifndef CARRADIO_H
#define CARRADIO_H

#include <vector>

#include "songinfo.h"

/*
The front of a car radio, like in the nineties. It comes in from the left side when another song starts,
and leaves when the title could be read.
*/
class CCarRadio
{
public:
	void show(const SSongInfo &song, unsigned int number); //number: of the song, in the playlist
	void hide() { m_Visible = false; }
	void draw(float height); //of the window

private:
	bool m_Visible = false;
	CString m_Text;
	std::vector<uint8_t> m_Dots; //empty if the display doesn't have all letters
	unsigned int m_Number = 0, m_StartTime = 0; //ms

	float getScrollTime() const; //s
};

#endif
