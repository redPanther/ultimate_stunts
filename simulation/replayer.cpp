/***************************************************************************
                          replayer.cpp  -  Recording and playing replay files
                             -------------------
    begin                : do dec 15 2005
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

#include "netmessages.h"

#include "replayer.h"

#define MAX_OBJECTS 256
#define MAX_CHOICE_SIZE 65536
#define MAGICHEADER "Ultimate Stunts replay format 0.7.4; network version " USNET_SEARCHFORSTUNTS_VERSION

CReplayer::CReplayer(const CPlayerControl *pctrl)
{
	m_PlayerControl = pctrl;

	//to make sure that we read or write on the first update():
	m_PreviousTime = theWorld->m_LastTime - 1000.0;
}

CReplayer::~CReplayer()
{
}

bool CReplayer::open(CString filename, bool write)
{
	if(!CDataFile::open(filename, write)) return false;

	bool ret = true;

	if(write)
	{
		if(fillHeaderInfo())
		{
			writeHeader();
		}
		else
		{
			ret = false;
		}
	}
	else
	{
		if(!readHeader()) ret = false;
	}

	if(!ret)
		close();

	return ret;
}

bool CReplayer::update()
{
	float now = theWorld->m_LastTime;

	if(now < m_PreviousTime - 5.0) //then we obviously started a new game with the same replayer object
		m_PreviousTime = now;

	if(m_Write)
	{
		//if some amount of time has passed:
		if(now >= m_PreviousTime + 0.01) //max. 100 times per second
		{
			m_PreviousTime = now;

			writel(now);
			writeData();
		}
	}
	else
	{
		while(now > m_PreviousTime)
			if(!readFrame(m_PreviousTime)) return false;
	}

	return true;
}

bool CReplayer::readFrame(float &time, bool exact)
{
	time = readl().toFloat();
	return readData(exact);
}

bool CReplayer::isStuntRace() const
{
	return !m_ObjectList.empty() && m_ObjectList[0].m_Parameters.getValue("stunt_race", "") == "true";
}

void CReplayer::rewind()
{
	reopen();
	m_ObjectList.clear();
	readHeader();
	m_PreviousTime = -1000.0;
}

void CReplayer::goBack(long recordedSize)
{
	if(!m_Write) return;
	cutOff(recordedSize);
	m_PreviousTime = theWorld->m_LastTime;
}

bool CReplayer::fillHeaderInfo()
{
	CTrack *track = theWorld->getTrack();

	if(track == nullptr || m_PlayerControl == nullptr) return false;

	m_TrackFile = track->getFilename();
	m_ObjectList = m_PlayerControl->getChoiceList();

	//The first car also gets the weather; older versions ignore this
	if(!m_ObjectList.empty())
	{
		theWorld->m_Conditions.addTo(m_ObjectList[0].m_Parameters);
		if(theWorld->m_StuntMode) m_ObjectList[0].m_Parameters.setValue("stunt_race", "true");
	}

	return true;
}

void CReplayer::writeHeader()
{
	//magic header
	writel(MAGICHEADER);

	//track file
	writel(m_TrackFile);

	//object choices
	writel((unsigned int)(m_ObjectList.size()));
	for(unsigned int i = 0; i < m_ObjectList.size(); i++)
	{
		CBinBuffer b;
		m_ObjectList[i].getData(b);
		writel((unsigned int)(b.size()));
		writeBytes(b);
	}

	/*
	//Object chunk sizes
	m_FrameChunkSize = 0;
	vector<CDataObject *> objs = theWorld->getObjectArray(CDataObject::eMovingObject);
	for(unsigned int i=0; i < objs.size(); i++)
	{
		CBinBuffer b;
		CMovingObject *mo = (CMovingObject *)objs[i];
		mo->getData(b);
		unsigned int s = b.size();
		m_ObjectChunkSize.push_back(s);
		m_FrameChunkSize += s;
		writel(s);
	}
	*/
}

bool CReplayer::readHeader()
{
	//magic header
	CString line = readl();
	if(line != MAGICHEADER)
		return false;

	//track file
	m_TrackFile = readl();

	//object choices
	const int numObjects = readl().toInt();
	if(numObjects < 1 || numObjects > MAX_OBJECTS) return false;
	for(int i = 0; i < numObjects; i++)
	{
		CObjectChoice oc;
		const unsigned int size = readl().toInt();
		if(size < 1 || size > MAX_CHOICE_SIZE) return false;
		CBinBuffer b = readBytes(size);
		if(b.size() != size) return false;
		unsigned int pos = 0;
		if(!oc.setData(b, pos) || b.isBeyondEnd(pos)) return false;
		m_ObjectList.push_back(oc);
	}

	/*
	//Object chunk sizes
	m_FrameChunkSize = 0;
	vector<CDataObject *> objs = theWorld->getObjectArray(CDataObject::eMovingObject);
	for(unsigned int i=0; i < numObjects; i++)
	{
		unsigned int s = readl().toInt();
		m_ObjectChunkSize.push_back(s);
		m_FrameChunkSize += s;
	}
	*/

	return true;
}

void CReplayer::writeData()
{
	//the moving objects:
	std::vector<CDataObject *> objs = theWorld->getObjectArray(CDataObject::eMovingObject);

	for(unsigned int i = 0; i < objs.size(); i++)
	{
		CBinBuffer header, data;

		CMovingObject *mo = (CMovingObject *)objs[i];
		if(mo->m_Ghost) continue;
		mo->getData(data);

		header += (Uint16)data.size();

		writeBytes(header);
		writeBytes(data);
	}
}

bool CReplayer::readData(bool exact)
{
	//the moving objects:
	std::vector<CDataObject *> objs = theWorld->getObjectArray(CDataObject::eMovingObject);

	for(unsigned int i = 0; i < objs.size(); i++)
	{
		if(((const CMovingObject *)objs[i])->m_Ghost) continue; //not recorded, see writeData()
		unsigned int pos = 0;

		CBinBuffer header = readBytes(2); //16 bits
		if(header.size() < 2) //reached end of file
			return false;

		unsigned int dataSize = header.getUint16(pos);
		CBinBuffer data = readBytes(dataSize);
		if(data.size() != dataSize) return false; //the end is missing

		CMovingObject *mo = (CMovingObject *)objs[i];
		mo->m_AllCollisions.clear();
		mo->m_AnyTime = true;
		mo->m_ExactData = exact;

		pos = 0;
		if(!(mo->setData(data, pos)))
			return false;
	}

	return true;
}
