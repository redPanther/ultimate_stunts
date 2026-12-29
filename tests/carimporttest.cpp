/***************************************************************************
                          carimporttest.cpp  -  Importing cars of the original Stunts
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
Without files: makes a car and compresses it, and imports it.
With files: imports them, shows their data, and lets a computer player drive with them.
*/

#include <algorithm>
#include <cmath>
#include <cstdio>

#include "carimport.h"
#include "carperformance.h"
#include "datafile.h"
#include "lconfig.h"
#include "stuntscockpit.h"
#include "stuntsfile.h"
#include "usmisc.h"
#include "zipfile.h"

static bool failed = false;

static void check(bool ok, const char *what)
{
	fprintf(stderr, "%s: %s\n", ok ? "ok" : "FAIL", what);
	if(!ok) failed = true;
}

static CCarPerformance show(const CString &file)
{
	CDataFile f(file);
	CLConfig conf(f.useExtern());
	CCarPerformance p = CCarPerformance::calculate(file);
	fprintf(stderr, "%s: %.0f kg, %.0f hp, 0-100 km/h %.1f s, %.0f km/h, color %s\n", conf.getValue("description", "fullname").c_str(),
		p.mass, p.power / 735.5, p.time100, 3.6 * p.topSpeed, conf.getValue("skin", "defaultcolor").c_str());
	return p;
}

static void append(CBinBuffer &b, unsigned int value, int bytes)
{
	for(int i = 0; i < bytes; i++) b.push_back((value >> (8 * i)) & 0xff);
}

static CBinBuffer makeFile(const std::vector<std::pair<CString, CBinBuffer>> &parts)
{
	CBinBuffer table, content, ret;
	for(const auto &p : parts)
		for(int i = 0; i < 4; i++) table.push_back(p.first[i]);
	for(const auto &p : parts)
	{
		append(table, content.size(), 4);
		content += p.second;
	}
	append(ret, 6 + table.size() + content.size(), 4);
	append(ret, parts.size(), 2);
	ret += table;
	ret += content;
	return ret;
}

static CBinBuffer makeText(const char *text)
{
	CBinBuffer ret;
	for(; *text; text++) ret.push_back(*text);
	ret.push_back(0);
	return ret;
}

static CBinBuffer makeData()
{
	CBinBuffer d;
	d.resize(930, 0);
	auto word = [&d](int pos, int value)
	{
		d[pos] = value & 0xff;
		d[pos + 1] = value >> 8;
	};
	d[0] = 5;
	const int ratios[] = {33558, 21425, 16288, 12434, 8898};
	for(int i = 0; i < 5; i++) word(0x10 + 2 * i, ratios[i]);
	word(0x02, 35);
	word(0x04, 256);
	word(0x0c, 6800);
	word(0x38, 30);
	word(0xa4, 211);
	word(0xd0, 20);
	d[0x3a] = 51;
	//The dashboard: gears, the mark on the steering wheel, and two meters
	word(0x1e, 20);
	for(int i = 0; i < 5; i++)
	{
		word(0x20 + 4 * i, 10 + 10 * (i / 2 + i % 2));
		word(0x22 + 4 * i, i % 2 ? 30 : 10);
	}
	for(int i = 0; i <= 30; i++)
	{
		d[0xea + 2 * i] = 100 + 2 * i;
		d[0xeb + 2 * i] = 135;
	}
	word(0x128, 10);
	word(0x12a, 20);
	word(0x12c, 4);
	for(int i = 0; i < 4; i++)
	{
		d[0x12e + 2 * i] = i < 2 ? 5 : 20;
		d[0x12f + 2 * i] = 20;
	}
	word(0x1fe, 40);
	word(0x200, 25);
	word(0x202, 1);
	d[0x204] = 40;
	d[0x205] = 28;
	for(int i = 0; i < 53; i++) d[0x3b + i] = 60;
	return makeFile({{"simd", d}, {"edes", makeText("A test car]4WD")}, {"gnam", makeText("Testcar")}});
}

