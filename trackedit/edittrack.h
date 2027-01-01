/***************************************************************************
                          edittrack.h  -  An editable track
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

#ifndef EDITTRACK_H
#define EDITTRACK_H

#include <vector>

#include "track.h"
#include "trkfile.h"

/**
  *@author CJP
  */

class CEditTrack : public CTrack
{
public:
	CEditTrack(CDataManager *manager);
	~CEditTrack() override;

	bool save(const CString &filename) const;
	bool import(const CString &filename);
	bool import(const CTRKFile &trk);

	bool hasFinish() const; //at the end of the first route
	void deleteUnusedTiles();

	bool tileIsUsed(int ID) const;

	void setHeight(unsigned int newHeight); //number of layers
	void minimizeHeight();

	void sortPillars();
	void sortPillar(unsigned int x, unsigned int z);

	struct SMarker
	{
		CTrack::CCheckpoint pos;
		//enum {eRouteError} type;
	};
	std::vector<SMarker> m_Markers;

protected:
	void placeItem(unsigned int offset, const CString &item);
	bool endsAtFinish(const CRoute &route) const;
	void findMainRoute();
	void makeCauseways(const CTRKFile &trk); //roads through the water of an imported track
	void makeShores(); //of an imported track
	void followTRKRoutes(const CTRKFile &file, CTrack::CCheckpoint start, int dir);
	bool undoRoutingFromSplit(std::vector<CTrack::CCheckpoint> &splitpoints);
	void trackTRKCorners(unsigned char terrain, unsigned char item,
		int &dir, int &height, int &altdir);

	CString hexStr(unsigned char x);

	//Check whether we need a textures section in the saved file
	static bool needsTextureSection(const std::vector<CDataObject *> &tiles);
};

#endif
