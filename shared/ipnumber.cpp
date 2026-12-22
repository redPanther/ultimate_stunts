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


CIPNumber &CIPNumber::operator=(const CString &s)
{
	//converts string with hostname or IP address to struct
	startSockets();
	struct hostent *h = gethostbyname(s.c_str());

	if(h == nullptr)
	{
		printf("unknown host '%s' \n", s.c_str());
		exit(1);
	}

	if(h->h_addrtype != AF_INET)
	{
		printf("Error: only IPv4 is supported\n");
		exit(1);
	}

	for(int i = 0; i < 4; i++)
		m_IP[i] = h->h_addr_list[0][i];

	return (*this);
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
