# MagicMenu 3
Enhanced Intuition menus - pop-up, sticky, transparent - for AmigaOS 2.04
and newer.

MagicMenu 3 is a new and improved version of the utility that has been
replacing Intuition's menus since 1993. Every setting that decides how a menu
looks can now be different for pull-down and pop-up menus. The preferences
editor has been rewritten in MUI. It is far easier to read than the old one,
and it greys out whatever cannot apply. Drop shadows are adjustable at last.
Most importantly, this release fixes the transparency bug that has been
leaving holes in transparent menus since 1999, along with many others. The
transparency and backdrop rendering also got measurably faster. Some thirty
more crashes, hangs and leaks were found and fixed. The full changelog is in
`ChangeLog`.

<img src="images/MagicMenuPrefsB.png" alt="The Background &amp; Colors tab, with the menu background cycle and the pen editor" width="590">

## Download

**[MagicMenu_3.3.lha](../../releases/latest)**

## What is new in 3.3 (December 2026)

- Sped up the first menu of programs with many menu items. On a 14 MHz
  68020, the menu bar opens almost twice as fast. The more items the
  program has, the bigger the gain.
- Menus larger than the screen now open on AmigaOS 3.0 and newer. They
  are cut off at the edge, as the system does it. Before, they did not
  open at all.
- Fixed two complete freezes. One came when you also clicked the left
  mouse button on a title bar while the menu was still opening. The
  other came in blocking mode, while another commodity was waiting for
  the screen.
- Fixed damaged memory and crashes on AmigaOS 3.2 in blocking mode. It
  happened when a menu opened while you held a button in a window, or
  while a program was moving a slider.
- Fixed saving the preferences to an almost full disk. The file was cut
  short without a word. Now a window tells you, and your old settings
  stay.
- Fixed MagicMenu seeming to vanish, with the plain system menu in its
  place. It happened when Ctrl, Alt, an Amiga key or the middle mouse
  button stayed "pressed" after you let it go, as can happen in an
  emulator. Now MagicMenu opens its menu anyway. Holding Alt or Ctrl
  therefore no longer calls the system menu.
- Fixed two faults with MUI 5. The system menu opened in the windows of
  MUI 5 programs instead of MagicMenu's, and the preferences editor
  could start with a warning about its stack.
- Fixed a menu choice going to the wrong program. It happened when
  another program activated its window while the menu was open.
- Fixed MagicMenu quitting by itself when memory ran out. Now only that
  one menu does not open.
- Fixed MagicMenu switching itself off without a word. It happened with
  Verify patches on and Fix patches off, when another program patched
  the same system functions. Now it stays on, or tells you why not.
- Fixed two faults with the keyboard. Right Amiga + Right Alt opened the
  system menu when Caps Lock was on, and a middle click chose an item in
  a menu opened with the keyboard.
- Fixed the hotkey of the preferences editor doing nothing without MUI.
  Now a window tells you what is missing.

## What is new in 3.2 (December 2026)

### ENHANCEMENTS
- Sped up transparent menus. They open about three times as fast, and
  moving the pointer over their items is about twice as fast.
- Sped up the menu bar in the Multicolor 3D style on Amigas without a
  graphics card. In 256 colors on an A1200, it opens about three times
  as fast.
- Sped up the start of the editor when it shows the built-in banner.
  Its window opens about 1.5 seconds sooner on a 14 MHz 68020.
- MagicMenu now takes about 38 KB less memory. It is built with a newer
  compiler, GCC 16. While no menu is open, it needs no chip memory.

### FIXES IN MAGICMENU
- Fixed complete freezes of the mouse and keyboard. One came when
  another commodity brought a window to the front while a menu was
  open. Another came when you switched screens just as a menu closed
  or a program opened a screen.
- Fixed random crashes on AmigaOS 2.x. Each time you opened a menu in a
  3D style, MagicMenu wrote into memory that is not its own.
- Fixed rare crashes when you quit MagicMenu, in blocking mode, and with
  programs that have their own symbols in their menus.
- Fixed MagicMenu not starting with the Amiga on a plain AmigaOS. The
  system could not read its DualPNG icon, so the installer now uses the
  MagicWB one there. In Greek, it no longer stops with an error.
- Fixed MagicMenu doing nothing when you quit it and started it again.
  It happened when another program had patched the same system functions
  in the meantime.
- Fixed a loss of memory on AmigaOS 3.2 when a window closed.
- Fixed menus that stayed open after a quick click of the menu button
  on a busy Amiga.
- Fixed items under the pointer. In transparent menus the old text
  showed through, pictures disappeared in the Multicolor 3D style, and
  smooth text got bolder each time in the other two styles.
- Fixed wrong colors in menus. The backdrop image was only colored
  stripes on AmigaOS 3.1, the shadow was wrong before AmigaOS 3.2, and a
  black background came up gray in the Multicolor 3D style.