//inside: position of the wheels. With 2 wheels, there are none at the back
static CBinBuffer makeShapes(int inside = 260, int numWheels = 4)
{
	CBinBuffer s;
	std::vector<std::vector<int>> points;
	for(int i = 0; i < 8; i++) points.push_back({i & 1 ? 400 : -400, i & 2 ? 450 : 80, i & 4 ? 900 : -900});
	for(int z : {500, -500})
		for(int side : {-1, 1})
		{
			for(int x : {inside, inside + 120})
			{
				points.push_back({side * x, 140, z});
				points.push_back({side * x, 270, z});
				points.push_back({side * x, 140, z + 130});
			}
		}
	append(s, points.size(), 1);
	append(s, 6 + numWheels, 1);
	append(s, 2, 1);
	append(s, 0, 1);
	for(const std::vector<int> &p : points)
		for(int c : p) append(s, c & 0xffff, 2);
	append(s, 0, 4);
	for(int i = 1; i < 2 * (6 + numWheels); i++) append(s, 0, 4);
	auto part = [&s](int type, std::vector<int> bytes)
	{
		append(s, type, 1);
		append(s, 0, 1);
		for(int b : bytes) append(s, b, 1);
	};
	part(4, {53, 49, 2, 6, 7, 3}); //red or blue
	part(4, {54, 50, 0, 1, 5, 4});
	part(4, {52, 48, 0, 4, 6, 2});
	part(4, {52, 48, 1, 3, 7, 5});
	part(4, {15, 15, 4, 5, 7, 6});
	part(4, {39, 39, 0, 2, 3, 1});
	for(int w = 0; w < numWheels; w++) part(12, {38, 38, 8 + 6 * w, 9 + 6 * w, 10 + 6 * w, 11 + 6 * w, 12 + 6 * w, 13 + 6 * w});
	return makeFile({{"car0", s}});
}

//Every byte has a code of 8 or 9 bits
static CBinBuffer packHuffman(const CBinBuffer &data)
{
	CBinBuffer ret;
	append(ret, 2, 1);
	append(ret, data.size(), 3);
	append(ret, 9, 1);
	for(int i = 1; i <= 7; i++) append(ret, 0, 1);
	append(ret, 200, 1);
	append(ret, 56, 1);
	for(int i = 0; i < 256; i++) append(ret, i, 1);
	unsigned int buffer = 0, bits = 0;
	auto put = [&](unsigned int code, int length)
	{
		for(int i = length - 1; i >= 0; i--)
		{
			buffer = (buffer << 1) | ((code >> i) & 1);
			if(++bits == 8)
			{
				ret.push_back(buffer);
				buffer = bits = 0;
			}
		}
	};
	for(unsigned char c : data)
	{
		if(c < 200) put(c, 8);
		else put(400 + (c - 200), 9);
	}
	while(bits != 0) put(0, 1);
	return ret;
}

//Escape codes 251 (number in a byte), 252 (sequences), 253 (number in two bytes), 254 (3 times)
static CBinBuffer packRunLength(const CBinBuffer &data)
{
	CBinBuffer runs;
	for(size_t i = 0; i < data.size();)
	{
		size_t n = 1;
		while(i + n < data.size() && data[i + n] == data[i] && n < 1000) n++;
		if(n > 255)
		{
			append(runs, 253, 1);
			append(runs, n, 2);
		}
		else if(n == 3) append(runs, 254, 1);
		else if(n > 3 || (data[i] >= 251 && data[i] <= 254))
		{
			append(runs, 251, 1);
			append(runs, n, 1);
		}
		else n = 1;
		runs.push_back(data[i]);
		i += n;
	}
	CBinBuffer ret;
	append(ret, 1, 1);
	append(ret, data.size(), 3);
	append(ret, runs.size(), 4);
	append(ret, 0x84, 1);
	for(int c : {251, 252, 253, 254}) append(ret, c, 1);
	ret += runs;
	return ret;
}

static void write(const CString &name, const CBinBuffer &data)
{
	CFile f(name, true);
	f.writeBytes(data);
}

