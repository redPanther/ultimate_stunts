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

#include <cstdio>

#include "carimport.h"
#include "carperformance.h"
#include "datafile.h"
#include "lconfig.h"
#include "stuntsfile.h"
#include "usmisc.h"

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
	d.resize(776, 0);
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
	for(int i = 0; i < 53; i++) d[0x3b + i] = 60;
	return makeFile({{"simd", d}, {"edes", makeText("A test car]4WD")}, {"gnam", makeText("Testcar")}});
}

static CBinBuffer makeShapes()
{
	CBinBuffer s;
	std::vector<std::vector<int>> points;
	for(int i = 0; i < 8; i++) points.push_back({i & 1 ? 400 : -400, i & 2 ? 450 : 80, i & 4 ? 900 : -900});
	for(int z : {500, -500})
		for(int side : {-1, 1})
		{
			for(int x : {260, 380})
			{
				points.push_back({side * x, 140, z});
				points.push_back({side * x, 270, z});
				points.push_back({side * x, 140, z + 130});
			}
		}
	append(s, points.size(), 1);
	append(s, 10, 1);
	append(s, 2, 1);
	append(s, 0, 1);
	for(const std::vector<int> &p : points)
		for(int c : p) append(s, c & 0xffff, 2);
	append(s, 0, 4);
	for(int i = 1; i < 20; i++) append(s, 0, 4);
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
	for(int w = 0; w < 4; w++) part(12, {38, 38, 8 + 6 * w, 9 + 6 * w, 10 + 6 * w, 11 + 6 * w, 12 + 6 * w, 13 + 6 * w});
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
		check(p.time100 > 3.0 && p.time100 < 9.0 && 3.6 * p.topSpeed > 220.0 && 3.6 * p.topSpeed < 330.0, "its performance");
	}

	//Damaged files
	srand(1);
	for(int i = 0; i < 3000; i++)
	{
		SStuntsCar car = {"noise", data, i % 2 ? shapes : both};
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
