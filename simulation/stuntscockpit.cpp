/***************************************************************************
                          stuntscockpit.cpp  -  Dashboards of the original Stunts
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

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>

#include "pi.h"
#include "stuntscockpit.h"
#include "stuntsfile.h"

#define MPH 0.44704 //m/s
#define RPM (2.0 * M_PI / 60.0) //rad/s
#define TRANSPARENT 255

//The palette of the original, from the program "stressed" by dstien (GPL)
static const unsigned int palette[256] = {
	0x000000, 0x0000a8, 0x00a800, 0x00a8a8, 0xa80000, 0xa800a8, 0xa85400, 0xa8a8a8,
	0x545454, 0x5454fc, 0x54fc54, 0x54fcfc, 0xfc5454, 0xfc54fc, 0xfcfc54, 0xfcfcfc,
	0xfcfcfc, 0xdcdcdc, 0xcccccc, 0xc0c0c0, 0xb0b0b0, 0xa4a4a4, 0x989898, 0x888888,
	0x7c7c7c, 0x707070, 0x606060, 0x545454, 0x484848, 0x383838, 0x2c2c2c, 0x202020,
	0xfcd8d8, 0xfcb8b8, 0xfc9c9c, 0xfc7c7c, 0xfc5c5c, 0xfc4040, 0xfc2020, 0xfc0000,
	0xe40000, 0xcc0000, 0xb40000, 0x9c0000, 0x840000, 0x700000, 0x580000, 0x400000,
	0xfce8d8, 0xfcdcc0, 0xfcd4ac, 0xfcc894, 0xfcc080, 0xfcb868, 0xfcac54, 0xfca43c,
	0xfc9c28, 0xe08820, 0xc4781c, 0xa86414, 0x905410, 0x744008, 0x583004, 0x402000,
	0xfcfcd8, 0xfcfcb8, 0xfcfc9c, 0xfcfc7c, 0xfcf85c, 0xfcf440, 0xfcf420, 0xfcf400,
	0xe4d800, 0xccc000, 0xb4a400, 0x9c8c00, 0x847400, 0x6c5800, 0x544000, 0x402800,
	0xf8fcd8, 0xf4fcb8, 0xe8fc9c, 0xe0fc7c, 0xd0fc5c, 0xc4fc40, 0xb4fc20, 0xa0fc00,
	0x90e400, 0x80cc00, 0x74b400, 0x609c00, 0x508400, 0x447000, 0x345800, 0x284000,
	0xd8fcd8, 0x9cfc9c, 0x90ec90, 0x84e084, 0x78d078, 0x70c46c, 0x64b864, 0x58a858,
	0x509c4c, 0x449040, 0x388034, 0x2c742c, 0x246820, 0x185814, 0x0c4c08, 0x044000,
	0xd8fcfc, 0xb8fcfc, 0x9cfcfc, 0x7cfcf8, 0x5cfcfc, 0x40fcfc, 0x20fcfc, 0x00fcfc,
	0x00e4e4, 0x00cccc, 0x00b4b4, 0x009c9c, 0x008484, 0x007070, 0x005858, 0x004040,
	0xd8ecfc, 0xb8e0fc, 0x9cd4fc, 0x7cc8fc, 0x5cbcfc, 0x40b0fc, 0x009cfc, 0x008ce4,
	0x0080d0, 0x0074bc, 0x0064a8, 0x005890, 0x004c7c, 0x003c68, 0x003054, 0x002440,
	0xd8d8fc, 0xb8bcfc, 0x9c9cfc, 0x7c80fc, 0x5c60fc, 0x4040fc, 0x0004fc, 0x0000e4,
	0x0000d0, 0x0000bc, 0x0000a8, 0x000090, 0x00007c, 0x000068, 0x000054, 0x000040,
	0xf0d8fc, 0xe4b8fc, 0xd89cfc, 0xd07cfc, 0xc85cfc, 0xbc40fc, 0xb420fc, 0xa800fc,
	0x9800e4, 0x8000cc, 0x7400b4, 0x60009c, 0x500084, 0x440070, 0x340058, 0x280040,
	0xfcd8fc, 0xfcb8fc, 0xfc9cfc, 0xfc7cfc, 0xfc5cfc, 0xfc40fc, 0xfc20fc, 0xe000e4,
	0xcc00cc, 0xb800b8, 0xa400a4, 0x900090, 0x7c007c, 0x680068, 0x540054, 0x400040,
	0xfce8dc, 0xf0d4c4, 0xe4c4ac, 0xd8b498, 0xcca080, 0xc0906c, 0xb48054, 0xac7040,
	0x9c6438, 0x8c5c34, 0x80542c, 0x704c28, 0x604020, 0x54381c, 0x443014, 0x382810,
	0xfcd8cc, 0xf8ccb8, 0xf4c0a8, 0xf0b494, 0xeca884, 0xe89c74, 0xe49464, 0xe08c58,
	0xd8804c, 0xd47840, 0xc86c34, 0xc0602c, 0xb45424, 0xa8481c, 0x9c3c14, 0x94300c,
	0xf4c0a8, 0xf0bca0, 0xf0b89c, 0xf0b494, 0xecb090, 0xecac88, 0xeca884, 0xe8a480,
	0xe8a078, 0xe89c74, 0xe4986c, 0xe49468, 0xe49464, 0xfc9c9c, 0xfc9494, 0xfc9090,
	0xfc8c8c, 0xfc8484, 0xfc8080, 0xfc7c7c, 0xd8b498, 0xd0ac8c, 0xcca484, 0xc89c7c,
	0xc49474, 0xc0906c, 0xc0c0c0, 0xbcbcbc, 0xb8b8b8, 0xb4b4b4, 0xb0b0b0, 0xffffff,
};

/*
----------------------------------------
   LOADING
----------------------------------------
*/

