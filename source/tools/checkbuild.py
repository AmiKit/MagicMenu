#!/usr/bin/env python3
"""checkbuild.py - what the GCC build of MagicMenu must keep and nothing else would notice.

  1. Every SetFunction offset in wedge.c's PatchTable is in the binary as the
     plain LVO number, with no relocation on it: LoadSeg would add the load
     address to a relocated one and the commodity would patch a wrong vector.
  2. libnix opens no library before main() except dos.library: a base that
     the program does not define pulls in libstubs, which does.
  3. libnix's __stkinit is linked, or __stack is ignored.
  4. Both binaries carry their $VER.
  5. libnix's __stdiowin is not linked (edit.c and main.c set it to 0).
  6. prefsgui.o calls MUI_NewObject() out of line.

Run from the top of the tree after "make" (make checkbuild). Exit 1 on failure.
"""
import re
import struct
import sys

HUNK_CODE, HUNK_DATA, HUNK_BSS, HUNK_RELOC32, HUNK_SYMBOL, HUNK_DEBUG, HUNK_END = \
    0x3E9, 0x3EA, 0x3EB, 0x3EC, 0x3F0, 0x3F1, 0x3F2
SHORT_RELOCS = (0x3F7, 0x3FC)

failures = []


def check(ok, what):
    print('%s  %s' % ('PASS' if ok else 'FAIL', what))
    if not ok:
        failures.append(what)


def hunks(path):
    """[{'data': bytes, 'relocs': {offset}}] of a load file."""
    d = open(path, 'rb').read()
    L = lambda o: struct.unpack_from('>L', d, o)[0]
    W = lambda o: struct.unpack_from('>H', d, o)[0]
    if L(0) != 0x3F3:
        raise SystemExit('%s: not an Amiga executable' % path)
    o = 4
    while L(o):                                 # resident library names
        o += 4 + 4 * L(o)
    first, last = L(o + 8), L(o + 12)
    o += 16
    for _ in range(last - first + 1):
        o += 8 if L(o) >> 30 == 3 else 4
    out, cur = [], None
    while o < len(d):
        t = L(o) & 0x3FFFFFFF
        o += 4
        if t in (HUNK_CODE, HUNK_DATA, HUNK_BSS):
            n = L(o) * 4
            o += 4
            cur = {'data': d[o:o + n] if t != HUNK_BSS else b'', 'relocs': set()}
            out.append(cur)
            if t != HUNK_BSS:
                o += n
        elif t == HUNK_RELOC32:
            while L(o):
                cur['relocs'].update(L(o + 8 + 4 * i) for i in range(L(o)))
                o += 8 + 4 * L(o)
            o += 4
        elif t in SHORT_RELOCS:
            start = o
            while W(o):
                cur['relocs'].update(W(o + 4 + 2 * i) for i in range(W(o)))
                o += 4 + 2 * W(o)
            o += 2
            o += (o - start) % 4
        elif t == HUNK_SYMBOL:
            while L(o):
                o += 8 + 4 * (L(o) & 0xFFFFFF)
            o += 4
        elif t == HUNK_DEBUG:
            o += 4 + 4 * L(o)
        elif t != HUNK_END:
            raise SystemExit('%s: unknown hunk type %#x' % (path, t))
    return out


mm = hunks('release/MagicMenu')

# 1. PatchTable: 24-byte entries Base, Version, WedgeCode, Offset, NewRoutine, OldRoutine
table = re.search(r'PatchTable\[\]\s*=\s*\{(.*?)\};', open('src/wedge.c', encoding='latin-1').read(), re.S).group(1)
want = len(re.findall(r'\(LONG\)\s*&\s*LVO\w+', table))
found = None
for h in mm:
    b = h['data']
    for start in range(0, len(b) - 24, 2):
        n = 0
        while start + 24 * (n + 1) <= len(b):
            ver, off = struct.unpack_from('>lxxxxl', b, start + 24 * n + 4)
            if ver not in (37, 39) or not -4000 < off < 0:
                break
            n += 1
        if n == want:
            found = (h, start)
            break
    if found:
        break
check(found is not None, 'PatchTable found, %d entries' % want)
if found:
    h, start = found
    slots = [start + 24 * i for i in range(want)]
    check(not any(s + 12 in h['relocs'] for s in slots), 'no relocation on any SetFunction offset')
    check(all(s in h['relocs'] for s in slots), 'every PatchTable base pointer relocated')

for prog in ('MagicMenu', 'MagicMenuPrefs'):
    lmap = open('build/%s.map' % prog, encoding='latin-1').read()
    # 2. libstubs
    stubs = sorted(set(re.findall(r'libstubs\.a\(([^)]+)\)', lmap)))
    check(set(stubs) <= {'dos.o'}, '%s: libnix opens only dos.library before main() (%s)'
          % (prog, ', '.join(stubs) or 'none'))
    # 3. __stkinit
    check(re.search(r'\s__stkinit\s*$', lmap, re.M) is not None, '%s: __stkinit linked' % prog)
    # 4. $VER
    check(('$VER: %s ' % prog).encode() in open('release/' + prog, 'rb').read(), '%s: $VER present' % prog)
    # 5. __stdiowin = 0 kept: libnix's own one would open a console at Workbench start
    check('(__stdiowin.o)' not in lmap, '%s: no libnix __stdiowin' % prog)

# 6. MUI_NewObject() out of line: inlined, the SDK's version drops the tag list (Makefile,
#    prefsgui.o). jsr -30(a6) is then there once, in that function; inlined, dozens.
n = open('build/prefsgui.o', 'rb').read().count(b'\x4e\xae\xff\xe2')
check(n < 10, 'prefsgui.o: MUI_NewObject not inlined (%d jsr -30(a6))' % n)

if failures:
    print('checkbuild: %d FAILED' % len(failures))
    sys.exit(1)
print('checkbuild: all passed')
