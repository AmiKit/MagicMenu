/*
** MagicMenu - The Intuition Menus Enhancer
**
** The built-in preferences banner. See the copyright header in banner.c.
*/

#ifndef BANNER_H
#define BANNER_H

/* No Amiga types: tools/bannertest.c compiles banner.c on the build host. */
void ChunkyToPlanar(const unsigned char *chunky, long width, long height,
	unsigned char **planes, long bytesPerRow, long depth);

struct BitMap *BuildBannerBitMap(VOID);
VOID FreeBannerBitMap(struct BitMap *BitMap);

#endif /* BANNER_H */
