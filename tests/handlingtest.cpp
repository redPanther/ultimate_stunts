/*
Measures how a car drives with all handling models and on all surfaces, and checks
that the models behave as they should.

usage: handlingtest --conf=FILE [CAR]
*/
#include <algorithm>
#include <cmath>
#include <cstdio>

#include "car.h"
#include "carinput.h"
#include "headlessgame.h"
#include "usmisc.h"

static int failures = 0;

static void check(bool ok, const char *what, const char *model)
{
	if(ok) return;
	printf("FAIL (%s): %s\n", model, what);
	failures++;
}

class CTestPlayer : public CPlayer
{
public:
	float gas = 0.0, brake = 0.0, steer = 0.0;
	bool handbrake = false;
	bool update() override
	{
		CCarInput *input = (CCarInput *)theWorld->getMovingObject(m_MovingObjectId)->m_InputData;
		input->m_Forward = gas;
		input->m_Backward = brake;
		input->m_Right = steer;
		input->m_Handbrake = handbrake;
		setAutomaticGear(input->m_Forward, input->m_Backward);
		return true;
	}
	void set(float g, float b, float s, bool h)
	{
		gas = g;
		brake = b;
		steer = s;
		handbrake = h;
	}
};

static CHeadlessGame *game;
static CTestPlayer player;
static CCar *car;

//Everything becomes one large area with this surface
static void setSurface(CMaterial::eSurface surface)
{
	for(unsigned int i = 0; i < theWorld->getNumObjects(CDataObject::eMaterial); i++)
	{
		CMaterial *m = theWorld->getMaterial(i);
		m->m_Surface = surface;
		m->m_Mu = surface == CMaterial::eIce ? 0.7 : (surface == CMaterial::eRoad ? 1.0 : 0.9);
		m->m_Roll = surface == CMaterial::eIce ? 0.5 : (surface == CMaterial::eRoad ? 1.0 : (surface == CMaterial::eDirt ? 10.0 : 20.0));
	}
}

//On an empty part of the track, driving in the -z direction
static void start(float speed)
{
	player.set(0.0, 0.0, 0.0, false);
	car->placeAt(CVector(2.0 * TILESIZE, 1.0, 5.0 * TILESIZE), CMatrix());
	for(int i = 0; i < 50; i++) game->step(0.02);
	car->m_Velocity = CVector(0, 0, -speed);
	for(int i = 0; i < 4; i++) car->m_Wheel[i].m_w = speed / car->m_Wheel[i].m_Radius;
	car->m_Engine.m_Gear = 3;
	for(int i = 0; i < 5; i++) game->step(0.02);
}

static float deg(float rad) { return rad * 57.2958; }

