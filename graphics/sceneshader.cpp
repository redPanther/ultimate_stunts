/***************************************************************************
                          sceneshader.cpp  -  Per-pixel lighting and shadow maps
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
#include <cmath>

#include "glextensions.h"
#include "sceneshader.h"
#include "cstring.h"

//Half the size of the area that is covered by a shadow map, in m
static const float cascadeRadius[CSceneShader::NUM_CASCADES] = {30.0, 160.0};
//Objects that are this far away towards the light still throw a shadow
#define SHADOW_DEPTH 400.0

/*
GLSL 1.20 is the newest version that works together with the fixed OpenGL state
(gl_LightSource, gl_FrontMaterial etc.) on all drivers, including Mesa.
*/
static const char *sceneVertexShader = R"(#version 120
varying vec3 eyePos;
varying vec3 normal;
varying vec2 texCoord;
varying float damage;

uniform int numDents;
uniform vec3 dentPos[8];
uniform vec3 dentDir[8];
uniform vec3 dentSize[8]; //radius, depth

void main()
{
	vec4 vertex = gl_Vertex;
	vec3 n = gl_Normal;
	damage = 0.0;

	for(int i=0; i < 8; i++)
		if(i < numDents)
		{
			vec3 d = gl_Vertex.xyz - dentPos[i];
			float r = dentSize[i].x;
			float inside = max(1.0 - dot(d, d) / (r*r), 0.0);
			vec3 c = gl_Vertex.xyz;
			float crumple = 1.0 + 0.45 * sin(17.0*c.x + 9.0*c.y) * sin(13.0*c.z + 11.0*c.y);
			float depth = dentSize[i].y * crumple;

			vertex.xyz += depth * inside * inside * dentDir[i];
			//The change of the depth turns the normal
			n += 4.0 * depth * inside / (r*r) * dot(n, dentDir[i]) * d;
			n += 0.5 * inside * vec3(sin(31.0*c.y + 12.0*c.z), sin(29.0*c.z), sin(27.0*c.x + 14.0*c.y));
			damage = max(damage, inside * min(6.0 * dentSize[i].y, 1.0));
		}

	vec4 pos = gl_ModelViewMatrix * vertex;
	eyePos = pos.xyz;
	normal = gl_NormalMatrix * n;
	texCoord = gl_MultiTexCoord0.xy;
	gl_Position = gl_ModelViewProjectionMatrix * vertex;
}
)";

static const char *sceneFragmentShader = R"(#version 120
varying vec3 eyePos;
varying vec3 normal;
varying vec2 texCoord;
varying float damage;

uniform sampler2D tex;
uniform bool textured;
uniform bool reflection;
uniform bool skyReflection; //of a picture of the sky, and not of what is really around
uniform bool ghost;
uniform bool flatShading;

uniform vec3 worldUp; //in eye coordinates
uniform vec3 worldEast;
uniform float eyeHeight;
uniform int fogMode;  //0: off, 1: linear, 2: exp, 3: exp2

uniform int numLamps;
uniform vec3 lampPos[8]; //in eye coordinates
uniform vec3 lampDir[8];
uniform float wet;

uniform bool shadows;
uniform sampler2DShadow shadowMap0;
uniform sampler2DShadow shadowMap1;
uniform mat4 eyeToShadow[2];
uniform vec2 texelSize[2]; //x: in texture coordinates; y: in m

float softShadow(sampler2DShadow map, vec3 p, float texel)
{
	float sum = shadow2D(map, p).r;
	sum += shadow2D(map, p + vec3(-0.9, -0.4, 0.0) * texel).r;
	sum += shadow2D(map, p + vec3( 0.4, -0.9, 0.0) * texel).r;
	sum += shadow2D(map, p + vec3( 0.9,  0.4, 0.0) * texel).r;
	sum += shadow2D(map, p + vec3(-0.4,  0.9, 0.0) * texel).r;
	return sum / 5.0;
}

