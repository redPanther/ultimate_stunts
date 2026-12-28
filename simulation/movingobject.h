/***************************************************************************
                          movingobject.h  -  Moving object class
                             -------------------
    begin                : Wed Dec 4 2002
    copyright            : (C) 2002 by CJP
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

#ifndef MOVINGOBJECT_H
#define MOVINGOBJECT_H


/**
  *@author CJP
  */

#include <vector>
namespace std
{
}
using namespace std;

#include "message.h"
#include "movobjinput.h"
#include "dataobject.h"
#include "chatmessage.h"

#include "collisiondata.h"
#include "collisionface.h"

#include "vector.h"
#include "matrix.h"
#include "body.h"

class CPhysics;

class CMovingObject : public CDataObject, CMessage
{
public:
	CMovingObject(CDataManager *manager);
	~CMovingObject() override;

	bool load(const CString &filename, const CParamList &list) override;
	void unload() override;

	//physics simulation
	virtual void update(CPhysics *simulator, float dt);
	//collision response
	virtual void correctCollisions();

	//For network transfer & other stuff
	CBinBuffer &getData(CBinBuffer &b) const override; //puts body positions etc. into buffer
	bool setData(const CBinBuffer &b, unsigned int &pos) override; //rebuild class data from binbuffer
	CMessageBuffer::eMessageType getType() const override { return CMessageBuffer::movingObject; }

	//CMessage wrappers:
	CMessageBuffer getBuffer() { return CMessage::getBuffer(); }
	bool setBuffer(const CMessageBuffer &b) { return CMessage::setBuffer(b); }

	unsigned int getMovObjID() const
	{ return m_MovObjID; }

	//should be called after setting object position, orientation
	virtual void resetBodyPositions() = 0;

	const CVector &getCameraPos() const
	{ return m_CameraPos; }

	//static data:
	vector<unsigned int> m_Sounds; //The object sounds
	vector<unsigned int> m_Textures; //The object textures

	//dynamic data:
	vector<CBody> m_Bodies; //The object bodies
	CMovObjInput *m_InputData;

	//Messages to player:
	vector<CChatMessage> m_IncomingMessages;

	//This one is used in correctCollisions(). Only the collisions of one simulation step.
	vector<CCollisionData> m_SimCollisions;
	//This is used in e.g. the sound subsystem
	vector<CCollisionData> m_AllCollisions;


	//State variables:
	CVector m_Velocity, m_AngularVelocity;
	CVector m_Position;
	CMatrix m_OrientationMatrix;

	//static data:
	float getInvMass() const
	{ return m_InvMass; }

	bool m_Ghost; //only visible: doesn't take part in the race (see ghost.h)

	//Timing of network communication
	float m_LastUpdateTime = 0.0, m_LastNetworkUpdateTime = 0.0;
	bool m_ExactData = false; //setData() doesn't smooth the movement
	bool m_AnyTime = false; //the data comes from a replay, which can also be read again or in advance

protected:
	CVector m_CameraPos; //the relative position of the inside camera

	Uint8 m_MovObjID = 0;

	//Force accumulation:
	void addForce(CVector F);
	void addTorque(CVector M);
	void addForceAt(CVector F, CVector pos);

	//placing the bodies:
	virtual void placeBodies() = 0;

	//static data:
	float m_InvMass;
	CMatrix m_InvInertia;

	CVector m_Ftot, m_Mtot;

	//Collision data for misc. simulation purposes:
	virtual void determineGroundPlane(CPhysics *simulator);
	CCollisionFace m_Ground; //the ground plane ( |normal| < 0.5 is no plane)
};

#endif
