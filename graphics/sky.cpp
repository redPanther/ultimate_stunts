/***************************************************************************
                          sky.cpp  -  A sky with moving clouds, sun, moon and stars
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


#include <cmath>
#include <vector>

#include "sceneshader.h"
#include "sky.h"

static const char *skyVertexShader = R"(#version 120
varying vec3 direction;

void main()
{
	direction = gl_Vertex.xyz;
	gl_Position = ftransform();
}
)";

static const char *skyFragmentShader = R"(#version 120
varying vec3 direction;

uniform sampler2D noise;
uniform sampler2D picture;
uniform float usePicture;
uniform vec3 toSun;
uniform vec3 sunColor;
uniform vec3 zenith;
uniform vec3 horizon;
uniform vec3 sunGlow;     //color of the horizon below a low sun
uniform vec3 cloudLight;
uniform vec3 cloudShadow;
uniform vec3 params;      //x: time, y: night, z: cloud cover

float fbm(vec2 p)
{
	float sum = 0.0, weight = 0.5;
	mat2 turn = mat2(1.6, 1.2, -1.2, 1.6);
	for(int i=0; i < 5; i++)
	{
		sum += weight * texture2D(noise, p).r;
		p = turn * p + 0.37;
		weight *= 0.5;
	}
	return sum / 0.97;
}

float cumulus(vec2 p, float t)
{
	//Large areas with more and with less clouds
	float cover = 0.60 - 0.42 * params.z - 0.20 * texture2D(noise, p * 0.31 + 0.1).g;
	float n = fbm(p + 0.006 * texture2D(noise, p * 2.7 - t * 0.6).ba);

	//Round tops: the same noise, folded
	float puffs = 1.0 - abs(2.0 * texture2D(noise, p * 3.1 + t * 0.3).b - 1.0);
	puffs = 0.65 * puffs + 0.35 * (1.0 - abs(2.0 * texture2D(noise, p * 6.7 - t * 0.2).a - 1.0));
	return smoothstep(cover, cover + 0.17, n + 0.16 * (puffs - 0.5));
}

float hash(vec3 p)
{
	return fract(sin(dot(p, vec3(127.1, 311.7, 74.7))) * 43758.5453);
}

void main()
{
	vec3 d = normalize(direction);
	float h = max(d.y, 0.0);
	float cosSun = dot(d, toSun);
	float night = params.y;

	//The air: thick at the horizon, and brighter around the sun
	vec3 color = mix(horizon, zenith, 1.0 - exp(-3.8 * h));
	float near = max(cosSun, 0.0);
	color = mix(color, sunGlow, pow(near, 4.0) * exp(-5.0 * h) * 0.65);
	color += sunColor * (0.05 * pow(near, 8.0) + 0.25 * pow(near, 90.0)) * (1.0 - 0.8 * night);

	//Stars
	if(night > 0.0 && params.z < 0.9)
	{
		vec3 cell = floor(d * 170.0);
		vec3 offset = fract(d * 170.0) - 0.5;
		float size = smoothstep(0.42, 0.0, length(offset));
		float bright = hash(cell + 7.0);
		color += night * step(0.965, hash(cell)) * size * (0.15 + 1.1 * bright * bright * bright) *
			smoothstep(0.02, 0.16, h);
	}

	//The sun or the moon
	float disk = night > 0.5 ? smoothstep(0.99955, 0.99970, cosSun) : smoothstep(0.99985, 0.99996, cosSun);
	color += (1.0 - params.z) * disk * (night > 0.5 ? vec3(0.85, 0.88, 0.95) : 3.0 * sunColor);

	float t = params.x;
	if(d.y > 0.01 && usePicture > 0.5)
	{
		//Not as flat as the calculated clouds, so the ones at the horizon are higher.
		//The noise gives the large pixels of the picture finer edges.
		vec2 p = d.xz / (d.y + 0.35);
		vec2 c = p * 0.32 + vec2(t, 0.6 * t);
		vec4 cloud = texture2D(picture, c + 0.005 * (texture2D(noise, c * 5.0).ba - 0.5));
		cloud.rgb *= cloudLight;
		cloud.rgb += sunColor * pow(near, 12.0) * (1.0 - cloud.a) * 0.3 * (1.0 - 0.7 * night);
		cloud.rgb = mix(mix(horizon, sunGlow, 0.5 * pow(near, 4.0)), cloud.rgb, smoothstep(-0.05, 0.16, d.y));
		color = mix(color, cloud.rgb, cloud.a * smoothstep(0.015, 0.08, d.y));
	}
	else if(d.y > 0.01)
	{
		vec2 p = d.xz / (d.y + 0.10);

		//Thin high clouds, stretched by the wind
		vec2 q = p * vec2(0.022, 0.07) + vec2(t * 0.4, 0.0);
		float cirrus = smoothstep(0.48, 0.95, fbm(q + 0.02 * texture2D(noise, p * 0.04).rg));
		cirrus *= 0.40 * smoothstep(0.03, 0.30, d.y);
		color = mix(color, mix(cloudLight, sunColor, 0.3) * (1.0 - 0.3 * night), cirrus * (1.0 - 0.6 * night));

		//The lower ones. Less light reaches the places that have more cloud
		//in the direction of the sun
		vec2 c = p * 0.075 + vec2(t, 0.6 * t);
		float density = cumulus(c, t);
		if(density > 0.0)
		{
			vec2 step = normalize(toSun.xz + 0.001) * 0.007;
			float depth = 0.6 * cumulus(c + step, t) + 0.4 * cumulus(c + 2.5 * step, t);
			float light = exp(-1.9 * depth * density);
			vec3 cloud = mix(cloudShadow, cloudLight, light);

			//Thin edges in front of the sun shine
			cloud += sunColor * pow(near, 12.0) * (1.0 - density) * 0.4 * (1.0 - 0.7 * night);

			//Far away clouds disappear in the haze
			cloud = mix(mix(horizon, sunGlow, 0.5 * pow(near, 4.0)), cloud, smoothstep(0.0, 0.28, d.y));
			color = mix(color, cloud, density * smoothstep(0.015, 0.12, d.y) * 0.95);
		}
	}

	//Hides the steps between the 256 levels of the screen
	color += (hash(vec3(gl_FragCoord.xy, 1.0)) - 0.5) / 255.0;
	gl_FragColor = vec4(color, 1.0);
}
)";

CSky::CSky()
{
	m_Program = m_NoiseTexture = 0;
	m_Night = m_CloudCover = 0.0;
}

CSky::~CSky()
{
	CGLExtensions ext;
	if(m_Program != 0) ext.glDeleteProgram(m_Program);
	if(m_NoiseTexture != 0) glDeleteTextures(1, &m_NoiseTexture);
}

bool CSky::init()
{
	if(m_Program != 0) return true;

	CGLExtensions ext;
	if(!ext.hasShaders || !ext.hasFramebuffers) return false;

	m_Program = CSceneShader::compileProgram(skyVertexShader, skyFragmentShader);
	if(m_Program == 0) return false;

	createNoise();
	return true;
}

//Smooth random values that can be repeated without visible edges
void CSky::createNoise()
{
	CGLExtensions ext;
	const int size = 256, cells = 32;

	//The same clouds every time
	unsigned int seed = 12345;
	std::vector<float> grid(cells * cells * 4);
	for(unsigned int i = 0; i < grid.size(); i++)
	{
		seed = seed * 1103515245u + 12345u;
		grid[i] = ((seed >> 16) & 0x7FFF) / 32767.0;
	}

	std::vector<GLubyte> data(size * size * 4);
	for(int y = 0; y < size; y++)
		for(int x = 0; x < size; x++)
			for(int c = 0; c < 4; c++)
			{
				float fx = float(x) * cells / size, fy = float(y) * cells / size;
				int x0 = int(fx), y0 = int(fy);
				fx -= x0;
				fy -= y0;
				fx = fx * fx * fx * (fx * (6.0f * fx - 15.0f) + 10.0f);
				fy = fy * fy * fy * (fy * (6.0f * fy - 15.0f) + 10.0f);
				int x1 = (x0 + 1) % cells, y1 = (y0 + 1) % cells;
				float v =
					(1.0f - fy) * ((1.0f - fx) * grid[4 * (x0 + cells * y0) + c] + fx * grid[4 * (x1 + cells * y0) + c]) +
					fy * ((1.0f - fx) * grid[4 * (x0 + cells * y1) + c] + fx * grid[4 * (x1 + cells * y1) + c]);
				data[4 * (x + size * y) + c] = GLubyte(255.0f * v);
			}

	glGenTextures(1, &m_NoiseTexture);
	glBindTexture(GL_TEXTURE_2D, m_NoiseTexture);
	glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, size, size, 0, GL_RGBA, GL_UNSIGNED_BYTE, data.data());
	ext.glGenerateMipmap(GL_TEXTURE_2D);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
}

static CVector mix(const CVector &a, const CVector &b, float f)
{
	return (1.0 - f) * a + f * b;
}

void CSky::setEnvironment(const CVector &lightDir,
	const CVector &horizonColor, const CVector &fogColor, bool night, float cloudCover)
{
	m_ToSun = -lightDir.normal();
	m_Night = night ? 1.0 : 0.0;
	m_CloudCover = cloudCover;
	setColors(horizonColor);

	//Gray, and the same everywhere, below thick clouds
	float c = m_CloudCover;
	m_Horizon = mix(m_Horizon, fogColor, 0.9 * c);
	m_Zenith = mix(m_Zenith, 0.8 * fogColor, 0.8 * c);
	m_SunGlow = mix(m_SunGlow, m_Horizon, c);
	m_SunColor = (1.0 - 0.9 * c) * m_SunColor;
	m_CloudLight = mix(m_CloudLight, 1.25 * fogColor, 0.85 * c);
	m_CloudShadow = mix(m_CloudShadow, 0.62 * fogColor, 0.85 * c);
}

void CSky::setColors(const CVector &horizonColor)
{

	if(m_Night > 0.5)
	{
		m_SunColor = CVector(0.35, 0.40, 0.55);
		m_Zenith = CVector(0.012, 0.020, 0.055);
		m_Horizon = mix(CVector(0.07, 0.10, 0.19), horizonColor, 0.15);
		m_SunGlow = CVector(0.10, 0.13, 0.22);
		m_CloudLight = CVector(0.16, 0.19, 0.28);
		m_CloudShadow = CVector(0.025, 0.03, 0.055);
		return;
	}

	//0 = high sun, 1 = sunset
	float low = 1.0 - (m_ToSun.y - 0.1) / 0.5;
	if(low < 0.0) low = 0.0;
	if(low > 1.0) low = 1.0;

	m_SunColor = mix(CVector(1.0, 0.96, 0.88), CVector(1.0, 0.62, 0.30), low);
	m_Zenith = mix(CVector(0.10, 0.27, 0.60), CVector(0.11, 0.25, 0.54), low);
	m_Horizon = mix(CVector(0.62, 0.76, 0.90), CVector(0.68, 0.71, 0.77), low);
	m_SunGlow = mix(CVector(0.90, 0.92, 0.94), CVector(0.98, 0.66, 0.40), low);
	m_CloudLight = mix(CVector(1.0, 0.99, 0.97), CVector(1.0, 0.80, 0.62), low);
	m_CloudShadow = mix(CVector(0.54, 0.60, 0.70), CVector(0.44, 0.43, 0.52), low);

	//Respect a conspicuous color of the horizon that the track has chosen
	float max = horizonColor.x, min = horizonColor.x;
	const float others[] = {horizonColor.y, horizonColor.z};
	for(float c : others)
	{
		if(c > max) max = c;
		if(c < min) min = c;
	}
	float saturation = max > 0.0 ? (max - min) / max : 0.0;
	m_Horizon = mix(m_Horizon, horizonColor, 0.35 * saturation);
	m_SunGlow = mix(m_SunGlow, horizonColor, 0.3 * saturation);
}

void CSky::setUniform(const char *name, const CVector &v) const
{
	CGLExtensions ext;
	ext.glUniform3f(ext.glGetUniformLocation(m_Program, name), v.x, v.y, v.z);
}

void CSky::draw(float time) const
{
	CGLExtensions ext;
	ext.glUseProgram(m_Program);
	ext.glUniform1i(ext.glGetUniformLocation(m_Program, "noise"), 0);
	setUniform("toSun", m_ToSun);
	setUniform("sunColor", m_SunColor);
	setUniform("zenith", m_Zenith);
	setUniform("horizon", m_Horizon);
	setUniform("sunGlow", m_SunGlow);
	setUniform("cloudLight", m_CloudLight);
	setUniform("cloudShadow", m_CloudShadow);
	setUniform("params", CVector(0.0012 * time, m_Night, m_CloudCover));

	const bool usePicture = m_CloudPicture != 0 && m_CloudCover <= 0.0;
	ext.glUniform1i(ext.glGetUniformLocation(m_Program, "picture"), 1);
	ext.glUniform1f(ext.glGetUniformLocation(m_Program, "usePicture"), usePicture ? 1.0 : 0.0);
	if(usePicture)
	{
		ext.glActiveTexture(GL_TEXTURE1);
		glBindTexture(GL_TEXTURE_2D, m_CloudPicture);
		ext.glActiveTexture(GL_TEXTURE0);
	}
	glBindTexture(GL_TEXTURE_2D, m_NoiseTexture);

	//A box around the camera
	const float s = 20.0;
	static const float corners[4][2] = {{-1, -1}, {1, -1}, {1, 1}, {-1, 1}};
	glBegin(GL_QUADS);
	for(int i = 0; i < 4; i++) glVertex3f(s * corners[i][0], s, s * corners[i][1]);
	for(int i = 0; i < 4; i++) glVertex3f(s * corners[i][0], -s, s * corners[i][1]);
	for(int side = 0; side < 4; side++)
	{
		const float *a = corners[side], *b = corners[(side + 1) % 4];
		glVertex3f(s * a[0], -s, s * a[1]);
		glVertex3f(s * b[0], -s, s * b[1]);
		glVertex3f(s * b[0], s, s * b[1]);
		glVertex3f(s * a[0], s, s * a[1]);
	}
	glEnd();

	if(usePicture)
	{
		ext.glActiveTexture(GL_TEXTURE1);
		glBindTexture(GL_TEXTURE_2D, 0);
		ext.glActiveTexture(GL_TEXTURE0);
	}
	ext.glUseProgram(0);
}