static int getWord(const CBinBuffer &data, size_t pos)
{
	return pos + 1 < data.size() ? int16_t(data[pos] | (data[pos + 1] << 8)) : 0;
}

void CStuntsCockpit::loadBitmaps(const CBinBuffer &file)
{
	for(const auto &part : readStuntsFile(file))
	{
		const CBinBuffer &d = part.second;
		const size_t header = 16;
		if(part.first[0] == '!' || d.size() < header) continue;
		SBitmap b;
		b.width = getWord(d, 0);
		b.height = getWord(d, 2);
		b.centerX = getWord(d, 4);
		b.centerY = getWord(d, 6);
		b.x = getWord(d, 8);
		b.y = getWord(d, 10);
		if(b.width < 1 || b.height < 1 || b.width > eWidth || b.height > eHeight) continue;
		if(d.size() < header + size_t(b.width) * b.height) continue;

		//Some are stored in columns, and some of these have first the even and then the odd rows
		const int order = d[14] & 0x30;
		b.pixels.resize(size_t(b.width) * b.height);
		for(int y = 0; y < b.height; y++)
			for(int x = 0; x < b.width; x++)
			{
				size_t pos = size_t(y) * b.width + x;
				if(order == 0x10) pos = size_t(x) * b.height + y;
				if(order & 0x20) pos = size_t(x) * b.height + y / 2 + (y % 2 ? (b.height + 1) / 2 : 0);
				b.pixels[size_t(y) * b.width + x] = d[header + pos];
			}
		m_Bitmaps[part.first] = b;
	}
}

const CStuntsCockpit::SBitmap *CStuntsCockpit::get(const CString &name) const
{
	auto found = m_Bitmaps.find(name);
	return found == m_Bitmaps.end() ? nullptr : &found->second;
}

bool CStuntsCockpit::load(const CBinBuffer &pictures, const CBinBuffer &parts, const CBinBuffer &data, bool useMirrors)
{
	*this = CStuntsCockpit();
	loadBitmaps(pictures);
	loadBitmaps(parts);
	const std::map<CString, CBinBuffer> values = readStuntsFile(data);
	auto simd = values.find("simd");
	if(simd == values.end() || simd->second.size() < 0x204) return false;
	const SBitmap *dash = get("dash"), *instruments = get("ins2");
	if(dash == nullptr || instruments == nullptr || get("whl2") == nullptr) return false;

	const CBinBuffer &d = simd->second;
	auto bytes = [&d](size_t pos)
	{ return pos + 1 < d.size() ? SPoint{d[pos], d[pos + 1]} : SPoint{255, 255}; };
	auto words = [&d](size_t pos)
	{ return SPoint{getWord(d, pos), getWord(d, pos + 2)}; };
	auto loadMeter = [&](SMeter &meter, size_t pos)
	{
		meter.center = words(pos);
		const int number = std::clamp(getWord(d, pos + 4), 0, 104);
		for(int i = 0; i < number; i++) meter.tips.push_back(bytes(pos + 6 + 2 * i));
	};
	loadMeter(m_Speed, 0x128);
	loadMeter(m_Engine, 0x1fe);
	if(m_Speed.tips.size() == 3 && get("dig0") != nullptr) std::swap(m_Digits, m_Speed.tips);

	m_Dots.push_back(bytes(0xea));
	for(int i = 0; i < 30; i++) m_Dots.push_back(bytes(0xec + 2 * i));
	const int numGears = std::clamp(int(d[0]), 1, 6);
	for(int i = 0; i < numGears; i++) m_Gears.push_back(words(0x20 + 4 * i));
	m_GearMiddle = getWord(d, 0x1e);

	//What doesn't change. Everything else is on top of it.
	m_Pixels.assign(4 * size_t(eFullWidth) * eHeight, 0);
	const SBitmap *roof = get("roof"), *window = get("dast");
	if(window != nullptr) draw(window, window->x, window->y, get("dasm"));
	if(roof != nullptr) draw(roof, roof->x, roof->y);
	draw(dash, dash->x, dash->y);
	//The dashboard can be smaller than the screen, if the steering wheel is next to it
	const SBitmap *wheel = get("whl2");
	draw(wheel, wheel->x, wheel->y);
	makeBorders();
	if(useMirrors)
	{
		if(window != nullptr) findMirrors(*window, get("dasm"));
		if(roof != nullptr) findMirrors(*roof, nullptr);
		findMirrors(*dash, nullptr);
		clearGlass();
	}
	m_Base = m_Pixels;
	return true;
}

