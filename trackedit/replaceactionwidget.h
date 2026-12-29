/***************************************************************************
                          replaceactionwidget.h  -  Widget interface for CReplaceAction
                             -------------------
    begin                : zo jul 15 2007
    copyright            : (C) 2007 by CJP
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
#ifndef REPLACEACTIONWIDGET_H
#define REPLACEACTIONWIDGET_H

#include "actionwidget.h"

#include "tileselect.h"
#include "iconbar.h"

/**
	@author CJP <cornware-cjp@users.sourceforge.net>
*/
class CReplaceActionWidget : public CActionWidget
{
public:
	CReplaceActionWidget();
	~CReplaceActionWidget() override;

	int onKeyPress(int key) override;
	int onMouseWheel(int dy) override { return m_TileSelect.onMouseWheel(dy); }

	//Turns the tile so that it continues the road, if that is switched on.
	//To be called when the cursor has moved.
	void autoRotate();

	void selectTile(const CString &file);
	bool m_AutoRotate = true;

	//What the icon under the mouse does, or the name of the tile there
	CString getDescription(int x, int y) const;

	//Why the last action did nothing, or an empty string
	const CString &getMessage() const { return m_Message; }

	int onMouseClick(int x, int y, unsigned int buttons) override;
	int onMouseMove(int x, int y, unsigned int buttons) override;
	int onResize(int x, int y, int w, int h) override;
	int onIdle() override;
	int onRedraw() override;

protected:
	CTileSelect m_TileSelect;
	CIconBar m_IconBar, m_LandBar;
	CString m_Message;

	void changeLand(int step); //1 = higher, -1 = lower

	void rotate();
	void insert();
	void apply();
	void del();
};

#endif
