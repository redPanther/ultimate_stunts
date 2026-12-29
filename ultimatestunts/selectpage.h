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

	//Room above and below the lines, in the area of the list
	virtual float getHeaderHeight() const { return 0.0; }
	virtual float getFooterHeight() const { return 0.0; }
	virtual float getTitleSpace() const { return 0.0; } //for something at the right side of the title
	virtual float getMarkSpace() const { return 0.0; } //the same for every line
	virtual void drawMark(unsigned int /*line*/, float /*x*/, float /*y*/) const {}
	virtual void drawAroundList() const {}

	bool isLoaded() const { return m_Shown == m_Selected; }

	struct SArea
	{
		float x, y, w, h;
		bool contains(float px, float py) const { return px >= x && px < x + w && py >= y && py < y + h; }
	};
	SArea getList() const; //with the header and the footer
	SArea getLine(unsigned int i) const; //one that is visible
	int findLine(int x, int y) const; //-1 if there is none
	void select(int line);
	void changeLines(unsigned int selected, bool loaded); //after changing m_Lines

private:
	unsigned int m_Shown = 0, m_ChangeTime = 0, m_First = 0; //m_First: the first visible line

	//Typing the beginning of a line
	std::vector<int> m_Search;
	unsigned int m_SearchTime = 0;
	bool search(unsigned int first); //first: how far below the selected line it starts

	SArea getButton(unsigned int i) const;
	unsigned int getNumVisible() const;
};

class CTrackSelect : public CSelectPage
{
public:
	struct SInfo
	{
		CString name, length, time, driver; //time is empty if nobody has driven there
		CString originalTime; //of the original Stunts, "" if there is none
		bool ghost = false;
		CString medalCar; //the chosen one
		SMedalTimes medalTimes; //of this car, if they are known
		EMedal medal = eNoMedal;
		EMedal bestMedal = eNoMedal; //with any car and weather, as in the list
	} m_Info;

	struct STrack
	{
		CString name;
		CString pack; //"" if there is none
		EMedal medal = eNoMedal;
		bool favorite = false;
		bool saved = false; //it doesn't belong to the game itself
	};
	void setTracks(const std::vector<STrack> &tracks, const CString &selected); //instead of open
	void showPack(const CString &pack) { m_WantedPack = pack; } //in the next setTracks
	std::function<void(const CString &track, bool favorite)> m_SetFavorite;

	int onKeyPress(int key) override;
	int onGamepadButton(unsigned int code) override;
	int onMouseMove(int x, int y, unsigned int buttons) override;
	int onMouseClick(int x, int y, unsigned int buttons) override;

	//Draws the best way over the picture
	std::function<void(float x, float y, float w, float h)> m_DrawRoute;

protected:
	void drawInfo(float x, float y, float w, float h) override;
	float getHeaderHeight() const override;
	float getFooterHeight() const override;
	float getTitleSpace() const override;
	float getMarkSpace() const override;
	void drawMark(unsigned int line, float x, float y) const override;
	void drawAroundList() const override;

private:
	std::vector<STrack> m_Tracks;
	std::vector<unsigned int> m_LineTracks; //which one is on every line

	enum eGroup
	{
		eAll,
		eFavorites,
		eOfGame,
		eOwn, //without a pack
		ePack
	};
	struct SGroup
	{
		eGroup type;
		CString pack;
		unsigned int number = 0; //of tracks
	};
	std::vector<SGroup> m_Groups;
	unsigned int m_Group = 0;
	CString m_WantedPack;
	int m_Hovered = -1; //line

	static bool isInGroup(const STrack &t, const SGroup &g);
	void findGroups();
	void changeGroup(int step);
	void fillLines(const CString &selected);
	CString getSelectedTrack() const;
	void toggleFavorite(unsigned int line);
	void chooseAnyTrack();
	SArea getGroupBar() const;
	SArea getDice() const;
	SArea getStar(unsigned int line) const;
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
