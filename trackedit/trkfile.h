/***************************************************************************
                          trkfile.h  -  An original Stunts track file
                             -------------------
    begin                : sa jul 29 2006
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

#ifndef TRKFILE_H
#define TRKFILE_H

#include <vector> //STL vector template

#include "binbuffer.h"
#include "cstring.h"

/**
  *@author CJP
  */

class CTRKFile
{
public:
	CTRKFile();
	~CTRKFile();

	bool load(const CString &filename);
	bool load(const CBinBuffer &bytes); //also recognises tracks of Stunts Online

	struct STile
	{
		unsigned char terrain;
		unsigned char item;
	};

	std::vector<std::vector<STile>> m_Track;

	unsigned char m_Skybox = 0;

	//The original doesn't have the rest, but tracks of Stunts Online can (.tr2)
	bool m_Winter = false;
	struct SLeftOut
	{
		int tiles = 0, changedTiles = 0, objects = 0;
		bool hills = false, ground = false, rules = false;
		bool isEmpty() const { return tiles == 0 && changedTiles == 0 && objects == 0 && !hills && !ground && !rules; }
	};
	SLeftOut m_LeftOut; //what could not be read exactly
};

#endif
