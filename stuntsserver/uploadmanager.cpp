/***************************************************************************
                          uploadmanager.cpp  -  Managing the file requests of clients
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

#include <algorithm>

#include "uploadmanager.h"

#include "main.h"
#include "netfilecontrol.h"

//Clients ask for one file after the other
static const unsigned int MAX_FILES_PER_CLIENT = 4;

int CUploadManager::addFileRequest(unsigned int client, const CString &file)
{
	if(!isTransferFile(file))
	{
		printf("Client %u has asked for a file that is not part of the game\n", client);
		return 0;
	}

	unsigned int number = 0;
	for(const SFile &f : m_UploadQueue)
	{
		if(f.client != client) continue;
		if(f.name == file) return 1; //it is already on its way
		number++;
	}
	if(number >= MAX_FILES_PER_CLIENT) return 0;

	SFile f;
	f.client = client;
	f.name = file;
	f.file = std::make_unique<CDataFile>();
	if(!f.file->open(file)) return 0; //we don't have the file
	long size = f.file->getSize();
	if(size <= 0 || size > long(MAX_TRANSFER_SIZE)) return 0;
	f.size = size;
	m_UploadQueue.push_back(std::move(f));
	return 1; //we have the file
}

bool CUploadManager::sendNextChunk()
{
	if(m_UploadQueue.empty()) return false;

	//One who doesn't answer must not stop the others
	unsigned int tried = 0;
	for(;; tried++, m_ClientSchedule++)
	{
		if(tried >= m_UploadQueue.size()) return false;
		if(m_ClientSchedule >= m_UploadQueue.size()) m_ClientSchedule = 0;
		if(networkthread.canTakeChunk(m_UploadQueue[m_ClientSchedule].client)) break;
	}

	SFile &f = m_UploadQueue[m_ClientSchedule];
	CFileChunk c;
	c.m_Filename = f.name;
	c.m_ChunkID = f.nextChunk++;
	c.m_FileSize = f.size;
	c.m_Data = f.file->readBytes(FILECHUNK_SIZE);
	const unsigned int position = c.m_ChunkID * FILECHUNK_SIZE + c.m_Data.size();

	CMessageBuffer b = c.getBuffer();
	b.setAC(1);
	bool sent = !c.m_Data.empty() && networkthread.sendToClientNumber(b, f.client);

	//Ready, or the client has left, or somebody has made the file shorter
	if(!sent || position >= f.size)
		m_UploadQueue.erase(m_UploadQueue.begin() + m_ClientSchedule);
	else
		m_ClientSchedule++;
	return true;
}

void CUploadManager::removeClient(unsigned int client)
{
	m_UploadQueue.erase(std::remove_if(m_UploadQueue.begin(), m_UploadQueue.end(), [client](const SFile &f)
							{ return f.client == client; }),
		m_UploadQueue.end());
}
