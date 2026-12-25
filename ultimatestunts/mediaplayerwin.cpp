/***************************************************************************
                          mediaplayerwin.cpp  -  Other music players on Windows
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

#ifdef _WIN32

#include <algorithm>
#include <chrono>
#include <string>
#include <vector>

#include <windows.h>

#include <asyncinfo.h>
#include <hstring.h>
#include <inspectable.h>

#include "mediaplayer.h"

#define INTERVAL 1000 //ms
#define TIMEOUT 1000 //ms, for every answer
#define MAX_PLAYERS 20

/*
----------------------------------------
   INTERFACES
----------------------------------------
*/

/*
Windows.Media.Control, since Windows 10 version 1809. MinGW doesn't have these interfaces, so here is
the beginning of them, as far as it's needed. The order of the functions must not change. Names,
order and numbers are from the metadata of Windows: https://github.com/microsoft/windows-rs
The namespace needs a name. Otherwise, the compiler knows that nothing in the game implements them, and
removes the calls.
*/
namespace MediaControl
{
//IAsyncOperation, IVectorView etc. are templates there; all results are COM objects here
struct IOperation : IInspectable
{
	virtual HRESULT STDMETHODCALLTYPE put_Completed(IUnknown *handler) = 0;
	virtual HRESULT STDMETHODCALLTYPE get_Completed(IUnknown **handler) = 0;
	virtual HRESULT STDMETHODCALLTYPE GetResults(IInspectable **result) = 0; //or a boolean
};

struct IView : IInspectable
{
	virtual HRESULT STDMETHODCALLTYPE GetAt(UINT32 index, IInspectable **item) = 0;
	virtual HRESULT STDMETHODCALLTYPE get_Size(UINT32 *size) = 0;
};

enum EStatus : INT32
{
	eClosed,
	eOpened,
	eChanging,
	eStopped,
	ePlaying,
	ePaused
};

struct IPlaybackInfo : IInspectable
{
	virtual HRESULT STDMETHODCALLTYPE get_Controls(IInspectable **controls) = 0;
	virtual HRESULT STDMETHODCALLTYPE get_PlaybackStatus(EStatus *status) = 0;
};

struct IMediaProperties : IInspectable
{
	virtual HRESULT STDMETHODCALLTYPE get_Title(HSTRING *text) = 0;
	virtual HRESULT STDMETHODCALLTYPE get_Subtitle(HSTRING *text) = 0;
	virtual HRESULT STDMETHODCALLTYPE get_AlbumArtist(HSTRING *text) = 0;
	virtual HRESULT STDMETHODCALLTYPE get_Artist(HSTRING *text) = 0;
};

struct ISession : IInspectable
{
	virtual HRESULT STDMETHODCALLTYPE get_SourceAppUserModelId(HSTRING *text) = 0;
	virtual HRESULT STDMETHODCALLTYPE TryGetMediaPropertiesAsync(IOperation **operation) = 0;
	virtual HRESULT STDMETHODCALLTYPE GetTimelineProperties(IInspectable **properties) = 0;
	virtual HRESULT STDMETHODCALLTYPE GetPlaybackInfo(IPlaybackInfo **info) = 0;
	virtual HRESULT STDMETHODCALLTYPE TryPlayAsync(IOperation **operation) = 0;
	virtual HRESULT STDMETHODCALLTYPE TryPauseAsync(IOperation **operation) = 0;
	virtual HRESULT STDMETHODCALLTYPE TryStopAsync(IOperation **operation) = 0;
	virtual HRESULT STDMETHODCALLTYPE TryRecordAsync(IOperation **operation) = 0;
	virtual HRESULT STDMETHODCALLTYPE TryFastForwardAsync(IOperation **operation) = 0;
	virtual HRESULT STDMETHODCALLTYPE TryRewindAsync(IOperation **operation) = 0;
	virtual HRESULT STDMETHODCALLTYPE TrySkipNextAsync(IOperation **operation) = 0;
};

struct IManager : IInspectable
{
	virtual HRESULT STDMETHODCALLTYPE GetCurrentSession(ISession **session) = 0;
	virtual HRESULT STDMETHODCALLTYPE GetSessions(IView **sessions) = 0;
};

struct IManagerStatics : IInspectable
{
	virtual HRESULT STDMETHODCALLTYPE RequestAsync(IOperation **operation) = 0;
};
}

using namespace MediaControl;

