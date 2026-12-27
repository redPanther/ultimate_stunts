/***************************************************************************
                          ipnumber.h  -  ip number storage+converting class
                             -------------------
    copyright            : (C) 2002 by bones
    email                : boesemar@users.sourceforge.net
 ***************************************************************************/

/***************************************************************************
 *                                                                         *
 *   This program is free software; you can redistribute it and/or modify  *
 *   it under the terms of the GNU General Public License as published by  *
 *   the Free Software Foundation; either version 2 of the License, or     *
 *   (at your option) any later version.                                   *
 *                                                                         *
 ***************************************************************************/

#ifndef IPNUMBER_H
#define IPNUMBER_H

#include <cstdint>

#include "SDL.h"
#include <vector>
namespace std
{
}
using namespace std;

#include "cstring.h"

class CIPNumber
{
public:
	Uint8 operator[](const Uint8 ix) const;
	bool resolve(const CString &s); //a host name or an IP number. false: there is no such host
	CIPNumber &operator=(uint32_t address);
	bool operator==(const CIPNumber &two) const;

	CString toString() const;

private:
	Uint8 m_IP[4] = {0, 0, 0, 0};
};


#endif
