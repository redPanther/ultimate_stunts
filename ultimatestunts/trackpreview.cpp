/***************************************************************************
                          trackpreview.cpp  -  Shows the map and the best time of a track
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


#include "usgl.h"

#include "translate.h"

#include "datafile.h"
#include "handling.h"
#include "hiscorefile.h"
#include "trackimport.h"
#include "trackpreview.h"
#include "uidraw.h"
#include "usmacros.h"

void CTrackPreview::setTrack(const CString &filename)
{
	m_Filename = filename;
	load();
}

void CTrackPreview::load()
{
	m_Routes.clear();
	m_BestTime = m_BestDriver = m_OriginalTime = "";
	m_HasGhost = false;
	if(!dataFileExists(m_Filename)) return;

	//The routes are the last section of the file
	std::vector<CString> section;
	{
		CDataFile f(m_Filename);
		bool inside = false;
		for(int empty = 0; empty < 100;)
		{
			CString line = f.readl();
			empty = (line == "" || line == "\n") ? empty + 1 : 0; //also at the end of the file
			if(line == "BEGIN")
			{
				section.clear();
				inside = true;
			}
			else if(line == "END") inside = false;
			else if(inside) section.push_back(line);
		}
	}
	m_Routes.resize(1);
	for(const CString &line : section)
	{
		int pos = line.inStr(':');
		if(pos <= 0 || line[0] == '#') continue;
		CVector v = line.mid(0, pos).toVector();
		m_Routes.back().push_back({v.x, v.z, v.y});
		if(line.mid(pos + 1).toLower().inStr("end") >= 0) m_Routes.resize(m_Routes.size() + 1);
	}

	CHiscore hiscore = CHiscoreFile(m_Filename, SHandling::fromConfig().getFileSuffix(), m_StuntPoints).getEntries();
	if(hiscore.size() > 0)
	{
		m_BestTime = m_StuntPoints ? CString().format(_("%d points"), 60, int(hiscore[0].time)) : CString().fromTime(hiscore[0].time);
		m_BestDriver = hiscore[0].name + ", " + hiscore[0].carname;
	}
	if(dataFileExists(m_Filename.mid(0, m_Filename.length() - 6) + ORIGINAL_TIMES ".high", true))
	{
		const CHiscore original = CHiscoreFile(m_Filename, ORIGINAL_TIMES).getEntries();
		if(!original.empty())
		{
			const float rounding = 0.002; //fromTime cuts the rest off
			m_OriginalTime = CString().fromTime(original[0].time + rounding) + " (" + original[0].name + (original[0].carname == "" ? CString("") : ", " + original[0].carname) + ")";
		}
	}
	m_HasGhost = dataFileExists(m_Filename.mid(0, m_Filename.inStr(".track")) +
		SHandling::fromConfig().getFileSuffix() + ".ghost");
}

int CTrackPreview::onRedraw()
{
	if(m_Menu != nullptr && m_Menu->m_Selected < m_Menu->m_Lines.size())
	{
		CString filename = "tracks/" + m_Menu->m_Lines[m_Menu->m_Selected];
		if(filename != m_Filename) setTrack(filename);
	}

	enterArea();
	uiBegin();
	uiRoundRect(0, 0, m_W, m_H, 8.0 * uiUnit(), uiPanelColor);
	draw(0, 0, m_W, m_H);
	uiEnd();
	return 0;
}

void CTrackPreview::drawRoute(float x, float y, float w, float h) const
{
	float u = uiUnit(), margin = 14.0 * u;
	float minX = 1e6, maxX = -1e6, minZ = 1e6, maxZ = -1e6;
	for(const auto &route : m_Routes)
		for(const SPoint &p : route)
		{
			if(p.x < minX) minX = p.x;
			if(p.x > maxX) maxX = p.x;
			if(p.z < minZ) minZ = p.z;
			if(p.z > maxZ) maxZ = p.z;
		}
	if(maxX >= minX)
	{
		float mapW = w - 2.0 * margin, mapH = h - 2.0 * margin;
		float sizeX = maxX - minX + 0.5, sizeZ = maxZ - minZ + 0.5;
		float scale = mapW / sizeX < mapH / sizeZ ? mapW / sizeX : mapH / sizeZ;
		if(scale > 40.0 * u) scale = 40.0 * u;
		float cx = x + 0.5 * w, cy = y + margin + 0.5 * mapH;

		//First a wide dark line, and then the road
		glBindTexture(GL_TEXTURE_2D, 0); //no texture
		glEnable(GL_LINE_SMOOTH);
		for(int pass = 0; pass < 2; pass++)
		{
			glLineWidth((pass == 0 ? 7.0 : 2.5) * u);
			for(unsigned int r = 0; r < m_Routes.size(); r++)
			{
				if(pass == 0) glColor4f(0.10, 0.22, 0.42, 0.8);
				else if(r == 0) glColor4f(0.75, 0.88, 1.0, 1.0);
				else glColor4f(0.40, 0.55, 0.75, 1.0); //another way
				glBegin(GL_LINE_STRIP);
				for(const SPoint &p : m_Routes[r])
					glVertex2f(cx + scale * (p.x - 0.5 * (minX + maxX)), cy - scale * (p.z - 0.5 * (minZ + maxZ)));
				glEnd();
			}
		}
		glLineWidth(1.0);
		glDisable(GL_LINE_SMOOTH);

		if(!m_Routes[0].empty())
		{
			const SPoint &p = m_Routes[0][0];
			float dot = 10.0 * u;
			uiRoundRect(cx + scale * (p.x - 0.5 * (minX + maxX)) - 0.5 * dot, cy - scale * (p.z - 0.5 * (minZ + maxZ)) - 0.5 * dot,
				dot, dot, dot, uiHighlightColor);
		}
	}
}

CString CTrackPreview::getLength() const
{
	if(m_Routes.empty() || m_Routes[0].size() < 2) return "";
	return CString().format(_("Length: %.1f km"), 80, TILESIZE * (m_Routes[0].size() - 1) / 1000.0);
}

void CTrackPreview::draw(float x, float y, float w, float h)
{
	float u = uiUnit(), margin = 14.0 * u, textHeight = 74.0 * u;
	drawRoute(x, y + textHeight, w, h - textHeight);

	CString name = m_Filename.mid(7, m_Filename.length() - 13); //without tracks/ and .track
	uiTextFit(x + 0.5 * w, y + 62.0 * u, 16.0 * u, name, uiTextColor, 0.94 * w, eUICenter);

	uiTextFit(x + 0.5 * w, y + 44.0 * u, 11.0 * u, getLength(), uiDimTextColor, 0.94 * w, eUICenter);

	if(m_BestTime == "")
		uiTextFit(x + 0.5 * w, y + 28.0 * u, 11.0 * u, m_StuntPoints ? _("No best result available") : _("No best time available"), uiDimTextColor, 0.94 * w, eUICenter);
	else
	{
		uiTextFit(x + 0.5 * w, y + 28.0 * u, 11.0 * u, CString(m_StuntPoints ? _("Best result: ") : _("Best time: ")) + m_BestTime, uiTextColor, 0.94 * w, eUICenter);
		CString driver = m_BestDriver;
		while(driver.length() > 4 && uiTextWidth(driver, 10.0 * u) > w - margin) driver = driver.mid(0, driver.length() - 1);
		uiTextFit(x + 0.5 * w, y + 13.0 * u, 10.0 * u, driver, uiDimTextColor, 0.94 * w, eUICenter);
	}
	if(m_HasGhost)
		uiText(x + w - margin, y + h - 14.0 * u, 10.0 * u, _("Ghost"), uiHighlightColor, eUIRight);
}
