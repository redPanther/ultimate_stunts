/***************************************************************************
                          jointstest.cpp  -  The roads of two tiles meet at the edge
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

#include <cstdio>
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <vector>

#include "datafile.h"
#include "glbfile.h"
#include "lconfig.h"
#include "usmisc.h"

static const float HALF = 30.0, INSIDE = 0.005; //of a tile, and where we look at its edge
static int failures = 0;

static void check(bool ok, const char *tile, const char *neighbour, const char *what, float value)
{
	if(ok) return;
	fprintf(stderr, "FAIL %s - %s: %s %.3f\n", tile, neighbour, what, value);
	failures++;
}

struct SPoint
{
	float place, u, v; //along the edge, and in the picture
};
struct SLine
{
	SPoint a, b;
};

static bool isRoad(const CGLBFile::SPrimitive &p)
{
	return p.Name.inStr("Road") >= 0 || p.Name.inStr("Weg") >= 0 || p.Name.inStr("Side road") >= 0;
}

static CGLBFile load(const CString &name)
{
	CGLBFile file;
	if(!file.load("tiles/" + name + ".glb") || file.m_Primitives.empty()) check(false, name.c_str(), "", "loading", 0.0);
	return file;
}

//The road at the east (side 1) or west (side -1) edge of a tile with this rotation
static std::vector<SLine> getEdge(const CString &name, int rotation, float side)
{
	std::vector<SLine> lines;
	const CGLBFile file = load(name);
	for(const CGLBFile::SPrimitive &p : file.m_Primitives)
	{
		if(!isRoad(p) || !(p.material.LODs & 32)) continue; //only what one can drive on
		for(size_t i = 0; i + 2 < p.index.size(); i += 3)
		{
			float x[3], z[3];
			CVector tex[3];
			for(int k = 0; k < 3; k++)
			{
				const CGLBFile::SVertex &v = p.vertex[p.index[i + k]];
				x[k] = v.pos.x;
				z[k] = v.pos.z;
				for(int r = 0; r < rotation; r++)
				{
					const float old = x[k];
					x[k] = z[k];
					z[k] = -old;
				}
				x[k] = side * x[k] - (HALF - INSIDE);
				tex[k] = v.tex;
			}
			std::vector<SPoint> points;
			for(int k = 0; k < 3; k++)
			{
				const int n = (k + 1) % 3;
				if((x[k] > 0.0) == (x[n] > 0.0)) continue;
				const float f = x[k] / (x[k] - x[n]);
				points.push_back({z[k] + f * (z[n] - z[k]), tex[k].x + f * (tex[n].x - tex[k].x), tex[k].y + f * (tex[n].y - tex[k].y)});
			}
			if(points.size() != 2) continue;
			if(points[0].place > points[1].place) std::swap(points[0], points[1]);
			lines.push_back({points[0], points[1]});
		}
	}
	return lines;
}

static bool find(const std::vector<SLine> &lines, float place, SPoint &ret)
{
	for(const SLine &l : lines)
	{
		if(place < l.a.place || place > l.b.place || l.b.place - l.a.place < 0.01) continue;
		const float f = (place - l.a.place) / (l.b.place - l.a.place);
		ret = {place, l.a.u + f * (l.b.u - l.a.u), l.a.v + f * (l.b.v - l.a.v)};
		return true;
	}
	return false;
}

static void checkJoint(const char *west, int westRotation, const char *east, int eastRotation)
{
	const std::vector<SLine> a = getEdge(west, westRotation, 1.0), b = getEdge(east, eastRotation, -1.0);
	int common = 0, single = 0;
	float sideways = 0.0, along = 0.0;
	for(float place = -HALF + 0.005; place < HALF; place += 0.01)
	{
		SPoint p, q;
		const bool inA = find(a, place, p), inB = find(b, place, q);
		if(inA != inB) single++;
		if(!inA || !inB) continue;
		common++;
		//The picture is the same from both sides, so it may be the other way round
		sideways = std::max<float>(sideways, std::min<float>(fabs(p.u - q.u), fabs(p.u + q.u - 1.0)));
		const float same = p.v - q.v, turned = p.v + q.v;
		along = std::max<float>(along, std::min<float>(fabs(same - round(same)), fabs(turned - round(turned))));
	}
	check(common > 1000, west, east, "metres of common road", 0.01 * common);
	check(single <= 8, west, east, "metres with a road at one side only", 0.01 * single);
	check(sideways < 0.012, west, east, "jump of the lines at the sides", sideways);
	check(along < 0.06, west, east, "jump of the line in the middle", along);
}

//A picture that is much too small or that is only a line in one direction gives stripes
static void checkPictures(const char *tile)
{
	const CGLBFile file = load(tile);
	for(const CGLBFile::SPrimitive &p : file.m_Primitives)
	{
		if(!(p.material.LODs & 32)) continue;
		for(size_t i = 0; i + 2 < p.index.size(); i += 3)
		{
			const CGLBFile::SVertex &a = p.vertex[p.index[i]], &b = p.vertex[p.index[i + 1]], &c = p.vertex[p.index[i + 2]];
			const float area = (b.pos - a.pos).crossProduct(c.pos - a.pos).abs();
			if(area < 1.0) continue;
			const float picture = fabs((b.tex - a.tex).x * (c.tex - a.tex).y - (b.tex - a.tex).y * (c.tex - a.tex).x);
			check(picture > 1e-5 * area && picture < 0.1 * area, tile, p.Name.c_str(), "size of the picture", picture / area);
		}
	}
}

int main(int argc, char *argv[])
{
	shared_main(argc, argv);

	const struct
	{
		const char *west;
		int westRotation;
		const char *east;
		int eastRotation;
	} joints[] = {
		{"leftrightcorner_inleft", 0, "leftrightcorner_mid", 0},
		{"leftrightcorner_inleft", 1, "leftrightcorner_mid", 3},
		{"leftrightcorner_inright", 1, "leftrightcorner_mid", 0},
		{"leftrightcorner_inright", 2, "leftrightcorner_mid", 3},
		{"bridgeroadcorner2x2_inleft", 1, "bridgeroadcorner2x2_mid", 1},
		{"bridgeroadcorner2x2_inright", 1, "bridgeroadcorner2x2_mid", 2},
		{"corner2x2_inleft", 1, "corner2x2_mid", 1},
		{"corner2x2_inright", 1, "corner2x2_mid", 2},
		{"corner2x2_inright", 1, "corner2x2_midsplitleft", 2},
		{"corner2x2_inleft", 3, "corner2x2_inright", 1},
		{"hroad", 1, "hroade", 1},
		{"hroad", 3, "hroade", 1},
		{"hroade", 1, "roadhoriz", 1},
	};
	for(const auto &j : joints) checkJoint(j.west, j.westRotation, j.east, j.eastRotation);

	for(const char *tile : {"corner2x2_inleft", "corner2x2_inright", "corner2x2_mid", "corner2x2_inleft-reflect", "corner2x2_inright-reflect",
		"corner2x2_mid-reflect", "corner2x2_insplitleft", "corner2x2_insplitright", "corner2x2_midsplitleft", "corner2x2_midsplitright"})
		checkPictures(tile);

	//The picture of a split has one opening, so it must not be repeated. Its top is at the entrance: the other way round,
	//the lines and the grass between the roads would be at the wrong end.
	for(const char *tile : {"corner2x2_insplitleft", "corner2x2_insplitright", "splitsleft1", "splitsright1"})
	{
		const CGLBFile file = load(tile);
		for(const CGLBFile::SPrimitive &p : file.m_Primitives)
			if(p.Name == "Road at the split" || p.Name == "weg bij splitsing")
				for(const CGLBFile::SVertex &v : p.vertex)
				{
					check(v.tex.y > -0.01 && v.tex.y < 1.01, tile, "", "a repeated opening", v.tex.y);
					check((v.pos.z < -HALF + 0.01) == (v.tex.y > 0.5), tile, "", "the picture is upside down at", v.pos.z);
				}
	}

	if(failures == 0) printf("All roads meet\n");
	return failures == 0 ? 0 : 1;
}