//How far we are from the edge of the map: 0 = at the edge or outside
float inside(vec3 p)
{
	vec3 d = min(p, 1.0 - p);
	return clamp(12.0 * min(d.x, min(d.y, 100.0 * d.z)), 0.0, 1.0);
}

float sunlight(vec3 n, float ndotl)
{
	if(!shadows) return 1.0;

	//Look up a point slightly above the surface, to avoid that it shadows itself
	float slope = 1.0 + 2.0 * (1.0 - ndotl);
	vec3 p0 = (eyeToShadow[0] * vec4(eyePos + n * slope * texelSize[0].y, 1.0)).xyz;
	vec3 p1 = (eyeToShadow[1] * vec4(eyePos + n * slope * texelSize[1].y, 1.0)).xyz;

	float w0 = inside(p0), w1 = inside(p1);
	float light = 1.0;
	if(w1 > 0.0 && w0 < 1.0) light = mix(1.0, softShadow(shadowMap1, p1, texelSize[1].x), w1);
	if(w0 > 0.0) light = mix(light, softShadow(shadowMap0, p0, texelSize[0].x), w0);
	return light;
}

vec3 lampLight(vec3 n)
{
	float sum = 0.0;
	for(int i=0; i < 8; i++)
		if(i < numLamps)
		{
			vec3 d = eyePos - lampPos[i];
			float dist = length(d);
			d /= max(dist, 0.01);
			float along = dot(d, lampDir[i]);
			float beam = 0.85 * smoothstep(0.975, 0.998, along) + 0.10 * smoothstep(0.80, 0.98, along);

			//The road is seen at a small angle, and would be too dark otherwise
			float angle = 0.35 + 0.65 * max(-dot(n, d), 0.0);
			sum += beam * angle / (1.0 + dist*dist / 1300.0);
		}
	//Many cars at one place don't make it brighter than daylight
	return 1.9 * (1.0 - exp(-1.1 * sum)) * vec3(1.0, 0.94, 0.80);
}

