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
#include "tilegroups.h"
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
	m_IconBar.addIcon(CIconList::eRotateTile, 0.1, _("Rotate the tile (R)"), _("Rotate"));
	m_IconBar.addIcon(CIconList::eCombineTiles, 1.1, _("Click in the view to add the tile to what is there (Insert)"), _("Combine"));
	m_IconBar.addIcon(CIconList::eOK, 1.1, _("Click in the view to place the tile (Enter)"), _("Place"));
	m_IconBar.addIcon(CIconList::eDelete, 1.1, _("Click in the view to delete something (X)"), _("Delete"));

	m_LandBar.m_Xrel = 0.0;
	m_LandBar.m_Yrel = 0.11;
	m_LandBar.m_Wrel = 1.0;
	m_LandBar.m_Hrel = 0.11;
	m_LandBar.m_ShowLabels = true;
	m_LandBar.addIcon(CIconList::eRaise, 0.1, _("Click in the view to raise the land (Shift + Page up)"), _("Raise"));
	m_LandBar.addIcon(CIconList::eLower, 1.1, _("Click in the view to lower the land (Shift + Page down)"), _("Lower"));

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

void CReplaceActionWidget::setTool(eTool tool)
{
	m_Tool = tool;
	updateAction();
}

void CReplaceActionWidget::updateAction()
{
	const int x = theTrackDocument->getCursorX(), y = theTrackDocument->getCursorY(), z = theTrackDocument->getCursorZ();
	CReplaceAction *ra = (CReplaceAction *)m_Action;
	switch(m_Tool)
	{
		case ePlace:
		case eCombine:
		{
			if(m_AutoRotate)
			{
				STile tile = ra->m_Tile;
				tile.m_Z = y;
				ra->m_Tile.m_R = CRouteTracker(theTrackDocument->getCurrentTrack()).findRotation(tile, x, z);
			}
			ra->m_ClearTile = m_Tool == ePlace;
			theTrackDocument->setNewAction(ra);
			ra->m_ClearTile = true;
			break;
		}
		case eDelete:
		{
			const CClearAction action(x, z, y);
			theTrackDocument->setNewAction(&action);
			break;
		}
		case eRaise:
		case eLower:
		{
			const CTerrainAction action(x, z, y, m_Tool == eRaise ? 1 : -1);
			theTrackDocument->setNewAction(&action);
			break;
		}
	}
}

void CReplaceActionWidget::useTool()
{
	m_Message = "";
	switch(m_Tool)
	{
		case ePlace: return apply();
		case eCombine: return insert();
		case eDelete: return del();
		case eRaise: return changeLand(1);
		case eLower: return changeLand(-1);
	}
}

void CReplaceActionWidget::rotate()
{
	CReplaceAction *ra = (CReplaceAction *)m_Action;
	ra->m_Tile.m_R = (ra->m_Tile.m_R + 1) & 3;

	//The player wants this one, also if another one would fit better here
	const bool automatic = m_AutoRotate;
	m_AutoRotate = false;
	updateAction();
	m_AutoRotate = automatic;
}

void CReplaceActionWidget::changeTile(int model)
{
	((CReplaceAction *)m_Action)->m_Tile.m_Model = model;
	if(m_Tool != eCombine) m_Tool = ePlace;
	updateAction();
}

void CReplaceActionWidget::selectTile(const CString &file)
{
	m_TileSelect.selectFile(file);
	changeTile(m_TileSelect.getSelection());
}

void CReplaceActionWidget::pickTile()
{
	CEditTrack *track = theTrackDocument->getCurrentTrack();
	const int x = theTrackDocument->getCursorX(), z = theTrackDocument->getCursorZ();
	const int found = findTileAt(*track, *theTrackDocument->m_DataManager, x, z, theTrackDocument->getCursorY());
	if(found < 0) return;

	const STile tile = track->m_Track[found];
	theTrackDocument->moveCursor(x, tile.m_Z, z);
	//Not with the number: some tracks have the same tile twice, but the list shows only one of them
	selectTile(theTrackDocument->m_DataManager->getTile(tile.m_Model)->getFilename());
	((CReplaceAction *)m_Action)->m_Tile.m_R = (tile.m_R + 3) & 3;
	rotate();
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
	updateAction();
}

void CReplaceActionWidget::insert()
{
	CReplaceAction *ra = (CReplaceAction *)m_Action;
	ra->m_ClearTile = false;
	theTrackDocument->setNewAction(ra);
	ra->m_ClearTile = true;
	theTrackDocument->commitAction();
	updateAction();
}

