/***************************************************************************

 MagicMenu - The Intuition Menus Enhancer
 Copyright (C) 1993-1997 by Martin Korndörfer
 Copyright (C) 1997-2001 by Olaf 'Olsen' Barthel
 Copyright (C) 2001-2009 by Stephan Rupprecht, Jens Langner
 Copyright (C) 2009      by MagicMenu Open Source Team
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

/* Magic Menu Prefs Header */

typedef unsigned char BOOLEAN;

struct RGBSet
{
  ULONG R, G, B;
};

struct MMPrefs
{
  ULONG mmp_Magic;
  LONG mmp_Version;

  UBYTE mmp_MenuType;

  BOOLEAN mmp_Enabled;
  BOOLEAN mmp_MarkSub;
  BOOLEAN mmp_DblBorder;
  BOOLEAN mmp_NonBlocking;
  BOOLEAN mmp_KCEnabled;
  BOOLEAN mmp_KCGoTop;
  BOOLEAN mmp_KCRAltRCommand;
  BOOLEAN mmp_PUCenter;
  BOOLEAN mmp_PreferScreenColours;
  BOOLEAN mmp_Delayed;
  BOOLEAN mmp_DrawFrames;
  BOOLEAN mmp_CastShadows;

  UBYTE mmp_PDMode;
  UBYTE mmp_PDLook;

  UBYTE mmp_PUMode;
  UBYTE mmp_PULook;

  char mmp_KCKeyStr[200];

  WORD mmp_Precision;

  struct RGBSet mmp_LightEdge;
  struct RGBSet mmp_DarkEdge;
  struct RGBSet mmp_Background;
  struct RGBSet mmp_TextCol;
  struct RGBSet mmp_HiCol;
  struct RGBSet mmp_FillCol;

  BOOLEAN mmp_Transparency;
  /* Unused, kept for the offsets behind it. */
  BOOLEAN mmp_HighlightDisabled;
  UBYTE mmp_SeparatorBarStyle;
  BOOLEAN mmp_VerifyPatches;
  BOOLEAN mmp_FixPatches;
  
  char mmp_BackFill[256];
  
  BOOLEAN mmp_PDTransparent;
  BOOLEAN mmp_TransHighlight;
  BOOLEAN mmp_TransBackfill;

  /* Only APPEND from here on; the editor indexes the six pens above as an
     array. MMPREFS_VERSION must NOT be bumped: RestoreData would reject
     every existing file. A missing or garbage value is clamped in
     common.c; mmp_ShadowCol relies on the MMPORT length guard
     (MMPREFS_SIZE_2X). */
  UBYTE mmp_ShadowDistance;   /* 1..MMP_SHADOW_DIST_MAX px */
  UBYTE mmp_ShadowIntensity;  /* 1..100 %, truecolour screens only */
  struct RGBSet mmp_ShadowCol;  /* palette screens only */

  /* The opening delay in units of MMP_DELAY_UNIT_MS; MMP_DELAY_OFF = none,
     0 = never written, the old mmp_Delayed decides. */
  UBYTE mmp_PDOpenDelay;      /* 1..MMP_DELAY_MAX */
  UBYTE mmp_PUOpenDelay;      /* 1..MMP_DELAY_MAX */

  /* An old global switch split per menu type: MMP_SPLIT_OFF/MMP_SPLIT_ON
     (separator style: Indented/Full width), MMP_SPLIT_UNSET = never
     written, the old one decides. The editor still writes the old fields
     for older versions. */
  UBYTE mmp_PDCenterBox,      mmp_PUCenterBox;
  UBYTE mmp_PDSeparatorStyle, mmp_PUSeparatorStyle;
  UBYTE mmp_PDMarkSub,        mmp_PUMarkSub;
  UBYTE mmp_PDDblBorder,      mmp_PUDblBorder;
  UBYTE mmp_PDDrawFrames,     mmp_PUDrawFrames;
  UBYTE mmp_PDCastShadows,    mmp_PUCastShadows;

  /* The shadow per menu type; 0 = never written, the global
     mmp_ShadowDistance/mmp_ShadowIntensity decides. */
  UBYTE mmp_PDShadowDist,     mmp_PUShadowDist;
  UBYTE mmp_PDShadowInt,      mmp_PUShadowInt;

