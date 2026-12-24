/***************************************************************************

 MagicMenu - The Intuition Menus Enhancer
 Copyright (C) 2026      by Jan Zahurancik / AmiKit

 This program is free software; you can redistribute it and/or modify
 it under the terms of the GNU General Public License as published by
 the Free Software Foundation; either version 2 of the License, or
 (at your option) any later version.

 This program is distributed in the hope that it will be useful,
 but WITHOUT ANY WARRANTY; without even the implied warranty of
 MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 GNU General Public License for more details.

 You should have received a copy of the GNU General Public License
 along with this program; if not, write to the Free Software
 Foundation, Inc., 59 Temple Place, Suite 330, Boston, MA  02111-1307  USA

 MagicMenu project:  https://github.com/AmiKit/MagicMenu

***************************************************************************/

/*
** The built-in preferences banner: chunky in src/bannerdata.c, which packs
** better, planar when the window opens.
**
** No Amiga types in ChunkyToPlanar: tools/bannertest.c compiles it on the
** build host.
*/

#ifndef BANNER_HOST_TEST

#ifndef _SYSTEM_HEADERS_H
#include "system_headers.h"
#endif	/* _SYSTEM_HEADERS_H */

#include "bannerdata.h"
#include "banner.h"

/* In edit.c: AllocBitMap() needs V39. */
extern struct BitMap *CreateBitMap(LONG Depth, LONG Width, LONG Height);
extern VOID DeleteBitMap(struct BitMap *BitMap, LONG Width, LONG Height);

#endif	/* BANNER_HOST_TEST */

/*
** Chunky to planar, eight pixels at a time. The caller has cleared the planes:
** background is skipped.
*/
void
ChunkyToPlanar(const unsigned char *chunky, long width, long height,
	unsigned char **planes, long bytesPerRow, long depth)
{
	long x, y, i, p;

	for(y = 0 ; y < height ; y++)
	{
		for(x = 0 ; x < width ; x += 8)
		{
			unsigned int hi = 0, lo = 0, t;

			for(i = 0 ; i < 8 ; i++)
			{
				t = (x + i < width) ? *chunky++ : 0;

				if(i < 4)
					hi = (hi << 8) | t;
				else
					lo = (lo << 8) | t;
			}

			if((hi | lo) == 0)
				continue;

			/* Transpose the 8x8 bits: a byte of pixel becomes
			   a byte of plane, plane 0 lowest in lo, plane 4
			   lowest in hi. */
			t = (hi ^ (hi >> 7)) & 0x00AA00AA;	hi ^= t ^ (t << 7);
			t = (lo ^ (lo >> 7)) & 0x00AA00AA;	lo ^= t ^ (t << 7);
			t = (hi ^ (hi >> 14)) & 0x0000CCCC;	hi ^= t ^ (t << 14);
			t = (lo ^ (lo >> 14)) & 0x0000CCCC;	lo ^= t ^ (t << 14);
			t = (hi & 0xF0F0F0F0) | ((lo >> 4) & 0x0F0F0F0F);
			lo = ((hi << 4) & 0xF0F0F0F0) | (lo & 0x0F0F0F0F);
			hi = t;

			for(p = 0 ; p < depth ; p++)
			{
				if(p == 4)
					lo = hi;

				planes[p][y * bytesPerRow + (x >> 3)] = (unsigned char)lo;
				lo >>= 8;
			}
		}
	}
}

#ifndef BANNER_HOST_TEST

/*
** For MUI's Bitmap class, which reads it for as long as the object lives.
*/
struct BitMap *
BuildBannerBitMap(VOID)
{
	struct BitMap *BitMap;

	if((BitMap = CreateBitMap(BANNER_DEPTH, BANNER_WIDTH, BANNER_HEIGHT)))
	{
		LONG plane;
		LONG bytes = (LONG)BitMap->BytesPerRow * BitMap->Rows;

		/* AllocRaster() does not clear. */
		for(plane = 0 ; plane < BANNER_DEPTH ; plane++)
			memset(BitMap->Planes[plane], 0, bytes);

		ChunkyToPlanar(BannerChunky, BANNER_WIDTH, BANNER_HEIGHT,
			(unsigned char **)BitMap->Planes, BitMap->BytesPerRow,
			BANNER_DEPTH);
	}

	return(BitMap);
}

VOID
FreeBannerBitMap(struct BitMap *BitMap)
{
	if(BitMap)
		DeleteBitMap(BitMap, BANNER_WIDTH, BANNER_HEIGHT);
}

#endif	/* BANNER_HOST_TEST */
