/***************************************************************************
                          cockpittest.cpp  -  The views inside a car, and the pictures of the cockpits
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
#include <cstdio>

#include "datafile.h"
#include "gamecamera.h"
#include "lconfig.h"
#include "usmisc.h"
#include "widecockpit.h"

static int errors = 0;
static void check(bool ok, const char *what)
{
	printf("%s: %s\n", ok ? "ok" : "ERROR", what);
	if(!ok) errors++;
}

int main(int argc, char *argv[])
{
	shared_main(argc, argv);

	CGameCamera camera;
	check(camera.getCameraMode() == CGameCamera::In && !camera.showsOnlyGauges(), "starts with the cockpit");
	camera.swithCameraMode(true);
	check(camera.getCameraMode() == CGameCamera::In && camera.showsOnlyGauges(), "then only the gauges");
	camera.swithCameraMode(true);
	check(camera.getCameraMode() == CGameCamera::Tracking, "then behind the car");
	for(int i = 0; i < 3; i++) camera.swithCameraMode(true);
	check(camera.getCameraMode() == CGameCamera::In && !camera.showsOnlyGauges(), "and back to the cockpit");
	camera.swithCameraMode(false);
	check(camera.getCameraMode() == CGameCamera::Tracking, "without a cockpit, there is only one view");

	//The window got another size meanwhile
	for(int i = 0; i < 3; i++) camera.swithCameraMode(true);
	camera.swithCameraMode(true);
	camera.swithCameraMode(false);
	check(camera.getCameraMode() == CGameCamera::Tracking && !camera.showsOnlyGauges(), "no cockpit any more");

	check(CWideCockpit::isPossible(800, 600) && CWideCockpit::isPossible(1920, 1080) && CWideCockpit::isPossible(3440, 1440), "usual windows");
	check(!CWideCockpit::isPossible(960, 1080) && !CWideCockpit::isPossible(1920, 540), "parts of a split screen");

	int cockpits = 0;
	for(const CString &file : getDataDirContents("cars", ".conf"))
	{
		CDataFile conf(CString("cars/") + file);
		const CString name = CLConfig(conf.useExtern()).getValue("dashboard", "wide_cockpit");
		if(name == "") continue;
		cockpits++;
		if(!dataFileExists(name + ".conf"))
		{
			check(false, (name + ".conf").c_str());
			continue;
		}
		CDataFile parts(name + ".conf");
		const CLConfig layout(parts.useExtern());
		//Some cars have no meter for the engine speed
		check(layout.getValue("engine", "max") == "" || layout.getValue("engine", "max").toFloat() > 1000.0, (name + ": engine").c_str());
		check(layout.getValue("numbers", "size") == "" || layout.getValue("numbers", "color") != "", (name + ": color of the numbers").c_str());
		check(layout.getValue("speed", "max") != "" || layout.getValue("numbers", "size") != "", (name + ": speed").c_str());

		//A display for messages is visible in a window with 4:3 too
		if(layout.getValue("display", "size") != "")
		{
			const CVector pos = layout.getValue("display", "pos").toVector(), size = layout.getValue("display", "size").toVector();
			check(size.x > 0.1 && size.y > 0.03 && fabs(pos.x) + 0.5 * size.x <= 0.5 && pos.y - 0.5 * size.y >= 0.0, (name + ": display").c_str());
		}

		//What only some cars have is complete, or not there at all
		for(const char *part : {"_paint", "", "_left", "_meter", "_wheel", "_knob", "_gate"})
		{
			if(CString(part) != "_paint" && CString(part) != "" && !dataFileExists(name + part + ".png")) continue;
			for(const char *style : {"", "_retro", "_retro_large"})
			{
				const CString picture = name + part + style + ".png";
				if(!dataFileExists(picture)) check(false, picture.c_str());
			}
		}
		check((layout.getValue("gate", "pos") != "") == dataFileExists(name + "_gate.png"), (name + ": gate of the gears").c_str());
	}
	check(cockpits >= 23, "every car has a cockpit");
	return errors == 0 ? 0 : 1;
}
