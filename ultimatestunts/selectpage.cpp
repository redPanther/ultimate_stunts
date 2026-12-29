/***************************************************************************
                          selectpage.cpp  -  Pages for selecting a track or a car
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

#include <algorithm>
#include <cctype>
#include <cmath>

#include <random>
#include <set>

#include "SDL.h"

#include "medalview.h"
#include "selectpage.h"
#include "translate.h"
#include "uidraw.h"
#include "winsystem.h"
#include "utf8.h"
#include "usgl.h"

#define LOAD_DELAY 180 //ms; loading takes some time, so not while the user is still searching

float CSelectPage::getListWidth() { return 0.27; }

void CSelectPage::open(unsigned int selected)
{
	m_Selected = m_Shown = selected;
	m_Button = 0;
	m_First = 0;
	m_DroppedFile = "";
}

void CSelectPage::changeLines(unsigned int selected, bool loaded)
{
	m_Selected = selected;
	m_Shown = loaded ? selected : selected + 1; //another one
	m_First = 0;
	m_ChangeTime = SDL_GetTicks();
}

CSelectPage::SArea CSelectPage::getList() const
{
	const float u = uiUnit(), margin = 14.0 * u;
	return {margin, 70.0f * u, getListWidth() * m_W - margin, m_H - 70.0f * u - 58.0f * u};
}

CSelectPage::SArea CSelectPage::getButton(unsigned int i) const
{
	const float u = uiUnit(), margin = 14.0 * u, gap = 8.0 * u, h = 36.0 * u;
	float w = (m_W - 2.0 * margin - (m_Buttons.size() - 1) * gap) / m_Buttons.size();
	return {margin + i * (w + gap), 20.0f * u, w, h};
}

unsigned int CSelectPage::getNumVisible() const
{
	return std::max(1, int((getList().h - getHeaderHeight() - getFooterHeight() - 8.0 * uiUnit()) / (26.0 * uiUnit())));
}

CSelectPage::SArea CSelectPage::getLine(unsigned int i) const
{
	const float u = uiUnit();
	const SArea a = getList();
	return {a.x, a.y + a.h - getHeaderHeight() - 4.0f * u - (i - m_First + 1) * 26.0f * u, a.w, 26.0f * u};
}

int CSelectPage::findLine(int x, int y) const
{
	const float u = uiUnit();
	SArea a = getList();
	x -= m_X;
	y -= m_Y;
	if(!a.contains(x, y)) return -1;
	const float below = a.y + a.h - getHeaderHeight() - 4.0 * u - y;
	const int row = int(below / (26.0 * u));
	if(below < 0.0 || row < 0 || row >= int(getNumVisible()) || m_First + row >= m_Lines.size()) return -1;
	return m_First + row;
}

void CSelectPage::select(int line)
{
	if(m_Lines.empty()) return;
	line = std::clamp(line, 0, int(m_Lines.size()) - 1);
	if(line == int(m_Selected)) return;
	m_Selected = line;
	m_ChangeTime = SDL_GetTicks();
}

bool CSelectPage::search(unsigned int first)
{
	auto lower = [](int c)
	{ return c < 128 ? tolower(c) : c; };
	const unsigned int number = m_Lines.size();
	//"diablo" also finds "Lamborghini Diablo", if no line begins with it
	for(bool everyWord : {false, true})
		for(unsigned int i = 0; i < number; i++)
		{
			const unsigned int index = (m_Selected + first + i) % number;
			const CString &line = m_Lines[index];
			for(size_t start = 0; start < line.length(); start++)
			{
				if(start > 0 && (!everyWord || line[start - 1] != ' ')) continue;
				size_t pos = start;
				bool ok = true;
				for(int c : m_Search) ok = ok && pos < line.length() && lower(utf8Next(line, pos)) == lower(c);
				if(!ok) continue;
				select(index);
				return true;
			}
		}
	return false;
}

int CSelectPage::onKeyPress(int key)
{
	const int number = m_Lines.size(), selected = m_Selected;
	switch(key)
	{
		case SDLK_RETURN: return WIDGET_QUIT;
		case SDLK_ESCAPE: return WIDGET_QUIT | WIDGET_CANCELLED;
		case SDLK_UP: select(selected > 0 ? selected - 1 : number - 1); break;
		case SDLK_DOWN: select(selected + 1 < number ? selected + 1 : 0); break;
		case SDLK_PAGEUP: select(selected - 8); break;
		case SDLK_PAGEDOWN: select(selected + 8); break;
		case SDLK_HOME: select(0); break;
		case SDLK_END: select(number - 1); break;
		case SDLK_LEFT: m_Button = (m_Button + m_Buttons.size() - 1) % m_Buttons.size(); break;
		case SDLK_RIGHT: m_Button = (m_Button + 1) % m_Buttons.size(); break;
		default:
			if(key < 128 ? isalnum(key) || (!m_Search.empty() && (key == '-' || key == '_')) : key <= 0x10FFFF)
			{
				//Several letters in a short time are the beginning of the name; otherwise, it is the next one with this letter
				const unsigned int pause = 1200; //ms
				if(SDL_GetTicks() > m_SearchTime + pause) m_Search.clear();
				m_SearchTime = SDL_GetTicks();
				m_Search.push_back(key);
				if(m_Search.size() == 1 || !search(0))
				{
					m_Search.assign(1, key);
					search(1);
				}
			}
	}
	return WIDGET_REDRAW;
}

int CSelectPage::onMouseMove(int x, int y, unsigned int /*buttons*/)
{
	for(unsigned int i = 0; i < m_Buttons.size(); i++)
		if(getButton(i).contains(x - m_X, y - m_Y)) m_Button = i;
	return WIDGET_REDRAW;
}

