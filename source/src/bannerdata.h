/* GENERATED FILE - see tools/png2banner.py. */

#ifndef BANNERDATA_H
#define BANNERDATA_H

/* tools/bannertest.c compiles this on the build host, where there is
   no exec/types.h. */
#ifdef BANNER_HOST_TEST
typedef unsigned char UBYTE;
typedef unsigned int  ULONG;
#else
#include <exec/types.h>
#endif

#define BANNER_WIDTH   553
#define BANNER_HEIGHT  146
#define BANNER_DEPTH   8
#define BANNER_COLOURS 256

extern const UBYTE BannerChunky[BANNER_WIDTH * BANNER_HEIGHT];
extern const ULONG BannerColours[BANNER_COLOURS * 3];

#endif /* BANNERDATA_H */
