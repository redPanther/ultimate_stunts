/***************************************************************************
                          sound.cpp  -  The basic sound system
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

#ifdef HAVE_CONFIG_H
#include <config.h>
#endif

#include <algorithm>
#include <cstdlib>
#include <cmath>
#include <cstdio> //debugging

#ifdef FMOD_HEADER
#include <fmod/fmod.h>
#include <fmod/fmod_errors.h>
#endif

#ifdef OPENAL_HEADER
#include <AL/al.h>
#endif

#ifdef HAVE_LIBOPENAL
#include <ctime>

#include "aldevice.h"
#include "debug.h"
#endif
#include "SDL.h"

#include "sound.h"
#include "soundtools.h"

#include "vector.h"
#include "usmacros.h"
#include "datafile.h"
#include "car.h"
#include "carinput.h"
#include "world.h"

#include "lconfig.h"

bool _song_has_ended;

void musicEndCallback()
{
	//_theSoundObject->playNextSong();
	//printf("musicEndCallback done\n");
	_song_has_ended = true;
}

CSound::CSound()
{
#ifdef HAVE_LIBOPENAL
	if(!openSoundDevice()) printf("    Error: OpenAL initialization failed\n");

	alListenerf(AL_GAIN, 1.0);
	alSpeedOfSound(343.3);
	alDistanceModel(AL_INVERSE_DISTANCE_CLAMPED);
#endif

#ifdef HAVE_LIBFMOD
	CLConfig &conf = *theMainConfig;

	//Initialising the sound library:
	CString drivername = "nosound"; //Default for unknown system types

#ifdef __CYGWIN__
	drivername = conf.getValue("sound", "windowsdriver");
#elif defined(__linux__)
	drivername = conf.getValue("sound", "linuxdriver");
#endif

	if(FSOUND_GetVersion() < FMOD_VERSION)
	{
		printf("   Error : You are using the wrong DLL version!  You should be using FMOD %.02f\n", FMOD_VERSION);
		return;
	}

	// SELECT OUTPUT METHOD
	if(drivername == "directsound")
		FSOUND_SetOutput(FSOUND_OUTPUT_DSOUND);
	else if(drivername == "winmm")
		FSOUND_SetOutput(FSOUND_OUTPUT_WINMM);
	else if(drivername == "a3d")
		FSOUND_SetOutput(FSOUND_OUTPUT_A3D);
	else if(drivername == "oss")
		FSOUND_SetOutput(FSOUND_OUTPUT_OSS);
	else if(drivername == "alsa")
		FSOUND_SetOutput(FSOUND_OUTPUT_ALSA);
	else if(drivername == "esd")
		FSOUND_SetOutput(FSOUND_OUTPUT_ESD);
	else if(drivername == "nosound")
		FSOUND_SetOutput(FSOUND_OUTPUT_NOSOUND);
	else
	{
		printf("   Unknown driver name %s: using nosound driver\n", drivername.c_str());
		FSOUND_SetOutput(FSOUND_OUTPUT_NOSOUND);
	}

	// SELECT DRIVER
	if(FSOUND_GetNumDrivers() > 1)
	{
		CString subdriver = conf.getValue("sound", "subdriver");
		debugPrint("   Selected driver: %s\n", subdriver.c_str());
		debugPrint("   Available drivers:\n");
		for(int i = 0; i < FSOUND_GetNumDrivers(); i++)
		{
			debugPrint("   %d: %s\n", i + 1, FSOUND_GetDriverName(i));

			if(subdriver == (char *)FSOUND_GetDriverName(i))
				FSOUND_SetDriver(i);
		}
	}

	debugPrint("   Loaded driver: %s\n", FSOUND_GetDriverName(FSOUND_GetDriver()));

	// INITIALIZE
	if(!FSOUND_Init(44100, 32, 0))
	{
		printf("  Init: %s\n", FMOD_ErrorString(FSOUND_GetError()));
		return;
	}

	FSOUND_3D_SetRolloffFactor(1.0);
#endif //libfmod


	//The sound world:
	m_SoundWorld = new CSoundWorld();

	m_Music = nullptr;
	m_MusicObject = nullptr;

	reloadConfiguration();
	m_PlaylistItem = m_Playlist.empty() ? 0 : time(nullptr) % m_Playlist.size(); //not always the same at the start

	m_Camera = nullptr;

	//The music starts in updateMusic
}

bool CSound::reloadConfiguration()
{
	CLConfig &conf = *theMainConfig;

	//TODO: driver settings

#ifdef HAVE_LIBOPENAL
	//OpenAL doppler is not yet bug-free:
	alDopplerFactor(conf.getValue("workaround", "openal_008_dopplerfactor").toFloat());
#endif

	m_MusicVolume = conf.getValue("sound", "musicvolume").toInt();
	m_SoundVolume = conf.getValue("sound", "soundvolume").toInt();
	//Settings of older versions have only one volume for all sounds
	if(conf.getValue("sound", "enginevolume") == "") conf.setValue("sound", "enginevolume", conf.getValue("sound", "soundvolume"));
	m_EngineVolume = conf.getValue("sound", "enginevolume").toInt();

	if(m_MusicObject != nullptr) m_MusicObject->setVolume(m_MusicVolume);

	m_UseOther = conf.getValue("sound", "music_source") == "computer" && CMediaPlayer::isSupported();
	if(m_UseOther) m_OtherPlayer.start();
	else m_OtherPlayer.stop();

	//Re-checking music playlist
	//Defining the playlist
	std::vector<CString> wavfiles = getDataDirContents("music", ".wav");
	std::vector<CString> mp3files = getDataDirContents("music", ".mp3");
	std::vector<CString> oggfiles = getDataDirContents("music", ".ogg");
	m_Playlist = wavfiles;
	for(unsigned int i = 0; i < mp3files.size(); i++)
		m_Playlist.push_back(mp3files[i]);
	for(unsigned int i = 0; i < oggfiles.size(); i++)
		m_Playlist.push_back(oggfiles[i]);
	for(unsigned int i = 0; i < m_Playlist.size(); i++)
		m_Playlist[i] = CString("music/") + m_Playlist[i];

	return true;
}

CSound::~CSound()
{
	unload();

	if(m_MusicObject != nullptr && m_Music != nullptr)
	{
		m_Music->setEndCallback(nullptr);
		delete m_MusicObject;
		delete m_Music;
	}

#ifdef HAVE_LIBFMOD
	FSOUND_Close();
#endif

#ifdef HAVE_LIBOPENAL
	closeSoundDevice();
#endif
}

bool CSound::load()
{
	return m_SoundWorld->loadObjects();
}

void CSound::unload()
{
	m_SoundWorld->unloadObjects();
	m_Camera = nullptr;
}

void CSound::stopMusic()
{
	if(m_Music != nullptr) m_Music->setEndCallback(nullptr);
	delete m_MusicObject;
	delete m_Music;
	m_MusicObject = nullptr;
	m_Music = nullptr;
	_song_has_ended = false;
}

void CSound::nextSong()
{
	if(m_OtherPlays)
	{
		m_OtherPlayer.next();
		return;
	}
	m_PlaceSong = ""; //the user wants to hear something else
	playNextSong();
}

void CSound::setPlace(ePlace place)
{
	if(place == m_Place) return;
	m_Place = place;
	m_PlaceChanged = true;
}

bool CSound::playFile(const CString &file)
{
	stopMusic();
	m_Music = new CMusic(nullptr);
	if(!m_Music->load(file, CParamList()))
	{
		printf("The music file %s can't be played\n", file.c_str());
		delete m_Music;
		m_Music = nullptr;
		return false;
	}

	m_MusicObject = new CSoundObj(-1, false); //false = not looping
	m_MusicObject->setSample(m_Music);
	m_Music->setEndCallback(musicEndCallback);
	m_MusicObject->setVolume(m_MusicVolume);
	m_MusicObject->playOnce();
	m_NewSong = true;
	return true;
}

void CSound::playNextSong()
{
	stopMusic();

	const CString heard = m_HeardSong;
	m_HeardSong = "";
	while(!m_Playlist.empty())
	{
		m_PlaylistItem++;
		if(m_PlaylistItem >= m_Playlist.size()) m_PlaylistItem = 0;
		if(m_Playlist[m_PlaylistItem] == heard && m_Playlist.size() > 1) m_PlaylistItem = (m_PlaylistItem + 1) % m_Playlist.size();

		if(playFile(m_Playlist[m_PlaylistItem])) return;
		m_Playlist.erase(m_Playlist.begin() + m_PlaylistItem); //left out from now on
	}
}

bool CSound::isNewSong(SSongInfo &song, CString &source)
{
	if(!m_NewSong) return false;
	if(m_OtherPlays)
	{
		song = m_OtherState.song;
		source = "AUX  " + m_OtherState.player;
	}
	else
	{
		if(m_Music == nullptr || m_MusicVolume <= 0) return false;
		song = m_Music->getSong();
		source.format("CD  TR %02u", 20, m_PlaylistItem + 1);
	}
	m_NewSong = false;
	return song.title != "";
}

void CSound::updateMusic()
{
	const unsigned int now = SDL_GetTicks(), pause = 3000; //ms; there can be some silence between two songs
	if(m_UseOther)
	{
		const CMediaPlayer::SState state = m_OtherPlayer.getState();
		if(!state.ready) return;
		if(state.playing)
		{
			if(!m_OtherPlays) stopMusic();
			if(!m_OtherPlays || state.song.getText() != m_OtherState.song.getText()) m_NewSong = true;
			m_OtherPlays = true;
			m_OtherState = state;
			m_OtherTime = now;
			return;
		}
		if(m_OtherPlays && now < m_OtherTime + pause) return;
	}
	m_OtherPlays = false;

	if(m_PlaceChanged)
	{
		m_PlaceChanged = false;
		const CString old = m_PlaceSong;
		m_PlaceSong = m_Place == eIntro ? "music/horizon.ogg" : (m_Place == eMenu ? "music/yllusion-Stunts-v1.ogg" : "");
		if(m_PlaceSong != "" && !dataFileExists(m_PlaceSong)) m_PlaceSong = "";
		if(old != "") m_HeardSong = old;
		if(old != "" || m_PlaceSong != "") stopMusic(); //otherwise, the song of the list goes on
	}

	if(m_Music != nullptr) m_Music->update();
	if(!_song_has_ended && m_Music != nullptr) return;
	if(m_PlaceSong != "")
	{
		if(playFile(m_PlaceSong)) return;
		m_PlaceSong = "";
	}
	playNextSong();
}

void CSound::update()
{
	updateMusic();

	//Abuse the camera pointer to see whether we
	//are in-game or in-GUI.
	//If in-GUI, only the music needs attention.
	if(m_Camera == nullptr)
		return;

	//Microphone:
	[[maybe_unused]] CVector p = m_Camera->getPosition();
	[[maybe_unused]] CVector v = m_Camera->getVelocity();
	[[maybe_unused]] const CMatrix &ori = m_Camera->getOrientation();

#ifdef HAVE_LIBOPENAL
	float ori_arr[] =
		{-ori.Element(2, 0), -ori.Element(2, 1), -ori.Element(2, 2),
			ori.Element(1, 0), ori.Element(1, 1), ori.Element(1, 2)};
	alListener3f(AL_POSITION, p.x, p.y, p.z);
	alListener3f(AL_VELOCITY, v.x, v.y, v.z);
	alListenerfv(AL_ORIENTATION, ori_arr);

	if(theWorld != nullptr)
	{
		if(theWorld->m_Paused && theWorld->m_LastTime > 0.0)
		{
			alListenerf(AL_GAIN, 0.0);
		} //mute all when paused
		else
		{
			alListenerf(AL_GAIN, 1.0);
		}
	}

	//Debug:
	/*
	{
		CSoundObj *chn = m_SoundWorld->m_Channels[0];
		const CMovingObject *o = theWorld->getMovingObject(chn->getMovingObjectID());
		CVector SV = o->m_Velocity;
		CVector LV = m_Camera->getVelocity();
		CVector SL = m_Camera->getPosition() - o->m_Position;
		float SS = 343.3;
		float DF = 1.0;

		float vls = SL.dotProduct(LV) / SL.abs();
		float vss = SL.dotProduct(SV) / SL.abs();

		float fmul = (SS - DF*vls) / (SS - DF*vss);
		printf("fmul = %f\n", fmul);

		//printf("dv = %s\n", CString(vCam - vObj).c_str());
	}
	*/
