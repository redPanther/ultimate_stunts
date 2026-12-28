/***************************************************************************
                          mousecursor.h  -  A mouse cursor texture
                             -------------------
    begin                : zo aug 26 2007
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
#ifndef MOUSECURSOR_H
#define MOUSECURSOR_H

#include "texture.h"

/**
	@author CJP <cornware-cjp@users.sourceforge.net>
*/
class CMouseCursor : protected CTexture
{
public:
	CMouseCursor();
	~CMouseCursor() override;

	//The texture is a square of this size; the arrow has a height of 20
	static constexpr float UNITS = 24.0;
	static constexpr float MARGIN = 2.0; //from the corner of the texture to the tip

	void draw() const
	{ CTexture::draw(); }
};

#endif
