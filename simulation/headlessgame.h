#ifndef HEADLESSGAME_H
#define HEADLESSGAME_H

#include "gamecore.h"

//A game without a window, sound or real time
class CHeadlessGame : public CGameCore
{
public:
	//After initLocalGame; like SConditions::getText
	void setConditions(const CString &text)
	{
		m_NextConditions = SConditions();
		m_NextConditions.setText(text);
	}

	//Like CGameCore::update, but with a fixed time step instead of a clock
	bool step(float dt)
	{
		theWorld->m_Lastdt = dt;
		theWorld->m_LastTime += dt;

		for(unsigned int i = 0; i < m_Players.size(); i++)
			m_Players[i]->update();

		bool ret = true;
		for(unsigned int i = 0; i < m_Simulations.size(); i++)
			ret = ret && m_Simulations[i]->update();

		m_RaceStatus.update();
		m_Stunts.update();
		if(!theWorld->m_Paused && canRewind()) saveSnapshot();

		theWorld->m_ChatSystem.loopBack();
		theWorld->m_ChatSystem.deliverMessages();
		return ret;
	}
};

#endif