/*
----------------------------------------
   MIRRORS
----------------------------------------
*/

static bool isSky(unsigned int color)
{
	const unsigned int c = palette[color & 255];
	const int r = c >> 16, g = (c >> 8) & 255, b = c & 255;
	return b >= 200 && g >= 150 && b >= g && g >= r + 20;
}

/*
The files don't tell where the mirrors are, but all of them show a painted sky. There are two kinds:
- One that hangs in the window. Everything around it is transparent, so its shape is known, and the
  glass is what remains without the frame.
- Mirrors that are a part of the dashboard. The colors of the frame are the ones above the sky.
  Everything that can be reached from the sky without crossing them is glass.
*/
void CStuntsCockpit::findMirrors(const SBitmap &bitmap, const SBitmap *mask)
{
	const int w = bitmap.width, h = bitmap.height;
	const int minWidth = 16, maxWidth = 130, minHeight = 8, maxHeight = 60; //of a mirror
	const int frame = 3; //pixels
	if(mask != nullptr && mask->pixels.size() != bitmap.pixels.size()) mask = nullptr;
	auto pos = [w](int x, int y) { return size_t(y) * w + x; };
	auto isVisible = [&](int x, int y)
	{ return x >= 0 && y >= 0 && x < w && y < h && (mask == nullptr || mask->pixels[pos(x, y)] != TRANSPARENT); };

	//All pixels that can be reached; empty if these are too many for a mirror
	auto fill = [&](int startX, int startY, auto isAllowed)
	{
		std::vector<bool> found(bitmap.pixels.size(), false);
		std::vector<SPoint> todo = {{startX, startY}};
		found[pos(startX, startY)] = true;
		SPoint low = todo[0], high = todo[0];
		for(size_t i = 0; i < todo.size(); i++)
		{
			const SPoint p = todo[i];
			low = {std::min(low.x, p.x), std::min(low.y, p.y)};
			high = {std::max(high.x, p.x), std::max(high.y, p.y)};
			if(high.x - low.x >= maxWidth || high.y - low.y >= maxHeight) return std::vector<SPoint>();
			for(const SPoint &n : {SPoint{p.x - 1, p.y}, SPoint{p.x + 1, p.y}, SPoint{p.x, p.y - 1}, SPoint{p.x, p.y + 1}})
			{
				if(!isVisible(n.x, n.y) || found[pos(n.x, n.y)] || !isAllowed(n.x, n.y)) continue;
				found[pos(n.x, n.y)] = true;
				todo.push_back(n);
			}
		}
		return todo;
	};

	std::vector<bool> done(bitmap.pixels.size(), false);
	for(int y = 0; y < h; y++)
		for(int x = 0; x < w; x++)
		{
			if(done[pos(x, y)] || !isVisible(x, y) || !isSky(bitmap.pixels[pos(x, y)])) continue;
			const std::vector<SPoint> sky = fill(x, y, [&](int px, int py) { return isSky(bitmap.pixels[pos(px, py)]); });
			int left = w, right = 0;
			for(const SPoint &p : sky)
			{
				done[pos(p.x, p.y)] = true;
				left = std::min(left, p.x);
				right = std::max(right, p.x);
			}
			done[pos(x, y)] = true;
			if(right - left + 1 < minWidth || int(sky.size()) < 2 * (right - left + 1)) continue;

			//The first and last pixel of every row
			std::map<int, SPoint> rows;
			auto add = [&rows](int px, int py)
			{
				auto i = rows.emplace(py, SPoint{px, px}).first;
				i->second = {std::min(i->second.x, px), std::max(i->second.y, px)};
			};
			if(mask != nullptr)
			{
				//y is the first row of the glass; what is above it can be connected to the roof
				const std::vector<SPoint> shape = fill(x, y, [&](int, int py) { return py >= y; });
				//At the edge of the screen the frame is thinner
				for(const SPoint &p : shape)
					if(isVisible(p.x - (bitmap.x + p.x == frame - 1 ? frame - 1 : frame), p.y) && isVisible(p.x + (bitmap.x + p.x == eWidth - frame ? frame - 1 : frame), p.y) && isVisible(p.x, p.y + frame - 1)) add(p.x, p.y);
			}
			else
			{
				bool isFrame[256] = {};
				for(const SPoint &p : sky)
				{
					if(p.y > 0 && isSky(bitmap.pixels[pos(p.x, p.y - 1)])) continue;
					for(int i = 1; i <= frame && p.y - i >= 0; i++) isFrame[bitmap.pixels[pos(p.x, p.y - i)]] = true;
				}
				for(const SPoint &p : fill(x, y, [&](int px, int py) { return !isFrame[bitmap.pixels[pos(px, py)]]; })) add(p.x, p.y);
			}
			if(int(rows.size()) < minHeight) continue;

			SMirror m = {w, rows.begin()->first, 0, int(rows.size()), 0, {}};
			for(const auto &row : rows)
			{
				m.x = std::min(m.x, row.second.x);
				m.w = std::max(m.w, row.second.y);
				m.rows.push_back({eBorder + bitmap.x + row.second.x, eBorder + bitmap.x + row.second.y});
				for(int i = row.second.x; i <= row.second.y; i++)
				{
					done[pos(i, row.first)] = true;
					m_Glass.push_back({bitmap.x + i, bitmap.y + row.first, bitmap.pixels[pos(i, row.first)]});
				}
			}
			m.w += 1 - m.x;
			m.x += bitmap.x;
			m.y += bitmap.y;
			if(mask == nullptr) m.side = 2 * m.x + m.w < eWidth ? -1 : 1;
			m.x += eBorder;
			m_Mirrors.push_back(m);
		}
}

