//The textures of the graphics style "Retro": few colors, but nothing important gets lost
#include <cstdio>
#include <cstdlib>
#include <map>

#include "datafile.h"
#include "image.h"
#include "retro.h"
#include "usmisc.h"

static int failures = 0;

static void check(bool ok, const char *text)
{
	printf("%s: %s\n", ok ? "ok" : "FAILED", text);
	if(!ok) failures++;
}

//Number of pixels of every color; -1: transparent
static std::map<int, int> getColors(const RGBImageRec &image)
{
	std::map<int, int> ret;
	const int size = image.format == 1 ? 4 : 3;
	for(int i = 0; i < image.sizeX * image.sizeY; i++)
	{
		const unsigned char *p = image.data + size * i;
		if(size == 4 && p[3] != 0 && p[3] != 255) ret[-2]++; //must not happen
		else if(size == 4 && p[3] == 0) ret[-1]++;
		else ret[65536 * p[0] + 256 * p[1] + p[2]]++;
	}
	return ret;
}

static std::map<int, int> flatten(const char *file, bool road = false)
{
	CDataFile f(file);
	RGBImageRec *image = GenericImageLoad(f.useExtern().c_str());
	if(image == nullptr)
	{
		check(false, file);
		return {};
	}
	if(road) flattenRoad(*image);
	else flattenImage(*image);
	std::map<int, int> colors = getColors(*image);
	free(image->data);
	free(image);
	return colors;
}

int main(int argc, char *argv[])
{
	shared_main(argc, argv);

	check(flatten("textures/grass2.jpg").size() == 1, "grass has one color");
	check(flatten("textures/rock1.jpg").size() == 1, "rock has no spots");

	std::map<int, int> road = flatten("textures/road1.jpg");
	bool white = false, dark = false;
	for(const auto &c : road)
	{
		if((c.first & 255) > 180) white = true;
		if((c.first & 255) < 90) dark = true;
	}
	check(road.size() <= 4 && white && dark, "a road is dark, with white lines");

	for(const char *file : {"textures/road1.jpg", "textures/road2.jpg", "textures/splits1.jpg"})
	{
		int yellow = 0, whitePixels = 0, all = 0;
		const std::map<int, int> colors = flatten(file, true);
		check(colors.size() == 2, "only asphalt and a line, no gravel");
		for(const auto &c : colors)
		{
			const int r = c.first >> 16, g = (c.first >> 8) & 255, b = c.first & 255;
			if(r > 200 && g > 180 && b < 120) yellow += c.second;
			if(b > 200) whitePixels += c.second;
			all += c.second;
		}
		check(isPavedRoad(file) && yellow > 0.005 * all && yellow < 0.03 * all && whitePixels == 0, "a yellow line in the middle, and no white ones");
	}
	check(!isPavedRoad("textures/dirtroad1.jpg") && !isPavedRoad("textures/iceroad1.jpg"), "other roads stay");

	//The colors of 1990
	auto special = [](const char *file, unsigned int format)
	{
		std::vector<unsigned char> pixels(4 * 8 * 4, 255);
		RGBImageRec image = {8, 4, pixels.data(), format};
		const bool ok = flattenSpecial(image, file);
		return ok ? getColors(image).size() : 0;
	};
	for(unsigned int format = 0; format < 2; format++)
		check(special("textures/grass2.jpg", format) == 1 && special("textures/bricks1.jpg", format) == 1 && special("textures/cornerblocks.jpg", format) == 2 &&
				special("textures/wood.jpg", format) == 0, "grass, walls and curbs have their own colors");

	std::map<int, int> tree = flatten("textures/pine.png");
	check(tree.count(-1) == 1 && tree.count(-2) == 0 && tree.size() <= 4, "a tree has holes, but nothing is half transparent");

	//Unusual images
	for(int format = 0; format < 2; format++)
		for(int w = 1; w <= 3; w++)
			for(int h = 1; h <= 3; h++)
				for(int value : {0, 255})
				{
					const int bytes = w * h * (format == 1 ? 4 : 3);
					RGBImageRec image = {w, h, (unsigned char *)malloc(bytes), (unsigned int)format};
					for(int i = 0; i < bytes; i++) image.data[i] = value;
					flattenRoad(image);
					flattenImage(image);
					for(int i = 0; i < bytes; i++)
						if(image.data[i] != value) check(false, "a very small image with one color doesn't change");
					free(image.data);
				}

	//The landscape at the horizon
	for(const char *file : {"environment/balaton-horizon.png", "environment/kyoto-horizon.png", "environment/alpine-horizon.png"})
	{
		CDataFile f(file);
		RGBImageRec *image = GenericImageLoad(f.useExtern().c_str());
		if(image == nullptr)
		{
			check(false, file);
			continue;
		}
		const int w = image->sizeX, h = image->sizeY;
		pixelateImage(*image, 256);
		std::map<int, int> colors = getColors(*image);
		const bool sky = colors.count(-1) > 0, half = colors.count(-2) > 0;
		colors.erase(-1);
		check(image->sizeX >= 256 && image->sizeX < 512 && image->sizeX * h / w == image->sizeY, "has large pixels");
		check(colors.size() >= 6 && colors.size() <= 16 && sky && !half, "with several colors, and the sky above it");
		free(image->data);
		free(image);
	}

	return failures == 0 ? 0 : 1;
}