int CSelectPage::onMouseClick(int x, int y, unsigned int buttons)
{
	if(buttons != SDL_BUTTON_LEFT) return 0;
	for(unsigned int i = 0; i < m_Buttons.size(); i++)
		if(getButton(i).contains(x - m_X, y - m_Y))
		{
			m_Button = i;
			return WIDGET_QUIT;
		}

	int line = findLine(x, y);
	if(line < 0) return 0;
	if(line == int(m_Selected) && SDL_GetTicks() < m_ChangeTime + 450) //a double click
	{
		m_Button = 0;
		return WIDGET_QUIT;
	}
	select(line);
	m_ChangeTime = SDL_GetTicks();
	return WIDGET_REDRAW;
}

int CSelectPage::onMouseWheel(int dy)
{
	select(int(m_Selected) - dy);
	return WIDGET_REDRAW;
}

int CSelectPage::onDropFile(const CString &filename)
{
	if(!m_AcceptsFiles || m_DroppedFile != "") return 0; //only the first one of several
	m_DroppedFile = filename;
	return WIDGET_QUIT;
}

int CSelectPage::onIdle()
{
	if(!isLoaded() && SDL_GetTicks() > m_ChangeTime + LOAD_DELAY)
	{
		m_Shown = m_Selected;
		m_Load(m_Shown);
	}
	return WIDGET_REDRAW;
}

