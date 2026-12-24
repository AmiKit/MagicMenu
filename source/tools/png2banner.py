#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""Turn the palettised banner PNG into a C source the editor links in.

    tools/png2banner.py graphics/banner/magicmenuprefs.png src/bannerdata.c

The image is emitted CHUNKY, one byte per pixel, see src/banner.c.

Only 8-bit palettised, non-interlaced PNGs are accepted.
"""

import struct
import sys
import zlib


def die(msg):
    sys.stderr.write('png2banner: %s\n' % msg)
    raise SystemExit(1)


def read_png(path):
    d = open(path, 'rb').read()
    if d[:8] != b'\x89PNG\r\n\x1a\n':
        die('%s is not a PNG' % path)

    idat, plte, ihdr = b'', None, None
    i = 8
    while i < len(d):
        ln = struct.unpack('>I', d[i:i + 4])[0]
        t = d[i + 4:i + 8]
        body = d[i + 8:i + 8 + ln]
        if t == b'IDAT':
            idat += body
        elif t == b'PLTE':
            plte = body
        elif t == b'IHDR':
            ihdr = body
        i += 12 + ln

    if ihdr is None:
        die('%s has no IHDR' % path)
    w, h, depth, colour, comp, filt, interlace = struct.unpack('>IIBBBBB', ihdr)
    if colour != 3:
        die('colour type %d - only palettised (3) is handled' % colour)
    if depth != 8:
        die('bit depth %d - only 8 is handled' % depth)
    if interlace:
        die('interlaced PNGs are not handled')
    if plte is None:
        die('palettised PNG with no PLTE')

    raw = zlib.decompress(idat)
    stride = w
    rows = []
    prev = bytearray(stride)

    def paeth(a, b, c):
        p = a + b - c
        pa, pb, pc = abs(p - a), abs(p - b), abs(p - c)
        return a if pa <= pb and pa <= pc else (b if pb <= pc else c)

    p = 0
    for y in range(h):
        f = raw[p]
        p += 1
        line = bytearray(raw[p:p + stride])
        p += stride
        if len(line) != stride:
            die('IDAT ends early at row %d' % y)
        for x in range(stride):
            a = line[x - 1] if x >= 1 else 0
            b = prev[x]
            c = prev[x - 1] if x >= 1 else 0
            if f == 0:
                pass
            elif f == 1:
                line[x] = (line[x] + a) & 255
            elif f == 2:
                line[x] = (line[x] + b) & 255
            elif f == 3:
                line[x] = (line[x] + (a + b) // 2) & 255
            elif f == 4:
                line[x] = (line[x] + paeth(a, b, c)) & 255
            else:
                die('row %d uses filter %d, which is not a PNG filter' % (y, f))
        rows.append(bytes(line))
        prev = line

    return w, h, plte, b''.join(rows)


def emit(path, src, w, h, plte, chunky):
    ncol = len(plte) // 3
    hi = max(chunky) if chunky else 0
    if hi >= ncol:
        die('pixel index %d but only %d palette entries' % (hi, ncol))

    out = []
    out.append('/***************************************************************************')
    out.append('')
    out.append(' MagicMenu - The Intuition Menus Enhancer')
    out.append(' Copyright (C) 2026 by Jan Zahurancik / AmiKit')
    out.append('')
    out.append(' This program is free software; you can redistribute it and/or modify')
    out.append(' it under the terms of the GNU General Public License as published by')
    out.append(' the Free Software Foundation; either version 2 of the License, or')
    out.append(' (at your option) any later version.')
    out.append('')
    out.append(' MagicMenu project:  https://github.com/AmiKit/MagicMenu')
    out.append('')
    out.append(' GENERATED FILE - do not edit. Remake it with')
    out.append('')
    out.append('   tools/png2banner.py %s %s' % (src, path))
    out.append('')
    out.append(' from %s.' % src)
    out.append(' The image is chunky, one byte per pixel; src/banner.c turns it into')
    out.append(' bitplanes when the window opens.')
    out.append('')
    out.append('***************************************************************************/')
    out.append('')
    out.append('#include "bannerdata.h"')
    out.append('')
    out.append('/* %d x %d pixels, %d palette entries. */' % (w, h, ncol))
    out.append('const UBYTE BannerChunky[BANNER_WIDTH * BANNER_HEIGHT] =')
    out.append('{')
    for i in range(0, len(chunky), 20):
        out.append('\t' + ','.join('%d' % b for b in chunky[i:i + 20]) + ',')
    out.append('};')
    out.append('')
    out.append('/* MUIA_Bitmap_SourceColors wants three ULONGs per colour, 32 bits per')
    out.append('   gun, so each 8-bit component is replicated across the whole word. */')
    out.append('const ULONG BannerColours[BANNER_COLOURS * 3] =')
    out.append('{')
    for k in range(ncol):
        r, g, b = plte[k * 3], plte[k * 3 + 1], plte[k * 3 + 2]
        out.append('\t0x%02x%02x%02x%02x,0x%02x%02x%02x%02x,0x%02x%02x%02x%02x,'
                   % (r, r, r, r, g, g, g, g, b, b, b, b))
    out.append('};')
    out.append('')

    open(path, 'w', newline='\n').write('\n'.join(out))

    hdr = path.rsplit('.', 1)[0] + '.h'
    depth = max(1, (ncol - 1).bit_length())
    hh = []
    hh.append('/* GENERATED FILE - see tools/png2banner.py. */')
    hh.append('')
    hh.append('#ifndef BANNERDATA_H')
    hh.append('#define BANNERDATA_H')
    hh.append('')
    hh.append('/* tools/bannertest.c compiles this on the build host, where there is')
    hh.append('   no exec/types.h. */')
    hh.append('#ifdef BANNER_HOST_TEST')
    hh.append('typedef unsigned char UBYTE;')
    hh.append('typedef unsigned int  ULONG;')
    hh.append('#else')
    hh.append('#include <exec/types.h>')
    hh.append('#endif')
    hh.append('')
    hh.append('#define BANNER_WIDTH   %d' % w)
    hh.append('#define BANNER_HEIGHT  %d' % h)
    hh.append('#define BANNER_DEPTH   %d' % depth)
    hh.append('#define BANNER_COLOURS %d' % ncol)
    hh.append('')
    hh.append('extern const UBYTE BannerChunky[BANNER_WIDTH * BANNER_HEIGHT];')
    hh.append('extern const ULONG BannerColours[BANNER_COLOURS * 3];')
    hh.append('')
    hh.append('#endif /* BANNERDATA_H */')
    hh.append('')
    open(hdr, 'w', newline='\n').write('\n'.join(hh))

    sys.stderr.write('png2banner: %s  %dx%d, %d colours, %d bytes of pixels\n'
                     % (path, w, h, ncol, len(chunky)))
    sys.stderr.write('png2banner: %s\n' % hdr)


def emit_planar(path, w, h, chunky, depth):
    """The bitplanes the C in src/banner.c is supposed to produce, computed
    here by a different route so that comparing the two means something."""
    bpr = ((w + 15) // 16) * 2
    planes = [bytearray(bpr * h) for _ in range(depth)]
    for y in range(h):
        base = y * bpr
        for x in range(w):
            v = chunky[y * w + x]
            if not v:
                continue
            byte = base + (x >> 3)
            bit = 0x80 >> (x & 7)
            for p in range(depth):
                if v >> p & 1:
                    planes[p][byte] |= bit
    open(path, 'wb').write(b''.join(bytes(p) for p in planes))
    sys.stderr.write('png2banner: %s  %d bytes of bitplanes\n'
                     % (path, bpr * h * depth))


def main():
    argv = sys.argv[1:]
    planar = False
    if argv and argv[0] == '--planar':
        planar = True
        argv = argv[1:]
    if len(argv) != 2:
        die('usage: png2banner.py [--planar] <in.png> <out.c|out.bin>')
    src, dst = argv
    w, h, plte, chunky = read_png(src)
    if planar:
        depth = max(1, (len(plte) // 3 - 1).bit_length())
        emit_planar(dst, w, h, chunky, depth)
    else:
        emit(dst, src, w, h, plte, chunky)


main()
