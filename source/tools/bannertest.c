/*
** Host-side check of ChunkyToPlanar() in src/banner.c with the real banner:
** the output is compared with the planar image tools/png2banner.py --planar
** computes from the PNG by a different route. "make bannertest" does all of
** it.
*/

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "banner.c"
#include "bannerdata.c"

#define BYTES_PER_ROW (((BANNER_WIDTH + 15) / 16) * 2)

int
main(int argc, char **argv)
{
	unsigned char *planes[BANNER_DEPTH];
	unsigned char *got, *want;
	long planesize = (long)BYTES_PER_ROW * BANNER_HEIGHT;
	long total = planesize * BANNER_DEPTH;
	long i, bad = 0;
	FILE *f;

	if(argc != 2)
	{
		fprintf(stderr, "usage: bannertest <expected-planar-file>\n");
		return(2);
	}

	if(!(got = calloc(1, total)) || !(want = malloc(total)))
	{
		fprintf(stderr, "bannertest: out of memory\n");
		return(2);
	}

	for(i = 0 ; i < BANNER_DEPTH ; i++)
		planes[i] = got + i * planesize;

	ChunkyToPlanar(BannerChunky, BANNER_WIDTH, BANNER_HEIGHT,
		planes, BYTES_PER_ROW, BANNER_DEPTH);

	if(!(f = fopen(argv[1], "rb")))
	{
		fprintf(stderr, "bannertest: cannot open %s\n", argv[1]);
		return(2);
	}
	if(fread(want, 1, total, f) != (size_t)total)
	{
		fprintf(stderr, "bannertest: %s is not %ld bytes\n", argv[1], total);
		return(2);
	}
	fclose(f);

	for(i = 0 ; i < total ; i++)
	{
		if(got[i] != want[i])
		{
			if(bad < 5)
				fprintf(stderr, "bannertest: byte %ld: got 0x%02x, want 0x%02x\n",
					i, got[i], want[i]);
			bad++;
		}
	}

	if(bad)
	{
		fprintf(stderr, "bannertest: %ld of %ld bytes differ\n", bad, total);
		return(1);
	}

	printf("bannertest: %ld bytes of bitplanes, %dx%d at depth %d, all match\n",
		total, BANNER_WIDTH, BANNER_HEIGHT, BANNER_DEPTH);
	return(0);
}
