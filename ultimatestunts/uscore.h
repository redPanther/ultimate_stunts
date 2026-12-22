/***************************************************************************
                          uscore.h  -  Game core plus graphics, sound and input
                             -------------------
    begin                : vr okt 15 2004
    copyright            : (C) 2004 by CJP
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

#ifndef USCORE_H
#define USCORE_H

#include "gamecore.h"
#include "timer.h"

//Graphics stuff
#include "gamewinsystem.h"
#include "gamerenderer.h"
#include "gamecamera.h"
#include "highlights.h"
#include "console.h"

//Sound stuff
#include "sound.h"

/**
  *@author CJP
  */

class CUSCore : public CGameCore  {
public: 
	CUSCore(CGameWinSystem *winsys, CSound *soundsys);
	~CUSCore() override;

	virtual bool reloadConfiguration();

	bool addCamera(unsigned int objid);

	bool update() override; //true = continue false = leave

	bool readyAndLoad(LoadStatusCallback callBackFun = nullptr) override;

	CGraphicWorld *getGraphicWorld();

protected:
	CGameWinSystem *m_WinSys;
	CSound *m_SoundSystem;
	CGameRenderer *m_Renderer;
	CConsole *m_Console;

	CGameCamera *m_Cameras[4]; //max. 4 cameras should be enough
	unsigned int m_NumCameras;

	CHighlights m_Highlights;
	bool canShowHighlights() const;
	void updateHighlights();
	bool wasSkipped();
	float m_HighlightTime; //real time of the last update

	void loadTrackData() override;
	void loadMovObjData() override;
	void unloadData() override;
};

#endif