namespace
{
const WCHAR managerName[] = L"Windows.Media.Control.GlobalSystemMediaTransportControlsSessionManager";
const GUID managerStatics = {0x2050c4ee, 0x11a0, 0x57de, {0xae, 0xd7, 0xc9, 0x7c, 0x70, 0x33, 0x82, 0x45}};
const GUID asyncInfo = {0x00000036, 0x0000, 0x0000, {0xc0, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x46}};

//Releases a COM object at the end
template<class T>
class CPointer
{
public:
	CPointer() {}
	explicit CPointer(T *p) : m_P(p) {}
	CPointer(CPointer &&other) noexcept : m_P(other.m_P) { other.m_P = nullptr; }
	CPointer &operator=(CPointer &&other) noexcept
	{
		std::swap(m_P, other.m_P);
		return *this;
	}
	~CPointer()
	{
		if(m_P != nullptr) m_P->Release();
	}

	T *operator->() const { return m_P; }
	T *get() const { return m_P; }
	T **out() { return &m_P; } //only for an empty one
	explicit operator bool() const { return m_P != nullptr; }

private:
	T *m_P = nullptr;
};

/*
----------------------------------------
   THE LIBRARY
----------------------------------------
*/

//It is loaded when it's needed, so the game also starts on older versions of Windows
struct SLibrary
{
	HRESULT(WINAPI *initialize)(int type) = nullptr;
	void(WINAPI *uninitialize)() = nullptr;
	HRESULT(WINAPI *getFactory)(HSTRING name, REFIID iid, void **factory) = nullptr;
	HRESULT(WINAPI *createString)(PCNZWCH text, UINT32 length, HSTRING *string) = nullptr;
	HRESULT(WINAPI *deleteString)(HSTRING string) = nullptr;
	PCWSTR(WINAPI *getBuffer)(HSTRING string, UINT32 *length) = nullptr;
	bool loaded = false;

	SLibrary()
	{
		const HMODULE library = LoadLibraryExW(L"combase.dll", nullptr, LOAD_LIBRARY_SEARCH_SYSTEM32); //never closed
		if(library == nullptr) return;
		loaded = load(library, "RoInitialize", initialize) && load(library, "RoUninitialize", uninitialize) &&
			load(library, "RoGetActivationFactory", getFactory) && load(library, "WindowsCreateString", createString) &&
			load(library, "WindowsDeleteString", deleteString) && load(library, "WindowsGetStringRawBuffer", getBuffer);
	}

	template<class T>
	static bool load(HMODULE library, const char *name, T &function)
	{
		function = reinterpret_cast<T>(reinterpret_cast<void *>(GetProcAddress(library, name)));
		return function != nullptr;
	}
};

const SLibrary &lib()
{
	static const SLibrary ret;
	return ret;
}

//The runtime of Windows, for one thread
class CRuntime
{
public:
	CRuntime()
	{
		const int multiThreaded = 1;
		m_Ok = lib().loaded && SUCCEEDED(lib().initialize(multiThreaded));
	}
	~CRuntime()
	{
		if(m_Ok) lib().uninitialize();
	}
	CRuntime(const CRuntime &) = delete;
	CRuntime &operator=(const CRuntime &) = delete;

	bool isOk() const { return m_Ok; }

private:
	bool m_Ok;
};
}

/*
----------------------------------------
   HELPERS
----------------------------------------
*/

static CPointer<IManagerStatics> getStatics()
{
	CPointer<IManagerStatics> ret;
	HSTRING name = nullptr;
	if(FAILED(lib().createString(managerName, sizeof(managerName) / sizeof(WCHAR) - 1, &name))) return ret;
	if(FAILED(lib().getFactory(name, managerStatics, reinterpret_cast<void **>(ret.out())))) ret = CPointer<IManagerStatics>();
	lib().deleteString(name);
	return ret;
}

//Calls a function that returns a text
template<class T>
static std::string getText(T &object, HRESULT (STDMETHODCALLTYPE T::*function)(HSTRING *))
{
	HSTRING text = nullptr;
	std::string ret;
	if(FAILED((object.*function)(&text))) return ret;
	UINT32 length = 0;
	const WCHAR *w = lib().getBuffer(text, &length);
	length = std::min<UINT32>(length, 1000);
	const int size = WideCharToMultiByte(CP_UTF8, 0, w, length, nullptr, 0, nullptr, nullptr);
	if(size > 0)
	{
		ret.resize(size);
		WideCharToMultiByte(CP_UTF8, 0, w, length, &ret[0], size, nullptr, nullptr);
	}
	lib().deleteString(text);
	return ret;
}

