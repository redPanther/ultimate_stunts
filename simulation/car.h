/***************************************************************************
                          car.h  -  A car, being a moving object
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

#ifndef CAR_H
#define CAR_H

#include "movingobject.h"

#include "carengine.h"
#include "carinput.h"
#include "carwheel.h"
#include "carrulestatus.h"

/**
  *@author CJP
  */

struct SCarDashboardInfo
{
	CString cockpit; //of the original Stunts: name.vsh, nameparts.vsh and name.res

	CString wide_cockpit; //pictures for a CWideCockpit, without extension
	CVector paint; //the color of the car

	CString background_tex;
	float background_hth = 0.0;

	CString crash_background_tex;
	CString crash_tex;

	CString steer_tex;
	CVector steer_pos;
	float steer_rad = 0.0;
	float steer_ang = 0.0;

	//The gear, relative to the middle of its meter; 1.0 = the edge of the meter
	CVector gear_pos;

	CString analog_vel_tex;
	CVector analog_vel_pos;
	float analog_vel_rad = 0.0;
	float analog_vel_an0 = 0.0;
	float analog_vel_an1 = 0.0;
	float analog_vel_max = 0.0;

	CString analog_rpm_tex;
	CVector analog_rpm_pos;
	float analog_rpm_rad = 0.0;
	float analog_rpm_an0 = 0.0;
	float analog_rpm_an1 = 0.0;
	float analog_rpm_max = 0.0;

	CVector digital_vel_pos;
	float digital_vel_hth = 0.0;
	float digital_vel_wth = 0.0;

	CVector digital_rpm_pos;
	float digital_rpm_hth = 0.0;
	float digital_rpm_wth = 0.0;

	CVector songtitle_pos;
	float songtitle_hth = 0.0;
	float songtitle_wth = 0.0;
};

class CCar : public CMovingObject
{
public:
	CCar(CDataManager *manager);
	~CCar() override;

	bool load(const CString &filename, const CParamList &list) override;
	void unload() override;

	void resetBodyPositions() override;

	CBinBuffer &getData(CBinBuffer &b) const override; //override for car-specific data
	bool setData(const CBinBuffer &b, unsigned int &pos) override; //override for car-specific data
	CMessageBuffer::eMessageType getType() const override { return CMessageBuffer::car; }

	void update(CPhysics *simulator, float dt) override;
	void correctCollisions() override;

	//Whether the car stands or drives normally on a road
	bool isOnRoad() const;

	//Puts the car somewhere, standing still
	//The steering input that gives a certain angle of the front wheels, for computer players
	float getSteerInput(float angle) const;

	void placeAt(const CVector &position, const CMatrix &orientation);

	CString m_CarName; //is loaded from car file
	CString m_DriverName;
	bool m_HumanDriver = false;
	float m_EngineSoundBaseRPS = 0.0; //base engine rad/s of the engine sound
	bool m_ElectricEngine = false; //silent when it stands still

	//sub objects:
	CCarEngine m_Engine;
	CCarWheel m_Wheel[4];

	SCarDashboardInfo m_Dashboard;
	//Pitch of the engine sound, 1.0 = like the recording. An engine doesn't stop when the wheels do
	float getEnginePitch() const;
	float getEngineSoundBase() const { return m_EngineSoundBaseRPS; }
	bool isElectric() const { return m_ElectricEngine; }
	float getEngineVolume() const; //0.0 - 1.0
	float getGeneratorVolume() const; //0.0 - 1.0; an electric car that brakes with its motor

	CVector m_LampPos; //right headlight, in the coordinates of the body; the left one is mirrored
	struct
	{
		CString parts; //names in the model, separated by semicolons
		CVector pos; //of the right one, if there are no such parts; z = 0: there are none
		float radius = 0.05;
	} m_RearLamps;
	float m_BrakeLight = 0.0; //0.0 = off, 1.0 = on
	//Set by the rules:
	bool m_Flooded = false; //the engine is under water
	float m_WaterFill = 0.0, m_WaterDepth = 0.0; //0.0 - 1.0 = the car is full, and how deep it is (m)
	bool m_PowerGear = false; //see updatePowerGear


	//State variables:
	float m_DesiredSteering = 0.0;
	enum
	{
		eRiding,
		eFlying
	} m_SimState;
	CCarRuleStatus m_RuleStatus;
	float m_StartDamage = 0.0; //from the previous race
	CVector m_Push; //m/s2, see CAIPlayerCar::updatePush; zero for everybody else
	SHandling m_Handling; //computer players always have the driving aids
	float getSlipAngle() const { return m_SlipAngle; }

