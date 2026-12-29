/***************************************************************************
                          carimport.cpp  -  Making cars from files of the original Stunts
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

#include <algorithm>
#include <cctype>
#include <cmath>
#include <map>

#include "carimport.h"
#include "cfile.h"
#include "datafile.h"
#include "glbfile.h"
#include "pi.h"
#include "stuntscockpit.h"
#include "stuntsfile.h"
#include "zipfile.h"

#define MAX_FILE_SIZE (32 * 1024 * 1024)
#define MAX_PART_SIZE (1024 * 1024)
#define MAX_PACKED_CAR_SIZE (4 * 1024 * 1024)

/*
----------------------------------------
   FINDING THE FILES
----------------------------------------
*/

static CString withoutFolder(const CString &filename)
{
	int slash = -1;
	for(unsigned int i = 0; i < filename.length(); i++)
		if(filename[i] == '/' || filename[i] == '\\') slash = i;
	return filename.mid(slash + 1);
}

enum ePart
{
	eData,
	eShapes,
	eCockpit,
	eCockpitParts
};

//"" if it is another file
static CString getCarId(const CString &filename, ePart &part)
{
	CString name = withoutFolder(filename);
	name.toLower();
	if(name.length() < 5) return "";
	const CString extension = name.right(4), base = name.mid(0, name.length() - 4);
	CString id;
	if((extension == ".res" || extension == ".pre") && base.mid(0, 3) == "car")
	{
		part = eData;
		id = base.mid(3);
	}
	if((extension == ".3sh" || extension == ".p3s") && base.mid(0, 2) == "st")
	{
		part = eShapes;
		id = base.mid(2);
	}
	if((extension == ".vsh" || extension == ".pvs") && (base.mid(0, 4) == "stda" || base.mid(0, 4) == "stdb"))
	{
		part = base[3] == 'a' ? eCockpit : eCockpitParts;
		id = base.mid(4);
	}
	if(id.length() > 8) return "";
	for(unsigned int i = 0; i < id.length(); i++)
		if(!isalnum((unsigned char)id[i]) || (unsigned char)id[i] > 127) return "";
	return id;
}

std::vector<SStuntsCar> readStuntsCars(const CString &filename)
{
	std::map<CString, SStuntsCar> cars;
	std::map<std::pair<CString, ePart>, int> depths;
	auto add = [&cars, &depths](const CString &name, const CBinBuffer &content)
	{
		ePart part = eData;
		CString id = getCarId(name, part);
		if(id == "") return;

		//Some packs also contain older versions of a file, in folders such as SOURCE
		int depth = 0;
		for(unsigned int i = 0; i < name.length(); i++)
			if(name[i] == '/' || name[i] == '\\') depth++;
		auto known = depths.emplace(std::make_pair(id, part), depth);
		if(!known.second && known.first->second < depth) return;
		known.first->second = depth;

		SStuntsCar &car = cars[id];
		car.id = id;
		(part == eData ? car.data : part == eShapes ? car.shapes : part == eCockpit ? car.cockpit : car.cockpitParts) = content;
	};

	if(fileExists(filename))
	{
		CBinBuffer data = CFile(filename).readBytes(MAX_FILE_SIZE);
		if(data.size() > 2 && data[0] == 'P' && data[1] == 'K')
		{
			auto addZip = [&add](const CBinBuffer &archive)
			{
				for(const char *extension : {".res", ".pre", ".3sh", ".p3s", ".vsh", ".pvs"})
					for(const SZipEntry &entry : readZip(archive, extension, MAX_PART_SIZE, MAX_FILE_SIZE)) add(entry.name, entry.data);
			};
			//A pack can also contain the .zip files of the cars
			for(const SZipEntry &entry : readZip(data, ".zip", MAX_PACKED_CAR_SIZE, MAX_FILE_SIZE)) addZip(entry.data);
			addZip(data);
		}
		else
		{
			ePart part = eData;
			const CString id = getCarId(filename, part), name = withoutFolder(filename);
			CString folder = filename.mid(0, filename.length() - name.length());
			if(folder == "") folder = "./";
			if(id != "")
				for(const CString &other : getDirContents(folder))
					if(getCarId(other, part) == id) add(other, CFile(folder + other).readBytes(MAX_PART_SIZE));
		}
	}

	std::vector<SStuntsCar> ret;
	for(const auto &car : cars)
		if(!car.second.data.empty() && !car.second.shapes.empty()) ret.push_back(car.second);
	return ret;
}