int CSelectPage::onRedraw()
{
	const float u = uiUnit();
	if(m_DrawPicture) m_DrawPicture();

	enterArea();
	uiBegin();
	uiShade(0, 0, m_W, 0.16 * m_H, 0.6);
	uiShade(0, m_H, m_W, -0.30 * m_H, 0.85);

	SArea a = getList();
	float right = a.x + a.w + 12.0 * u;
	drawInfo(right, a.y, m_W - right - 14.0 * u, m_H - a.y);

	//The list
	const unsigned int visible = getNumVisible();
	if(m_Selected < m_First + 2) m_First = m_Selected > 2 ? m_Selected - 2 : 0;
	if(m_Selected + 3 > m_First + visible) m_First = m_Selected + 3 - visible;
	if(m_First + visible > m_Lines.size()) m_First = m_Lines.size() > visible ? m_Lines.size() - visible : 0;

	uiTextFit(a.x + 4.0 * u, m_H - 32.0 * u, 21.0 * u, m_Title, uiTextColor, a.w - 8.0 * u - getTitleSpace());
	uiRoundRect(a.x, a.y, a.w, a.h, 8.0 * u, uiPanelColor);
	drawAroundList();
	bool bar = m_Lines.size() > visible;
	for(unsigned int i = 0; i < visible && m_First + i < m_Lines.size(); i++)
	{
		float y = getLine(m_First + i).y + 13.0 * u, w = a.w - (bar ? 14.0 : 6.0) * u;
		bool selected = m_First + i == m_Selected;
		const EMedal medal = m_First + i < m_Medals.size() ? m_Medals[m_First + i] : eNoMedal;
		if(selected) uiRoundRect(a.x + 3.0 * u, y - 12.0 * u, w, 24.0 * u, 5.0 * u, uiAccentColor);
		uiTextFit(a.x + 11.0 * u, y, 13.5 * u, m_Lines[m_First + i], selected ? SUIColor(1, 1, 1) : uiTextColor, w - (medal == eNoMedal ? 16.0 : 38.0) * u - getMarkSpace());
		drawMedal(a.x + w - 8.0 * u, y - 2.0 * u, 13.0 * u, medal);
		drawMark(m_First + i, a.x + w - (medal == eNoMedal ? 9.0 : 28.0) * u, y);
	}
	if(bar)
	{
		float h = a.h - getHeaderHeight() - getFooterHeight() - 12.0 * u, part = std::max(24.0f * u, h * visible / m_Lines.size()), y = a.y + getFooterHeight() + 6.0 * u + (h - part) * (1.0 - float(m_First) / (m_Lines.size() - visible));
		uiRoundRect(a.x + a.w - 9.0 * u, y, 5.0 * u, part, 5.0 * u, uiDimTextColor);
	}

	for(unsigned int i = 0; i < m_Buttons.size(); i++)
	{
		SArea b = getButton(i);
		uiRoundRect(b.x, b.y, b.w, b.h, 7.0 * u, i == m_Button ? uiAccentColor : SUIColor(0.12, 0.16, 0.24, 0.92));
		uiTextFit(b.x + 0.5 * b.w, b.y + 0.5 * b.h, 14.0 * u, m_Buttons[i], uiTextColor, b.w - 12.0 * u, eUICenter);
	}
	uiHazardStripes(0, 0, m_W, 8.0 * u);
	uiEnd();
	return 0;
}

/*
----------------------------------------
   TRACK
----------------------------------------
*/

void CTrackSelect::setTracks(const std::vector<STrack> &tracks, const CString &selected)
{
	const SGroup old = m_Groups.empty() ? SGroup{eAll, "", 0} : m_Groups[m_Group];
	m_Tracks = tracks;
	findGroups();

	//The same group as before, or the one of new tracks, if the selected one is there
	m_Group = 0;
	const STrack *track = nullptr;
	for(const STrack &t : m_Tracks)
		if(t.name == selected) track = &t;
	for(unsigned int i = 0; i < m_Groups.size() && track != nullptr; i++)
	{
		const SGroup &g = m_Groups[i];
		if(isInGroup(*track, g) && (m_WantedPack == "" ? g.type == old.type && g.pack == old.pack : g.type == ePack && g.pack == m_WantedPack)) m_Group = i;
	}
	m_WantedPack = "";
	open(0);
	fillLines(selected);
}

bool CTrackSelect::isInGroup(const STrack &t, const SGroup &g)
{
	switch(g.type)
	{
		case eAll: return true;
		case eFavorites: return t.favorite;
		case eOfGame: return !t.saved;
		case eOwn: return t.saved && t.pack == "";
		case ePack: return t.pack == g.pack;
	}
	return false;
}

void CTrackSelect::findGroups()
{
	std::set<CString> packs;
	for(const STrack &t : m_Tracks)
		if(t.pack != "") packs.insert(t.pack);
	std::vector<SGroup> groups = {{eAll, "", 0}, {eFavorites, "", 0}, {eOfGame, "", 0}, {eOwn, "", 0}};
	for(const CString &p : packs) groups.push_back({ePack, p, 0});

	m_Groups.clear();
	for(SGroup &g : groups)
	{
		for(const STrack &t : m_Tracks)
			if(isInGroup(t, g)) g.number++;
		if(g.number > 0 || g.type == eAll) m_Groups.push_back(g);
	}
}

