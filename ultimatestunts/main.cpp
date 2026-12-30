/***************************************************************************
                          main.cpp  -  UltimateStunts main
                             -------------------
    begin                : wo nov 20 23:23:28 CET 2002
    copyright            : (C) 2002 by CJP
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

#ifdef HAVE_CONFIG_H
#include <config.h>
#endif

//internationalisation:
#include <locale.h>
#include "translate.h"
#include "debug.h"

//Standard includes
#include <cstdlib>
#include <cstdio>
#include <vector>

#include "cstring.h"
#include "usmisc.h"
#include "lconfig.h"
#include "gamegui.h"

int main(int argc, char *argv[])
{
	shared_main(argc, argv);

	debugPrint("Welcome to " PACKAGE " version " VERSION "\n");

	debugPrint("---Window system\n");
	CGameWinSystem *winsys = new CGameWinSystem("Ultimate Stunts");

	debugPrint("---GUI\n");
	CGameGUI *gui = new CGameGUI(winsys);

	debugPrint("Starting the GUI\n");
	gui->start();

	debugPrint("\n\nUnloading Ultimate Stunts:\n");

	debugPrint("---GUI\n");
	delete gui;

	debugPrint("---Window system\n");
	delete winsys; //Important; don't remove: this calls SDL_Quit!!!

	debugPrint("\nProgram finished succesfully\n");
	return EXIT_SUCCESS;
}
