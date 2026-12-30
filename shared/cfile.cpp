/***************************************************************************
                          cfile.cpp  -  CJP's file class
                             -------------------
    begin                : Thu May 23 2002
    copyright            : (C) 2002 by CJP
    email                : cornware-cjp@users.sourceforge.net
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
#include <vector>
#include "cfile.h"
#include "debug.h"
#include <cstdio>
#include <cstdlib>
#include <dirent.h>
#include <sys/stat.h>
#ifdef _WIN32
#include <direct.h>
#include <io.h> //_chsize
#else
#include <unistd.h> //ftruncate
#endif

CFile::CFile(CString filename, bool write)
{
	CFile::open(filename, write);
}

CFile::CFile()
{
	fp = nullptr; //closed
}

CFile::~CFile()
{
	CFile::close();
}

bool CFile::open(CString filename, bool write)
{
	m_Filename = filename;
	m_Write = write;

	const char *fn = filename.c_str();

	if(write)
	{
		fp = fopen(fn, "wb");

		if(fp == nullptr)
		{
			printf("Error: could not write to %s\n", fn);
			return false;
		}
	}
	else
	{
		fp = fopen(fn, "rb");

		if(fp == nullptr)
		{
			printf("Error: could not read from %s\n", fn);
			return false;
		}
	}

	return true;
}

void CFile::close()
{
	if(fp == nullptr) return;
	fclose(fp);
	fp = nullptr;
}

void CFile::reopen()
{
	CFile::close();
	CFile::open(m_Filename, m_Write);
}

CString CFile::readl()
{
	if(fp == nullptr)
		return "\n";

	CString ret;
	ret = "";

	int c = 0; //!='\n' en !=EOF
	while((c != '\n' && c != EOF))
	{
		c = fgetc(fp);
		if(c == '\r') c = fgetc(fp); //MS-DOS format
		if(c != '\n' && c != EOF)
			ret += c;
	}

	if(c == EOF && ret.length() == 0)
		ret += '\n';

	return ret;
}

void CFile::writel(CString l)
{
	if(fp == nullptr) return;

	const char *c = l.c_str();
	fputs(c, fp);
	fputc('\n', fp);
}

CBinBuffer CFile::readBytes(unsigned int maxlen)
{
	if(fp == nullptr)
		return CBinBuffer();

	//A damaged file can ask for more than it has
	maxlen = std::min<unsigned long>(maxlen, std::max(0L, getSize() - ftell(fp)));
	std::vector<Uint8> buffer(maxlen);

	unsigned int size = fread(buffer.data(), 1, maxlen, fp);

	CBinBuffer ret;
	for(unsigned int i = 0; i < size; i++)
		ret += buffer[i];

	return ret;
}

bool CFile::cutOff(long position)
{
	if(fp == nullptr || !m_Write || position < 0 || fflush(fp) != 0) return false;
#ifdef _WIN32
	const bool ok = _chsize(_fileno(fp), position) == 0;
#else
	const bool ok = ftruncate(fileno(fp), position) == 0;
#endif
	return fseek(fp, position, SEEK_SET) == 0 && ok;
}

long CFile::getSize()
{
	if(fp == nullptr) return 0;
	long pos = ftell(fp);
	fseek(fp, 0, SEEK_END);
	long size = ftell(fp);
	fseek(fp, pos, SEEK_SET);
	return size;
}

void CFile::writeBytes(const CBinBuffer &b)
{
	if(fp == nullptr || b.empty()) return;

	fwrite(b.data(), 1, b.size(), fp);
}

bool fileExists(const CString &filename)
{
	//try to open it with fopen
	FILE *fp = fopen(filename.c_str(), "r");

	if(fp == nullptr) return false;

	fclose(fp);
	return true;
}

bool dirExists(const CString &dirname)
{
	DIR *theDir = opendir(dirname.c_str());

	if(theDir == nullptr) return false;

	closedir(theDir);
	return true;
}

std::vector<CString> getDirContents(const CString &dir, const CString &ext, bool sort)
{
	std::vector<CString> ret;

	DIR *dir1 = opendir(dir.c_str());

	if(dir1 == nullptr) return ret;

	while(true)
	{
		struct dirent *entry = readdir(dir1);
		if(entry == nullptr) break;

		CString entname = entry->d_name;
		CString ent_lcase = entname;
		ent_lcase.toLower();
		//file extension check:
		if(ext == "" || ent_lcase.right(ext.length()) == ext)
			//(ent_lcase.inStr(ext) >= 0 &&
			//ent_lcase.inStr(ext) == (int)(ent_lcase.length() - ext.length()) )
			//)
			ret.push_back(entname);
	}

	closedir(dir1);

	//Now sort
	if(sort && ret.size() > 1)
		for(unsigned int i = 0; i < ret.size() - 1; i++)
		{
			CString &item = ret[i];

			//Find earlier item
			for(unsigned int j = i + 1; j < ret.size(); j++)
			{
				CString &newitem = ret[j];
				if(newitem.compare(item) < 0)
				{
					//Swap if found
					item.swap(newitem);
				}
			}
		}

	return ret;
}

CString getAbsDir(const CString &dir)
{
	CString absdir;
	char absdirbuffer[4096];
#ifdef _WIN32
	if(_fullpath(absdirbuffer, dir.c_str(), sizeof(absdirbuffer)) != nullptr)
	{
		for(char *c = absdirbuffer; *c != 0; c++)
			if(*c == '\\') *c = '/';
#else
	if(realpath(dir.c_str(), absdirbuffer) != nullptr)
	{
#endif
		absdir = absdirbuffer;
		if(absdir[absdir.length() - 1] != '/') absdir += '/';
	}
	return absdir;
}

bool makeDir(const CString &dirname)
{
	//printf("makeDir(\"%s\");\n", dirname.c_str());
	if(!dirExists(dirname))
	{
		int i = 1;

		while(true)
		{
			int nextSlash = dirname.mid(i + 1).inStr('/');

			CString subdir;
			if(nextSlash < 0)
			{
				nextSlash = dirname.length() - 1;
				subdir = dirname;
			}
			else
			{
				nextSlash += i + 1;
				subdir = dirname.mid(0, nextSlash);
			}

			if(!dirExists(subdir))
			{
				debugPrint("Making dir %s\n", subdir.c_str());
#ifdef _WIN32
				_mkdir(subdir.c_str());
#else
				mkdir(subdir.c_str(), 00700);
#endif
			}

			i = nextSlash;
			if(i == int(dirname.length()) - 1) break;
		}
	}

	if(!dirExists(dirname)) return false;

	return true;
}

bool makeFile(const CString &filename)
{
	//find the last slash
	int pos = 0;
	while(true)
	{
		int nextSlash = filename.mid(pos + 1).inStr('/');
		if(nextSlash < 0) break;

		nextSlash += pos + 1;

		pos = nextSlash;
	}

	if(!makeDir(filename.mid(0, pos))) return false;

	FILE *fp = fopen(filename.c_str(), "w");
	if(fp == nullptr) return false;
	fclose(fp);

	return true;
}

bool copyFile(const CString &src, const CString &dest)
{
	FILE *fp1 = fopen(src.c_str(), "rb");
	if(fp1 == nullptr) return false;

	FILE *fp2 = fopen(dest.c_str(), "wb");
	if(fp2 == nullptr)
	{
		fclose(fp1);
		return false;
	}

	while(true)
	{
		int c = fgetc(fp1);
		if(c == EOF) break;
		fputc(c, fp2);
	}

	fclose(fp1);
	fclose(fp2);
	return true;
}
