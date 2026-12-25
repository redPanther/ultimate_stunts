/***************************************************************************
                          mediatest.cpp  -  What other music players play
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



#include <atomic>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <functional>
#include <map>
#include <string>
#include <thread>
#include <vector>

#include <dbus/dbus.h>

#include "mediaplayer.h"

//Run this with dbus-run-session: it needs a bus without any other players

static int failures = 0;

static void check(bool ok, const char *what)
{
	fprintf(stderr, "%s %s\n", ok ? "ok  " : "FAIL", what);
	if(!ok) failures++;
}

//A music player that nobody can hear
class CFakePlayer
{
public:
	std::mutex m_Mutex; //for these values
	std::string m_Status = "Paused", m_Title;
	std::vector<std::string> m_Artists;
	bool m_ArtistIsText = false, m_Hangs = false;
	std::atomic<int> m_Next{0};

	CFakePlayer(const std::string &name, const std::string &identity) : m_Identity(identity)
	{
		DBusError error;
		dbus_error_init(&error);
		m_Connection = dbus_bus_get_private(DBUS_BUS_SESSION, &error);
		if(m_Connection == nullptr) return;
		dbus_connection_set_exit_on_disconnect(m_Connection, false);
		dbus_bus_request_name(m_Connection, ("org.mpris.MediaPlayer2." + name).c_str(), 0, &error);
		m_Thread = std::thread(&CFakePlayer::run, this);
	}

	~CFakePlayer()
	{
		m_Stop = true;
		if(m_Thread.joinable()) m_Thread.join();
		if(m_Connection == nullptr) return;
		dbus_connection_close(m_Connection);
		dbus_connection_unref(m_Connection);
	}

	void set(const char *status, const char *title, const std::vector<std::string> &artists)
	{
		std::lock_guard<std::mutex> lock(m_Mutex);
		m_Status = status;
		m_Title = title;
		m_Artists = artists;
	}

private:
	std::string m_Identity;
	DBusConnection *m_Connection = nullptr;
	std::thread m_Thread;
	std::atomic<bool> m_Stop{false};

	static void addVariant(DBusMessageIter &to, const char *type, const std::function<void(DBusMessageIter &)> &fill)
	{
		DBusMessageIter v;
		dbus_message_iter_open_container(&to, DBUS_TYPE_VARIANT, type, &v);
		fill(v);
		dbus_message_iter_close_container(&to, &v);
	}

	static void addText(DBusMessageIter &to, const std::string &text)
	{
		const char *t = text.c_str();
		dbus_message_iter_append_basic(&to, DBUS_TYPE_STRING, &t);
	}

	static void addProperty(DBusMessageIter &dictionary, const char *name, const char *type, const std::function<void(DBusMessageIter &)> &fill)
	{
		DBusMessageIter e;
		dbus_message_iter_open_container(&dictionary, DBUS_TYPE_DICT_ENTRY, nullptr, &e);
		addText(e, name);
		addVariant(e, type, fill);
		dbus_message_iter_close_container(&dictionary, &e);
	}

	void addAll(DBusMessageIter &to)
	{
		DBusMessageIter d;
		dbus_message_iter_open_container(&to, DBUS_TYPE_ARRAY, "{sv}", &d);
		addProperty(d, "Volume", "d", [](DBusMessageIter &v)
			{
				const double volume = 0.5;
				dbus_message_iter_append_basic(&v, DBUS_TYPE_DOUBLE, &volume); });
		addProperty(d, "Metadata", "a{sv}", [this](DBusMessageIter &v)
			{
				DBusMessageIter m;
				dbus_message_iter_open_container(&v, DBUS_TYPE_ARRAY, "{sv}", &m);
				addProperty(m, "mpris:length", "x", [](DBusMessageIter &x)
					{
						const dbus_int64_t length = 1000000;
						dbus_message_iter_append_basic(&x, DBUS_TYPE_INT64, &length); });
				if(m_Title != "") addProperty(m, "xesam:title", "s", [this](DBusMessageIter &x) { addText(x, m_Title); });
				if(m_ArtistIsText) addProperty(m, "xesam:artist", "s", [this](DBusMessageIter &x) { addText(x, m_Artists[0]); });
				else addProperty(m, "xesam:artist", "as", [this](DBusMessageIter &x)
					{
						DBusMessageIter a;
						dbus_message_iter_open_container(&x, DBUS_TYPE_ARRAY, "s", &a);
						for(const std::string &artist : m_Artists) addText(a, artist);
						dbus_message_iter_close_container(&x, &a); });
				dbus_message_iter_close_container(&v, &m); });
		addProperty(d, "PlaybackStatus", "s", [this](DBusMessageIter &v) { addText(v, m_Status); });
		dbus_message_iter_close_container(&to, &d);
	}

	void run()
	{
		while(!m_Stop && dbus_connection_read_write(m_Connection, 20))
			while(DBusMessage *m = dbus_connection_pop_message(m_Connection))
			{
				std::lock_guard<std::mutex> lock(m_Mutex);
				DBusMessage *answer = nullptr;
				if(!m_Hangs && dbus_message_is_method_call(m, "org.freedesktop.DBus.Properties", "GetAll"))
				{
					answer = dbus_message_new_method_return(m);
					DBusMessageIter i;
					dbus_message_iter_init_append(answer, &i);
					addAll(i);
				}
				else if(!m_Hangs && dbus_message_is_method_call(m, "org.freedesktop.DBus.Properties", "Get"))
				{
					answer = m_Identity == "" ? dbus_message_new_error(m, DBUS_ERROR_FAILED, "no") : dbus_message_new_method_return(m);
					DBusMessageIter i;
					dbus_message_iter_init_append(answer, &i);
					if(m_Identity != "") addVariant(i, "s", [this](DBusMessageIter &v) { addText(v, m_Identity); });
				}
				else if(dbus_message_is_method_call(m, "org.mpris.MediaPlayer2.Player", "Next"))
				{
					m_Next++;
					m_Title = "Song " + std::to_string(m_Next);
				}
				if(answer != nullptr)
				{
					dbus_connection_send(m_Connection, answer, nullptr);
					dbus_connection_flush(m_Connection);
					dbus_message_unref(answer);
				}
				dbus_message_unref(m);
			}
	}
};

static bool waitFor(const CMediaPlayer &player, const std::function<bool(const CMediaPlayer::SState &)> &condition, int ms = 4000)
{
	const auto end = std::chrono::steady_clock::now() + std::chrono::milliseconds(ms);
	while(std::chrono::steady_clock::now() < end)
	{
		if(condition(player.getState())) return true;
		std::this_thread::sleep_for(std::chrono::milliseconds(10));
	}
	const CMediaPlayer::SState s = player.getState();
	fprintf(stderr, "     ready %d, playing %d, %s: %s\n", s.ready, s.playing, s.player.c_str(), s.song.getText().c_str());
	return false;
}

int main(int, char *[])
{
	typedef const CMediaPlayer::SState &state;
	dbus_threads_init_default();
	check(CMediaPlayer::isSupported(), "D-Bus can be loaded");
	const char *names[][2] = {{"Spotify.exe", "Spotify"}, {"SpotifyAB.SpotifyMusic_zpdnekdrzrea0!Spotify", "Spotify"}, {"Chrome", "Chrome"},
		{"Microsoft.ZuneMusic_8wekyb3d8bbwe!Microsoft.ZuneMusic", "ZuneMusic"}, {"49297T.Player_ab12!App", "Player"}, {"C:\\Music\\vlc.exe", "vlc"}, {"308046B0AF4A39CB", ""}, {"", ""}, {"!", ""}, {".exe", "exe"}};
	for(const auto &n : names) check(CMediaPlayer::getPlayerName(n[0]) == n[1], n[0]);

	CMediaPlayer player;
	check(!player.getState().ready, "nothing is known at first");
	player.start();
	check(waitFor(player, [](state s) { return s.ready && !s.playing; }), "without a player");

	{
		CFakePlayer spotify("spotify", "Spotify"), browser("firefox.instance_1", "");
		spotify.set("Paused", "Not this one", {"Nobody"});
		check(!waitFor(player, [](state s) { return s.playing; }, 1500), "a player that is paused doesn't count");
		spotify.set("Playing", "Night\tdrive", {"First", "Second"});
		check(waitFor(player, [](state s) { return s.playing && s.player == "Spotify" && s.song.artist == "First, Second" && s.song.title == "Night drive"; }), "title, artists and name of the player");

		browser.set("Playing", "Some video", {});
		check(!waitFor(player, [](state s) { return s.player != "Spotify"; }, 2500), "keeps the player while it is playing");
		player.next();
		check(waitFor(player, [](state s) { return s.song.title == "Song 1"; }) && spotify.m_Next == 1 && browser.m_Next == 0, "the next song");
		spotify.set("Stopped", "", {});
		check(waitFor(player, [](state s) { return s.playing && s.player == "firefox" && s.song.getText() == "Some video"; }), "changes to another player, also without an identity");

		{
			std::lock_guard<std::mutex> lock(browser.m_Mutex);
			browser.m_ArtistIsText = true;
			browser.m_Artists = {"As a text"};
		}
		check(waitFor(player, [](state s) { return s.song.artist == "As a text"; }), "an artist of the wrong type");
		browser.set("Playing", "", {"As a text"});
		check(waitFor(player, [](state s) { return s.playing && s.song.title == ""; }), "no title");
		browser.set("Playing", "Back again", {"x"});

		//A program that doesn't answer must not stop the other one
		{
			std::lock_guard<std::mutex> lock(spotify.m_Mutex);
			spotify.m_Hangs = true;
		}
		check(waitFor(player, [](state s) { return s.song.title == "Back again"; }), "another program hangs");
	}
	check(waitFor(player, [](state s) { return !s.playing; }), "all players are closed");

	const auto begin = std::chrono::steady_clock::now();
	player.stop();
	check(!player.isRunning() && !player.getState().ready && std::chrono::steady_clock::now() - begin < std::chrono::seconds(2), "stops quickly");
	player.start();
	check(waitFor(player, [](state s) { return s.ready; }), "starts again");
	player.stop();

	setenv("DBUS_SESSION_BUS_ADDRESS", "unix:path=/nowhere", 1);
	player.start();
	check(waitFor(player, [](state s) { return s.ready && !s.playing; }), "without a bus");
	return failures == 0 ? 0 : 1;
}
