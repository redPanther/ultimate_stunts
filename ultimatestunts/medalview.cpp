/***************************************************************************
                          medalview.cpp  -  Medals in the menus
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

#include <cmath>

#include "medalview.h"
#include "translate.h"

CString getMedalName(EMedal medal)
{
	switch(medal)
	{
		case eGoldMedal: return _("Gold");
		case eSilverMedal: return _("Silver");
		case eBronzeMedal: return _("Bronze");
		default: return "";
	}
}

CString getMedalTime(const SMedalTimes &times, EMedal medal)
{
	return CString().fromTime(times.getTime(medal) + 0.002); //it cuts the third decimal off
}

SUIColor getMedalColor(EMedal medal, float alpha)
{
	if(medal == eGoldMedal) return SUIColor(1.0, 0.80, 0.20, alpha);
	if(medal == eSilverMedal) return SUIColor(0.82, 0.86, 0.92, alpha);
	return SUIColor(0.86, 0.54, 0.30, alpha);
}

void drawMedal(float x, float y, float size, EMedal medal, float alpha)
{
	if(medal != eNoMedal) uiMedal(x, y, size, getMedalColor(medal, alpha));
}

void drawMedalTimes(float x, float y, float w, float size, const SMedalTimes &times, EMedal won)
{
	if(!times.exist()) return;
	const EMedal medals[] = {eGoldMedal, eSilverMedal, eBronzeMedal};
	const float gap = 0.5 * size;
	float width = 0.0;
	for(EMedal m : medals) width += size + gap + uiTextWidth(getMedalTime(times, m), size) + 2.0 * gap;
	width -= 2.0 * gap;
	if(width > w)
	{
		if(size > 4.0) drawMedalTimes(x, y, w, 0.98 * size * w / width, times, won);
		return;
	}
	x -= 0.5 * width;
	for(EMedal m : medals)
	{
		drawMedal(x + 0.5 * size, y - 0.15 * size, 0.85 * size, m, m <= won ? 1.0 : 0.3);
		x += size + gap;
		const CString text = getMedalTime(times, m);
		uiText(x, y, size, text, m <= won ? uiTextColor : uiDimTextColor);
		x += uiTextWidth(text, size) + 2.0 * gap;
	}
}

int CMedalPanel::onRedraw()
{
	enterArea();
	if(!m_Times.exist()) return 0;

	const float u = uiUnit(), w = m_W, h = m_H;
	uiBegin();
	uiRoundRect(0, 0, w, h, 8.0 * u, uiPanelColor);

	const float size = 0.36 * h, line = 0.55 * h;
	const float left = m_Medal == eNoMedal ? 0.0 : 1.7 * size;
	if(m_Medal != eNoMedal) drawMedal(0.95 * size, line - 0.12 * size, size, m_Medal);
	const float middle = left + 0.5 * (w - left), room = w - left - 16.0 * u;

	CString title, text;
	if(m_Medal != eNoMedal) title = CString().format(_("Medal: %s"), 80, getMedalName(m_Medal).c_str());
	else title = m_Time >= 0.0 ? _("No medal this time") : _("Medals");
	if(m_Medal == eGoldMedal) text = _("Better than the best computer driver!");
	else
	{
		const EMedal next = EMedal(m_Medal + 1);
		//Both without the third decimal, as they are shown
		const float missing = 0.01 * (floorf(100.0 * m_Time + 0.01) - floorf(100.0 * m_Times.getTime(next) + 0.2));
		if(m_Time >= 0.0) text = CString().format(_("%s: %.2f s missing"), 120, getMedalName(next).c_str(), missing);
		else text = CString().format(_("%s: %s or faster"), 120, getMedalName(next).c_str(), getMedalTime(m_Times, next).c_str());
	}
	uiTextFit(0.5 * w, 0.90 * h, 13.0 * u, CString().format(_("Medals with this car: %s"), 250, m_Car.c_str()), uiTextColor, w - 24.0 * u, eUICenter);
	uiTextFit(middle, line + 0.11 * h, 21.0 * u, title, m_Medal != eNoMedal ? getMedalColor(m_Medal) : uiTextColor, room, eUICenter);
	uiTextFit(middle, line - 0.11 * h, 14.0 * u, text, uiTextColor, room, eUICenter);
	drawMedalTimes(0.5 * w, 0.14 * h, w - 24.0 * u, 13.0 * u, m_Times, m_Best);
	uiEnd();
	return 0;
}

int CRaceSummary::onRedraw()
{
	if(!m_Visible) return 0;
	enterArea();
	uiBegin();
	const float u = uiUnit(), w = m_W, h = m_H;
	auto speed = [](float v) { return CString().format("%.0f km/h", 40, 3.6 * v); };
	const std::vector<std::pair<CString, CString>> values = {
		{_("Average speed"), speed(m_Result.averageSpeed)}, {_("Top speed"), speed(m_Result.topSpeed)},
		{_("Impact speed"), m_Result.crashed ? speed(m_Result.impactSpeed) : CString("-")}, {_("Jumps"), CString(int(m_Result.numJumps))}};
	const float width = w / values.size();
	for(unsigned int i = 0; i < values.size(); i++)
	{
		const float x = (i + 0.5) * width;
		uiTextFit(x, 0.72 * h, 11.0 * u, values[i].first, uiDimTextColor, 0.94 * width, eUICenter);
		uiTextFit(x, 0.30 * h, 15.0 * u, values[i].second, uiTextColor, 0.94 * width, eUICenter);
	}
	uiEnd();
	return 0;
}
