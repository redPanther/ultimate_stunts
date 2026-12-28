/* This code lets you read images: PNG, JPEG, and SGI .rgb and .rgba files. */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "image.h"

#ifdef HAVE_CONFIG_H
#include <config.h>
#endif

#ifdef HAVE_SDL_IMAGE
#include "SDL.h"
#include "SDL_image.h"
#endif

/******************************************************************************/

/*
SGI images: http://paulbourke.net/dataformats/sgirgb/
A header of 512 bytes, and then the rows of all channels, starting with the bottom row. They
can be compressed; then there are tables with the position and the size of every row.
The files can come from other people, so nothing in them is trusted.
*/
#define SGI_HEADER 512
#define MAX_IMAGE_SIZE 8192 /* pixels, for all formats */
#define MAX_IMAGE_FILE (256L * 1024 * 1024)

static unsigned int getBigEndian(const unsigned char *p, int bytes)
{
	unsigned int ret = 0;
	while(bytes--) ret = (ret << 8) | *p++;
	return ret;
}

static unsigned char *readFile(const char *fileName, size_t *size)
{
	unsigned char *ret = NULL;
	long length;
	FILE *file = fopen(fileName, "rb");
	if(file == NULL) return NULL;

	if(fseek(file, 0, SEEK_END) == 0 && (length = ftell(file)) > 0 && length <= MAX_IMAGE_FILE &&
		fseek(file, 0, SEEK_SET) == 0 && (ret = (unsigned char *)malloc(length)) != NULL)
	{
		*size = fread(ret, 1, length, file);
		if(*size != (size_t)length)
		{
			free(ret);
			ret = NULL;
		}
	}
	fclose(file);
	return ret;
}

/* Writes a row to every step-th byte of out. Returns 0 if the data don't fit exactly. */
static int unpackRow(const unsigned char *in, size_t inSize, unsigned char *out, unsigned int pixels, int step)
{
	const unsigned char *end = in + inSize;
	while(pixels > 0)
	{
		unsigned int count, i;
		int copy;
		if(in == end) return 0;
		count = *in & 0x7F;
		copy = (*in & 0x80) != 0;
		in++;
		if(count == 0 || count > pixels || (size_t)(end - in) < (copy ? count : 1)) return 0;
		for(i = 0; i < count; i++, out += step) *out = copy ? in[i] : *in;
		in += copy ? count : 1;
		pixels -= count;
	}
	return 1;
}

static RGBImageRec *RGBImageLoad(const char *fileName)
{
	size_t size = 0;
	unsigned int x, y, channel, sizeX, sizeY, sizeZ, channels;
	int compressed, ok;
	RGBImageRec *ret = NULL;
	unsigned char *file = readFile(fileName, &size);
	if(file == NULL) return NULL;

	ok = size >= SGI_HEADER && getBigEndian(file, 2) == 0x01DA && file[2] <= 1 && file[3] == 1;
	compressed = ok && file[2] == 1;
	sizeX = ok ? getBigEndian(file + 6, 2) : 0;
	sizeY = ok ? getBigEndian(file + 8, 2) : 0;
	sizeZ = ok ? getBigEndian(file + 10, 2) : 0;
	channels = sizeZ == 4 ? 4 : 3;
	if(sizeX < 1 || sizeY < 1 || sizeX > MAX_IMAGE_SIZE || sizeY > MAX_IMAGE_SIZE || (sizeZ != 1 && sizeZ != 3 && sizeZ != 4)) ok = 0;
	if(ok && compressed && size - SGI_HEADER < (size_t)8 * sizeY * sizeZ) ok = 0;
	if(ok && !compressed && size - SGI_HEADER < (size_t)sizeX * sizeY * sizeZ) ok = 0;

	if(ok) ret = (RGBImageRec *)malloc(sizeof(RGBImageRec));
	if(ret != NULL)
	{
		ret->sizeX = sizeX;
		ret->sizeY = sizeY;
		ret->format = channels == 4 ? 1 : 0;
		ret->data = (unsigned char *)malloc((size_t)sizeX * sizeY * channels);
		if(ret->data == NULL)
		{
			free(ret);
			ret = NULL;
		}
	}

	for(channel = 0; ret != NULL && channel < channels; channel++)
		for(y = 0; y < sizeY && ok; y++)
		{
			unsigned char *out = ret->data + (size_t)y * sizeX * channels + channel;
			const size_t row = y + (size_t)sizeY * (sizeZ == 1 ? 0 : channel); /* gray: all the same */
			if(compressed)
			{
				const size_t start = getBigEndian(file + SGI_HEADER + 4 * row, 4);
				const size_t length = getBigEndian(file + SGI_HEADER + 4 * (row + (size_t)sizeY * sizeZ), 4);
				ok = start <= size && length <= size - start && unpackRow(file + start, length, out, sizeX, channels);
			}
			else
				for(x = 0; x < sizeX; x++) out[x * channels] = file[SGI_HEADER + row * sizeX + x];
		}

	free(file);
	if(ret != NULL && !ok)
	{
		free(ret->data);
		free(ret);
		ret = NULL;
	}
	if(ret == NULL) printf("Error: %s is not a valid SGI image\n", fileName);
	return ret;
}