/*
----------------------------------------
   THE MODEL
----------------------------------------
*/

#define SCALE 0.0023 //m; the cars get about the size of real ones

//The colors of the materials, from the program "stressed" by dstien (GPL)
static const unsigned int materialColors[] = {
	0x000000, 0x0000a8, 0x00a800, 0x00a8a8, 0xa80000, 0xa800a8, 0xa85400, 0xa8a8a8,
	0x545454, 0x5454fc, 0x54fc54, 0x54fcfc, 0xfc5454, 0xfc54fc, 0xfcfc54, 0xfcfcfc,
	0x246820, 0x5cfcfc, 0xfcfcfc, 0x484848, 0x383838, 0xfcfc54, 0x484848, 0x202020,
	0xfcfc54, 0x9c6438, 0xb48054, 0xcca080, 0xd8fcfc, 0x9cfcfc, 0x5cfcfc, 0xe4c4ac,
	0xc0906c, 0x9c6438, 0x9c9cfc, 0xfc4040, 0xfc7c7c, 0xfc40fc, 0x383838, 0x202020,
	0xc0c0c0, 0x00a8a8, 0x54fcfc, 0x545454, 0x000000, 0xa80000, 0xa80000, 0xfc5454,
	0x00007c, 0x0000a8, 0x0000d0, 0x0004fc, 0xb40000, 0xe40000, 0xfc2020, 0xfc4040,
	0x545454, 0x606060, 0x707070, 0x7c7c7c, 0xe4d800, 0xfcf420, 0xfcf85c, 0xfcfc9c,
	0x009c9c, 0x00cccc, 0x00e4e4, 0x40fcfc, 0x508400, 0x74b400, 0x90e400, 0xa0fc00,
	0x440070, 0x60009c, 0x8000cc, 0xa800fc, 0xb0b0b0, 0xc0c0c0, 0xcccccc, 0xdcdcdc,
	0x6c5800, 0x847400, 0xb4a400, 0xccc000, 0x700000, 0x840000, 0xb40000, 0xcc0000,
	0x000040, 0x280040, 0x340058, 0x500084, 0x383838, 0x484848, 0xcccccc, 0x74b400,
	0xfcfcfc, 0xa8a8a8, 0x9c6438, 0xc0602c, 0x0080d0, 0x84e084, 0x70c46c, 0x58a858,
	0x509c4c, 0x388034, 0xdcdcdc, 0xb0b0b0, 0x905410, 0x6c5800, 0x580000, 0x744008,
	0x700000, 0x80542c, 0x540054, 0xa400a4, 0xe000e4, 0xfc5cfc, 0xfcfcfc, 0x484848,
	0x2c2c2c, 0xfcfcfc, 0xb0b0b0, 0xfcf85c, 0xfcac54, 0xfc0000, 0x9c0000, 0xfc5454,
	0xdcdcdc,
};

static CVector getMaterialColor(unsigned int material)
{
	const unsigned int number = sizeof(materialColors) / sizeof(materialColors[0]);
	const unsigned int c = material < number ? materialColors[material] : 0;
	return CVector((c >> 16) / 255.0, ((c >> 8) & 0xff) / 255.0, (c & 0xff) / 255.0);
}

struct SShape
{
	enum
	{
		eLine = 2,
		eSphere = 11,
		eWheel = 12
	};
	struct SPart
	{
		int type, flags;
		std::vector<int> materials; //for every color of the car
		std::vector<CVector> points;
	};
	std::vector<SPart> parts;

	bool load(const CBinBuffer &data, float scale);
};

