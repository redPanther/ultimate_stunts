/***************************************************************************
                          mainpage.cpp  -  The main page of the trackedit interface
                             -------------------
    begin                : do dec 12 2006
    copyright            : (C) 2006 by CJP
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
#include <cstdio>
#include <cmath>
#include <cstdlib>
#include "SDL.h"

#include "translate.h"
#include "debug.h"

#include "mainpage.h"

#include "trackdocument.h"
#include "replaceaction.h"

#include "usmacros.h"
#include "winsystem.h"

CMainPage::CMainPage() : CGUIPage()
{
	debugPrint("\nInitialising the rendering engine\n");
	m_Renderer = new CTERenderer;
	m_Camera = new CTECamera();
	m_Renderer->setCamera(m_Camera);

	//The view, with a bar above it and a line with hints below it
	const float side = 0.27, top = 0.89;
	auto add = [this](CWidget *widget, float x, float y, float w, float h)
	{
		widget->m_Xrel = x;
		widget->m_Yrel = y;
		widget->m_Wrel = w;
		widget->m_Hrel = h;
		m_Widgets.push_back(widget);
	};
	m_RenderWidget = new CRenderWidget;
	m_RenderWidget->m_Renderer = m_Renderer;
	add(m_RenderWidget, side, 0.05, 1.0 - side, top - 0.09);

	m_HintLabel = new CLabel;
	add(m_HintLabel, side, 0.0, 1.0 - side, 0.05);

	m_FilanemeLabel = new CLabel;
	add(m_FilanemeLabel, side, top - 0.04, 1.0 - side, 0.04);

	m_Compass = new CCompass;
	m_Compass->setCamera(m_Camera);
	add(m_Compass, 0.0, 0.0, side, 0.12);

	m_ActionWidget = new CReplaceActionWidget;
	add(m_ActionWidget, 0.0, 0.12, side, top - 0.12);

	m_IconBar = new CIconBar;
	m_IconBar->m_ShowLabels = true;
	m_IconBar->addIcon(CIconList::eNew, 0.1, _("New track"), _("New"));
	m_IconBar->addIcon(CIconList::eLoad, 1.1, _("Load track"), _("Load"));
	m_IconBar->addIcon(CIconList::eImport, 1.1, _("Import Stunts track"), _("Import"));
	m_IconBar->addIcon(CIconList::eSave, 1.1, _("Save track"), _("Save"));
	m_IconBar->addIcon(CIconList::eQuit, 1.1, _("Exit"), _("Exit"));
	m_IconBar->addIcon(CIconList::eUndo, 2.1, _("Undo"), _("Undo"));
	m_IconBar->addIcon(CIconList::eRedo, 1.1, _("Redo"), _("Redo"));
	m_IconBar->addIcon(CIconList::eTiles, 2.1, _("Change tiles collection"), _("Tiles"));
	m_IconBar->addIcon(CIconList::eScenery, 1.1, _("Change scenery settings"), _("Scenery"));
	m_IconBar->addIcon(CIconList::eResizeTrack, 1.1, _("Resize the track"), _("Size"));
	m_IconBar->addIcon(CIconList::eTopView, 2.1, _("Switch between the view from above and the 3D view (key V)"), "2D");
	m_IconBar->addIcon(CIconList::eGrid, 1.1, _("Show or hide the grid (key G)"), _("Grid"));
	add(m_IconBar, 0.0, top, 1.0, 1.0 - top);

	m_NormalNumWidgets = m_Widgets.size();

	m_DrawBackground = false;

	enableActionWidgetAction();

	m_PrevMouseX = m_PrevMouseY = -1;
	m_MouseX = m_MouseY = 0;
	m_DragDistance = 0;
	m_IdleTime = 0;
	m_TrackCache = nullptr;
}

CMainPage::~CMainPage()
{
	//Widgets will be deleted automagically by base class

	delete m_Renderer;
	delete m_Camera;
}

CIconList::eIconID CMainPage::getSelection()
{
	return m_IconBar->m_Selected;
}

void CMainPage::beginTrack()
{
	m_ActionWidget->selectTile("tiles/roadhoriz.conf"); //the numbers of the tiles are different now
	m_Follow = true;
	m_TopViewUsed = m_Camera->isTopView();
	m_Camera->setTargetPos(theTrackDocument->getCursorPos());
	if(m_TopViewUsed) showWholeTrack();
}

void CMainPage::enableTestDrive()
{
	m_IconBar->addIcon(CIconList::eTestDrive, 2.1, _("Drive on this track now (key T)"), _("Test drive"));
}

void CMainPage::updateDocInfo()
{
	//Route information is only complete after an action, so use the result of that
	CString route;
	const CEditTrack *track = theTrackDocument->getCurrentTrack();
	if(!track->m_Markers.empty() || track->m_Routes.empty())
		route = _("the route is not complete");
	else
		route.format(_("route with %d parts"), 80, int(track->m_Routes[0].size()));

	m_FilanemeLabel->m_Text = theTrackDocument->m_Trackname + "   -   " + route + "   -   " +
		CString().format(_("position %d, %d, height %d"), 100, theTrackDocument->getCursorX(),
			theTrackDocument->getCursorZ(), theTrackDocument->getCursorY());

	m_Title = "";
}

//What happens with the icon under the mouse, or how to go on
void CMainPage::updateHint()
{
	CString text;
	if(m_ActionWidget->getMessage() != "")
		text = m_ActionWidget->getMessage();
	else if(m_IconBar->m_Selected != CIconList::eNone && m_IconBar->isInWidget(m_MouseX, m_MouseY))
		text = m_IconBar->m_Description;
	else if(m_ActionWidget->isInWidget(m_MouseX, m_MouseY))
		text = m_ActionWidget->getDescription(m_MouseX, m_MouseY);
	else
		switch(m_ActionWidget->getTool())
		{
			case CReplaceActionWidget::eDelete: text = _("Click: delete   Esc: back to placing tiles"); break;
			case CReplaceActionWidget::eRaise: text = _("Click: raise the land   Esc: back to placing tiles"); break;
			case CReplaceActionWidget::eLower: text = _("Click: lower the land   Esc: back to placing tiles"); break;
			default:
				text = m_ActionWidget->m_AutoRotate ?
					_("Click: place   R: rotate   A: automatic (on)   C: take this tile   X: delete   0-9: common tiles") :
					_("Click: place   R: rotate   A: automatic (off)   C: take this tile   X: delete   0-9: common tiles");
		}
	m_HintLabel->m_Text = text;
}

int CMainPage::onRedraw()
{
	updateDocInfo();
	updateHint();
	return CGUIPage::onRedraw();
}

bool CMainPage::isOnTrack(int x, int y) const
{
	int tileX = 0, tileZ = 0;
	return m_Renderer->getTileAt(x - m_RenderWidget->getX(), y - m_RenderWidget->getY(), tileX, tileZ);
}

bool CMainPage::followMouse()
{
	if(!m_RenderWidget->isInWidget(m_MouseX, m_MouseY)) return false;

	//After a click, the land can be at another height, so there could be another tile under the mouse. It should be
	//possible to click at the same place again.
	if(m_LockX >= 0 && std::abs(m_MouseX - m_LockX) + std::abs(m_MouseY - m_LockY) < 6) return false;
	m_LockX = m_LockY = -1;

	int tileX = 0, tileZ = 0;
	if(!m_Renderer->getTileAt(m_MouseX - m_RenderWidget->getX(), m_MouseY - m_RenderWidget->getY(), tileX, tileZ)) return false;
	const int dx = tileX - theTrackDocument->getCursorX(), dz = tileZ - theTrackDocument->getCursorZ();
	if(dx == 0 && dz == 0) return false;
	m_Follow = false; //or the view would move with the mouse
	moveCursor(dx, 0, dz, true);
	return true;
}

void CMainPage::moveCursor(int dx, int dy, int dz, bool byMouse)
{
	theTrackDocument->moveCursor(
		theTrackDocument->getCursorX() + dx,
		theTrackDocument->getCursorY() + dy,
		theTrackDocument->getCursorZ() + dz);
	m_ActionWidget->updateAction();
	updateTarget(!byMouse);
}

float CMainPage::getAspect() const
{
	return m_RenderWidget->getH() > 0 ? float(m_RenderWidget->getW()) / m_RenderWidget->getH() : 1.0;
}

void CMainPage::updateTarget(bool showCursor)
{
	const CVector cursor = theTrackDocument->getCursorPos();
	CVector target = m_Camera->getTargetPos();
	target.y = cursor.y; //the land could be higher or lower now
	m_Camera->setTargetPos(m_Follow ? cursor : target);
	if(showCursor && !m_Camera->isVisible(cursor, getAspect(), 0.85)) m_Camera->setTargetPos(cursor);
}

void CMainPage::pan(float dx, float dy)
{
	m_Follow = false;
	const float height = std::max(1, int(m_RenderWidget->getH()));
	m_Camera->pan(dx / height, dy / height);

	//The track can't get lost
	const CTrack *track = theTrackDocument->getCurrentTrack();
	CVector target = m_Camera->getTargetPos();
	target.x = std::clamp(target.x, 0.0f, float(TILESIZE * (track->m_L - 1)));
	target.z = std::clamp(target.z, 0.0f, float(TILESIZE * (track->m_W - 1)));
	m_Camera->setTargetPos(target);
}

void CMainPage::showWholeTrack()
{
	const CTrack *track = theTrackDocument->getCurrentTrack();
	const CVector center(0.5 * TILESIZE * (track->m_L - 1), VERTSIZE * theTrackDocument->getCursorY(), 0.5 * TILESIZE * (track->m_W - 1));
	m_Camera->showArea(center, TILESIZE * (track->m_L + 1), TILESIZE * (track->m_W + 1), getAspect());
	m_Follow = false;
}

void CMainPage::toggleTopView()
{
	const bool top = !m_Camera->isTopView();
	m_Camera->setTopView(top);
	if(top && !m_TopViewUsed) showWholeTrack();
	else updateTarget(true);
	m_TopViewUsed = true;
	for(CIconBar::SIcon &icon : m_IconBar->m_Icons)
		if(icon.ID == CIconList::eTopView) icon.label = top ? "3D" : "2D";
}

int CMainPage::onMouseWheel(int dy)
{
	if(m_Widgets.size() != m_NormalNumWidgets) return CGUIPage::onMouseWheel(dy);
	if(m_ActionWidget->isInWidget(m_MouseX, m_MouseY)) return m_ActionWidget->onMouseWheel(dy);
	m_Camera->zoomOut(dy > 0 ? 0.87 : 1.15);
	m_LockX = m_LockY = -1;
	followMouse();
	return WIDGET_REDRAW;
}

int CMainPage::startTestDrive()
{
	for(const CIconBar::SIcon &icon : m_IconBar->m_Icons)
		if(icon.ID == CIconList::eTestDrive)
		{
			m_IconBar->m_Selected = CIconList::eTestDrive;
			return WIDGET_QUIT;
		}
	return 0;
}

/*
D-pad or left stick: move, shoulders: up and down, A: place, X: rotate, Y: next tile,
B: exit, back: undo, start: test drive, stick button: delete, right stick: camera
*/
int CMainPage::onGamepadButton(unsigned int code)
{
	if(m_Widgets.size() != m_NormalNumWidgets) return 0;
	switch(int((code - JOYSTICK) % JOY_NUMCODES) - JOY_BTN)
	{
		case SDL_CONTROLLER_BUTTON_X: return onKeyPress('r');
		case SDL_CONTROLLER_BUTTON_Y: return onKeyPress(SDLK_TAB);
		case SDL_CONTROLLER_BUTTON_LEFTSTICK: return onKeyPress(SDLK_DELETE);
		case SDL_CONTROLLER_BUTTON_START: return startTestDrive();
		case SDL_CONTROLLER_BUTTON_BACK:
			theTrackDocument->undo();
			return WIDGET_REDRAW;
	}
	return 0;
}

