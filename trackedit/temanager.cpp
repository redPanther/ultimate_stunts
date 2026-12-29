/***************************************************************************
                          temanager.cpp  -  The data manager for the track editor
                             -------------------
    begin                : ma mei 23 2005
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

#include "temanager.h"

#include "edittrack.h"
#include "lodtexture.h"
#include "graphobj.h"

class CTETexture : public CLODTexture
{
public:
	explicit CTETexture(CTEManager *manager) : CLODTexture(manager), m_Manager(manager) {}

protected:
	bool isWinter() const override { return m_Manager->isWinter(); }

private:
	const CTEManager *m_Manager;
};

CTEManager::CTEManager()
{
}
CTEManager::~CTEManager()
{
}

CDataObject *CTEManager::createObject(const CString &filename, const CParamList &plist, CDataObject::eDataType type)
{
	CDataObject *obj = CDataManager::createObject(filename, plist, type);
	if(obj != nullptr) return obj;

	if(type == CDataObject::eMaterial)
		return new CTETexture(this);

	if(type == CDataObject::eTileModel)
		return new CTETile(this);

	if(type == CDataObject::eBound)
		return new CGraphObj(this, CDataObject::eBound);

	if(type == CDataObject::eTrack)
		return new CEditTrack(this);

	return nullptr;
}

void CTEManager::setWinter(bool winter)
{
	if(winter == m_Winter) return;
	m_Winter = winter;

	//The tiles have the numbers of the textures in the graphics card, so they have to be loaded again too
	for(CDataObject::eDataType type : {CDataObject::eMaterial, CDataObject::eTileModel})
		for(CDataObject *o : getObjectArray(type))
		{
			const CString filename = o->getFilename();
			const CParamList plist = o->getParamList();
			o->unload();
			if(!o->load(filename, plist)) printf("Error: could not load %s again\n", filename.c_str());
		}
}

CString CTEManager::getTextureSubset(const CString &textureString)
{
	return loadFilesFromString(CDataObject::eMaterial, textureString);
}

void CTEManager::removeUnusedTextures()
{
	unsigned int numTextures = getNumObjects(CDataObject::eMaterial);
	if(numTextures == 0) return;

	std::vector<bool> isUsed(numTextures, false);

	std::vector<CDataObject *> tiles = getObjectArray(CDataObject::eTileModel);
	for(unsigned int i = 0; i < tiles.size(); i++)
	{
		const CParamList &plist = tiles[i]->getParamList();
		CString subset = plist.getValue("subset", ""); //the texture subset of this tile

		//Find out which textures are used by this tile
		while(!(subset.empty()))
		{
			int ID = 0;

			int pos = subset.inStr(' ');
			if(pos < 0)
			{
				ID = subset.toInt();
				subset = "";
			}
			else
			{
				ID = subset.mid(0, pos).toInt();
				subset = subset.mid(pos + 1);
			}

			isUsed[ID] = true;
		}
	}

	//Delete all these textures, from high to low to preserve later IDs in this loop
	for(int i = numTextures - 1; i >= 0; i--)
	{
		if(!isUsed[i])
			unloadObject(CDataObject::eMaterial, i);
	}

	//Now make the ID translation table
	int decrease = 0;
	std::vector<int> newID(numTextures, 0);
	for(unsigned int i = 0; i < numTextures; i++)
	{
		if(!isUsed[i]) decrease++;
		newID[i] = i - decrease;
	}

	//And translate all subset parameters
	for(unsigned int i = 0; i < tiles.size(); i++)
	{
		CParamList plist = tiles[i]->getParamList();

		for(unsigned int j = 0; j < plist.size(); j++)
			if(plist[j].name == "subset")
			{
				plist[j].value = CTrack::translateTextureIndices(plist[j].value, newID);
				break;
			}

		//Set new plist by completely reloading the object
		//This also makes sure that all internal pointers etc. are updated
		tiles[i]->load(tiles[i]->getFilename(), plist);
	}
}