//In meters: x = right, y = up, -z = forward
bool SShape::load(const CBinBuffer &data, float scale)
{
	if(data.size() < 4) return false;
	const unsigned int numPoints = data[0], numParts = data[1], numColors = data[2];
	size_t pos = 4 + 6 * numPoints + 8 * numParts;
	if(numPoints == 0 || numParts == 0 || numColors == 0 || pos > data.size()) return false;

	std::vector<CVector> points;
	for(unsigned int i = 0; i < numPoints; i++)
	{
		auto get = [&](int n)
		{
			const size_t p = 4 + 6 * i + 2 * n;
			return float(int16_t(data[p] | (data[p + 1] << 8)));
		};
		points.push_back(scale * CVector(get(0), get(1), -get(2)));
	}

	for(unsigned int i = 0; i < numParts; i++)
	{
		if(pos + 2 + numColors > data.size()) return false;
		SPart part;
		part.type = data[pos];
		part.flags = data[pos + 1];
		pos += 2;
		for(unsigned int j = 0; j < numColors; j++) part.materials.push_back(data[pos++]);
		int number = part.type;
		if(part.type == eSphere) number = 2;
		else if(part.type == eWheel) number = 6;
		else if(part.type > eWheel) number = 0;
		if(pos + number > data.size()) return false;
		for(int j = 0; j < number; j++)
		{
			const unsigned int index = data[pos++];
			if(index >= numPoints) return false;
			part.points.push_back(points[index]);
		}
		parts.push_back(part);
	}
	return true;
}

//Collects triangles, and gives them normals
class CModelBuilder
{
public:
	struct SLook
	{
		CVector color;
		bool paint = false; //gets the color that the player has chosen
		float reflectance = 0.0, emissivity = 0.0;
		bool operator==(const SLook &l) const
		{ return color.x == l.color.x && color.y == l.color.y && color.z == l.color.z && paint == l.paint && reflectance == l.reflectance && emissivity == l.emissivity; }
	};

	void triangle(const SLook &look, const CVector &a, const CVector &b, const CVector &c)
	{
		CVector n = (b - a).crossProduct(c - a);
		if(n.abs() < 1e-7) return;
		m_Triangles.push_back({look, {a, b, c}, n});
	}

	void polygon(const SLook &look, const std::vector<CVector> &p)
	{
		for(unsigned int i = 2; i < p.size(); i++) triangle(look, p[0], p[i - 1], p[i]);
	}

	//One of the planes that are the shape for collisions
	void plane(CVector a, CVector b, CVector c, const CVector &inside)
	{
		if((b - a).crossProduct(c - a).dotProduct(inside - a) > 0.0) std::swap(b, c);
		m_Planes.push_back({a, b, c});
	}

	void save(const CString &filename) const;

private:
	struct STriangle
	{
		SLook look;
		CVector p[3], normal; //its length is twice the area
	};
	std::vector<STriangle> m_Triangles;
	std::vector<std::vector<CVector>> m_Planes;
};

void CModelBuilder::save(const CString &filename) const
{
	typedef std::vector<int> SKey;
	auto getKey = [](const CVector &p)
	{ return SKey{int(roundf(1000.0 * p.x)), int(roundf(1000.0 * p.y)), int(roundf(1000.0 * p.z))}; };
	std::map<SKey, std::vector<CVector>> around;
	for(const STriangle &t : m_Triangles)
		for(const CVector &p : t.p) around[getKey(p)].push_back(t.normal);

	CGLBFile file;
	auto addPrimitive = [&file](const CString &name, unsigned int lods) -> CGLBFile::SPrimitive &
	{
		file.m_Primitives.push_back(CGLBFile::SPrimitive());
		CGLBFile::SPrimitive &pr = file.m_Primitives.back();
		pr.Name = name;
		pr.material.Texture = -1;
		pr.material.LODs = lods;
		pr.material.ModulationColor = pr.material.ReplacementColor = CVector(1, 1, 1);
		pr.material.Opacity = 1.0;
		pr.material.Reflectance = pr.material.Emissivity = 0.0;
		pr.animation.AnimationFlags = 0;
		return pr;
	};

	std::vector<SLook> looks;
	for(const STriangle &t : m_Triangles)
		if(std::find(looks.begin(), looks.end(), t.look) == looks.end()) looks.push_back(t.look);
	for(const SLook &look : looks)
	{
		CGLBFile::SPrimitive &pr = addPrimitive(look.paint ? "Paint" : "Part", 15);
		pr.material.ModulationColor = pr.material.ReplacementColor = look.paint ? CVector(1, 1, 1) : look.color;
		pr.material.Opacity = look.paint ? 0.0 : 1.0;
		pr.material.Reflectance = look.reflectance;
		pr.material.Emissivity = look.emissivity;
		for(const STriangle &t : m_Triangles)
		{
			if(!(t.look == look)) continue;
			const CVector own = t.normal.normal();
			for(const CVector &p : t.p)
			{
				//Round shapes are smooth, but edges stay sharp
				CVector sum;
				for(const CVector &n : around[getKey(p)])
					if(n.normal().dotProduct(own) > 0.80) sum += n;
				CGLBFile::SVertex v;
				v.pos = p;
				v.nor = sum.abs() > 1e-9 ? sum.normal() : own;
				pr.index.push_back(pr.vertex.size());
				pr.vertex.push_back(v);
			}
		}
	}
	for(const std::vector<CVector> &plane : m_Planes)
	{
		CGLBFile::SPrimitive &pr = addPrimitive("Collision plane", 16);
		const CVector normal = (plane[1] - plane[0]).crossProduct(plane[2] - plane[0]).normal();
		for(const CVector &p : plane)
		{
			CGLBFile::SVertex v;
			v.pos = p;
			v.nor = normal;
			pr.index.push_back(pr.vertex.size());
			pr.vertex.push_back(v);
		}
	}
	file.save(filename);
}

