/***************************************************************************
                          networkthread.h  -  Listening to messages from clients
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

#ifndef NETWORKTHREAD_H
#define NETWORKTHREAD_H

#include "bthread.h"
#include "stuntsnet.h"
#include "client.h"
#include "criticalvector.h"
#include "uploadmanager.h"

//Message types:
#include "chatmessage.h"
#include "textmessage.h"
#include "objectchoice.h"

/**
  *@author CJP
  */

class CNetworkThread : public CBThread
{
public:
	CNetworkThread();
	~CNetworkThread() override;

	void setPort(unsigned int port);
	unsigned int getPort()
	{ return m_Port; }

	void setServerName(const CString &servername);
	CString getServerName()
	{ return m_ServerName; }

	void threadFunc() override;

	//thrrad-safe sending of messages:
	void sendToClient(const CMessageBuffer &b, unsigned int ID);
	bool sendToClientNumber(const CMessageBuffer &b, unsigned int number); //false: it has left
	bool canTakeChunk(unsigned int number); //only for the upload manager, in this thread
	void sendToPlayer(const CMessageBuffer &b, unsigned int ID);
	void sendToAll(const CMessageBuffer &b);
	void sendToClient(const CString &s, unsigned int ID);
	void sendToPlayer(const CString &s, unsigned int ID);
	void sendToAll(const CString &s);

	float getFPS() { return m_FPS; }

protected:
	unsigned int m_Port;
	CString m_ServerName;
	CStuntsNet *m_Net = nullptr;

	CUploadManager m_UploadManager;

	CCriticalVector<CMessageBuffer> m_OutputBuffer;


	int identify(const CIPNumber &ip, unsigned int port);
	Uint8 addClient(const CIPNumber &ip, unsigned int port);
	void removeClient(unsigned int ID);
	bool removeSilentClient(); //one who keeps places for players
	unsigned int m_NextClientNumber = 1;
	float m_LastReply = 0.0; //to somebody who is looking for servers

	Uint8 processMessage(const CMessageBuffer &buffer);
	Uint8 processMessage(int ID, const CString &message);

	CTimer m_Timer; //for the FPS counter
	float m_FPS = 0.0;
};

#endif