//order: 0 = rows, 0x10 = columns, 0x20 = columns with first the even and then the odd rows
static CBinBuffer makeBitmap(int w, int h, int x, int y, const std::vector<int> &pixels, int order = 0)
{
	CBinBuffer b;
	for(int v : {w, h, 0, 0, x, y}) append(b, v, 2);
	for(int v : {1, 2, 4 | order, 8}) append(b, v, 1);
	auto get = [&](int i, int j) { return pixels.size() == 1 ? pixels[0] : pixels[j * w + i]; };
	if(order == 0)
		for(int j = 0; j < h; j++)
			for(int i = 0; i < w; i++) append(b, get(i, j), 1);
	else
		for(int i = 0; i < w; i++)
			for(int start = 0; start < (order == 0x10 ? 1 : 2); start++)
				for(int j = start; j < h; j += order == 0x10 ? 1 : 2) append(b, get(i, j), 1);
	return b;
}

//A frame of 3 pixels (color 28) around a painted picture: 5 rows of sky, and a road (color 8)
static std::vector<int> makeMirror(int w, int h)
{
	std::vector<int> ret;
	for(int y = 0; y < h; y++)
		for(int x = 0; x < w; x++)
			ret.push_back(x < 3 || y < 3 || x >= w - 3 || y >= h - 3 ? 28 : (y < 8 ? 116 : 8));
	return ret;
}

static CBinBuffer makeCockpitPictures(bool mirrors = false)
{
	if(mirrors)
	{
		//One in the window, and one in the dashboard at the left, partly behind the steering wheel
		std::vector<int> dash(320 * 70, 7), mask(60 * 26, 0);
		const std::vector<int> mirror = makeMirror(60, 26);
		for(int i = 0; i < 60 * 26; i++) dash[320 * (30 + i / 60) + 5 + i % 60] = mirror[i];
		mask[0] = mask[59] = 255;
		return makeFile({
			{"roof", makeBitmap(320, 10, 0, 0, {7})},
			{"dash", makeBitmap(320, 70, 0, 130, dash)},
			{"dast", makeBitmap(60, 26, 200, 10, mirror)},
			{"dasm", makeBitmap(60, 26, 200, 10, mask)},
			{"whl2", makeBitmap(100, 40, 50, 160, {2})},
			{"ins2", makeBitmap(60, 30, 70, 140, {0})},
		});
	}
	const std::vector<int> corner = {1, 2, 3, 4, 5, 6, 7, 8};
	return makeFile({
		{"roof", makeBitmap(320, 10, 0, 0, {7})},
		{"dash", makeBitmap(320, 70, 0, 130, {8})},
		{"dast", makeBitmap(2, 4, 100, 50, corner, 0x10)},
		{"dasm", makeBitmap(2, 4, 100, 50, {0, 0, 0, 0, 0, 0, 0, 255})},
		{"whl1", makeBitmap(100, 40, 50, 160, {1})},
		{"whl2", makeBitmap(100, 40, 50, 160, {2})},
		{"whl3", makeBitmap(100, 40, 50, 160, {3})},
		{"ins2", makeBitmap(60, 30, 70, 140, {0})},
		{"ins1", makeBitmap(2, 4, 0, 0, corner, 0x20)},
		{"inm1", makeBitmap(2, 4, 0, 0, {0})},
		{"gbox", makeBitmap(40, 40, 270, 150, {5})},
	});
}

static CBinBuffer makeCockpitParts()
{
	return makeFile({
		{"dot ", makeBitmap(1, 1, 0, 0, {12})},
		{"gnob", makeBitmap(2, 2, 0, 0, {14, 14, 14, 13})},
		{"gnab", makeBitmap(2, 2, 0, 0, {0, 0, 0, 255})},
	});
}

static unsigned int getPixel(const CStuntsCockpit &c, int x, int y)
{
	const unsigned char *p = &c.getPixels()[4 * (y * CStuntsCockpit::eFullWidth + CStuntsCockpit::eBorder + x)];
	return p[3] == 0 ? 0xff000000 : (p[0] << 16) | (p[1] << 8) | p[2];
}

