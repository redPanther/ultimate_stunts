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
#include <vector>

#include "brokenglass.h"
#include "car.h"

#include "graphicworld.h"
#include "stuntscockpit.h"
#include "texture.h"
#include "uidraw.h"
#include "widecockpit.h"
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
	static float getUnit(unsigned int w, unsigned int h); //size of the texts etc.

	//Inside the car, one can also see only the gauges. Call this before everything else here, because several
	//cameras can look at the same car
	void setOnlyGauges(bool only) { m_OnlyGauges = only; }

	//Whether there is more than the gauges in a part of the window with this size
	bool hasFullView(unsigned int w, unsigned int h);

	//With eFull: whether the cockpit has an own place for messages. If not, they are below the clock
	bool getDisplay(unsigned int w, unsigned int h, CWideCockpit::SDisplay &display);

	//Only visible when it is broken, or when water runs into the car (0.0 - 1.0 = full). Before everything that is in
	//front of it, such as the mirrors
	void drawWindscreen(unsigned int w, unsigned int h, float waterFill = 0.0);
	void drawWater(unsigned int w, unsigned int h, float fill);

	//The mirrors that are visible with eFull. The dashboard is transparent there.
	struct SMirror
	{
		int x = 0, y = 0, w = 0, h = 0; //pixels of the viewport, from the lower left corner
		int side = 0; //see CStuntsCockpit
		struct SRow
		{
			float x0, x1, y0, y1;
		};
		std::vector<SRow> rows; //the shape of the glass, and a bit of what is behind its frame
		int frame = 0; //width of the frame that has to be drawn, 0: it is in the picture of the dashboard
	};
	std::vector<SMirror> getMirrors(unsigned int w, unsigned int h);

	//With eFull: how high something between x0 and x1 can be without covering a mirror in the window
	float getFreeTop(unsigned int w, unsigned int h, float x0, float x1);

protected:
	CTexture *m_BackgroundTexture, *m_SteerTexture;

	CTexture *m_CrashBackgroundTexture;
	CTexture *m_CrashTexture; //only for cars with an own picture

	CBrokenGlass m_BrokenGlass;
	bool m_HasWindscreen = false;
	unsigned int m_GlassSeed = 0; //0: not made yet
	float m_GlassAspect = 0.0;

	CTexture *m_VelGaugeTex, *m_RPMGaugeTex;

	SCarDashboardInfo m_Info;

	//The dashboard of a car of the original Stunts; loaded when it is seen for the first time
	std::unique_ptr<CStuntsCockpit> m_Cockpit;
	bool m_CockpitLoaded = false;
	GLuint m_CockpitTexture = 0;
	int m_CockpitScale = 0;
	bool hasCockpit(unsigned int w, unsigned int h);

	std::unique_ptr<CWideCockpit> m_WideCockpit;
	bool m_WideCockpitLoaded = false;
	bool hasWideCockpit(unsigned int w, unsigned int h);

	bool m_OnlyGauges = false;
	static float getVisiblePart(unsigned int w, unsigned int h); //of the width of the picture
	SMirror getFloatingMirror(unsigned int w, unsigned int h) const;
	void drawCockpit(unsigned int w, unsigned int h, const CCar *car);

	struct SGauge
	{
		CTexture *texture;
		float x, y, radius;
		float angle0, angle1; //degrees, clockwise from the top
		float value; //0.0 .. 1.0
	};
	static void drawGauge(const SGauge &g, unsigned int w, const CString &window, const CVector &windowPos, const SUIColor &color); //window: text in a small window

	static void drawShadowText(float x, float y, float size, const CString &text,
		const SUIColor &color, eUIAlign align);
	void drawRaceStatus(unsigned int w, unsigned int h, const CCar *car);
	void drawStunts(unsigned int w, unsigned int h, const CCar *car);
	void drawGhostDelta(unsigned int w, unsigned int h, float delta);
	void drawDamage(unsigned int w, unsigned int h, const CCarRuleStatus &status);
	float m_StatusX = 0.0, m_StatusTop = 0.0; //of the place etc.
	float m_ClockX = 0.0; //the middle of the time, and what belongs to it

	unsigned int m_MovObjID;

	CGraphicWorld *m_GraphicWorld;
};

#endif
