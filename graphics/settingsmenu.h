/***************************************************************************
                          settingsmenu.h  -  A menu with switches, sliders etc. for settings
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

#ifndef SETTINGSMENU_H
#define SETTINGSMENU_H

#include <vector>

#include "cstring.h"
#include "widget.h"

/*
Shows settings on a number of tabs. The menu doesn't change settings by itself:
when the user does something, it quits with m_Action set.
*/

struct SSettingOption
{
	CString value, label;
	CString hint; //optional; replaces the hint of the setting

	SSettingOption(const CString &v, const CString &l, const CString &h = "") :
		value(v), label(l), hint(h) {}
};

struct SSetting
{
	enum eType
	{
		eSwitch,
		eSlider,
		eChoice,
		eKey
	} type;

	CString section, field; //identifies the setting
	CString label, hint;
	CString defaultValue;

	CString value; //the current value
	CString valueLabel; //for keys: shown instead of the value, if not empty

	//choice:
	std::vector<SSettingOption> options;

	//slider:
	float min, max, step;
	bool percent; //show as a percentage of max

	SSetting(eType t, const CString &s, const CString &f, const CString &deflt,
		const CString &l, const CString &h = "") :
		type(t), section(s), field(f), label(l), hint(h), defaultValue(deflt),
		min(0.0), max(1.0), step(1.0), percent(false) {}
};

struct SSettingsTab
{
	CString label;
	std::vector<SSetting> settings;
};

class CSettingsMenu : public CWidget
{
public:
	CSettingsMenu();

	std::vector<SSettingsTab> m_Tabs;
	unsigned int m_Tab; //the visible one
	CString m_DefaultsLabel, m_BackLabel, m_OnLabel, m_OffLabel, m_PressKeyLabel;
	CString m_Notice; //shown instead of the hint, until the next action

	//What the user did
	enum eAction
	{
		eBack,
		eDefaults, //restore the default values of this tab
		eChange //m_Changed must get the value m_NewValue
	} m_Action;
	unsigned int m_Changed; //index in the settings of the visible tab
	CString m_NewValue; //for keys: the key code

	void reset(); //go to the first setting of the first tab

	int onKeyPress(int key) override;
	int onMouseMove(int x, int y, unsigned int buttons) override;
	int onMouseClick(int x, int y, unsigned int buttons) override;
	int onMouseWheel(int dy) override;
	int onResize(int x, int y, int w, int h) override;
	int onRedraw() override;

protected:
	struct SRect
	{
		float x, y, w, h;
		SRect() : x(0), y(0), w(0), h(0) {}
		SRect(float x_, float y_, float w_, float h_) : x(x_), y(y_), w(w_), h(h_) {}
		bool contains(float px, float py) const
		{ return px >= x && px < x + w && py >= y && py < y + h; }
	};

	//Layout; everything is scaled with the window size
	float m_Unit;
	SRect m_SideBar, m_List, m_DefaultsButton, m_BackButton;
	SRect tabRect(unsigned int tab) const;
	SRect rowRect(unsigned int row) const; //can be outside the list, when scrolled away
	SRect controlRect(unsigned int row) const;
	SRect sliderTrack(unsigned int row) const;
	unsigned int numVisibleRows() const;
	unsigned int maxScroll() const;
	bool useSegments(const SSetting &setting) const;
	bool isRowVisible(unsigned int row) const;

	//The selected row; after the last setting come the two buttons
	unsigned int m_Row;
	unsigned int m_Scroll; //first visible row
	int m_HoverTab; //-1: none
	bool m_Capturing; //waiting for a new key
	bool m_ButtonDown; //mouse button, as seen in the last move event
	enum
	{
		eNoDrag,
		eDragSlider,
		eDragScrollbar
	} m_Drag;
	float m_DragValue;

	std::vector<SSetting> &settings() { return m_Tabs[m_Tab].settings; }
	const std::vector<SSetting> &settings() const { return m_Tabs[m_Tab].settings; }

	void selectTab(unsigned int tab);
	void selectRow(unsigned int row);
	void setCapturing(bool capture);
	int change(unsigned int row, const CString &value); //returns widget messages
	int activate(unsigned int row); //enter key
	int adjust(unsigned int row, int steps); //left and right keys
	int quit(eAction action);

	static int optionIndex(const SSetting &setting);
	static float roundToStep(const SSetting &setting, float value);
	static CString sliderText(const SSetting &setting, float value);
	float sliderValueAt(unsigned int row, float x) const;

	//Replaces the tabs, if there is only one
	virtual void drawSideBar(float /*x*/, float /*y*/, float /*w*/, float /*h*/) {}

	void drawRow(unsigned int row);
	void drawButton(const SRect &rect, const CString &label, bool selected);
};

#endif
