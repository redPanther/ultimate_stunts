/***************************************************************************
                          netfilecontrol.h  -  Automatic downloading + uploading of data files
                             -------------------
    begin                : di aug 30 2005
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

#ifndef NETFILECONTROL_H
#define NETFILECONTROL_H

#include "filecontrol.h"

/**
  *@author CJP
  */

//The replay of the last race; the client gets the one of the server
#define LAST_REPLAY_FILE "last_race.repl"

class CClientNet;

//Whether a file may be sent over the network, and saved by the client: only the data that a
//race needs. All other names are refused, so that nobody can read or write files elsewhere.
bool isTransferFile(const CString &name);

//A server has bigger files only by mistake, or if it wants to fill the memory
const unsigned int MAX_TRANSFER_SIZE = 64 * 1024 * 1024;

class CNetFileControl : protected CFileControl
{
public:
	CNetFileControl();
	~CNetFileControl() override;

	void setNetwork(CClientNet *net);

	CString getLongFilename(const CString &shortName) override; //for reading only!

private:
	CFileControl *m_OriginalFileControl;

	CClientNet *m_Network;
};

#endif
