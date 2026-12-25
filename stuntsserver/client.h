/***************************************************************************
                          client.h  -  Some information about client programs
                             -------------------
    begin                : do jan 13 2005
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

#ifndef CLIENT_H
#define CLIENT_H

#include <vector>
namespace std
{
}
using namespace std;

#include "criticalvector.h"

#include "ipnumber.h"
#include "bthread.h"
#include "objectchoice.h"

class CClient
{
public:
	unsigned int number = 0; //never changes, unlike the place in the list
	float lastMessage = 0.0; //time
	bool active = false; //has sent something after joining. The address of a JOIN can be wrong
	CIPNumber ip;
	unsigned int port = 0;
	vector<int> players;
	vector<int> playerRequests;
	bool ready = false;
	bool ignored = false; //nobody waits for it
};

const unsigned int MAX_CLIENTS = 32, MAX_CLIENTS_PER_ADDRESS = 12, MAX_PLAYERS = 64, MAX_PLAYERS_PER_CLIENT = 8;

class CClientList : public CCriticalVector<CClient>
{
public:
	CClientList()
	{
		AIrequests = 0;
		minPlayers = 2;
	}

	int addRequest_safe(unsigned int ID, const CObjectChoice &oc)
	{
		int ret = -1;
		enter();
		if(ID < size() && operator[](ID).playerRequests.size() < MAX_PLAYERS_PER_CLIENT && playerRequests.size() < MAX_PLAYERS)
		{
			playerRequests.push_back(oc);
			ret = playerRequests.size() - 1;
			operator[](ID).playerRequests.push_back(ret);
		}
		leave();
		return ret;
	}

	//Whether a moving object belongs to a player of this client
	bool hasPlayer_safe(unsigned int ID, int object)
	{
		enter();
		bool ret = false;
		if(ID < size())
			for(int player : operator[](ID).players)
				if(player == object) ret = true;
		leave();
		return ret;
	}

	bool reachedMinimum_safe()
	{
		bool ret = false;
		enter();
		ret = playerRequests.size() + AIrequests >= minPlayers;
		leave();
		return ret;
	}

	vector<CObjectChoice> playerRequests;
	unsigned int AIrequests;
	unsigned int minPlayers;
};

#endif