int CMainPage::moveCamera()
{
	Uint32 now = SDL_GetTicks();
	float dt = 0.001 * (now - m_IdleTime);
	m_IdleTime = now;
	if(dt > 0.1) dt = 0.1;

	const CGamepads &pads = theWinSystem->m_Gamepads;
	bool moved = false;
	for(unsigned int i = 0; i < MAX_NUM_JOYSTICKS; i++)
	{
		if(!pads.isConnected(i)) continue;
		auto axis = [&pads, i](int nr)
		{
			unsigned int code = JOYSTICK + i * JOY_NUMCODES + JOY_AXIS + 2 * nr;
			return pads.getValue(code) - pads.getValue(code + 1);
		};
		float x = axis(SDL_CONTROLLER_AXIS_RIGHTX), y = axis(SDL_CONTROLLER_AXIS_RIGHTY);
		float zoom = axis(SDL_CONTROLLER_AXIS_TRIGGERLEFT) - axis(SDL_CONTROLLER_AXIS_TRIGGERRIGHT);
		if(fabsf(x) + fabsf(y) + fabsf(zoom) < 0.02) continue;
		if(m_Camera->isTopView()) pan(-m_RenderWidget->getH() * x * dt, m_RenderWidget->getH() * y * dt);
		else m_Camera->turnRight(1.8 * x * dt);
		m_Camera->turnUp(1.2 * y * dt);
		m_Camera->zoomOut(1.0 + 1.2 * zoom * dt);
		moved = true;
	}
	return moved ? WIDGET_REDRAW : 0;
}

