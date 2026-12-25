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

void drawMedal(float x, float y, float size, EMedal medal, float alpha)
{
	if(medal == eGoldMedal) uiMedal(x, y, size, SUIColor(1.0, 0.80, 0.20, alpha));
	if(medal == eSilverMedal) uiMedal(x, y, size, SUIColor(0.82, 0.86, 0.92, alpha));
	if(medal == eBronzeMedal) uiMedal(x, y, size, SUIColor(0.86, 0.54, 0.30, alpha));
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

	const float size = 0.40 * h, line = 0.62 * h;
	const float left = m_Medal == eNoMedal ? 0.0 : 1.7 * size;
	if(m_Medal != eNoMedal) drawMedal(0.95 * size, line - 0.12 * size, size, m_Medal);
	const float middle = left + 0.5 * (w - left), room = w - left - 16.0 * u;

	CString title, text;
	if(m_Medal != eNoMedal) title = CString().format(_("Medal: %s"), 80, getMedalName(m_Medal).c_str());
	else title = m_Finished ? _("No medal this time") : _("Medals");
	if(m_Medal == eGoldMedal) text = _("Better than the best computer driver!");
	else text = CString().format(_("%s: %s or faster"), 120, getMedalName(EMedal(m_Medal + 1)).c_str(), getMedalTime(m_Times, EMedal(m_Medal + 1)).c_str());
	uiTextFit(middle, line + 0.12 * h, 21.0 * u, title, m_Medal != eNoMedal ? uiHighlightColor : uiTextColor, room, eUICenter);
	uiTextFit(middle, line - 0.12 * h, 14.0 * u, text, uiTextColor, room, eUICenter);
	drawMedalTimes(0.5 * w, 0.16 * h, w - 24.0 * u, 13.0 * u, m_Times, m_Best);
	uiEnd();
	return 0;
}