//The outside is at the left (-x), like in the other cars
struct SAxle
{
	float radius = 0.0, width = 0.0;
	CVector position; //of the right wheel
	int material = 38;
	int number = 0;
	bool hidden = false;
};

static void saveWheel(const CString &filename, const SAxle &axle)
{
	const float radius = axle.radius, width = axle.width;
	const CVector color = getMaterialColor(axle.material);
	const int parts = 28, spokes = 5;
	const float w = 0.5 * width, rim = 0.66 * radius;
	CModelBuilder model;
	CModelBuilder::SLook rubber, metal, dark;
	rubber.color = 0.55 * color;
	metal.color = CVector(0.62, 0.64, 0.67);
	metal.reflectance = 0.4;
	dark.color = CVector(0.05, 0.05, 0.06);

	auto point = [](float x, float r, float angle)
	{ return CVector(x, r * sinf(angle), r * cosf(angle)); };
	auto ring = [&](const CModelBuilder::SLook &look, float x1, float r1, float x2, float r2)
	{
		for(int i = 0; i < parts; i++)
		{
			const float a = 2.0 * M_PI * i / parts, b = 2.0 * M_PI * (i + 1) / parts;
			model.polygon(look, {point(x1, r1, a), point(x2, r2, a), point(x2, r2, b), point(x1, r1, b)});
		}
	};
	if(axle.hidden)
	{
		//The physics needs the size. A tiny triangle, because a model must not be empty
		model.polygon(dark, {CVector(0, 0, 0), CVector(0, 0.001, 0), CVector(0, 0, 0.001)});
		for(float y : {-radius, radius}) model.plane(CVector(-0.1, y, -0.1), CVector(0.1, y, -0.1), CVector(0, y, 0.1), CVector(0, 0, 0));
		model.save(filename);
		return;
	}
	ring(rubber, -w, rim, -w, 0.90 * radius);
	ring(rubber, -w, 0.90 * radius, -0.84 * w, radius);
	ring(rubber, -0.84 * w, radius, 0.84 * w, radius);
	ring(rubber, 0.84 * w, radius, w, 0.90 * radius);
	ring(rubber, w, 0.90 * radius, w, 0.0);
	ring(metal, -0.70 * w, 0.90 * rim, -1.01 * w, rim);
	ring(dark, -0.60 * w, 0.0, -0.60 * w, rim);
	for(int i = 0; i < spokes; i++)
	{
		const float a = 2.0 * M_PI * i / spokes;
		model.polygon(metal, {point(-0.92 * w, 0.0, a), point(-0.88 * w, 0.95 * rim, a - 0.20), point(-0.88 * w, 0.95 * rim, a + 0.20)});
	}
	model.plane(CVector(w, -radius, 0), CVector(w, radius, -0.3 * radius), CVector(w, radius, 0.3 * radius), CVector(0, 0, 0));
	model.plane(CVector(-w, -radius, 0), CVector(-w, radius, 0.3 * radius), CVector(-w, radius, -0.3 * radius), CVector(0, 0, 0));
	model.save(filename);
}

struct SCarModel
{
	SAxle axles[2]; //front, rear
	CVector low, high; //of the body
	CVector color = CVector(1, 1, 1); //of the paint
};

//The same color, but maybe lighter or darker
static bool isShadeOf(const CVector &a, const CVector &b)
{
	if(a.abs() < 0.15 || b.abs() < 0.15) return a.abs() < 0.15 && b.abs() < 0.15;
	return a.normal().dotProduct(b.normal()) > 0.985;
}