static void testMirrors()
{
	const unsigned int transparent = 0xff000000;
	CStuntsCockpit c;
	CStuntsCockpit::SState s;
	check(c.load(makeCockpitPictures(), makeCockpitParts(), makeData(), true) && c.getMirrors().empty(), "a dashboard without mirrors");
	c.load(makeCockpitPictures(true), makeCockpitParts(), makeData());
	c.update(s);
	check(c.getMirrors().empty() && getPixel(c, 230, 15) == 0x5cfcfc, "the painted mirrors");

	c.load(makeCockpitPictures(true), makeCockpitParts(), makeData(), true);
	c.update(s);
	const std::vector<CStuntsCockpit::SMirror> &m = c.getMirrors();
	check(m.size() == 2, "two mirrors");
	if(m.size() != 2) return;
	const int border = CStuntsCockpit::eBorder;
	check(m[0].side == 0 && m[0].x == border + 203 && m[0].y == 13 && m[0].w == 54 && m[0].h >= 20 && m[0].rows.size() == size_t(m[0].h), "the one in the window");
	check(m[1].side == -1 && m[1].x == border + 8 && m[1].y == 163 && m[1].w == 54 && m[1].h == 20, "the one at the left");
	check(getPixel(c, 203, 13) == transparent && getPixel(c, 230, 25) == transparent && getPixel(c, 201, 20) == 0x484848, "its glass and its frame");
	check(getPixel(c, 8, 163) == transparent && getPixel(c, 45, 180) == transparent && getPixel(c, 6, 170) == 0x484848, "the same at the left");
	check(getPixel(c, 55, 180) == 0x00a800, "the steering wheel is in front of it");
}

