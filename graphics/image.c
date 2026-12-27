/* This code lets you read images: SGI .rgb and .rgba files, and everything that SDL_image knows. */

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
#define SGI_MAX_FILE (256L * 1024 * 1024)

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

	if(fseek(file, 0, SEEK_END) == 0 && (length = ftell(file)) > 0 && length <= SGI_MAX_FILE &&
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

RGBImageRec *GenericImageLoad(const char *fileName)
{
#ifdef HAVE_SDL_IMAGE
	SDL_Surface *image;
	image = IMG_Load(fileName);
	if(!image)
	{
		//If SDL_image can't load it, try our own RGB(A) loader
		return RGBImageLoad(fileName);
	}
	//Convert from SDL_Surface to own structure
	return SDL2RGB(image);

#else
	return RGBImageLoad(fileName);
#endif
}