CString CTrackSelect::getSelectedTrack() const
{
	return m_Selected < m_Lines.size() ? m_Lines[m_Selected] : CString("");
}

//Shows the tracks of the group
void CTrackSelect::fillLines(const CString &selected)
{
	const bool loaded = isLoaded();
	m_Lines.clear();
	m_Medals.clear();
	m_LineTracks.clear();
	unsigned int line = 0;
	bool found = false;
	for(unsigned int i = 0; i < m_Tracks.size(); i++)
	{
		const STrack &t = m_Tracks[i];
		if(!isInGroup(t, m_Groups[m_Group])) continue;
		if(t.name == selected)
		{
			line = m_Lines.size();
			found = true;
		}
		m_Lines.push_back(t.name);
		m_Medals.push_back(t.medal);
		m_LineTracks.push_back(i);
	}
	m_Hovered = -1;
	changeLines(line, found && loaded);
}

void CTrackSelect::changeGroup(int step)
{
	const CString selected = getSelectedTrack();
	const int number = m_Groups.size();
	const SGroup wanted = m_Groups[(int(m_Group) + step + number) % number];
	findGroups(); //the favorites could have been changed
	m_Group = 0;
	for(unsigned int i = 0; i < m_Groups.size(); i++)
		if(m_Groups[i].type == wanted.type && m_Groups[i].pack == wanted.pack) m_Group = i;
	fillLines(selected);
}

void CTrackSelect::toggleFavorite(unsigned int line)
{
	if(line >= m_LineTracks.size()) return;
	STrack &t = m_Tracks[m_LineTracks[line]];
	t.favorite = !t.favorite;
	m_SetFavorite(t.name, t.favorite);

	//The track stays in the list until the user changes the group, so it's easy to undo this
	const SGroup now = m_Groups[m_Group];
	findGroups();
	int found = -1;
	for(unsigned int i = 0; i < m_Groups.size(); i++)
		if(m_Groups[i].type == now.type && m_Groups[i].pack == now.pack) found = i;
	if(found < 0)
	{
		m_Groups.insert(m_Groups.begin() + 1, {eFavorites, "", 0});
		found = 1;
	}
	m_Group = found;
}

void CTrackSelect::chooseAnyTrack()
{
	static std::mt19937 generator{std::random_device{}()};
	if(m_Lines.size() < 2) return;
	select((m_Selected + 1 + generator() % (m_Lines.size() - 1)) % m_Lines.size()); //never the same one
}

int CTrackSelect::onKeyPress(int key)
{
	switch(key)
	{
		case SDLK_TAB: changeGroup((SDL_GetModState() & KMOD_SHIFT) != 0 ? -1 : 1); return WIDGET_REDRAW;
		case SDLK_SPACE: toggleFavorite(m_Selected); return WIDGET_REDRAW;
		case SDLK_F5: chooseAnyTrack(); return WIDGET_REDRAW;
	}
	return CSelectPage::onKeyPress(key);
}

int CTrackSelect::onGamepadButton(unsigned int code)
{
	//The shoulder buttons already scroll the list
	switch((code - JOYSTICK) % JOY_NUMCODES)
	{
		case JOY_BTN + SDL_CONTROLLER_BUTTON_X: toggleFavorite(m_Selected); return WIDGET_REDRAW;
		case JOY_BTN + SDL_CONTROLLER_BUTTON_Y: chooseAnyTrack(); return WIDGET_REDRAW;
		case JOY_AXIS + 2 * SDL_CONTROLLER_AXIS_TRIGGERLEFT: changeGroup(-1); return WIDGET_REDRAW;
		case JOY_AXIS + 2 * SDL_CONTROLLER_AXIS_TRIGGERRIGHT: changeGroup(1); return WIDGET_REDRAW;
	}
	return 0;
}

int CTrackSelect::onMouseMove(int x, int y, unsigned int buttons)
{
	m_Hovered = findLine(x, y);
	return CSelectPage::onMouseMove(x, y, buttons);
}

