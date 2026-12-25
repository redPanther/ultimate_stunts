/***************************************************************************
                          selectpage.h  -  Pages for selecting a track or a car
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

#ifndef SELECTPAGE_H
#define SELECTPAGE_H

#include <functional>
#include <vector>

#include "carperformance.h"
#include "cstring.h"
#include "medals.h"
#include "widget.h"

/*
A list at the left side, buttons at the lower edge, and a large picture of what is
selected. Up and down change the selection, left and right the button.
*/
class CSelectPage : public CWidget
{
public:
	std::vector<CString> m_Lines;
	std::vector<EMedal> m_Medals; //the best one for every line; can be empty
	std::vector<CString> m_Buttons;
	CString m_Title;
	CString m_DroppedFile; //from another program; ends the page
	bool m_AcceptsFiles = false;
	unsigned int m_Selected = 0, m_Button = 0; //after the end of the page: what the user wants

	std::function<void()> m_DrawPicture; //fills the whole window
	std::function<void(unsigned int)> m_Load; //the picture of another line

	void open(unsigned int selected); //before every use; the picture must fit to it

	int onKeyPress(int key) override;
	int onMouseMove(int x, int y, unsigned int buttons) override;
	int onMouseClick(int x, int y, unsigned int buttons) override;
	int onMouseWheel(int dy) override;
	int onDropFile(const CString &filename) override;
	int onRedraw() override;
	int onIdle() override;

	//Width of the list and height of the area with the buttons, relative to the window
	static float getListWidth();

protected:
	//In the area right of the list and above the buttons
	virtual void drawInfo(float x, float y, float w, float h) = 0;
	virtual float getLowerHeight() const { return 0.0; } //of a panel that belongs to drawInfo

	bool isLoaded() const { return m_Shown == m_Selected; }

private:
	unsigned int m_Shown = 0, m_ChangeTime = 0, m_First = 0; //m_First: the first visible line

	//Typing the beginning of a line
	std::vector<int> m_Search;
	unsigned int m_SearchTime = 0;
	bool search(unsigned int first); //first: how far below the selected line it starts

	struct SArea
	{
		float x, y, w, h;
		bool contains(float px, float py) const { return px >= x && px < x + w && py >= y && py < y + h; }
	};
	SArea getList() const;
	SArea getButton(unsigned int i) const;
	unsigned int getNumVisible() const;
	int findLine(int x, int y) const;
	void select(int line);
};

class CTrackSelect : public CSelectPage
{
public:
	struct SInfo
	{
		CString name, length, time, driver; //time is empty if nobody has driven there
		bool ghost = false;
		SMedalTimes medalTimes; //of the chosen car, if they are known
		EMedal medal = eNoMedal;
	} m_Info;

	//Draws the best way over the picture
	std::function<void(float x, float y, float w, float h)> m_DrawRoute;

protected:
	void drawInfo(float x, float y, float w, float h) override;
};

class CCarSelect : public CSelectPage
{
public:
	std::function<CCarPerformance(unsigned int)> m_GetPerformance;

	static float getSheetHeight(); //pixels

protected:
	void drawInfo(float x, float y, float w, float h) override;
	float getLowerHeight() const override { return getSheetHeight(); }

private:
	CCarPerformance m_Performance;
	int m_PerformanceOf = -1;
	unsigned int m_StartTime = 0; //of the animation
	void drawGraph(float x, float y, float w, float h, float part) const;
};

#endif
