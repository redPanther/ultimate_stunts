/*
Damaged files and messages: they may be refused, but must not crash the game. The build with
sanitizers finds everything that is read outside the data.
usage: damagedtest --conf=FILE [NUMBER]
*/
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <random>
#include <string>
#include <vector>

#include "carinput.h"
#include "chatmessage.h"
#include "confirmation.h"
#include "datafile.h"
#include "filechunk.h"
#include "glbfile.h"
#include "headlessgame.h"
#include "hiscore.h"
#include "netfilecontrol.h"
#include "objectchoice.h"
#include "replayer.h"
#include "usmisc.h"

static std::mt19937 generator(1990); //always the same

static unsigned int number(unsigned int max) { return generator() % max; }

static CBinBuffer damage(CBinBuffer data)
{
	for(unsigned int i = 1 + number(8); i > 0 && !data.empty(); i--)
	{
		//Often at the beginning, where the headers are
		size_t pos = number(number(2) == 0 ? std::min<size_t>(200, data.size()) : data.size());
		const Uint8 interesting[] = {0, 1, 0x7F, 0x80, 0xFF, '-', '9', '\n'};
		switch(number(4))
		{
			case 0: data[pos] = number(256); break;
			case 1: data[pos] = interesting[number(8)]; break;
			case 2: data.resize(pos); break;
			case 3:
				for(size_t j = pos; j < pos + 4 && j < data.size(); j++) data[j] = 0xFF;
				break;
		}
	}
	return data;
}

static CBinBuffer readFile(const CString &name)
{
	CDataFile f(name);
	return f.readBytes(100000000);
}

static void writeFile(const CString &name, const CBinBuffer &data)
{
	CDataFile f(name, true);
	f.writeBytes(data);
}

static void testMessages(unsigned int rounds)
{
	CHeadlessGame game; //has the world
	CObjectChoice choice;
	choice.m_Filename = "cars/diablo.conf";
	choice.m_PlayerName = "Nina";
	SParameter p;
	p.name = "color";
	p.value = "1,0,0";
	choice.m_Parameters.push_back(p);
	CChatMessage chat;
	chat.m_Message = "Hello";
	CConfirmation confirmation;
	confirmation.m_MessageType = CMessageBuffer::car;
	confirmation.m_Counter = confirmation.m_ReturnValue = 1;
	CCarInput input;
	CHiscore hiscore;
	SHiscoreEntry entry;
	entry.name = "Nina";
	entry.carname = "Diablo";
	entry.time = 10.0;
	entry.isNew = true;
	hiscore.push_back(entry);
	CFileChunk chunk;
	chunk.m_Filename = "tracks/a.track";
	chunk.m_ChunkID = 0;
	chunk.m_FileSize = 3;
	chunk.m_Data.resize(3);

	std::vector<CMessage *> messages = {&choice, &chat, &confirmation, &input, &hiscore, &chunk};
	for(CMessage *m : messages)
	{
		const CMessageBuffer good = m->getBuffer();
		if(!m->setBuffer(good))
		{
			fprintf(stderr, "FAIL refuses a good message of type %d\n", int(m->getType()));
			exit(1);
		}
		for(unsigned int i = 0; i < 20 * rounds; i++)
		{
			CMessageBuffer b;
			b.setBuffer(damage(good));
			m->setBuffer(b);
		}
	}
	fprintf(stderr, "ok   messages\n");
}

static void testModels(unsigned int rounds)
{
	for(const char *name : {"cars/countach/wheel.glb", "tiles/flag.glb", "tiles/water1.glb", "tiles/mill.glb"})
	{
		const CBinBuffer good = readFile(name);
		for(unsigned int i = 0; i < rounds; i++)
		{
			writeFile("tiles/damaged.glb", damage(good));
			CGLBFile f;
			f.load("tiles/damaged.glb");
		}
	}
	fprintf(stderr, "ok   models\n");
}

static void testTracks(unsigned int rounds)
{
	for(const char *name : {"tracks/small.track", "tiles/corner.conf", "cars/ferrarispider.conf"})
	{
		const CBinBuffer good = readFile(name);
		for(unsigned int i = 0; i < rounds / 4; i++)
		{
			writeFile(name, damage(good)); //in the folder of the test, which comes first
			CHeadlessGame game;
			game.initLocalGame("tracks/small.track");
			CPlayer player;
			CObjectChoice choice;
			choice.m_Filename = "cars/ferrarispider.conf";
			if(!game.addPlayer(&player, choice) || !game.readyAndLoad() || theWorld->getNumObjects(CDataObject::eMovingObject) == 0) continue;
			game.setStartTime();
			for(int step = 0; step < 20; step++) game.step(0.02);
		}
		deleteDataFile(name);
		fprintf(stderr, "ok   %s\n", name);
	}
}

