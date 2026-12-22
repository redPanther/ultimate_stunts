/***************************************************************************
                          translate.cpp  -  Texts in the language of the player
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

#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <map>
#include <string>
#include <vector>

#include "translate.h"

struct SCatalog
{
	std::map<std::string, std::vector<std::string>> texts; //the second one is the plural
	bool pluralForZero = true; //"0 players"; not in French and Brazilian Portuguese
};

//These stay in memory, because the program can still have pointers to the texts
static std::map<std::string, SCatalog> catalogs;
static const SCatalog *current = nullptr;
static std::string currentLanguage = "en";

static std::string toLatin1(const std::string &utf8)
{
	std::string ret;
	for(unsigned int i = 0; i < utf8.size(); i++)
	{
		unsigned char c = utf8[i];
		if(c < 0x80)
		{
			ret += char(c);
			continue;
		}

		int extra = c >= 0xF0 ? 3 : (c >= 0xE0 ? 2 : 1);
		unsigned int code = c & (0x3F >> extra);
		for(; extra > 0 && i + 1 < utf8.size() && (utf8[i + 1] & 0xC0) == 0x80; extra--)
			code = (code << 6) | (utf8[++i] & 0x3F);

		if(code == 0x151) code = 0xF5; //Hungarian: the most similar letters that exist
		if(code == 0x150) code = 0xD5;
		if(code == 0x171) code = 0xFB;
		if(code == 0x170) code = 0xDB;
		if(code == 0x2013) code = '-';
		ret += code < 0x100 ? char(code) : '?';
	}
	return ret;
}

static bool load(const std::string &filename, SCatalog &catalog)
{
	FILE *file = fopen(filename.c_str(), "rb");
	if(file == nullptr) return false;
	std::string data;
	char buffer[4096];
	size_t n;
	while((n = fread(buffer, 1, sizeof(buffer), file)) > 0) data.append(buffer, n);
	fclose(file);

	bool bigEndian = false, ok = true;
	auto number = [&](size_t pos) -> uint32_t
	{
		if(pos + 4 > data.size())
		{
			ok = false;
			return 0;
		}
		uint32_t ret = 0;
		for(int i = 0; i < 4; i++)
			ret |= uint32_t((unsigned char)data[pos + i]) << (bigEndian ? 24 - 8 * i : 8 * i);
		return ret;
	};
	auto text = [&](size_t table, uint32_t index) -> std::string
	{
		size_t length = number(table + 8 * size_t(index)), pos = number(table + 8 * size_t(index) + 4);
		if(!ok || pos > data.size() || length > data.size() - pos)
		{
			ok = false;
			return "";
		}
		return data.substr(pos, length);
	};

	const uint32_t magic = 0x950412de;
	if(number(0) != magic)
	{
		bigEndian = true;
		if(number(0) != magic) return false;
	}
	uint32_t numTexts = number(8), originals = number(12), translations = number(16);
	bool utf8 = true;
	for(uint32_t i = 0; ok && i < numTexts; i++)
	{
		std::string original = text(originals, i), translation = text(translations, i);
		if(original.empty())
		{
			//The header is the first one
			utf8 = translation.find("UTF-8") != std::string::npos || translation.find("utf-8") != std::string::npos;
			catalog.pluralForZero = translation.find("n > 1") == std::string::npos && translation.find("n>1") == std::string::npos;
			continue;
		}
		if(utf8) translation = toLatin1(translation);

		//Several forms are separated by zeroes
		std::vector<std::string> &forms = catalog.texts[original.c_str()];
		for(size_t pos = 0; pos <= translation.size();)
		{
			size_t end = translation.find('\0', pos);
			if(end == std::string::npos) end = translation.size();
			forms.push_back(translation.substr(pos, end - pos));
			pos = end + 1;
		}
	}
	return ok;
}

static const std::vector<std::string> *find(const char *text)
{
	if(current == nullptr) return nullptr;
	auto i = current->texts.find(text);
	return i == current->texts.end() || i->second.empty() || i->second[0].empty() ? nullptr : &i->second;
}

const char *translate(const char *text)
{
	const std::vector<std::string> *forms = find(text);
	return forms == nullptr ? text : (*forms)[0].c_str();
}

const char *translatePlural(const char *one, const char *many, unsigned long number)
{
	const std::vector<std::string> *forms = find(one);
	if(forms == nullptr) return number == 1 ? one : many;
	bool plural = number > 1 || (number == 0 && current->pluralForZero);
	return (*forms)[plural && forms->size() > 1 ? 1 : 0].c_str();
}

//The order in which the operating system wants them
static std::vector<std::string> getSystemLanguages()
{
	std::vector<std::string> ret;
	const char *list = getenv("LANGUAGE"); //separated by colons
	std::string rest = list == nullptr ? "" : list;
	while(!rest.empty())
	{
		size_t end = rest.find(':');
		if(end != 0) ret.push_back(rest.substr(0, end));
		rest = end == std::string::npos ? "" : rest.substr(end + 1);
	}
	for(const char *variable : {"LC_ALL", "LC_MESSAGES", "LANG"})
	{
		const char *value = getenv(variable);
		if(value != nullptr && value[0] != 0)
		{
			ret.push_back(value);
			break;
		}
	}
	return ret;
}

void setLanguage(const CString &language, const CString &folder)
{
	std::vector<std::string> wanted;
	if(language == "" || language == "system")
		wanted = getSystemLanguages();
	else
		wanted.push_back(language.c_str());

	current = nullptr;
	currentLanguage = "en";
	for(std::string name : wanted)
	{
		name = name.substr(0, name.find_first_of(".@"));
		std::string shortName = name.substr(0, name.find('_'));
		if(shortName == "en" || shortName == "C" || shortName == "POSIX") return; //like the source code

		//Not every country has its own translation
		for(const std::string &dir : {name, shortName, std::string("fr_FR"), std::string("pt_BR")})
		{
			if(dir.substr(0, dir.find('_')) != shortName) continue;
			std::string file = std::string(folder.c_str()) + "/" + dir + "/LC_MESSAGES/ultimatestunts.mo";
			auto known = catalogs.find(file);
			if(known == catalogs.end())
			{
				SCatalog catalog;
				if(!load(file, catalog)) continue;
				known = catalogs.emplace(file, catalog).first;
			}
			current = &known->second;
			currentLanguage = shortName;
			return;
		}
	}
}

CString getCurrentLanguage()
{
	return currentLanguage.c_str();
}