  /* One of MMP_BG_*; 0 = never written, mmp_Transparency,
     mmp_PDTransparent and mmp_TransBackfill decide. */
  UBYTE mmp_PDBackground,     mmp_PUBackground;
  UBYTE mmp_PDSelColour,      mmp_PUSelColour;
};

/* Menu background, drawn by CreateBackgroundCover in misc.c. */
#define MMP_BG_UNSET      0
#define MMP_BG_COLOUR     1	/* flat menu colour, no cover at all       */
#define MMP_BG_SEE        2	/* blurred screen, tinted with Background  */
#define MMP_BG_IMAGE      3	/* the backdrop image, tiled and opaque    */
#define MMP_BG_SEEIMAGE   4	/* blurred screen, tinted with the image   */

/* The intensity is in percent. */
#define MMP_SHADOW_DIST_MIN     1
#define MMP_SHADOW_DIST_MAX     10
#define MMP_SHADOW_DIST_DEFAULT 2
#define MMP_SHADOW_INT_MIN      1
#define MMP_SHADOW_INT_MAX      100
#define MMP_SHADOW_INT_DEFAULT  25

/* What the pointer-settling test can resolve on IECLASS_TIMER events. */
#define MMP_DELAY_UNIT_MS       100
#define MMP_DELAY_MIN           1
#define MMP_DELAY_MAX           10
#define MMP_DELAY_DEFAULT       1
#define MMP_DELAY_OFF           255

/* The split per-menu-type switches above. */
#define MMP_SPLIT_UNSET         0
#define MMP_SPLIT_OFF           1
#define MMP_SPLIT_ON            2

enum
{
  MT_PULLDOWN,
  MT_POPUP,
  MT_AUTO
};

enum
{
  LOOK_2D,
  LOOK_3D,
  LOOK_MC
};

enum
{
  MODE_STD,
  MODE_STICKY,
  MODE_SELECT,
  MODE_KEYBOARD
};

/* MMPORT protocol: with MMC_GETCONFIG and MMC_NEWCONFIG, Arg2 is
   sizeof(struct MMPrefs) of the sender; 0 (before 3.0) means
   MMPREFS_SIZE_2X. */
struct MMMessage
{
  struct Message Message;

  ULONG Class;

  ULONG Arg1;
  ULONG Arg2;
  ULONG Arg3;

  APTR Ptr1;
  APTR Ptr2;
  APTR Ptr3;
};

enum
{
  MMC_VOID,
  MMC_NEWCONFIG,
  MMC_REMOVE,
  MMC_GETCONFIG,
  MMC_ENABLE
};

#define MMPORT_NAME "MagicMenu"

#define MMPREFS_MAGIC 20041970
#define MMPREFS_VERSION 2

/* Up to Transparency, the last item in the oldest file of this version. */
#define MMPREFS_MIN_ITEMS 37

/* Size of struct MMPrefs up to 2.35: the offset of the first field
   appended since. Keep mmp_ShadowDistance that field. */
#define MMPREFS_SIZE_2X ((ULONG)&(((struct MMPrefs *)0)->mmp_ShadowDistance))

/* common.c, linked into both programs. */
extern struct MMPrefs DefaultPrefs;

STRPTR GetCatalogText(ULONG ID, STRPTR Builtin);
VOID StartProgram(STRPTR Name, struct WBStartup *Startup);
VOID CreateBitMapFromImage(struct Image *Image, struct BitMap *BitMap);
VOID RecolourBitMap(struct BitMap *Src, struct BitMap *Dst, UBYTE *Mapping, LONG Width);
VOID ShowRequest(struct Window *Window, STRPTR Text, ...);
VOID DerivedColours(ULONG Pens[][3], ULONG Out[][3]);
BOOL SplitBool(UBYTE v, BOOL Legacy);
UBYTE ShadowDistance(struct MMPrefs *Prefs, BOOL PopUp);
UBYTE ShadowIntensity(struct MMPrefs *Prefs, BOOL PopUp);
UBYTE OpenDelay(struct MMPrefs *Prefs, BOOL PopUp);
UBYTE BackgroundMode(struct MMPrefs *Prefs, BOOL PopUp, BOOL HasImage);