int CTrackSelect::onMouseClick(int x, int y, unsigned int buttons)
{
	const float px = x - m_X, py = y - m_Y;
	if(buttons == SDL_BUTTON_LEFT)
	{
		if(const SArea a = getGroupBar(); a.contains(px, py))
		{
			changeGroup(px < a.x + 0.3 * a.w ? -1 : 1);
			return WIDGET_REDRAW;
		}
		if(getDice().contains(px, py))
		{
			chooseAnyTrack();
			return WIDGET_REDRAW;
		}
		const int line = findLine(x, y);
		if(line >= 0 && getStar(line).contains(px, py))
		{
			toggleFavorite(line);
			return WIDGET_REDRAW;
		}
	}
	return CSelectPage::onMouseClick(x, y, buttons);
}

float CTrackSelect::getHeaderHeight() const { return 34.0 * uiUnit(); }
float CTrackSelect::getFooterHeight() const { return 18.0 * uiUnit(); }
float CTrackSelect::getTitleSpace() const { return 32.0 * uiUnit(); }
float CTrackSelect::getMarkSpace() const { return 18.0 * uiUnit(); }

CSelectPage::SArea CTrackSelect::getGroupBar() const
{
	const float u = uiUnit();
	const SArea a = getList();
	return {a.x + 5.0f * u, a.y + a.h - 31.0f * u, a.w - 10.0f * u, 26.0f * u};
}

CSelectPage::SArea CTrackSelect::getDice() const
{
	const float u = uiUnit();
	const SArea a = getList();
	return {a.x + a.w - 27.0f * u, m_H - 45.0f * u, 26.0f * u, 26.0f * u};
}

CSelectPage::SArea CTrackSelect::getStar(unsigned int line) const
{
	//Where drawMark puts it, but a bit larger
	const float u = uiUnit();
	const SArea a = getLine(line);
	const bool medal = line < m_Medals.size() && m_Medals[line] != eNoMedal;
	const float right = a.x + a.w - (medal ? 32.0 : 10.0) * u;
	return {right - 22.0f * u, a.y, 24.0f * u, a.h};
}

void CTrackSelect::drawMark(unsigned int line, float x, float y) const
{
	const bool favorite = m_Tracks[m_LineTracks[line]].favorite;
	if(favorite) uiStar(x, y, 15.0 * uiUnit(), SUIColor(1.0, 0.82, 0.25));
	else if(line == m_Selected || int(line) == m_Hovered) uiStar(x, y, 15.0 * uiUnit(), SUIColor(1.0, 1.0, 1.0, 0.45), false);
}

void CTrackSelect::drawAroundList() const
{
	const float u = uiUnit();
	const SArea a = getGroupBar(), d = getDice(), l = getList();
	const SGroup &g = m_Groups[m_Group];
	const CString names[] = {_("All tracks"), _("Favorites"), _("Of the game"), _("Own tracks"), g.pack};
	uiRoundRect(a.x, a.y, a.w, a.h, 6.0 * u, uiControlColor);
	uiArrow(a.x + 11.0 * u, a.y + 0.5 * a.h, -9.0 * u, uiTextColor);
	uiArrow(a.x + a.w - 11.0 * u, a.y + 0.5 * a.h, 9.0 * u, uiTextColor);
	uiTextFit(a.x + 0.5 * a.w, a.y + 0.5 * a.h, 13.0 * u, names[g.type] + " (" + g.number + ")", uiTextColor, a.w - 44.0 * u, eUICenter);
	uiTextFit(l.x + 0.5 * l.w, l.y + 10.0 * u, 9.5 * u,
		theWinSystem->m_UsesGamepad ? _("LT/RT: group   X: favorite   Y: any track") : _("Tab: group   Space: favorite   F5: any track"), uiDimTextColor, l.w - 12.0 * u, eUICenter);

	//A die that shows a five
	uiRoundRect(d.x, d.y, d.w, d.h, 6.0 * u, SUIColor(0.92, 0.93, 0.95));
	for(const auto &p : {std::make_pair(0.27f, 0.27f), std::make_pair(0.73f, 0.27f), std::make_pair(0.5f, 0.5f), std::make_pair(0.27f, 0.73f), std::make_pair(0.73f, 0.73f)})
		uiRoundRect(d.x + p.first * d.w - 2.6 * u, d.y + p.second * d.h - 2.6 * u, 5.2 * u, 5.2 * u, 3.0 * u, SUIColor(0.10, 0.12, 0.18));
}

