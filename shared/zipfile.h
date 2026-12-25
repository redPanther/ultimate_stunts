/***************************************************************************
                          zipfile.h  -  Reading and writing zip archives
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

#ifndef ZIPFILE_H
#define ZIPFILE_H

#include <vector>

#include "binbuffer.h"
#include "cstring.h"

struct SZipEntry
{
	CString name; //with folders, like in the archive
	CBinBuffer data;
};

//All files with this extension (lower case). Damaged, encrypted and larger ones are left out.
//An empty extension: all files. maxTotal: of all files together
std::vector<SZipEntry> readZip(const CBinBuffer &archive, const CString &extension, unsigned int maxSize,
	unsigned int maxTotal = 1u << 30);

CBinBuffer writeZip(const std::vector<SZipEntry> &entries);

#endif
