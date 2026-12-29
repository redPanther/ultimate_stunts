/***************************************************************************
                          networkthread.cpp  -  Listening to messages from clients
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

#include <algorithm>
#include <unistd.h>

#include "main.h"
#include "usmacros.h"
#include "netfilecontrol.h"
#include "netmessages.h"
#include "utf8.h"

#include "networkthread.h"

static const float CLIENT_TIMEOUT = 30.0; //s; clients of a race send something all the time
static const float CONFIRMATION_TIMEOUT = 5.0; //s; afterwards, a message is lost
static const unsigned int MAX_UNCONFIRMED = 128; //for every client
static const float JOIN_TIMEOUT = 5.0; //s; only used if there is no room for another one

//Only cars of the game. The color is the only setting that is not up to the server
static bool isAllowed(CObjectChoice &choice)
{
	const CString &file = choice.m_Filename;
	if(!isTransferFile(file) || file.mid(0, 5) != "cars/" || file.right(5) != ".conf" || !dataFileExists(file)) return false;
	choice.m_Parameters.erase(std::remove_if(choice.m_Parameters.begin(), choice.m_Parameters.end(), [](const SParameter &p)
								  { return p.name != "color"; }),
		choice.m_Parameters.end());
	choice.m_PlayerName = utf8Left(choice.m_PlayerName, 40);
	return true;
}

CNetworkThread::CNetworkThread()
{
	//defaults:
	m_Port = DEFAULTPORT;
	m_ServerName = "Ultimate Stunts";
}

CNetworkThread::~CNetworkThread()
{
	stop();
}

void CNetworkThread::setPort(unsigned int port)
{
	if(isRunning())
	{
		stop();
		m_Port = port;
		//and do some other things, like clearing the player list
		start();
	}
	else
	{
		m_Port = port;
		//and do some other things, like clearing the player list
	}
}

void CNetworkThread::setServerName(const CString &servername)
{
	//TODO: some locking for thread safety
	m_ServerName = servername;
}

void CNetworkThread::sendToClient(const CMessageBuffer &b, unsigned int ID)
{
	Clients.enter();
	if(ID >= Clients.size())
	{
		Clients.leave();
		return;
	}
	CIPNumber ip = Clients[ID].ip;
	unsigned int port = Clients[ID].port;
	Clients.leave();

	m_OutputBuffer.enter();
	m_OutputBuffer.push_back(b);
	CMessageBuffer &breal = m_OutputBuffer.back();
	breal.setIP(ip);
	breal.setPort(port);
	m_OutputBuffer.leave();
}

bool CNetworkThread::sendToClientNumber(const CMessageBuffer &b, unsigned int number)
{
	int ID = -1;
	Clients.enter();
	for(unsigned int i = 0; i < Clients.size(); i++)
		if(Clients[i].number == number) ID = i;
	Clients.leave();
	if(ID >= 0) sendToClient(b, ID); //only this thread removes clients
	return ID >= 0;
}

//Also true if the client has left: then sending fails, and the file is removed
bool CNetworkThread::canTakeChunk(unsigned int number)
{
	CIPNumber ip;
	int port = -1;
	Clients.enter();
	for(const CClient &c : Clients)
		if(c.number == number)
		{
			ip = c.ip;
			port = c.port;
		}
	Clients.leave();
	return m_Net->getReliableQueueSize(ip, port) < MAX_UNCONFIRMED;
}

void CNetworkThread::sendToPlayer(const CMessageBuffer & /*b*/, unsigned int /*ID*/)
{
	//TODO
}

void CNetworkThread::sendToAll(const CMessageBuffer &b)
{
	Clients.enter();
	m_OutputBuffer.enter();
	for(unsigned int ID = 0; ID < Clients.size(); ID++)
	{
		CIPNumber ip = Clients[ID].ip;
		unsigned int port = Clients[ID].port;

		m_OutputBuffer.push_back(b);
		CMessageBuffer &breal = m_OutputBuffer.back();
		breal.setIP(ip);
		breal.setPort(port);
	}
	m_OutputBuffer.leave();
	Clients.leave();
}

void CNetworkThread::sendToClient(const CString &s, unsigned int ID)
{
	CTextMessage tm;
	tm.m_Message = s;
	CMessageBuffer b = tm.getBuffer();
	sendToClient(b, ID);
}

void CNetworkThread::sendToPlayer(const CString &s, unsigned int ID)
{
	CTextMessage tm;
	tm.m_Message = s;
	CMessageBuffer b = tm.getBuffer();
	sendToPlayer(b, ID);
}

void CNetworkThread::sendToAll(const CString &s)
{
	CTextMessage tm;
	tm.m_Message = s;
	CMessageBuffer b = tm.getBuffer();
	sendToAll(b);
}


