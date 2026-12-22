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

	void setSelection(unsigned int sel);
	unsigned int getSelection() const
	{ return m_Selection; }

protected:
	CObjectViewWidget *m_RenderWidget;
	int getCellSize() const;
	int getColumns() const;
	void showSelection(); //scrolls to it

	unsigned int m_Selection;
};

#endif
