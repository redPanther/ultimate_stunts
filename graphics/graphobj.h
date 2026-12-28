/***************************************************************************
                          graphobj.h  -  Graphics geometry object
                             -------------------
    begin                : Tue Apr 23 2002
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
#ifndef GRAPHOBJ_H
#define GRAPHOBJ_H

#include <vector>
namespace std
{
}
using namespace std;

#include "cstring.h"
#include "vector.h"
#include "dataobject.h"
#include "graphicsettings.h"
#include "reflection.h"
#include "lodtexture.h"

class CGraphObj : public CDataObject
{
public:
	CGraphObj(CDataManager *manager, eDataType type);
	~CGraphObj() override;

	bool load(const CString &filename, const CParamList &list) override;
	void unload() override;

	void draw(const SGraphicSettings *settings, CReflection *reflection,
		unsigned int lod, float t, bool useMaterials = true);

protected:
	//Rendering settings
	const SGraphicSettings *m_CurrentSettings = nullptr;
	CReflection *m_CurrentReflection = nullptr;
	unsigned int m_CurrentLOD = 0;
	float m_CurrentTime;
	bool m_UseMaterials = false;

	//Primitive data
	struct SPrimitive
	{
		unsigned int LODs = 0;

		unsigned int texture[4];
		CVector color[4];
		float opacity = 0.0, reflectance = 0.0, emissivity = 0.0;

		//Original position+normal, for animation purposes
		vector<CVector> originalPos, originalNor;

		void *vertex = nullptr;
		unsigned int vertexBuffer = 0, indexBuffer = 0; //0 = not used
		unsigned int numVertices = 0;

		void *index = nullptr;
		unsigned int numIndices = 0;

		//Animation
		struct
		{
			bool rotationEnabled = false;
			CVector rotationOrigin, rotationVelocity;
			bool textureEnabled = false;
			float texturePeriod = 0.0;
			vector<CLODTexture *> textures;
		} animation;
	};
	vector<SPrimitive> m_Primitives;

	void unloadPrimitive(SPrimitive &pr);

	//Draw one primitive:
	void drawPrimitive(const SPrimitive &pr);

	//returns false for fully transparent materials
	bool setMaterial(const SPrimitive &pr, bool forReflection = false);

	//Animates the primitives
	virtual void animate(float t);

	void animateWater(SPrimitive &pr, float t);
	float m_WaterLevel = 0.0;

	void animateRotation(SPrimitive &pr, float t);
	void animateTexture(SPrimitive &pr, float t);
};

#endif
