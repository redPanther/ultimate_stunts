/***************************************************************************
                          tecamera.h  -  The camera of the track editor
                             -------------------
    begin                : ma mei 23 2005
    copyright            : (C) 2005 by CJP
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

#ifndef TECAMERA_H
#define TECAMERA_H

#include "camera.h"

/**
  *@author CJP
  */

class CTECamera : public CCamera
{
public:
	CTECamera();
	~CTECamera() override;

	void turnRight(float angle);
	void turnUp(float angle);
	void zoomOut(float factor);

	//Moves the view over the land, by a distance in heights of the view; the land follows the mouse
	void pan(float right, float up);

	//From above and without perspective, like a map. Every kind of view has its own direction and distance
	void setTopView(bool top);
	bool isTopView() const { return m_Top; }
	void showArea(const CVector &center, float width, float height, float aspect); //only in the top view
	float getViewHeight() const { return 0.4 * getDistance(); } //at the target

	//x and y are between -1.0 and 1.0; "level" is the height of the point. Returns false if it can't be seen
	bool getPointAt(float x, float y, float aspect, float level, CVector &point) const;
	bool isVisible(const CVector &point, float aspect, float part) const; //in the middle part of the view

	void setTargetPos(CVector p);
	const CVector &getTargetPos() const { return m_TargetPos; }

protected:
	void updatePosition();

	CVector m_TargetPos;
	float m_XAngle, m_YAngle, m_Distance;
	bool m_Top = false;
	float m_TopAngle = 0.0, m_TopDistance; //north is up
	float getDistance() const { return m_Top ? m_TopDistance : m_Distance; }
	float getXAngle() const { return m_Top ? m_TopAngle : m_XAngle; }
};

#endif
