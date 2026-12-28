/***************************************************************************
                          stuntsnet.h  -  UDP + reliability layer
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

#ifndef STUNTSNET_H
#define STUNTSNET_H

/**
  *@author CJP
  */

#include <vector> //STL vector template
namespace std
{
}
using namespace std;

#include "udpnet.h"

class CStuntsNet : public CUDPNet
{
public:
	CStuntsNet(unsigned int port); //0 = take a free port (like for clients)
	~CStuntsNet() override;

	//Reliability functions:
	virtual int sendDataReliable(CMessageBuffer &data, bool wait = true);
	virtual bool sendConfirmation(const CMessageBuffer &buf, Uint8 returnValue);
	void resendUnconfirmed();

	//For the server, which doesn't wait for confirmations. They can get lost, or the other side has left.
	unsigned int getReliableQueueSize(const CIPNumber &ip, int port) const;
	void forgetUnconfirmed(const CIPNumber &ip, int port);
	void forgetOldUnconfirmed(float seconds);

	bool receiveData(unsigned int millisec = 1) override; //overload that catches confirmations

	//useful tools:
	CMessageBuffer *receiveExpectedData(CMessageBuffer::eMessageType type, unsigned int millisec);
	int sendTextMessage(const CString &msg);

protected:
	struct SUnconfirmed
	{
		CMessageBuffer message;
		float time;
	};
	vector<SUnconfirmed> m_UnconfirmedMessages;

	//Confirmation return value checking
	CMessageBuffer m_ReturnCheckMessage; //check for return value of this
	bool m_ReturnFound = false;
	int m_ReturnValue = 0;

	void processConfirmations();
	void sendConfirmations(); //send confirmations for all received reliable messages
};

#endif
