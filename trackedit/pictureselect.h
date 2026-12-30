/***************************************************************************
                          pictureselect.h  -  A dialog to choose a picture for the scenery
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

#ifndef PICTURESELECT_H
#define PICTURESELECT_H

#include "picturelist.h"

class CPictureSelect : public CWidget
{
public:
	CPictureSelect(const CString &title, ePictureUse use, const CTrack::SEnv &environment);

	int onKeyPress(int key) override;
	int onMouseMove(int x, int y, unsigned int buttons) override;
	int onMouseClick(int x, int y, unsigned int buttons) override;
	int onMouseWheel(int dy) override;
	int onResize(int x, int y, int w, int h) override;
	int onRedraw() override;

	CPictureList m_List;
	bool m_Cancelled = false;

protected:
	CString m_Title;
	bool m_CancelSelected = false;

	bool isOnCancel(int x, int y) const;
};

#endif
