/***************************************************************************
                          ipnumber.h  -  ip number storage+converting class
                          TODO: this is IPv4 only :-(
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

#include <cstdio>

#include "ussocket.h"
#include "ipnumber.h"


bool CIPNumber::resolve(const CString &s)
{
	startSockets();
	struct hostent *h = gethostbyname(s.c_str());

	if(h == nullptr || h->h_addrtype != AF_INET || h->h_addr_list[0] == nullptr)
	{
		printf("unknown host '%s', or it has no IPv4 address\n", s.c_str());
		return false;
	}

	for(int i = 0; i < 4; i++)
		m_IP[i] = h->h_addr_list[0][i];

	return true;
}

CIPNumber &CIPNumber::operator=(uint32_t address)
{
	Uint8 *ptr = (Uint8 *)(&address);

	for(int i = 0; i < 4; i++)
		m_IP[i] = ptr[i];

	return (*this);
}

Uint8 CIPNumber::operator[](const Uint8 ix) const
{
	return (m_IP[ix]);
}

bool CIPNumber::operator==(const CIPNumber &two) const
{
	for(Uint8 i = 0; i < 4; i++)
		if(m_IP[i] != two[i])
			return (false);

	return (true);
}

CString CIPNumber::toString() const
{
	CString res;
	res.format("%d.%d.%d.%d", 20, m_IP[0], m_IP[1], m_IP[2], m_IP[3]);
	return res;
}