void CReplaceActionWidget::apply()
{
	theTrackDocument->setNewAction(m_Action);
	if(theTrackDocument->changesTiles()) theTrackDocument->commitAction();
}

void CReplaceActionWidget::del()
{
	const CClearAction action(theTrackDocument->getCursorX(), theTrackDocument->getCursorZ(), theTrackDocument->getCursorY());
	theTrackDocument->setNewAction(&action);
	if(theTrackDocument->changesTiles()) theTrackDocument->commitAction();
	updateAction();
}

int CReplaceActionWidget::onKeyPress(int key)
{
	SDL_Keymod modState = SDL_GetModState();

	m_Message = "";
	if(modState & KMOD_CTRL) return 0;
	if(key >= SDLK_KP_1 && key <= SDLK_KP_9) key = '1' + key - SDLK_KP_1;
	if(key == SDLK_KP_0) key = '0';
	if(key >= '0' && key <= '9')
	{
		selectTile(getTileForKey(key - '0'));
		return WIDGET_REDRAW;
	}

	switch(key)
	{
		case SDLK_PAGEUP:
		case SDLK_PAGEDOWN:
			if(!(modState & KMOD_SHIFT)) return 0; //moves the cursor
			changeLand(key == SDLK_PAGEUP ? 1 : -1);
			return WIDGET_REDRAW;
		case SDLK_RETURN:
			useTool();
			return WIDGET_REDRAW;
		case SDLK_ESCAPE:
			if(m_Tool == ePlace) return 0; //leaves the editor
			setTool(ePlace);
			return WIDGET_REDRAW;
		case 'r':
			rotate();
			return WIDGET_REDRAW;
		case 'a':
			m_AutoRotate = !m_AutoRotate;
			updateAction();
			return WIDGET_REDRAW;
		case 'c':
			pickTile();
			return WIDGET_REDRAW;
		case SDLK_TAB:
			m_TileSelect.selectNext(modState & KMOD_SHIFT ? -1 : 1);
			changeTile(m_TileSelect.getSelection());
			return WIDGET_REDRAW;
		case 'x':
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
	m_Message = "";
	if(m_TileSelect.isInWidget(x, y))
	{
		if(m_TileSelect.onMouseClick(x, y, buttons) & WIDGET_QUIT) changeTile(m_TileSelect.getSelection());
		return WIDGET_REDRAW;
	}

	//Except for "Rotate", the place is chosen afterwards, with a click in the view. The cursor follows the mouse, so it
	//isn't there any more when the mouse is at a button.
	for(CIconBar *bar : {&m_IconBar, &m_LandBar})
	{
		if(!bar->isInWidget(x, y)) continue;
		bar->onMouseClick(x, y, buttons);
		auto toggle = [this](eTool tool)
		{ setTool(m_Tool == tool ? ePlace : tool); };
		switch(bar->m_Selected)
		{
			case CIconList::eRotateTile: rotate(); break;
			case CIconList::eCombineTiles: toggle(eCombine); break;
			case CIconList::eOK: setTool(ePlace); break;
			case CIconList::eDelete: toggle(eDelete); break;
			case CIconList::eRaise: toggle(eRaise); break;
			case CIconList::eLower: toggle(eLower); break;
			default: break;
		}
		return WIDGET_REDRAW;
	}
	return 0;
}

int CReplaceActionWidget::onMouseMove(int x, int y, unsigned int buttons)
{
	//Also for the bars that the mouse has left, or their icons would stay blue
	int ret = m_IconBar.onMouseMove(x, y, buttons) | m_LandBar.onMouseMove(x, y, buttons);
	if(m_TileSelect.isInWidget(x, y)) ret |= m_TileSelect.onMouseMove(x, y, buttons);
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
	static const CIconList::eIconID icons[] = {
		CIconList::eOK, CIconList::eCombineTiles, CIconList::eDelete, CIconList::eRaise, CIconList::eLower};
	m_IconBar.m_Active = m_LandBar.m_Active = icons[m_Tool];
	int ret = m_TileSelect.onRedraw() | m_IconBar.onRedraw() | m_LandBar.onRedraw();

	//Selection could be changed e.g. when a different track has been loaded
	//  between two redraws

	CReplaceAction *ra = (CReplaceAction *)m_Action;
	if(int(m_TileSelect.getSelection()) != ra->m_Tile.m_Model)
	{
		ra->m_Tile.m_Model = m_TileSelect.getSelection();
		updateAction();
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