void main()
{
	vec3 n = normalize(normal);
	vec3 toEye = normalize(-eyePos);
	if(flatShading)
	{
		//The direction of the polygon itself
		vec3 face = cross(dFdx(eyePos), dFdy(eyePos));
		if(dot(face, toEye) < 0.0) face = -face;
		float size = length(face);
		if(size > 1e-12) n = face / size; //otherwise, the polygon is too small
	}
	vec4 color;

	if(reflection)
	{
		//Sphere map, as in GL_SPHERE_MAP
		vec3 r = reflect(-toEye, n);
		if(skyReflection && dot(n, worldUp) > 0.9)
		{
			//A sphere map has no picture of what is straight ahead, only lines that go out from there. That is what
			//water reflects most, so it uses the other half of the map, in the directions of the world.
			//Near the horizon, there are trees in the map, which are not at the shore.
			r = vec3(dot(r, worldEast), max(dot(r, worldUp), 0.1), abs(dot(r, cross(worldEast, worldUp))));
			r = normalize(r);
		}
		float m = 2.0 * sqrt(r.x*r.x + r.y*r.y + (r.z+1.0)*(r.z+1.0));
		color.rgb = texture2D(tex, r.xy / m + 0.5).rgb * gl_LightModel.ambient.rgb; //see CReflection::enable()

		//Surfaces reflect more when you look along them
		float fresnel = pow(1.0 - clamp(dot(n, toEye), 0.0, 1.0), 3.0);
		color.a = clamp(gl_FrontMaterial.diffuse.a * (0.7 + 1.3 * fresnel) * (1.0 - 0.8 * damage), 0.0, 1.0);
	}
	else
	{
		vec4 base = gl_FrontMaterial.diffuse;
		if(textured)
		{
			vec4 t = texture2D(tex, texCoord, flatShading ? -1.0 : 0.0); //sharp edges, also far away
			if(flatShading)
			{
				//Fine grids are half transparent from far away. Every second pixel is visible then, as in 1990
				float pattern = mod(floor(gl_FragCoord.x) + floor(gl_FragCoord.y), 2.0);
				if(t.a < 0.4 + 0.2 * pattern) discard;
				t.a = 1.0;

				//The grass of 1990: dark on the low land, light on hills and their slopes. See flattenSpecial()
				bool grass = distance(t.rgb, vec3(47.0, 93.0, 46.0) / 255.0) < 0.004;
				if(grass && eyeHeight + dot(eyePos, worldUp) > 0.3) t.rgb = vec3(0.60, 0.86, 0.56);
			}
			base *= t;
		}
		if(base.a < 0.02) discard;
		base.rgb *= 1.0 - 0.55 * damage; //scratched paint

		vec3 toLight = normalize(gl_LightSource[0].position.xyz);
		float ndotl = max(dot(n, toLight), 0.0);
		float sun = ndotl > 0.0 ? sunlight(n, ndotl) : 0.0;

		//More light comes from the sky than from the ground
		vec3 ambient = gl_LightModel.ambient.rgb + gl_LightSource[1].ambient.rgb;
		ambient *= 0.85 + 0.25 * dot(n, worldUp);

		float highlight = pow(max(dot(n, normalize(toLight + toEye)), 0.0), 60.0);

		//In 1990, no side was really dark
		float direct = flatShading ? 0.30 + 0.57 * ndotl : sun * ndotl;
		color.rgb = base.rgb * (ambient + direct * gl_LightSource[0].diffuse.rgb + lampLight(n) + gl_FrontMaterial.emission.rgb);
		if(!flatShading) color.rgb += 0.5 * sun * highlight * gl_FrontMaterial.specular.rgb * gl_LightSource[0].diffuse.rgb;
		color.a = base.a;

		if(wet > 0.0)
		{
			//A thin layer of water: darker, but it reflects the sky at small angles
			float level = wet * smoothstep(0.6, 0.95, dot(n, worldUp));
			float fresnel = pow(1.0 - clamp(dot(n, toEye), 0.0, 1.0), 4.0);
			color.rgb *= 1.0 - 0.3 * level;
			color.rgb = mix(color.rgb, 1.1 * gl_Fog.color.rgb, 0.6 * level * fresnel);
		}
		if(ghost) color.rgb = 0.35 * color.rgb + vec3(0.30, 0.45, 0.60) * (0.6 + 0.8 * dot(color.rgb, vec3(0.33)));
	}

	if(fogMode != 0)
	{
		float d = length(eyePos);
		float fog;
		if(fogMode == 1)
		{
			fog = clamp(d * gl_Fog.scale, 0.0, 1.0);
			fog *= fog; //keeps the surroundings clear
		}
		else
		{
			float x = d * gl_Fog.density;
			fog = 1.0 - exp(fogMode == 2 ? -x : -x*x);
		}
		//A reflection is drawn over something that already has fog
		if(reflection)
			color.a *= 1.0 - fog;
		else
			color.rgb = mix(color.rgb, gl_Fog.color.rgb, fog);
	}

	gl_FragColor = color;
}
)";

static const char *depthVertexShader = R"(#version 120
varying vec2 texCoord;

void main()
{
	texCoord = gl_MultiTexCoord0.xy;
	gl_Position = ftransform();
}
)";

static const char *depthFragmentShader = R"(#version 120
varying vec2 texCoord;
uniform sampler2D tex;
uniform bool textured;

void main()
{
	float alpha = gl_FrontMaterial.diffuse.a;
	if(textured) alpha *= texture2D(tex, texCoord).a;
	if(alpha < 0.5) discard; //glass, and the holes in fences and trees
	gl_FragColor = vec4(1.0);
}
)";

CSceneShader *CSceneShader::m_Active = nullptr;

CSceneShader::CSceneShader()
{
	m_Scene.id = m_Depth.id = 0;
	m_Current = nullptr;
	m_ShadowSize = 0;
	m_ShadowRadius = 0.0;
	for(unsigned int i = 0; i < NUM_CASCADES; i++)
	{
		m_ShadowTexture[i] = m_FrameBuffer[i] = 0;
		m_ShadowValid[i] = false;
	}
}

