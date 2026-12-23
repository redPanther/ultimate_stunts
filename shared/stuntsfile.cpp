/***************************************************************************
                          stuntsfile.cpp  -  Resource files of the original Stunts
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

#include "stuntsfile.h"

#define MAX_SIZE (1024 * 1024)

//Little endian; reading behind the end gives 0
class CReader
{
public:
	explicit CReader(const CBinBuffer &data, size_t pos = 0) : m_Data(data), m_Pos(pos) {}

	bool atEnd() const { return m_Pos >= m_Data.size(); }
	unsigned int get(int bytes = 1)
	{
		unsigned int ret = 0;
		for(int i = 0; i < bytes; i++, m_Pos++)
			if(m_Pos < m_Data.size()) ret |= (unsigned int)m_Data[m_Pos] << (8 * i);
		return ret;
	}

private:
	const CBinBuffer &m_Data;
	size_t m_Pos;
};

static bool unpackHuffman(CReader in, unsigned int size, CBinBuffer &out)
{
	const unsigned int first = in.get(), levels = first & 0x7f;
	const bool delta = (first & 0x80) != 0;
	if(levels == 0 || levels > 16) return false;

	unsigned int number[16] = {}, total = 0;
	for(unsigned int i = 0; i < levels; i++) total += number[i] = in.get();
	if(total > 256) return false;
	unsigned char alphabet[256] = {};
	for(unsigned int i = 0; i < total; i++) alphabet[i] = in.get();

	unsigned int byte = 0, bits = 0;
	unsigned char last = 0;
	while(out.size() < size)
	{
		//The codes of every length are consecutive numbers
		unsigned int code = 0, start = 0, index = 0, level = 0;
		for(;; level++)
		{
			if(level == levels) return false;
			if(bits == 0)
			{
				if(in.atEnd()) return false;
				byte = in.get();
				bits = 8;
			}
			code |= (byte >> --bits) & 1;
			if(code - start < number[level]) break;
			index += number[level];
			start = (start + number[level]) << 1;
			code <<= 1;
		}
		unsigned char value = alphabet[index + code - start];
		last = delta ? last + value : value;
		out.push_back(last);
	}
	return true;
}

static bool unpackRunLength(CReader in, unsigned int size, CBinBuffer &out)
{
	in.get(4); //the packed size
	const unsigned int first = in.get(), number = first & 0x7f;
	int escape[256];
	for(int &e : escape) e = -1;
	std::vector<unsigned char> codes;
	for(unsigned int i = 0; i < number; i++) codes.push_back(in.get());
	for(unsigned int i = 0; i < number; i++) escape[codes[i]] = i;

	CBinBuffer data;
	while(!in.atEnd()) data.push_back(in.get());

	//Repeated sequences: code, sequence, code, how often
	if((first & 0x80) == 0 && number > 1)
	{
		CBinBuffer longer;
		CReader sequences(data);
		while(!sequences.atEnd())
		{
			unsigned char c = sequences.get();
			if(c != codes[1])
			{
				longer.push_back(c);
				continue;
			}
			CBinBuffer sequence;
			while(!sequences.atEnd() && (c = sequences.get()) != codes[1]) sequence.push_back(c);
			unsigned int times = sequences.get();
			if(longer.size() + times * sequence.size() > MAX_SIZE) return false;
			for(unsigned int i = 0; i < times; i++) longer += sequence;
		}
		data = longer;
	}

	CReader runs(data);
	while(out.size() < size)
	{
		if(runs.atEnd()) return false;
		unsigned char c = runs.get();
		unsigned int times = 1;
		if(escape[c] >= 0)
		{
			times = escape[c] == 0 ? runs.get() : (escape[c] == 2 ? runs.get(2) : escape[c]);
			c = runs.get();
		}
		if(out.size() + times > size) return false;
		out.insert(out.end(), times, c);
	}
	return true;
}

CBinBuffer unpackStuntsFile(const CBinBuffer &packed)
{
	CBinBuffer data = packed;
	unsigned int passes = 1;
	if(packed.size() > 4 && (packed[0] & 0x80) != 0)
	{
		passes = packed[0] & 0x7f;
		data.erase(data.begin(), data.begin() + 4);
	}
	if(passes > 8) return CBinBuffer();

	for(unsigned int i = 0; i < passes; i++)
	{
		CReader in(data);
		const unsigned int type = in.get(), size = in.get(3);
		CBinBuffer out;
		if(size > MAX_SIZE) return CBinBuffer();
		bool ok = type == 1 ? unpackRunLength(in, size, out) : (type == 2 && unpackHuffman(in, size, out));
		if(!ok) return CBinBuffer();
		data = out;
	}
	return data;
}

std::map<CString, CBinBuffer> readStuntsFile(const CBinBuffer &file)
{
	std::map<CString, CBinBuffer> ret;
	if(file.size() < 6) return ret;
	CBinBuffer data = file;
	if(CReader(data).get(4) != data.size()) data = unpackStuntsFile(file);
	if(data.size() < 6) return ret;

	const unsigned int number = CReader(data, 4).get(2);
	const size_t start = 6 + 8 * size_t(number);
	if(start > data.size()) return ret;
	for(unsigned int i = 0; i < number; i++)
	{
		CString name;
		for(int j = 0; j < 4; j++)
			if(char c = data[6 + 4 * i + j]) name += c;
		const size_t pos = start + CReader(data, 6 + 4 * size_t(number) + 4 * i).get(4);
		if(pos >= data.size()) continue;
		CBinBuffer part;
		part.insert(part.end(), data.begin() + pos, data.end());
		ret[name] = part;
	}
	return ret;
}
