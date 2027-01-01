/***************************************************************************
                          trackgenerator.h  -  Creates random tracks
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

#ifndef TRACKGENERATOR_H
#define TRACKGENERATOR_H

#include <map>
#include <random>
#include <vector>

#include "cstring.h"

/*
Builds a circuit from randomly chosen pieces. The way back to the start is found
with a search over the free area. Every seed always gives the same track.
*/
class CTrackGenerator
{
public:
	struct SOptions
	{
		int size = 1; //0 = short, 1 = medium, 2 = long
		float stunts = 0.5; //part of the pieces that is not just a road
		enum eTheme
		{
			eAlps,
			eBeach,
			eCity,
			eIce,
			eDust,
			eNumThemes
		} theme = eAlps;
	};

	//Returns false if there is no way back to the start: try another seed
	bool generate(unsigned int seed, const SOptions &options);
	bool save(const CString &filename) const;

	int getLength() const { return m_Route.size(); }

	//Lets a computer player drive over a track, without showing it. Returns the time (s),
	//or a negative value if the finish could not be reached in a clean way.
	//conditions: like SConditions::getText; power and grip: of a tuned or damaged car
	static float test(const CString &filename, float maxTime, const CString &car = "cars/ferrarispider.conf",
		float skill = 0.9, const CString &conditions = "", float power = 1.0, float grip = 1.0);

private:
	struct SPlaced
	{ int tile, rotation, height; };
	struct SRoutePoint
	{ int x, z, layer; };
	struct SPosition
	{ int x, z, dir; }; //dir: 0 = north (-z), 1 = east, 2 = south, 3 = west

	//A part of a piece, relative to the driving direction: x to the right, z forward
	struct SPart
	{
		int x, z;
		const char *tile;
		int rotation, height;
	};
	struct SPiece
	{
		std::vector<SPart> parts;
		std::vector<SRoutePoint> route;
		int exitX = 0, exitZ = 0, turn = 0; //the first cell after it
		int before = 0, after = 0; //straight parts that are needed for speed and for landing
	};

	std::mt19937 m_Random;
	int random(int n) { return int(m_Random() % (unsigned int)n); }
	float randomFloat() { return (m_Random() % 10000) / 10000.0; }

	int m_Size = 0;
	SOptions::eTheme m_Theme;
	std::vector<std::vector<SPlaced>> m_Cells;
	std::vector<SRoutePoint> m_Route;
	std::vector<CString> m_Tiles;

	int getTile(const CString &name);
	std::vector<SPlaced> &cell(int x, int z) { return m_Cells[x + m_Size * z]; }
	bool isFree(int x, int z) const;
	static SPosition move(const SPosition &p, int x, int z, int turn = 0);
	bool place(const SPiece &piece, SPosition &pos);
	SPiece choosePiece(float stunts);
	bool wayBack(SPosition from, const SPosition &to);
	void addScenery();
};

#endif