static void testCockpit()
{
	const unsigned int transparent = 0xff000000;
	const unsigned int colors[] = {0x000000, 0x0000a8, 0x00a800, 0x00a8a8, 0xa80000, 0xa800a8, 0xa85400, 0xa8a8a8, 0x545454};
	CStuntsCockpit c;
	check(!c.load(CBinBuffer(), CBinBuffer(), makeData()), "a car without a dashboard");
	check(c.load(makeCockpitPictures(), makeCockpitParts(), makeData()), "a dashboard");
	CStuntsCockpit::SState s;
	s.time = 10.0;
	check(c.update(s) && !c.update(s), "it is only drawn when something changes");
	check(getPixel(c, 5, 5) == colors[7] && getPixel(c, 5, 50) == transparent && getPixel(c, 5, 150) == colors[8], "its parts");
	check(getPixel(c, -50, 150) != transparent && getPixel(c, 370, 5) != transparent && getPixel(c, -50, 50) == transparent, "its borders");
	bool ok = getPixel(c, 101, 53) == transparent;
	for(int i = 0; i < 7; i++) ok = ok && getPixel(c, 100 + i % 2, 50 + i / 2) == colors[i + 1];
	check(ok, "a picture in columns, with a mask");
	check(getPixel(c, 60, 180) == colors[2], "the steering wheel");
	check(getPixel(c, 80, 160) == 0xfcfcfc && getPixel(c, 75, 160) == 0xfcfcfc && getPixel(c, 85, 160) == 0, "the needle at 0 mph");
	check(getPixel(c, 100, 135) == 0xfc5454, "the mark on the steering wheel");
	check(getPixel(c, 285, 165) == colors[8], "no gears");

	s.speed = 5.1 * 0.44704; //the third position
	s.steer = -1.0;
	s.gear = 2;
	s.time = 10.02;
	check(c.update(s), "another picture");
	check(getPixel(c, 90, 160) == 0xfcfcfc && getPixel(c, 75, 160) == 0, "the needle at 5 mph");
	check(getPixel(c, 60, 180) == colors[1] && getPixel(c, 40, 135) == 0xfc5454, "steering to the left");
	ok = true;
	for(int i = 0; i < 8; i++) ok = ok && getPixel(c, 70 + i % 2, 140 + i / 2) == colors[i + 1];
	check(ok, "a picture with even and odd rows");
	check(getPixel(c, 271, 151) == colors[5], "the gears");
	for(int i = 0; i < 40; i++)
	{
		s.time += 0.02;
		c.update(s);
	}
	check(getPixel(c, 290, 180) == 0xfcfc54 && getPixel(c, 291, 181) == colors[5], "the knob in the second gear");
	s.time += 1.0;
	c.update(s);
	check(getPixel(c, 271, 151) == colors[8], "the gears are hidden again");

	//Finer pixels: only the changed rows are made, but the result is the same as for a new picture
	int first = 0, last = 0;
	for(int i = 0; i < 30; i++)
	{
		s.steer = sinf(i);
		s.speed = 3.0 * (i % 4);
		s.time += 0.1;
		s.gear = 1 + i / 10;
		c.update(s);
		c.getFinePixels(first, last);
	}
	CStuntsCockpit fresh;
	fresh.load(makeCockpitPictures(), makeCockpitParts(), makeData());
	s.gear = 1;
	s.time += 10.0;
	c.update(s);
	c.getFinePixels(first, last);
	const std::vector<unsigned char> fine = c.getFinePixels(first, last);
	check(first == last, "nothing to do without a change");
	fresh.update(s);
	check(fresh.getFinePixels(first, last) == fine && first == 0 && last == CStuntsCockpit::eFineScale * CStuntsCockpit::eHeight, "finer pixels");

	testMirrors();

	//Damaged files
	const CBinBuffer good[] = {makeCockpitPictures(true), makeCockpitParts(), makeData()};
	srand(2);
	int loaded = 0;
	for(int i = 0; i < 1500; i++)
	{
		CBinBuffer files[] = {good[0], good[1], good[2]};
		for(int j = 0; j < 1 + i % 20; j++)
		{
			CBinBuffer &b = files[rand() % 3];
			b[rand() % (rand() % 2 ? std::min(b.size(), size_t(160)) : b.size())] = rand() % 256;
		}
		if(i % 7 == 0) files[i % 3].resize(rand() % files[i % 3].size());
		CStuntsCockpit d;
		if(!d.load(files[0], files[1], files[2], i % 2)) continue;
		loaded++;
		for(int j = 0; j < 4; j++)
		{
			s = CStuntsCockpit::SState();
			s.steer = rand() % 5 - 2;
			s.speed = rand() % 1000 - 100;
			s.engine = rand() % 3000 - 100;
			s.gear = rand() % 9 - 1;
			s.time = 0.1 * j;
			d.update(s);
		}
	}
	check(loaded > 100, "damaged dashboards");
}

