# -*- coding: utf-8 -*-
"""Acceptance test for tools/ct2catalog.

  1. the catalog is structurally sound IFF - sizes consistent, STRS entries
     4-aligned and each string NUL terminated
  2. every id in it is the id cd2h.awk gives the same symbol, i.e. the
     catalog agrees with the header the program was compiled against, and
     the text is the .ct text with escapes decoded
  3. a translation uses the RawDoFmt conversions of the English text
  4. install/Install copies each drawer to the language name of its .ct
"""
import io, re, struct, glob, os, sys

REPO = os.environ.get('MAGICMENU', os.getcwd().rstrip('/') + '/')
ENC = {'polski': 'iso-8859-2', 'czech': 'iso-8859-2',
       'slovak': 'iso-8859-2', 'magyar': 'iso-8859-2',
       'turkce': 'iso-8859-9', 'greek': 'iso-8859-7'}

SIMPLE = {'n': '\n', 't': '\t', 'r': '\r', 'b': '\b', 'f': '\f',
          'v': '\v', 'e': '\x1b', 'a': '\x07',
          '\\': '\\', '"': '"', "'": "'"}


def unesc(s):
    out = []
    i = 0
    while i < len(s):
        if s[i] != '\\':
            out.append(s[i]); i += 1; continue
        i += 1
        if i >= len(s):
            out.append('\\'); break
        c = s[i]
        if c in SIMPLE:
            out.append(SIMPLE[c]); i += 1
        elif c in 'xX':
            i += 1; v = ''
            while len(v) < 2 and i < len(s) and s[i] in '0123456789abcdefABCDEF':
                v += s[i]; i += 1
            out.append(chr(int(v, 16)) if v else '\\x')
        elif c in '01234567':
            v = ''
            while len(v) < 3 and i < len(s) and s[i] in '01234567':
                v += s[i]; i += 1
            out.append(chr(int(v, 8)))
        else:
            out.append('\\' + c); i += 1
    return ''.join(out)


def texts(path, enc):
    """MSG_ symbol -> decoded text, from a .cd or a .ct."""
    lines = io.open(path, encoding=enc, newline='').read().split('\n')
    out = {}
    for i, l in enumerate(lines):
        m = re.match(r'^(MSG_[A-Z0-9_]+)', l)
        if not (m and i + 1 < len(lines)):
            continue
        # A trailing backslash continues the string, as in tools/ct2catalog.c
        # and tools/cd2h.awk.
        raw = lines[i + 1]
        j = i + 1
        while raw.endswith('\\') and j + 1 < len(lines):
            raw = raw[:-1] + lines[j + 1]
            j += 1
        if raw.strip():
            out[m.group(1)] = unesc(raw)
    return out


# RawDoFmt conversions. A translation must use the English ones in the same
# order: a %s where English has %ld reads a number as a pointer and crashes.
# Dropping trailing ones is safe (the extra arguments are ignored), so that
# is only a warning.
FMT = re.compile(r'%(?:%|-?\d*(?:\.\d+)?(l?[bcdsuxX]))')


def convs(t):
    return [m for m in FMT.findall(t) if m]


def parse(path):
    b = io.open(path, 'rb').read()
    assert b[:4] == b'FORM', 'not IFF'
    assert b[8:12] == b'CTLG', 'not CTLG'
    assert 8 + struct.unpack('>I', b[4:8])[0] == len(b), 'FORM size wrong'
    out, hdr, off = {}, {}, 12
    while off < len(b) - 8:
        cid = b[off:off + 4]
        clen = struct.unpack('>I', b[off + 4:off + 8])[0]
        d = b[off + 8:off + 8 + clen]
        if cid == b'STRS':
            o = 0
            while o + 8 <= len(d):
                sid, slen = struct.unpack('>II', d[o:o + 8])
                s = d[o + 8:o + 8 + slen]
                assert s.endswith(b'\x00'), 'id %d not terminated' % sid
                out[sid] = s[:-1]
                o += 8 + slen + ((-(8 + slen)) % 4)
            assert o == len(d), 'STRS has %d trailing bytes' % (len(d) - o)
        else:
            hdr[cid.decode()] = d
        off += 8 + clen + (clen & 1)
    assert off == len(b), 'chunk sizes do not add up'
    return hdr, out


