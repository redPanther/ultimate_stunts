/***************************************************************************
                          startgrid.h  -  Who takes part in the next race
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

#ifndef STARTGRID_H
#define STARTGRID_H

#include <vector>

#include "cstring.h"
#include "uidraw.h"
#include "vector.h"
#include "widget.h"

/*
A list of everybody who can take part at the left side, and the places at the start at the right side.
It only shows them, and ends with what the user wants to change: the owner does that, and shows it again.
*/
class CStartGrid : public CWidget
{
public:
	enum
	{
		eNumPlaces = 6
	};

	struct SPerson
	{
		CString name, info, car;
		CString picture; //of a computer player that belongs to the game; "" = a helmet with the color below
		CVector color;
		bool human = false;
		bool editable = false;
		int place = 0; //1 .. eNumPlaces, or 0
	};
	std::vector<SPerson> m_People;

	enum eAction
	{
		eBack,
		eStart,
		eToggle, //m_Person joins or leaves the race
		eMove, //the first driver goes to the free place m_Place
		eSwap, //the one at m_Place changes places with the one before
		eEdit, //m_Person
		eNew, //somebody who is in the current tab
		eTrack,
		eCar,
		eConditions,
		eNetwork
	} m_Action = eBack;
	int m_Person = -1, m_Place = 0;
	bool m_Drivers = false; //which tab is shown: the computer players or the human drivers

	struct SText
	{
		CString label, info;
	};
	SText m_Track, m_Car, m_Conditions, m_Network, m_Start;
	bool m_OpenForOthers = false; //free places can be taken in the network

	void open(bool drivers); //not necessary after a change

	int onKeyPress(int key) override;
	int onMouseMove(int x, int y, unsigned int buttons) override;
	int onMouseClick(int x, int y, unsigned int buttons) override;
	int onMouseWheel(int dy) override;
	int onRedraw() override;
	int onIdle() override { return WIDGET_REDRAW; }

private:
	struct SArea
	{
		float x = 0.0, y = 0.0, w = 0.0, h = 0.0;
		bool contains(float px, float py) const { return px >= x && px < x + w && py >= y && py < y + h; }
	};

	//What has the focus
	enum eFocus
	{
		eTabs,
		eList,
		ePencil,
		eGrid,
		eButtons
	} m_Focus = eList;
	int m_Row = 0, m_First = 0, m_Button = 5;

	std::vector<int> getRows() const; //numbers of m_People, and -1 for the line that adds somebody
	const SPerson *findPlace(int place, int *number = nullptr) const;

	SArea getList() const, getRoad() const;
	SArea getTab(int i) const, getRow(int i) const, getPencil(int i) const, getSlot(int place) const, getButton(int i) const;
	int getNumVisible() const;
	void setFocus(eFocus focus);
	int finish(eAction action, int person = -1);
	int activate();

	void drawPerson(const SPerson &p, float x, float y, float w, float h) const;
	void drawList() const, drawRoad() const, drawButtons() const;
	void frame(const SArea &a, float radius, const SUIColor &color) const;
};

#endif
