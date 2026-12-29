/***************************************************************************
                          tileselect.h  -  A tile selection widget
                             -------------------
    begin                : zo jun 10 2007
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
#ifndef TILESELECT_H
#define TILESELECT_H

#include <vector>

#include "objectviewwidget.h"

#include "actionwidget.h"

/**
	@author CJP <cornware-cjp@users.sourceforge.net>
*/
class CTileSelect : public CWidget
{
public:
	CTileSelect();
	~CTileSelect() override;

	int onMouseClick(int x, int y, unsigned int buttons) override;
	int onMouseMove(int x, int y, unsigned int buttons) override;

	int onMouseWheel(int dy) override;

	int onIdle() override;
	int onRedraw() override;

	void selectFile(const CString &file);
	void selectNext(int step); //in the order of the screen
	unsigned int getSelection() const
	{ return m_Selection; }

	//The one under the mouse, or 0
	unsigned int getTileAt(int x, int y) const;

protected:
	CObjectViewWidget *m_RenderWidget;
	int getCellSize() const;
	int getHeadingHeight() const;

	//All tiles in groups. The y coordinates go down from the top of the list
	struct SCell
	{
		unsigned int tile;
		int x, y;
	};
	struct SHeading
	{
		int group, y;
	};
	std::vector<SCell> m_Cells;
	std::vector<SHeading> m_Headings;
	void updateCells();

	int getColumns() const;
	void showSelection(); //scrolls to it

	unsigned int m_Selection;
};

#endif
