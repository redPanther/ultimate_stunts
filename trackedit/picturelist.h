/***************************************************************************
                          picturelist.h  -  Shows pictures for the scenery, to choose one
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

#ifndef PICTURELIST_H
#define PICTURELIST_H

#include <memory>
#include <vector>

#include "scenerypictures.h"
#include "texture.h"
#include "track.h"
#include "widget.h"

class CPictureList : public CWidget
{
public:
	//The pictures are shown with the colors and the season of the track
	CPictureList(ePictureUse use, const CTrack::SEnv &environment);

	int onKeyPress(int key) override;
	int onMouseMove(int x, int y, unsigned int buttons) override;
	int onMouseClick(int x, int y, unsigned int buttons) override;
	int onMouseWheel(int dy) override;
	int onRedraw() override;

	const CString &getSelection() const { return m_Pictures[m_Selected].file; }

protected:
	struct SPicture
	{
		CString file;
		std::unique_ptr<CTexture> texture; //loaded when it is visible for the first time
		bool damaged = false;
	};
	std::vector<SPicture> m_Pictures; //never empty
	unsigned int m_Selected = 0;

	ePictureUse m_Use;
	CTrack::SEnv m_Environment;
	CString m_Current;
	bool m_ShowSelection = true; //scrolls to it

	int getColumns() const;
	int getCellW() const;
	int getCellH() const;
	int getLeft() const; //of the first column
	int find(int x, int y) const; //negative: nothing
	void limitScrolling();
	void drawPicture(SPicture &picture, float x, float y, float w, float h);
};

#endif
