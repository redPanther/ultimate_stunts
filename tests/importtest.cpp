/***************************************************************************
                          importtest.cpp  -  Importing tracks of the original Stunts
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

/*
Without files: makes a track and a zip archive, and imports them.
With files: imports them, and lets a computer player drive there.
*/

#include <cstdio>
#include <zlib.h>

#include "cfile.h"
#include "datafile.h"
#include "trackgenerator.h"
#include "trackimport.h"
#include "usmisc.h"
#include "zipfile.h"

static bool failed = false;

static void check(bool ok, const char *what)
{
	fprintf(stderr, "%s: %s\n", ok ? "ok" : "FAIL", what);
	if(!ok) failed = true;
}

static int importFiles(int argc, char *argv[])
{
	for(int i = 2; i < argc; i++)
		for(const SStuntsTrack &t : readStuntsTracks(argv[i]))
		{
			CString file = CString("tracks/") + t.name + ".track";
			bool ok = importStuntsTrack(t.file, file);
			fprintf(stderr, "%s: %s", t.name.c_str(), ok ? "imported" : "no way to a finish");
			if(ok) fprintf(stderr, ", computer player %.1f s", CTrackGenerator::test(file, 400.0));
			fprintf(stderr, "\n");
		}
	return 0;
}

//A rectangle; the first row is the southern one
static CBinBuffer makeTrack(bool withFinish)
{
	CBinBuffer ret;
	ret.resize(1802, 0);
	auto put = [&ret](int x, int row, int item)
	{ ret[30 * row + x] = item; };
	for(int x = 11; x < 20; x++)
	{
		put(x, 10, 0x05);
		put(x, 20, 0x05);
	}
	for(int row = 11; row < 20; row++)
	{
		put(10, row, 0x04);
		put(20, row, 0x04);
	}
	put(10, 10, 0x08);
	put(20, 10, 0x09);
	put(10, 20, 0x06);
	if(withFinish) put(20, 20, 0x07); //without it, the road leads out of the area
	put(10, 15, 0x01);
	put(29, 29, 0x0a); //a large corner that doesn't fit
	ret[900] = 2;
	return ret;
}

static void append(CBinBuffer &b, unsigned int value, int bytes)
{
	for(int i = 0; i < bytes; i++) b.push_back(i < 4 ? (value >> (8 * i)) & 0xff : 0);
}

static CBinBuffer makeZip(const CString &name, const CBinBuffer &data, bool compress)
{
	CBinBuffer packed = data;
	if(compress)
	{
		z_stream stream = {};
		deflateInit2(&stream, 9, Z_DEFLATED, -MAX_WBITS, 8, Z_DEFAULT_STRATEGY);
		packed.resize(deflateBound(&stream, data.size()));
		stream.next_in = const_cast<Bytef *>(data.data());
		stream.avail_in = data.size();
		stream.next_out = packed.data();
		stream.avail_out = packed.size();
		deflate(&stream, Z_FINISH);
		packed.resize(stream.total_out);
		deflateEnd(&stream);
	}

	CBinBuffer common; //of both headers
	append(common, 0, 2);
	append(common, compress ? 8 : 0, 2);
	append(common, 0, 4);
	append(common, crc32(0, data.data(), data.size()), 4);
	append(common, packed.size(), 4);
	append(common, data.size(), 4);
	append(common, name.length(), 2);
	append(common, 0, 2);

	CBinBuffer ret;
	auto add = [&ret](const CBinBuffer &b)
	{ ret.insert(ret.end(), b.begin(), b.end()); };
	append(ret, 0x04034b50, 4);
	append(ret, 20, 2);
	add(common);
	for(unsigned int i = 0; i < name.length(); i++) ret.push_back(name[i]);
	add(packed);
	unsigned int start = ret.size();
	append(ret, 0x02014b50, 4);
	append(ret, 20, 2);
	append(ret, 20, 2);
	add(common);
	append(ret, 0, 10);
	append(ret, 0, 4);
	for(unsigned int i = 0; i < name.length(); i++) ret.push_back(name[i]);
	unsigned int size = ret.size() - start;
	append(ret, 0x06054b50, 4);
	append(ret, 0, 4);
	append(ret, 1, 2);
	append(ret, 1, 2);
	append(ret, size, 4);
	append(ret, start, 4);
	append(ret, 7, 2);
	for(char c : {'c', 'o', 'm', 'm', 'e', 'n', 't'}) ret.push_back(c);
	return ret;
}

static std::vector<SStuntsTrack> read(const CString &name, const CBinBuffer &data)
{
	{
		CFile f(name, true);
		f.writeBytes(data);
	}
	return readStuntsTracks(name);
}

int main(int argc, char *argv[])
{
	shared_main(argc, argv);
	if(argc > 2) return importFiles(argc, argv);

	const CBinBuffer good = makeTrack(true);
	std::vector<SStuntsTrack> tracks = read("My Track.TRK", good);
	check(tracks.size() == 1 && tracks[0].name == "My Track", "a .trk file");
	if(tracks.size() == 1)
	{
		bool ok = importStuntsTrack(tracks[0].file, "tracks/imported.track");
		check(ok, "importing it");
		check(ok && CTrackGenerator::test("tracks/imported.track", 300.0) > 0.0, "a computer player reaches the finish");
	}

	for(bool compress : {false, true})
	{
		CBinBuffer zip = makeZip("folder/../ZCT1.TRK", good, compress);
		tracks = read("test.zip", zip);
		check(tracks.size() == 1 && tracks[0].name == "ZCT1", compress ? "a compressed archive" : "an archive");

		//Every kind of damage must be harmless
		for(unsigned int i = 0; i < zip.size(); i += 7)
		{
			CBinBuffer damaged = zip;
			damaged[i] ^= 0xff;
			for(const SZipEntry &e : readZip(damaged, ".trk", 65536))
				if(e.data != good) check(false, "damaged data is recognised");
			damaged.resize(i);
			if(i < zip.size() - 7 && !readZip(damaged, ".trk", 65536).empty()) check(false, "an incomplete archive is recognised");
		}
	}

	deleteDataFile("tracks/broken.track"); //of an earlier test
	CTRKFile broken;
	check(broken.load(makeTrack(false)) && !importStuntsTrack(broken, "tracks/broken.track"), "a track without a way to the finish");
	check(!dataFileExists("tracks/broken.track", true), "it is not saved");
	CBinBuffer noise;
	noise.resize(1802);
	srand(1);
	for(int i = 0; i < 200; i++)
	{
		for(Uint8 &b : noise) b = i % 2 ? rand() % 256 : rand() % 0x97;
		for(int j = 901; j < 1801; j++) noise[j] = rand() % 0x13;
		CTRKFile f;
		if(f.load(noise)) importStuntsTrack(f, "tracks/noise.track");
	}
	check(true, "random files");
	noise.resize(1000);
	check(read("short.trk", noise).empty(), "a file of the wrong size");
	return failed ? 1 : 0;
}
