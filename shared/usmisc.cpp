/***************************************************************************
                          usmisc.cpp  -  Misc utility functions
                             -------------------
    begin                : wo feb 2 2005
    copyright            : (C) 2005 by CJP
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

#include "uswindows.h"

#include <cstdio>
#include <cstdlib>

#include "config.h"

//internationalisation:
#include "translate.h"

#include "SDL.h"

#ifndef _WIN32
#include <unistd.h>
#endif

#include "usmisc.h"
#include "usmacros.h"

#include "cstring.h"
#include "lconfig.h"
#include "filecontrol.h"
#include "cfile.h"

#ifdef __APPLE__
// dynamic data path location on OS X

#include <CoreFoundation/CoreFoundation.h>

bool setPathIfInBundle(CString &returnpath)
{
	char path[1024];

	CFBundleRef mainBundle = CFBundleGetMainBundle();
	assert(mainBundle);

	CFURLRef mainBundleURL = CFBundleCopyBundleURL(mainBundle);
	assert(mainBundleURL);

	CFStringRef cfStringRef =
		CFURLCopyFileSystemPath(mainBundleURL, kCFURLPOSIXPathStyle);
	assert(cfStringRef);

	CFStringGetCString(cfStringRef, path, 1024, kCFStringEncodingASCII);

	CFRelease(mainBundleURL);
	CFRelease(cfStringRef);

	CString contents = CString(path) + "/Contents/Resources";
	if(contents.find(".app") != std::string::npos)
	{
		// executable is inside an app bundle, use app bundle-relative paths
		returnpath = contents;
		return true;
	}
	else
	{
		// executable is installed Unix-style, use default paths
		return false;
	}
}
#endif


//The folder that contains the settings and the results of the player
static CString getHomeDir()
{
#ifdef _WIN32
	const char *home = getenv("APPDATA");
#else
	const char *home = getenv("HOME");
#endif
	CString ret = home == nullptr ? "." : home;
	for(unsigned int i = 0; i < ret.length(); i++)
		if(ret[i] == '\\') ret[i] = '/';
	return ret;
}

//The folder with the program, with a slash at the end
static CString getProgramDir()
{
#ifdef _WIN32
	char path[MAX_PATH] = "";
	GetModuleFileNameA(nullptr, path, sizeof(path) - 1);
	CString ret = path;
	int end = 0;
	for(unsigned int i = 0; i < ret.length(); i++)
		if(ret[i] == '\\' || ret[i] == '/')
		{
			ret[i] = '/';
			end = i + 1;
		}
	return ret.mid(0, end);
#else
	char path[4096];
	ssize_t length = readlink("/proc/self/exe", path, sizeof(path) - 1);
	if(length <= 0) return "./";
	while(length > 0 && path[length - 1] != '/') length--;
	path[length] = '\0';
	return path;
#endif
}

CString expandDir(const CString &dir)
{
	if(dir == "") return dir;
	CString ret = dir;
	if(ret[ret.length() - 1] != '/') ret += '/';
	if(ret.mid(0, 2) == "~/") return getHomeDir() + ret.mid(1);
	const CString program = "@programdir/";
	if(ret.mid(0, program.length()) == program) return getProgramDir() + ret.mid(program.length());
	return ret;
}

bool copyConfiguration(CString &conffile)
{
	printf("File %s not found. Searching on alternative locations...\n", conffile.c_str());

	CString sysconfdir = SYSCONFDIR;
	printf("sysconfdir = %s\n", sysconfdir.c_str());

	std::vector<CString> locations;
	locations.push_back(sysconfdir + "/ultimatestunts.conf");
	locations.push_back("/etc/ultimatestunts.conf");
	locations.push_back("/usr/local/etc/ultimatestunts.conf");
	locations.push_back("./ultimatestunts.conf");
	locations.push_back(getProgramDir() + "ultimatestunts.conf");
	locations.push_back(getProgramDir() + DATA_FROM_PROGRAM "/ultimatestunts.conf");

#if defined(__APPLE__)
	// find config path dynamically
	CString osx_path;
	if(setPathIfInBundle(osx_path))
		locations.push_back(osx_path + "/etc/ultimatestunts.conf");
#endif

	CString sourceConffile;
	for(unsigned int i = 0; i < locations.size(); i++)
	{
		CString &loc = locations[i];

		printf("Trying %s...", loc.c_str());
		if(fileExists(loc))
		{
			printf("found\n");
			sourceConffile = loc;
			break;
		}
		else
		{
			printf("not found\n");
		}
	}

	if(sourceConffile == "")
	{
		printf("WARNING: no configuration file found!\n");
		return false;
	}

	printf("Copying %s to %s\n", sourceConffile.c_str(), conffile.c_str());
	if(!copyFile(sourceConffile, conffile))
	{
		printf("  copying FAILED! (maybe we don't have the right permissions)\n");
		return false;
	}

	return true;
}

//exceptions for the development environment:
bool inDevelopmentTree()
{
	return fileExists("./execselect.sh");
}

CFileControl *fctl = nullptr;

#ifdef _WIN32
//Programs with a window have no console: write the messages to a file
static void openLogFile()
{
	if(GetFileType(GetStdHandle(STD_OUTPUT_HANDLE)) != FILE_TYPE_UNKNOWN) return;

	char path[MAX_PATH] = "";
	GetModuleFileNameA(nullptr, path, sizeof(path) - 1);
	CString name = CString(path).mid(getProgramDir().length());
	CString dir = expandDir("~/.ultimatestunts/");
	if(!makeDir(dir)) return;
	CString file = dir + name.mid(0, name.length() - 4) + "-log.txt"; //without ".exe"
	if(freopen(file.c_str(), "w", stdout) == nullptr) return;
	setvbuf(stdout, nullptr, _IONBF, 0);
	if(freopen(file.c_str(), "a", stderr) != nullptr) setvbuf(stderr, nullptr, _IONBF, 0);
}
#endif

void shared_main(int argc, char *argv[])
{
	SDL_SetMainReady(); //we have our own main(), also on Windows
#ifdef _WIN32
	openLogFile();
#endif

	CString conffile;

	//First process some commandline arguments
	for(int i = 0; i < argc; i++)
	{
		CString arg = argv[i];

		if(arg == "--help")
		{
			printf(
				"Usage: %s [--help] [--conf=conffile] [SECTION:OPTION=VALUE]...\n"
				"Starts the Ultimate Stunts program %s\n"
				"\n"
				"  --help                Show this help and exit\n"
				"  --conf=conffile       Load settings from conffile\n"
				"  SECTION:OPTION=VALUE  Override a conffile setting (NYI!)\n"
				"\n",
				argv[0], argv[0]);
			exit(EXIT_SUCCESS);
		}

		if(arg.mid(0, 7) == "--conf=")
		{
			conffile = arg.mid(7);
		}
	}


	//Find the conf file location, if not given on commandline
	if(conffile == "")
	{
		//the default directory of the configuration file
		CString confdir;
#ifdef UNIX_TREE
		confdir = expandDir("~/.ultimatestunts/");
#else
		confdir = "./";
#endif

		if(inDevelopmentTree())
		{
			printf(
				"execselect.sh detected:\n"
				"  We are probably in the Ultimate Stunts SOURCE TREE\n"
				"EXECUTED FROM THE SOURCE TREE:\n"
				"  Using the conf file in the source tree\n");
			confdir = "./";
		}

		//make sure that the directory exists
		makeDir(confdir);

		//make sure that the conf file exists
		conffile = confdir + "ultimatestunts.conf";
		if(!fileExists(conffile))
			copyConfiguration(conffile);
	}

	printf("Using configuration file %s\n", conffile.c_str());

	theMainConfig = new CLConfig(argc, argv);
	if(!theMainConfig->setFilename(conffile))
	{
		printf("Error: could not read configuration file\n");
		//TODO: create a default one
	}

	update_shared_configuration();
}

void update_shared_configuration()
{
	//The data dir and the save dir
	CString DataDir, SaveDir;

	DataDir = expandDir(theMainConfig->getValue("files", "datadir"));
	SaveDir = expandDir(theMainConfig->getValue("files", "savedir"));

	//The game can have been moved since the configuration was written
	CString own = expandDir("@programdir/" DATA_FROM_PROGRAM);
	if(!fileExists(DataDir + "textures.dat") && fileExists(own + "textures.dat")) DataDir = own;

	if(inDevelopmentTree())
	{
		printf("EXECUTED FROM THE SOURCE TREE:\n  Using the data dirs in the source tree\n");
		DataDir = "./data/";
		SaveDir = "./saveddata/";
	}

#ifdef __APPLE__

	if(DataDir == "@appbundle/")
	{
		// find data path dynamically
		CString osx_path;
		if(setPathIfInBundle(osx_path))
		{
			DataDir = osx_path + "/data/";
		}
	}

#endif

	printf("DataDir is \"%s\"\n", DataDir.c_str());
	printf("SaveDir is \"%s\"\n", SaveDir.c_str());
	if(fctl == nullptr) fctl = new CFileControl; //TODO: find a way to delete this object
	fctl->setDataDir(DataDir);
	fctl->setSaveDir(SaveDir);

	printf("Enabling localisation\n");

	setLanguage(theMainConfig->getValue("user_interface", "language"), getAbsDir(DataDir) + "lang");
	printf("Language: %s\n", getCurrentLanguage().c_str());
}

vector<CString> getCredits()
{
#include "credits.h"
}
