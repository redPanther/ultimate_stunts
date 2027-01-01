//Does the data sheet of the cars fit to what they really do on the road?
#include <cmath>
#include <cstdio>

#include "car.h"
#include "carinput.h"
#include "carperformance.h"
#include "datafile.h"
#include "headlessgame.h"
#include "lconfig.h"
#include "usmisc.h"

class CFullGas : public CPlayer
{
public:
	bool update() override
	{
		CCarInput *input = (CCarInput *)theWorld->getMovingObject(m_MovingObjectId)->m_InputData;
		input->m_Forward = 1.0;
		input->m_Backward = input->m_Right = 0.0;
		setAutomaticGear(input->m_Forward, input->m_Backward);
		return true;
	}
};

int main(int argc, char *argv[])
{
	shared_main(argc, argv);
	theMainConfig->setValue("simulation", "difficulty", "off");
	theMainConfig->setValue("simulation", "allow_reset", "false");
	theMainConfig->setValue("simulation", "corner_help", "off");

	int failures = 0;
	for(const CString &file : getDataDirContents("cars", ".conf"))
	{
		//Whatever car you drive, you want to know how fast it is
		const CLConfig conf(CDataFile("cars/" + file).useExtern());
		if(!dataFileExists(conf.getValue("dashboard", "analog_vel_tex")) || conf.getValue("dashboard", "analog_vel_max").toFloat() <= 0.0 ||
			conf.getValue("dashboard", "analog_vel_rad").toFloat() <= 0.0 || conf.getValue("dashboard", "analog_vel_pos").toVector().abs() < 0.1)
		{
			printf("FAIL %s has no speedometer\n", file.c_str());
			failures++;
		}

		if(file == "super.conf" || file == "lego.conf") continue; //jokes that do not drive like cars
		CHeadlessGame game;
		game.initLocalGame("tracks/small.track");
		CFullGas player;
		CObjectChoice choice;
		choice.m_Filename = "cars/" + file;
		choice.m_PlayerName = "test";
		if(!game.addPlayer(&player, choice) || !game.readyAndLoad()) return 1;
		game.setStartTime();
		CCar *car = (CCar *)theWorld->getMovingObject(player.m_MovingObjectId);

		//An endless flat road
		for(unsigned int i = 0; i < theWorld->getNumObjects(CDataObject::eMaterial); i++)
		{
			CMaterial *m = theWorld->getMaterial(i);
			m->m_Surface = CMaterial::eRoad;
			m->m_Mu = m->m_Roll = 1.0;
			m->m_Drag = 0.0;
		}
		for(int i = 0; i < 170; i++) game.step(0.02);
		const CVector place(2.0 * TILESIZE, 1.0, 5.0 * TILESIZE);
		car->placeAt(place, CMatrix());
		for(int i = 0; i < 2; i++) game.step(0.02);
		float time = 0.0, time100 = -1.0, speed = 0.0;
		for(; time < 40.0; time += 0.02)
		{
			game.step(0.02);
			speed = car->m_Velocity.abs();
			if(time100 < 0.0 && speed > 100.0 / 3.6) time100 = time;
			if((car->m_Position - place).abs() > 1.5 * TILESIZE)
			{
				CVector p = car->m_Position; //back to the beginning, with the same speed
				car->m_Position = CVector(place.x, p.y, place.z);
				car->resetBodyPositions();
			}
		}

		CCarPerformance p = CCarPerformance::calculate("cars/" + file);
		float expected = p.speed.size() > 400 ? p.speed[400] : p.speed.back();
		bool ok = fabsf(speed - expected) < 0.08 * speed + 1.0 && (time100 < 0.0 || fabsf(time100 - p.time100) < 0.15 * time100 + 0.4);
		printf("%-4s %-22s 0-100: %5.1f s, sheet %5.1f s   after 40 s: %4.0f km/h, sheet %4.0f km/h\n", ok ? "ok" : "FAIL", file.c_str(),
			time100, p.time100, 3.6 * speed, 3.6 * expected);
		if(!ok) failures++;
	}
	return failures > 0;
}