- Fixed shortcuts and submenu markers on AmigaOS 3.2. An arrow now
  stands for Shift, and the marker no longer disappears when you set it
  to Text.
- Fixed titles that were cut off in pop-up menus with a large font.
- Fixed choosing a menu item by letters such as Á or Ö.

### FIXES IN MAGICMENUPREFS
- Fixed two crashes. One took the whole Amiga down with MUI 5, when you
  chose Hide Interface in Exchange while the editor was still starting.
  The other came when you opened About after you had iconified the
  editor.
- Fixed saving the preferences to a full disk. It could cost you your
  old settings.
- Fixed the hotkey, the Test button and presets. The hotkey now brings
  an iconified editor back, the first click on Test works when MagicMenu
  is not running, and a double-click on a saved preset works while the
  editor is open.
- Fixed the editor switching MagicMenu on when you had switched it off
  in Exchange.

## What is new in 3.1 (15th August 2026)

MagicMenuPrefs now fits itself to the screen. On screens smaller
than 800x600 it drops the built-in banner and puts the pages behind
scrollbars (thanks to Mikhail's report). If nothing can open, the
editor tells you why.

The installer is now smarter and can handle older installations of
MagicMenu. It can also quit a running MagicMenu before the new one
is delivered. MagicMenu takes a QUIT argument from the Shell, which
is how it does that.

The installer speaks English and sixteen other languages. The
catalogs themselves have been updated too. Thanks to Philipp Lonke
for testing.

## What is new in 3.0 (22nd July 2026)

### EACH MENU TYPE HAS ITS OWN SETTINGS
Pull-down and pop-up menus each get their own column, so the two can be styled
completely independently: menu style, recessed look, menu control, opening
delay, selection frame, separator bars, submenu marker, centering, and drop
shadows down to their distance and intensity. The old three-way Type cycle
became two enable checkmarks heading those columns; with both ticked the
pointer position picks the menu, exactly as before. Existing configurations
map over unchanged.

### A MUI PREFERENCES EDITOR
The preferences editor has been rewritten from the ground up in MUI, with the
emphasis on clarity. Each setting is a row, with the pull-down and pop-up
columns side by side, so you can see at a glance where the two menu types
differ. Every gadget carries bubble help that explains what it does.

Just as important, anything that cannot take effect is greyed out while you
work. Switch a menu type off and its whole column goes with it. Pick a look
that does not use the configurable pens and the colour settings grey out.
Turn drop shadows off and the distance and intensity sliders follow. You are
never left wondering whether the setting you just changed is doing anything.

<img src="images/MagicMenuPrefsA.png" alt="The Look &amp; Feel tab: one row per setting, one column per menu type, and everything that cannot apply greyed out" width="590">

MUI 3.8 is enough: on real hardware it is much lighter than MUI 5, so that is
what most people run there, and MagicMenu respects it.

The 256-color banner is built into the editor. It only shows on screens with
256 colors or more.

If you want to use your own banner, put a `magicmenuprefs.pic` next to
MagicMenuPrefs. The image file can be any format your datatypes support, and
MagicMenuPrefs will always display it - regardless of screen depth. If the
format is not recognized, the built-in banner comes back.

Three things left the configuration tabs altogether. Non-blocking mode and
the Verify and Fix patches switches moved into the editor's own Settings
menu, where they belong - none of them is a setting for how a menu looks.
Create icons is gone as a gadget and is controlled purely by the
`CREATEICONS` tooltype now, the way every other preferences editor on the
system does it.

### ADJUSTABLE DROP SHADOWS
The shadow is no longer take it or leave it. How far it extends is a slider,
from 1 to 10 pixels. How dark it is, is a second one, from 1 to 100 per cent -
that one works on truecolor screens, where the shadow darkens the real pixels
underneath; on a palette screen a dedicated Shadow pen does the job instead.
Both sliders are per menu type, like everything else on that tab.

The old "floats higher" effect is gone with them. MagicMenu used to deepen
the shadow as the menus nested, so a menu bar strip, its menu and its submenu
cast 3, 5 and 7 pixels whatever you had asked for. Every box now casts the
shadow you chose, and how far it reaches and how dark it is are both yours to
set.

### TRANSPARENCY BUG FROM 1999 FIXED
Transparency arrived in MagicMenu 2.26 in 1999, and it carried a bug from the
very start: open a
transparent menu, move along to another title, and the new menu came up with
blank patches in its background - exactly where the previous one had been.
MagicMenu took its picture of the screen before the applications underneath
had a chance to paint back over the hole the closed menu left behind.

After more than a quarter of a century of happy and undisturbed service, that
bug has been sent into retirement. :)

### ONE CYCLE FOR THE MENU BACKGROUND
Solid Color, Transparent, Image or Transparent Image, per menu type. Those
four are the only things the renderer has ever been able to do, but three
separate switches expressed them between them, and could also express
combinations that did nothing - which is why "Allow transparency" could not be
switched off while a backdrop was loaded.