//A program can take very long to answer
static bool wait(IOperation &operation)
{
	CPointer<IAsyncInfo> info;
	if(FAILED(operation.QueryInterface(asyncInfo, reinterpret_cast<void **>(info.out())))) return false;
	for(int ms = 0; ms < TIMEOUT; ms += 5)
	{
		AsyncStatus status = AsyncStatus::Error;
		if(FAILED(info->get_Status(&status))) return false;
		if(status != AsyncStatus::Started) return status == AsyncStatus::Completed;
		Sleep(5);
	}
	info->Cancel();
	return false;
}

template<class T>
static CPointer<T> getResult(const CPointer<IOperation> &operation)
{
	CPointer<T> ret;
	if(operation && wait(*operation.get())) operation->GetResults(reinterpret_cast<IInspectable **>(ret.out()));
	return ret;
}

struct SPlayer
{
	CPointer<ISession> session;
	std::string id;
	SSongInfo song;
};

static std::vector<SPlayer> findPlaying(IManager &manager)
{
	std::vector<SPlayer> ret;
	CPointer<IView> sessions;
	UINT32 number = 0;
	if(FAILED(manager.GetSessions(sessions.out())) || !sessions || FAILED(sessions->get_Size(&number))) return ret;
	for(UINT32 i = 0; i < number && i < MAX_PLAYERS; i++)
	{
		SPlayer p;
		if(FAILED(sessions->GetAt(i, reinterpret_cast<IInspectable **>(p.session.out()))) || !p.session) continue;
		CPointer<IPlaybackInfo> info;
		EStatus status = eClosed;
		if(FAILED(p.session->GetPlaybackInfo(info.out())) || !info || FAILED(info->get_PlaybackStatus(&status)) || status != ePlaying) continue;
		p.id = getText(*p.session.get(), &ISession::get_SourceAppUserModelId);
		ret.push_back(std::move(p));
	}
	return ret;
}

static void readSong(SPlayer &p)
{
	CPointer<IOperation> operation;
	if(FAILED(p.session->TryGetMediaPropertiesAsync(operation.out()))) return;
	const CPointer<IMediaProperties> properties = getResult<IMediaProperties>(operation);
	if(!properties) return;
	IMediaProperties &m = *properties.get();
	std::string artist = getText(m, &IMediaProperties::get_Artist);
	if(artist == "") artist = getText(m, &IMediaProperties::get_AlbumArtist);
	p.song = SSongInfo::find("", {"TITLE=" + getText(m, &IMediaProperties::get_Title), "ARTIST=" + artist}, {}); //also removes strange characters
}

/*
----------------------------------------
   THE PLAYER
----------------------------------------
*/

bool CMediaPlayer::isSupported()
{
	//In another thread, because the window can need this one in another mode
	static const bool ret = []()
	{
		bool found = false;
		std::thread([&found]()
			{
				const CRuntime runtime;
				if(runtime.isOk()) found = bool(getStatics()); })
			.join();
		return found;
	}();
	return ret;
}

void CMediaPlayer::start()
{
	if(isRunning() || !isSupported()) return;
	m_State = SState();
	m_Stop = m_Next = false;
	m_Thread = std::thread(&CMediaPlayer::run, this);
}

void CMediaPlayer::run()
{
	const CRuntime runtime;
	CPointer<IManager> manager;
	std::string current;
	std::unique_lock<std::mutex> lock(m_Mutex);
	while(!m_Stop)
	{
		const bool next = m_Next;
		m_Next = false;
		lock.unlock();

		SState state;
		state.ready = true;
		if(runtime.isOk() && !manager)
		{
			CPointer<IOperation> operation;
			if(const CPointer<IManagerStatics> statics = getStatics(); statics && SUCCEEDED(statics->RequestAsync(operation.out())))
				manager = getResult<IManager>(operation);
		}
		if(manager)
		{
			//The same program as before, as long as it is playing
			auto findBest = [&manager, &current]()
			{
				SPlayer best;
				for(SPlayer &p : findPlaying(*manager.get()))
					if(!best.session || (p.id == current && best.id != current)) best = std::move(p);
				return best;
			};
			SPlayer best = findBest();
			if(next && best.session && best.id == current)
			{
				CPointer<IOperation> operation;
				if(SUCCEEDED(best.session->TrySkipNextAsync(operation.out())) && operation) wait(*operation.get());
				Sleep(300); //then it already has the new title
				best = findBest();
			}
			current = best.id;
			if(best.session)
			{
				readSong(best);
				state.playing = true;
				state.player = getPlayerName(best.id);
				state.song = best.song;
			}
		}

		lock.lock();
		m_State = state;
		m_Wake.wait_for(lock, std::chrono::milliseconds(INTERVAL), [this] { return m_Stop || m_Next; });
	}
}

#endif //_WIN32