void CMainPage::enableActionWidgetAction()
{
	m_ActionWidget->updateAction();
}

int CMainPage::onKeyPress(int key)
{
	SDL_Keymod modState = SDL_GetModState();

	if(m_Widgets.size() == m_NormalNumWidgets) //otherwise, maybe there is e.g. a messagebox.
	{
		CVector movement(0, 0, 0);

		//Action-based key handling
		int action_ret = m_ActionWidget->onKeyPress(key);
		updateTarget(false);
		if(action_ret != 0) return action_ret;

		//Otherwise, default key handling
		switch(key)
		{
			case SDLK_ESCAPE:
				return WIDGET_CANCELLED | WIDGET_QUIT;
			case SDLK_PAGEUP:
				movement.y = 1;
				break;
			case SDLK_PAGEDOWN:
				movement.y = -1;
				break;
			case SDLK_LEFT:
				movement.x = -1;
				break;
			case SDLK_RIGHT:
				movement.x = 1;
				break;
			case SDLK_UP:
				movement.z = -1;
				break;
			case SDLK_DOWN:
				movement.z = 1;
				break;
			case 't':
				return startTestDrive();
			case 'v':
				toggleTopView();
				return WIDGET_REDRAW;
			case 'g':
				m_Renderer->m_ShowGrid = !m_Renderer->m_ShowGrid;
				return WIDGET_REDRAW;
			case 'q':
				m_Camera->turnRight(-0.15);
				return WIDGET_REDRAW;
			case 'e':
				m_Camera->turnRight(0.15);
				return WIDGET_REDRAW;
			case '+':
				return onMouseWheel(1);
			case '-':
				return onMouseWheel(-1);
			case 'z':
			case 'Z':
				if(modState & KMOD_CTRL)
				{
					if(modState & KMOD_SHIFT)
					{
						theTrackDocument->redo();
					} //Ctrl-Shift-z = redo`
					else
					{
						theTrackDocument->undo();
					} //Ctrl-z = undo
				}
				break;
		}

		if(movement.abs2() > 0.1)
		{
			int dx = 0, dy = 0, dz = 0;

			if(fabsf(movement.y) > 0.1)
			{
				dy = (movement.y > 0) ? 1 : -1;
			}
			else
			{
				movement.y = 0;

				movement *= m_Camera->getOrientation();

				if(fabsf(movement.x) > fabsf(movement.z))
				{
					dx = (movement.x > 0) ? 1 : -1;
				}
				else
				{
					dz = (movement.z > 0) ? 1 : -1;
				}
			}

			moveCursor(dx, dy, dz);

			return WIDGET_REDRAW;
		}

		return 0;
	}

	return CGUIPage::onKeyPress(key);
}

