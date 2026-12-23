/***************************************************************************
                          stuntsfile.h  -  Resource files of the original Stunts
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

#ifndef STUNTSFILE_H
#define STUNTSFILE_H

#include <map>

#include "binbuffer.h"
#include "cstring.h"

//The formats are described on https://wiki.stunts.hu (Resource file format, Compression)

//Run-length and Huffman coding, in several passes. Empty if the data is damaged.
CBinBuffer unpackStuntsFile(const CBinBuffer &packed);

//Everything in a .res, .3sh, .pre or .p3s file, by its name of four characters.
//The parts go on until the end of the file, because their size is not stored.
std::map<CString, CBinBuffer> readStuntsFile(const CBinBuffer &file);

#endif
