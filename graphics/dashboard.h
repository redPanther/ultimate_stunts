/***************************************************************************
                          dashboard.h  -  A dashboard for cars etc.
                             -------------------
    begin                : ma jan 30 2006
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

#ifndef DASHBOARD_H
#define DASHBOARD_H


/**
  *@author CJP
  */

#include <memory>

#include "car.h"

#include "graphicworld.h"
#include "stuntscockpit.h"
#include "texture.h"
#include "uidraw.h"
#include "vector.h"

class CDashboard
{
public:
	CDashboard(CGraphicWorld *manager, unsigned int movObjID);
	~CDashboard();

	enum eShowMode
	{
		eFull,
		eGauges,
		eTimer
	};
	void draw(unsigned int w, unsigned int h, eShowMode mode = eFull);

protected:
	CTexture *m_BackgroundTexture, *m_SteerTexture;

	CTexture *m_CrashBackgroundTexture;
	CTexture *m_CrashTexture;

	CTexture *m_VelGaugeTex, *m_RPMGaugeTex;

	SCarDashboardInfo m_Info;

	//The dashboard of a car of the original Stunts; loaded when it is seen for the first time
	std::unique_ptr<CStuntsCockpit> m_Cockpit;
	bool m_CockpitLoaded = false;
	GLuint m_CockpitTexture = 0;
	int m_CockpitScale = 0;
	bool hasCockpit(unsigned int w, unsigned int h);
	void drawCockpit(unsigned int w, unsigned int h, const CCar *car);

	struct SGauge
	{
		CTexture *texture;
		float x, y, radius;
		float angle0, angle1; //degrees, clockwise from the top
		float value; //0.0 .. 1.0
	};
	static void drawGauge(const SGauge &g, unsigned int w, const CString &window, const CVector &windowPos, const SUIColor &color); //window: text in a small window

	static float getUnit(unsigned int w, unsigned int h); //size of the texts etc.
	static void drawShadowText(float x, float y, float size, const CString &text,
		const SUIColor &color, eUIAlign align);
	void drawRaceStatus(unsigned int w, unsigned int h, const CCar *car);
	void drawStunts(unsigned int w, unsigned int h, const CCar *car);
	void drawGhostDelta(unsigned int w, unsigned int h, float delta);
	void drawDamage(unsigned int w, unsigned int h, const CCarRuleStatus &status);

	unsigned int m_MovObjID;

	CGraphicWorld *m_GraphicWorld;
};

#endif