CSceneShader::~CSceneShader()
{
	CGLExtensions ext;
	if(!ext.hasShaders) return;

	if(m_Scene.id != 0) ext.glDeleteProgram(m_Scene.id);
	if(m_Depth.id != 0) ext.glDeleteProgram(m_Depth.id);
	if(m_ShadowSize > 0)
	{
		ext.glDeleteFramebuffers(NUM_CASCADES, m_FrameBuffer);
		glDeleteTextures(NUM_CASCADES, m_ShadowTexture);
	}
}

bool CSceneShader::init(unsigned int shadowMapSize)
{
	CGLExtensions ext;
	if(!ext.hasShaders) return false;

	if(!createProgram(m_Scene, sceneVertexShader, sceneFragmentShader)) return false;
	if(!createProgram(m_Depth, depthVertexShader, depthFragmentShader)) return false;

	m_LocEyeToShadow = ext.glGetUniformLocation(m_Scene.id, "eyeToShadow");
	m_LocTexelSize = ext.glGetUniformLocation(m_Scene.id, "texelSize");
	m_LocWorldUp = ext.glGetUniformLocation(m_Scene.id, "worldUp");
	m_LocWorldEast = ext.glGetUniformLocation(m_Scene.id, "worldEast");
	m_LocSkyReflection = ext.glGetUniformLocation(m_Scene.id, "skyReflection");
	m_LocEyeHeight = ext.glGetUniformLocation(m_Scene.id, "eyeHeight");
	m_LocFogMode = ext.glGetUniformLocation(m_Scene.id, "fogMode");
	m_LocNumLamps = ext.glGetUniformLocation(m_Scene.id, "numLamps");
	m_LocWet = ext.glGetUniformLocation(m_Scene.id, "wet");
	m_LocFlat = ext.glGetUniformLocation(m_Scene.id, "flatShading");
	for(int i = 0; i < MAX_LAMPS; i++)
	{
		m_LocLampPos[i] = ext.glGetUniformLocation(m_Scene.id, CString().format("lampPos[%d]", 40, i).c_str());
		m_LocLampDir[i] = ext.glGetUniformLocation(m_Scene.id, CString().format("lampDir[%d]", 40, i).c_str());
	}
	m_LocNumDents = ext.glGetUniformLocation(m_Scene.id, "numDents");
	for(int i = 0; i < MAX_DENTS; i++)
	{
		m_LocDentPos[i] = ext.glGetUniformLocation(m_Scene.id, CString().format("dentPos[%d]", 40, i).c_str());
		m_LocDentDir[i] = ext.glGetUniformLocation(m_Scene.id, CString().format("dentDir[%d]", 40, i).c_str());
		m_LocDentSize[i] = ext.glGetUniformLocation(m_Scene.id, CString().format("dentSize[%d]", 40, i).c_str());
	}
	m_LocGhost = ext.glGetUniformLocation(m_Scene.id, "ghost");
	m_LocShadows = ext.glGetUniformLocation(m_Scene.id, "shadows");

	//The texture units are always the same
	ext.glUseProgram(m_Scene.id);
	ext.glUniform1i(ext.glGetUniformLocation(m_Scene.id, "shadowMap0"), 1);
	ext.glUniform1i(ext.glGetUniformLocation(m_Scene.id, "shadowMap1"), 2);
	ext.glUseProgram(0);

	if(shadowMapSize > 4 && !createShadowMaps(shadowMapSize))
		printf("   Shadow maps are not supported\n");

	return true;
}

bool CSceneShader::createProgram(SProgram &program, const char *vertex, const char *fragment)
{
	CGLExtensions ext;
	program.id = compileProgram(vertex, fragment);
	if(program.id == 0) return false;

	program.textured = ext.glGetUniformLocation(program.id, "textured");
	program.reflection = ext.glGetUniformLocation(program.id, "reflection");
	return true;
}