void CTrackSelect::drawInfo(float x, float y, float w, float h)
{
	const float u = uiUnit(), middle = x + 0.5 * w, top = y + h;
	CString name = m_Lines.empty() ? CString("") : m_Lines[m_Selected];
	uiTextFit(middle, top - 34.0 * u, 34.0 * u, name, SUIColor(1, 1, 1), w, eUICenter);
	if(!isLoaded()) return; //the rest is still of another track

	if(m_DrawRoute) m_DrawRoute(x, y, w, h);
	if(m_Info.time == "")
		uiTextFit(middle, top - 66.0 * u, 15.0 * u, _("No best time available"), uiDimTextColor, w, eUICenter);
	else
	{
		uiTextFit(middle, top - 68.0 * u, 22.0 * u, CString(_("Best time of all cars: ")) + m_Info.time, uiHighlightColor, w, eUICenter);
		uiTextFit(middle, top - 92.0 * u, 14.0 * u, m_Info.driver, uiTextColor, w, eUICenter);
	}
	float lines = m_Info.time == "" ? 90.0 : 118.0;
	if(m_Info.originalTime != "")
	{
		uiTextFit(middle, top - (lines - 1.0) * u, 13.0 * u, CString().format(_("Original: %s"), 250, m_Info.originalTime.c_str()), uiTextColor, w, eUICenter);
		lines += 23.0;
	}
	if(m_Info.bestMedal != eNoMedal) //the one in the list
	{
		uiTextFit(middle, top - (lines - 4.0) * u, 14.0 * u, CString().format(_("Best medal of all cars: %s"), 120, getMedalName(m_Info.bestMedal).c_str()), uiTextColor, w, eUICenter);
		lines += 23.0;
	}
	if(m_Info.medalTimes.exist())
	{
		const float boxW = std::min(w, 300.0f * u), boxH = 48.0 * u, boxY = top - (lines - 6.0) * u - boxH;
		uiRoundRect(middle - 0.5 * boxW, boxY, boxW, boxH, 6.0 * u, uiPanelColor);
		uiTextFit(middle, boxY + 35.0 * u, 13.0 * u, CString().format(_("Medals with this car: %s"), 250, m_Info.medalCar.c_str()), uiTextColor, boxW - 16.0 * u, eUICenter);
		drawMedalTimes(middle, boxY + 14.0 * u, boxW - 16.0 * u, 14.0 * u, m_Info.medalTimes, m_Info.medal);
	}

	//At the lower edge
	float size = 14.0 * u, tw = uiTextWidth(m_Info.length, size), tx = x + w;
	if(m_Info.length != "")
	{
		uiRoundRect(tx - tw - 20.0 * u, y, tw + 20.0 * u, 26.0 * u, 6.0 * u, uiPanelColor);
		uiText(tx - 10.0 * u, y + 13.0 * u, size, m_Info.length, uiTextColor, eUIRight);
		tx -= tw + 28.0 * u;
	}
	if(m_Info.ghost)
	{
		tw = uiTextWidth(_("Ghost"), size);
		uiRoundRect(tx - tw - 20.0 * u, y, tw + 20.0 * u, 26.0 * u, 6.0 * u, uiPanelColor);
		uiText(tx - 10.0 * u, y + 13.0 * u, size, _("Ghost"), SUIColor(0.60, 0.85, 1.0), eUIRight);
	}
}

/*
----------------------------------------
   CAR
----------------------------------------
*/

float CCarSelect::getSheetHeight() { return 178.0 * uiUnit(); }

