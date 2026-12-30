/***************************************************************************
                          netfilecontrol.cpp  -  Automatic downloading + uploading of data files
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

#include <algorithm>
#include <cstdio>

#include "netfilecontrol.h"
#include "debug.h"

#include "clientnet.h"
#include "filechunk.h"
#include "datafile.h"
#include "netmessages.h"

bool isTransferFile(const CString &name)
{
	if(name == LAST_REPLAY_FILE) return true; //the client looks at the race of the server

	bool known = false;
	for(const char *folder : {"cars/", "environment/", "misc/", "textures/", "tiles/", "tracks/"})
		if(name.find(folder) == 0) known = true;
	if(!known) return false;

	//Backslashes and colons have a meaning in Windows
	for(unsigned char c : name)
		if(c < ' ' || c == 127 || c == '\\' || c == ':') return false;

	//Neither empty parts, nor hidden files, "." or "..". Windows ignores dots and spaces at the end
	CString rest = name;
	while(true)
	{
		int slash = rest.inStr('/');
		CString part = slash < 0 ? rest : rest.mid(0, slash);
		if(part == "" || part[0] == '.' || part.back() == '.' || part.back() == ' ') return false;
		if(slash < 0) return true;
		rest = rest.mid(slash + 1);
	}
}

CNetFileControl::CNetFileControl() : CFileControl(false)
{
	m_OriginalFileControl = theFileControl;
	theFileControl = this;
	m_Network = nullptr;
}

CNetFileControl::~CNetFileControl()
{
	theFileControl = m_OriginalFileControl;
}

void CNetFileControl::setNetwork(CClientNet *net)
{
	m_Network = net;
}

CString CNetFileControl::getLongFilename(const CString &shortName)
{
	CString localfile = m_OriginalFileControl->getLongFilename(shortName);

	//TODO: check if this is the same file as on the server
	if(localfile != "") return localfile;

	//Just in cases when there is no network available (should not happen here)
	if(m_Network == nullptr)
		return "";

	if(!isTransferFile(shortName)) return "";

	//File transfer over network
	int retID = m_Network->sendTextMessage(CString(USNET_GET) + shortName); //requesting the file
	if(retID > 0) //It has the file
	{
		CFileChunk theChunk;

		debugPrint("Downloading file %s\n", shortName.c_str());

		//Downloading the first chunk
		while(theChunk.m_Filename != shortName)
		{
			//the first chunk, timeout of 5 seconds
			CMessageBuffer *buf = m_Network->receiveExpectedData(CMessageBuffer::fileChunk, 5000);

			if(buf == nullptr)
			{
				printf("  Warning: server didn't send file %s\n", shortName.c_str());
				return ""; //server didn't send any chunk
			}

			m_Network->sendConfirmation(*buf, 0);

			if(!theChunk.setBuffer(*buf)) theChunk.m_Filename = "";
			delete buf;
		}

		//File properties
		const unsigned int fileSize = theChunk.m_FileSize;
		if(fileSize > MAX_TRANSFER_SIZE)
		{
			printf("  Warning: file %s is too big\n", shortName.c_str());
			return "";
		}
		const unsigned int numChunks = (fileSize + FILECHUNK_SIZE - 1) / FILECHUNK_SIZE; //the last one can be smaller
		auto isValid = [&](const CFileChunk &chunk)
		{
			return chunk.m_FileSize == fileSize && chunk.m_ChunkID < numChunks &&
				chunk.m_Data.size() == std::min<unsigned int>(FILECHUNK_SIZE, fileSize - FILECHUNK_SIZE * chunk.m_ChunkID);
		};
		if(!isValid(theChunk))
		{
			printf("  Warning: server sent wrong data for file %s\n", shortName.c_str());
			return "";
		}

		//The data buffer
		std::vector<CBinBuffer> receivedBuffers;
		receivedBuffers.resize(numChunks);
		receivedBuffers[theChunk.m_ChunkID] = theChunk.m_Data;
		unsigned int numReceived = 1;

		//Downloading the other chunks
		while(numReceived < numChunks)
		{
			CMessageBuffer *buf = m_Network->receiveExpectedData(CMessageBuffer::fileChunk, 5000);

			if(buf == nullptr)
			{
				printf("  Warning: downloading of file %s has stopped\n", shortName.c_str());
				return ""; //didn't receive any chunks anymore
			}

			m_Network->sendConfirmation(*buf, 0);

			bool complete = theChunk.setBuffer(*buf);
			delete buf;

			if(!complete || theChunk.m_Filename != shortName || !isValid(theChunk)) continue; //not a chunk for this file

			if(receivedBuffers[theChunk.m_ChunkID].size() == 0) //we receive this chunk for the first time
			{
				receivedBuffers[theChunk.m_ChunkID] = theChunk.m_Data;
				numReceived++;
				debugPrint("Downloading %s (%d / %d)\r", shortName.c_str(), numReceived, numChunks);
			}
		}

		debugPrint("Downloading %s finished, saving...\n", shortName.c_str());

		//Saving the file
		//First with another name, so that there is never a part of a file with the real name.
		//Renaming also replaces a link with this name, instead of writing where it points to.
		const CString tempName = shortName + ".part";
		deleteDataFile(tempName);
		CDataFile theFile;
		if(!theFile.open(tempName, true)) return "";
		for(unsigned int i = 0; i < receivedBuffers.size(); i++)
			theFile.writeBytes(receivedBuffers[i]);
		const CString temp = theFile.useExtern(), target = temp.mid(0, temp.length() - 5);
		if(rename(temp.c_str(), target.c_str()) != 0)
		{
			printf("  Warning: could not save file %s\n", shortName.c_str());
			deleteDataFile(tempName);
			return "";
		}
		return target;
	}

	return "";
}
