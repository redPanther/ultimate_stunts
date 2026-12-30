/***************************************************************************
                          fileselect.cpp  -  A File Selection tool
                             -------------------
    begin                : zo feb 04 2007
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
#include <cstdlib>

#include "SDL.h"
#include "usgl.h"
#include "debug.h"

#include "translate.h"

#include "usmacros.h"
#ifdef __CYGWIN__
extern "C" void cygwin_conv_to_full_win32_path(const char *path, char *win32_path);
#endif

#include "fileselect.h"
#include "uidraw.h"
#include "utf8.h"

#include "cfile.h"

//Where downloaded files are
static CString getFirstDir()
{
#ifdef _WIN32
	const char *home = getenv("USERPROFILE");
#else
	const char *home = getenv("HOME");
#endif
	CString ret = home == nullptr ? "" : home;
	for(unsigned int i = 0; i < ret.length(); i++)
		if(ret[i] == '\\') ret[i] = '/';
	if(ret == "" || !dirExists(ret)) return getAbsDir("./");
	return dirExists(ret + "/Downloads") ? ret + "/Downloads/" : ret + "/";
}

CString CFileSelect::m_Directory = "";

CFileSelect::CFileSelect()
{
	if(m_Directory == "") m_Directory = getFirstDir();
	m_Cancelled = false;
	m_Title = "Title";
	m_Selected = eNone;

	m_Menu.m_Wrel = 0.8;
	m_Menu.m_Hrel = 0.6;
	m_Menu.m_Xrel = 0.1;
	m_Menu.m_Yrel = 0.2;

	m_Menu.m_AlignLeft = true;
	updateDirListing();
}

CFileSelect::~CFileSelect()
{
}

void CFileSelect::setTitle(const CString &title)
{
	m_Title = title;
}

void CFileSelect::updateDirListing()
{
	m_Menu.m_Lines.clear();
	m_Menu.m_Selected = 0;

	std::vector<CString> files = getDirContents(m_Directory);
	for(unsigned int i = 0; i < files.size(); i++)
	{
		if(files[i][0] == '.' && files[i] != "..") continue; //hidden
		if(isWanted(files[i]) || dirExists(m_Directory + files[i])) m_Menu.m_Lines.push_back(files[i]);
	}
}

bool CFileSelect::isWanted(const CString &file) const
{
	for(CString rest = m_Extensions;;)
	{
		int comma = rest.inStr(',');
		CString ext = comma < 0 ? rest : rest.mid(0, comma);
		if(file.right(ext.length()).toLower() == ext) return true;
		if(comma < 0) return false;
		rest = rest.mid(comma + 1);
	}
}

int CFileSelect::selectEntry()
{
	CString filename = m_Menu.m_Lines[m_Menu.m_Selected];
	if(dirExists(m_Directory + filename))
	{
		enterDirectory(filename);
		return WIDGET_REDRAW;
	}

	debugPrint("Found non-directory: \"%s\"\n", (m_Directory + filename).c_str());
	m_File = filename;
	m_Cancelled = false;
	return WIDGET_QUIT;
}

void CFileSelect::enterDirectory(const CString &dirname)
{
	if(dirname == ".") return;

	if(dirname == "..")
	{
		if(m_Directory == "/") return;
		if(m_Directory.length() == 3 && m_Directory[1] == ':') return; //C:/

#ifdef __CYGWIN__
		if(m_Directory == "/cygdrive/") return;
#endif

		int parentlen = -1;
		if(m_Directory.length() > 2 && m_Directory[m_Directory.length() - 1] == '/')
		{
			CString dir = m_Directory.mid(0, m_Directory.length() - 1);
			for(unsigned int i = 0; i < dir.length(); i++)
				if(dir[i] == '/')
					parentlen = i + 1;
		}

		if(parentlen > 0)
		{
			m_Directory = m_Directory.mid(0, parentlen);
			updateDirListing();
			return;
		}
	}

	m_Directory += dirname + "/";
	updateDirListing();
}

int CFileSelect::onKeyPress(int key)
{
	if(key == SDLK_ESCAPE)
	{
		m_Cancelled = true;
		return WIDGET_QUIT;
	}

	if(key == SDLK_RETURN)
		return selectEntry();

	m_Menu.onKeyPress(key);
	return WIDGET_REDRAW;
}

int CFileSelect::onMouseMove(int x, int y, unsigned int buttons)
{
	if(m_Menu.isInWidget(x, y))
		m_Menu.onMouseMove(x, y, buttons);

	m_Selected = eNone;
	if(y - m_Y < 0.2 * m_H)
	{
		m_Selected = eCancel;
	}

	return WIDGET_REDRAW;
}

int CFileSelect::onMouseClick(int x, int y, unsigned int buttons)
{
	onMouseMove(x, y, buttons);

	if(m_Menu.isInWidget(x, y))
	{
		int menureturn = m_Menu.onMouseClick(x, y, buttons);
		if((menureturn & WIDGET_QUIT) != 0)
			return selectEntry();
	}

	if(m_Selected == eCancel)
	{
		m_Cancelled = true;
		return WIDGET_QUIT;
	}

	return 0;
}

int CFileSelect::onResize(int x, int y, int w, int h)
{
	return CWidget::onResize(x, y, w, h) |
		m_Menu.onResize(int(x + m_Menu.m_Xrel * w), int(y + m_Menu.m_Yrel * h), int(m_Menu.m_Wrel * w), int(m_Menu.m_Hrel * h));
}

int CFileSelect::onRedraw()
{
	enterArea();
	uiBegin();
	uiDialog(m_W, m_H, m_Title);

	CString dir = m_Directory;
#ifdef __CYGWIN__
	if(dir == "/cygdrive/")
	{
		dir = "";
	}
	else
	{
		//User-friendly win32-style path in Cygwin
		char win32path[4096];
		cygwin_conv_to_full_win32_path(dir.c_str(), win32path);
		dir = win32path;
	}
#endif
	float u = uiUnit(), size = 12.0 * u;
	if(uiTextWidth(dir, size) > 0.9 * m_W)
	{
		while(dir.length() > 1 && uiTextWidth("..." + dir, size) > 0.9 * m_W) dir = utf8Right(dir, utf8Length(dir) - 1);
		dir = "..." + dir;
	}
	uiText(0.5 * m_W, 0.84 * m_H, size, dir, uiDimTextColor, eUICenter);
	uiButton(0.3 * m_W, 0.05 * m_H, 0.4 * m_W, 0.10 * m_H, _("Cancel"), m_Selected == eCancel);
	uiEnd();

	m_Menu.onRedraw();
	return 0;
}
