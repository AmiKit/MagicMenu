# Third-party headers

Nothing in this drawer is MagicMenu's own code. It is here so the project
builds without a separate SDK download; the licence of MagicMenu itself
(GPL-2.0, see `../../LICENSE`) does not apply to any of it.

| Files | Origin | Terms |
|:---:|:---:|:---:|
| `SDI_compiler.h` | SDI (Dirk Stöcker and others), 1.6, 2001 | The file's own header says `Distribution: PD`. |

`SDI_compiler.h` is not the stock file: it has four added lines
(`__ASM` and an empty `SAVEDS` for GCC and for vbcc), and the build needs
them.
