/***************************************************************************
                          replaceactionwidget.cpp  -  Widget interface for CReplaceAction
                             -------------------
    begin                : zo jul 15 2007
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
#include <cstdio>
#include "usgl.h"
#include "SDL.h"

#include "translate.h"

#include "trackdocument.h"
#include "winsystem.h"

#include "replaceactionwidget.h"

#include "replaceaction.h"
#include "routetracker.h"
#include "terrain.h"
#include "datafile.h"
#include "lconfig.h"

CReplaceActionWidget::CReplaceActionWidget()
{
	m_TileSelect.m_Xrel = 0.0;
	m_TileSelect.m_Yrel = 0.22;
	m_TileSelect.m_Wrel = 1.0;
	m_TileSelect.m_Hrel = 0.78;

	m_IconBar.m_Xrel = 0.0;
	m_IconBar.m_Yrel = 0.0;
	m_IconBar.m_Wrel = 1.0;
	m_IconBar.m_Hrel = 0.11;
	m_IconBar.m_ShowLabels = true;
	m_IconBar.addIcon(CIconList::eRotateTile, 0.1, _("Rotate"), _("Rotate"));
	m_IconBar.addIcon(CIconList::eCombineTiles, 1.1, _("Combine"), _("Combine"));
	m_IconBar.addIcon(CIconList::eOK, 1.1, _("Apply"), _("Apply"));
	m_IconBar.addIcon(CIconList::eDelete, 1.1, _("Delete"), _("Delete"));

	m_LandBar.m_Xrel = 0.0;
	m_LandBar.m_Yrel = 0.11;
	m_LandBar.m_Wrel = 1.0;
	m_LandBar.m_Hrel = 0.11;
	m_LandBar.m_ShowLabels = true;
	m_LandBar.addIcon(CIconList::eRaise, 0.1, _("Raise the land (Shift + Page up)"), _("Raise"));
	m_LandBar.addIcon(CIconList::eLower, 1.1, _("Lower the land (Shift + Page down)"), _("Lower"));

	CReplaceAction *ra = new CReplaceAction;
	ra->m_Tile.m_Model = 1;
	ra->m_Tile.m_Z = 0;
	ra->m_Tile.m_R = 0;
	m_Action = ra;
}


CReplaceActionWidget::~CReplaceActionWidget()
{
	delete m_Action;
}

void CReplaceActionWidget::rotate()
{
	CReplaceAction *ra = (CReplaceAction *)m_Action;
	ra->m_Tile.m_R++;
	if(ra->m_Tile.m_R > 3)
		ra->m_Tile.m_R = 0;

	theTrackDocument->setNewAction(ra);
}

void CReplaceActionWidget::autoRotate()
{
	if(!m_AutoRotate) return;
	CReplaceAction *ra = (CReplaceAction *)m_Action;
	STile tile = ra->m_Tile;
	tile.m_Z = theTrackDocument->getCursorY();
	const int rotation = CRouteTracker(theTrackDocument->getCurrentTrack())
							 .findRotation(tile, theTrackDocument->getCursorX(), theTrackDocument->getCursorZ());
	if(rotation == ra->m_Tile.m_R) return;
	ra->m_Tile.m_R = rotation;
	theTrackDocument->setNewAction(ra);
}

void CReplaceActionWidget::selectTile(const CString &file)
{
	m_TileSelect.selectFile(file);
	((CReplaceAction *)m_Action)->m_Tile.m_Model = m_TileSelect.getSelection();
	theTrackDocument->setNewAction(m_Action);
	autoRotate();
}

void CReplaceActionWidget::changeLand(int step)
{
	const int x = theTrackDocument->getCursorX(), z = theTrackDocument->getCursorZ();
	int height = theTrackDocument->getCursorY();
	bool tooDeep = false;
	const CTerrainAction action(x, z, height, step);
	CEditTrack copy = *theTrackDocument->getCurrentTrack();
	if(!changeTerrain(copy, *theTrackDocument->m_DataManager, x, z, step, height, &tooDeep))
	{
		m_Message = tooDeep ? _("Not possible: this would be deeper than the water") :
							  _("Not possible: only grass, shores and straight roads can become slopes");
		return;
	}
	theTrackDocument->setNewAction(&action);
	theTrackDocument->commitAction();
	theTrackDocument->moveCursor(x, height, z);
	theTrackDocument->setNewAction(m_Action);
	autoRotate();
}

void CReplaceActionWidget::insert()
{
	CReplaceAction *ra = (CReplaceAction *)m_Action;

	//Change tile insert mode
	ra->m_ClearTile = false;
	theTrackDocument->setNewAction(ra);
	theTrackDocument->commitAction(); //immediately do it

	ra->m_ClearTile = true;
	theTrackDocument->setNewAction(ra);
}

void CReplaceActionWidget::apply()
{
	theTrackDocument->commitAction();
}

void CReplaceActionWidget::del()
{
	CReplaceAction *ra = (CReplaceAction *)m_Action;

	//Change tile model
	int oldModel = ra->m_Tile.m_Model;

	ra->m_Tile.m_Model = 0; //0 = delete
	theTrackDocument->setNewAction(ra);

	theTrackDocument->applyAction();
	theTrackDocument->commitAction(); //immediately do it

	ra->m_Tile.m_Model = oldModel;
	theTrackDocument->setNewAction(ra);
}

int CReplaceActionWidget::onKeyPress(int key)
{
	SDL_Keymod modState = SDL_GetModState();

	CReplaceAction *ra = (CReplaceAction *)m_Action;
	m_Message = "";

	switch(key)
	{
		case SDLK_PAGEUP:
		case SDLK_PAGEDOWN:
			if(!(modState & KMOD_SHIFT)) return 0; //moves the cursor
			changeLand(key == SDLK_PAGEUP ? 1 : -1);
			return WIDGET_REDRAW;
		case SDLK_RETURN:
			apply();
			return WIDGET_REDRAW;
		case 'r':
			rotate();
			return WIDGET_REDRAW;
		case 'a':
			m_AutoRotate = !m_AutoRotate;
			autoRotate();
			return WIDGET_REDRAW;
		case SDLK_TAB:
			//Change tile model
			m_TileSelect.selectNext(modState & KMOD_SHIFT ? -1 : 1);
			ra->m_Tile.m_Model = m_TileSelect.getSelection();
			theTrackDocument->setNewAction(ra);
			autoRotate();
			return WIDGET_REDRAW;
		case SDLK_DELETE:
			del();
			return WIDGET_REDRAW;
		case SDLK_INSERT:
			insert();
			return WIDGET_REDRAW;
	}

	return 0;
}

int CReplaceActionWidget::onMouseClick(int x, int y, unsigned int buttons)
{
	CReplaceAction *ra = (CReplaceAction *)m_Action;

	m_Message = "";
	int ret = 0;
	if(m_LandBar.isInWidget(x, y))
	{
		m_LandBar.onMouseClick(x, y, buttons);
		if(m_LandBar.m_Selected == CIconList::eRaise) changeLand(1);
		if(m_LandBar.m_Selected == CIconList::eLower) changeLand(-1);
		ret = WIDGET_REDRAW;
	}
	else if(m_TileSelect.isInWidget(x, y))
	{
		if(m_TileSelect.onMouseClick(x, y, buttons) && WIDGET_QUIT)
		{
			ra->m_Tile.m_Model = m_TileSelect.getSelection();
			theTrackDocument->setNewAction(ra);
			autoRotate();
		}
		ret = WIDGET_REDRAW;
	}
	else if(m_IconBar.isInWidget(x, y))
	{
		if(m_IconBar.onMouseClick(x, y, buttons) && WIDGET_QUIT)
		{
			switch(m_IconBar.m_Selected)
			{
				case CIconList::eRotateTile:
					rotate();
					break;
				case CIconList::eCombineTiles:
					insert();
					break;
				case CIconList::eOK:
					apply();
					break;
				case CIconList::eDelete:
					del();
					break;
				default:
					break;
			}
		}

		ret = WIDGET_REDRAW;
	}

	return ret;
}

int CReplaceActionWidget::onMouseMove(int x, int y, unsigned int buttons)
{
	int ret = 0;
	if(m_TileSelect.isInWidget(x, y))
	{
		ret = m_TileSelect.onMouseMove(x, y, buttons);
	}
	else if(m_IconBar.isInWidget(x, y))
	{
		ret = m_IconBar.onMouseMove(x, y, buttons);
	}
	else if(m_LandBar.isInWidget(x, y))
	{
		ret = m_LandBar.onMouseMove(x, y, buttons);
	}

	return ret;
}

int CReplaceActionWidget::onResize(int x, int y, int w, int h)
{
	CWidget::onResize(x, y, w, h);
	return m_TileSelect.onResize(
			   int(x + m_TileSelect.m_Xrel * w),
			   int(y + m_TileSelect.m_Yrel * h),
			   int(m_TileSelect.m_Wrel * w),
			   int(m_TileSelect.m_Hrel * h)) |
		m_IconBar.onResize(
			int(x + m_IconBar.m_Xrel * w),
			int(y + m_IconBar.m_Yrel * h),
			int(m_IconBar.m_Wrel * w),
			int(m_IconBar.m_Hrel * h)) |
		m_LandBar.onResize(
			int(x + m_LandBar.m_Xrel * w),
			int(y + m_LandBar.m_Yrel * h),
			int(m_LandBar.m_Wrel * w),
			int(m_LandBar.m_Hrel * h));
}

int CReplaceActionWidget::onIdle()
{
	return m_TileSelect.onIdle() | m_IconBar.onIdle();
}

int CReplaceActionWidget::onRedraw()
{
	int ret = m_TileSelect.onRedraw() | m_IconBar.onRedraw() | m_LandBar.onRedraw();

	//Selection could be changed e.g. when a different track has been loaded
	//  between two redraws

	CReplaceAction *ra = (CReplaceAction *)m_Action;
	if(int(m_TileSelect.getSelection()) != ra->m_Tile.m_Model)
	{
		ra->m_Tile.m_Model = m_TileSelect.getSelection();
		theTrackDocument->setNewAction(ra);
	}

	return ret;
}


CString CReplaceActionWidget::getDescription(int x, int y) const
{
	for(const CIconBar *bar : {&m_IconBar, &m_LandBar})
		if(bar->isInWidget(x, y) && bar->m_Selected != CIconList::eNone) return bar->m_Description;

	unsigned int tile = m_TileSelect.getTileAt(x, y);
	if(tile == 0) tile = m_TileSelect.getSelection();
	const CTEManager *manager = theTrackDocument->m_DataManager;
	if(tile >= manager->getNumObjects(CDataObject::eTileModel)) return "";
	CDataFile file(manager->getTile(tile)->getFilename());
	CLConfig conf(file.useExtern());
	CString ret = conf.getValue("description", "text");
	return ret == "" ? manager->getTile(tile)->getFilename() : CString(_(ret.c_str()));
}
