/***************************************************************************
                          rearlights.h  -  Rear and brake lights of the cars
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

#ifndef REARLIGHTS_H
#define REARLIGHTS_H

#include <map>
#include <string>
#include <vector>

#include "vector.h"

class CCar;
class CCamera;

/*
The lights are parts of the model whose names are in the car file ([lights], rear). Cars without
such parts have round lights at rear_pos.
*/
class CRearLights
{
public:
	//Forgets the models
	void clear() { m_Cars.clear(); }

	//The lights themselves, on top of the model: in its coordinate system, with its lighting
	void drawLights(const CCar *car, bool night);

	//What makes them look bright. After everything that is not transparent
	void drawGlow(const CCar *car, bool night, const CCamera &camera);

private:
	struct SLights
	{
		std::vector<CVector> vertices, normals; //triangles
		std::vector<CVector> centers; //of the left and the right one
		float size = 0.0;
	};
	std::map<std::string, SLights> m_Cars; //for every car file
	const SLights &getLights(const CCar *car);

	static float getBrightness(const CCar *car, bool night); //0.0 = off, 1.0 = braking
};

#endif
