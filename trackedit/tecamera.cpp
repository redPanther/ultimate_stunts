/***************************************************************************
                          tecamera.cpp  -  The camera of the track editor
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

#include "tecamera.h"
#include "usmacros.h"

#include <algorithm>
#include <cmath>
#include "pi.h"

CTECamera::CTECamera()
{
	m_XAngle = -3.5;
	m_YAngle = 0.6;
	m_Distance = 7.0 * TILESIZE;
	m_TopDistance = 30.0 * TILESIZE;
	m_TargetPos = CVector(m_Distance, 0, m_Distance);

	updatePosition();
}

CTECamera::~CTECamera()
{
}

void CTECamera::setTargetPos(CVector p)
{
	m_TargetPos = p;
	updatePosition();
}

void CTECamera::turnRight(float angle)
{
	//A map is only turned by quarters
	if(m_Top) m_TopAngle -= angle > 0.0 ? 0.5 * M_PI : -0.5 * M_PI;
	else m_XAngle -= angle;
	updatePosition();
}

void CTECamera::turnUp(float angle)
{
	if(m_Top) return;
	m_YAngle += angle;

	if(m_YAngle < 0.0) m_YAngle = 0.0;
	if(m_YAngle > 0.5 * M_PI) m_YAngle = 0.5 * M_PI;

	updatePosition();
}

void CTECamera::zoomOut(float factor)
{
	float &distance = m_Top ? m_TopDistance : m_Distance;
	const float nearest = (m_Top ? 5.0 : 0.7) * TILESIZE, farthest = (m_Top ? 400.0 : 60.0) * TILESIZE;
	distance *= factor;
	if(distance < nearest) distance = nearest;
	if(distance > farthest) distance = farthest;

	updatePosition();
}

void CTECamera::pan(float right, float up)
{
	CMatrix hormat;
	hormat.setRotation(CVector(0.0, getXAngle(), 0.0));
	CVector movement(-right, 0.0, up);
	movement *= hormat;

	//The land looks shorter when it is seen from the side
	const CVector forward = hormat * CVector(0, 0, -1);
	const float steep = m_Top ? 1.0 : std::max(0.3f, float(sin(m_YAngle)));
	movement += (1.0 / steep - 1.0) * movement.dotProduct(forward) * forward;

	setTargetPos(m_TargetPos + getViewHeight() * movement);
}

void CTECamera::setTopView(bool top)
{
	m_Top = top;
	updatePosition();
}

void CTECamera::showArea(const CVector &center, float width, float height, float aspect)
{
	m_TopAngle = 0.0;
	m_TopDistance = std::max(height, width / aspect) / 0.4;
	zoomOut(1.0); //checks the limits
	setTargetPos(center);
}

//See CRenderer::update and CTERenderer::update for the size of the view
bool CTECamera::getPointAt(float x, float y, float aspect, float level, CVector &point) const
{
	CVector start = m_Position, direction(0, -1, 0);
	if(m_Top) start += m_Orientation * CVector(0.5 * getViewHeight() * x * aspect, 0.5 * getViewHeight() * y, 0.0);
	else direction = m_Orientation * CVector(0.2 * x * aspect, 0.2 * y, -1.0);

	if(fabs(direction.y) < 0.001) return false;
	const float t = (level - start.y) / direction.y;
	if(t <= 0.0 && !m_Top) return false;
	point = start + t * direction;
	return true;
}

bool CTECamera::isVisible(const CVector &point, float aspect, float part) const
{
	const CVector relative = point - m_Position;
	const float x = relative.dotProduct(m_Orientation * CVector(1, 0, 0));
	const float y = relative.dotProduct(m_Orientation * CVector(0, 1, 0));
	const float depth = m_Top ? m_TopDistance : -relative.dotProduct(m_Orientation * CVector(0, 0, 1));
	const float limit = 0.2 * part * depth;
	return depth > 0.0 && fabs(x) < limit * aspect && fabs(y) < limit;
}

void CTECamera::updatePosition()
{
	//Orientation
	CMatrix vertmat, hormat;
	vertmat.setRotation(CVector(m_Top ? 0.5 * M_PI : m_YAngle, 0.0, 0.0));
	hormat.setRotation(CVector(0.0, getXAngle(), 0.0));
	m_Orientation = vertmat * hormat;

	//Distance
	m_Position = CVector(0.0, 0.0, getDistance());
	m_Position *= m_Orientation;
	m_Position += m_TargetPos;
}
