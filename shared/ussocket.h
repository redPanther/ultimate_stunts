/***************************************************************************
 *                                                                         *
 *   This program is free software; you can redistribute it and/or modify  *
 *   it under the terms of the GNU General Public License as published by  *
 *   the Free Software Foundation; either version 2 of the License, or     *
 *   (at your option) any later version.                                   *
 *                                                                         *
 ***************************************************************************/

#ifndef USSOCKET_H
#define USSOCKET_H

//The few differences between the sockets of Windows and of all other systems

#ifdef _WIN32

#include "uswindows.h"

#include <winsock2.h>
#include <ws2tcpip.h>

inline bool startSockets()
{
	static const bool ok = []()
	{
		WSADATA data;
		return WSAStartup(MAKEWORD(2, 2), &data) == 0;
	}();
	return ok;
}

inline void closeSocket(int s) { closesocket(s); }
inline int readSocket(int s, void *data, int size) { return recv(s, (char *)data, size, 0); }
inline int writeSocket(int s, const void *data, int size) { return send(s, (const char *)data, size, 0); }
inline void setNonBlocking(int s)
{
	u_long on = 1;
	ioctlsocket(s, FIONBIO, &on);
}
inline int pollSocket(pollfd *fd, int millisec) { return WSAPoll(fd, 1, millisec); }

typedef char tSocketData;

#else

#include <arpa/inet.h>
#include <fcntl.h>
#include <netdb.h>
#include <netinet/in.h>
#include <poll.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <unistd.h>

inline bool startSockets() { return true; }
inline void closeSocket(int s) { close(s); }
inline int readSocket(int s, void *data, int size) { return read(s, data, size); }
inline int writeSocket(int s, const void *data, int size) { return write(s, data, size); }
inline void setNonBlocking(int s) { fcntl(s, F_SETFL, O_NONBLOCK); }
inline int pollSocket(pollfd *fd, int millisec) { return poll(fd, 1, millisec); }

typedef void tSocketData;

#endif

#endif
