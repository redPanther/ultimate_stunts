/***************************************************************************
                          mainpage.h  -  The main page of the trackedit interface
                             -------------------
    begin                : do dec 12 2006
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

#ifndef MAINPAGE_H
#define MAINPAGE_H

#include "guipage.h"

#include "temanager.h"

#include "terenderer.h"
#include "tecamera.h"
#include "edittrack.h"

#include "renderwidget.h"
#include "label.h"
#include "iconbar.h"
#include "compass.h"
#include "replaceactionwidget.h"

#include "iconlist.h"

/**
  *@author CJP
  */

class CMainPage : public CGUIPage
{
public:
	CMainPage();
	~CMainPage() override;

	int onKeyPress(int key) override;
	int onMouseClick(int x, int y, unsigned int buttons) override;
	int onMouseMove(int x, int y, unsigned int buttons) override;
	int onMouseWheel(int dy) override;
	int onGamepadButton(unsigned int code) override;
	int onRedraw() override;
	int onIdle() override;

	void enableTestDrive(); //adds an icon for it

	void beginTrack(); //after another one has been loaded
	void updateDocInfo(); //e.g. filename

	//in case it is disabled by someone else,
	//or if there is a new action widget:
	void enableActionWidgetAction();

	CIconList::eIconID getSelection();

protected:
	CRenderWidget *m_RenderWidget;
	CLabel *m_HintLabel, *m_FilanemeLabel;
	CIconBar *m_IconBar;
	CCompass *m_Compass;
	CReplaceActionWidget *m_ActionWidget;

	CTERenderer *m_Renderer;
	CTECamera *m_Camera;

	unsigned int m_NormalNumWidgets;
	CEditTrack *m_TrackCache;

	bool m_Follow = true; //the cursor is always in the middle; false after the view was moved with the mouse
	bool m_TopViewUsed = false; //for this track

	int m_PrevMouseX, m_PrevMouseY;
	int m_MouseX, m_MouseY;
	int m_DragDistance; //since the last click, in pixels
	int m_LockX = -1, m_LockY = -1; //where the mouse was at the last click
	unsigned int m_IdleTime;

	void updateHint();
	bool isOnTrack(int x, int y) const;
	bool followMouse(); //moves the cursor to the tile under the mouse; true if it was somewhere else
	void moveCursor(int dx, int dy, int dz, bool byMouse = false);
	void updateTarget(bool showCursor); //of the camera
	void pan(float dx, float dy); //in pixels
	void showWholeTrack();
	void toggleTopView();
	float getAspect() const;
	int moveCamera(); //with the gamepad
	int startTestDrive();
};

#endif
