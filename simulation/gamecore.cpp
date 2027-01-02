/***************************************************************************
                          gamecore.cpp  -  The core of the game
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

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <unistd.h>

#include "translate.h"
#include "debug.h"

#include "usmacros.h"
#include "lconfig.h"

#include "clientsim.h"
#include "physics.h"
#include "approximation.h"
#include "replayer.h"
#include "ghost.h"

#include "car.h"
#include "carinput.h"

#include "gamecore.h"


CGameCore::CGameCore()
{
	m_World = new CWorld();
	m_PCtrl = nullptr;
	m_Ghost = nullptr;
	m_StuntMode = false;
	m_ClientNet = nullptr;
	m_GameType = eLocalGame;
	m_FPS = 0.0;

	initLocalGame(""); //just to get it into some state
}

CGameCore::~CGameCore()
{
	unloadGame();

	if(m_ClientNet != nullptr)
		delete m_ClientNet;

	delete m_World;
}

bool CGameCore::initLocalGame(const CString &trackfile)
{
	unloadGame();

	//delete client network of previous game sessions
	if(m_ClientNet != nullptr)
		delete m_ClientNet;
	m_ClientNet = nullptr;

	m_TrackFile = trackfile;
	m_ReplayFile = LAST_REPLAY_FILE;
	m_GameType = eLocalGame;

	resetGame();
	return true;
}

bool CGameCore::initClientGame(const CString &host, unsigned int port, bool keepOldReplay)
{
	unloadGame();

	//delete old clientnet only if it's different
	if(m_ClientNet != nullptr && !(m_ClientNet->getHost() == host && m_ClientNet->getPort() == port))
	{
		delete m_ClientNet;
		m_ClientNet = nullptr;
	}

	//new clientnet if we don't have one
	if(m_ClientNet == nullptr)
	{
		m_ClientNet = new CClientNet(host, port);
	}

	if(!(m_ClientNet->isConnected()))
	{
		initLocalGame(m_TrackFile);
		return false;
	}

	m_ReplayFile = LAST_REPLAY_FILE;

	//Deleting it will make the client to download it from the server
	//at the end of the game
	if(!keepOldReplay)
		deleteDataFile(LAST_REPLAY_FILE);

	m_GameType = eNetworkGame;

	resetGame();
	return true;
}

bool CGameCore::initReplayGame(const CString &replayfile)
{
	unloadGame();

	//delete client network of previous game sessions
	if(m_ClientNet != nullptr)
		delete m_ClientNet;
	m_ClientNet = nullptr;

	m_ReplayFile = replayfile;
	m_GameType = eReplayGame;

	resetGame();
	return true;
}

//A copy, because the new race is recorded in the file that is often the one to be continued
#define CONTINUED_REPLAY "continued_race.repl"

bool CGameCore::initContinuedGame(const CString &replayfile)
{
	if(!dataFileExists(replayfile) || !copyDataFile(replayfile, CONTINUED_REPLAY)) return false;
	CString track;
	SConditions conditions;
	bool stunts = false;
	{
		CReplayer replay(nullptr);
		if(!replay.open(CONTINUED_REPLAY, false) || replay.m_ObjectList.empty()) return false;
		track = replay.m_TrackFile;
		m_ContinuedCars = replay.m_ObjectList;
		conditions.readFrom(m_ContinuedCars[0].m_Parameters);
		stunts = replay.isStuntRace();
	}
	if(!dataFileExists(track)) return false;
	initLocalGame(track);
	m_NextConditions = conditions;
	m_StuntMode = stunts;
	return true;
}

bool CGameCore::addPlayer(CPlayer *p, CObjectChoice choice)
{
	if(m_PCtrl == nullptr) return false;

	int id = m_PCtrl->addPlayer(choice);
	p->m_MovingObjectId = id;
	p->m_PlayerId = 0;
	if(id < 0)
		return false; //sim doesn't accept player

	//here the player's name is set
	p->m_Name = choice.m_PlayerName;

	//ad it to the player array
	m_Players.push_back(p);
	if(p->isHuman() && m_Ghost != nullptr) m_Ghost->addHumanPlayer(id, choice);
	return true;
}

bool CGameCore::addCar(const CObjectChoice &choice)
{
	return m_PCtrl != nullptr && m_PCtrl->addPlayer(choice) >= 0;
}

bool CGameCore::readyAndLoad(LoadStatusCallback callBackFun)
{
	if(callBackFun != nullptr)
		if(!callBackFun(_("Game is being started"), 0.0))
		{
			return false;
		}

	//pre-load:
	switch(m_GameType)
	{
		case eLocalGame:
			break;
		case eNetworkGame:
		{
			CClientSim *csim = (CClientSim *)(m_Simulations[0]); //TODO: less dirty
			m_TrackFile = csim->getTrackname(callBackFun);

			if(m_TrackFile == "") //didn't get track name
			{
				resetGame();
				return false;
			}

			//The server can add the weather
			int pos = m_TrackFile.inStr('\t');
			if(pos > 0)
			{
				m_NextConditions.setText(m_TrackFile.mid(pos + 1));
				m_TrackFile = m_TrackFile.mid(0, pos);
			}
		}
		break;
		case eReplayGame:
		{
			CReplayer *replayer = m_Recorder;
			replayer->open(m_ReplayFile, false); //start playing the replay file
			m_TrackFile = replayer->m_TrackFile;
			if(!replayer->m_ObjectList.empty()) m_NextConditions.readFrom(replayer->m_ObjectList[0].m_Parameters);

			m_Players.clear();
			m_PCtrl->clearPlayerList();
			for(unsigned int i = 0; i < replayer->m_ObjectList.size(); i++)
			{
				CObjectChoice &oc = replayer->m_ObjectList[i];
				debugPrint("Loading player %d: %s, %s\n", i, oc.m_Filename.c_str(), oc.m_PlayerName.c_str());
				if(m_PCtrl->addPlayer(oc) < 0)
				{
					printf("Error: player was refused!\n");
					resetGame();
					return false;
				}
			}
		}
		break;
		default:
			break;
	}

	debugPrint(
		"\n"
		"--------------------\n"
		"Some important data:\n"
		"--------------------\n"
		" Track file: \"%s\"\n"
		"Replay file: \"%s\"\n"
		"--------------------\n",
		m_TrackFile.c_str(),
		m_ReplayFile.c_str());

	if(callBackFun != nullptr)
		if(!callBackFun(_("Loading files"), -1.0))
		{
			resetGame();
			return false;
		}

	if(!loadTrackData() || !loadMovObjData())
	{
		resetGame(); //also removes what is there of a damaged file
		return false;
	}

	if(callBackFun != nullptr)
		if(!callBackFun(_("Ready"), -1.0))
		{
			resetGame();
			return false;
		}

	//post-load:
	switch(m_GameType)
	{
		case eLocalGame:
		{
			if(m_Recorder != nullptr) m_Recorder->open(m_ReplayFile, true); //start recording the replay file
		}
		break;
		case eNetworkGame:
		{
			debugPrint("Telling the server that we're ready\n");
			m_ClientNet->sendReady();

			debugPrint("Wait until everybody is ready\n");
			m_ClientNet->wait4Ready();
		}
		break;
		case eReplayGame:
		default:
			break;
	}

	return true;
}

void CGameCore::setStartTime(float offset)
{
	//TODO: some time synchronisation between server and client
	float tnow = m_Timer.getTime();

	m_GlobalTimeAccel = 1.0;
	CString cnf = theMainConfig->getValue("simulation", "global_t_accel");
	if(cnf != "")
		m_GlobalTimeAccel = cnf.toFloat();

	theWorld->m_LastTime = -3.01 + offset;
	m_TimerOffset = m_GlobalTimeAccel * tnow - theWorld->m_LastTime;
	m_FPS = 0.0;

	m_World->m_Paused = false;

	usleep(1000); //< 1000 fps. Just to avoid getting too high FPS in the first frame
}

bool CGameCore::update()
{
	//Game time info:
	if(m_World->m_Paused && theWorld->m_LastTime > 0.0)
	{
		{
			float currTime = m_GlobalTimeAccel * m_Timer.getTime();
			float dt = currTime - m_PauseStartTime + 0.00001; //to avoid division by zero

			theWorld->m_Lastdt = dt;
			m_PauseStartTime = currTime;
		}

		//Pause message:
		{
			static int time = -1;
			int timeNow = int(theWorld->m_LastTime);
			if(timeNow != time)
			{
				time = timeNow;

				CChatMessage msg;
				msg.m_Message = _("Game paused");

				msg.m_ToMovingObject = -1;
				theWorld->m_ChatSystem.sendMessage(msg);
			}
		}
	}
	else
	{
		float currTime = m_GlobalTimeAccel * m_Timer.getTime() - m_TimerOffset;

		float dt = currTime - theWorld->m_LastTime + 0.00001; //to avoid division by zero

		theWorld->m_Lastdt = dt;
		theWorld->m_LastTime = currTime;
	}

	if(theWorld->m_Lastdt > 0.5)
	{
#ifdef DEBUGMSG
		printf("Warning: Low update time detected\n");
#endif
		theWorld->m_Lastdt = 0.5;
	}

	//FPS:
	float fpsnu = m_GlobalTimeAccel / theWorld->m_Lastdt;
	m_FPS = 0.9 * m_FPS + 0.1 * fpsnu;

	if(m_GameType == eNetworkGame)
	{
		usleep(10000); //< 100 fps. Just to give a server process some CPU time
		m_ClientNet->m_ReceiveBuffer.clear(); //all messages that were not used in the previous turn
		m_ClientNet->receiveData(1); //1 millisecond
	}

	for(unsigned int i = 0; i < m_Players.size(); i++)
		m_Players[i]->update(); //Makes moving decisions

	bool retval = true;
	for(unsigned int i = 0; i < m_Simulations.size(); i++)
	{
		retval = retval && m_Simulations[i]->update(); //Modifies world object
	}
	m_RaceStatus.update();
	if(m_GameType == eLocalGame) m_Stunts.update();
	if(!theWorld->m_Paused && canRewind()) saveSnapshot();
	if(m_GameType == eLocalGame && allHumansReady()) retval = false;

	//Do the chatsystem message delivery
	switch(m_GameType)
	{
		case eNetworkGame:
		{
			//send the entire outgoing queue. Receiving is done by CClientSim
			//false = don't wait for the confirmation
			for(unsigned int i = 0; i < theWorld->m_ChatSystem.m_OutQueue.size(); i++)
			{
				CMessageBuffer b = theWorld->m_ChatSystem.m_OutQueue[i].getBuffer();
				m_ClientNet->sendDataReliable(b, false);
			}

			theWorld->m_ChatSystem.m_OutQueue.clear();
		}
		break;
		case eLocalGame:
		case eReplayGame:
		default:
			theWorld->m_ChatSystem.loopBack(); //local delivery
			break;
	}

	theWorld->m_ChatSystem.deliverMessages();

	if(!retval && m_GameType == eLocalGame) //if we stop a local game
	{
		//Close the recording of the replay file
		//to make it available as soon as possible for download
		if(m_Recorder != nullptr) m_Recorder->close(); //stop recording the replay file
	}

	return retval;
}

//Don't let the human players wait for a long time after their race
bool CGameCore::allHumansReady() const
{
	bool humans = false;
	for(unsigned int i = 0; i < m_Players.size(); i++)
	{
		if(!m_Players[i]->isHuman()) continue;
		humans = true;
		const CCarRuleStatus &status = ((const CCar *)theWorld->getMovingObject(m_Players[i]->m_MovingObjectId))->m_RuleStatus;
		if(status.state <= CCarRuleStatus::eRacing || theWorld->m_LastTime < status.finishTime + 8.0) return false;
	}
	return humans;
}

void CGameCore::setPause(bool pause)
{
	if(m_GameType != eLocalGame && m_GameType != eReplayGame) return;
	if(theWorld->m_LastTime <= 0.0) return;

	m_World->m_Paused = pause;

	if(pause)
	{
		m_PauseStartTime = m_GlobalTimeAccel * m_Timer.getTime();
	}
	else
	{
		m_TimerOffset = m_GlobalTimeAccel * m_Timer.getTime() - theWorld->m_LastTime;
	}
}

bool CGameCore::canRewind() const
{
	if(m_GameType != eLocalGame || m_Demo || !m_AllowRewind || theWorld->m_LastTime <= 0.0) return false;
	const CCar *human = nullptr;
	for(const CPlayer *p : m_Players)
	{
		if(!p->isHuman()) continue;
		if(human != nullptr) return false; //it would not be fair for the others
		human = (const CCar *)theWorld->getMovingObject(p->m_MovingObjectId);
	}
	if(human == nullptr) return false;
	//Also after a crash, but not after the finish: that is the result
	return human->m_RuleStatus.state == CCarRuleStatus::eRacing || human->m_RuleStatus.state == CCarRuleStatus::eCrashed;
}

void CGameCore::saveSnapshot()
{
	const float interval = 0.2, duration = 20.0; //s
	const float now = theWorld->m_LastTime;
	if(!m_Snapshots.empty() && now < m_Snapshots.back().time + interval) return;

	SSnapshot s;
	s.time = now;
	for(unsigned int i = 0; i < theWorld->getNumObjects(CDataObject::eMovingObject); i++)
		s.cars.push_back(((const CCar *)theWorld->getMovingObject(i))->getState());
	for(const CPlayer *p : m_Players) s.players.push_back(p->getState());
	s.rules = ((const CRuleControl *)m_Simulations[0])->getState();
	s.raceStatus = m_RaceStatus;
	s.stunts = m_Stunts;
	s.recordedSize = m_Recorder != nullptr ? m_Recorder->getRecordedSize() : 0;
	m_Snapshots.push_back(std::move(s));
	while(m_Snapshots.front().time < now - duration) m_Snapshots.pop_front();
}

float CGameCore::goBack(float time)
{
	if(m_Snapshots.empty()) return theWorld->m_LastTime;
	while(m_Snapshots.size() > 1 && 0.5 * (m_Snapshots.back().time + m_Snapshots[m_Snapshots.size() - 2].time) > time) m_Snapshots.pop_back();

	const SSnapshot &s = m_Snapshots.back();
	theWorld->m_LastTime = s.time;
	for(unsigned int i = 0; i < s.cars.size(); i++) ((CCar *)theWorld->getMovingObject(i))->setState(s.cars[i]);
	for(unsigned int i = 0; i < s.players.size(); i++) m_Players[i]->setState(s.players[i]);
	((CRuleControl *)m_Simulations[0])->setState(s.rules);
	m_RaceStatus = s.raceStatus;
	m_Stunts = s.stunts;
	if(m_Recorder != nullptr) m_Recorder->goBack(s.recordedSize);
	if(m_Ghost != nullptr) m_Ghost->goBack(s.time);
	m_WasRewound = true;

	theWorld->m_Paused = false;
	m_TimerOffset = m_GlobalTimeAccel * m_Timer.getTime() - s.time;
	return s.time;
}

bool CGameCore::continueReplay(float time)
{
	const float beforeEnd = 3.0; //s, if there is a crash or the finish at the wanted time
	if(m_GameType != eLocalGame) return false;

	std::vector<CCar *> cars;
	for(unsigned int i = 0; i < theWorld->getNumObjects(CDataObject::eMovingObject); i++)
	{
		CMovingObject *mo = theWorld->getMovingObject(i);
		if(!mo->m_Ghost && mo->getType() == CMessageBuffer::car) cars.push_back((CCar *)mo);
	}
	const CCar *human = nullptr;
	for(const CPlayer *p : m_Players)
		if(p->isHuman()) human = (const CCar *)theWorld->getMovingObject(p->m_MovingObjectId);

	CReplayer replay(nullptr);
	if(human == nullptr || !replay.open(CONTINUED_REPLAY, false) || replay.m_ObjectList.size() != cars.size()) return false;

	CSimulation *rules = m_Simulations[0];
	theWorld->m_Lastdt = 0.01;
	if(!rules->update()) return false; //puts the cars at the start

	float t = 0.0;
	bool ended = false;
	while(!ended && replay.readFrame(t, true))
	{
		if(!(t > theWorld->m_LastTime) || t > 1e5) continue; //a damaged file
		theWorld->m_Lastdt = t - theWorld->m_LastTime;
		theWorld->m_LastTime = t;

		std::vector<float> damages;
		for(CCar *car : cars)
		{
			car->completeState(theWorld->m_Lastdt);
			damages.push_back(car->m_RuleStatus.m_Damage);
		}
		for(CPlayer *p : m_Players)
		{
			if(p->isHuman()) continue;
			p->update(); //only so that it knows where it is
			((CCarInput *)theWorld->getMovingObject(p->m_MovingObjectId)->m_InputData)->m_Reset = false;
		}

		//Everything but the physics, because the movement is already known
		for(CSimulation *s : m_Simulations)
			if(dynamic_cast<CPhysics *>(s) == nullptr) s->update();
		for(unsigned int i = 0; i < cars.size(); i++) cars[i]->m_RuleStatus.m_Damage = damages[i]; //the collisions are already included
		m_RaceStatus.update();
		m_Stunts.update();
		theWorld->m_ChatSystem.m_OutQueue.clear();
		if(t <= 0.0) continue;

		if(human->m_RuleStatus.state != CCarRuleStatus::eRacing)
		{
			time = std::min(time, t - beforeEnd);
			ended = true;
		}
		else
		{
			saveSnapshot();
			onContinuedFrame();
			ended = t >= time;
		}
	}
	replay.close();
	deleteDataFile(CONTINUED_REPLAY);
	for(CCar *car : cars) car->m_AnyTime = car->m_ExactData = false;
	if(m_Snapshots.empty()) return false;

	goBack(time);
	return true;
}

void CGameCore::setReplayTime(float t)
{
	if(m_GameType != eReplayGame) return;
	if(t < theWorld->m_LastTime) m_Recorder->rewind();
	theWorld->m_LastTime = t;
	m_TimerOffset = m_GlobalTimeAccel * m_Timer.getTime() - t;
}

void CGameCore::stopGame(bool saveHiscore)
{
	//first make a backup of the hiscore data
	if(theWorld->getNumObjects(CDataObject::eMovingObject) > 0)
		collectHiscoreData(saveHiscore);

	//then, unload the game
	resetGame();
}

void CGameCore::resetGame()
{
	unloadGame();

	m_NextConditions = SConditions();
	if(m_GameType == eLocalGame) m_NextConditions.choose();

	switch(m_GameType)
	{
		case eLocalGame:
		{
			m_PCtrl = new CPlayerControl;
			m_Simulations.push_back(new CRuleControl);
			m_Simulations.push_back(new CPhysics(theMainConfig));
			if(m_Demo) break;
			m_Recorder = new CReplayer(m_PCtrl);
			m_Simulations.push_back(m_Recorder);
			m_Ghost = new CGhost(m_TrackFile, m_ShowGhost);
			m_Simulations.push_back(m_Ghost);
		}
		break;
		case eNetworkGame:
		{
			m_PCtrl = new CClientPlayerControl(m_ClientNet);
			m_Simulations.push_back(new CClientSim(this, m_ClientNet));
			m_Simulations.push_back(new CApproximation);
			//TODO: CPhysics for slow connections
		}
		break;
		case eReplayGame:
		{
			m_PCtrl = new CPlayerControl;
			m_Recorder = new CReplayer(m_PCtrl);
			m_Simulations.push_back(m_Recorder);
			m_Simulations.push_back(new CApproximation);
		}
		break;
		default:
			break;
	}
}

void CGameCore::unloadGame()
{
	for(unsigned int i = 0; i < m_Simulations.size(); i++)
		delete m_Simulations[i];
	m_Simulations.clear();
	m_Ghost = nullptr;
	m_Recorder = nullptr;

	m_Players.clear();

	if(m_PCtrl != nullptr)
		delete m_PCtrl;
	m_PCtrl = nullptr;

	unloadData();
}

bool CGameCore::loadTrackData()
{
	debugPrint("---World track data\n");
	int ret = m_World->loadObject(m_TrackFile, CParamList(), CDataObject::eTrack);

	m_TrackFailed = ret < 0;
	if(m_TrackFailed)
	{
		printf("Loading the track failed\n");
		return false;
	}

	m_World->m_Handling = m_GameType == eLocalGame ? SHandling::fromConfig() : SHandling();
	m_World->m_StuntMode = m_StuntMode && m_GameType == eLocalGame;
	m_World->m_Conditions = m_NextConditions;
	m_World->m_Conditions.apply(m_World->getTrack()->m_Environment);
	return true;
}

bool CGameCore::loadMovObjData()
{
	debugPrint("---World object data\n");
	if(!m_PCtrl->loadObjects()) //loads them into the world
	{
		printf("Error while loading moving objects\n");
		return false;
	}
	if(m_Ghost != nullptr && !theWorld->m_StuntMode) m_Ghost->loadObject(m_Players.size() == 1);
	for(const CPlayer *p : m_Players)
	{
		CMovingObject *mo = theWorld->getMovingObject(p->m_MovingObjectId);
		if(mo == nullptr || mo->getType() != CMessageBuffer::car) continue;
		((CCar *)mo)->m_DriverName = p->m_Name;
		((CCar *)mo)->m_HumanDriver = p->isHuman();
	}
	m_RaceStatus.reset();
	m_Stunts.reset();
	m_Snapshots.clear();
	m_WasRewound = false;
	return true;
}

void CGameCore::unloadData()
{
	debugPrint("---World data\n");
	m_World->unloadAll();
}

bool CGameCore::isLocalPlayer(unsigned int ID)
{
	for(unsigned int i = 0; i < m_Players.size(); i++)
		if(m_Players[i]->m_MovingObjectId == (int)ID) return true;

	return false;
}

void CGameCore::collectHiscoreData(bool saveHiscore)
{
	m_LastHiscoresThisGame.clear();
	m_LastPlaces.clear();
	m_LastResults.clear();

	switch(m_GameType)
	{
		case eLocalGame:
		{
			for(unsigned int i = 0; i < m_Players.size(); i++)
			{
				unsigned int carID = m_Players[i]->m_MovingObjectId;
				CCar *theCar = (CCar *)theWorld->getMovingObject(carID);
				CCarRuleStatus status = theCar->m_RuleStatus;

				float time = status.finishTime - status.startTime + status.penaltyTime;
				if(status.state != CCarRuleStatus::eFinished) time = -1.0;
				if(theWorld->m_StuntMode)
					time = theWorld->m_LastTime > 0.0 ? theCar->m_Stunts.points : -1.0; //also counts after a crash
				if(m_WasRewound) time = -1.0;

				SHiscoreEntry e;
				e.name = m_Players[i]->m_Name;
				e.carname = theCar->m_CarName;
				e.time = time;
				e.isNew = true;
				m_LastHiscoresThisGame.push_back(e);
				if(theWorld->m_LastTime <= 0.0) continue;
				m_LastPlaces.push_back(theCar->m_Race.place);

				const CCar::SRace &race = theCar->m_Race;
				SResult result;
				result.finished = status.state == CCarRuleStatus::eFinished;
				result.damage = status.m_Damage;
				result.stuntPoints = theCar->m_Stunts.points;
				result.human = m_Players[i]->isHuman();
				result.crashed = status.state == CCarRuleStatus::eCrashed;
				const float end = result.finished || result.crashed ? status.finishTime : theWorld->m_LastTime;
				result.averageSpeed = race.distance / std::max(0.1f, end - status.startTime);
				result.topSpeed = race.topSpeed;
				result.impactSpeed = race.impactSpeed;
				result.numJumps = race.numJumps;
				result.place = race.place;
				result.distance = race.distance;
				m_LastResults.push_back(result);
			}

			//Close the replay recorder
			if(m_Recorder != nullptr) m_Recorder->close();
		}
		break;
		case eNetworkGame:
		{
			//TODO: special cases for other ways of exiting (e.g. Esc key)

			m_LastHiscoresThisGame = ((CClientSim *)(m_Simulations[0]))->getHiscore();
		}
		break;
		case eReplayGame:
		default:
			//No hiscores to add
			break;
	}

	if(m_GameType != eReplayGame) //in a replay game: don't touch any hiscore data
	{
		//merge with existing hiscore file:
		CHiscoreFile hf(m_TrackFile, m_World->m_Handling.getFileSuffix(), theWorld->m_StuntMode);
		if(saveHiscore)
			hf.addEntries(m_LastHiscoresThisGame);
		m_LastHiscores = hf.getEntries();
	}

	//Get the replay file (possibly from the server):
	{
		CDataFile f(m_ReplayFile);
	} //~CDataFile destructor called -> closes the file again

	if(m_LastHiscores.size() > 0 && m_LastHiscores[0].isNew && m_GameType != eReplayGame && !theWorld->m_StuntMode)
	{
		//copy it to the track's replay file

		CString destfn = "unrecognised_trackname.repl";
		int dotpos = m_TrackFile.inStr('.');
		if(dotpos >= 0)
			destfn = m_TrackFile.mid(0, dotpos) + ".repl";

		//printf("Copying %s to %s\n", m_ReplayFile.c_str(), destfn.c_str());
		copyDataFile(m_ReplayFile, destfn);
	}
}

CHiscore CGameCore::getHiscore(bool onlyThisGame)
{
	if(onlyThisGame)
		return m_LastHiscoresThisGame;

	return m_LastHiscores;
}