//Only where the painted mirror is visible, so the steering wheel can be in front of it
void CStuntsCockpit::clearGlass()
{
	for(const SGlass &g : m_Glass)
	{
		if(g.x < 0 || g.y < 0 || g.x >= eWidth || g.y >= eHeight) continue;
		unsigned char *p = &m_Pixels[4 * (size_t(g.y) * eFullWidth + eBorder + g.x)];
		const unsigned int c = palette[g.color & 255];
		if(p[0] == (c >> 16) && p[1] == ((c >> 8) & 0xff) && p[2] == (c & 0xff)) memset(p, 0, 4);
	}
}

//The dashboard and the roof go on, but not a mirror in the middle of the window
void CStuntsCockpit::makeBorders()
{
	const int number = 6; //pixels for the color
	for(int side : {0, 1})
	{
		const int edge = side == 0 ? eBorder : eBorder + eWidth - 1, step = side == 0 ? 1 : -1;
		auto extend = [&](int y, int from)
		{
			const size_t row = size_t(from) * eFullWidth, to = size_t(y) * eFullWidth;
			if(m_Pixels[4 * (row + edge) + 3] == 0) return false;
			int sum[3] = {0, 0, 0}, n = 0;
			for(int i = 0; i < number; i++)
			{
				const unsigned char *p = &m_Pixels[4 * (row + edge + step * i)];
				if(p[3] == 0) break;
				for(int c = 0; c < 3; c++) sum[c] += p[c];
				n++;
			}
			for(int i = 1; i <= eBorder; i++)
			{
				unsigned char *p = &m_Pixels[4 * (to + edge - step * i)];
				for(int c = 0; c < 3; c++) p[c] = sum[c] * (2 * eBorder - i) / (2 * eBorder * n); //darker to the outside
				p[3] = 255;
			}
			return true;
		};
		int y = eHeight - 1;
		while(y >= 0 && extend(y, y)) y--;
		int top = 0;
		while(top < y && extend(top, top)) top++;
		//A pillar at the edge of the window goes on behind it, down to the dashboard
		const int pillar = 50;
		if(top >= pillar)
			for(int i = top; i <= y; i++) extend(i, top - 1);
	}
}

