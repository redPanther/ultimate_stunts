/***************************************************************************
                          iconbar.h  -  A toolbar with icons
                             -------------------
    begin                : za jun 9 2007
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
#ifndef ICONBAR_H
#define ICONBAR_H

#include <vector>

#include "iconlist.h"
#include "widget.h"

/**
	@author CJP <cornware-cjp@users.sourceforge.net>
*/
class CIconBar : public CWidget
{
public:
	CIconBar();
	~CIconBar() override;

	int onMouseMove(int x, int y, unsigned int buttons) override;
	int onMouseClick(int x, int y, unsigned int buttons) override;
	int onRedraw() override;

	struct SIcon
	{
		CIconList::eIconID ID;
		float xpos = 0.0;
		CString description, label;
	};

	std::vector<SIcon> m_Icons;
	void addIcon(CIconList::eIconID ID, float xpos, const CString &descr, const CString &label = "")
	{
		SIcon icon;
		icon.ID = ID;
		icon.xpos = xpos;
		icon.description = descr;
		icon.label = label;
		m_Icons.push_back(icon);
	}

	//Texts below the icons; otherwise there is only a description
	bool m_ShowLabels = false;

	CIconList::eIconID m_Selected;
	CIconList::eIconID m_Active = CIconList::eNone; //the tool that is used now
	CString m_Description;

private:
	//Position of an icon; xpos is the distance from the previous one, in icons
	void getArea(unsigned int icon, float &x, float &y, float &w, float &h) const;
};

#endif
