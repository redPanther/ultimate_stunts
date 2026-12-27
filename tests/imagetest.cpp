//The reader for SGI pictures, with good files, wrong ones, and damaged ones of all kinds. The
//build with sanitizers finds everything that is read or written outside the data.
#include <cstdio>
#include <cstdlib>
#include <random>
#include <vector>

#include "cfile.h"
#include "datafile.h"
#include "image.h"
#include "usmisc.h"
#include "SDL_image.h"

static int failures = 0;

static void check(bool ok, const CString &what)
{
	printf("%s: %s\n", ok ? "ok" : "FAILED", what.c_str());
	if(!ok) failures++;
}

static void add(CBinBuffer &b, unsigned int value, int bytes)
{
	while(bytes--) b.push_back((value >> (8 * bytes)) & 0xFF);
}

//Every row has the same content
static CBinBuffer makeImage(const CBinBuffer &row, int w, int h, int channels, bool compressed)
{
	CBinBuffer ret;
	add(ret, 0x01DA, 2);
	add(ret, compressed ? 1 : 0, 1);
	add(ret, 1, 1);
	add(ret, 3, 2);
	add(ret, w, 2);
	add(ret, h, 2);
	add(ret, channels, 2);
	ret.resize(512);
	if(compressed)
	{
		for(int i = 0; i < h * channels; i++) add(ret, 512 + 8 * h * channels + i * row.size(), 4);
		for(int i = 0; i < h * channels; i++) add(ret, row.size(), 4);
	}
	for(int i = 0; i < h * channels; i++) ret += row;
	return ret;
}

static CBinBuffer bytes(std::initializer_list<int> values, int zeroes = 0)
{
	CBinBuffer ret;
	for(int v : values) ret.push_back(v);
	ret.resize(ret.size() + zeroes);
	return ret;
}

static CBinBuffer repeat(const CBinBuffer &b, int number)
{
	CBinBuffer ret;
	while(number--) ret += b;
	return ret;
}

//Returns the pixels, or nothing if the file is refused
static CBinBuffer load(const CBinBuffer &data)
{
	{
		CFile f("test.rgb", true);
		f.writeBytes(data);
	}
	CBinBuffer ret;
	RGBImageRec *image = GenericImageLoad("test.rgb");
	if(image == nullptr) return ret;
	const int size = image->sizeX * image->sizeY * (image->format == 1 ? 4 : 3);
	ret.insert(ret.end(), image->data, image->data + size);
	free(image->data);
	free(image);
	return ret;
}

int main(int argc, char *argv[])
{
	shared_main(argc, argv);

	const CBinBuffer gray = bytes({16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16});
	check(load(makeImage(bytes({4, 16, 0}), 4, 1, 3, true)) == gray, "compressed");
	check(load(makeImage(bytes({0x82, 16, 16, 2, 16, 0}), 4, 1, 3, true)) == gray, "copied and repeated pixels");
	check(load(makeImage(bytes({16, 16, 16, 16}), 4, 1, 3, false)) == gray, "not compressed");
	check(load(makeImage(bytes({4, 16, 0}), 4, 1, 1, true)) == gray, "one channel");
	check(load(makeImage(bytes({4, 16, 0}), 4, 2, 4, true)).size() == 32, "with transparency");

	check(load(makeImage(repeat(bytes({0x7F, 'A'}), 40), 4, 1, 3, true)).empty(), "too many repeated pixels");
	check(load(makeImage(repeat(bytes({0xFF}, 127), 24), 4, 1, 3, true)).empty(), "a row that is too long");
	check(load(makeImage(bytes({0x84, 1}), 4, 1, 3, true)).empty(), "a row that is too short");
	check(load(makeImage(bytes({0}), 4, 1, 3, true)).empty(), "an empty row");
	check(load(makeImage(bytes({1}), 60000, 60000, 3, false)).empty(), "too large");
	check(load(makeImage(bytes({4, 16, 0}), 0, 1, 3, true)).empty(), "no pixels");
	check(load(makeImage(bytes({4, 16, 0}), 4, 1, 2, true)).empty(), "two channels");
	check(load(bytes({1, 0xDA})).empty() && load(bytes({'x'})).empty() && load(CBinBuffer()).empty(), "nearly nothing");

	//65000 x 22100 pixels need more bytes than 32 bits can count. These are only just too large
	SDL_Surface *wide = SDL_CreateRGBSurfaceWithFormat(0, 8193, 1, 24, SDL_PIXELFORMAT_RGB24);
	SDL_Surface *high = SDL_CreateRGBSurfaceWithFormat(0, 1, 8193, 24, SDL_PIXELFORMAT_RGB24);
	check(IMG_SavePNG(wide, "wide.png") == 0 && GenericImageLoad("wide.png") == nullptr, "a PNG file that is too wide");
	check(IMG_SavePNG(high, "high.png") == 0 && GenericImageLoad("high.png") == nullptr, "a PNG file that is too high");
	SDL_FreeSurface(wide);
	SDL_FreeSurface(high);

	//The size is known before the picture is unpacked
	for(const CString name : {"misc/signs.png", "textures/road1.jpg", "cars/generic/license.jpg"})
	{
		CBinBuffer data = CDataFile(name).readBytes(1 << 26);
		unsigned int w = 0, h = 0;
		RGBImageRec *image = GenericImageLoad(CDataFile(name).useExtern().c_str());
		check(image != nullptr && getImageSize(data.data(), data.size(), &w, &h) && int(w) == image->sizeX && int(h) == image->sizeY,
			"the size of " + name);
		if(image != nullptr) free(image->data);
		free(image);
		for(unsigned int size = 0; size < 700 && size < data.size(); size++) //the start isn't complete
		{
			const std::vector<Uint8> start(data.begin(), data.begin() + size); //without more memory behind it
			getImageSize(start.data(), start.size(), &w, &h);
		}
	}
	const std::vector<Uint8> large = {0xFF, 0xD8, 0xFF, 0xE0, 0, 4, 1, 2, 0xFF, 0xFF, 0xC2, 0, 11, 8, 0xFD, 0xE8, 0x56, 0x54, 1, 1, 0x11, 0};
	unsigned int w = 0, h = 0;
	check(getImageSize(large.data(), large.size(), &w, &h) && w == 0x5654 && h == 0xFDE8, "the size of a large JPEG file");

	//SDL_image knows many formats, but only for these the size is checked
	SDL_Surface *other = SDL_CreateRGBSurfaceWithFormat(0, 4, 4, 24, SDL_PIXELFORMAT_RGB24);
	check(SDL_SaveBMP(other, "other.png") == 0 && GenericImageLoad("other.png") == nullptr, "another format");
	SDL_FreeSurface(other);

	std::mt19937 generator(1990); //always the same
	for(const char *name : {"environment/clouds.rgba", "environment/spheremap.rgb"})
	{
		const CBinBuffer good = CDataFile(name).readBytes(1 << 26);
		check(!load(good).empty(), name);
		for(int i = 0; i < 60; i++)
		{
			CBinBuffer data = good;
			for(int j = 0; j < 1 + i % 6; j++) data[generator() % (j % 2 == 0 ? 3000 : data.size())] = generator();
			if(i % 5 == 0) data.resize(generator() % data.size());
			load(data);
		}
	}
	check(true, "damaged files");
	return failures == 0 ? 0 : 1;
}