static bool saveBody(SShape &shape, const CString &folder, SCarModel &car)
{
	//The wheels; the front is at -z
	for(const SShape::SPart &p : shape.parts)
	{
		if(p.type != SShape::eWheel) continue;
		const CVector center = 0.5 * (p.points[0] + p.points[3]);
		SAxle &axle = car.axles[center.z < 0.0 ? 0 : 1];
		axle.number++;
		axle.radius = std::max(axle.radius, (p.points[1] - p.points[0]).abs());
		axle.width = std::max(axle.width, (p.points[3] - p.points[0]).abs());
		axle.position += CVector(fabsf(center.x), center.y, center.z);
		axle.material = p.materials[0];
	}
	//Cars with hidden wheels: the others are at the opposite place, but can't be seen
	if(car.axles[0].number == 0 && car.axles[1].number == 0) return false;
	for(int i = 0; i < 2; i++)
	{
		if(car.axles[i].number > 0) continue;
		const SAxle &other = car.axles[1 - i];
		float front = 0.0, back = 0.0;
		for(const SShape::SPart &p : shape.parts)
			for(const CVector &v : p.points)
			{
				front = std::min(front, v.z);
				back = std::max(back, v.z);
			}
		car.axles[i] = other;
		car.axles[i].position.z = other.number * (front + back) - other.position.z;
		car.axles[i].hidden = true;
	}
	for(SAxle &axle : car.axles)
	{
		if(axle.radius < 0.05) return false;
		axle.position = (1.0 / axle.number) * axle.position;
		axle.width = std::clamp(axle.width, 0.08f, 1.5f);
	}

	//The origin is between the wheels, at their height
	const CVector origin(0.0, 0.5 * (car.axles[0].position.y + car.axles[1].position.y), 0.5 * (car.axles[0].position.z + car.axles[1].position.z));
	for(SAxle &axle : car.axles) axle.position -= origin;
	for(SShape::SPart &p : shape.parts)
		for(CVector &v : p.points) v -= origin;

	//The paint is what has another color in other versions of the car. If there are several
	//of them, it is the largest one
	auto getArea = [](const SShape::SPart &p)
	{
		CVector sum;
		for(unsigned int i = 2; i < p.points.size(); i++) sum += (p.points[i - 1] - p.points[0]).crossProduct(p.points[i] - p.points[0]);
		return 0.5f * sum.abs();
	};
	auto isPolygon = [](const SShape::SPart &p)
	{ return p.type >= 3 && p.type <= 10; };
	auto canChange = [](const SShape::SPart &p)
	{ return std::any_of(p.materials.begin(), p.materials.end(), [&p](int m) { return m != p.materials[0]; }); };
	float largest = 0.0;
	CVector paint;
	for(const SShape::SPart &p : shape.parts)
	{
		if(!isPolygon(p) || !canChange(p)) continue;
		const CVector color = getMaterialColor(p.materials[0]);
		float area = 0.0;
		for(const SShape::SPart &q : shape.parts)
			if(isPolygon(q) && canChange(q) && isShadeOf(getMaterialColor(q.materials[0]), color)) area += getArea(q);
		if(area > largest)
		{
			largest = area;
			paint = color;
		}
	}
	float paintArea = 0.0;
	CVector paintSum;

	CModelBuilder model;
	bool first = true;
	for(const SShape::SPart &p : shape.parts)
	{
		if(p.type == SShape::eWheel || p.points.size() < 2) continue;
		CModelBuilder::SLook look;
		look.color = getMaterialColor(p.materials[0]);
		look.reflectance = 0.12;
		if(isPolygon(p) && largest > 0.0 && canChange(p) && isShadeOf(look.color, paint))
		{
			paintSum += getArea(p) * look.color;
			paintArea += getArea(p);
			look.color = CVector(1, 1, 1);
			look.paint = true;
			look.reflectance = 0.2;
		}

		for(const CVector &v : p.points)
		{
			if(first) car.low = car.high = v;
			first = false;
			car.low = CVector(std::min(car.low.x, v.x), std::min(car.low.y, v.y), std::min(car.low.z, v.z));
			car.high = CVector(std::max(car.high.x, v.x), std::max(car.high.y, v.y), std::max(car.high.z, v.z));
		}

		if(p.type == SShape::eLine)
		{
			//A thin strip that can be seen from all sides
			const float half = 0.008;
			const CVector dir = p.points[1] - p.points[0];
			if(dir.abs() < 1e-4) continue;
			const CVector side = half * dir.crossProduct(fabsf(dir.y) < 0.9 * dir.abs() ? CVector(0, 1, 0) : CVector(1, 0, 0)).normal();
			const CVector up = half * dir.crossProduct(side).normal();
			for(const CVector &d : {side, up})
			{
				const CVector a = p.points[0] - d, b = p.points[0] + d, c = p.points[1] + d, e = p.points[1] - d;
				model.polygon(look, {a, b, c, e});
				model.polygon(look, {e, c, b, a});
			}
		}
		else if(p.type == SShape::eSphere)
		{
			const float radius = (p.points[1] - p.points[0]).abs();
			const int n = 8;
			auto point = [&](int i, int j)
			{
				const float a = 2.0 * M_PI * i / n, b = M_PI * j / n;
				return p.points[0] + radius * CVector(sinf(b) * cosf(a), cosf(b), -sinf(b) * sinf(a));
			};
			for(int i = 0; i < n; i++)
				for(int j = 0; j < n; j++) model.polygon(look, {point(i, j), point(i, j + 1), point(i + 1, j + 1), point(i + 1, j)});
		}
		else if(isPolygon(p))
		{
			//The mirrored axis has changed the direction of the corners
			std::vector<CVector> corners(p.points.rbegin(), p.points.rend());
			if((p.flags & 2) != 0) //lies on another part
			{
				CVector normal;
				for(unsigned int i = 2; i < corners.size(); i++) normal += (corners[i - 1] - corners[0]).crossProduct(corners[i] - corners[0]);
				if(normal.abs() > 1e-7)
					for(CVector &v : corners) v += 0.006 * normal.normal();
			}
			model.polygon(look, corners);
			if((p.flags & 1) != 0) model.polygon(look, std::vector<CVector>(corners.rbegin(), corners.rend()));
		}
	}
	if(first) return false;
	if(paintArea > 0.0) car.color = (1.0 / paintArea) * paintSum;

	//A box with a sloping front for collisions
	const float r = std::min(car.axles[0].radius, car.axles[1].radius);
	float x = std::max(car.high.x, -car.low.x);
	for(const SAxle &axle : car.axles) x = std::max(x, axle.position.x + 0.5f * axle.width);
	const float y0 = std::clamp(car.low.y, -0.4f * r, 0.2f * r), y1 = std::max(car.high.y, y0 + 0.4f), ym = 0.5 * (y0 + y1);
	const float front = car.low.z, back = car.high.z, slope = 0.35 * (back - front);
	const CVector inside(0.0, ym, 0.5 * (front + back));
	for(float side : {x, -x}) model.plane(CVector(side, y0, front), CVector(side, y0, back), CVector(side, y1, back), inside);
	model.plane(CVector(-x, y1, front + slope), CVector(-x, y1, back), CVector(x, y1, back), inside);
	model.plane(CVector(-x, y0, front), CVector(-x, y0, back), CVector(x, y0, back), inside);
	model.plane(CVector(-x, y0, back), CVector(x, y0, back), CVector(x, y1, back), inside);
	model.plane(CVector(-x, y0, front), CVector(-x, ym, front), CVector(x, y0, front), inside);
	model.plane(CVector(-x, ym, front), CVector(-x, y1, front + slope), CVector(x, ym, front), inside);
	model.save(folder + "/body.glb");

	saveWheel(folder + "/frontwheel.glb", car.axles[0]);
	saveWheel(folder + "/rearwheel.glb", car.axles[1]);
	return true;
}

