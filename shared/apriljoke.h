/***************************************************************************
                          apriljoke.h  -  Gas and brake change places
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



#ifndef APRILJOKE_H
#define APRILJOKE_H

/*
On April 1, a strange border appears around the picture from time to time. As long as it is
there, gas and brake have changed places. It comes a moment earlier, as a warning.
All times are in s, on the clock of the race.
*/
class CAprilJoke
{
public:
	static constexpr float WARNING = 1.2, LENGTH = 6.0, FADE = 0.4;

	void start(bool enabled); //before every race
	void update(float time);

	bool isSwapped() const { return m_Swapped; }
	float getBorder() const { return m_Border; } //0.0 = not visible, 1.0 = completely
	bool hasEnded(); //only once after every time

private:
	bool m_Enabled = false, m_Swapped = false, m_Ended = false;
	float m_Border = 0.0, m_Next = 0.0; //m_Next: when the border appears
};

extern CAprilJoke theAprilJoke;

#endif
