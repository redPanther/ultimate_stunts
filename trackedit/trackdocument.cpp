/***************************************************************************
                          trackdocument.cpp  -  All edit state data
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

#include <algorithm>
#include <cmath>

#include "usmacros.h"
#include "timer.h"

#include "datafile.h"
#include "routetracker.h"
#include "tilegroups.h"

#include "trackdocument.h"

CTrackDocument *theTrackDocument = nullptr;

CTrackDocument::CTrackDocument(CString trackname)
{
	m_CursorX = m_CursorY = m_CursorZ = 0;
	m_Action = nullptr;

	m_DataManager = new CTEManager;
	m_FutureTrack = new CEditTrack(m_DataManager);

	m_Trackname = trackname;
	if(!load())
	{
		printf("Error: %s could not be loaded\n", m_Trackname.c_str());
		m_FailedFile = m_Trackname;
		create();
	}
}

CTrackDocument::~CTrackDocument()
{
	delete m_FutureTrack;
	delete m_DataManager;
}

CEditTrack *CTrackDocument::getCurrentTrack()
{
	return &(m_UndoHistory[m_UndoIndex]);
}

CEditTrack *CTrackDocument::getDisplayedTrack()
{
	//It blinks, and is visible at once after every movement
	const float time = CTimer().getTime() - m_PreviewTime;
	if(time < 0.0 || fmod(time, 0.75) < 0.5)
		return m_FutureTrack;

	return getCurrentTrack();
}

void CTrackDocument::moveCursor(int x, int y, int z)
{
	if(x < 0) x = 0;
	if(z < 0) z = 0;

	CEditTrack *track = getCurrentTrack();
	if(x > track->m_L - 1) x = track->m_L - 1;
	if(z > track->m_W - 1) z = track->m_W - 1;

	m_CursorX = x;
	m_CursorY = y;
	m_CursorZ = z;
}

CVector CTrackDocument::getCursorPos()
{
	return CVector(TILESIZE * m_CursorX, VERTSIZE * m_CursorY, TILESIZE * m_CursorZ);
}

void CTrackDocument::applyAction()
{
	if(m_FutureTrack == nullptr) return;

	//Take current track as starting point
	*m_FutureTrack = *getCurrentTrack();
	m_PreviewTime = CTimer().getTime();
	m_DataManager->setWinter(m_FutureTrack->m_Environment.m_Winter);

	if(m_Action == nullptr) return;
	m_Action->doAction(m_FutureTrack);
	CRouteTracker(m_FutureTrack).trackRoutes();
}

void CTrackDocument::commitAction()
{
	//Delete future undo history
	while(m_UndoHistory.size() > m_UndoIndex + 1)
		m_UndoHistory.pop_back();
	if(m_SavedIndex > int(m_UndoIndex)) m_SavedIndex = -1;

	m_UndoHistory.push_back(*m_FutureTrack);
	m_UndoIndex++;

	//Maybe the action can be done again:
	applyAction();
}

bool CTrackDocument::changesTiles() const
{
	const CEditTrack &now = m_UndoHistory[m_UndoIndex];
	return now.m_H != m_FutureTrack->m_H ||
		!std::equal(now.m_Track.begin(), now.m_Track.end(), m_FutureTrack->m_Track.begin(), m_FutureTrack->m_Track.end(),
			[](const STile &a, const STile &b)
			{ return a.m_Model == b.m_Model && a.m_Z == b.m_Z && a.m_R == b.m_R; });
}

void CTrackDocument::undo()
{
	if(m_UndoIndex > 0)
	{
		m_UndoIndex--;
		applyAction();
	}
}

void CTrackDocument::redo()
{
	if(m_UndoIndex < m_UndoHistory.size() - 1)
	{
		m_UndoIndex++;
		applyAction();
	}
}

bool CTrackDocument::load()
{
	return loadFile(m_Trackname);
}

void CTrackDocument::create()
{
	const CString file = "misc/newtrack.template";
	if(!loadFile(file))
	{
		printf("Error: %s could not be loaded\n", file.c_str());
		exit(1);
	}

	//The start is in the middle, and the first tile of the road comes behind it
	const CEditTrack *track = getCurrentTrack();
	m_CursorX = track->m_L / 2;
	m_CursorZ = track->m_W / 2 - 1;
	applyAction();

	for(int i = 1;; i++)
	{
		m_Trackname = CString("tracks/newtrack") + i + ".track";
		if(!dataFileExists(m_Trackname, true)) break;
	}
}

void CTrackDocument::loadAllTiles()
{
	for(const CString &file : getAllTileFiles())
	{
		bool found = false;
		const int number = m_DataManager->getNumObjects(CDataObject::eTileModel);
		for(int i = 0; i < number && !found; i++) found = m_DataManager->getTile(i)->getFilename() == file;
		if(!found) m_DataManager->loadObject(file, CParamList(), CDataObject::eTileModel);
	}
}

bool CTrackDocument::loadFile(const CString &filename)
{
	m_DataManager->unloadAll();

	/*
	unsigned int ID = m_DataManager->loadObject(
		CString("tracks/") + m_Trackname,
		CParamList(), CDataObject::eTrack);

	if(ID < 0) return false;
	*/

	CEditTrack track(m_DataManager);
	if(!track.load(filename, CParamList()))
		return false; //loading failed
	loadAllTiles();

	track.sortPillars();

	//This will be done at the first action:
	//By not doing it now, we allow the user
	//to see the original routes.
	//An unfinished track doesn't have them, but it has places where the route ends.
	if(track.m_Routes.empty()) CRouteTracker(&track).trackRoutes();

	m_UndoHistory.clear();
	m_UndoHistory.push_back(track);
	m_UndoIndex = m_SavedIndex = 0;

	//Begin at the start of the track
	m_CursorX = m_CursorY = m_CursorZ = 0;
	if(!track.m_Routes.empty() && !track.m_Routes[0].empty())
	{
		m_CursorX = track.m_Routes[0][0].x;
		m_CursorY = track.m_Routes[0][0].y;
		m_CursorZ = track.m_Routes[0][0].z;
	}
	applyAction();

	return true;
}

