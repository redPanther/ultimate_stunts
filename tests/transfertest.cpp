/*
Files over the network: only the data of the game can be read and written, and a server that
sends wrong data doesn't harm the client.
*/
#include <atomic>
#include <cstdio>
#include <thread>

#include "cfile.h"
#include "clientnet.h"
#include "datafile.h"
#include "filechunk.h"
#include "netfilecontrol.h"
#include "netmessages.h"
#include "textmessage.h"
#include "usmisc.h"

static int failures = 0;

static void check(bool ok, const char *what)
{
	fprintf(stderr, "%s %s\n", ok ? "ok  " : "FAIL", what);
	if(!ok) failures++;
}

static void testNames()
{
	for(const char *name : {"tracks/default.track", "tiles/corner.conf", "cars/diablo/body.glb", "tracks/Jürgen Ő.track",
			"textures/a..b.jpg",
			"last_race.repl"})
		check(isTransferFile(name), name);
	for(const char *name : {"", "tracks", "tracks/", "/etc/passwd", "../secret", "tracks/../secret", "tracks/../../secret",
			"tracks/..", "tracks//a", "tracks/./a", "tracks/.hidden", "tracks\\..\\secret", "tracks/..\\secret", "tracks/.. /secret",
			"tracks/a:b", "C:/secret", "tracks/a\nb", "career.conf", "other.repl", "ultimatestunts.conf", "xtracks/a"})
		check(!isTransferFile(name), (CString("refuses ") + name).c_str());
}

static void testShortMessages()
{
	CBinBuffer empty, text;
	unsigned int pos = 0;
	check(empty.getCString(pos) == "" && empty.getUint32(pos) == 0, "reading from an empty message");
	text += Uint8(200); //longer than the message
	text += Uint8('a');
	pos = 0;
	check(text.getCString(pos) == "", "a text that is longer than its message");
	CFileChunk chunk;
	pos = 0;
	chunk.setData(text, pos);
	check(chunk.m_Data.size() <= text.size(), "a damaged piece of a file");
}

//A server that answers every request in the way that the name of the file says
static void serve(CStuntsNet &net, std::atomic<bool> &stop, std::atomic<int> &requests)
{
	auto send = [&](const CMessageBuffer &to, const CString &file, unsigned int id, unsigned int size, unsigned int length)
	{
		CFileChunk c;
		c.m_Filename = file;
		c.m_ChunkID = id;
		c.m_FileSize = size;
		for(unsigned int i = 0; i < length; i++) c.m_Data.push_back(Uint8('a' + id));
		CMessageBuffer b = c.getBuffer();
		b.setIP(to.getIP());
		b.setPort(to.getPort());
		net.sendData(b);
	};
	while(!stop)
	{
		net.receiveData(20);
		for(const CMessageBuffer &b : net.m_ReceiveBuffer)
		{
			if(b.getType() != CMessageBuffer::textMessage) continue;
			CTextMessage t;
			t.setBuffer(b);
			bool get = t.m_Message.mid(0, 3) == USNET_GET;
			net.sendConfirmation(b, get ? 1 : 0);
			if(!get) continue;
			requests++;
			CString file = t.m_Message.mid(3);
			if(file == "tracks/good.track")
			{
				send(b, file, 1, 1500, 476); //in the wrong order, with wrong ones between them
				send(b, file, 7, 1500, 1024);
				send(b, file, 0, 9999, 1024);
				send(b, file, 0, 1500, 3);
				send(b, file, 0, 1500, 1024);
			}
			if(file == "tracks/number.track") send(b, file, 4000000000u, 1500, 1024);
			if(file == "tracks/huge.track") send(b, file, 0, 4294967295u, 1024);
			if(file == "tracks/empty.track") send(b, file, 0, 0, 0);
		}
		net.m_ReceiveBuffer.clear();
	}
}

static void testDownloads()
{
	CStuntsNet server(0); //a free port, because other tests can run at the same time
	if(!server.isConnected() || server.getPort() == 0)
	{
		check(false, "opens the port");
		return;
	}
	std::atomic<bool> stop = false;
	std::atomic<int> requests = 0;
	std::thread thread([&] { serve(server, stop, requests); });
	{
		CClientNet client("127.0.0.1", server.getPort());
		CString file = theFileControl->getLongFilename("tracks/good.track");
		{
			CFile f(file);
			CBinBuffer data = f.readBytes(5000);
			check(data.size() == 1500 && data[0] == 'a' && data[1023] == 'a' && data[1024] == 'b', "downloads a file");
		}
		for(const char *name : {"tracks/number.track", "tracks/huge.track", "tracks/empty.track"})
			check(theFileControl->getLongFilename(name) == "", name);
		int before = requests;
		check(theFileControl->getLongFilename("../outside.txt") == "" && requests == before, "doesn't ask for files outside");
	}
	stop = true;
	thread.join();
}

int main(int argc, char *argv[])
{
	shared_main(argc, argv);
	testNames();
	testShortMessages();
	testDownloads();
	return failures == 0 ? 0 : 1;
}