//Numbers that the random damage doesn't find
static void testTrackNumbers()
{
	const CString name = "tracks/small.track";
	const CBinBuffer good = readFile(name);
	const std::string text(good.begin(), good.end());
	const std::pair<const char *, const char *> changes[] = {
		{"\n2,1,0:", "\n3e9,1,0:"}, {"\n2,1,0:", "\n2,3e9,0:"}, {"\n2,1,0:", "\n2,1,3e9:"}, {"\n2,1,0:", "\ninf,1,0:"},
		{"\n2,1,0:", "\nnan,1,0:"}, {"\n2,1,0:", "\n-3e9,1,0:"}, {"\n2,1,0:", "\n5,1,0:"}, {"\t1/0/0", "\t1/0/-2147483648"}};
	for(const auto &change : changes)
	{
		std::string bad = text;
		const size_t pos = bad.rfind(change.first);
		if(pos == std::string::npos)
		{
			fprintf(stderr, "FAIL the track has changed, so this test needs other numbers\n");
			exit(1);
		}
		bad.replace(pos, strlen(change.first), change.second);
		CBinBuffer data;
		data.insert(data.end(), bad.begin(), bad.end());
		writeFile(name, data);
		CHeadlessGame game;
		game.initLocalGame(name);
		CPlayer player;
		CObjectChoice choice;
		choice.m_Filename = "cars/ferrarispider.conf";
		if(game.addPlayer(&player, choice) && game.readyAndLoad())
		{
			fprintf(stderr, "FAIL accepts a track with %s\n", change.second);
			exit(1);
		}
	}
	deleteDataFile(name);
	fprintf(stderr, "ok   numbers in tracks\n");
}

//A folder that can't be written, and a server that doesn't exist, are no reasons to end the game
static void testMissing()
{
	{
		CFile f;
		f.writel("nothing");
	}
	CHeadlessGame game;
	if(game.initClientGame("missing.invalid", 1500, true))
	{
		fprintf(stderr, "FAIL is connected with a server that doesn't exist\n");
		exit(1);
	}
	fprintf(stderr, "ok   missing files and servers\n");
}

static void testReplays(unsigned int rounds)
{
	//A short one
	{
		CHeadlessGame game;
		game.initLocalGame("tracks/small.track");
		CPlayer player;
		CObjectChoice choice;
		choice.m_Filename = "cars/ferrarispider.conf";
		if(!game.addPlayer(&player, choice) || !game.readyAndLoad()) exit(1);
		game.setStartTime();
		for(int step = 0; step < 50; step++) game.step(0.02);
		game.stopGame(false);
	}
	const CBinBuffer good = readFile(LAST_REPLAY_FILE);
	if(good.size() < 100)
	{
		fprintf(stderr, "FAIL there is no replay\n");
		exit(1);
	}
	CHeadlessGame game; //has the world
	const CPlayerControl players;
	for(unsigned int i = 0; i < 20 * rounds; i++)
	{
		writeFile("damaged.repl", i == 0 ? good : damage(good));
		CReplayer replay(&players);
		const bool ok = replay.open("damaged.repl");
		if(i == 0 && !ok)
		{
			fprintf(stderr, "FAIL refuses a good replay\n");
			exit(1);
		}
	}

	//Some of them completely
	for(unsigned int i = 0; i < rounds / 4; i++)
	{
		writeFile("damaged.repl", damage(good));
		CHeadlessGame viewer;
		viewer.initReplayGame("damaged.repl");
		if(!viewer.readyAndLoad() || theWorld->getNumObjects(CDataObject::eMovingObject) == 0) continue;
		viewer.setStartTime();
		for(int step = 0; step < 60; step++) viewer.step(0.02);
	}
	fprintf(stderr, "ok   replays\n");
}

int main(int argc, char *argv[])
{
	shared_main(argc, argv);
	unsigned int rounds = argc > 2 ? atoi(argv[2]) : 60;
	testMessages(rounds);
	testModels(rounds);
	testReplays(rounds);
	testTracks(rounds);
	testTrackNumbers();
	testMissing();
	return 0;
}
