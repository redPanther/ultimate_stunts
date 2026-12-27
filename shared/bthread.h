/***************************************************************************
                          bthread.h  - bones's thread classes
                             -------------------
    begin                : Sun Sep 1 2002
    copyright            : (C) 2002 by bones
    email                : martin@euraf.com
 ***************************************************************************/

/***************************************************************************
 *                                                                         *
 *   This program is free software; you can redistribute it and/or modify  *
 *   it under the terms of the GNU General Public License as published by  *
 *   the Free Software Foundation; either version 2 of the License, or     *
 *   (at your option) any later version.                                   *
 *                                                                         *
 ***************************************************************************/

#ifndef bthread_H
#define bthread_H

#include <atomic>
#include <mutex>
#include <thread>

class CBThread
{
public:
	CBThread();
	virtual ~CBThread();

	std::atomic<bool> m_terminate; // threadFunc() has to return if this is set to true

	bool start();
	bool stop();
	bool isRunning();

	virtual void threadFunc() = 0;

private:
	void run();

	std::mutex m_Mutex; // several threads can start and stop this one
	std::thread m_Thread;
	std::atomic<bool> m_Running;
};


//
// bcriticalsection
//
class CBCriticalSection
{
public:
	void enter() { m_mutex.lock(); }
	void leave() { m_mutex.unlock(); }

private:
	std::mutex m_mutex;
};

#endif
