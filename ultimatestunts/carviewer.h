/***************************************************************************
                          carviewer.h  -  Viewing cars
                             -------------------
    begin                : ma okt 30 2006
    copyright            : (C) 2006 by CJP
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

#ifndef CARVIEWER_H
#define CARVIEWER_H

#include "objectviewer.h"
#include "sceneshader.h"

/**
  *@author CJP
  */

class CCarViewer : public CObjectViewer
{
public:
	CCarViewer(CDataManager *world);
	~CCarViewer() override;

	void update() override;

	void loadCar(const CString &carfile, CVector color);

	void reloadData() override; //re-connects texture IDs to cars
	bool reloadConfiguration() override;

	//Where the middle of the car is in the picture: 0.0 = the middle, 1.0 = the edge
	float m_ShiftX = 0.0, m_ShiftY = 0.0;

protected:
	CCamera m_Camera;
	CSceneShader *m_Shader = nullptr; //nullptr: simple lighting

	void drawStage() const; //everything around the turntable
	void drawTurntable() const;
};

#endif
