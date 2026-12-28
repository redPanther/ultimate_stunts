/***************************************************************************
                          confirmation.h  -  Confirming that a package has arrived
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

#ifndef CONFIRMATION_H
#define CONFIRMATION_H

#include "message.h"

/**
  *@author CJP
  */

class CConfirmation : public CMessage
{
public:
	CMessageBuffer::eMessageType m_MessageType;
	Uint16 m_Counter = 0;
	Uint8 m_ReturnValue = 0;

	bool setData(const CBinBuffer &b, unsigned int &pos) override
	{
		m_MessageType = CMessageBuffer::toType(b.getUint8(pos));
		m_Counter = b.getUint16(pos);
		m_ReturnValue = b.getUint8(pos);
		return true;
	}

	CBinBuffer &getData(CBinBuffer &b) const override
	{
		b += (Uint8)m_MessageType;
		b += m_Counter;
		b += m_ReturnValue;
		return b;
	}

	CMessageBuffer::eMessageType getType() const override { return CMessageBuffer::confirmation; }
};

#endif
