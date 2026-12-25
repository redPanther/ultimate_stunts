/***************************************************************************
                          mediaplayer.cpp  -  Other music players on this computer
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



#include <algorithm>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <vector>

#ifdef HAVE_CONFIG_H
#include <config.h>
#endif

#include "mediaplayer.h"

#define INTERVAL 1000 //ms

CMediaPlayer::SState CMediaPlayer::getState() const
{
	std::lock_guard<std::mutex> lock(m_Mutex);
	return m_State;
}

void CMediaPlayer::next()
{
	std::lock_guard<std::mutex> lock(m_Mutex);
	m_Next = true;
	m_Wake.notify_all();
}

void CMediaPlayer::stop()
{
	if(!isRunning()) return;
	{
		std::lock_guard<std::mutex> lock(m_Mutex);
		m_Stop = true;
		m_Wake.notify_all();
	}
	m_Thread.join();
	m_State = SState();
}

CString CMediaPlayer::getPlayerName(const std::string &id)
{
	std::string name = id;
	if(const size_t app = name.find('!'); app != std::string::npos)
	{
		//Folder of the package, then the program in it, which can also have a name that says nothing
		const std::string program = name.substr(app + 1);
		name = program == "" || program == "App" ? name.substr(0, std::min(app, name.find('_'))) : program;
	}
	name = name.substr(name.find_last_of("/\\") + 1);
	if(const size_t length = name.length(); length > 4 && (name.compare(length - 4, 4, ".exe") == 0 || name.compare(length - 4, 4, ".EXE") == 0))
		name.resize(length - 4);
	else
		name = name.substr(name.find_last_of('.') + 1);
	if(name.length() >= 12 && name.find_first_not_of("0123456789ABCDEF") == std::string::npos) return ""; //Firefox only has a number
	return SSongInfo::find("", {"TITLE=" + name}, {}).title;
}

#ifdef HAVE_DBUS

#include <dbus/dbus.h>
#include <dlfcn.h>
#include <sys/stat.h>

#define TIMEOUT 500 //ms, for every answer
#define MAX_PLAYERS 20
#define PREFIX "org.mpris.MediaPlayer2."
#define PLAYER_INTERFACE "org.mpris.MediaPlayer2.Player"

/*
----------------------------------------
   THE LIBRARY
----------------------------------------
*/

//It is loaded when it's needed, so the game also runs without it
#define DBUS_FUNCTIONS(F) \
	F(threads_init_default) F(error_init) F(error_free) F(bus_register) \
	F(connection_open_private) F(connection_set_exit_on_disconnect) F(connection_get_is_connected) \
	F(connection_close) F(connection_unref) F(connection_send) F(connection_flush) \
	F(connection_send_with_reply_and_block) F(connection_read_write) F(connection_pop_message) \
	F(message_new_method_call) F(message_append_args) F(message_unref) F(message_set_auto_start) F(message_set_no_reply) \
	F(message_iter_init) F(message_iter_get_arg_type) F(message_iter_get_basic) F(message_iter_recurse) F(message_iter_next)

struct SDBus
{
#define F(name) decltype(&dbus_##name) name = nullptr;
	DBUS_FUNCTIONS(F)
#undef F
	bool loaded = false;