GLuint CSceneShader::compileProgram(const char *vertex, const char *fragment)
{
	CGLExtensions ext;
	if(!ext.hasShaders) return 0;
	GLuint id = ext.glCreateProgram();

	const char *source[] = {vertex, fragment};
	const GLenum type[] = {GL_VERTEX_SHADER, GL_FRAGMENT_SHADER};
	char log[1024] = "";
	GLint ok = 0;

	for(unsigned int i = 0; i < 2; i++)
	{
		GLuint shader = ext.glCreateShader(type[i]);
		ext.glShaderSource(shader, 1, &(source[i]), nullptr);
		ext.glCompileShader(shader);
		ext.glGetShaderiv(shader, GL_COMPILE_STATUS, &ok);
		if(!ok)
		{
			ext.glGetShaderInfoLog(shader, sizeof(log), nullptr, log);
			printf("   Error in shader: %s\n", log);
		}
		ext.glAttachShader(id, shader);
		ext.glDeleteShader(shader); //as soon as the program is deleted
	}

	ext.glLinkProgram(id);
	ext.glGetProgramiv(id, GL_LINK_STATUS, &ok);
	if(!ok)
	{
		ext.glGetProgramInfoLog(id, sizeof(log), nullptr, log);
		printf("   Could not link shader: %s\n", log);
		ext.glDeleteProgram(id);
		return 0;
	}
	return id;
}

bool CSceneShader::createShadowMaps(unsigned int size)
{
	CGLExtensions ext;
	if(!ext.hasFramebuffers) return false;

	GLint maxSize = 0;
	glGetIntegerv(GL_MAX_TEXTURE_SIZE, &maxSize);
	if(size > (unsigned int)maxSize) size = maxSize;

	glGenTextures(NUM_CASCADES, m_ShadowTexture);
	ext.glGenFramebuffers(NUM_CASCADES, m_FrameBuffer);

	bool ok = true;
	for(unsigned int i = 0; i < NUM_CASCADES; i++)
	{
		glBindTexture(GL_TEXTURE_2D, m_ShadowTexture[i]);
		glTexImage2D(GL_TEXTURE_2D, 0, GL_DEPTH_COMPONENT24, size, size, 0,
			GL_DEPTH_COMPONENT, GL_UNSIGNED_INT, nullptr);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_COMPARE_MODE, GL_COMPARE_R_TO_TEXTURE);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_COMPARE_FUNC, GL_LEQUAL);
		glTexParameteri(GL_TEXTURE_2D, GL_DEPTH_TEXTURE_MODE, GL_LUMINANCE);

		ext.glBindFramebuffer(GL_FRAMEBUFFER, m_FrameBuffer[i]);
		ext.glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT,
			GL_TEXTURE_2D, m_ShadowTexture[i], 0);
		glDrawBuffer(GL_NONE); //only depth
		glReadBuffer(GL_NONE);
		if(ext.glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) ok = false;
	}
	ext.glBindFramebuffer(GL_FRAMEBUFFER, 0);
	glBindTexture(GL_TEXTURE_2D, 0);

	if(!ok)
	{
		ext.glDeleteFramebuffers(NUM_CASCADES, m_FrameBuffer);
		glDeleteTextures(NUM_CASCADES, m_ShadowTexture);
		return false;
	}

	m_ShadowSize = size;
	return true;
}

