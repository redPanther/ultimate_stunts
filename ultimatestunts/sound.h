/***************************************************************************
                          sound.h  -  The basic sound system
                             -------------------
    begin                : di feb 25 2003
    copyright            : (C) 2003 by CJP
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

#ifndef SOUND_H
#define SOUND_H

#include <vector>
namespace std
{
}
using namespace std;

#include "gamecamera.h"
#include "usmacros.h"

#include "soundworld.h"
#include "mediaplayer.h"
#include "music.h"
#include "world.h"

/**
  *@author CJP
  */

class CSound
{
public:
	CSound();
	~CSound();

	bool reloadConfiguration();

	void setCamera(const CCamera *cam)
	{ m_Camera = (CGameCamera *)cam; }

	//The intro and the menu have their own song, again and again. In a race, all songs are played.
	enum ePlace
	{
		eMenu,
		eIntro,
		eRace
	};
	void setPlace(ePlace place);
	ePlace getPlace() const { return m_Place; }

	void nextSong(); //for the user: of the game, or of another program

	//Returns true once for every song that can be heard. source: where it comes from, for the radio
	bool isNewSong(SSongInfo &song, CString &source);

	bool load(); //loads samples, using the world object
	void unload(); //unloads the world samples

	void update();

protected:
	const CGameCamera *m_Camera;
	float m_Roof = 0.0; //1.0 = the camera is in a tunnel

	bool m_NewSong = false;

	//Setting music_source: the game is silent while another program plays music
	CMediaPlayer m_OtherPlayer;
	CMediaPlayer::SState m_OtherState;
	bool m_UseOther = false, m_OtherPlays = false;
	unsigned int m_OtherTime = 0; //ms, when it played for the last time
	void updateMusic();
	void playNextSong();
	bool playFile(const CString &file);
	void stopMusic();

	CMusic *m_Music;
	CSoundObj *m_MusicObject;
	vector<CString> m_Playlist;
	unsigned int m_PlaylistItem;

	ePlace m_Place = eMenu;
	bool m_PlaceChanged = true;
	CString m_PlaceSong; //empty: play the list
	CString m_HeardSong; //of the last place, so that the list doesn't begin with the same one

	CSoundWorld *m_SoundWorld;

	int m_MusicVolume = 0, m_SoundVolume = 0, m_EngineVolume = 0;
};

#endif