#endif

#ifdef HAVE_LIBFMOD
	float pos[] = {p.x, p.y, -p.z};
	float vel[] = {v.x, v.y, -v.z};
	//Arguments: pos, vel, front x,y,z, top x,y,z
	FSOUND_3D_Listener_SetAttributes(
		&pos[0], &vel[0],
		-ori.Element(0, 2), -ori.Element(1, 2), ori.Element(2, 2),
		ori.Element(0, 1), ori.Element(1, 1), -ori.Element(2, 1));
#endif

	//Objects:
	for(unsigned int i = 0; i < m_SoundWorld->m_Channels.size(); i++)
	{
		CSoundObj *chn = m_SoundWorld->m_Channels[i];
		if(chn->m_SoundType == CSoundObj::eRain)
		{
			//Everywhere, and louder at high speeds
			chn->setPosVel(m_Camera->getPosition(), m_Camera->getVelocity());
			float speed = m_Camera->getVelocity().abs();
			float vol = theWorld->m_Conditions.rain * (0.35 + (speed < 60.0 ? 0.004 * speed : 0.24));

			//Only from outside when there is a roof
			CVector p = m_Camera->getPosition();
			bool roof = theWorld->m_Detector.getRoofHeight(p.x, p.z) > p.y + 0.5;
			m_Roof += (1.0 - expf(-theWorld->m_Lastdt / 0.25)) * ((roof ? 1.0 : 0.0) - m_Roof);
			vol *= 1.0 - 0.8 * m_Roof;
			chn->setVolume(int(vol * m_SoundVolume));
			continue;
		}
		if(chn->m_SoundType == CSoundObj::eWind)
		{
			//Hardly audible in a city, loud on a long straight road
			chn->setPosVel(m_Camera->getPosition(), m_Camera->getVelocity());
			float speed = std::min(1.0f, m_Camera->getVelocity().abs() / 70.0f);
			chn->setFrequency(0.7 + 0.6 * speed);
			chn->setVolume(int(0.7 * speed * speed * m_SoundVolume));
			continue;
		}
		const CMovingObject *o = theWorld->getMovingObject(chn->getMovingObjectID());
		if(o->getType() == CMessageBuffer::car)
		{
			CCar *theCar = (CCar *)o;
			CVector v = theCar->m_Velocity;
			chn->setPosVel(theCar->m_Position, v);

			switch(chn->m_SoundType)
			{
				case CSoundObj::eSkid:
				{
					float vol = 0;

					for(unsigned int w = 0; w < 4; w++)
					{
						vol += 0.2 * theCar->m_Wheel[w].m_SkidVolume;
					}

					chn->setVolume(int(vol * m_SoundVolume));
					break;
				}
				case CSoundObj::eEngine:
				case CSoundObj::eGenerator:
				{
					//The wheels can stop suddenly, but an engine needs some time
					float pitch = theCar->getEnginePitch(), dt = theWorld->m_Lastdt;
					float vol = chn->m_SoundType == CSoundObj::eEngine ? theCar->getEngineVolume() : theCar->getGeneratorVolume();
					if(theCar->m_RuleStatus.state == CCarRuleStatus::eCrashed) vol = 0.0;
					chn->m_SmoothPitch += (1.0 - expf(-dt / (pitch < chn->m_SmoothPitch ? 0.10 : 0.04))) * (pitch - chn->m_SmoothPitch);
					chn->m_SmoothVolume += (1.0 - expf(-dt / 0.05)) * (vol - chn->m_SmoothVolume);
					//The engine of 1990 is the same for all cars, but not its speed
					const float retroBase = 776.0; //rad/s, see tools/make_sounds.py
					const float base = m_SoundWorld->m_Retro && !theCar->isElectric() ? theCar->getEngineSoundBase() / retroBase : 1.0;
					chn->setFrequency(std::max(0.02f, base * chn->m_SmoothPitch));
					chn->setVolume(int(chn->m_SmoothVolume * m_EngineVolume));
					break;
				}
				case CSoundObj::eWallSkid:
				{
					//Calculate skid intensity
					float intensity = 0.0;
					for(unsigned int j = 0; j < o->m_AllCollisions.size(); j++)
					{
						const CCollisionData &coll = o->m_AllCollisions[j];
						float v = coll.getTangVel();
						//printf("Collision %f\n", v);
						if(coll.surface == CCollisionData::eSoft) v *= 0.4; //grass doesn't scratch
						if(0.02 * v > intensity) intensity = 0.02 * v; //max @ 50 m/s
					}
					if(intensity > 1.0) intensity = 1.0;

					//printf("Intensity %f\n", intensity);
					chn->setVolume(int(intensity * m_SoundVolume));
					break;
				}
				case CSoundObj::eRain:
				case CSoundObj::eWind:
					break; //see above
				case CSoundObj::eHorn:
				{
					const bool pressed = ((const CCarInput *)o->m_InputData)->m_CarHorn;
					if(pressed && !chn->m_Pressed)
					{
						chn->setVolume(int(0.8 * m_SoundVolume));
						chn->playOnce();
					}
					chn->m_Pressed = pressed;
					break;
				}
				case CSoundObj::eCrash:
				case CSoundObj::eFatalCrash:
					if(o->m_AllCollisions.size() != 0)
					{
						//Calculate crash intensity
						float intensity = 0.0;
						bool fatal = false;
						CCollisionData::eSurface surface = CCollisionData::eStone;
						for(unsigned int j = 0; j < o->m_AllCollisions.size(); j++)
						{
							const CCollisionData &coll = o->m_AllCollisions[j];
							float v = coll.getRadVel();
							if(0.2 * v > intensity) //max @ 5 m/s
							{
								intensity = 0.2 * v;
								surface = coll.surface;
							}

							if(coll.fatal)
								fatal = true;
						}

						if(chn->m_SoundType == CSoundObj::eCrash)
						{
							if(intensity > 1.0) intensity = 1.0;
							float newVolume = 1.0 * intensity;

							float oldVolume = float(chn->getVolume()) / float(m_SoundVolume);
							float playTime = chn->getPlayTime();
							oldVolume -= 0.5 * playTime; //assumes fade-out in 2 sec.

							if(newVolume > oldVolume)
							{
								chn->setSample(m_SoundWorld->m_Impacts[surface]);
								chn->setVolume(int(newVolume * m_SoundVolume));
								chn->playOnce();
							}
						}

						if(fatal && chn->m_SoundType == CSoundObj::eFatalCrash)
						{
							chn->setVolume(m_SoundVolume);
							chn->playOnce();
						}
					}
					break;
			}
		}
	}

#ifdef HAVE_LIBFMOD
	//Update:
	FSOUND_Update();
#endif
}
