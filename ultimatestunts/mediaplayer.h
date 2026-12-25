/***************************************************************************
                          mediaplayer.h  -  Other music players on this computer
                             -------------------
    copyright            : (C) 2026 by the Ultimate Stunts developers
 ***************************************************************************/

/***************************************************************************
 *                                                                         *
 *   This program is free software; you can redistribute it and/or modify  *
 *   it under the terms of the GNU General Public License as published by  *
 *   the Free Software Foundation; either version 2 of the License, or     *
 *   (at your option) any later version.                                   *
 *                                                                         *
 ***************************************************************************/



#ifndef MEDIAPLAYER_H
#define MEDIAPLAYER_H

#include <condition_variable>
#include <mutex>
#include <string>
#include <thread>

#include "songinfo.h"

/*
Knows what another program is playing, for example Spotify, a browser or VLC, and can start its next
song. It uses MPRIS, which programs on Linux and FreeBSD offer over D-Bus. Everything happens in a
thread of its own, because a program can take very long to answer.
*/
class CMediaPlayer
{
public:
	struct SState
	{
		bool ready = false; //it has been looked at least once
		bool playing = false;
		CString player; //the name of the program
		SSongInfo song;
	};

	~CMediaPlayer() { stop(); }

	static bool isSupported(); //by this version of the game

	void start();
	void stop();
	bool isRunning() const { return m_Thread.joinable(); }

	SState getState() const;
	void next();

private:
	std::thread m_Thread;
	mutable std::mutex m_Mutex; //for everything below
	std::condition_variable m_Wake;
	SState m_State;
	bool m_Stop = false, m_Next = false;

	void run();
};

#endif
