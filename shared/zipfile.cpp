/***************************************************************************
                          zipfile.cpp  -  Reading zip archives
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

#define MAX_ENTRIES 2000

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

std::vector<SZipEntry> readZip(const CBinBuffer &archive, const CString &extension, unsigned int maxSize)
{
	std::vector<SZipEntry> ret;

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
		if(lower.toLower().right(extension.length()) != extension) continue;
		if((flags & 1) != 0 || dataSize == 0 || dataSize > maxSize) continue;

		if(getNumber(archive, local, 4) != 0x04034b50) continue;
		const size_t start = local + 30 + getNumber(archive, local + 26, 2) + getNumber(archive, local + 28, 2);
		if(start > size || packedSize > size - start) continue;

		entry.data.resize(dataSize);
		if(!unpack(archive, start, packedSize, method, entry.data)) continue;
		if(crc32(0, entry.data.data(), dataSize) != checksum) continue;
		ret.push_back(entry);
	}
	return ret;
}
