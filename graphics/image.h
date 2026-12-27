/* Lifted from include/gltk.h */

#ifndef IMAGE_H
#define IMAGE_H

#include <stddef.h>

#ifdef __cplusplus
extern "C"
{
#endif

	/*
** RGB Image Structure
*/

	typedef struct _RGBImageRec
	{
		int sizeX, sizeY;
		unsigned char *data;
		unsigned int format; /* 0 = RGB, 1 = RGBA */
	} RGBImageRec;

	extern RGBImageRec *GenericImageLoad(const char *);

	//Reads only the start of a PNG or JPEG file. Returns 0 if it is none
	extern int getImageSize(const unsigned char *data, size_t size, unsigned int *w, unsigned int *h);

#ifdef __cplusplus
}
#endif

#endif