void CSceneShader::beginShadowMap(unsigned int cascade, const CCamera &camera, const CVector &lightDir)
{
	CGLExtensions ext;
	float radius = cascadeRadius[cascade];

	//Most of the area should be in front of the camera
	CVector forward = camera.getOrientation() * CVector(0, 0, -1);
	forward.y = 0.0;
	m_ShadowCenter = camera.getPosition() + 0.8 * radius * forward;
	m_ShadowRadius = radius;

	//The orientation of the map
	CVector dir = lightDir.normal();
	CVector side = dir.crossProduct(fabsf(dir.y) < 0.9 ? CVector(0, 1, 0) : CVector(1, 0, 0)).normal();
	CVector up = side.crossProduct(dir);

	//Move in steps of one texel, because otherwise the edges of shadows would flicker
	float texel = 2.0 * radius / m_ShadowSize;
	float x = texel * floorf(m_ShadowCenter.dotProduct(side) / texel);
	float y = texel * floorf(m_ShadowCenter.dotProduct(up) / texel);
	float z = m_ShadowCenter.dotProduct(dir);

	CVector *axis = m_ShadowAxis[cascade];
	float *offset = m_ShadowOffset[cascade];
	axis[0] = side / (2.0 * radius);
	axis[1] = up / (2.0 * radius);
	axis[2] = dir / (2.0 * SHADOW_DEPTH);
	offset[0] = 0.5 - x / (2.0 * radius);
	offset[1] = 0.5 - y / (2.0 * radius);
	offset[2] = 0.5 - z / (2.0 * SHADOW_DEPTH);

	GLfloat projection[16];
	for(unsigned int row = 0; row < 3; row++)
	{
		projection[row] = 2.0 * axis[row].x;
		projection[row + 4] = 2.0 * axis[row].y;
		projection[row + 8] = 2.0 * axis[row].z;
		projection[row + 12] = 2.0 * offset[row] - 1.0;
	}
	projection[3] = projection[7] = projection[11] = 0.0;
	projection[15] = 1.0;

	glGetIntegerv(GL_VIEWPORT, m_OldViewport);
	ext.glBindFramebuffer(GL_FRAMEBUFFER, m_FrameBuffer[cascade]);
	glViewport(0, 0, m_ShadowSize, m_ShadowSize);
	glClear(GL_DEPTH_BUFFER_BIT);
	m_ShadowValid[cascade] = true;

	glMatrixMode(GL_PROJECTION);
	glPushMatrix();
	glLoadMatrixf(projection);
	glMatrixMode(GL_MODELVIEW);
	glPushMatrix();
	glLoadIdentity();

	glPushAttrib(GL_ENABLE_BIT | GL_POLYGON_BIT | GL_DEPTH_BUFFER_BIT);
	glEnable(GL_DEPTH_TEST);
	glDepthMask(GL_TRUE);
	glDisable(GL_CULL_FACE); //some objects have only one side
	glEnable(GL_POLYGON_OFFSET_FILL);
	glPolygonOffset(1.5, 2.0);

	ext.glUseProgram(m_Depth.id);
	m_Active = this;
	m_Current = &m_Depth;
	setTextured(true);
}

void CSceneShader::endShadowMap()
{
	CGLExtensions ext;

	m_Active = nullptr;
	ext.glUseProgram(0);

	glPopAttrib();
	glMatrixMode(GL_PROJECTION);
	glPopMatrix();
	glMatrixMode(GL_MODELVIEW);
	glPopMatrix();

	ext.glBindFramebuffer(GL_FRAMEBUFFER, 0);
	glViewport(m_OldViewport[0], m_OldViewport[1], m_OldViewport[2], m_OldViewport[3]);
}

