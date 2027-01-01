/***************************************************************************
                          tileselect.cpp  -  A tile selection widget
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
#include <algorithm>
#include <set>
#include "usgl.h"
#include "SDL.h"

#include "trackdocument.h"
#include "winsystem.h"

#include "replaceaction.h"

#include "tileselect.h"
#include "tilegroups.h"
#include "uidraw.h"

#define SCROLLBAR_WIDTH 20

CTileSelect::CTileSelect()
{
	m_RenderWidget = new CObjectViewWidget(theTrackDocument->m_DataManager);
	m_Selection = 1;
}


CTileSelect::~CTileSelect()
{
	delete m_RenderWidget;
}

//The numbers of the tiles depend on the track, so they are sorted by their files
void CTileSelect::updateCells()
{
	const CTEManager *manager = theTrackDocument->m_DataManager;
	struct STile
	{
		STilePlace place;
		CString file;
		unsigned int id;
	};
	std::vector<STile> tiles;
	std::set<CString> known;
	for(unsigned int i = 1; i < manager->getNumObjects(CDataObject::eTileModel); i++) //0 = delete
	{
		//Some tracks have the same tile twice
		const CString file = manager->getTile(i)->getFilename();
		if(file.right(5) == ".conf" && !known.insert(file).second) continue;
		tiles.push_back({getTilePlace(file), file, i});
	}
	std::sort(tiles.begin(), tiles.end(), [](const STile &a, const STile &b)
		{
			if(a.place < b.place) return true;
			if(b.place < a.place) return false;
			//Without the extension, "corner" comes before "corner-dirt"
			const CString nameA = a.file.mid(0, a.file.length() - 5), nameB = b.file.mid(0, b.file.length() - 5);
			return nameA == nameB ? a.id < b.id : nameA < nameB; });

	m_Cells.clear();
	m_Headings.clear();
	const int size = getCellSize(), cols = getColumns();
	int y = 0, col = 0;
	for(const STile &t : tiles)
	{
		if(m_Headings.empty() || m_Headings.back().group != t.place.group)
		{
			if(col > 0) y += size;
			col = 0;
			m_Headings.push_back({t.place.group, y});
			y += getHeadingHeight();
		}
		m_Cells.push_back({t.id, col * size, y});
		col++;
		if(col < cols) continue;
		col = 0;
		y += size;
	}
	m_RequestH = col > 0 ? y + size : y;
}

void CTileSelect::selectFile(const CString &file)
{
	const CTEManager *manager = theTrackDocument->m_DataManager;
	for(unsigned int i = 1; i < manager->getNumObjects(CDataObject::eTileModel); i++)
	{
		if(manager->getTile(i)->getFilename() != file) continue;
		m_Selection = i;
		updateCells();
		showSelection();
		return;
	}
}

void CTileSelect::selectNext(int step)
{
	updateCells();
	if(m_Cells.empty()) return;
	const int number = m_Cells.size();
	int current = 0;
	for(int i = 0; i < number; i++)
		if(m_Cells[i].tile == m_Selection) current = i;
	m_Selection = m_Cells[(current + step + number) % number].tile;
	showSelection();
}

unsigned int CTileSelect::getTileAt(int x, int y) const
{
	if(!isInWidget(x, y) || isInScrollbar(x, y)) return 0;
	x -= m_X;
	y = m_H - (y - m_Y) + m_ScrollPosition;
	const int size = getCellSize();
	for(const SCell &c : m_Cells)
		if(x >= c.x && x < c.x + size && y >= c.y && y < c.y + size) return c.tile;
	return 0;
}

int CTileSelect::onMouseClick(int x, int y, unsigned int /*buttons*/)
{
	const unsigned int tile = getTileAt(x, y);
	if(tile == 0) return 0;
	m_Selection = tile;
	return WIDGET_REDRAW | WIDGET_QUIT;
}

int CTileSelect::onMouseMove(int x, int y, unsigned int buttons)
{
	//Scrollbar handling
	if(isInScrollbar(x, y))
	{
		if(handleScrollbarMove(x, y, buttons))
			return WIDGET_REDRAW;

		return 0;
	}

	return 0;
}

int CTileSelect::onIdle()
{
	return m_RenderWidget->onIdle();
}

