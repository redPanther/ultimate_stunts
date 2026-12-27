/***************************************************************************
                          uploadmanager.h  -  Managing the file requests of clients
                             -------------------
    begin                : ma nov 28 2005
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

#ifndef UPLOADMANAGER_H
#define UPLOADMANAGER_H

#include <memory>
#include <vector>

#include "cstring.h"
#include "datafile.h"
#include "filechunk.h"

/**
  *@author CJP
  */

//Sends files in small pieces. They are read while they are being sent.
class CUploadManager
{
public:
	//client: CClient::number. Result: 1 = the client gets the file
	int addFileRequest(unsigned int client, const CString &file);

	bool sendNextChunk(); //to the next client that can take one

	void removeClient(unsigned int client);

protected:
	struct SFile
	{
		unsigned int client = 0;
		CString name;
		std::unique_ptr<CDataFile> file;
		unsigned int size = 0, nextChunk = 0;
	};

	std::vector<SFile> m_UploadQueue;
	unsigned int m_ClientSchedule = 0;
};

#endif