/*
----------------------------------------
   DRAWING
----------------------------------------
*/

void CStuntsCockpit::setPixel(int x, int y, unsigned int color)
{
	if(x < 0 || y < 0 || x >= eWidth || y >= eHeight) return;
	unsigned char *p = &m_Pixels[4 * (size_t(y) * eFullWidth + eBorder + x)];
	const unsigned int c = palette[color & 255];
	p[0] = c >> 16;
	p[1] = (c >> 8) & 0xff;
	p[2] = c & 0xff;
	p[3] = 255;
}

void CStuntsCockpit::draw(const SBitmap *bitmap, int x, int y, const SBitmap *mask)
{
	if(bitmap == nullptr) return;
	if(mask != nullptr && mask->pixels.size() != bitmap->pixels.size()) mask = nullptr;
	for(int j = 0; j < bitmap->height; j++)
		for(int i = 0; i < bitmap->width; i++)
		{
			const size_t pos = size_t(j) * bitmap->width + i;
			if(mask == nullptr || mask->pixels[pos] != TRANSPARENT) setPixel(x + i, y + j, bitmap->pixels[pos]);
		}
}

void CStuntsCockpit::drawNeedle(const SMeter &meter, int number, const SPoint &pos)
{
	const SPoint hidden = {255, 255};
	if(meter.tips.empty()) return;
	const SPoint tip = meter.tips[std::clamp(number, 0, int(meter.tips.size()) - 1)];
	if(tip == hidden || (meter.center.x & 255) == 255) return;

	const int dx = tip.x - meter.center.x, dy = tip.y - meter.center.y, steps = std::max(std::abs(dx), std::abs(dy));
	if(steps > eWidth) return; //damaged
	for(int i = 0; i <= steps; i++)
		setPixel(pos.x + meter.center.x + (steps == 0 ? 0 : int(roundf(float(dx * i) / steps))),
			pos.y + meter.center.y + (steps == 0 ? 0 : int(roundf(float(dy * i) / steps))), 15);
}

//First out of the old gear, then to the side, and then into the new one
void CStuntsCockpit::moveKnob(int steps)
{
	const SPoint target = m_Gear > 0 ? m_Gears[std::min(m_Gear, int(m_Gears.size())) - 1] : SPoint{m_Gears[0].x, m_GearMiddle};
	auto approach = [](int &v, int to) { v += v < to ? 1 : -1; };
	for(int i = 0; i < steps && m_Knob != target; i++)
	{
		if(m_Knob.x == target.x) approach(m_Knob.y, target.y);
		else if(m_Knob.y != m_GearMiddle) approach(m_Knob.y, m_GearMiddle);
		else approach(m_Knob.x, target.x);
	}
}

