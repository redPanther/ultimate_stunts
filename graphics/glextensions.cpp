/***************************************************************************
                          glextensions.cpp  -  Interface to various openGL extensions
                             -------------------
    begin                : do feb 3 2005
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

#include <cstdio>
#include <cstring>

#include "SDL.h"

#include "lconfig.h"
#include "debug.h"
#include "glextensions.h"

bool _GLExtensionsScanned = false;

bool CGLExtensions::hasCompiledVertexArray;
PFNGLLOCKARRAYSEXTPROC CGLExtensions::glLockArrays;
PFNGLUNLOCKARRAYSEXTPROC CGLExtensions::glUnlockArrays;

PFNGLBLENDCOLORPROC CGLExtensions::glBlendColor;

bool CGLExtensions::hasShaders;
PFNGLCREATESHADERPROC CGLExtensions::glCreateShader;
PFNGLSHADERSOURCEPROC CGLExtensions::glShaderSource;
PFNGLCOMPILESHADERPROC CGLExtensions::glCompileShader;
PFNGLGETSHADERIVPROC CGLExtensions::glGetShaderiv;
PFNGLGETSHADERINFOLOGPROC CGLExtensions::glGetShaderInfoLog;
PFNGLDELETESHADERPROC CGLExtensions::glDeleteShader;
PFNGLCREATEPROGRAMPROC CGLExtensions::glCreateProgram;
PFNGLATTACHSHADERPROC CGLExtensions::glAttachShader;
PFNGLLINKPROGRAMPROC CGLExtensions::glLinkProgram;
PFNGLGETPROGRAMIVPROC CGLExtensions::glGetProgramiv;
PFNGLGETPROGRAMINFOLOGPROC CGLExtensions::glGetProgramInfoLog;
PFNGLDELETEPROGRAMPROC CGLExtensions::glDeleteProgram;
PFNGLUSEPROGRAMPROC CGLExtensions::glUseProgram;
PFNGLGETUNIFORMLOCATIONPROC CGLExtensions::glGetUniformLocation;
PFNGLUNIFORM1IPROC CGLExtensions::glUniform1i;
PFNGLUNIFORM1FPROC CGLExtensions::glUniform1f;
PFNGLUNIFORM3FPROC CGLExtensions::glUniform3f;
PFNGLUNIFORM2FVPROC CGLExtensions::glUniform2fv;
PFNGLUNIFORMMATRIX4FVPROC CGLExtensions::glUniformMatrix4fv;
PFNGLACTIVETEXTUREPROC CGLExtensions::glActiveTexture;

bool CGLExtensions::hasFramebuffers;
PFNGLGENFRAMEBUFFERSPROC CGLExtensions::glGenFramebuffers;
PFNGLBINDFRAMEBUFFERPROC CGLExtensions::glBindFramebuffer;
PFNGLFRAMEBUFFERTEXTURE2DPROC CGLExtensions::glFramebufferTexture2D;
PFNGLCHECKFRAMEBUFFERSTATUSPROC CGLExtensions::glCheckFramebufferStatus;
PFNGLDELETEFRAMEBUFFERSPROC CGLExtensions::glDeleteFramebuffers;
PFNGLGENERATEMIPMAPPROC CGLExtensions::glGenerateMipmap;

bool CGLExtensions::hasVertexBuffers;
PFNGLGENBUFFERSPROC CGLExtensions::glGenBuffers;
PFNGLBINDBUFFERPROC CGLExtensions::glBindBuffer;
PFNGLBUFFERDATAPROC CGLExtensions::glBufferData;
PFNGLDELETEBUFFERSPROC CGLExtensions::glDeleteBuffers;

float CGLExtensions::maxAnisotropy = 1.0;

template <class T>
static bool load(T &function, const char *name)
{
	function = (T)SDL_GL_GetProcAddress(name);
	return function != nullptr;
}

void CGLExtensions::scan()
{
	//The driver can return addresses of functions that it doesn't support,
	//so the version has to be checked too.
	int major = 0, minor = 0;
	const char *version = (const char *)glGetString(GL_VERSION);
	if(version != nullptr) sscanf(version, "%d.%d", &major, &minor);

	load(glBlendColor, "glBlendColor");

	hasShaders = major >= 2;
	hasShaders = load(glCreateShader, "glCreateShader") && hasShaders;
	hasShaders = load(glShaderSource, "glShaderSource") && hasShaders;
	hasShaders = load(glCompileShader, "glCompileShader") && hasShaders;
	hasShaders = load(glGetShaderiv, "glGetShaderiv") && hasShaders;
	hasShaders = load(glGetShaderInfoLog, "glGetShaderInfoLog") && hasShaders;
	hasShaders = load(glDeleteShader, "glDeleteShader") && hasShaders;
	hasShaders = load(glCreateProgram, "glCreateProgram") && hasShaders;
	hasShaders = load(glAttachShader, "glAttachShader") && hasShaders;
	hasShaders = load(glLinkProgram, "glLinkProgram") && hasShaders;
	hasShaders = load(glGetProgramiv, "glGetProgramiv") && hasShaders;
	hasShaders = load(glGetProgramInfoLog, "glGetProgramInfoLog") && hasShaders;
	hasShaders = load(glDeleteProgram, "glDeleteProgram") && hasShaders;
	hasShaders = load(glUseProgram, "glUseProgram") && hasShaders;
	hasShaders = load(glGetUniformLocation, "glGetUniformLocation") && hasShaders;
	hasShaders = load(glUniform1i, "glUniform1i") && hasShaders;
	hasShaders = load(glUniform1f, "glUniform1f") && hasShaders;
	hasShaders = load(glUniform3f, "glUniform3f") && hasShaders;
	hasShaders = load(glUniform2fv, "glUniform2fv") && hasShaders;
	hasShaders = load(glUniformMatrix4fv, "glUniformMatrix4fv") && hasShaders;
	hasShaders = load(glActiveTexture, "glActiveTexture") && hasShaders;

	hasFramebuffers = major >= 3 || SDL_GL_ExtensionSupported("GL_ARB_framebuffer_object");
	hasFramebuffers = load(glGenFramebuffers, "glGenFramebuffers") && hasFramebuffers;
	hasFramebuffers = load(glBindFramebuffer, "glBindFramebuffer") && hasFramebuffers;
	hasFramebuffers = load(glFramebufferTexture2D, "glFramebufferTexture2D") && hasFramebuffers;
	hasFramebuffers = load(glCheckFramebufferStatus, "glCheckFramebufferStatus") && hasFramebuffers;
	hasFramebuffers = load(glDeleteFramebuffers, "glDeleteFramebuffers") && hasFramebuffers;
	hasFramebuffers = load(glGenerateMipmap, "glGenerateMipmap") && hasFramebuffers;

	hasVertexBuffers = major >= 2;
	hasVertexBuffers = load(glGenBuffers, "glGenBuffers") && hasVertexBuffers;
	hasVertexBuffers = load(glBindBuffer, "glBindBuffer") && hasVertexBuffers;
	hasVertexBuffers = load(glBufferData, "glBufferData") && hasVertexBuffers;
	hasVertexBuffers = load(glDeleteBuffers, "glDeleteBuffers") && hasVertexBuffers;

	if(SDL_GL_ExtensionSupported("GL_EXT_texture_filter_anisotropic"))
		glGetFloatv(GL_MAX_TEXTURE_MAX_ANISOTROPY_EXT, &maxAnisotropy);

	debugPrint("OpenGL %s: shaders %s, framebuffers %s, vertex buffers %s\n",
		version == nullptr ? "?" : version, hasShaders ? "yes" : "no",
		hasFramebuffers ? "yes" : "no", hasVertexBuffers ? "yes" : "no");
}

CGLExtensions::CGLExtensions()
{
	if(_GLExtensionsScanned) return; //the variables are already initialised

	/*
	const char *extensions = (const char *)glGetString(GL_EXTENSIONS);


	//GL_EXT_compiled_vertex_array:
	if(strstr(extensions, "GL_EXT_compiled_vertex_array") != nullptr)
		printf("Compiled vertex array extension found in extension string\n");
	*/

	glLockArrays = (PFNGLLOCKARRAYSEXTPROC)SDL_GL_GetProcAddress("glLockArraysEXT");
	glUnlockArrays = (PFNGLUNLOCKARRAYSEXTPROC)SDL_GL_GetProcAddress("glUnlockArraysEXT");
	if(glLockArrays == nullptr || glUnlockArrays == nullptr)
	{
		hasCompiledVertexArray = false;
		debugPrint("Compiled vertex array functions NOT found in openGL driver\n");
	}
	else
	{
		debugPrint("Compiled vertex array functions found in openGL driver\n");

		if(theMainConfig->getValue("graphics", "compiledvertexarray") == "false")
		{
			debugPrint("...NOT using it because this option is disabled\n");
			hasCompiledVertexArray = false;
		}
		else
		{
			debugPrint("..and we'll be using it!\n");
			hasCompiledVertexArray = true;
		}
	}

	scan();

	_GLExtensionsScanned = true;
}

CGLExtensions::~CGLExtensions()
{
}