int main(int argc, char *argv[])
{
	shared_main(argc, argv);
	CString carfile = argc > 2 ? argv[2] : "cars/ferrarispider.conf";
	theMainConfig->setValue("simulation", "difficulty", "off");
	theMainConfig->setValue("simulation", "allow_reset", "false");

	printf("%-11s %-6s %8s %8s %8s %8s %8s %8s\n", "model", "ground", "brake m", "corner g", "slip", "drift", "after", "speed");
	float brakeDistance[4][4], driftAngle[4];
	static const char *models[] = {"classic", "arcade", "sport", "simulation"};
	static const char *surfaces[] = {"road", "dirt", "ice", "grass"};
	for(int m = 0; m < 4; m++)
	{
		theMainConfig->setValue("simulation", "handling", models[m]);
		CHeadlessGame g;
		game = &g;
		g.initLocalGame("tracks/small.track");
		CObjectChoice choice;
		choice.m_Filename = carfile;
		choice.m_PlayerName = "test";
		if(!g.addPlayer(&player, choice) || !g.readyAndLoad())
		{
			printf("FAIL: could not be loaded\n");
			return 1;
		}
		g.setStartTime();
		car = (CCar *)theWorld->getMovingObject(player.m_MovingObjectId);
		for(int i = 0; i < 170; i++) g.step(0.02); //the start

		for(int s = 0; s < 4; s++)
		{
			setSurface(CMaterial::eSurface(s));

			//Braking
			start(30.0);
			player.set(0.0, 1.0, 0.0, false);
			CVector from = car->m_Position;
			for(int i = 0; i < 1500 && car->m_Velocity.abs() > 5.5; i++) g.step(0.02);
			brakeDistance[m][s] = (car->m_Position - from).abs();

			//Braking and steering at a high speed: the car turns, instead of sliding sideways
			if(s == 0 && (m == 1 || m == 2))
			{
				start(44.0);
				player.set(0.0, 1.0, 0.0, false);
				for(int i = 0; i < 15; i++) g.step(0.02);
				player.set(0.0, 1.0, -1.0, false);
				float turned = 0.0, sideways = 0.0;
				bool audible = true;
				for(int i = 0; i < 250 && car->m_Velocity.abs() > 14.0; i++)
				{
					if(car->getEnginePitch() < 0.2) audible = false;
					CVector before = car->m_Velocity.normal();
					g.step(0.02);
					turned += before.crossProduct(car->m_Velocity.normal()).y;
					sideways = std::max(sideways, fabsf(car->getSlipAngle()));
				}
				printf("%-11s braking in a corner: turns %.0f degrees, slides at most %.0f degrees sideways\n", models[m], deg(turned), deg(sideways));
				player.set(0.0, 1.0, 1.0, true); //locked wheels
				for(int i = 0; i < 50; i++)
				{
					g.step(0.02);
					if(car->getEnginePitch() < 0.2) audible = false;
				}
				check(audible, "the engine doesn't stop when the wheels do", models[m]);
				check(turned > 1.2 && sideways < 0.35, "the car can brake and steer together", models[m]);
			}

			//Getting away
			start(1.0);
			car->m_Engine.m_Gear = 1;
			player.set(1.0, 0.0, 0.0, false);
			for(int i = 0; i < 200; i++) g.step(0.02);
			check(m == 0 || car->m_Velocity.abs() > 9.0, "the car can accelerate", models[m]);
			if(s == 3) printf("%-11s grass: %.1f m/s after 4 s\n", models[m], car->m_Velocity.abs());

			//Full steering
			start(22.0);
			player.set(0.4, 0.0, 1.0, false);
			float slip = 0.0, corner = 0.0;
			for(int i = 0; i < 100; i++)
			{
				CVector before = car->m_Velocity;
				g.step(0.02);
				if(fabsf(car->getSlipAngle()) > slip) slip = fabsf(car->getSlipAngle());
				if(i >= 50) corner += (car->m_Velocity - before).crossProduct(before.normal()).abs() / (0.02 * 50 * 9.81);
			}

			//Handbrake turn, and then nothing but some gas
			start(24.0);
			player.set(0.0, 0.0, 1.0, true);
			float drift = 0.0;
			for(int i = 0; i < 40; i++)
			{
				g.step(0.02);
				if(fabsf(car->getSlipAngle()) > drift) drift = fabsf(car->getSlipAngle());
			}
			player.set(0.5, 0.0, 0.0, false);
			for(int i = 0; i < 125; i++)
			{
				g.step(0.02);
				if(fabsf(car->getSlipAngle()) > drift) drift = fabsf(car->getSlipAngle());
			}
			float after = fabsf(car->getSlipAngle());
			if(s == 0) driftAngle[m] = drift;
			printf("%-11s %-6s %8.1f %8.2f %8.1f %8.1f %8.1f %8.1f\n", models[m], surfaces[s], brakeDistance[m][s],
				corner, deg(slip), deg(drift), deg(after), car->m_Velocity.abs());

			check(std::isfinite(car->m_Position.abs2()), "valid position", models[m]);
			if(m == 1 || m == 2)
			{
				check(slip < 0.8, "full steering doesn't make the car spin", models[m]);
				check(drift < 1.2, "a handbrake turn doesn't make the car spin", models[m]);
				check(after < (s == 2 ? 0.4 : 0.15), "the car recovers from a drift", models[m]);
			}
		}
		g.stopGame(false);
		if(m == 0) continue;
		check(driftAngle[m] > 0.25, "the handbrake starts a drift", models[m]);
		check(brakeDistance[m][0] < 1.1 * brakeDistance[m][1] && brakeDistance[m][1] < 0.8 * brakeDistance[m][2],
			"dirt and ice are slippery", models[m]);
	}
	if(failures == 0) printf("ok\n");
	return failures == 0 ? 0 : 1;
}
