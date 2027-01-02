/***************************************************************************
                          gamecamera.h  -  The camera being used in the game
                             -------------------
    begin                : ma feb 3 2003
    copyright            : (C) 2003 by CJP
    email                : cornware-cjp@users.sourceforge.net
 ***************************************************************************/

/***************************************************************************
 *                                                                         *
 *   This program is free software; you can redistribute it and/or modify  *
 *   it under the terms of the GNU General Public License as published by  *
 *   the Free Software Foundation; either version 2 of the License, or     *
 *   (at your option) any later version.                                   *
 *                                                                         *
 ***************************************************************************/

#ifndef GAMECAMERA_H
#define GAMECAMERA_H

#include "camera.h"
#include "timer.h"

/**
  *@author CJP
  */

class CGameCamera : public CCamera
{
public:
	enum eCameraMode
	{
		In = 1,
		Tracking,
		UserDefined,
		Top,
		Television
	};

	CGameCamera();
	~CGameCamera() override;

	void setCameraMode(eCameraMode mode);
	//hasCockpit: there are two views inside the car, the cockpit and only the gauges
	void swithCameraMode(bool hasCockpit = false);
	eCameraMode getCameraMode() const
	{ return m_Mode; }

	//In the mode In. Not everywhere is a cockpit, so ask CDashboard too
	bool showsOnlyGauges() const { return m_OnlyGauges; }

	void setTrackedObject(int id);
	int getTrackedObject() const
	{ return m_Id; }

	void switchTrackedObject();

	//The next update immediately goes to the right place
	void jump() { m_Reached = m_Jump = true; }

	unsigned int m_PrimaryTarget; //e.g. for the dashboard

	const CVector &getVelocity() const { return m_Velocity; }

	//Half of the picture's height at a distance of 1. It gets wider at high speeds, so that they feel fast
	float getFieldOfView() const { return m_FieldOfView; }
	void setFieldOfView(float f) { m_FieldOfView = f; } //for UserDefined

	void update() override;

protected:
	CVector m_Velocity;
	CTimer m_Timer;

	eCameraMode m_Mode;
	bool m_OnlyGauges = false;
	int m_Id;

	bool m_Reached;
	bool m_Jump = false;
	bool m_First;
	float m_SwitchTime = 0.0;

	float m_FieldOfView;
	float m_SpeedEffect; //0.0 = off
};

#endif
