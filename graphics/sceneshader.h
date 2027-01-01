/***************************************************************************
                          sceneshader.h  -  Per-pixel lighting and shadow maps
 ***************************************************************************/

/***************************************************************************
 *                                                                         *
 *   This program is free software; you can redistribute it and/or modify  *
 *   it under the terms of the GNU General Public License as published by  *
 *   the Free Software Foundation; either version 2 of the License, or     *
 *   (at your option) any later version.                                   *
 *                                                                         *
 ***************************************************************************/

#ifndef SCENESHADER_H
#define SCENESHADER_H

#include "usgl.h"

#include <vector>

#include "vector.h"
#include "matrix.h"
#include "camera.h"

/*
Replaces the fixed OpenGL lighting for the 3D scene. Everything that is not
drawn between begin() and end() still uses the fixed pipeline.

The light, material and fog settings are taken from the OpenGL state, so the
drawing code can set these in the same way for both pipelines.

Usage per frame:
	for(i < NUM_CASCADES) {beginShadowMap(i, ...); draw all objects; endShadowMap();}
	begin(camera); draw all objects; end();
*/
class CSceneShader
{
public:
	CSceneShader();
	~CSceneShader();

	//False if the OpenGL driver can't do it. Requires an OpenGL context.
	bool init(unsigned int shadowMapSize);
	bool hasShadows() const { return m_ShadowSize > 0; }

	//The first shadow map is sharp and covers the surroundings of the camera,
	//the next one is coarser and covers more.
	enum
	{
		NUM_CASCADES = 2
	};
	void beginShadowMap(unsigned int cascade, const CCamera &camera, const CVector &lightDir);
	void endShadowMap();

	//The world-space area where objects can throw a shadow on the current map
	const CVector &getShadowCenter() const { return m_ShadowCenter; }
	float getShadowRadius() const { return m_ShadowRadius; }

	//Headlights of cars; at most MAX_LAMPS are used
	enum
	{
		MAX_LAMPS = 8 //two per car
	};
	struct SLamp
	{ CVector position, direction; };
	void setLamps(const std::vector<SLamp> &lamps) { m_Lamps = lamps; }

	//Surfaces shine when it rains
	void setWetness(float wetness) { m_Wetness = wetness; }

	//Every polygon has one color
	void setFlat(bool flat) { m_Flat = flat; }

	//The settings above are used by the next begin()
	void begin(const CCamera &camera);
	void end();

	//The shader that is in use now; NULL for the fixed pipeline
	static CSceneShader *getActive() { return m_Active; }
	bool isShadowMap() const { return m_Current == &m_Depth; }

	//To be called by the drawing code when a shader is active:
	void setTextured(bool textured);
	void setReflection(bool reflection, bool ofSky = false); //draw with a sphere map
	void setGhost(bool ghost); //pale colors

	//Deformation of the next objects, in their own coordinates
	enum
	{
		MAX_DENTS = 8
	};
	struct SDent
	{
		CVector position, direction; //direction: inwards
		float radius = 0.0, depth = 0.0;
	};
	void setDents(const std::vector<SDent> &dents);

	//Returns 0 if it fails
	static GLuint compileProgram(const char *vertex, const char *fragment);

private:
	static CSceneShader *m_Active;

	struct SProgram
	{
		GLuint id;
		GLint textured, reflection;
	};
	SProgram m_Scene{}, m_Depth{};
	SProgram *m_Current;

	GLint m_LocEyeToShadow = 0, m_LocTexelSize = 0, m_LocWorldUp = 0, m_LocWorldEast = 0, m_LocSkyReflection = 0, m_LocEyeHeight = 0, m_LocFogMode = 0, m_LocShadows = 0, m_LocGhost = 0, m_LocNumLamps = 0, m_LocWet = 0, m_LocFlat = 0;
	GLint m_LocLampPos[MAX_LAMPS], m_LocLampDir[MAX_LAMPS];
	std::vector<SLamp> m_Lamps;
	GLint m_LocNumDents = 0, m_LocDentPos[MAX_DENTS], m_LocDentDir[MAX_DENTS], m_LocDentSize[MAX_DENTS];
	float m_Wetness = 0.0;
	bool m_Flat = false;

	unsigned int m_ShadowSize;
	GLuint m_ShadowTexture[NUM_CASCADES], m_FrameBuffer[NUM_CASCADES];
	bool m_ShadowValid[NUM_CASCADES];

	//world coordinate -> texture coordinate: dot(axis, pos) + offset
	CVector m_ShadowAxis[NUM_CASCADES][3];
	float m_ShadowOffset[NUM_CASCADES][3];

	CVector m_ShadowCenter;
	float m_ShadowRadius;
	GLint m_OldViewport[4];

	bool createProgram(SProgram &program, const char *vertex, const char *fragment);
	bool createShadowMaps(unsigned int size);
};

#endif