void CSceneShader::begin(const CCamera &camera)
{
	CGLExtensions ext;
	const CMatrix &orientation = camera.getOrientation();
	const CVector &position = camera.getPosition();

	ext.glUseProgram(m_Scene.id);
	m_Active = this;
	m_Current = &m_Scene;
	setTextured(true);
	setReflection(false);
	setGhost(false);
	setDents(std::vector<SDent>());

	//The camera axes in world coordinates
	CVector ex = orientation * CVector(1, 0, 0);
	CVector ey = orientation * CVector(0, 1, 0);
	CVector ez = orientation * CVector(0, 0, 1);
	ext.glUniform3f(m_LocWorldUp, ex.y, ey.y, ez.y);
	ext.glUniform3f(m_LocWorldEast, ex.x, ey.x, ez.x);
	ext.glUniform1f(m_LocEyeHeight, camera.getPosition().y);

	int numLamps = m_Lamps.size();
	if(numLamps > MAX_LAMPS) numLamps = MAX_LAMPS;
	for(int i = 0; i < numLamps; i++)
	{
		CVector pos = m_Lamps[i].position - position, dir = m_Lamps[i].direction;
		ext.glUniform3f(m_LocLampPos[i], pos.dotProduct(ex), pos.dotProduct(ey), pos.dotProduct(ez));
		ext.glUniform3f(m_LocLampDir[i], dir.dotProduct(ex), dir.dotProduct(ey), dir.dotProduct(ez));
	}
	ext.glUniform1i(m_LocNumLamps, numLamps);
	ext.glUniform1f(m_LocWet, m_Wetness);
	ext.glUniform1i(m_LocFlat, m_Flat);

	int fogMode = 0;
	if(glIsEnabled(GL_FOG))
	{
		GLint mode;
		glGetIntegerv(GL_FOG_MODE, &mode);
		fogMode = (mode == GL_LINEAR) ? 1 : ((mode == GL_EXP) ? 2 : 3);
	}
	ext.glUniform1i(m_LocFogMode, fogMode);

	bool shadows = m_ShadowSize > 0;
	for(unsigned int i = 0; i < NUM_CASCADES; i++)
		if(!m_ShadowValid[i]) shadows = false;
	ext.glUniform1i(m_LocShadows, shadows);
	if(!shadows) return;

	GLfloat matrix[NUM_CASCADES][16], texelSize[NUM_CASCADES][2];
	for(unsigned int i = 0; i < NUM_CASCADES; i++)
	{
		for(unsigned int row = 0; row < 3; row++)
		{
			const CVector &axis = m_ShadowAxis[i][row];
			matrix[i][row] = axis.dotProduct(ex);
			matrix[i][row + 4] = axis.dotProduct(ey);
			matrix[i][row + 8] = axis.dotProduct(ez);
			matrix[i][row + 12] = axis.dotProduct(position) + m_ShadowOffset[i][row];
		}
		matrix[i][3] = matrix[i][7] = matrix[i][11] = 0.0;
		matrix[i][15] = 1.0;
		texelSize[i][0] = 1.0 / m_ShadowSize;
		texelSize[i][1] = 2.0 * cascadeRadius[i] / m_ShadowSize;

		ext.glActiveTexture(GL_TEXTURE1 + i);
		glBindTexture(GL_TEXTURE_2D, m_ShadowTexture[i]);
	}
	ext.glActiveTexture(GL_TEXTURE0);
	ext.glUniformMatrix4fv(m_LocEyeToShadow, NUM_CASCADES, GL_FALSE, matrix[0]);
	ext.glUniform2fv(m_LocTexelSize, NUM_CASCADES, texelSize[0]);
}

void CSceneShader::end()
{
	CGLExtensions ext;
	m_Active = nullptr;
	ext.glUseProgram(0);
}

void CSceneShader::setTextured(bool textured)
{
	CGLExtensions ext;
	ext.glUniform1i(m_Current->textured, textured);
}

void CSceneShader::setGhost(bool ghost)
{
	CGLExtensions ext;
	ext.glUniform1i(m_LocGhost, ghost);
}

void CSceneShader::setDents(const std::vector<SDent> &dents)
{
	CGLExtensions ext;
	int number = dents.size();
	if(number > MAX_DENTS) number = MAX_DENTS;
	for(int i = 0; i < number; i++)
	{
		const SDent &d = dents[i];
		ext.glUniform3f(m_LocDentPos[i], d.position.x, d.position.y, d.position.z);
		ext.glUniform3f(m_LocDentDir[i], d.direction.x, d.direction.y, d.direction.z);
		ext.glUniform3f(m_LocDentSize[i], d.radius, d.depth, 0.0);
	}
	ext.glUniform1i(m_LocNumDents, number);
}

void CSceneShader::setReflection(bool reflection, bool ofSky)
{
	CGLExtensions ext;
	if(m_Current == &m_Scene) ext.glUniform1i(m_LocSkyReflection, ofSky);
	if(m_Current->reflection >= 0) ext.glUniform1i(m_Current->reflection, reflection);
}