void CNetworkThread::threadFunc()
{
	m_Net = new CStuntsNet(m_Port);

	while(!m_terminate)
	{
		usleep(10000); //< 100 fps

		//FPS:
		float dt = m_Timer.getdt(0.00001);
		float fpsnu = 1.0 / dt;
		m_FPS = 0.9 * m_FPS + 0.1 * fpsnu;

		//File transfer:
		m_Net->forgetOldUnconfirmed(CONFIRMATION_TIMEOUT);
		for(unsigned int i = 0; i < 8; i++)
			m_UploadManager.sendNextChunk();

		//send data
		m_OutputBuffer.enter();
		for(unsigned int i = 0; i < m_OutputBuffer.size(); i++)
			if(m_OutputBuffer[i].getAC() != 0)
			{
				m_Net->sendDataReliable(m_OutputBuffer[i], false);
			} //reliable, but don't wait
			else
			{
				m_Net->sendData(m_OutputBuffer[i]);
			} //unreliable
		m_OutputBuffer.clear();
		m_OutputBuffer.leave();

		//Resending reliable data, if necessary
		m_Net->resendUnconfirmed();

		//receive data
		if(m_Net->receiveData())
		{
			for(unsigned int i = 0; i < m_Net->m_ReceiveBuffer.size(); i++)
			{
				CMessageBuffer &b = m_Net->m_ReceiveBuffer[i];
				Uint8 ret = processMessage(b);
				if(b.getAC() != 0)
					m_Net->sendConfirmation(b, ret);
			}

			m_Net->m_ReceiveBuffer.clear();
		}
	}

	delete m_Net;
	m_Net = nullptr;
}

Uint8 CNetworkThread::processMessage(const CMessageBuffer &buffer)
{
	int ID = identify(buffer.getIP(), buffer.getPort());
	if(ID < 0) //unknown
	{
		//Some commands can be sent by unknown clients
		if(buffer.getType() == CMessageBuffer::textMessage || buffer.getType() == CMessageBuffer::chat //debugging
		)
		{
			CTextMessage t;
			if(!t.setBuffer(buffer)) return 1;
			//printf("Received text message: %s\n", t.m_Message.c_str());

			if(t.m_Message == USNET_JOIN) return addClient(buffer.getIP(), buffer.getPort());

			if(t.m_Message == USNET_SEARCHFORSTUNTS_VERSION) //a broadcast message searching for a server
			{
				//The address can be wrong, so don't send much, and don't wait for a confirmation
				float now = CTimer::getTime();
				if(now - m_LastReply < 0.02 && now >= m_LastReply) return 1;
				m_LastReply = now;

				//send a reply
				CTextMessage t2;
				t2.m_Message = USNET_ULTIMATESTUNTS_SERVER + utf8Left(m_ServerName, 40);
				CMessageBuffer b2 = t2.getBuffer();
				b2.setAC(0);
				b2.setIP(buffer.getIP());
				b2.setPort(buffer.getPort());
				m_Net->sendData(b2);
				//printf("Sent reply: %s\n", t2.m_Message.c_str());

				return 0;
			}
		}

		return 1;
	}

	Clients.enter();
	Clients[ID].lastMessage = CTimer::getTime();
	Clients[ID].active = true;
	Clients.leave();

	switch(buffer.getType())
	{
		/*
		Unsupported:
		badMessage
		dummyMessage
		movingObject
		movObjInput
		car
		confirmation
		fileChunk
		*/
		case CMessageBuffer::movObjInput:
		{
			//Everybody only drives their own cars
			unsigned int pos = 0;
			if(!Clients.hasPlayer_safe(ID, buffer.getData().getUint8(pos))) return 1;
			gamecorethread.processInput(buffer);
			return 0;
		}
			break;
		case CMessageBuffer::objectChoice:
		{
			consolethread.write(CString("New player request from client ") + ID);
			CObjectChoice oc;
			if(!oc.setBuffer(buffer) || !isAllowed(oc)) return OBJECTCHOICE_REFUSED;
			int ret = Clients.addRequest_safe(ID, oc);
			//If the server is full. Nobody has to go for one who has enough already
			if(ret < 0 && Clients.canHaveMorePlayers_safe(ID) && removeSilentClient())
				ret = Clients.addRequest_safe(identify(buffer.getIP(), buffer.getPort()), oc); //the ID can be another one now

			if(Clients.reachedMinimum_safe())
				gamecorethread.GO_minPlayers(); //giving permission to start the game

			if(ret < 0) return OBJECTCHOICE_REFUSED;
			return ret;
		}
		break;
		case CMessageBuffer::textMessage:
		{
			CTextMessage t;
			if(!t.setBuffer(buffer)) return 1;
			return processMessage(ID, t.m_Message);
		}
		break;
		case CMessageBuffer::chat:
		{
			CChatMessage c;
			if(!c.setBuffer(buffer)) return 1;
			consolethread.write(CString("Chat Message from ") + ID + c.m_Message.c_str());
			break;
		}
		default:
			consolethread.write(CString() +
				"Unknown Message type received:\n" +
				"  IP number = " + buffer.getIP().toString() + "\n  Port number = " +
				buffer.getPort() + "\n  Raw data:\n" +
				buffer.dump() + "\n  type nr = " +
				buffer.getType() + "\n");
	}

	return 255;
}

