# -*- coding: utf-8 -*-
"""mkreadme - build install/MagicMenu.readme out of README.md.

This prepends install/aminet-header.txt with the Aminet fields and renders
README.md as plain text.

    make readme

Aminet wants lines of at most 78 columns ending with LF. The text is Latin-1,
like the Amiga.
"""
import io, os, re, sys, textwrap

R = os.environ.get('MAGICMENU', os.getcwd().rstrip('/') + '/')
SRC = R + '../README.md'
# Every header field sits on ONE line: Aminet's parser glues a wrapped
# continuation line to the wrong field.
HEAD = R + 'install/aminet-header.txt'
OUT = R + 'install/MagicMenu.readme'
WIDTH = 76


def inline(t):
    """Strip the markdown that only makes sense on a web page."""
    t = re.sub(r'\[([^\]]+)\]\([^)]+\)', r'\1', t)     # [text](url)
    t = re.sub(r'\*\*([^*]+)\*\*', r'\1', t)           # bold
    t = re.sub(r'(?<!`)`([^`]+)`(?!`)', r'\1', t)      # code spans
    t = t.replace('&amp;', '&').replace('&lt;', '<').replace('&gt;', '>')
    return t


def render(md):
    out, para, bullet = [], [], []
    drop = [False]     # the tagline under the title belongs on the web page

    def flush_para():
        if para:
            if drop[0]:
                drop[0] = False
            else:
                out.append(textwrap.fill(' '.join(para), WIDTH))
                out.append('')
            del para[:]

    def flush_bullet():
        if bullet:
            out.append(textwrap.fill(' '.join(bullet), WIDTH,
                                     initial_indent='- ',
                                     subsequent_indent='  '))
            out.append('')      # or a heading follows with no blank line
            del bullet[:]

    for raw in md.split('\n'):
        line = raw.rstrip()

        if line.startswith('# '):
            drop[0] = True     # ...and so does the line right under it
            continue
        if line.startswith('<img'):
            continue

        if line.startswith('## ') or line.startswith('### '):
            flush_bullet(); flush_para()
            title = inline(line.lstrip('#').strip())
            if line.startswith('## '):
                # A date in brackets keeps its case.
                head, sep, rest = title.partition(' (')
                title = head.upper() + sep + rest
            out.append(title)
            out.append(('=' if line.startswith('## ') else '-') * len(title))
            out.append('')
            continue

        if line.startswith('- '):
            flush_para(); flush_bullet()
            bullet.append(inline(line[2:].strip()))
            continue

        if bullet and line.startswith('  '):
            bullet.append(inline(line.strip()))
            continue

        flush_bullet()

        if not line:
            flush_para()
            continue

        para.append(inline(line))

    flush_bullet(); flush_para()

    text = '\n'.join(out)
    text = re.sub(r'\n{3,}', '\n\n', text)
    return text.strip() + '\n'


md = io.open(SRC, encoding='utf-8', newline='').read()
# The archive needs no link to itself.
md = re.sub(r'(?ms)^## Download\n.*?(?=^## )', '', md)
head = io.open(HEAD, encoding='latin-1', newline='').read()
# On the Amiga the name is written in plain letters.
body = render(md).replace('Ján Zahurančík', 'Jan Zahurancik')

# The text starts with the description, without the heading and the tagline.
text = head.rstrip('\n') + '\n\n' + body
data = text.encode('latin-1')
# Unchanged: the file keeps its date.
if not os.path.exists(OUT) or io.open(OUT, 'rb').read() != data:
    io.open(OUT, 'wb').write(data)

bad = [(i + 1, len(l)) for i, l in enumerate(text.split('\n')) if len(l) > 78]
if bad:
    sys.stderr.write('mkreadme: lines over 78 columns: %r\n' % bad)
    raise SystemExit(1)
print('%s  (%d lines, longest %d)'
      % (OUT, text.count('\n'), max(len(l) for l in text.split('\n'))))
