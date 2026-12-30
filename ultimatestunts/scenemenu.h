/***************************************************************************
                          scenemenu.h  -  The main menu: a scene beside the road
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

#ifndef SCENEMENU_H
#define SCENEMENU_H

#include <functional>
#include <vector>

#include "cstring.h"
#include "widget.h"

/*
There is no list, but a car that wants to be driven, and signs for everything else.
*/
class CSceneMenu : public CWidget
{
public:
	enum eItem
	{
		eDrive, //the number plate of the car

		//The large blue sign over the road
		eQuickRace,
		eCareer,
		eChampionship,

		//At the roadside
		eTrack,
		ePlayers,
		eCar,
		eSettings,

		//Small ones at the lower edge
		eNetwork,
		eReplay,
		eCredits,
		eExit,

		eNumItems,
		eDemo = eNumItems //nobody has touched anything for a long time
	};

	int m_Selected = eDrive; //after the end of the menu: what the user wants

	struct SText
	{
		CString label, info;
	};
	SText m_Texts[eNumItems];

	bool m_DemoEnabled = true;
	CString m_DroppedFile; //from another program; ends the menu
	bool m_StyleKey = false; //F2 was pressed: the next game style; ends the menu

	//Draws the scene, and finds the position of the number plate. False if there is no scene.
	std::function<bool(float &x, float &y)> m_DrawScene;

	void open(); //before every use

	int onKeyPress(int key) override;
	int onMouseMove(int x, int y, unsigned int buttons) override;
	int onMouseClick(int x, int y, unsigned int buttons) override;
	int onRedraw() override;
	int onIdle() override;
	int onDropFile(const CString &filename) override;

private:
	struct SArea
	{
		float x, y, w, h; //x, y: the middle
	};
	SArea m_Areas[eNumItems];
	void updateAreas(float plateX, float plateY);

	//How low something can stand on the ground beside the road; offset: from the middle of the window
	float getGround(float offset) const;
	int find(int x, int y) const; //-1 = nothing

	unsigned int m_LastInput = 0, m_OpenTime = 0;

	void drawPlate() const;
	void drawGantry() const;
	void drawRoadSign(int item) const;
	void drawSmall(int item) const;
};

#endif
