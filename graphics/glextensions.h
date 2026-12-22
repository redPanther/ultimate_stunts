/***************************************************************************
                          glextensions.h  -  Interface to various openGL extensions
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

#ifndef GLEXTENSIONS_H
#define GLEXTENSIONS_H

#ifdef HAVE_CONFIG_H
#include <config.h>
#endif

#include "usmacros.h"


#include "usgl.h"

#if defined(HAVE_GLEXT_H) && !defined(__APPLE__)

#include <GL/glext.h>

#else

//dirty hack on systems that don't have glext.h:

#ifdef __CYGWIN__
#define APIENTRY __attribute__((__stdcall__))
#else
#define APIENTRY
#endif

typedef void(APIENTRY *PFNGLLOCKARRAYSEXTPROC)(GLint, GLsizei);
typedef void(APIENTRY *PFNGLUNLOCKARRAYSEXTPROC)(void);

#undef APIENTRY

#endif

/**
  *@author CJP
  */

class CGLExtensions
{
public:
	CGLExtensions();
	~CGLExtensions();

	//GL_EXT_compiled_vertex_array
	static bool hasCompiledVertexArray;
	static PFNGLLOCKARRAYSEXTPROC glLockArrays;
	static PFNGLUNLOCKARRAYSEXTPROC glUnlockArrays;

	//Transparency with a constant (OpenGL 1.4); can be nullptr
	static PFNGLBLENDCOLORPROC glBlendColor;

	//Shaders (OpenGL 2.0)
	static bool hasShaders;
	static PFNGLCREATESHADERPROC glCreateShader;
	static PFNGLSHADERSOURCEPROC glShaderSource;
	static PFNGLCOMPILESHADERPROC glCompileShader;
	static PFNGLGETSHADERIVPROC glGetShaderiv;
	static PFNGLGETSHADERINFOLOGPROC glGetShaderInfoLog;
	static PFNGLDELETESHADERPROC glDeleteShader;
	static PFNGLCREATEPROGRAMPROC glCreateProgram;
	static PFNGLATTACHSHADERPROC glAttachShader;
	static PFNGLLINKPROGRAMPROC glLinkProgram;
	static PFNGLGETPROGRAMIVPROC glGetProgramiv;
	static PFNGLGETPROGRAMINFOLOGPROC glGetProgramInfoLog;
	static PFNGLDELETEPROGRAMPROC glDeleteProgram;
	static PFNGLUSEPROGRAMPROC glUseProgram;
	static PFNGLGETUNIFORMLOCATIONPROC glGetUniformLocation;
	static PFNGLUNIFORM1IPROC glUniform1i;
	static PFNGLUNIFORM1FPROC glUniform1f;
	static PFNGLUNIFORM3FPROC glUniform3f;
	static PFNGLUNIFORM2FVPROC glUniform2fv;
	static PFNGLUNIFORMMATRIX4FVPROC glUniformMatrix4fv;
	static PFNGLACTIVETEXTUREPROC glActiveTexture;

	//Framebuffer objects and mipmaps (OpenGL 3.0 or GL_ARB_framebuffer_object)
	static bool hasFramebuffers;
	static PFNGLGENFRAMEBUFFERSPROC glGenFramebuffers;
	static PFNGLBINDFRAMEBUFFERPROC glBindFramebuffer;
	static PFNGLFRAMEBUFFERTEXTURE2DPROC glFramebufferTexture2D;
	static PFNGLCHECKFRAMEBUFFERSTATUSPROC glCheckFramebufferStatus;
	static PFNGLDELETEFRAMEBUFFERSPROC glDeleteFramebuffers;
	static PFNGLGENERATEMIPMAPPROC glGenerateMipmap;

	//Vertex buffers (OpenGL 1.5)
	static bool hasVertexBuffers;
	static PFNGLGENBUFFERSPROC glGenBuffers;
	static PFNGLBINDBUFFERPROC glBindBuffer;
	static PFNGLBUFFERDATAPROC glBufferData;
	static PFNGLDELETEBUFFERSPROC glDeleteBuffers;

	//Anisotropic filtering; 1.0 = not supported
	static float maxAnisotropy;

private:
	void scan();
};

#endif
