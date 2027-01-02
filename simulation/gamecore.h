/***************************************************************************
                          gamecore.h  -  The core of the game
                             -------------------
    begin                : do okt 14 2004
    copyright            : (C) 2004 by CJP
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

#ifndef GAMECORE_H
#define GAMECORE_H

#include <any>
#include <deque>
#include <vector>

//Frequently used
#include "cstring.h"
#include "lconfig.h"
#include "usmacros.h"
#include "timer.h"

//Simulation stuff
#include "playercontrol.h"
#include "clientplayercontrol.h"
#include "rulecontrol.h"
#include "world.h"

//Player stuff
#include "objectchoice.h"
#include "player.h"

//Other things
#include "filecontrol.h"
#include "hiscorefile.h"

/**
  *@author CJP
  */

#include "racestatus.h"
#include "stunts.h"

class CGhost;
class CReplayer;

class CGameCore
{
public:
	CGameCore();
	virtual ~CGameCore();

	//step 1: initialise network connection etc.
	//the last function call defines the current state
	bool initLocalGame(const CString &trackfile);
	bool initClientGame(const CString &host, unsigned int port, bool keepOldReplay = false);
	bool initReplayGame(const CString &replayfile);

	//The next local games are about stunt points instead of time
	bool m_TrackFailed = false; //the last one could not be loaded, for example because it is not finished
	bool m_StuntMode;

	//The next local games show the best race as a ghost car, if it is a time trial. Without it, a new best race is still saved
	bool m_ShowGhost = true;

	//The next local games are only to look at: they leave no replay, ghost or results
	bool m_Demo = false;

	//A car without a player, instead of step 2; false if it's not possible
	bool addCar(const CObjectChoice &choice);

	//The weather of the next game, for the server
	CString getConditionsText() const { return m_NextConditions.getText(); }

	//step 2: add players
	bool addPlayer(CPlayer *p, CObjectChoice choice);

	//step 3: wait for the start signal and load everything
	typedef bool (*LoadStatusCallback)(const CString &t, float);
	virtual bool readyAndLoad(LoadStatusCallback callBackFun = nullptr);

	//step 4: start the game time counter
	void setStartTime(float offset = 0.0);

	//step 5: Play
	virtual bool update(); //true = continue false = leave
	void setPause(bool pause = true);

	/*
	Going back in time, only in local games with one human player. The state of the race is saved several
	times per second, for the last seconds. A race in which this has been used doesn't count: there are no
	best times, medals or ghosts from it.
	*/
	bool m_AllowRewind = false; //for the next games
	bool canRewind() const;
	float getOldestTime() const { return m_Snapshots.empty() ? theWorld->m_LastTime : m_Snapshots.front().time; }
	float goBack(float time); //to the closest saved state; returns its time
	bool wasRewound() const { return m_WasRewound; } //the current game, or the last one

	/*
	Driving on from a moment of a replay. This starts a local game, instead of step 1; step 2 is for the cars in
	getContinuedCars(), in this order, and one of them is human. After setStartTime(), continueReplay() goes through the replay, so
	that the rules, the times and the new recording are like in a race that has been driven until then. If the human
	car has already crashed or finished, it goes back to some seconds before that. Such a race doesn't count, like a rewound one.
	*/
	bool initContinuedGame(const CString &replayfile);
	const std::vector<CObjectChoice> &getContinuedCars() const { return m_ContinuedCars; }
	bool continueReplay(float time); //false if it isn't possible

	//step 6: Get hiscore+replay data and stop game (go back to step 1 or 2)
	//this does not undo step 1
	//to stop a network connection, init a local game
	void stopGame(bool saveHiscore = true);

	//step 7: Get result information of last game (hiscore, replay)
	//The places of the players in the last local game; empty if it hasn't really started
	const std::vector<unsigned int> &getPlaces() const { return m_LastPlaces; }

	//More about the cars of the players, in the same order
	struct SResult
	{
		bool finished;
		float damage;
		int stuntPoints;
		bool human = false, crashed = false;
		float averageSpeed = 0.0, topSpeed = 0.0, impactSpeed = 0.0; //m/s
		unsigned int numJumps = 0;
		unsigned int place = 1;
		float distance = 0.0; //m
	};
	const std::vector<SResult> &getResults() const { return m_LastResults; }

	CHiscore getHiscore(bool onlyThisGame = false);
	CString getReplayFile() { return m_ReplayFile; }
	CString getTrackFile() const { return m_TrackFile; }

	//some tools
	//TODO: place these e.g. in CWorld
	bool isLocalPlayer(unsigned int ID);

	float getFPS() { return m_FPS; }

protected:
	CWorld *m_World;
	std::vector<CPlayer *> m_Players;
	CRaceStatus m_RaceStatus;
	CStunts m_Stunts;
	struct SSnapshot
	{
		float time = 0.0;
		std::vector<CCar::SState> cars;
		std::vector<std::any> players;
		SRuleState rules;
		CRaceStatus raceStatus;
		CStunts stunts;
		long recordedSize = 0;
	};
	std::deque<SSnapshot> m_Snapshots;
	std::vector<CObjectChoice> m_ContinuedCars;
	virtual void onContinuedFrame() {} //for every moment of the replay before the race goes on
	bool m_WasRewound = false;
	void saveSnapshot(); //if it's time for it
	std::vector<unsigned int> m_LastPlaces;
	std::vector<SResult> m_LastResults;
	bool allHumansReady() const;
	CGhost *m_Ghost; //one of the simulations; nullptr if this isn't a local game
	CPlayerControl *m_PCtrl;
	std::vector<CSimulation *> m_Simulations;
	CReplayer *m_Recorder = nullptr; //one of the simulations; nullptr if nothing is recorded or played
	CClientNet *m_ClientNet;
	CString m_TrackFile;
	SConditions m_NextConditions; //of the next game

	CString m_ReplayFile;

	enum
	{
		eLocalGame,
		eNetworkGame,
		eReplayGame
	} m_GameType;

	CHiscore m_LastHiscores;
	CHiscore m_LastHiscoresThisGame;

	CTimer m_Timer; //for the FPS counter
	float m_TimerOffset = 0.0; //timer offset relative to game time
	float m_PauseStartTime = 0.0; //timer time when the last pause started
	float m_GlobalTimeAccel = 0.0; //time acceleration (1.0 = normal)
	float m_FPS;

	virtual bool loadTrackData();
	virtual bool loadMovObjData();

	void collectHiscoreData(bool saveHiscore);

	//Continue a replay at another time
	void setReplayTime(float t);

	void resetGame();
	void unloadGame();
	virtual void unloadData();
};

#endif