	//Information for the driver, see racestatus.h
	struct SRace
	{
		unsigned int place = 1, numCars = 1;
		float progress = 0.0; //0.0 = start, 1.0 = finish
		bool wrongWay = false;
		unsigned int split = 0; //number of the last split time; 0 = none
		float splitTime = 0.0, splitDelta = 0.0; //difference with the ghost
		bool hasSplitDelta = false;

		//For the page after the race; m/s and m
		float topSpeed = 0.0, distance = 0.0, lastSpeed = 0.0, impactSpeed = 0.0; //impact: of the accident that wrecked the car
		float airTime = 0.0;
		unsigned int numJumps = 0;
	} m_Race;

	//Filled in by CStunts
	struct SStunts
	{
		enum eType
		{
			eNone,
			eJump,
			eAirRoll,
			eFlip,
			eSpin,
			eLoop,
			eCorkscrew,
			eWallRide,
			eDrift
		};

		int points = 0;
		unsigned int number = 0; //of all stunts until now
		int combo = 0;

		//The last one
		eType lastType = eNone;
		float lastValue = 0.0; //seconds or number of turns
		int lastPoints = 0;
		float lastBegin = 0.0, lastTime = -1000.0;

		//What is going on now
		float airTime = 0.0, driftPoints = 0.0;
	} m_Stunts;
	float m_LandingAngle = 0.0; //rad between the car and the ground at the last landing

	//Time difference with the ghost at the same place; negative = faster
	float m_GhostDelta = 0.0;
	bool m_HasGhostDelta = false;

	/*
	Everything that changes during a race, for going back in time. A new variable that has an influence on
	the race also belongs here; the test "rewind" notices if something is missing.
	*/
	struct SState
	{
		CVector position, velocity, angularVelocity, force, torque;
		CMatrix orientation;
		std::vector<CBody> bodies;
		CCollisionFace ground;
		CCarInput input;
		CCarEngine engine;
		CCarWheel wheels[4];
		CCarRuleStatus ruleStatus;
		SRace race;
		SStunts stunts;
		int simState = 0;
		float desiredSteering = 0.0, slipAngle = 0.0, landingAngle = 0.0, flightTime = 0.0, brakeLight = 0.0, ghostDelta = 0.0;
		bool powerGear = false, hasLanded = false, airTrick = false, hasGhostDelta = false;
	};
	SState getState() const;
	void setState(const SState &s);

	//After setData(): finds out the part of the state that a replay doesn't contain
	void completeState(float dt);

	const CVector &getBodySize() const { return m_BodySize; }
	float getMaxSteeringAngle() const { return m_FrontSteerMax; }
	float getSteeringRate() const { return m_FrontSteerMax * (m_Handling.classic ? m_SteerSpeedOut : m_Handling.steerSpeed); } //rad/s
	float getMaxBrakeDeceleration() const; //the grip of the wheels is not included

protected:
	//car specific physics
	void simulateGeneral(CPhysics *simulator, float dt);
	void simulateAir(CPhysics *simulator, float dt);
	void simulateGround(CPhysics *simulator, float dt);

	void updateWheelOrientation();
	void updateWheelTorques(float dt); //engine + brakes
	void calculateNormalForces(); //vertical force through wheels
	void applyWheelForces(float dt); //tyre surface

	void addDownforce(); //aerodynamic downforce
	void doSteering(float dt);

	/*
	A famous bug of the original game, as an option: a car that is fast enough in its highest
	gear, and then drives over a slope or lands after a jump, forgets the air resistance and
	the grass, and gets much faster than it should. It ends when the driver lifts the foot.
	*/
	void updatePowerGear();
	void calculateTopSpeed();
	float m_TopSpeed = 0.0; //m/s, on a flat road
	float m_FlightTime = 0.0; //s
	bool m_HasLanded = false; //after a jump, since the last update
	float getSteerAngle(float input) const; //of the front wheels
	void setWheelAngles(float desiredfront, float desiredrear);
	void updateSlipAngle();
	void limitDrift(float dt);
	float m_SlipAngle; //rad between the nose and the driving direction; positive = drifting to the right

	void determineGroundPlane(CPhysics *simulator) override;
	void placeOnGround();
	void landOnGround();
	void fixFlyingOrientation();
	bool controlFlight(float dt);
	bool m_AirTrick; //the driver has turned the car during this flight

	void placeBodies() override;

	//car specific settings:
	float m_SteerSpeedOut = 0.0, m_SteerSpeedIn = 0.0;
	float m_SteerSpeed_v_factor = 0.0;

	//body
	CVector m_BodySize;
	float m_cwA = 0.0, m_RotationDamping = 0.0;
	float m_PositionAboveGround = 0.0;
	CVector m_CenterOfMass; //relative to body model

	//wheels
	float m_FrontSteerMax = 0.0, m_RearSteerMax = 0.0;
	float m_FrontDownforce = 0.0, m_RearDownforce = 0.0;
};

#endif
