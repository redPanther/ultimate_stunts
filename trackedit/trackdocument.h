/***************************************************************************
                          trackdocument.h  -  All edit state data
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

#ifndef TRACKDOCUMENT_H
#define TRACKDOCUMENT_H

#include <vector> //STL vector template

#include "edittrack.h"
#include "action.h"

#include "temanager.h"

/**
  *@author CJP
  */

class CTrackDocument
{
public:
	CTrackDocument(CString trackname = "tracks/default.track");
	~CTrackDocument();

	CEditTrack *getCurrentTrack();
	CEditTrack *getDisplayedTrack();

	CTEManager *m_DataManager;

	CString m_Trackname;
	CString m_FailedFile; //the constructor could not load this, and made a new track

	void moveCursor(int x, int y, int z);

	int getCursorX() { return m_CursorX; }
	int getCursorY() { return m_CursorY; }
	int getCursorZ() { return m_CursorZ; }
	CVector getCursorPos();

	void applyAction(); //applies the active action to m_FutureTrack
	void commitAction(); //actually does the action
	bool changesTiles() const; //or is everything there already?
	CAction *m_Action; //memory-managed from the outside
	void setNewAction(const CAction *a)
	{
		if(m_Action != nullptr) delete m_Action;
		m_Action = a->copy();
		applyAction();
	}

	void undo();
	void redo();

	bool load();
	void create(); //a new track: only grass and a start
	bool hasChanges() const { return m_SavedIndex != int(m_UndoIndex); } //that are not in a file
	void loadAllTiles(); //so that they can be chosen; behind those of the track
	bool import(const CString &filename);
	bool save();

	//Saves a copy for a test drive. Returns false if there is no complete route.
	bool saveCopy(const CString &filename);

	bool deleteTile(int ID);

protected:
	bool loadFile(const CString &filename);
	bool deleteUnusedTiles();
	std::vector<CEditTrack> m_UndoHistory;
	unsigned int m_UndoIndex = 0;
	int m_SavedIndex = 0; //-1: not in the history

	CEditTrack *m_FutureTrack;
	float m_PreviewTime = 0.0; //when it was made

	int m_CursorX, m_CursorY, m_CursorZ;
};

extern CTrackDocument *theTrackDocument;
#endif