#ifdef HAVE_SDL_IMAGE
static int hasAlpha(SDL_Surface *image)
{
	Uint32 key;
	SDL_Palette *palette = image->format->palette;
	int i;

	if(image->format->Amask != 0) return 1;
	if(SDL_GetColorKey(image, &key) == 0) return 1;

	if(palette != NULL)
		for(i = 0; i < palette->ncolors; i++)
			if(palette->colors[i].a != 255) return 1;

	return 0;
}

RGBImageRec *SDL2RGB(SDL_Surface *srcimage)
{
	int y, alpha;
	size_t rowSize;
	RGBImageRec *ret;
	SDL_Surface *image;

	//Pictures can come from the server of a network game
	if(srcimage->w < 1 || srcimage->h < 1 || srcimage->w > MAX_IMAGE_SIZE || srcimage->h > MAX_IMAGE_SIZE)
	{
		printf("Error: an image can't have the size %d x %d\n", srcimage->w, srcimage->h);
		SDL_FreeSurface(srcimage);
		return NULL;
	}
	alpha = hasAlpha(srcimage);

	//These formats are in byte order R, G, B(, A) on every platform
	image = SDL_ConvertSurfaceFormat(srcimage,
		alpha ? SDL_PIXELFORMAT_RGBA32 : SDL_PIXELFORMAT_RGB24, 0);
	SDL_FreeSurface(srcimage);
	if(image == NULL)
	{
		printf("Error: failed to convert image: %s\n", SDL_GetError());
		return NULL;
	}

	rowSize = (size_t)image->w * (alpha ? 4 : 3);
	ret = (RGBImageRec *)malloc(sizeof(RGBImageRec));
	if(ret != NULL && (ret->data = (unsigned char *)malloc(image->h * rowSize)) == NULL)
	{
		free(ret);
		ret = NULL;
	}
	if(ret == NULL)
	{
		printf("Error: not enough memory for an image\n");
		SDL_FreeSurface(image);
		return NULL;
	}
	ret->sizeX = image->w;
	ret->sizeY = image->h;
	ret->format = alpha;

	//OpenGL starts with the bottom row
	for(y = 0; y < ret->sizeY; y++)
		memcpy(ret->data + (ret->sizeY - y - 1) * rowSize,
			(Uint8 *)image->pixels + (size_t)y * image->pitch, rowSize);

	SDL_FreeSurface(image);

	return ret;
}
#endif

int getImageSize(const unsigned char *data, size_t size, unsigned int *w, unsigned int *h)
{
	size_t pos = 2;

	//PNG: the size is always in the first block
	if(size >= 24 && memcmp(data, "\x89PNG\r\n\x1a\n\0\0\0\x0dIHDR", 16) == 0)
	{
		*w = getBigEndian(data + 16, 4);
		*h = getBigEndian(data + 20, 4);
		return 1;
	}

	//JPEG: a list of blocks, and one of them has the size
	if(size < 4 || data[0] != 0xFF || data[1] != 0xD8) return 0;
	while(size - pos >= 9)
	{
		unsigned int marker;
		size_t length;
		if(data[pos] != 0xFF) return 0;
		marker = data[pos + 1];
		if(marker == 0xFF) //can be repeated
		{
			pos++;
			continue;
		}
		//C4, C8 and CC are something else. Neither a start (D8), an end (D9), pixels (DA) nor blocks without a length come before it
		if(marker >= 0xC0 && marker <= 0xCF && marker != 0xC4 && marker != 0xC8 && marker != 0xCC)
		{
			*h = getBigEndian(data + pos + 5, 2);
			*w = getBigEndian(data + pos + 7, 2);
			return 1;
		}
		if(marker < 0xC0 || (marker >= 0xD0 && marker <= 0xDA)) return 0;
		length = getBigEndian(data + pos + 2, 2);
		if(length < 2 || length + 2 > size - pos) return 0;
		pos += length + 2;
	}
	return 0;
}

RGBImageRec *GenericImageLoad(const char *fileName)
{
#ifdef HAVE_SDL_IMAGE
	SDL_Surface *image = NULL;
	unsigned char *data = NULL;
	size_t size = 0;
	unsigned int w, h;
	int known = 0;
	SDL_RWops *file = SDL_RWFromFile(fileName, "rb");
	if(file != NULL)
	{
		const Sint64 length = SDL_RWsize(file);
		if(length > 0 && length <= MAX_IMAGE_FILE) data = (unsigned char *)SDL_LoadFile_RW(file, &size, 0);
		SDL_RWclose(file);
	}

	//Before unpacking: a small file can become a picture of many GB
	if(data != NULL && (known = getImageSize(data, size, &w, &h)))
	{
		if(w < 1 || h < 1 || w > MAX_IMAGE_SIZE || h > MAX_IMAGE_SIZE)
			printf("Error: the image %s can't have the size %u x %u\n", fileName, w, h);
		else
			image = IMG_LoadTyped_RW(SDL_RWFromConstMem(data, (int)size), 1, data[0] == 0xFF ? "JPG" : "PNG");
	}
	SDL_free(data);

	//Convert from SDL_Surface to own structure
	if(image != NULL) return SDL2RGB(image);
	if(known) return NULL;
#endif
	return RGBImageLoad(fileName);
}
