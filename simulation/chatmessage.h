/***************************************************************************
                          chatmessage.h  -  A chat message to all players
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

#ifndef CHATMESSAGE_H
#define CHATMESSAGE_H

#include "textmessage.h"

/**
  *@author CJP
  */

class CChatMessage : public CTextMessage
{
public:
	CChatMessage();
	~CChatMessage() override;

	//For network transfer & other stuff
	CBinBuffer &getData(CBinBuffer &b) const override; // returns class data as binbuffer
	bool setData(const CBinBuffer &b, unsigned int &pos) override; // rebuild class data from binbuffer

	CMessageBuffer::eMessageType getType() const override
	{ return CMessageBuffer::chat; }

	float m_SendTime; //moment of creation (relative to start of the game)
	int m_ToMovingObject = 0; //who should receive it, -1 = all
	bool m_IsMinor = false; //in the line for messages, instead of large in the middle of the screen
};

#endif