### AN OPENING DELAY YOU CAN SET
From Off through 100 to 1000 milliseconds, separately for each menu type,
instead of a single on/off switch. The two are worth setting apart because
they are swept differently: a pull-down bar is crossed horizontally and every
direction of travel counts, while a pop-up strip is a vertical list where only
vertical travel reads as being on the way somewhere.

### STABILITY
These are the fixes that matter:

- A `Forbid()` was left permanently in force, so multitasking never resumed.
- The menu item renderer could enter an endless loop.
- Memory was taken from one allocator and handed back to another, and static
  images were freed into the memory pool.
- Teardown ordering could park foreign tasks on semaphores that were being
  destroyed underneath them.
- The colour remap tables were read out of bounds.
- A catalog id shift would have mistranslated 67 strings for every non-English
  user who still had a 2.x catalog installed.
- The preferences window ignored the screen it was told to open on, which also
  made the `PUBSCREEN` tooltype inert.
- The opening delay applied only to the first box of a quiet stretch.
- Drop shadows were drawn at half the configured intensity at distance 1.
- The blocking-mode renderer ignored the Shadow pen entirely.
- `MMPORT` read past the end of a 2.x peer's structure.
- A green colour component was clamped against blue's bound.
- The whole multicolour look was lost when the shadow pen alone could not be
  allocated.
- A dozen controls were greyed out while still in use, or editable while
  having no effect.

<img src="images/MagicMenuPrefsC.png" alt="The Keyboard tab, with the bubble help hint at the foot" width="590">

## Requirements

- **AmigaOS 2.04** or newer. The multicolor 3D look and the editor's color
  controls need 3.0.
- **MUI 3.8** or newer (muimaster.library 19+) for the preferences editor.
  MUI 5 is a free download: https://muidev.de
- **Free colors** for the editor's color controls. If the Workbench screen
  has too few, the editor opens its own screen with 32 colors.

If another program needs the right mouse button, too, such as DepthMenu,
and MagicMenu opens its menu instead, add the tooltype `CX_PRIORITY=-1`
to the icon of MagicMenu. The installer replaces the icon, so add it
again after an update.

Tested on AmiKit: AmigaOS 3.x, 68020, 32-bit truecolor RTG, no crashes.

Also tested in emulators: AmigaOS 2.04 on a 68000 with ECS, AmigaOS 3.1,
3.9 and 3.2.2 on a 68020 with AGA. Reports from real machines are welcome:
https://github.com/AmiKit/MagicMenu/issues

## Building

Cross-build on Linux or WSL: run `make` in `source`. The compiler is GCC 16
for AmigaOS 3. It runs from a Docker image, see `source/tools/gcc16.sh`. The
assembler parts need vasm, and the editor needs the MUI 5 SDK. The header of
the `Makefile` lists the expected layout. The commodity alone -
`make MagicMenu` - needs no MUI SDK.

The rest of the release is built on the host, and each step wants a tool of
its own: `make` itself needs awk, `make catalogs` a host C compiler,
`make readme` python3 and `make archive` `jlha` from jlha-utils. The `lha` in
most distributions today is Lhasa, which only extracts, and which drops
non-ASCII file names when it does. `make checkcatalogs` verifies the built
catalogs against the generated header and the installer, and needs python3.

`make checkbuild` checks the binaries for what a compiler change could break
without anyone noticing: the patch offsets and the program start. `make dist`
runs both checks and `make readme` first. Until November 2026 MagicMenu was
built with vbcc.

## Thanks

MagicMenu is Martin Korndörfer's program. He wrote it between 1993 and 1997,
and Olaf 'Olsen' Barthel, Stephan Rupprecht and Jens 'Damato' Langner carried
it from there to 2.35. Version 3.0 exists only because they put the sources
under the GPL and left them in a state anyone could pick up. The artwork is
Mario 'padrino' Cattaneo's, and it is still what gives the multicolour look
its character.

MagicMenu up to 2.35 (1993-2010) by Martin Korndörfer, Olaf Barthel,
Stephan Rupprecht and Jens Langner. Their work, its full history and the
original release archives are at https://github.com/jens-maus/magicmenu -
this repository begins at 3.0.

MagicMenu 3 (2026) by Ján Zahurančík / AmiKit,
https://www.amikit.amiga.sk

The DualPNG icons are by Ken E. Lester, Jr. (the original icons are kept
beside them for anyone who prefers the older look).

Released under the GNU General Public License, version 2 or later. See
`LICENSE`. The complete source for this release is at
https://github.com/AmiKit/MagicMenu - you are entitled to the source of any
binary you receive.

## Disclaimer

THIS SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED. YOU USE IT AT YOUR OWN RISK. THE AUTHORS ARE NOT LIABLE FOR ANY
DAMAGE OR LOSS OF DATA THAT ITS USE MAY CAUSE.