int CNetworkThread::identify(const CIPNumber &ip, unsigned int port)
{
	Clients.enter();
	for(unsigned int i = 0; i < Clients.size(); i++)
	{
		CClient &c = Clients[i];
		if(c.ip == ip && c.port == port)
		{
			Clients.leave();
			return i;
		}
	}
	Clients.leave();

	return -1;
}

Uint8 CNetworkThread::addClient(const CIPNumber &ip, unsigned int port)
{
	const float now = CTimer::getTime();
	Clients.enter();
	unsigned int same = 0;
	for(unsigned int i = 0; i < Clients.size(); i++)
		if(Clients[i].ip == ip) same++;
	const bool manyOfThis = same >= MAX_CLIENTS_PER_ADDRESS;
	if(manyOfThis || Clients.size() >= MAX_CLIENTS)
	{
		//Is there one who hasn't said anything for a long time? Those who have only joined
		//don't get so much time.
		int oldest = -1;
		float rest = 0.0;
		for(unsigned int i = 0; i < Clients.size(); i++)
		{
			const CClient &c = Clients[i];
			const float r = c.lastMessage + (c.active ? CLIENT_TIMEOUT : JOIN_TIMEOUT) - now;
			if(r >= rest || (manyOfThis && !(c.ip == ip))) continue;
			rest = r;
			oldest = i;
		}
		Clients.leave();
		if(oldest < 0) return 1;
		removeClient(oldest);
		Clients.enter();
	}

	CClient c;
	c.number = m_NextClientNumber++;
	c.lastMessage = now;
	c.ip = ip;
	c.port = port;
	Clients.push_back(c);
	Clients.leave();
	consolethread.write(CString("Client added: ") + ip.toString() + ":" + port);
	return 0;
}

//Players, moving objects etc. still exist, but the input is not updated anymore
void CNetworkThread::removeClient(unsigned int ID)
{
	Clients.enter();
	const unsigned int number = Clients[ID].number, port = Clients[ID].port;
	const CIPNumber ip = Clients[ID].ip;
	Clients.releaseRequests(ID);
	Clients.erase(Clients.begin() + ID);
	Clients.leave();
	m_UploadManager.removeClient(number);
	m_Net->forgetUnconfirmed(ip, port);
}

bool CNetworkThread::removeSilentClient()
{
	const float now = CTimer::getTime();
	int silent = -1;
	Clients.enter();
	for(unsigned int i = 0; i < Clients.size(); i++)
		if(!Clients[i].playerRequests.empty() && now - Clients[i].lastMessage > CLIENT_TIMEOUT) silent = i;
	Clients.leave();
	if(silent < 0) return false;
	removeClient(silent);
	return true;
}

Uint8 CNetworkThread::processMessage(int ID, const CString &message)
{
	if(message == USNET_PING)
	{
		//consolethread.write("Received PING message");
		//just send the confirmation
		;
	}
	else if(message == USNET_LEAVE)
	{
		removeClient(ID);
	}
	else if(message == USNET_READY)
	{
		Clients.enter();
		Clients[ID].ready = true;
		Clients[ID].ignored = false;
		Clients.leave();
	}
	else if(message == USNET_OBJECTS)
	{
		//sendToClient() locks the clients, and that is not allowed while the choices are locked
		ObjectChoices.enter();
		std::vector<CObjectChoice> choices = ObjectChoices;
		ObjectChoices.leave();
		for(CObjectChoice &choice : choices)
			sendToClient(choice.getBuffer(), ID); //puts on the queue
		CObjectChoice ender;
		ender.m_ObjType = CMessageBuffer::badMessage;
		CMessageBuffer b = ender.getBuffer();
		sendToClient(b, ID); //puts on the queue
	}
	else if(message == USNET_STATUS)
	{
		CTextMessage tm;
		tm.m_Message = USNET_STATUS + gamecorethread.getGameStatus();
		CMessageBuffer b = tm.getBuffer();
		b.setAC(0);
		sendToClient(b, ID); //puts on the queue
	}
	else if(message.mid(0, CString(USNET_GET).length()) == USNET_GET)
	{
		CString filename = message.mid(CString(USNET_GET).length());
		return m_UploadManager.addFileRequest(Clients[ID].number, filename); //return: do we have the file?
	}
	else
	{
		printf("TextMessage from client %d: %s\n",
			ID, message.c_str());
	}

	return 0;
}