/*
----------------------------------------
   DRIVING DATA
----------------------------------------
*/

static CString getText(const std::map<CString, CBinBuffer> &data, const CString &name)
{
	CString ret;
	auto part = data.find(name);
	if(part == data.end()) return ret;
	for(unsigned char c : part->second)
	{
		if(c == 0 || ret.length() > 1000) break;
		ret += c == ']' || c < 32 || c > 126 ? ' ' : char(c);
	}
	ret.Trim();
	return ret;
}

CString importStuntsCar(const SStuntsCar &source)
{
	const std::map<CString, CBinBuffer> data = readStuntsFile(source.data), shapes = readStuntsFile(source.shapes);

	//car0 is from the car selection; car1 is the same for driving, with less detail
	SShape shape;
	auto found = shapes.find("car0");
	bool ok = found != shapes.end() && shape.load(found->second, SCALE);
	if(!ok)
	{
		shape = SShape();
		found = shapes.find("car1");
		ok = found != shapes.end() && shape.load(found->second, 20.0 * SCALE);
	}
	auto simd = data.find("simd");
	if(!ok || simd == data.end() || simd->second.size() < 0xd2) return "";
	const CBinBuffer &d = simd->second;
	auto word = [&d](int pos)
	{ return float(d[pos] | (d[pos + 1] << 8)); };

	const int numGears = std::min(int(d[0]), 6);
	const float weight = word(0x02), brake = word(0x04), maxRPM = word(0x0c), drag = word(0x38), grip = word(0xa4), height = word(0xd0);
	if(numGears < 1 || weight < 1.0 || word(0x10) < 1.0 || maxRPM < 500.0) return "";

	SCarModel car;
	const CString folder = "cars/stunts_" + source.id;
	if(!saveBody(shape, folder, car)) return "";

	/*
	In the original (speeds in mph, engine speed in rpm):
	  speed = 256 * engine speed / gear ratio
	  acceleration (m/s^2) = POWER * (torque * gear ratio - 0.5 * drag * speed^2) / weight
	POWER fits to the acceleration times in the descriptions of several cars, and
	MASS to the real cars.
	*/
	const float POWER = 1.1e-4, MASS = 43.0, MPH = 0.44704, RPM = 2.0 * M_PI / 60.0;
	const float mass = std::clamp(MASS * weight, 300.0f, 6000.0f);

	//Which wheels are driven is only in the description
	CString text = getText(data, "edes"), name = getText(data, "gnam");
	text.toLower();
	float front = 0.0;
	for(const char *s : {"4wd", "awd", "4x4", "all wheel", "four wheel", "4 wheel"})
		if(text.inStr(s) >= 0) front = 0.4;
	for(const char *s : {"fwd", "fw drive", "front wheel drive"})
		if(text.inStr(s) >= 0) front = 1.0;

	const float radius = front * car.axles[0].radius + (1.0 - front) * car.axles[1].radius;
	const float gearFactor = RPM * radius / (256.0 * MPH); //from the ratio in the file to a real one
	const float torqueFactor = mass * POWER * radius / (weight * gearFactor);

	//A value for every 128 rpm
	const int points = std::min(103, int(ceilf(maxRPM / 128.0)) + 1) + 1;
	float maxTorque = 0.0, wMaxTorque = 0.0, maxPower = 0.0, wMaxPower = 0.0;
	CString curve;
	for(int i = 0; i < points; i++)
	{
		float torque = i < 103 ? torqueFactor * d[0x3b + i] : 0.0;
		const float w = 128.0 * RPM * i;
		if(128 * i > maxRPM) torque = 0.0; //the limit of the engine
		curve += (i == 0 ? "" : ",") + CString().format("%.4g", 40, torque);
		if(torque > maxTorque)
		{
			maxTorque = torque;
			wMaxTorque = w;
		}
		if(torque * w > maxPower)
		{
			maxPower = torque * w;
			wMaxPower = w;
		}
	}
	if(maxPower <= 0.0) return "";
	const float mu = std::clamp(1.7 * std::pow(std::max(grip, 1.0f) / 211.0, 0.38), 1.0, 3.0);
	const float brakeForce = mass * std::clamp(12.0 * brake / 256.0, 3.0, 28.0);

	if(name == "") name = source.id;
	const CString file = folder + ".conf";
	CDataFile f;
	if(!f.open(file, true)) return "";
	auto section = [&f](const char *title)
	{
		f.writel("");
		f.writel(CString("[") + title + "]");
	};
	auto value = [&f](const char *key, const CString &v) { f.writel(CString(key) + " = " + v); };
	auto number = [&value](const char *key, float v) { value(key, CString().format("%.5g", 40, v)); };
	auto vec = [&value](const char *key, float x, float y, float z) { value(key, CString().format("%.3f,%.3f,%.3f", 100, x, y, z)); };

	f.writel("#Imported from the original Stunts");
	section("description");
	value("fullname", name);
	section("body");
	value("geometry", folder + "/body.glb");
	number("mass", mass);
	vec("size", car.high.x - car.low.x, std::max(0.8f, car.high.y - car.low.y), car.high.z - car.low.z);
	vec("centerofmass", 0.0, 0.0, 0.0);
	const float ground = car.axles[0].position.y - car.axles[0].radius;
	vec("camerapos", 0.0, std::clamp(float(20.0 * SCALE * height) + ground, 0.5f * car.high.y, car.high.y + 0.3f), 0.0);
	number("cwa", mass * POWER * 0.5 * drag / (weight * MPH * MPH));
	number("rotationdamping", 100.0);
	for(int i = 0; i < 2; i++)
	{
		const SAxle &axle = car.axles[i];
		section(i == 0 ? "frontwheels" : "rearwheels");
		value("geometry", folder + (i == 0 ? "/frontwheel.glb" : "/rearwheel.glb"));
		number("mu", i == 0 ? mu : 0.985 * mu);
		number("roll", 0.01);
		number("mass", 0.05 * mass);
		//Motorcycles and three-wheelers would fall over: this game can't lean into a corner
		vec("position", std::max(axle.position.x, 0.45f), axle.position.y + 0.05, axle.position.z);
		if(axle.position.x < 0.45) number("visible_x", axle.position.x);
		number("suspk", 74.0 * mass);
		number("suspd", 14.8 * mass);
		number("tractionstiffness", 25);
		number("cornerstiffness", 250);
		number("brakemax", 0.5 * (i == 0 ? 0.56 : 0.44) * brakeForce * axle.radius);
		number("steermax", i == 0 ? 0.25 : 0.0);
		number("traction", i == 0 ? front : 1.0 - front);
		number("downforce", 0.05 + 0.6 * std::max(0.0f, mu - 1.9f));
	}
	section("engine");
	number("zerotorque", torqueFactor * d[0x3a]);
	number("maxtorque", maxTorque);
	number("w_maxtorque", wMaxTorque);
	number("maxpower", maxPower);
	number("w_maxpower", wMaxPower);
	number("w_zero", RPM * maxRPM);
	number("launchtorque", torqueFactor * d[0x3a]);
	number("w_launch", 2560.0 * RPM);
	number("torquestep", 128.0 * RPM);
	value("torquecurve", curve);
	const float differential = 3.5;
	number("gear0", -0.9 * gearFactor * word(0x10) / differential);
	for(int i = 0; i < 6; i++)
		number((CString("gear") + (i + 1)).c_str(), i < numGears ? gearFactor * word(0x10 + 2 * i) / differential : 0.0);
	number("differentialratio", differential);
	section("sound");
	value("engine", maxRPM > 10000 ? "cars/generic/engine4.wav" : "cars/generic/engine2.wav");
	number("enginerps", maxRPM > 10000 ? 1552 : 776);
	section("skin");
	value("texture", "cars/generic/license.jpg");
	vec("defaultcolor", car.color.x, car.color.y, car.color.z);
	section("dashboard");
	if(CStuntsCockpit().load(source.cockpit, source.cockpitParts, source.data))
	{
		CDataFile(folder + "/cockpit.vsh", true).writeBytes(source.cockpit);
		CDataFile(folder + "/cockpitparts.vsh", true).writeBytes(source.cockpitParts);
		CDataFile(folder + "/cockpit.res", true).writeBytes(source.data);
		value("cockpit", folder + "/cockpit");
	}
	value("crash_tex", "cars/generic/crash.png");
	value("analog_vel_tex", "cars/generic/vel.png");
	value("analog_vel_pos", "0.1,0.1");
	number("analog_vel_rad", 0.07);
	number("analog_vel_an0", -160);
	number("analog_vel_an1", 160);
	number("analog_vel_max", 85);
	value("analog_rpm_tex", maxRPM > 10000 ? "cars/f1/rpm.png" : "cars/ferrarispider/rpm.png");
	value("analog_rpm_pos", "0.9,0.1");
	number("analog_rpm_rad", 0.07);
	number("analog_rpm_an0", -160);
	number("analog_rpm_an1", 160);
	number("analog_rpm_max", maxRPM > 10000 ? 1900 : 950);
	section("controls");
	number("steerspeed_out", 0.5);
	number("steerspeed_in", 2.5);
	number("steerspeed_v_factor", 0.01);
	section("lights");
	vec("front_pos", 0.7 * car.high.x, 0.35 * car.high.y, car.low.z);
	vec("rear_pos", 0.7 * car.high.x, 0.45 * car.high.y, car.high.z + 0.01);
	number("rear_radius", 0.06);
	return file;
}