int CTileSelect::onRedraw()
{
	updateCells();
	m_ScrollPosition = std::max(0, std::min(int(m_ScrollPosition), m_RequestH - m_H));

	const float u = uiUnit();
	enterArea();
	uiBegin();
	uiRoundRect(0, 0, m_W, m_H, 0, SUIColor(0.02, 0.04, 0.08));
	for(const SHeading &heading : m_Headings)
	{
		const int h = getHeadingHeight(), y = m_H - (heading.y - m_ScrollPosition) - h;
		if(y > m_H || y < -h) continue;
		uiRoundRect(0, y, m_W - SCROLLBAR_WIDTH, h, 0, uiControlColor);
		uiTextFit(6.0 * u, y + 0.5 * h, 11.0 * u, getTileGroupName(heading.group), uiTextColor, m_W - SCROLLBAR_WIDTH - 12.0 * u);
	}
	uiEnd();

	const CTEManager *manager = theTrackDocument->m_DataManager;
	if(m_Selection >= manager->getNumObjects(CDataObject::eTileModel)) m_Selection = 1;

	int ret = 0;
	const int size = getCellSize();
	for(const SCell &cell : m_Cells)
	{
		const int x = cell.x;
		int y = cell.y - m_ScrollPosition, h = size;
		if(y <= -size || y >= m_H) continue;
		if(y < 0)
		{
			h = size + y;
			y = 0;
		}
		if(y + h > m_H) h = m_H - y;

		m_RenderWidget->onResize(m_X + x, m_Y + m_H - y - h, size, h);

		const CDataObject *tile = manager->getTile(cell.tile);
		m_RenderWidget->m_ObjectViewer.m_Objects.clear();
		m_RenderWidget->m_ObjectViewer.addObject(tile->getFilename(), tile->getParamList(),
			CVector(0, 0, 0), CMatrix(), false, CDataObject::eTileModel);

		glPushMatrix();
		ret |= m_RenderWidget->onRedraw();
		glPopMatrix();

		const int key = getKeyOfTile(tile->getFilename());
		const float badge = 15.0 * u;
		if(key >= 0 && cell.y >= m_ScrollPosition && h >= badge + 4.0 * u)
		{
			glScissor(m_X, m_Y, m_W, m_H);
			const float bx = x + size - badge - 3.0 * u, by = m_H - y - badge - 3.0 * u;
			uiBegin();
			uiRoundRect(bx, by, badge, badge, 3.0 * u, uiControlColor);
			uiText(bx + 0.5 * badge, by + 0.5 * badge, 10.0 * u, CString(key), uiTextColor, eUICenter);
			uiEnd();
		}

		if(cell.tile == m_Selection)
		{
			//Selection rectangle
			glColor3f(uiHighlightColor.r, uiHighlightColor.g, uiHighlightColor.b);
			glBindTexture(GL_TEXTURE_2D, 0); //no texture
			glLineWidth(3.0);
			glBegin(GL_LINE_LOOP);
			glVertex2f(x + 2, m_H - y - h + 2);
			glVertex2f(x + 2, m_H - y - 2);
			glVertex2f(x + size - 2, m_H - y - 2);
			glVertex2f(x + size - 2, m_H - y - h + 2);
			glEnd();
			glLineWidth(1.0);
			glColor3f(1, 1, 1);
		}
	}

	glScissor(m_X, m_Y, m_W, m_H); //reset scissor to current widget

	drawScrollbar();

	return ret;
}

int CTileSelect::getCellSize() const
{
	return int(54.0 * uiUnit());
}

int CTileSelect::getHeadingHeight() const
{
	return int(20.0 * uiUnit());
}

int CTileSelect::getColumns() const
{
	int ret = (m_W - SCROLLBAR_WIDTH) / getCellSize();
	return ret < 1 ? 1 : ret;
}

int CTileSelect::onMouseWheel(int dy)
{
	m_ScrollPosition -= dy * getCellSize();
	if(m_ScrollPosition > m_RequestH - m_H) m_ScrollPosition = m_RequestH - m_H;
	if(m_ScrollPosition < 0) m_ScrollPosition = 0;
	return WIDGET_REDRAW;
}

void CTileSelect::showSelection()
{
	if(m_H <= 0) return; //not on the screen yet
	const int size = getCellSize();
	for(const SCell &c : m_Cells)
	{
		if(c.tile != m_Selection) continue;
		if(c.y < m_ScrollPosition) m_ScrollPosition = std::max(0, c.y - getHeadingHeight());
		if(c.y + size > m_ScrollPosition + m_H) m_ScrollPosition = c.y + size - m_H;
	}
}