	SDBus()
	{
		void *library = dlopen("libdbus-1.so.3", RTLD_NOW | RTLD_LOCAL); //never closed
		if(library == nullptr) return;
		loaded = true;
#define F(n) \
	n = reinterpret_cast<decltype(n)>(dlsym(library, "dbus_" #n)); \
	if(n == nullptr) loaded = false;
		DBUS_FUNCTIONS(F)
#undef F
		if(loaded) threads_init_default();
	}
};

static const SDBus &bus()
{
	static const SDBus ret;
	return ret;
}

/*
----------------------------------------
   MESSAGES
----------------------------------------
*/

class CConnection
{
public:
	~CConnection() { close(); }

	bool open()
	{
		if(m_Connection != nullptr && bus().connection_get_is_connected(m_Connection)) return true;
		close();

		//No other way: libdbus would start a new bus if there is none
		std::string address;
		if(const char *a = getenv("DBUS_SESSION_BUS_ADDRESS"); a != nullptr) address = a;
		if(const char *dir = getenv("XDG_RUNTIME_DIR"); address == "" && dir != nullptr)
		{
			struct stat s;
			const std::string file = std::string(dir) + "/bus";
			if(stat(file.c_str(), &s) == 0 && S_ISSOCK(s.st_mode)) address = "unix:path=" + file;
		}
		if(address == "" || address.compare(0, 11, "autolaunch:") == 0) return false;

		DBusError error;
		bus().error_init(&error);
		m_Connection = bus().connection_open_private(address.c_str(), &error);
		const bool ok = m_Connection != nullptr && bus().bus_register(m_Connection, &error);
		bus().error_free(&error);
		if(ok) bus().connection_set_exit_on_disconnect(m_Connection, false);
		else close();
		return ok;
	}

	void close()
	{
		if(m_Connection == nullptr) return;
		bus().connection_close(m_Connection);
		bus().connection_unref(m_Connection);
		m_Connection = nullptr;
	}

	//Up to two strings as arguments. The answer is nullptr if there was an error, else it has to be freed.
	DBusMessage *call(const char *name, const char *path, const char *interface, const char *method,
		const char *arg1 = nullptr, const char *arg2 = nullptr)
	{
		DBusMessage *m = makeMessage(name, path, interface, method, arg1, arg2);
		if(m == nullptr) return nullptr;
		DBusError error;
		bus().error_init(&error);
		DBusMessage *ret = bus().connection_send_with_reply_and_block(m_Connection, m, TIMEOUT, &error);
		bus().error_free(&error);
		bus().message_unref(m);
		return ret;
	}

	void send(const char *name, const char *path, const char *interface, const char *method)
	{
		DBusMessage *m = makeMessage(name, path, interface, method, nullptr, nullptr);
		if(m == nullptr) return;
		bus().message_set_no_reply(m, true);
		bus().connection_send(m_Connection, m, nullptr);
		bus().connection_flush(m_Connection);
		bus().message_unref(m);
	}

	//Forgets signals and late answers, or they would need more and more memory
	void clean()
	{
		if(m_Connection == nullptr) return;
		bus().connection_read_write(m_Connection, 0);
		while(DBusMessage *m = bus().connection_pop_message(m_Connection)) bus().message_unref(m);
	}

private:
	DBusConnection *m_Connection = nullptr;

	static DBusMessage *makeMessage(const char *name, const char *path, const char *interface, const char *method, const char *arg1, const char *arg2)
	{
		DBusMessage *m = bus().message_new_method_call(name, path, interface, method);
		if(m == nullptr) return nullptr;
		bus().message_set_auto_start(m, false); //only programs that are running
		if(arg1 != nullptr) bus().message_append_args(m, DBUS_TYPE_STRING, &arg1, DBUS_TYPE_INVALID);
		if(arg2 != nullptr) bus().message_append_args(m, DBUS_TYPE_STRING, &arg2, DBUS_TYPE_INVALID);
		return m;
	}
};

//Calls the function for every element of an array; for a dictionary, i is inside the element
template<class F>
static void forEach(DBusMessageIter &array, F function)
{
	if(bus().message_iter_get_arg_type(&array) != DBUS_TYPE_ARRAY) return;
	DBusMessageIter i;
	bus().message_iter_recurse(&array, &i);
	for(; bus().message_iter_get_arg_type(&i) != DBUS_TYPE_INVALID; bus().message_iter_next(&i))
	{
		if(bus().message_iter_get_arg_type(&i) != DBUS_TYPE_DICT_ENTRY)
		{
			function(i);
			continue;
		}
		DBusMessageIter inside;
		bus().message_iter_recurse(&i, &inside);
		function(inside);
	}
}

static std::string getString(DBusMessageIter &i)
{
	const int type = bus().message_iter_get_arg_type(&i);
	if(type != DBUS_TYPE_STRING && type != DBUS_TYPE_OBJECT_PATH) return "";
	const char *ret = nullptr;
	bus().message_iter_get_basic(&i, &ret);
	return ret;
}

//For every pair of a name and a variant
template<class F>
static void forEachProperty(DBusMessageIter &dictionary, F function)
{
	forEach(dictionary, [&](DBusMessageIter &i)
		{
			const std::string key = getString(i);
			if(!bus().message_iter_next(&i) || bus().message_iter_get_arg_type(&i) != DBUS_TYPE_VARIANT) return;
			DBusMessageIter value;
			bus().message_iter_recurse(&i, &value);
			function(key, value); });
}

/*
----------------------------------------
   PLAYERS
----------------------------------------
*/

struct SPlayer
{
	std::string name; //on the bus
	bool playing = false;
	SSongInfo song;
};

static std::vector<SPlayer> findPlayers(CConnection &c)
{
	std::vector<SPlayer> ret;
	DBusMessage *m = c.call("org.freedesktop.DBus", "/org/freedesktop/DBus", "org.freedesktop.DBus", "ListNames");
	if(m == nullptr) return ret;
	DBusMessageIter i;
	if(bus().message_iter_init(m, &i))
		forEach(i, [&ret](DBusMessageIter &name)
			{
				SPlayer p;
				p.name = getString(name);
				//playerctld only repeats what the others say
				if(p.name.compare(0, sizeof(PREFIX) - 1, PREFIX) == 0 && p.name != PREFIX "playerctld" && ret.size() < MAX_PLAYERS) ret.push_back(p); });
	bus().message_unref(m);
	return ret;
}

static bool readPlayer(CConnection &c, SPlayer &p)
{
	DBusMessage *m = c.call(p.name.c_str(), "/org/mpris/MediaPlayer2", "org.freedesktop.DBus.Properties", "GetAll", PLAYER_INTERFACE);
	if(m == nullptr) return false;
	std::vector<std::string> comments;
	DBusMessageIter i;
	if(bus().message_iter_init(m, &i))
		forEachProperty(i, [&](const std::string &key, DBusMessageIter &value)
			{
				if(key == "PlaybackStatus") p.playing = getString(value) == "Playing";
				if(key != "Metadata") return;
				forEachProperty(value, [&](const std::string &data, DBusMessageIter &v)
					{
						if(data == "xesam:title") comments.push_back("TITLE=" + getString(v));
						if(data != "xesam:artist") return;
						std::string artists = getString(v); //some programs don't make a list of it
						forEach(v, [&artists](DBusMessageIter &artist) { artists += (artists == "" ? "" : ", ") + getString(artist); });
						comments.push_back("ARTIST=" + artists); }); });
	bus().message_unref(m);
	p.song = SSongInfo::find("", comments, {}); //also removes strange characters
	return true;
}

static CString readName(CConnection &c, const std::string &player)
{
	std::string ret;
	if(DBusMessage *m = c.call(player.c_str(), "/org/mpris/MediaPlayer2", "org.freedesktop.DBus.Properties", "Get", "org.mpris.MediaPlayer2", "Identity"))
	{
		DBusMessageIter i, value;
		if(bus().message_iter_init(m, &i) && bus().message_iter_get_arg_type(&i) == DBUS_TYPE_VARIANT)
		{
			bus().message_iter_recurse(&i, &value);
			ret = getString(value);
		}
		bus().message_unref(m);
	}
	if(ret == "")
	{
		//Like org.mpris.MediaPlayer2.vlc.instance123
		ret = player.substr(sizeof(PREFIX) - 1);
		ret = ret.substr(0, ret.find('.'));
	}
	return SSongInfo::find("", {"TITLE=" + ret}, {}).title;
}

bool CMediaPlayer::isSupported() { return bus().loaded; }

void CMediaPlayer::start()
{
	if(isRunning() || !isSupported()) return;
	m_State = SState();
	m_Stop = m_Next = false;
	m_Thread = std::thread(&CMediaPlayer::run, this);
}

void CMediaPlayer::run()
{
	CConnection connection;
	std::string current; //on the bus
	CString currentName;
	std::unique_lock<std::mutex> lock(m_Mutex);
	while(!m_Stop)
	{
		const bool next = m_Next;
		m_Next = false;
		lock.unlock();

		SState state;
		state.ready = true;
		if(connection.open())
		{
			if(next && current != "")
			{
				connection.send(current.c_str(), "/org/mpris/MediaPlayer2", PLAYER_INTERFACE, "Next");
				std::this_thread::sleep_for(std::chrono::milliseconds(150)); //then it already has the new title
			}

			//The same program as before, as long as it is playing
			SPlayer best;
			for(SPlayer &p : findPlayers(connection))
				if((!best.playing || p.name == current) && readPlayer(connection, p) && p.playing) best = p;
			if(best.playing)
			{
				if(best.name != current) currentName = readName(connection, best.name);
				current = best.name;
				state.playing = true;
				state.player = currentName;
				state.song = best.song;
			}
			else current = "";
			connection.clean();
		}

		lock.lock();
		m_State = state;
		m_Wake.wait_for(lock, std::chrono::milliseconds(INTERVAL), [this] { return m_Stop || m_Next; });
	}
}

#elif !defined(_WIN32)

bool CMediaPlayer::isSupported() { return false; }
void CMediaPlayer::start() {}
void CMediaPlayer::run() {}

#endif