int main(int argc, char *argv[])
{
	shared_main(argc, argv);
	if(argc > 2)
	{
		for(int i = 2; i < argc; i++)
			for(const SStuntsCar &car : readStuntsCars(argv[i]))
			{
				CString file = importStuntsCar(car);
				if(file == "") fprintf(stderr, "%s: damaged\n", car.id.c_str());
				else show(file);
			}
		return 0;
	}

	const CBinBuffer data = makeData(), shapes = makeShapes();
	check(unpackStuntsFile(packHuffman(data)) == data, "Huffman coding");
	check(unpackStuntsFile(packRunLength(data)) == data, "run-length coding");
	CBinBuffer both;
	append(both, 0x82, 1);
	append(both, shapes.size(), 3);
	both += packHuffman(packRunLength(shapes));
	check(unpackStuntsFile(both) == shapes, "both of them");
	{
		//x, then "ab" three times, then y
		CBinBuffer sequence, expected;
		append(sequence, 1, 1);
		append(sequence, 8, 3);
		append(sequence, 0, 4);
		append(sequence, 2, 1);
		for(int c : std::vector<int>{251, 252, 'x', 252, 'a', 'b', 252, 3, 'y'}) append(sequence, c, 1);
		for(char c : {'x', 'a', 'b', 'a', 'b', 'a', 'b', 'y'}) append(expected, c, 1);
		check(unpackStuntsFile(sequence) == expected, "repeated sequences");
	}

	write("CARTEST.RES", data);
	write("STTEST.P3S", both);
	write("STDATEST.PVS", packRunLength(makeCockpitPictures()));
	write("STDBTEST.PVS", makeCockpitParts());
	std::vector<SStuntsCar> cars = readStuntsCars("CARTEST.RES");
	check(cars.size() == 1 && cars[0].id == "test", "two files in a folder");
	if(cars.size() == 1)
	{
		CString file = importStuntsCar(cars[0]);
		check(file == "cars/stunts_test.conf", "importing the car");
		CCarPerformance p = show(file);
		CDataFile f(file);
		CLConfig conf(f.useExtern());
		CVector color = conf.getValue("skin", "defaultcolor").toVector();
		check(conf.getValue("description", "fullname") == "Testcar", "its name");
		check(color.x > 0.7 && color.y < 0.2 && color.z < 0.2, "its color");
		check(p.drive == CCarPerformance::eAll, "its driven wheels");
		check(conf.getValue("dashboard", "cockpit") == "cars/stunts_test/cockpit" && fileExists("cars/stunts_test/cockpitparts.vsh"), "its dashboard");
		check(p.time100 > 3.0 && p.time100 < 9.0 && 3.6 * p.topSpeed > 220.0 && 3.6 * p.topSpeed < 330.0, "its performance");
	}

	{
		//A pack with the .zip file of a car, and with another car
		const CBinBuffer inner = writeZip({{"CARONE.RES", data}, {"STONE.P3S", both}, {"STDAONE.VSH", makeCockpitPictures()}});
		write("pack.zip", writeZip({{"cars/one.zip", inner}, {"two/CARTWO.RES", data}, {"two/STTWO.P3S", both}, {"readme.txt", data}}));
		cars = readStuntsCars("pack.zip");
		check(cars.size() == 2 && cars[0].id == "one" && !cars[0].cockpit.empty() && cars[1].id == "two", "a pack of cars");

		//An older version of a file, in another folder
		write("versions.zip", writeZip({{"OLD/CARTHREE.RES", shapes}, {"CARTHREE.RES", data}, {"STTHREE.3SH", shapes}, {"SOURCE/STTHREE.3SH", data}}));
		cars = readStuntsCars("versions.zip");
		check(cars.size() == 1 && cars[0].data == data && cars[0].shapes == shapes, "the newest version of a car");
	}
	{
		//The physics still needs four wheels, that are not too close to each other
		SStuntsCar car = {"twowheels", data, makeShapes(260, 2), CBinBuffer(), CBinBuffer()};
		CString file = importStuntsCar(car);
		check(file != "" && show(file).time100 > 3.0, "a car with hidden rear wheels");
		car = {"motorcycle", data, makeShapes(-60), CBinBuffer(), CBinBuffer()};
		file = importStuntsCar(car);
		check(file != "" && show(file).time100 > 3.0, "a motorcycle");
		CDataFile f(file);
		CLConfig conf(f.useExtern());
		for(const char *wheels : {"frontwheels", "rearwheels"})
			check(conf.getValue(wheels, "position").toVector().x > 0.4 && conf.getValue(wheels, "visible_x") != "" && std::fabs(conf.getValue(wheels, "visible_x").toFloat()) < 0.02, "its wheels");
	}
	testCockpit();

	//Damaged files
	srand(1);
	for(int i = 0; i < 3000; i++)
	{
		SStuntsCar car = {"noise", data, i % 2 ? shapes : both, i % 3 ? makeCockpitPictures() : CBinBuffer(), makeCockpitParts()};
		for(int j = 0; j < 1 + i % 5; j++)
		{
			CBinBuffer &b = rand() % 2 ? car.data : car.shapes;
			b[rand() % (rand() % 2 ? std::min(b.size(), size_t(64)) : b.size())] = rand() % 256;
		}
		if(i % 7 == 0) car.shapes.resize(rand() % car.shapes.size());
		if(i % 11 == 0) car.data.resize(rand() % car.data.size());
		if(i % 10 == 0) importStuntsCar(car);
		else
		{
			readStuntsFile(car.data);
			readStuntsFile(car.shapes);
		}
	}
	check(true, "damaged files");
	return failed ? 1 : 0;
}