int CMainPage::onMouseClick(int x, int y, unsigned int buttons)
{
	m_PrevMouseX = -1;
	m_PrevMouseY = -1;
	bool dragged = m_DragDistance > 4;
	m_DragDistance = 0;
	if(m_Widgets.size() != m_NormalNumWidgets) return CGUIPage::onMouseClick(x, y, buttons);

	if(dragged) return 0; //it only ended here

	//The preview is already there, because the cursor follows the mouse
	if(m_RenderWidget->isInWidget(x, y))
	{
		if(buttons != SDL_BUTTON_LEFT || !isOnTrack(x, y)) return 0;
		m_MouseX = x;
		m_MouseY = y;
		//Only change what the player has already seen, not if the cursor has been moved with the keyboard
		if(followMouse()) return WIDGET_REDRAW;
		m_ActionWidget->useTool();
		updateTarget(false);
		m_LockX = x;
		m_LockY = y;
		return WIDGET_REDRAW;
	}

	if(m_ActionWidget->isInWidget(x, y))
	{
		const int ret = m_ActionWidget->onMouseClick(x, y, buttons);
		updateTarget(false);
		return ret;
	}

	if(m_Compass->isInWidget(x, y))
		if(m_Compass->onMouseClick(x, y, buttons) & WIDGET_QUIT)
		{
			int dx = 0, dy = 0, dz = 0;

			switch(m_Compass->m_Selection)
			{
				case CCompass::eXup:
					dx = 1;
					break;
				case CCompass::eXdn:
					dx = -1;
					break;
				case CCompass::eYup:
					dy = 1;
					break;
				case CCompass::eYdn:
					dy = -1;
					break;
				case CCompass::eZup:
					dz = 1;
					break;
				case CCompass::eZdn:
					dz = -1;
					break;
				case CCompass::eNone:
					break;
			}

			moveCursor(dx, dy, dz);

			return WIDGET_REDRAW;
		}

	//Icons that only change the view
	if(m_IconBar->isInWidget(x, y))
	{
		m_IconBar->onMouseMove(x, y, buttons);
		if(m_IconBar->m_Selected == CIconList::eTopView) return onKeyPress('v');
		if(m_IconBar->m_Selected == CIconList::eGrid) return onKeyPress('g');
	}

	return CGUIPage::onMouseClick(x, y, buttons);
}

