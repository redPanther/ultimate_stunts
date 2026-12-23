/***************************************************************************
                          scenecamera.h  -  Views of cars and tracks for the demo and the menus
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

#ifndef SCENECAMERA_H
#define SCENECAMERA_H

#include "drivingline.h"
#include "gamecamera.h"

class CCar;

class CSceneCamera : public CGameCamera
{
public:
	CSceneCamera() { setCameraMode(UserDefined); }

	void lookAt(const CVector &from, const CVector &to);

	//Standing behind a car, like in the main menu
	void viewFromBehind(const CCar &car, float time);

	//Circling over the whole track. shiftX, shiftY: position of its middle on the screen (0.0 = the middle, 1.0 = the edge)
	void viewTrack(float time, float ratio, float shiftX, float shiftY);
};

/*
Films a race like on television: every few seconds from another place.
*/
class CDemoCamera : public CSceneCamera
{
public:
	void start(); //the track and the cars have to be loaded
	void update() override;

private:
	enum eShot
	{
		eGrid, //flying towards the cars at the start
		eRoadside,
		eHelicopter,
		eFront,
		eChase,
		eNumShots
	};
	eShot m_Shot = eGrid;
	float m_ShotTime = 0.0, m_ShotLength = 0.0, m_Sign = 1.0, m_SlowTime = 0.0;
	CVector m_Place; //of a camera that stands still
	CDrivingLine m_Line;

	const CCar &getCar() const;
	void nextShot();
	bool findRoadside();
	static bool canSee(const CVector &from, const CVector &to);
};

#endif
