/***************************************************************************
                          zipfile.cpp  -  Reading and writing zip archives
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

#include <zlib.h>

#include "zipfile.h"

#define MAX_ENTRIES 20000

//Little endian; 0 outside of the archive
static unsigned int getNumber(const CBinBuffer &b, size_t pos, int bytes)
{
	if(pos + bytes > b.size()) return 0;
	unsigned int ret = 0;
	for(int i = bytes - 1; i >= 0; i--) ret = (ret << 8) | b[pos + i];
	return ret;
}

static bool unpack(const CBinBuffer &archive, size_t pos, unsigned int packedSize, int method, CBinBuffer &data)
{
	if(method == 0) //not compressed
	{
		if(packedSize != data.size()) return false;
		std::copy(archive.begin() + pos, archive.begin() + pos + packedSize, data.begin());
		return true;
	}
	if(method != 8) return false;

	z_stream stream = {};
	if(inflateInit2(&stream, -MAX_WBITS) != Z_OK) return false; //negative: without a header
	stream.next_in = const_cast<Bytef *>(archive.data() + pos);
	stream.avail_in = packedSize;
	stream.next_out = data.data();
	stream.avail_out = data.size();
	bool ok = inflate(&stream, Z_FINISH) == Z_STREAM_END && stream.total_out == data.size();
	inflateEnd(&stream);
	return ok;
}

std::vector<SZipEntry> readZip(const CBinBuffer &archive, const CString &extension, unsigned int maxSize,
	unsigned int maxTotal)
{
	std::vector<SZipEntry> ret;
	size_t total = 0;

	//The end of the table of contents is at the end of the file, but there can be a comment behind it
	const size_t endSize = 22, size = archive.size();
	if(size < endSize) return ret;
	size_t end = size - endSize;
	while(getNumber(archive, end, 4) != 0x06054b50)
	{
		if(end == 0 || size - end > endSize + 65535) return ret;
		end--;
	}

	unsigned int number = getNumber(archive, end + 10, 2);
	size_t pos = getNumber(archive, end + 16, 4);
	for(unsigned int i = 0; i < number && i < MAX_ENTRIES; i++)
	{
		if(pos + 46 > size || getNumber(archive, pos, 4) != 0x02014b50) break;
		const unsigned int flags = getNumber(archive, pos + 8, 2), method = getNumber(archive, pos + 10, 2),
						   checksum = getNumber(archive, pos + 16, 4), packedSize = getNumber(archive, pos + 20, 4),
						   dataSize = getNumber(archive, pos + 24, 4), nameLength = getNumber(archive, pos + 28, 2);
		const size_t local = getNumber(archive, pos + 42, 4), nameStart = pos + 46;
		pos = nameStart + nameLength + getNumber(archive, pos + 30, 2) + getNumber(archive, pos + 32, 2);
		if(pos > size) break;

		SZipEntry entry;
		for(unsigned int j = 0; j < nameLength; j++) entry.name += (char)archive[nameStart + j];
		CString lower = entry.name;
		if(extension != "" && lower.toLower().right(extension.length()) != extension) continue;
		if((flags & 1) != 0 || dataSize == 0 || dataSize > maxSize) continue;
		if(total + dataSize > maxTotal) break;

		if(getNumber(archive, local, 4) != 0x04034b50) continue;
		const size_t start = local + 30 + getNumber(archive, local + 26, 2) + getNumber(archive, local + 28, 2);
		if(start > size || packedSize > size - start) continue;

		entry.data.resize(dataSize);
		if(!unpack(archive, start, packedSize, method, entry.data)) continue;
		if(crc32(0, entry.data.data(), dataSize) != checksum) continue;
		total += dataSize;
		ret.push_back(entry);
	}
	return ret;
}

static void addNumber(CBinBuffer &b, unsigned int value, int bytes)
{
	for(int i = 0; i < bytes; i++) b.push_back(i < 4 ? (value >> (8 * i)) & 0xff : 0);
}

static void addBytes(CBinBuffer &b, const CBinBuffer &data)
{
	b.insert(b.end(), data.begin(), data.end());
}

CBinBuffer writeZip(const std::vector<SZipEntry> &entries)
{
	CBinBuffer ret, contents;
	for(const SZipEntry &e : entries)
	{
		z_stream stream = {};
		if(deflateInit2(&stream, 9, Z_DEFLATED, -MAX_WBITS, 8, Z_DEFAULT_STRATEGY) != Z_OK) return CBinBuffer();
		CBinBuffer packed;
		packed.resize(deflateBound(&stream, e.data.size()));
		stream.next_in = const_cast<Bytef *>(e.data.data());
		stream.avail_in = e.data.size();
		stream.next_out = packed.data();
		stream.avail_out = packed.size();
		deflate(&stream, Z_FINISH);
		packed.resize(stream.total_out);
		deflateEnd(&stream);

		CBinBuffer common, name; //in both headers
		addNumber(common, 20, 2); //version 2.0
		addNumber(common, 0, 2);
		addNumber(common, 8, 2); //deflate
		addNumber(common, 0, 2); //time
		addNumber(common, 0x21, 2); //1980-01-01
		addNumber(common, crc32(0, e.data.data(), e.data.size()), 4);
		addNumber(common, packed.size(), 4);
		addNumber(common, e.data.size(), 4);
		addNumber(common, e.name.length(), 2);
		addNumber(common, 0, 2);
		for(char c : e.name) name.push_back(c);

		const unsigned int start = ret.size();
		addNumber(ret, 0x04034b50, 4);
		addBytes(ret, common);
		addBytes(ret, name);
		addBytes(ret, packed);

		addNumber(contents, 0x02014b50, 4);
		addNumber(contents, 20, 2);
		addBytes(contents, common);
		addNumber(contents, 0, 10);
		addNumber(contents, start, 4);
		addBytes(contents, name);
	}
	const unsigned int start = ret.size();
	addBytes(ret, contents);
	addNumber(ret, 0x06054b50, 4);
	addNumber(ret, 0, 4);
	addNumber(ret, entries.size(), 2);
	addNumber(ret, entries.size(), 2);
	addNumber(ret, contents.size(), 4);
	addNumber(ret, start, 4);
	addNumber(ret, 0, 2);
	return ret;
}
