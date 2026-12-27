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

#include <algorithm>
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

const unsigned int MAX_CLIENTS = 32, MAX_CLIENTS_PER_ADDRESS = 12, MAX_PLAYERS = 64, MAX_PLAYERS_PER_CLIENT = 8,
				   MAX_PLAYERS_PER_ADDRESS = 16; //so one computer can't take all places

class CClientList : public CCriticalVector<CClient>
{
public:
	CClientList()
	{
		AIrequests = 0;
		minPlayers = 2;
	}

	//false: this client, or its computer, has enough players
	bool canHaveMorePlayers_safe(unsigned int ID)
	{
		enter();
		const bool ret = canHaveMorePlayers(ID);
		leave();
		return ret;
	}

	int addRequest_safe(unsigned int ID, const CObjectChoice &oc)
	{
		int ret = -1;
		enter();
		if(canHaveMorePlayers(ID))
		{
			if(!m_FreeRequests.empty())
			{
				ret = m_FreeRequests.back();
				m_FreeRequests.pop_back();
				playerRequests[ret] = oc;
			}
			else if(playerRequests.size() < MAX_PLAYERS)
			{
				playerRequests.push_back(oc);
				ret = playerRequests.size() - 1;
			}
			if(ret >= 0) operator[](ID).playerRequests.push_back(ret);
		}
		leave();
		return ret;
	}

	//The numbers of the others must not change, so somebody else can have these places. Lock it before.
	void releaseRequests(unsigned int ID)
	{
		vector<int> &requests = operator[](ID).playerRequests;
		m_FreeRequests.insert(m_FreeRequests.end(), requests.begin(), requests.end());
		requests.clear();

		//At the end, nobody needs them any more
		while(!playerRequests.empty())
		{
			auto last = std::find(m_FreeRequests.begin(), m_FreeRequests.end(), int(playerRequests.size()) - 1);
			if(last == m_FreeRequests.end()) break;
			m_FreeRequests.erase(last);
			playerRequests.pop_back();
		}
	}

	//When the race starts. Lock it before.
	void clearRequests()
	{
		playerRequests.clear();
		m_FreeRequests.clear();
	}

	//With AI players, without those who have left. Lock it before.
	unsigned int countPlayers() const { return playerRequests.size() - m_FreeRequests.size() + AIrequests; }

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
		ret = countPlayers() >= minPlayers;
		leave();
		return ret;
	}

	vector<CObjectChoice> playerRequests;
	unsigned int AIrequests;
	unsigned int minPlayers;

private:
	bool canHaveMorePlayers(unsigned int ID) const
	{
		if(ID >= size() || operator[](ID).playerRequests.size() >= MAX_PLAYERS_PER_CLIENT) return false;
		unsigned int same = 0;
		for(const CClient &c : *this)
			if(c.ip == operator[](ID).ip) same += c.playerRequests.size();
		return same < MAX_PLAYERS_PER_ADDRESS;
	}

	vector<int> m_FreeRequests; //places in playerRequests
};

#endif