bool CStuntsCockpit::update(const SState &state)
{
	if(m_Base.empty()) return false;

	const float knobSpeed = 200.0, gearVisible = 1.0; //pixels per second; seconds
	const float passed = state.time - m_LastTime;
	if(m_Gear < 0 || passed < 0.0 || passed > 2.0) //a new race, or a jump
	{
		m_Gear = state.gear;
		m_GearTime = state.time - 100.0;
		m_LastTime = state.time;
		moveKnob(100000);
	}
	else if(knobSpeed * passed >= 1.0)
	{
		moveKnob(knobSpeed * passed);
		m_LastTime = state.time;
	}
	if(m_Gear != state.gear)
	{
		m_Gear = state.gear;
		m_GearTime = state.time;
	}
	const bool showGear = state.time - m_GearTime < gearVisible;

	auto limit = [](float v, float max) { return v > 0.0 ? int(v < max ? v : max) : 0; };
	const int steer = limit(fabsf(state.steer) * (m_Dots.size() - 1) + 0.5, m_Dots.size() - 1);
	const bool left = state.steer < 0.0;
	const int mph = limit(state.speed / MPH, 999), engine = limit(state.engine / (128.0 * RPM), 200);
	const int speed = m_Digits.empty() ? limit(state.speed / (2.5 * MPH), 200) : mph;
	const std::vector<int> shown = {left ? -steer : steer, speed, engine, showGear ? m_Knob.x : -1, showGear ? m_Knob.y : -1};
	if(shown == m_Shown) return false;
	m_Shown = shown;
	m_Pixels = m_Base;

	//The steering wheel has three positions
	const int turned = 8;
	const char *wheelName = "whl2", *coverName = nullptr, *maskName = nullptr;
	if(steer >= turned)
	{
		wheelName = left ? "whl1" : "whl3";
		coverName = left ? "ins1" : "ins3";
		maskName = left ? "inm1" : "inm3";
	}
	const SBitmap *wheel = get(wheelName), *instruments = get("ins2");
	if(wheel != nullptr) draw(wheel, wheel->x, wheel->y);
	clearGlass(); //the pictures of the wheel can contain mirrors too

	//The instruments, and what is in front of them
	const SPoint pos = {instruments->x, instruments->y};
	draw(instruments, pos.x, pos.y);
	if(m_Digits.empty()) drawNeedle(m_Speed, speed, pos);
	else
	{
		const CString text = CString().format("%3d", 10, mph);
		for(unsigned int i = 0; i < 3; i++)
			if(text[i] != ' ') draw(get(CString("dig") + text.mid(i, 1)), pos.x + m_Digits[i].x, pos.y + m_Digits[i].y);
	}
	drawNeedle(m_Engine, engine, pos);
	const SBitmap *cover = coverName != nullptr ? get(coverName) : nullptr;
	if(cover != nullptr) draw(cover, pos.x + cover->x, pos.y + cover->y, get(maskName));

	const SBitmap *dot = get("dot ");
	SPoint dotPos = m_Dots[steer];
	if(left) dotPos.x = 2 * m_Dots[0].x - dotPos.x;
	if(dot != nullptr && dotPos != SPoint{255, 255}) draw(dot, dotPos.x - dot->centerX, dotPos.y - dot->centerY, get("dota"));

	const SBitmap *box = get("gbox"), *knob = get("gnob");
	if(showGear && box != nullptr && knob != nullptr)
	{
		draw(box, box->x, box->y);
		draw(knob, box->x + m_Knob.x - knob->centerX, box->y + m_Knob.y - knob->centerY, get("gnab"));
	}
	return true;
}

/*
----------------------------------------
   FINER PIXELS
----------------------------------------
*/

//Every pixel becomes four. A corner gets the color of its neighbors, if both have the same
//one ("Scale2x" by Andrea Mazzoleni). There are no new colors, so it still looks like pixel art.
static void scaleUp(const std::vector<unsigned char> &source, int w, int h, std::vector<unsigned char> &target, int first, int last)
{
	auto get = [&](int x, int y)
	{
		uint32_t ret;
		memcpy(&ret, &source[4 * (size_t(std::clamp(y, 0, h - 1)) * w + std::clamp(x, 0, w - 1))], 4);
		return ret;
	};
	for(int y = first; y < last; y++)
		for(int x = 0; x < w; x++)
		{
			const uint32_t here = get(x, y), up = get(x, y - 1), down = get(x, y + 1), left = get(x - 1, y), right = get(x + 1, y);
			uint32_t p[4] = {here, here, here, here};
			if(up != down && left != right)
			{
				if(left == up) p[0] = left;
				if(right == up) p[1] = right;
				if(left == down) p[2] = left;
				if(right == down) p[3] = right;
			}
			memcpy(&target[8 * (size_t(2 * y) * w + x)], p, 8);
			memcpy(&target[8 * (size_t(2 * y + 1) * w + x)], p + 2, 8);
		}
}

const std::vector<unsigned char> &CStuntsCockpit::getFinePixels(int &first, int &last)
{
	first = 0;
	last = eHeight;
	if(m_FineSource.size() == m_Pixels.size())
	{
		const size_t row = 4 * size_t(eFullWidth);
		auto same = [&](int y) { return memcmp(&m_FineSource[row * y], &m_Pixels[row * y], row) == 0; };
		while(first < last && same(first)) first++;
		while(first < last && same(last - 1)) last--;
	}
	m_FineSource = m_Pixels;
	if(first == last)
	{
		first = last = 0;
		return m_Fine[1];
	}

	//The neighbors change too
	int w = eFullWidth, h = eHeight;
	const std::vector<unsigned char> *source = &m_Pixels;
	for(int i = 0; i < 2; i++)
	{
		first = std::max(0, first - 1);
		last = std::min(h, last + 1);
		m_Fine[i].resize(16 * size_t(w) * h);
		scaleUp(*source, w, h, m_Fine[i], first, last);
		source = &m_Fine[i];
		w *= 2;
		h *= 2;
		first *= 2;
		last *= 2;
	}
	return *source;
}
