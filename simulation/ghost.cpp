/***************************************************************************
                          ghost.cpp  -  Racing against your own best time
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


#include <cstdio>

#include "translate.h"

#include "datafile.h"
#include "ghost.h"
#include "lconfig.h"
#include "world.h"

#define GHOST_HEADER "Ultimate Stunts ghost 1"
#define SAMPLE_INTERVAL 0.04 //s
#define SAMPLE_SIZE 30 //bytes in the file
#define MAX_SAMPLES 100000 //more than an hour

CGhost::CGhost(const CString &trackfile)
{
	int dotpos = trackfile.inStr(".track");
	m_Filename = trackfile.mid(0, dotpos) + ".ghost";
	m_Show = theMainConfig->getValue("simulation", "ghost") != "false";
	m_TotalTime = -1.0;
	m_Car = nullptr;
	m_Current = 0;

	m_TrackChecksum = 2166136261u; //FNV hash
	if(trackfile != "" && dataFileExists(trackfile))
	{
		CDataFile f(trackfile);
		while(true)
		{
			CBinBuffer data = f.readBytes(4096);
			for(unsigned int i = 0; i < data.size(); i++)
				m_TrackChecksum = (m_TrackChecksum ^ data[i]) * 16777619u;
			if(data.size() < 4096) break;
		}
	}
}

/*
----------------------------------------
   FILES
----------------------------------------
*/

bool CGhost::load()
{
	if(!dataFileExists(m_Filename)) return false;

	CDataFile f(m_Filename);
	if(f.readl() != GHOST_HEADER) return false;
	if(f.readl() != CString().format("%08x", 20, m_TrackChecksum)) return false;

	float totalTime = f.readl().toFloat();
	int choiceSize = f.readl().toInt(), numSamples = f.readl().toInt();
	if(totalTime <= 0.0 || choiceSize <= 0 || choiceSize > 4096 || numSamples < 2 || numSamples > MAX_SAMPLES)
		return false;

	CBinBuffer data = f.readBytes(choiceSize);
	if(data.size() != (unsigned int)choiceSize) return false;
	unsigned int pos = 0;
	if(!m_Choice.setData(data, pos) || !dataFileExists(m_Choice.m_Filename)) return false;

	data = f.readBytes(numSamples * SAMPLE_SIZE);
	if(data.size() != (unsigned int)numSamples * SAMPLE_SIZE) return false;

	pos = 0;
	m_Samples.resize(numSamples);
	for(int i = 0; i < numSamples; i++)
	{
		SSample &s = m_Samples[i];
		s.time = data.getFloat32(pos, 0.001);
		s.position = data.getVector32(pos, 0.001);
		s.orientation.setRotation(data.getVector16(pos, 0.0001));
		for(int w = 0; w < 4; w++)
		{
			s.steering[w] = data.getFloat8(pos, 0.008);
			s.height[w] = data.getFloat8(pos, 0.008);
		}
	}

	m_TotalTime = totalTime;
	return true;
}

void CGhost::save(const SRecorder &recorder, float totalTime)
{
	CBinBuffer choice, data;
	recorder.choice.getData(choice);
	for(unsigned int i = 0; i < recorder.samples.size(); i++)
	{
		const SSample &s = recorder.samples[i];
		data.addFloat32(s.time, 0.001);
		data.addVector32(s.position, 0.001);
		data.addVector16(s.orientation.getRotation(), 0.0001);
		for(int w = 0; w < 4; w++)
		{
			data.addFloat8(s.steering[w], 0.008);
			data.addFloat8(s.height[w], 0.008);
		}
	}

	CDataFile f;
	if(!f.open(m_Filename, true))
	{
		printf("Could not save ghost file %s\n", m_Filename.c_str());
		return;
	}
	f.writel(GHOST_HEADER);
	f.writel(CString().format("%08x", 20, m_TrackChecksum));
	f.writel(CString().format("%.3f", 40, totalTime));
	f.writel((unsigned int)choice.size());
	f.writel((unsigned int)recorder.samples.size());
	f.writeBytes(choice);
	f.writeBytes(data);
	f.close();
}

