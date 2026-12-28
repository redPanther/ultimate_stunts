/***************************************************************************
                          bthread.cpp  -  bones's thread classes
                             -------------------
    begin                : wo jan 12 2005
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

#include <system_error>

#include "bthread.h"

CBThread::CBThread() : m_terminate(false), m_Running(false)
{
}

CBThread::~CBThread()
{
	stop();
}

bool CBThread::start()
{
	std::lock_guard<std::mutex> lock(m_Mutex);
	if(m_Running) return false; // already running...
	if(m_Thread.joinable()) m_Thread.join(); // it has ended by itself

	m_terminate = false;
	m_Running = true;
	try
	{
		m_Thread = std::thread(&CBThread::run, this);
	}
	catch(const std::system_error &)
	{
		m_Running = false;
		return false;
	}
	return true;
}

bool CBThread::stop()
{
	std::lock_guard<std::mutex> lock(m_Mutex);
	if(!m_Thread.joinable()) return false; // no thread running
	m_terminate = true;
	m_Thread.join();
	return true;
}

bool CBThread::isRunning()
{
	return m_Running;
}

void CBThread::run()
{
	threadFunc();
	m_Running = false;
}
