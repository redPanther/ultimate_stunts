/***************************************************************************
                          aldevice.cpp  -  The OpenAL device, and loading wave files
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

#ifdef HAVE_CONFIG_H
#include <config.h>
#endif

#ifdef HAVE_LIBOPENAL

#include <cstdio>

#include <AL/alc.h>

#include "SDL.h"

#include "aldevice.h"

static ALCdevice *theDevice = nullptr;
static ALCcontext *theContext = nullptr;

bool openSoundDevice()
{
	theDevice = alcOpenDevice(nullptr); //the default one
	if(theDevice == nullptr) return false;
	theContext = alcCreateContext(theDevice, nullptr);
	if(theContext != nullptr && alcMakeContextCurrent(theContext)) return true;
	closeSoundDevice();
	return false;
}

void closeSoundDevice()
{
	alcMakeContextCurrent(nullptr);
	if(theContext != nullptr) alcDestroyContext(theContext);
	if(theDevice != nullptr) alcCloseDevice(theDevice);
	theContext = nullptr;
	theDevice = nullptr;
}

ALuint loadWaveFile(const CString &filename)
{
	SDL_AudioSpec spec;
	Uint8 *data = nullptr;
	Uint32 size = 0;
	if(SDL_LoadWAV(filename.c_str(), &spec, &data, &size) == nullptr)
	{
		printf("    Could not load %s: %s\n", filename.c_str(), SDL_GetError());
		return 0;
	}

	//OpenAL only knows these formats
	SDL_AudioCVT cvt;
	const SDL_AudioFormat format = spec.format == AUDIO_U8 ? AUDIO_U8 : AUDIO_S16SYS;
	const int channels = spec.channels == 1 ? 1 : 2;
	ALuint buffer = 0;
	if(SDL_BuildAudioCVT(&cvt, spec.format, spec.channels, spec.freq, format, channels, spec.freq) >= 0)
	{
		cvt.len = size;
		cvt.buf = (Uint8 *)SDL_malloc(size * cvt.len_mult);
		SDL_memcpy(cvt.buf, data, size);
		int length = size;
		if(cvt.needed)
		{
			SDL_ConvertAudio(&cvt);
			length = cvt.len_cvt;
		}
		const ALenum type = format == AUDIO_U8 ? (channels == 1 ? AL_FORMAT_MONO8 : AL_FORMAT_STEREO8) :
												 (channels == 1 ? AL_FORMAT_MONO16 : AL_FORMAT_STEREO16);
		length -= length % (channels * (format == AUDIO_U8 ? 1 : 2)); //only complete samples
		alGetError();
		alGenBuffers(1, &buffer);
		alBufferData(buffer, type, cvt.buf, length, spec.freq);
		if(alGetError() != AL_NO_ERROR)
		{
			alDeleteBuffers(1, &buffer);
			buffer = 0;
		}
		SDL_free(cvt.buf);
	}
	SDL_FreeWAV(data);
	return buffer;
}

#endif