/*
----------------------------------------
   BEFORE THE RACE
----------------------------------------
*/

void CGhost::addHumanPlayer(unsigned int movObjID, const CObjectChoice &choice)
{
	SRecorder r;
	r.movObjID = movObjID;
	r.choice = choice;
	r.ready = false;
	r.nearest = 0;
	m_Recorders.push_back(r);
}

void CGhost::loadObject()
{
	//Races in the rain are slower, and every handling model has its own times
	CString suffix = theWorld->m_Handling.getFileSuffix();
	if(theWorld->m_Conditions.rain > 0.0) suffix += "-rain";
	m_Filename = m_Filename.mid(0, m_Filename.length() - 6) + suffix + ".ghost";

	if(m_Recorders.empty() || !load() || !m_Show) return;

	CParamList plist = m_Choice.m_Parameters;
	SParameter p;
	p.name = "ID";
	p.value = theWorld->getNumObjects(CDataObject::eMovingObject);
	plist.push_back(p);
	int id = theWorld->loadObject(m_Choice.m_Filename, plist, CDataObject::eMovingObject);
	if(id < 0) return;

	m_Car = (CCar *)theWorld->getMovingObject(id);
	m_Car->m_Ghost = true;
	updateCar(0.0);
}

/*
----------------------------------------
   DURING THE RACE
----------------------------------------
*/

bool CGhost::update()
{
	if(theWorld->m_Paused || theWorld->m_LastTime <= 0.0) return true;

	for(unsigned int i = 0; i < m_Recorders.size(); i++)
		if(!m_Recorders[i].ready) record(m_Recorders[i]);

	if(m_Car != nullptr && !m_Recorders.empty())
	{
		//All cars start at the same time
		const CCar *car = (const CCar *)theWorld->getMovingObject(m_Recorders[0].movObjID);
		updateCar(theWorld->m_LastTime - car->m_RuleStatus.startTime);
	}
	return true;
}

void CGhost::record(SRecorder &r)
{
	CCar *car = (CCar *)theWorld->getMovingObject(r.movObjID);
	const CCarRuleStatus &status = car->m_RuleStatus;
	if(status.state == CCarRuleStatus::eNotStarted) return;

	float time = theWorld->m_LastTime - status.startTime;
	bool racing = status.state == CCarRuleStatus::eRacing;

	if(r.samples.size() < MAX_SAMPLES && (!racing || r.samples.empty() || time >= r.samples.back().time + SAMPLE_INTERVAL))
	{
		SSample s;
		s.time = time;
		s.position = car->m_Position;
		s.orientation = car->m_OrientationMatrix;
		for(int w = 0; w < 4; w++)
		{
			s.steering[w] = car->m_Wheel[w].m_DesiredSt;
			s.height[w] = car->m_Wheel[w].m_Height;
		}
		r.samples.push_back(s);
	}

	if(racing)
	{
		if(m_Car != nullptr) updateDelta(r, time);
		return;
	}

	r.ready = true;
	if(!m_Counts || status.state != CCarRuleStatus::eFinished || r.samples.size() < 2) return;

	float totalTime = status.finishTime - status.startTime + status.penaltyTime;
	if(m_TotalTime > 0.0 && totalTime >= m_TotalTime) return;

	bool improved = m_TotalTime > 0.0;
	m_TotalTime = totalTime; //for the other players in this race
	save(r, totalTime);

	if(improved)
	{
		CChatMessage m;
		m.m_Message = _("New personal best!");
		m.m_ToMovingObject = car->getMovObjID();
		theWorld->m_ChatSystem.sendMessage(m);
	}
}