int CMainPage::onMouseMove(int x, int y, unsigned int buttons)
{
	m_MouseX = x;
	m_MouseY = y;
	if(buttons == 0) m_DragDistance = 0;

	if(m_Widgets.size() == m_NormalNumWidgets) //otherwise, maybe there is e.g. a messagebox.
	{
		const int left = m_ActionWidget->onMouseMove(x, y, buttons); //the mouse can have left it
		if(m_ActionWidget->isInWidget(x, y)) return left;

		if(m_Compass->isInWidget(x, y))
			return m_Compass->onMouseMove(x, y, buttons);

		if(m_RenderWidget->isInWidget(x, y) && buttons != 0)
		{
			if(m_PrevMouseX < 0 || m_PrevMouseY < 0)
			{
				m_PrevMouseX = x;
				m_PrevMouseY = y;
			}

			int dx = x - m_PrevMouseX;
			int dy = y - m_PrevMouseY;
			m_DragDistance += std::abs(dx) + std::abs(dy);

			//The middle button moves the land; on the map also the left one, because it can't be tilted
			if((buttons & SDL_BUTTON(2)) || (m_Camera->isTopView() && (buttons & SDL_BUTTON(1))))
			{
				if(m_DragDistance > 4) pan(dx, dy); //a click with a shaking hand is still a click
				m_PrevMouseX = x;
				m_PrevMouseY = y;
				return WIDGET_REDRAW;
			}

			if(dx > 10) dx = 10;
			if(dx < -10) dx = -10;
			if(dy > 10) dy = 10;
			if(dy < -10) dy = -10;

			if(buttons & SDL_BUTTON(1))
			{
				m_Camera->turnRight(-0.01 * dx);
				m_Camera->turnUp(-0.01 * dy);
			}

			if(buttons & SDL_BUTTON(3))
			{
				m_Camera->zoomOut(1.0 - 0.005 * dy);
			}

			m_PrevMouseX = x;
			m_PrevMouseY = y;

			return WIDGET_REDRAW;
		}
		m_PrevMouseX = -1;
		m_PrevMouseY = -1;
		if(m_RenderWidget->isInWidget(x, y))
		{
			const int ret = CGUIPage::onMouseMove(x, y, buttons) | left;
			return followMouse() ? ret | WIDGET_REDRAW : ret;
		}

		int ret = CGUIPage::onMouseMove(x, y, buttons);

		return ret;
	}

	return CGUIPage::onMouseMove(x, y, buttons);
}

int CMainPage::onIdle()
{
	if(m_Widgets.size() == m_NormalNumWidgets && moveCamera() != 0) return WIDGET_REDRAW;

	CEditTrack *track = theTrackDocument->getDisplayedTrack();
	if(track != m_TrackCache)
	{
		m_TrackCache = track;
		return WIDGET_REDRAW;
	}

	return CGUIPage::onIdle();
}
