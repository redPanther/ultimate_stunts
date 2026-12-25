/***************************************************************************
                          mediawintest.cpp  -  Other music players on Windows, with a simulated one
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

/*
Tells Windows about a song, like a music player does. Windows can have no support for this, for example
the editions for servers, so then only the start and the end are tested.
*/
#include <atomic>
#include <cstdio>
#include <functional>
#include <string>

#include <windows.h>

#include <roapi.h>
#include <windows.media.h>
#include <winstring.h>

#include <systemmediatransportcontrolsinterop.h>

#include "mediaplayer.h"

namespace Media = ABI::Windows::Media;
typedef ABI::Windows::Foundation::ITypedEventHandler<Media::SystemMediaTransportControls *, Media::SystemMediaTransportControlsButtonPressedEventArgs *> IButtonHandler;

static int failures = 0;

static void check(bool ok, const char *what)
{
	fprintf(stderr, "%s: %s\n", ok ? "ok" : "FAIL", what);
	if(!ok) failures++;
}

static HSTRING makeString(const std::wstring &text)
{
	HSTRING ret = nullptr;
	WindowsCreateString(text.c_str(), text.length(), &ret);
	return ret;
}

class CFakePlayer : public IButtonHandler
{
public:
	std::atomic<int> m_Next{0};

	bool open()
	{
		WNDCLASSW c = {};
		c.lpfnWndProc = DefWindowProcW;
		c.hInstance = GetModuleHandleW(nullptr);
		c.lpszClassName = L"FakePlayer";
		RegisterClassW(&c);
		m_Window = CreateWindowW(c.lpszClassName, L"Fake player", WS_OVERLAPPEDWINDOW, 0, 0, 200, 100, nullptr, nullptr, c.hInstance, nullptr);
		ShowWindow(m_Window, SW_SHOWNORMAL);
		const HSTRING name = makeString(L"Windows.Media.SystemMediaTransportControls");
		ISystemMediaTransportControlsInterop *interop = nullptr;
		HRESULT result = RoGetActivationFactory(name, __uuidof(ISystemMediaTransportControlsInterop), (void **)&interop);
		if(SUCCEEDED(result)) result = interop->GetForWindow(m_Window, __uuidof(Media::ISystemMediaTransportControls), (void **)&m_Controls);
		if(FAILED(result)) fprintf(stderr, "     no controls: %08lx\n", (unsigned long)result);
		if(FAILED(result) || m_Controls == nullptr) return false;
		m_Controls->put_IsEnabled(true);
		m_Controls->put_IsPlayEnabled(true);
		m_Controls->put_IsPauseEnabled(true);
		m_Controls->put_IsNextEnabled(true);
		EventRegistrationToken token;
		return SUCCEEDED(m_Controls->add_ButtonPressed(this, &token));
	}

	void play(const std::wstring &artist, const std::wstring &title, bool playing = true)
	{
		Media::ISystemMediaTransportControlsDisplayUpdater *display = nullptr;
		Media::IMusicDisplayProperties *music = nullptr;
		m_Controls->get_DisplayUpdater(&display);
		display->put_Type(Media::MediaPlaybackType_Music);
		display->get_MusicProperties(&music);
		music->put_Artist(makeString(artist));
		music->put_Title(makeString(title));
		display->Update();
		m_Controls->put_PlaybackStatus(playing ? Media::MediaPlaybackStatus_Playing : Media::MediaPlaybackStatus_Paused);
	}

	//The handler; it lives longer than everything that uses it
	HRESULT STDMETHODCALLTYPE QueryInterface(REFIID iid, void **object) override
	{
		if(iid != __uuidof(IButtonHandler) && iid != __uuidof(IUnknown) && iid != __uuidof(IAgileObject))
		{
			*object = nullptr;
			return E_NOINTERFACE;
		}
		*object = static_cast<IButtonHandler *>(this);
		return S_OK;
	}
	ULONG STDMETHODCALLTYPE AddRef() override { return 2; }
	ULONG STDMETHODCALLTYPE Release() override { return 1; }
	HRESULT STDMETHODCALLTYPE Invoke(Media::ISystemMediaTransportControls *, Media::ISystemMediaTransportControlsButtonPressedEventArgs *args) override
	{
		Media::SystemMediaTransportControlsButton button = Media::SystemMediaTransportControlsButton_Stop;
		args->get_Button(&button);
		if(button == Media::SystemMediaTransportControlsButton_Next) m_Next++;
		return S_OK;
	}

private:
	HWND m_Window = nullptr;
	Media::ISystemMediaTransportControls *m_Controls = nullptr;
};

static void processMessages(int ms)
{
	const ULONGLONG end = GetTickCount64() + ms;
	while(GetTickCount64() < end)
	{
		MSG message;
		while(PeekMessageW(&message, nullptr, 0, 0, PM_REMOVE)) DispatchMessageW(&message);
		Sleep(10);
	}
}

static bool waitFor(const CMediaPlayer &player, const std::function<bool(const CMediaPlayer::SState &)> &condition, int ms = 8000)
{
	const ULONGLONG end = GetTickCount64() + ms;
	while(GetTickCount64() < end)
	{
		if(condition(player.getState())) return true;
		processMessages(20);
	}
	const CMediaPlayer::SState s = player.getState();
	fprintf(stderr, "     ready %d, playing %d, %s: %s\n", s.ready, s.playing, s.player.c_str(), s.song.getText().c_str());
	return false;
}

int main(int, char *[])
{
	typedef const CMediaPlayer::SState &state;
	const bool supported = CMediaPlayer::isSupported();
	fprintf(stderr, "supported by this Windows: %s\n", supported ? "yes" : "no");

	CMediaPlayer player;
	check(!player.getState().ready, "nothing is known at first");
	player.start();
	check(player.isRunning() == supported, "started");
	if(!supported)
	{
		player.stop();
		return failures == 0 ? 0 : 1;
	}
	check(waitFor(player, [](state s) { return s.ready; }), "an answer");

	RoInitialize(RO_INIT_SINGLETHREADED);
	static CFakePlayer fake;
	if(!fake.open())
	{
		fprintf(stderr, "skipped: no simulated player\n");
		player.stop();
		return failures == 0 ? 0 : 1;
	}
	fake.play(L"J\u00fcrgen", L"First song");
	check(waitFor(player, [](state s) { return s.playing && s.song.title == "First song" && s.song.artist == "J\xc3\xbcrgen"; }), "a song");
	fprintf(stderr, "     player: %s\n", player.getState().player.c_str());
	fake.play(L"", L"Second song");
	check(waitFor(player, [](state s) { return s.playing && s.song.title == "Second song" && s.song.artist == ""; }), "another one, without an artist");
	player.next();
	for(int i = 0; i < 100 && fake.m_Next == 0; i++) processMessages(50);
	check(fake.m_Next == 1, "the next song");
	fake.play(L"A", L"B", false);
	check(waitFor(player, [](state s) { return !s.playing; }), "a pause");
	player.stop();
	check(!player.getState().ready, "stopped");
	for(int i = 0; i < 10; i++)
	{
		player.start();
		Sleep(20 * i);
		player.stop();
	}
	check(true, "starting and stopping");
	return failures == 0 ? 0 : 1;
}