static CVector mix(const CVector &a, const CVector &b, float f)
{
	return (1.0 - f) * a + f * b;
}

CMatrix mixOrientation(const CMatrix &a, const CMatrix &b, float f)
{
	CVector x = mix(a * CVector(1, 0, 0), b * CVector(1, 0, 0), f).normal();
	CVector y = mix(a * CVector(0, 1, 0), b * CVector(0, 1, 0), f);
	y = (y - y.component(x)).normal();
	CVector z = x.crossProduct(y);
	if(z.dotProduct(a * CVector(0, 0, 1)) < 0.0) z = -z;

	CMatrix m;
	const CVector axes[3] = {x, y, z};
	for(int i = 0; i < 3; i++) //element i,j is component j of the image of axis i
	{
		m.setElement(i, 0, axes[i].x);
		m.setElement(i, 1, axes[i].y);
		m.setElement(i, 2, axes[i].z);
	}
	return m;
}

void CGhost::updateCar(float time)
{
	while(m_Current + 2 < m_Samples.size() && m_Samples[m_Current + 1].time <= time) m_Current++;

	const SSample &a = m_Samples[m_Current], &b = m_Samples[m_Current + 1];
	float f = b.time > a.time ? (time - a.time) / (b.time - a.time) : 1.0;
	if(f < 0.0) f = 0.0;
	if(f > 1.0) f = 1.0;
	if((b.position - a.position).abs() > 10.0) f = 0.0; //it was put back on the road

	m_Car->m_OrientationMatrix = mixOrientation(a.orientation, b.orientation, f);

	CVector oldPosition = m_Car->m_Position;
	m_Car->m_Position = mix(a.position, b.position, f);
	float distance = (m_Car->m_Position - oldPosition).abs();
	for(int w = 0; w < 4; w++)
	{
		m_Car->m_Wheel[w].m_DesiredSt = (1.0 - f) * a.steering[w] + f * b.steering[w];
		m_Car->m_Wheel[w].m_Height = (1.0 - f) * a.height[w] + f * b.height[w];
		if(distance < 10.0)
			m_Car->m_Wheel[w].m_a = fmodf(m_Car->m_Wheel[w].m_a - distance / m_Car->m_Wheel[w].m_Radius, 2.0 * M_PI);
	}
	m_Car->resetBodyPositions();
}

//How much later than the ghost is this car at the same place?
void CGhost::updateDelta(SRecorder &r, float time)
{
	CCar *car = (CCar *)theWorld->getMovingObject(r.movObjID);

	//Only search nearby, because the track can cross itself
	unsigned int from = r.nearest > 25 ? r.nearest - 25 : 0, to = r.nearest + 250;
	if(to > m_Samples.size()) to = m_Samples.size();
	float best = 30.0 * 30.0;
	bool found = false;
	for(unsigned int i = from; i < to; i++)
	{
		float distance = (m_Samples[i].position - car->m_Position).abs2();
		if(distance < best)
		{
			best = distance;
			r.nearest = i;
			found = true;
		}
	}
	if(!found) return; //keep the last value

	car->m_GhostDelta = time - m_Samples[r.nearest].time;
	car->m_HasGhostDelta = time > 1.0;
}

void CGhost::goBack(float time)
{
	m_Counts = false;
	m_Current = 0; //updateCar searches forward
	for(SRecorder &r : m_Recorders)
	{
		const CCar *car = (const CCar *)theWorld->getMovingObject(r.movObjID);
		const float raceTime = time - car->m_RuleStatus.startTime;
		while(!r.samples.empty() && r.samples.back().time > raceTime) r.samples.pop_back();
		r.ready = false;

		float best = 1e9;
		for(unsigned int i = 0, last = r.nearest; i <= last && i < m_Samples.size(); i++)
		{
			const float distance = (m_Samples[i].position - car->m_Position).abs2();
			if(distance > best) continue;
			best = distance;
			r.nearest = i;
		}
	}
}
