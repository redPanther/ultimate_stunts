/***************************************************************************
                          smoke.h  -  A smoke particle system
                             -------------------
    begin                : ma jan 14 2008
    copyright            : (C) 2008 by CJP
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
#ifndef SMOKE_H
#define SMOKE_H

#include "particlesystem.h"

/**
	@author CJP <cornware-cjp@users.sourceforge.net>
*/
class CSmoke : public CParticleSystem
{
public:
	CSmoke(unsigned int numParticles);
	~CSmoke() override;

	void draw(const CMatrix &cammat) const override;

	CVector m_SourcePosition;
	float m_Density; //0.0 = invisible, 1.0 = thick smoke

	struct SSmokePart : public SParticle
	{
		float age = 0.0;
		float opacity = 0.0;
		float density = 0.0;
	};

protected:
	SParticle *createParticle() override;
	void drawParticle(const SParticle *p) const override;
	void initNewParticle(SParticle *p) override;
	void updateParticle(SParticle *p, float dt) override;

	static CVector m_VertexU, m_VertexV;

	float getRandom();
	unsigned int m_RandomNumbersIndex;
	float m_RandomNumbers[256];
};

#endif
