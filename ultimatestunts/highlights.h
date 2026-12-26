/***************************************************************************
                          highlights.h  -  Shows crashes and the best stunt in slow motion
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

#ifndef HIGHLIGHTS_H
#define HIGHLIGHTS_H

#include <deque>
#include <vector>

#include "car.h"
#include "gamecamera.h"
#include "raceframes.h"

/*
Remembers the last seconds of a race. A crash is shown again immediately, and the
best stunt after the finish. The game must be paused while this is playing.
*/
class CHighlights
{
public:
	CHighlights();

	//Before a new race
	void reset();

	//The race goes on at an earlier time
	void goBack(float time);

	//After every update of the simulation. Returns true if something should be played now.
	bool record(const CCar *driver);

	//Moves the cars and the camera
	void begin();
	bool play(float dt); //false = ready
	void end(); //puts everything back

	CGameCamera *getCamera() { return &m_Camera; }
	const CString &getTitle() const { return m_Title; }
	bool isPlaying() const { return m_Playing; }

private:
	typedef std::deque<SRaceFrame> tFrames;

	tFrames m_Frames, m_Best, m_Show;
	CString m_BestTitle, m_Title;
	int m_BestPoints;
	unsigned int m_NumStunts, m_Driver;
	bool m_CrashShown, m_BestShown, m_Playing;

	float m_Time, m_Speed;
	SRaceFrame m_Backup;
	CGameCamera m_Camera;
	CVector m_CameraFrom, m_CameraTo;

	static tFrames cut(const tFrames &frames, float from, float to);
	void placeCamera();
};

#endif