hdr_h = io.open(REPO + 'src/locale/magicmenu.h', encoding='latin-1').read()
ids = dict((m.group(1), int(m.group(2)))
           for m in re.finditer(r'^#define (MSG_[A-Z0-9_]+)\s+(\d+)', hdr_h, re.M))
if not ids:
    sys.stderr.write('src/locale/magicmenu.h holds no ids at all\n')
    raise SystemExit(2)
print('the header assigns %d ids' % len(ids))

english = texts(REPO + 'locale/MagicMenu.cd', 'iso-8859-1')

lang2 = {}
for f in sorted(glob.glob(REPO + 'locale/*.ct')):
    stem = os.path.basename(f)[:-3]
    enc = ENC.get(stem, 'iso-8859-1')
    txt = io.open(f, encoding=enc, newline='').read()
    m = re.search(r'^## language[ \t]*(.*)$', txt, re.M)
    nm = m.group(1).strip() if (m and m.group(1).strip()) else stem
    lang2[nm.encode(enc)] = (f, enc, stem)

bad = tot = 0
for p in sorted(glob.glob(REPO.encode() + b'release/Catalogs/*/MagicMenu.catalog')):
    # By the LANG chunk, not the directory name: a Windows drive mounted into
    # WSL mangles names that are not ASCII.
    try:
        hdr, cat = parse(p)
    except AssertionError as e:
        print('  %-12s STRUCTURE FAILED: %s' % (p, e)); bad += 1; continue
    lang = hdr.get('LANG', b'').rstrip(b'\0')
    if lang not in lang2:
        print('  %-12s LANG %r matches no .ct' % (p.split(b'/')[-2], lang))
        bad += 1
        continue
    f, enc, stem = lang2[lang]
    ct = texts(f, enc)

    errs = []
    for sym, txt in ct.items():
        if sym not in ids:
            continue
        i = ids[sym]
        want = txt.rstrip('\0').encode(enc)
        if not want:
            continue
        if i not in cat:
            errs.append('%s id=%d missing' % (sym, i))
        elif cat[i] != want:
            errs.append('%s id=%d %r != %r' % (sym, i, cat[i][:24], want[:24]))

        e, t = convs(english.get(sym, '')), convs(txt)
        if t != e[:len(t)]:
            errs.append('%s uses %s, English %s' % (sym, t, e))
        elif len(t) < len(e):
            print('  %-12s warning: %s drops %s' % (stem, sym, e[len(t):]))

    if 'CSET' not in hdr:
        errs.append('no CSET chunk')
    # Our drawers are named after the .ct file (see the Makefile),
    # install/Install copies them to the language name.
    drawer = p.split(b'/')[-2].decode('ascii', 'replace')
    if drawer != stem:
        errs.append('drawer %r is not the .ct name %r' % (drawer, stem))
    print('  %-12s %-11s %3d strings  %s'
          % (stem, enc, len(cat), 'OK' if not errs else 'FAIL ' + str(errs[:1])))
    bad += len(errs)
    tot += len(cat)

# install/Install copies each drawer to the language's real name. Both must be
# the ones of the .ct, or the catalog is never found.
inst = set(re.findall(rb'\(set cat-from "([^"]+)"\)\s+\(set cat-to "([^"]+)"\)',
                      io.open(REPO + 'install/Install', 'rb').read()))
for pair in inst ^ set((stem.encode(), lang) for lang, (f, enc, stem) in lang2.items()):
    print('  install/Install and locale/*.ct disagree on %r -> %r' % pair)
    bad += 1

if tot == 0:
    sys.stderr.write('no catalogs were found under %s - nothing was checked, '
                     'which is not the same as everything being right\n'
                     % (REPO + 'release/Catalogs'))
    raise SystemExit(2)
print('%d strings checked, %d mismatches' % (tot, bad))
sys.exit(1 if bad else 0)