bool CTrackDocument::import(const CString &filename)
{
	m_DataManager->unloadAll();

	{
		CEditTrack track(m_DataManager);
		m_UndoHistory.clear();
		m_UndoHistory.push_back(track);
		m_UndoIndex = 0;
	}

	CEditTrack *track = getCurrentTrack();
	if(track == nullptr) return false;

	bool ret = track->import(filename);

	m_CursorX = m_CursorY = m_CursorZ = 0;
	applyAction();

	if(ret)
		deleteUnusedTiles();
	loadAllTiles();
	m_SavedIndex = -1; //it is only in the file of the original game

	return ret;
}

bool CTrackDocument::save()
{
	CEditTrack *track = getCurrentTrack();
	if(track == nullptr) return false;

	track->minimizeHeight();

	if(!track->save(m_Trackname)) return false;
	m_SavedIndex = m_UndoIndex;
	return true;
}

bool CTrackDocument::saveCopy(const CString &filename)
{
	CEditTrack track = *getCurrentTrack();
	CRouteTracker(&track).trackRoutes();
	if(!track.m_Markers.empty() || track.m_Routes.empty() || track.m_Routes[0].size() < 2) return false;

	track.minimizeHeight();
	return track.save(filename);
}

bool CTrackDocument::deleteTile(int ID)
{
	if(ID <= 0) return false;

	//Remove tile from tile list
	m_DataManager->unloadObject(CDataObject::eTileModel, ID);

	//Get track object
	CEditTrack track(*getCurrentTrack());

	//Update track array
	for(int i = 0; i < track.m_L * track.m_W * track.m_H; i++)
	{
		STile &t = track.m_Track[i];

		if(t.m_Model < ID) continue;
		if(t.m_Model == ID)
		{
			t.m_Model = 0; //empty tile
			continue;
		}
		t.m_Model--;
	}

	//Clear undo history
	m_UndoHistory.clear();
	m_UndoHistory.push_back(track);
	m_UndoIndex = 0;
	m_SavedIndex = -1;
	applyAction();

	//Remove unused textures
	m_DataManager->removeUnusedTextures();
	loadAllTiles();

	return true;
}

bool CTrackDocument::deleteUnusedTiles()
{
	CEditTrack track(*getCurrentTrack());
	track.deleteUnusedTiles();

	//Clear undo history
	m_UndoHistory.clear();
	m_UndoHistory.push_back(track);
	m_UndoIndex = 0;
	applyAction();

	//Remove unused textures
	m_DataManager->removeUnusedTextures();

	return true;
}
