/***************************************************************************
                          trackpreview.h  -  Shows the map and the best time of a track
                             -------------------
    copyright            : (C) 2026 by the Ultimate Stunts developers
 ***************************************************************************/

/***************************************************************************
 *                                                                         *
 *   This program is free software; you can redistribute it and/or modify  *
 *   it under the terms of the GNU General Public License as published by  *
 *   the Free Software Foundation; either version 2 of the License, or     *
 *   (at your option) any later version.                                   *
 *                                                                         *
 ***************************************************************************/


#ifndef TRACKPREVIEW_H
#define TRACKPREVIEW_H

#include <vector>

#include "cstring.h"
#include "menu.h"
#include "widget.h"

class CTrackPreview : public CWidget
{
public:
	//Follows the selected file name in this menu, if there is one
	bool m_StuntPoints = false; //show the best points instead of the best time
	CMenu *m_Menu = nullptr;

	void setTrack(const CString &filename);

	int onRedraw() override;

	//Draws it in a part of another widget; between uiBegin() and uiEnd()
	void draw(float x, float y, float w, float h);
	void drawRoute(float x, float y, float w, float h) const; //only the map

	const CString &getBestTime() const { return m_BestTime; } //"" if there is none
	const CString &getBestDriver() const { return m_BestDriver; }
	const CString &getOriginalTime() const { return m_OriginalTime; } //of the original Stunts, with the driver; "" if there is none
	bool hasGhost() const { return m_HasGhost; }
	CString getLength() const;

private:
	CString m_Filename, m_BestTime, m_BestDriver, m_OriginalTime;
	bool m_HasGhost = false;

	struct SPoint
	{ float x, y, z; };
	std::vector<std::vector<SPoint>> m_Routes;

	void load();
};

#endif