void CCarSelect::drawGraph(float x, float y, float w, float h, float part) const
{
	const float u = uiUnit(), left = 34.0 * u, low = 20.0 * u, maxSpeed = 350.0, maxTime = 30.0;
	const float gx = x + left, gy = y + low, gw = w - left - 6.0 * u, gh = h - low - 20.0 * u;

	uiText(x, y + h - 8.0 * u, 11.0 * u, "km/h", uiDimTextColor);
	uiRoundRect(gx, gy, gw, gh, 3.0 * u, SUIColor(0.02, 0.05, 0.09));
	glBindTexture(GL_TEXTURE_2D, 0);
	glColor4f(0.35, 0.45, 0.58, 0.45);
	glBegin(GL_LINES);
	for(int i = 0; i <= 6; i++)
	{
		glVertex2f(gx + gw * i / 6, gy);
		glVertex2f(gx + gw * i / 6, gy + gh);
	}
	for(int v = 0; v <= maxSpeed; v += 50)
	{
		glVertex2f(gx, gy + gh * v / maxSpeed);
		glVertex2f(gx + gw, gy + gh * v / maxSpeed);
	}
	glEnd();
	for(int i = 0; i <= 6; i += 2) uiText(gx + gw * i / 6, y + 9.0 * u, 10.5 * u, CString(5 * i) + (i == 6 ? " s" : ""), uiDimTextColor, i == 6 ? eUIRight : eUICenter);
	for(int v = 100; v <= 300; v += 100) uiText(gx - 4.0 * u, gy + gh * v / maxSpeed, 10.5 * u, CString(v), uiDimTextColor, eUIRight);

	const std::vector<float> &curve = m_Performance.speed;
	unsigned int points = std::min(curve.size(), size_t(maxTime / CCarPerformance::INTERVAL) + 1) * part;
	for(int pass = 0; pass < 2; pass++)
	{
		glLineWidth((pass == 0 ? 5.0 : 2.4) * u);
		if(pass == 0) glColor4f(0.16, 0.50, 0.95, 0.35);
		else glColor4f(1.0, 0.85, 0.20, 1.0);
		glBindTexture(GL_TEXTURE_2D, 0);
		glBegin(GL_LINE_STRIP);
		for(unsigned int i = 0; i < points; i++)
			glVertex2f(gx + gw * i * CCarPerformance::INTERVAL / maxTime, gy + gh * std::min(1.0f, 3.6f * curve[i] / maxSpeed));
		glEnd();
	}
	glLineWidth(1.0);
}

void CCarSelect::drawInfo(float x, float y, float w, float /*h*/)
{
	const float u = uiUnit(), sheet = getSheetHeight();
	if(m_Lines.empty()) return;
	if(m_PerformanceOf != int(m_Selected))
	{
		m_PerformanceOf = m_Selected;
		m_Performance = m_GetPerformance(m_Selected);
		m_StartTime = SDL_GetTicks();
	}
	float part = std::min(1.0, 0.001 * (SDL_GetTicks() - m_StartTime) / 0.7);

	uiRoundRect(x, y, w, sheet, 8.0 * u, SUIColor(0.03, 0.06, 0.11, 0.90));
	uiHazardStripes(x + 10.0 * u, y + sheet - 6.0 * u, w - 20.0 * u, 4.0 * u);
	const float graph = 0.44 * w;
	drawGraph(x + 12.0 * u, y + 8.0 * u, graph, sheet - 20.0 * u, part);

	const float left = x + graph + 32.0 * u, room = x + w - left - 14.0 * u;
	uiTextFit(left, y + sheet - 28.0 * u, 20.0 * u, m_Lines[m_Selected], SUIColor(1, 1, 1), room);

	const CCarPerformance &p = m_Performance;
	const char *drive[] = {_("Rear wheels"), _("Front wheels"), _("All wheels")};
	std::vector<std::pair<CString, CString>> rows = {
		{_("Power"), CString().format(_("%.0f hp"), 40, p.power / 735.5)},
		{_("Weight"), CString().format("%.0f kg", 40, p.mass)},
		{_("Drive"), drive[p.drive]},
		{"0-100 km/h", p.time100 > 0.0 ? CString().format("%.1f s", 40, p.time100) : CString("-")},
		{_("Top speed"), CString().format("%.0f km/h", 40, 3.6 * p.topSpeed)}};
	for(unsigned int i = 0; i < rows.size(); i++)
	{
		float ry = y + sheet - (54.0 + 23.5 * i) * u;
		uiTextFit(left, ry, 13.5 * u, rows[i].first, uiDimTextColor, 0.5 * room);
		uiTextFit(left + room, ry, 14.0 * u, rows[i].second, uiTextColor, 0.48 * room, eUIRight);
	}
}
