/*
A player of a network game, without a window. Used by networktest.py.
usage: networkclient --conf=FILE PORT SECONDS
*/
#include <cstdio>
#include <cstdlib>
#include <cstring>

#include "aiplayercar.h"
#include "gamecore.h"
#include "usmisc.h"

int main(int argc, char *argv[])
{
	shared_main(argc, argv);
	int numbers[] = {0, 0}, n = 0;
	for(int i = 1; i < argc; i++)
		if(argv[i][0] != '-' && n < 2) numbers[n++] = atoi(argv[i]);

	CGameCore game;
	if(!game.initClientGame("127.0.0.1", numbers[0], false))
	{
		fprintf(stderr, "RESULT: no connection\n");
		return 1;
	}
	CAIPlayerCar player;
	CObjectChoice choice;
	choice.m_Filename = "cars/ferrarispider.conf";
	choice.m_PlayerName = "Jürgen Ő";
	if(!game.addPlayer(&player, choice))
	{
		fprintf(stderr, "RESULT: refused\n");
		return 1;
	}
	if(!game.readyAndLoad())
	{
		fprintf(stderr, "RESULT: can't load the game\n");
		return 1;
	}
	game.setStartTime();
	const CVector start = theWorld->getMovingObject(player.m_MovingObjectId)->m_Position;
	float distance = 0.0;
	while(theWorld->m_LastTime < numbers[1] && game.update())
		distance = std::max(distance, (theWorld->getMovingObject(player.m_MovingObjectId)->m_Position - start).abs());
	fprintf(stderr, "RESULT: %s, driven %.1f m until %.1f s\n", theWorld->getTrack()->getFilename().c_str(), distance,
		theWorld->m_LastTime);
	return distance > 30.0 ? 0 : 1;
}
