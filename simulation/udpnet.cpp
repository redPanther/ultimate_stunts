/***************************************************************************
                          udpnet.cpp  -  Basic UDP/IP functionality
                             -------------------
    begin                : ma jan 17 2005
    copyright            : (C) 2005 by CJP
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

#include <cstdio>
#include <cstdlib>
#include <cstring>

#include "ussocket.h"
#include "debug.h"

#include "udpnet.h"

static const int MAX_MESSAGES = 1000; //at once; the others wait in the buffer of the system

CUDPNet::CUDPNet(unsigned int port)
{
	m_SendCounter = 0;

	startSockets();
	m_Socket = socket(AF_INET, SOCK_DGRAM, 0);
	if(m_Socket < 0)
	{
		printf("Cannot open socket\n");
		return;
	}

	int enable = 1;
	if(setsockopt(m_Socket, SOL_SOCKET, SO_BROADCAST, (const tSocketData *)&enable, sizeof(int)) != 0)
	{
		printf("Cannot use broadcast mode\n");
		closeSocket(m_Socket);
		m_Socket = -1;
		return;
	}

	// bind to port
	struct sockaddr_in MyAddress;
	MyAddress.sin_family = AF_INET;
	MyAddress.sin_addr.s_addr = htonl(INADDR_ANY);
	MyAddress.sin_port = htons(port);

	int rc = bind(m_Socket, (struct sockaddr *)&MyAddress, sizeof(MyAddress));
	if(rc < 0)
	{
		printf("cannot bind port number %d \n", port);
		closeSocket(m_Socket);
		m_Socket = -1;
		return;
	}

	setNonBlocking(m_Socket);

	debugPrint("Connected on port %d\n", port);
}

CUDPNet::~CUDPNet()
{
	closeConnection();
}

void CUDPNet::closeConnection()
{
	if(m_Socket >= 0) closeSocket(m_Socket);
	m_Socket = -1;
	debugPrint("Disconnected\n");
}

bool CUDPNet::isConnected()
{
	return m_Socket >= 0;
}

unsigned int CUDPNet::getPort() const
{
	if(m_Socket < 0) return 0;
	struct sockaddr_in address;
	socklen_t length = sizeof(address);
	if(getsockname(m_Socket, (struct sockaddr *)&address, &length) != 0) return 0;
	return ntohs(address.sin_port);
}

bool CUDPNet::receiveData(unsigned int millisec)
{
	if(m_Socket < 0) return false;

	// Watch socket to see when it has input.
	struct pollfd pfd;
	pfd.fd = m_Socket;
	pfd.events = POLLIN;

	pfd.revents = 0;
	pollSocket(&pfd, millisec);
	if((pfd.revents & POLLIN) == 0)
	{
		//printf("poll() says: no data on socket     \n");
		return false;
	}

	//DO NOT clear the data!!!
	//m_ReceivedData.clear();

	struct sockaddr_in caddr;
	socklen_t clen = sizeof(caddr);

	const int len = 4096; //just for testing purposes. TODO: scan for MTU size (man ip(7))
	Uint8 buffer[len];

	//Receive. Not without a limit: somebody could send faster than we read
	for(int number = 0; number < MAX_MESSAGES; number++)
	{
		// receive message
		int n = recvfrom(m_Socket, (tSocketData *)buffer, len, 0, (struct sockaddr *)&caddr, &clen);

		if(n < 0) //nothing received
			break;

		CIPNumber ipnum;
		ipnum = caddr.sin_addr.s_addr;
		int portnr = ntohs(caddr.sin_port);

		if(!isKnown(ipnum, portnr)) continue;

		CBinBuffer binbuffer;
		for(unsigned int i = 0; i < (unsigned int)n; i++)
			binbuffer.push_back(Uint8(buffer[i]));

		m_ReceiveBuffer.push_back(CMessageBuffer());
		CMessageBuffer &msgbuf = m_ReceiveBuffer.back();
		msgbuf.setBuffer(binbuffer);
		msgbuf.setIP(ipnum);
		msgbuf.setPort(portnr);
	}

	return true;
}

bool CUDPNet::sendData(CMessageBuffer &data)
{
	if(m_Socket < 0) return false;

	//printf("Sending %s\n", data.dump().c_str());

	data.setCounter(m_SendCounter);
	m_SendCounter++;

	CIPNumber ipnum = data.getIP();

	Uint8 num8[4];
	for(unsigned int i = 0; i < 4; i++)
		num8[i] = ipnum[i];
	Uint32 num32;
	memcpy(&num32, num8, sizeof(num32));

	//printf("Sending to %d.%d.%d.%d port %d\n", num8[0], num8[1], num8[2], num8[3], data.getPort());

	struct in_addr a;
	a.s_addr = num32;

	struct sockaddr_in remoteCliAddr;
	remoteCliAddr.sin_family = AF_INET;
	remoteCliAddr.sin_addr = a;
	remoteCliAddr.sin_port = htons(data.getPort());

	unsigned int len = data.size();
	int rc = sendto(m_Socket, (tSocketData *)data.data(), len, 0,
		(struct sockaddr *)&remoteCliAddr,
		sizeof(remoteCliAddr));

	return (rc >= 0);
}

CIPNumber getBroadcastAddress()
{
	CIPNumber ret;
	ret = INADDR_BROADCAST;

	debugPrint("Broadcast address is %s\n", ret.toString().c_str());

	return ret;
}
