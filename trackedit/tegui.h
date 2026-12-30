/***************************************************************************
                          tegui.h  -  The Track Editor GUI
                             -------------------
    begin                : su jul 23 2006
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

#ifndef TEGUI_H
#define TEGUI_H

#include <vector>

#include "gui.h"

#include "guipage.h"
#include "mainpage.h"
#include "scenerypictures.h"

/**
  *@author CJP
  */

class CTEGUI : public CGUI
{
public:
	CTEGUI(CWinSystem *winsys);
	~CTEGUI() override;

	void start() override; //returns when an exit command is given

protected:
	void updateMenuTexts();

	//The menu starters:
	CString viewMainMenu();
	CString viewLoadMenu();
	CString viewSaveAsMenu();
	CString viewImportMenu();
	CString viewTilesMenu();
	CString viewTileMenu();
	CString viewLoadTileMenu();
	CString viewSceneryMenu();

	//Returns the current picture if it's cancelled
	CString showPictureSelect(const CString &title, ePictureUse use, const CTrack::SEnv &environment);

	//The menu pages
	CMainPage m_MainPage;
	CGUIPage m_LoadPage;
	CGUIPage m_TilesPage;
	CGUIPage m_TilePage;
	CGUIPage m_SceneryPage;

	//Only available if there is a game around the track editor
	virtual void testDrive() {}

	//Some misc. actions:
	void resizeTrack();
	void importTiles();
	void exportTrackPackage();

	//State data for the menus:
	int m_CurrentTile; //Negative = none selected

	//A cache for names of the tiles, loaded by constructor
	struct STileDescr
	{
		CString description;
		CString conffile;
		CString glbfile;
		CString textures;
		CString flags;
	};
	std::vector<STileDescr> m_TileFiles;
	void loadTileFiles();
	void newTrack();
};

#endif
