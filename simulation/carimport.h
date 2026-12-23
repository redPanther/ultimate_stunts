/***************************************************************************
                          carimport.h  -  Making cars from files of the original Stunts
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

#ifndef CARIMPORT_H
#define CARIMPORT_H

#include <vector>

#include "binbuffer.h"
#include "cstring.h"

struct SStuntsCar
{
	CString id; //lower case letters and numbers: CARCOUN.RES and STCOUN.3SH -> coun
	CBinBuffer data, shapes;
};

//The cars in a .zip file, or the one that a .res, .3sh, .pre or .p3s file belongs to.
//Its other file has to be in the same folder.
std::vector<SStuntsCar> readStuntsCars(const CString &filename);

/*
Saves a car of this game: a configuration file and three models. The driving data are
converted, but the physics of this game is not the one of the original.
Returns the name of the configuration file, or nothing if the car is damaged.
*/
CString importStuntsCar(const SStuntsCar &car);

#endif
