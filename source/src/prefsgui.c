/*
** MagicMenu - The Intuition Menus Enhancer
** Copyright (C) 1993-1997 by Martin Korndoerfer
** Copyright (C) 1997-2001 by Olaf 'Olsen' Barthel
** Copyright (C) 2001-2009 by Stephan Rupprecht, Jens Langner
** Copyright (C) 2009      by MagicMenu Open Source Team
**
** This program is free software; you can redistribute it and/or modify
** it under the terms of the GNU General Public License as published by
** the Free Software Foundation; either version 2 of the License, or
** (at your option) any later version.
**
** This program is distributed in the hope that it will be useful,
** but WITHOUT ANY WARRANTY; without even the implied warranty of
** MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
** GNU General Public License for more details.
**
** MagicMenuPrefs MUI GUI. The logic (prefs IO, commodity port protocol,
** sample rendering, pen allocation) stays in edit.c and is reached through
** prefsgui.h.
**
** Runs on MUI 3.8 or newer (MMPREFS_MUI_MINVER below). Compiled against
** the MUI 5 SDK, but every symbol used here is V4..V11. Only Dtpic.mui,
** for a banner file of the user, comes with MUI 4. Without it or the file
** the built-in banner is shown.
*/

#include "system_headers.h"

#define CATCOMP_NUMBERS
#include "locale/magicmenu.h"

#include "MagicMenuPrefs_rev.h"
#include "defines.h"
#include "prefs.h"

/* system_headers.h declares no library bases, the inline functions of the
   MUI SDK need these. */
extern struct ExecBase		*SysBase;
extern struct Library		*DOSBase;
extern struct IntuitionBase	*IntuitionBase;
extern struct GfxBase		*GfxBase;
extern struct Library		*UtilityBase;
extern struct Library		*AslBase;
extern struct Library		*LocaleBase;
extern struct Library		*IconBase;
extern struct Library		*MUIMasterBase;

#include <intuition/classes.h>
#include <libraries/mui.h>
#include <proto/muimaster.h>

#include "prefsgui.h"
#include "bannerdata.h"
#include "banner.h"

/* muimaster.library V19 is MUI 3.8, the supported minimum, V20 MUI 4, V21
   MUI 5.0. */
#define MMPREFS_MUI_MINVER 19

/* A picture beside MagicMenuPrefs that replaces the built-in banner, in
   any format a picture datatype can open. */
#define BANNER_USER_PIC ((STRPTR)"PROGDIR:magicmenuprefs.pic")

/* The built-in banner has 256 colours: on fewer it would take the pens of
   the sample menu. */
#define BANNER_MIN_DEPTH 8

struct Library *MUIMasterBase;

/* Open only inside FileHoldsAPicture(). Global for the library calls. */
struct Library *DataTypesBase;

/* Application/window object tree. */
STATIC Object *App, *Win;

/* Bitmap.mui reads it for as long as the object lives: MUIGUI_Close frees
   it after the object. */
STATIC struct BitMap *BannerBitMap;

/* Look page */
STATIC Object *PDMode, *PDLook;
STATIC Object *PUMode, *PULook, *PUCenter;
STATIC Object *BackFillStr, *GetFile;
STATIC Object *PDCenter;
STATIC Object *PDSep, *PUSep, *PDMarkSub, *PUMarkSub, *PDDbl, *PUDbl;
STATIC Object *PDFrames, *PUFrames, *PDShadows, *PUShadows;
STATIC Object *PDEnable, *PUEnable, *PDDelaySl, *PUDelaySl;
STATIC Object *PDBackground, *PUBackground, *PDSelColour, *PUSelColour;

/* Keyboard page */
STATIC Object *KCEnabled, *KCGoTop, *KCRAltRCommand, *KCKeyStr;

/* Colour page (only when GotPens) */
STATIC Object *SampleObj, *WhichPenObj, *ColorAdj, *PrecisionObj;
STATIC Object *PDShadowDist, *PUShadowDist, *PDShadowInt, *PUShadowInt;
STATIC Object *PreferScreenColours;

/* Buttons */
STATIC Object *SaveBtn, *UseBtn, *TestBtn, *CancelBtn;

/* Return ids for the NewInput loop. */
enum
{
	RID_Save = 1,
	RID_Use,
	RID_Test,
	RID_Cancel,
	RID_GetFile,
	RID_WhichPen,
	RID_ColorChanged,
	RID_DepsChanged,
	RID_PDEnable,
	RID_PUEnable,
	RID_MenOpen,
	RID_MenSaveAs,
	RID_MenAbout,
	RID_MenReset,
	RID_MenLastSaved,
	RID_MenRestore
};

/* Menu item objects we need to read state back from. */
STATIC Object *MenVerifyPatchesObj, *MenFixPatchesObj, *MenNonBlockingObj;

/* The pen precisions ObtainBestPen knows, in the order of the cycle. */
STATIC CONST LONG PrecisionValue[4] =
{
	PRECISION_EXACT, PRECISION_IMAGE, PRECISION_ICON, PRECISION_GUI
};

STATIC LONG
PrecisionToIndex(LONG Value)
{
	/* A prefs file can hold any value between the four. */
	if(Value == PRECISION_EXACT)
		return(0);
	if(Value >= PRECISION_IMAGE && Value < PRECISION_ICON)
		return(1);
	if(Value >= PRECISION_ICON && Value < PRECISION_GUI)
		return(2);
	return(3);
}

/* Every label column is as wide as this label: the drop-downs of all
   sections line up. */
STATIC STRPTR WidestGadLabel;

/* Built from the catalog once; MUI keeps the pointers. */
STATIC STRPTR PageTitles[4];
STATIC STRPTR UsageLabels[4];
STATIC STRPTR LookLabels[4];
STATIC STRPTR StyleLabels[3];
STATIC STRPTR YesNoLabels[3];
STATIC STRPTR MarkerLabels[3];
STATIC STRPTR BackgroundLabels[5];
STATIC STRPTR SelColourLabels[3];
STATIC STRPTR PenNames[8];
STATIC STRPTR PrecisionLabels[5];

STATIC VOID
BuildLabelArrays(VOID)
{
	PageTitles[0] = GetString(MSG_PAGELABEL1_TXT);
	/* The colour controls, and their half of the title, exist only
	   with allocated pens. */
	PageTitles[1] = GetString(GotPens ? MSG_PAGELABEL5_TXT : MSG_PAGELABEL4_TXT);
	PageTitles[2] = GetString(MSG_PAGELABEL2_TXT);
	PageTitles[3] = NULL;

	UsageLabels[0] = GetString(MSG_USAGELABEL1_TXT);
	UsageLabels[1] = GetString(MSG_USAGELABEL2_TXT);
	UsageLabels[2] = GetString(MSG_USAGELABEL3_TXT);
	UsageLabels[3] = NULL;

	LookLabels[0] = GetString(MSG_LOOKLABEL1_TXT);
	LookLabels[1] = GetString(MSG_LOOKLABEL2_TXT);
	LookLabels[2] = GetString(MSG_LOOKLABEL3_TXT);
	LookLabels[3] = NULL;

	StyleLabels[0] = GetString(MSG_SEPARATOR_STYLE1_TXT);
	StyleLabels[1] = GetString(MSG_SEPARATOR_STYLE2_TXT);
	StyleLabels[2] = NULL;

	/* Yes first: use these cycles only through YesNoIdx/YesNoOn. */
	YesNoLabels[0] = GetString(MSG_YES_TXT);
	YesNoLabels[1] = GetString(MSG_NO_TXT);
	YesNoLabels[2] = NULL;

	/* Not Yes/No: the character the application drew, or the image
	   MagicMenu substitutes. */
	MarkerLabels[0] = GetString(MSG_MARKER_TEXT_TXT);
	MarkerLabels[1] = GetString(MSG_MARKER_REAL_TXT);
	MarkerLabels[2] = NULL;

	/* The states of CreateBackgroundCover in misc.c. */
	BackgroundLabels[0] = GetString(MSG_BG_COLOUR_TXT);
	BackgroundLabels[1] = GetString(MSG_BG_SEE_TXT);
	BackgroundLabels[2] = GetString(MSG_BG_IMAGE_TXT);
	BackgroundLabels[3] = GetString(MSG_BG_SEEIMAGE_TXT);
	BackgroundLabels[4] = NULL;

	/* Not Yes/No: one names what happens, the other the pen that does
	   it. */
	SelColourLabels[0] = GetString(MSG_SEL_HIGHLIGHTED_TXT);
	SelColourLabels[1] = GetString(MSG_SEL_FILLPEN_TXT);
	SelColourLabels[2] = NULL;

	PenNames[0] = GetString(MSG_BRIGHT_EDGES_TXT);
	PenNames[1] = GetString(MSG_DARK_EDGES_TXT);
	PenNames[2] = GetString(MSG_BACKGROUND_TXT);
	PenNames[3] = GetString(MSG_TEXT_TXT);
	PenNames[4] = GetString(MSG_SELECTED_TEXT_TXT);
	PenNames[5] = GetString(MSG_SELECTED_BACKGROUND_TXT);
	PenNames[6] = GetString(MSG_SHADOW_TXT);
	PenNames[7] = NULL;

	{
		STATIC CONST ULONG ids[] =
		{
			MSG_USAGE_GAD, MSG_LOOK_GAD, MSG_DELAY_GAD,
			MSG_CENTER_GAD, MSG_SEPARATOR_STYLE_GAD,
			MSG_MARK_SUBMENUS_GAD, MSG_DOUBLE_BORDERS_GAD,
			MSG_DRAW_FRAME_GAD, MSG_CAST_DROP_SHADOWS_GAD,
			MSG_BACKFILL_GAD,
			MSG_SHADOW_DISTANCE_GAD, MSG_SHADOW_INTENSITY_GAD
		};
		LONG i;

		WidestGadLabel = GetString(ids[0]);

		for(i = 1 ; i < (LONG)(sizeof(ids) / sizeof(ids[0])) ; i++)
		{
			STRPTR t = GetString(ids[i]);

			if((LONG)strlen(t) > (LONG)strlen(WidestGadLabel))
				WidestGadLabel = t;
		}
	}

	PrecisionLabels[0] = GetString(MSG_PRECISION1_TXT);
	PrecisionLabels[1] = GetString(MSG_PRECISION2_TXT);
	PrecisionLabels[2] = GetString(MSG_PRECISION3_TXT);
	PrecisionLabels[3] = GetString(MSG_PRECISION4_TXT);
	PrecisionLabels[4] = NULL;
}

/* Puts a gadget into the chain the TAB key walks through and gives it its
   bubble help (V11, so MUI 3.8 has it). */
STATIC Object *
Chained(Object *o, ULONG help)
{
	if(o)
	{
		set(o, MUIA_CycleChain, TRUE);
		set(o, MUIA_ShortHelp, (ULONG)GetString(help));
	}

	return(o);
}

STATIC Object *
MakeCheck(CONST_STRPTR Label, ULONG help)
{
	return(Chained(MUI_MakeObject(MUIO_Checkmark, (ULONG)Label), help));
}

STATIC Object *
MakeCycle(CONST_STRPTR Label, STRPTR *Entries, ULONG help)
{
	return(Chained(MUI_MakeObject(MUIO_Cycle, (ULONG)Label, (ULONG)Entries), help));
}

STATIC Object *
MakeString(CONST_STRPTR Label, LONG MaxLen, ULONG help)
{
	return(Chained(MUI_MakeObject(MUIO_String, (ULONG)Label, MaxLen), help));
}

STATIC Object *
MakeButton(CONST_STRPTR Label, ULONG help)
{
	return(Chained(MUI_MakeObject(MUIO_Button, (ULONG)Label), help));
}

/* Catalog labels end with a colon, which comes off behind a checkmark. The
   copies live here. */
STATIC UBYTE NoColonArena[2048];
STATIC LONG NoColonUsed;

STATIC STRPTR
NoColon(ULONG ID)
{
	STRPTR s = GetString(ID);
	LONG len = strlen(s);
	STRPTR out;

	if(len > 0 && s[len - 1] == ':')
		len--;
	else
		return(s);

	if(NoColonUsed + len + 1 > (LONG)sizeof(NoColonArena))
		return(s);	/* arena full - keep the colon rather than fail */

	out = (STRPTR)&NoColonArena[NoColonUsed];
	CopyMem(s, out, len);
	out[len] = '\0';
	NoColonUsed += len + 1;

	return(out);
}

/* MUI renders \33b as "bold from here on". Shares NoColon's arena. */
STATIC STRPTR
Bold(STRPTR text)
{
	LONG len = strlen(text);
	STRPTR out;

	if(NoColonUsed + len + 3 > (LONG)sizeof(NoColonArena))
		return(text);	/* arena full - plain rather than nothing */

	out = (STRPTR)&NoColonArena[NoColonUsed];
	out[0] = '\033';
	out[1] = 'b';
	CopyMem(text, out + 2, len);
	out[len + 2] = '\0';
	NoColonUsed += len + 3;

	return(out);
}

/* Right-aligned label, as wide as the widest cycle label. */
STATIC Object *
GadLabel(CONST_STRPTR Text)
{
	return(TextObject,
		MUIA_Text_Contents, (ULONG)Text,
		MUIA_Text_PreParse, (ULONG)"\33r",
		MUIA_FixWidthTxt,   (ULONG)WidestGadLabel,
		MUIA_Weight,        0,
	End);
}

/* Slider that shows position 0 as "Off", through MUIM_Numeric_Stringify
   (V11). The format is not in the catalog: a mistyped one would corrupt
   the display. The returned string has to live until the next call, hence
   the storage per instance. */
STATIC struct MUI_CustomClass *DelayClass;

struct DelayData
{
	UBYTE dd_Buf[16];
};

STATIC ULONG SAVEDS __ASM
DelayDispatch(REG(a0, struct IClass *cl), REG(a2, Object *obj), REG(a1, Msg msg))
{
	if(msg->MethodID == MUIM_Numeric_Stringify)
	{
		LONG v = ((struct MUIP_Numeric_Stringify *)msg)->value;

		if(v <= 0)
			return((ULONG)GetString(MSG_DELAY_OFF_TXT));
		else
		{
			struct DelayData *dd = INST_DATA(cl, obj);

			SPrintf((STRPTR)dd->dd_Buf, (STRPTR)"%ld ms",
				v * MMP_DELAY_UNIT_MS);

			return((ULONG)dd->dd_Buf);
		}
	}

	return(DoSuperMethodA(cl, obj, msg));
}

STATIC Object *
ShadowSlider(ULONG labelID, LONG lo, LONG hi, ULONG help)
{
	return(Chained(MUI_MakeObject(MUIO_Slider,
		(ULONG)GetString(labelID), lo, hi), help));
}

STATIC Object *
DelaySlider(ULONG help)
{
	return(Chained(NewObject(DelayClass->mcc_Class, NULL,
		MUIA_Numeric_Min,    0,
		MUIA_Numeric_Max,    MMP_DELAY_MAX,
		MUIA_Numeric_Value,  0,
	TAG_DONE), help));
}

/* Checkmark FIRST, label after it: stacked in a column the marks align. */
#define CheckRow(var, msgid, help) \
	Child, HGroup, \
		MUIA_Group_HorizSpacing, 4, \
		Child, (var) = MakeCheck(NoColon(msgid), help), \
		Child, LLabel1(NoColon(msgid)), \
		Child, HVSpace, \
	End

/* Index 0 of a Yes/No cycle is Yes. */
#define YesNoIdx(state) ((state) ? 0 : 1)
#define YesNoOn(idx)    ((idx) == 0)

/* A setting of both menu types: the label, then a gadget in each column. */
#define CycleRow(pd, pu, msgid, entries, help) \
	Child, GadLabel(GetString(msgid)), \
	Child, (pd) = MakeCycle(GetString(msgid), entries, help), \
	Child, (pu) = MakeCycle(GetString(msgid), entries, help)

#define SliderRow(pd, pu, msgid, lo, hi, help) \
	Child, GadLabel(GetString(msgid)), \
	Child, (pd) = ShadowSlider(msgid, lo, hi, help), \
	Child, (pu) = ShadowSlider(msgid, lo, hi, help)

/* An empty row of a ColGroup(3) between groups of settings. */
#define GapRow(h) \
	Child, VSpace(h), \
	Child, VSpace(h), \
	Child, VSpace(h)

/* A checkmark centred in its cell, for the heads of the menu-mode columns. */
#define CheckRowC(var, msgid, help) \
	Child, HGroup, \
		MUIA_Group_HorizSpacing, 4, \
		Child, HVSpace, \
		Child, (var) = MakeCheck(NoColon(msgid), help), \
		Child, LLabel1(Bold(NoColon(msgid))), \
		Child, HVSpace, \
	End

/* The first six pens are contiguous in MMPrefs, the shadow pen is at its
   end (prefs.h). */
#define PEN_SHADOW 6

STATIC struct ColorWheelRGB *
PenColour(struct MMPrefs *p, LONG which)
{
	if(which == PEN_SHADOW)
		return((struct ColorWheelRGB *)&p->mmp_ShadowCol);

	return(&((struct ColorWheelRGB *)&p->mmp_LightEdge)[which]);
}

/* GUI <-> CurrentPrefs. The states are read back right before Test, Save
   and Use. */

/* A prefs file can hold an index the 3-entry cycles do not have. */
#define CYCLE3(v) ((v) <= 2 ? (v) : 0)

STATIC VOID
RefreshSample(struct MMPrefs *Prefs)
{
	UpdateSample(Prefs);

	/* Makes Bitmap.mui redraw itself. */
	set(SampleObj, MUIA_Bitmap_Bitmap, (ULONG)SampleMenu);
}

STATIC VOID UpdateDependencies(VOID);

STATIC VOID
GuiFromPrefs(struct MMPrefs *Prefs)
{
	nnset(PDMode,   MUIA_Cycle_Active, CYCLE3(Prefs->mmp_PDMode));
	nnset(PDLook,   MUIA_Cycle_Active, CYCLE3(Prefs->mmp_PDLook));
	nnset(PUMode,   MUIA_Cycle_Active, CYCLE3(Prefs->mmp_PUMode));
	nnset(PULook,   MUIA_Cycle_Active, CYCLE3(Prefs->mmp_PULook));
	nnset(PUCenter, MUIA_Cycle_Active, YesNoIdx(SplitBool(Prefs->mmp_PUCenterBox, Prefs->mmp_PUCenter)));

	nnset(PDEnable, MUIA_Selected, (Prefs->mmp_MenuType != MT_POPUP));
	nnset(PUEnable, MUIA_Selected, (Prefs->mmp_MenuType != MT_PULLDOWN));
	nnset(PDSep, MUIA_Cycle_Active, SplitBool(Prefs->mmp_PDSeparatorStyle, Prefs->mmp_SeparatorBarStyle != 0));
	nnset(PUSep, MUIA_Cycle_Active, SplitBool(Prefs->mmp_PUSeparatorStyle, Prefs->mmp_SeparatorBarStyle != 0));
	nnset(BackFillStr, MUIA_String_Contents, (ULONG)Prefs->mmp_BackFill);

	nnset(PDCenter,  MUIA_Cycle_Active, YesNoIdx(SplitBool(Prefs->mmp_PDCenterBox, FALSE)));
	nnset(PDMarkSub, MUIA_Cycle_Active, SplitBool(Prefs->mmp_PDMarkSub, Prefs->mmp_MarkSub));
	nnset(PUMarkSub, MUIA_Cycle_Active, SplitBool(Prefs->mmp_PUMarkSub, Prefs->mmp_MarkSub));
	nnset(PDDbl,     MUIA_Cycle_Active, YesNoIdx(SplitBool(Prefs->mmp_PDDblBorder, Prefs->mmp_DblBorder)));
	nnset(PUDbl,     MUIA_Cycle_Active, YesNoIdx(SplitBool(Prefs->mmp_PUDblBorder, Prefs->mmp_DblBorder)));
	nnset(MenNonBlockingObj, MUIA_Menuitem_Checked, Prefs->mmp_NonBlocking);
	nnset(MenVerifyPatchesObj, MUIA_Menuitem_Checked, Prefs->mmp_VerifyPatches);
	nnset(MenFixPatchesObj, MUIA_Menuitem_Checked, Prefs->mmp_FixPatches);

	nnset(PDShadowDist, MUIA_Numeric_Value, ShadowDistance(Prefs, FALSE));
	nnset(PUShadowDist, MUIA_Numeric_Value, ShadowDistance(Prefs, TRUE));
	nnset(PDShadowInt,  MUIA_Numeric_Value, ShadowIntensity(Prefs, FALSE));
	nnset(PUShadowInt,  MUIA_Numeric_Value, ShadowIntensity(Prefs, TRUE));
	nnset(PDDelaySl,    MUIA_Numeric_Value, OpenDelay(Prefs, FALSE));
	nnset(PUDelaySl,    MUIA_Numeric_Value, OpenDelay(Prefs, TRUE));
	nnset(PDFrames,  MUIA_Cycle_Active, YesNoIdx(SplitBool(Prefs->mmp_PDDrawFrames, Prefs->mmp_DrawFrames)));
	nnset(PUFrames,  MUIA_Cycle_Active, YesNoIdx(SplitBool(Prefs->mmp_PUDrawFrames, Prefs->mmp_DrawFrames)));
	nnset(PDShadows, MUIA_Cycle_Active, YesNoIdx(SplitBool(Prefs->mmp_PDCastShadows, Prefs->mmp_CastShadows)));
	nnset(PUShadows, MUIA_Cycle_Active, YesNoIdx(SplitBool(Prefs->mmp_PUCastShadows, Prefs->mmp_CastShadows)));
	nnset(PDBackground, MUIA_Cycle_Active, BackgroundMode(Prefs, FALSE, Prefs->mmp_BackFill[0] != '\0') - MMP_BG_COLOUR);
	nnset(PUBackground, MUIA_Cycle_Active, BackgroundMode(Prefs, TRUE, Prefs->mmp_BackFill[0] != '\0') - MMP_BG_COLOUR);
	nnset(PDSelColour, MUIA_Cycle_Active, SplitBool(Prefs->mmp_PDSelColour, Prefs->mmp_TransHighlight));
	nnset(PUSelColour, MUIA_Cycle_Active, SplitBool(Prefs->mmp_PUSelColour, Prefs->mmp_TransHighlight));

	nnset(KCEnabled, MUIA_Selected, Prefs->mmp_KCEnabled);
	nnset(KCGoTop,   MUIA_Selected, Prefs->mmp_KCGoTop);
	nnset(KCRAltRCommand, MUIA_Selected, Prefs->mmp_KCRAltRCommand);
	nnset(KCKeyStr, MUIA_String_Contents, (ULONG)Prefs->mmp_KCKeyStr);

	if(GotPens)
	{
		nnset(WhichPenObj, MUIA_Cycle_Active, WhichPen);
		nnset(ColorAdj, MUIA_Coloradjust_RGB, (ULONG)PenColour(Prefs, WhichPen));
		nnset(PrecisionObj, MUIA_Cycle_Active, PrecisionToIndex(Prefs->mmp_Precision));
		nnset(PreferScreenColours, MUIA_Selected, Prefs->mmp_PreferScreenColours);

		RefreshSample(Prefs);
	}

	UpdateDependencies();
}

/* The old global field for two per-type values. Only enabled menu types
   count. */
STATIC BOOLEAN
LegacyMirror(UBYTE pdValue, UBYTE puValue)
{
	ULONG pdOn = 0, puOn = 0, kcOn = 0;

	get(PDEnable, MUIA_Selected, &pdOn);
	get(PUEnable, MUIA_Selected, &puOn);
	get(KCEnabled, MUIA_Selected, &kcOn);

	/* Keyboard menus use the pull-down column, even with pull-down
	   menus off. */
	if(kcOn)
		pdOn = TRUE;

	return((pdOn && pdValue == MMP_SPLIT_ON) ||
		(puOn && puValue == MMP_SPLIT_ON));
}

/* LegacyMirror for values: with both types on, the pull-down side wins. */
STATIC UBYTE
LegacyValue(UBYTE pdValue, UBYTE puValue)
{
	ULONG pdOn = 0, puOn = 0, kcOn = 0;

	get(PDEnable, MUIA_Selected, &pdOn);
	get(PUEnable, MUIA_Selected, &puOn);
	get(KCEnabled, MUIA_Selected, &kcOn);

	if(kcOn)
		pdOn = TRUE;

	return((pdOn || !puOn) ? pdValue : puValue);
}

STATIC VOID
PrefsFromGui(struct MMPrefs *Prefs)
{
	ULONG v;
	STRPTR s;

	get(PDMode, MUIA_Cycle_Active, &v);   Prefs->mmp_PDMode = v;
	get(PDLook, MUIA_Cycle_Active, &v);   Prefs->mmp_PDLook = v;
	get(PUMode, MUIA_Cycle_Active, &v);   Prefs->mmp_PUMode = v;
	get(PULook, MUIA_Cycle_Active, &v);   Prefs->mmp_PULook = v;
	/* Explicit off/on; the old global fields are still written for
	   older editors and commodities. */
	get(PUCenter, MUIA_Cycle_Active, &v);
	Prefs->mmp_PUCenterBox = YesNoOn(v) ? MMP_SPLIT_ON : MMP_SPLIT_OFF;
	/* This old field is about pop-up boxes only. */
	Prefs->mmp_PUCenter = YesNoOn(v);

	{
		ULONG pd = 0, pu = 0;

		get(PDEnable, MUIA_Selected, &pd);
		get(PUEnable, MUIA_Selected, &pu);

		if(pd && !pu)
			Prefs->mmp_MenuType = MT_PULLDOWN;
		else if(pu && !pd)
			Prefs->mmp_MenuType = MT_POPUP;
		else
			Prefs->mmp_MenuType = MT_AUTO;
	}
	get(PDSep, MUIA_Cycle_Active, &v);
	Prefs->mmp_PDSeparatorStyle = v ? MMP_SPLIT_ON : MMP_SPLIT_OFF;
	get(PUSep, MUIA_Cycle_Active, &v);
	Prefs->mmp_PUSeparatorStyle = v ? MMP_SPLIT_ON : MMP_SPLIT_OFF;
	Prefs->mmp_SeparatorBarStyle = LegacyMirror(Prefs->mmp_PDSeparatorStyle,
		Prefs->mmp_PUSeparatorStyle);
	get(BackFillStr, MUIA_String_Contents, &s);
	strncpy(Prefs->mmp_BackFill, s, sizeof(Prefs->mmp_BackFill) - 1);
	Prefs->mmp_BackFill[sizeof(Prefs->mmp_BackFill) - 1] = '\0';

	get(PDCenter, MUIA_Cycle_Active, &v);
	Prefs->mmp_PDCenterBox = YesNoOn(v) ? MMP_SPLIT_ON : MMP_SPLIT_OFF;
	get(PDMarkSub, MUIA_Cycle_Active, &v);
	Prefs->mmp_PDMarkSub = v ? MMP_SPLIT_ON : MMP_SPLIT_OFF;
	get(PUMarkSub, MUIA_Cycle_Active, &v);
	Prefs->mmp_PUMarkSub = v ? MMP_SPLIT_ON : MMP_SPLIT_OFF;
	Prefs->mmp_MarkSub = LegacyMirror(Prefs->mmp_PDMarkSub, Prefs->mmp_PUMarkSub);
	get(PDDbl, MUIA_Cycle_Active, &v);
	Prefs->mmp_PDDblBorder = YesNoOn(v) ? MMP_SPLIT_ON : MMP_SPLIT_OFF;
	get(PUDbl, MUIA_Cycle_Active, &v);
	Prefs->mmp_PUDblBorder = YesNoOn(v) ? MMP_SPLIT_ON : MMP_SPLIT_OFF;
	Prefs->mmp_DblBorder = LegacyMirror(Prefs->mmp_PDDblBorder, Prefs->mmp_PUDblBorder);
	get(MenNonBlockingObj, MUIA_Menuitem_Checked, &v);
	Prefs->mmp_NonBlocking = v;
	get(MenVerifyPatchesObj, MUIA_Menuitem_Checked, &v);
	Prefs->mmp_VerifyPatches = v;
	get(MenFixPatchesObj, MUIA_Menuitem_Checked, &v);
	Prefs->mmp_FixPatches = v;

	get(PDShadowDist, MUIA_Numeric_Value, &v);  Prefs->mmp_PDShadowDist = v;
	get(PUShadowDist, MUIA_Numeric_Value, &v);  Prefs->mmp_PUShadowDist = v;
	get(PDShadowInt,  MUIA_Numeric_Value, &v);  Prefs->mmp_PDShadowInt = v;
	get(PUShadowInt,  MUIA_Numeric_Value, &v);  Prefs->mmp_PUShadowInt = v;

	/* The pre-3.0 globals, for a 2.x commodity. */
	Prefs->mmp_ShadowDistance = LegacyValue(Prefs->mmp_PDShadowDist, Prefs->mmp_PUShadowDist);
	Prefs->mmp_ShadowIntensity = LegacyValue(Prefs->mmp_PDShadowInt, Prefs->mmp_PUShadowInt);

	get(PDDelaySl, MUIA_Numeric_Value, &v);
	Prefs->mmp_PDOpenDelay = v ? v : MMP_DELAY_OFF;
	get(PUDelaySl, MUIA_Numeric_Value, &v);
	Prefs->mmp_PUOpenDelay = v ? v : MMP_DELAY_OFF;

	/* For older editors and commodities: some delay is on. */
	Prefs->mmp_Delayed = (Prefs->mmp_PDOpenDelay != MMP_DELAY_OFF ||
		Prefs->mmp_PUOpenDelay != MMP_DELAY_OFF);
	get(PDFrames, MUIA_Cycle_Active, &v);
	Prefs->mmp_PDDrawFrames = YesNoOn(v) ? MMP_SPLIT_ON : MMP_SPLIT_OFF;
	get(PUFrames, MUIA_Cycle_Active, &v);
	Prefs->mmp_PUDrawFrames = YesNoOn(v) ? MMP_SPLIT_ON : MMP_SPLIT_OFF;
	Prefs->mmp_DrawFrames = LegacyMirror(Prefs->mmp_PDDrawFrames, Prefs->mmp_PUDrawFrames);
	get(PDShadows, MUIA_Cycle_Active, &v);
	Prefs->mmp_PDCastShadows = YesNoOn(v) ? MMP_SPLIT_ON : MMP_SPLIT_OFF;
	get(PUShadows, MUIA_Cycle_Active, &v);
	Prefs->mmp_PUCastShadows = YesNoOn(v) ? MMP_SPLIT_ON : MMP_SPLIT_OFF;
	Prefs->mmp_CastShadows = LegacyMirror(Prefs->mmp_PDCastShadows, Prefs->mmp_PUCastShadows);
	get(PDBackground, MUIA_Cycle_Active, &v);
	Prefs->mmp_PDBackground = v + MMP_BG_COLOUR;
	get(PUBackground, MUIA_Cycle_Active, &v);
	Prefs->mmp_PUBackground = v + MMP_BG_COLOUR;
	get(PDSelColour, MUIA_Cycle_Active, &v);
	Prefs->mmp_PDSelColour = v ? MMP_SPLIT_ON : MMP_SPLIT_OFF;
	get(PUSelColour, MUIA_Cycle_Active, &v);
	Prefs->mmp_PUSelColour = v ? MMP_SPLIT_ON : MMP_SPLIT_OFF;

	/* The pre-3.0 booleans cannot express every combination: the
	   closest one, for a 2.x commodity. */
	{
		UBYTE pd = Prefs->mmp_PDBackground, pu = Prefs->mmp_PUBackground;

		Prefs->mmp_Transparency = (pd != MMP_BG_COLOUR || pu != MMP_BG_COLOUR);
		Prefs->mmp_PDTransparent = (pd != MMP_BG_COLOUR);
		Prefs->mmp_TransBackfill = (pd == MMP_BG_SEEIMAGE || pu == MMP_BG_SEEIMAGE);
	}

	Prefs->mmp_TransHighlight = LegacyMirror(Prefs->mmp_PDSelColour, Prefs->mmp_PUSelColour);

	get(KCEnabled, MUIA_Selected, &v);    Prefs->mmp_KCEnabled = v;
	get(KCGoTop, MUIA_Selected, &v);      Prefs->mmp_KCGoTop = v;
	get(KCRAltRCommand, MUIA_Selected, &v); Prefs->mmp_KCRAltRCommand = v;
	get(KCKeyStr, MUIA_String_Contents, &s);
	strncpy(Prefs->mmp_KCKeyStr, s, sizeof(Prefs->mmp_KCKeyStr) - 1);
	Prefs->mmp_KCKeyStr[sizeof(Prefs->mmp_KCKeyStr) - 1] = '\0';

	if(GotPens)
	{
		get(PrecisionObj, MUIA_Cycle_Active, &v);
		Prefs->mmp_Precision = PrecisionValue[v & 3];
		get(PreferScreenColours, MUIA_Selected, &v);
		Prefs->mmp_PreferScreenColours = v;
		/* The pen colours are stored live by the Coloradjust
		   notification. */
	}
}

/* One pen at a time: the WhichPen cycle selects it, Coloradjust edits it,
   Bitmap.mui previews the whole menu. */

STATIC VOID
HandleWhichPen(VOID)
{
	ULONG v;

	get(WhichPenObj, MUIA_Cycle_Active, &v);
	WhichPen = v;

	nnset(ColorAdj, MUIA_Coloradjust_RGB, (ULONG)PenColour(&CurrentPrefs, WhichPen));
}

STATIC VOID
HandleColorChanged(VOID)
{
	struct ColorWheelRGB *c = PenColour(&CurrentPrefs, WhichPen);
	ULONG *rgb;

	get(ColorAdj, MUIA_Coloradjust_RGB, &rgb);

	c->cw_Red   = rgb[0];
	c->cw_Green = rgb[1];
	c->cw_Blue  = rgb[2];

	RefreshSample(&CurrentPrefs);
}

/* Path: in, where the requester starts; out, the chosen file. */
STATIC BOOL
AskFile(UBYTE Path[MAX_FILENAME_LENGTH], STRPTR Title, ULONG Flags)
{
	struct FileRequester *FileRequester;
	BOOL Chosen = FALSE;

	if(FileRequester = AllocAslRequestTags(ASL_FileRequest, TAG_DONE))
	{
		TEXT file[108];

		strncpy(file, FilePart(Path), sizeof(file) - 1);
		file[sizeof(file) - 1] = '\0';
		*FilePart(Path) = '\0';

		set(App, MUIA_Application_Sleep, TRUE);

		if(AslRequestTags(FileRequester,
			Title ? ASLFR_TitleText : TAG_IGNORE, (ULONG)Title,
			ASLFR_InitialFile,   (ULONG)file,
			ASLFR_InitialDrawer, (ULONG)Path,
			ASLFR_Window,        (ULONG)Window,
			ASLFR_Flags1,        FRF_DOPATTERNS | Flags,
			ASLFR_Flags2,        FRF_REJECTICONS,
		TAG_DONE) && FileRequester->fr_File[0])
		{
			strncpy(Path, FileRequester->fr_Drawer, MAX_FILENAME_LENGTH - 1);
			Path[MAX_FILENAME_LENGTH - 1] = '\0';

			Chosen = AddPart(Path, FileRequester->fr_File, MAX_FILENAME_LENGTH);
		}

		set(App, MUIA_Application_Sleep, FALSE);

		FreeAslRequest(FileRequester);
	}

	return(Chosen);
}

STATIC VOID
HandleGetFile(VOID)
{
	UBYTE Path[MAX_FILENAME_LENGTH];
	STRPTR s;

	get(BackFillStr, MUIA_String_Contents, &s);
	strncpy(Path, s, sizeof(Path) - 1);
	Path[sizeof(Path) - 1] = '\0';

	if(AskFile(Path, NULL, 0))
		set(BackFillStr, MUIA_String_Contents, (ULONG)Path);
}

STATIC VOID
HandlePrefsFile(BOOL Saving)
{
	UBYTE Path[MAX_FILENAME_LENGTH] = "";
	LONG Error;

	if(!AskFile(Path, GetString(Saving ? MSG_SAVE_PREFERENCES_TXT : MSG_OPEN_PREFERENCES_TXT),
		Saving ? FRF_DOSAVEMODE : 0))
		return;

	if(Saving)
	{
		PrefsFromGui(&CurrentPrefs);

		if(Error = WritePrefs(Path, &CurrentPrefs))
			ShowError(MSG_ERROR_WRITING_PREFERENCES_TXT, Error);
		else
			AddIcon(Path);
	}
	else
	{
		if(Error = ReadPrefs(Path, &CurrentPrefs))
			ShowError(MSG_ERROR_READING_PREFERENCES_TXT, Error);
		else
			GuiFromPrefs(&CurrentPrefs);
	}
}

STATIC BOOL
MagicMenuRuns(VOID)
{
	struct MsgPort *MMPort;

	Forbid();
	MMPort = FindPort(MMPORT_NAME);
	Permit();

	return((BOOL)(MMPort != NULL));
}

STATIC VOID
HandleTest(struct WBStartup *StartupMsg)
{
	LONG Tries;

	/* Without its port the settings would be lost: three seconds for it
	   to load. */
	if(!MagicMenuRuns())
	{
		StartProgram("MagicMenu", StartupMsg);

		for(Tries = 0 ; Tries < 30 && !MagicMenuRuns() ; Tries++)
			Delay(5);
	}

	PrefsFromGui(&CurrentPrefs);
	/* Only the FIRST Test captures what Cancel restores; Use and Save
	   clear the flag. */
	if(!TestPrefsValid)
		TestPrefsValid = AskPrefs(&TestPrefs, NULL);
	NewPrefs(&CurrentPrefs);
}

/* GadTools convention "X\0Label": the keyboard shortcut, then the label
   past the NUL. MUI takes the two separately. */
STATIC STRPTR
MenuTitle(ULONG ID)
{
	STRPTR s = GetString(ID);

	if(s[0] != '\0' && s[1] == '\0')
		return(s + 2);

	return(s);
}

STATIC STRPTR
MenuShortcut(ULONG ID)
{
	STRPTR s = GetString(ID);

	if(s[0] != '\0' && s[1] == '\0')
		return(s);

	return(NULL);
}

#define MenuItem(msgid, id) \
	Child, MenuitemObject, \
		MUIA_Menuitem_Title, (ULONG)MenuTitle(msgid), \
		MUIA_Menuitem_Shortcut, (ULONG)MenuShortcut(msgid), \
		MUIA_UserData, id, \
	End

#define MenuBar \
	Child, MenuitemObject, MUIA_Menuitem_Title, (ULONG)NM_BARLABEL, End

#define MenuSwitch(var, msgid) \
	Child, (var) = MenuitemObject, \
		MUIA_Menuitem_Title,   (ULONG)NoColon(msgid), \
		MUIA_Menuitem_Checkit, TRUE, \
		MUIA_Menuitem_Toggle,  TRUE, \
	End

STATIC Object *
BuildMenus(VOID)
{
	return(MenustripObject,
		Child, MenuObjectT(GetString(MSG_PROJECT_TITLE_MEN)),
			MenuItem(MSG_OPEN_MEN, RID_MenOpen),
			MenuItem(MSG_SAVE_AS_MEN, RID_MenSaveAs),
			MenuBar,
			MenuItem(MSG_ABOUT_MEN, RID_MenAbout),
			MenuBar,
			MenuItem(MSG_QUIT_MEN, RID_Cancel),
		End,
		Child, MenuObjectT(GetString(MSG_EDIT_TITLE_MEN)),
			MenuItem(MSG_RESET_TO_DEFAULTS_MEN, RID_MenReset),
			MenuItem(MSG_LAST_SAVED_MEN, RID_MenLastSaved),
			MenuItem(MSG_RESTORE_MEN, RID_MenRestore),
		End,
		Child, MenuObjectT(GetString(MSG_SETTINGS_TITLE_MEN)),
			MenuSwitch(MenNonBlockingObj, MSG_NON_BLOCKING_GAD),
			MenuBar,
			MenuSwitch(MenVerifyPatchesObj, MSG_VERIFY_PATCHES_GAD),
			MenuSwitch(MenFixPatchesObj, MSG_FIX_PATCHES_GAD),
		End,
	End);
}

STATIC Object *
BuildLookPage(VOID)
{
	/* The two checkmarks heading the columns stand for mmp_MenuType:
	   both on is MT_AUTO. */
	return(VGroup,
		Child, VSpace(5),
		Child, ColGroup(3),
			Child, HVSpace,
			CheckRowC(PDEnable, MSG_PULL_DOWN_GROUP_TXT, MSG_HELP_PDENABLE),
			CheckRowC(PUEnable, MSG_POP_UP_GROUP_TXT, MSG_HELP_PUENABLE),
			CycleRow(PDLook, PULook, MSG_LOOK_GAD, LookLabels, MSG_HELP_LOOK),
			CycleRow(PDDbl, PUDbl, MSG_DOUBLE_BORDERS_GAD, YesNoLabels, MSG_HELP_DBLBORDER),
			CycleRow(PDMode, PUMode, MSG_USAGE_GAD, UsageLabels, MSG_HELP_USAGE),
			Child, GadLabel(GetString(MSG_DELAY_GAD)),
			Child, PDDelaySl = DelaySlider(MSG_HELP_PDOPENDELAY),
			Child, PUDelaySl = DelaySlider(MSG_HELP_PUOPENDELAY),
			GapRow(5),
			CycleRow(PDFrames, PUFrames, MSG_DRAW_FRAME_GAD, YesNoLabels, MSG_HELP_DRAWFRAMES),
			CycleRow(PDSep, PUSep, MSG_SEPARATOR_STYLE_GAD, StyleLabels, MSG_HELP_SEPARATOR),
			CycleRow(PDMarkSub, PUMarkSub, MSG_MARK_SUBMENUS_GAD, MarkerLabels, MSG_HELP_MARKSUB),
			Child, GadLabel(GetString(MSG_CENTER_GAD)),
			Child, PDCenter = MakeCycle(GetString(MSG_CENTER_GAD), YesNoLabels, MSG_HELP_PDCENTER),
			Child, PUCenter = MakeCycle(GetString(MSG_CENTER_GAD), YesNoLabels, MSG_HELP_PUCENTER),
			GapRow(5),
			CycleRow(PDShadows, PUShadows, MSG_CAST_DROP_SHADOWS_GAD, YesNoLabels, MSG_HELP_CASTSHADOWS),
			SliderRow(PDShadowDist, PUShadowDist, MSG_SHADOW_DISTANCE_GAD,
				MMP_SHADOW_DIST_MIN, MMP_SHADOW_DIST_MAX, MSG_HELP_SHADOWDISTANCE),
			SliderRow(PDShadowInt, PUShadowInt, MSG_SHADOW_INTENSITY_GAD,
				MMP_SHADOW_INT_MIN, MMP_SHADOW_INT_MAX, MSG_HELP_SHADOWINTENSITY),
		End,
	End);
}

/* The colour controls. Coloradjust fills what is left under its R/G/B rows
   with the wheel: the fixed sizes keep it roughly square and the window
   low. */
STATIC Object *
ColourHalf(VOID)
{
	LONG cah = SampleMenuHeight * 2;
	LONG caw;

	if(cah < 110) cah = 110;
	if(cah > 165) cah = 165;

	caw = cah - 5;

	return(VGroup,
		Child, HGroup,
			Child, HVSpace,
			Child, VGroup,
				Child, HVSpace,
				Child, CLabel(GetString(MSG_PREVIEW_TXT)),
				Child, VSpace(5),
				Child, SampleObj = BitmapObject,
					MUIA_Bitmap_Bitmap,     (ULONG)SampleMenu,
					MUIA_Bitmap_Width,      SampleMenuWidth,
					MUIA_Bitmap_Height,     SampleMenuHeight,
					/* The demo image leaves colour index 0
					   free: the page shows through. */
					MUIA_Bitmap_Transparent, 0,
					MUIA_FixWidth,          SampleMenuWidth,
					MUIA_FixHeight,         SampleMenuHeight,
					MUIA_ShortHelp,         (ULONG)GetString(MSG_HELP_SAMPLE),
				End,
				Child, HGroup,
					MUIA_Group_HorizSpacing, 4,
					Child, Label1(GetString(MSG_PEN_FOR_GAD)),
					Child, WhichPenObj = MakeCycle(NULL, PenNames, MSG_HELP_WHICHPEN),
					/* As wide as the label: the cycle
					   stays centred under the preview. */
					Child, TextObject,
						MUIA_Text_Contents, (ULONG)"",
						MUIA_FixWidthTxt,   (ULONG)GetString(MSG_PEN_FOR_GAD),
						MUIA_Weight,        0,
					End,
				End,
				Child, HVSpace,
			End,
			Child, HVSpace,
			Child, ColorAdj = ColoradjustObject,
				MUIA_FixWidth,  caw,
				MUIA_FixHeight, cah,
				MUIA_ShortHelp, (ULONG)GetString(MSG_HELP_COLORADJUST),
			End,
			Child, HVSpace,
		End,
		Child, VSpace(10),
		Child, ColGroup(2),
			Child, GadLabel(GetString(MSG_PRECISION_GAD)),
			Child, HGroup,
				Child, PrecisionObj = MakeCycle(GetString(MSG_PRECISION_GAD), PrecisionLabels, MSG_HELP_PRECISION),
				Child, HSpace(10),
				Child, PreferScreenColours = MakeCheck(NoColon(MSG_PREFER_SCREEN_COLOURS_GAD), MSG_HELP_PREFERSCREEN),
				Child, LLabel1(NoColon(MSG_PREFER_SCREEN_COLOURS_GAD)),
			End,
		End,
	End);
}

STATIC Object *
BuildBackdropColoursPage(VOID)
{
	return(VGroup,
		Child, VSpace(5),
		Child, ColGroup(3),
			Child, HVSpace,
			Child, CLabel(Bold(GetString(MSG_PULL_DOWN_GROUP_TXT))),
			Child, CLabel(Bold(GetString(MSG_POP_UP_GROUP_TXT))),
			CycleRow(PDBackground, PUBackground, MSG_BACKGROUND_GAD, BackgroundLabels, MSG_HELP_BACKGROUND),
			CycleRow(PDSelColour, PUSelColour, MSG_SELCOLOUR_GAD, SelColourLabels, MSG_HELP_SELCOLOUR),
		End,
		Child, VSpace(5),
		/* Its own ColGroup(2): both columns share the file. */
		Child, ColGroup(2),
			Child, GadLabel(GetString(MSG_BACKFILL_GAD)),
			Child, HGroup,
				MUIA_Group_HorizSpacing, 2,
				Child, BackFillStr = MakeString(GetString(MSG_BACKFILL_GAD), 256, MSG_HELP_BACKDROP),
				Child, GetFile = Chained(PopButton(MUII_PopFile), MSG_HELP_BACKDROP),
			End,
		End,

		/* A Group takes its children at construction, hence the
		   conditional Child. */
		GotPens ? Child : TAG_IGNORE, GotPens ? (ULONG)VSpace(20) : 0L,
		GotPens ? Child : TAG_IGNORE, GotPens ? (ULONG)ColourHalf() : 0L,
		Child, HVSpace,
	End);
}

STATIC Object *
BuildKeyboardPage(VOID)
{
	return(VGroup,
		Child, HVSpace,
		Child, HGroup,
			Child, HVSpace,
			Child, VGroup,
				CheckRow(KCEnabled,      MSG_KEYBOARD_CONTROL_ENABLED_GAD, MSG_HELP_KCENABLED),
				CheckRow(KCGoTop,        MSG_MOVE_MOUSE_GAD, MSG_HELP_KCGOTOP),
				CheckRow(KCRAltRCommand, MSG_ACTIVATE_WITH_GAD, MSG_HELP_KCRALTRCOMMAND),
				Child, ColGroup(2),
					Child, Label1(GetString(MSG_KEY_SHORTCUT_GAD)),
					Child, KCKeyStr = MakeString(GetString(MSG_KEY_SHORTCUT_GAD), 199, MSG_HELP_KCKEYSTR),
				End,
			End,
			Child, HVSpace,
		End,
		Child, HVSpace,
		/* The emptiest page carries the hint about the bubble
		   help. */
		Child, CLabel(GetString(MSG_HINT_TXT)),
		Child, VSpace(10),
	End);
}

/* There is no MT_NONE: the last enabled menu type snaps back on. Exchange
   suspends MagicMenu. */
STATIC VOID
EnforceEnable(Object *justCleared, Object *other)
{
	ULONG a = 0, b = 0;

	get(justCleared, MUIA_Selected, &a);
	get(other, MUIA_Selected, &b);

	if(!a && !b)
		nnset(justCleared, MUIA_Selected, TRUE);
}

STATIC VOID
UpdateDependencies(VOID)
{
	ULONG pdLook = 0, puLook = 0, whichPen = 0, pdBg = 0, puBg = 0;
	ULONG pdSh = 0, puSh = 0;
	ULONG preferScreen = 0, pdOn = 0, puOn = 0, kcOn = 0;
	BOOL anyMC, shadowPenLive, pdLive, wantsImage, pdCover, puCover;
	BOOL pdShadows, puShadows;

	get(PDLook, MUIA_Cycle_Active, &pdLook);
	get(PULook, MUIA_Cycle_Active, &puLook);
	get(PDBackground, MUIA_Cycle_Active, &pdBg);  pdBg += MMP_BG_COLOUR;
	get(PUBackground, MUIA_Cycle_Active, &puBg);  puBg += MMP_BG_COLOUR;
	get(PDShadows, MUIA_Cycle_Active, &pdSh);  pdSh = YesNoOn(pdSh);
	get(PUShadows, MUIA_Cycle_Active, &puSh);  puSh = YesNoOn(puSh);
	get(PDEnable, MUIA_Selected, &pdOn);
	get(PUEnable, MUIA_Selected, &puOn);
	get(KCEnabled, MUIA_Selected, &kcOn);

	/* Keyboard menus use the pull-down column, whatever mmp_MenuType
	   says. */
	pdLive = (pdOn || kcOn);

	/* Only looks that can actually appear on screen count. */
	anyMC = ((pdLive && pdLook == LOOK_MC) || (puOn && puLook == LOOK_MC));
	pdCover = (pdLive && pdLook == LOOK_MC && pdBg != MMP_BG_COLOUR);
	puCover = (puOn && puLook == LOOK_MC && puBg != MMP_BG_COLOUR);
	wantsImage = ((pdCover && pdBg >= MMP_BG_IMAGE) ||
		(puCover && puBg >= MMP_BG_IMAGE));

	/* A shadow needs a 3D look and Cast shadows on a type that can
	   appear. */
	pdShadows = (pdLive && pdLook != LOOK_2D && pdSh);
	puShadows = (puOn && puLook != LOOK_2D && puSh);

	/* The Shadow PEN needs the multicolour look as well (MenShadowCol
	   in menuboxes.c). */
	shadowPenLive = ((pdLive && pdLook == LOOK_MC && pdSh) ||
		(puOn && puLook == LOOK_MC && puSh));

	/* Only a multicolour look builds a cover. NOT gated on
	   ScreenIsTrueColour: that is the screen of the EDITOR, not of the
	   menus. */
	set(PDBackground, MUIA_Disabled, !pdLive || pdLook != LOOK_MC);
	set(PUBackground, MUIA_Disabled, !puOn   || puLook != LOOK_MC);
	set(PDSelColour,  MUIA_Disabled, !pdCover);
	set(PUSelColour,  MUIA_Disabled, !puCover);
	set(BackFillStr,  MUIA_Disabled, !wantsImage);
	set(GetFile,      MUIA_Disabled, !wantsImage);

	/* A truecolour screen uses the intensity, a palette screen the
	   Shadow pen. The screen of the menus is not known here, so the
	   sliders stay live. */
	set(PDShadowDist, MUIA_Disabled, !pdShadows);
	set(PUShadowDist, MUIA_Disabled, !puShadows);
	set(PDShadowInt,  MUIA_Disabled, !pdShadows);
	set(PUShadowInt,  MUIA_Disabled, !puShadows);

	/* Only the multicolour look uses the configured pens, and "Prefer
	   screen colours" skips them. A single Cycle entry cannot be
	   ghosted, so the colour editor goes dead with a Shadow pen
	   without effect. */
	if(GotPens)
	{
		get(PreferScreenColours, MUIA_Selected, &preferScreen);
		get(WhichPenObj, MUIA_Cycle_Active, &whichPen);

		set(WhichPenObj, MUIA_Disabled, !anyMC || preferScreen);
		set(SampleObj, MUIA_Disabled, !anyMC || preferScreen);
		set(PreferScreenColours, MUIA_Disabled, !anyMC);

		/* The Shadow pen works unlike the six others and has a
		   bubble of its own. */
		set(WhichPenObj, MUIA_ShortHelp,
			(ULONG)GetString((whichPen == PEN_SHADOW) ?
				MSG_HELP_SHADOWPEN : MSG_HELP_WHICHPEN));

		set(ColorAdj, MUIA_Disabled,
			!anyMC || preferScreen ||
			((whichPen == PEN_SHADOW) && (!shadowPenLive || ScreenIsTrueColour)));

		/* How far ObtainBestPen may miss on a palette; a
		   truecolour screen has none. "Prefer screen colours"
		   changes the wanted RGB, not the mapping. */
		set(PrecisionObj, MUIA_Disabled, !anyMC || ScreenIsTrueColour);
	}

	/* Keyboard menus use the pull-down column, but have neither usage
	   nor delay. */
	set(PDMode,   MUIA_Disabled, !pdOn);
	set(PUMode,   MUIA_Disabled, !puOn);
	set(PDLook,   MUIA_Disabled, !pdLive);
	set(PULook,   MUIA_Disabled, !puOn);
	set(PDCenter, MUIA_Disabled, !pdLive);
	set(PUCenter, MUIA_Disabled, !puOn);
	set(PDMarkSub, MUIA_Disabled, !pdLive);
	set(PUMarkSub, MUIA_Disabled, !puOn);

	set(PDDelaySl, MUIA_Disabled, !pdOn);
	set(PUDelaySl, MUIA_Disabled, !puOn);

	/* The 3D-only decorations die with a flat look. */
	set(PDDbl,     MUIA_Disabled, !pdLive || pdLook == LOOK_2D);
	set(PUDbl,     MUIA_Disabled, !puOn   || puLook == LOOK_2D);
	set(PDFrames,  MUIA_Disabled, !pdLive || pdLook == LOOK_2D);
	set(PUFrames,  MUIA_Disabled, !puOn   || puLook == LOOK_2D);
	set(PDShadows, MUIA_Disabled, !pdLive || pdLook == LOOK_2D);
	set(PUShadows, MUIA_Disabled, !puOn   || puLook == LOOK_2D);

	/* The separator style is multicolour-only. */
	set(PDSep, MUIA_Disabled, !pdLive || pdLook != LOOK_MC);
	set(PUSep, MUIA_Disabled, !puOn   || puLook != LOOK_MC);

	/* Keyboard page: three settings behind their master switch. */
	set(KCGoTop,        MUIA_Disabled, !kcOn);
	set(KCRAltRCommand, MUIA_Disabled, !kcOn);
	set(KCKeyStr,       MUIA_Disabled, !kcOn);
}

/*
** Does this file hold a picture? For one no datatype understands Dtpic would
** show an empty strip. A valid header with a damaged body still passes.
**
** Without datatypes.library (V39) Dtpic cannot work either: FALSE.
*/
STATIC BOOL
FileHoldsAPicture(BPTR FileLock)
{
	BOOL IsPicture = FALSE;

	if(DataTypesBase = OpenLibrary("datatypes.library", 39))
	{
		struct DataType *Type;

		if(Type = ObtainDataTypeA(DTST_FILE, (APTR)FileLock, NULL))
		{
			IsPicture = (BOOL)(Type->dtn_Header->dth_GroupID == GID_PICTURE);

			ReleaseDataType(Type);
		}

		CloseLibrary(DataTypesBase);
		DataTypesBase = NULL;
	}

	return(IsPicture);
}

/* The loop gets ID when the attribute becomes Value. */
STATIC VOID
NotifyID(Object *Obj, ULONG Attribute, ULONG Value, ULONG ID)
{
	DoMethod(Obj, MUIM_Notify, Attribute, Value,
		App, 2, MUIM_Application_ReturnID, ID);
}

/* SPrintf (RawDoFmt) has no bound: room for the whole CX_PopKey. */
STATIC UBYTE WinTitle[sizeof(CX_PopKey) + 128];

/* From TryLayout when the window does not open on this screen. MUIGUI_Open
   compares the pointer and tries the next layout; after the last one
   edit.c shows the text. */
char ScreenTooSmall[] = "The screen is too small for the preferences window.";

/*
** Builds the application in one of the layouts of MUIGUI_Open and opens the
** window. AllowUserPic: magicmenuprefs.pic, AllowBuiltIn: the compiled-in
** banner, WithScroller: the pages behind scrollbars.
**
** ActualKind: the banner REALLY shown, 0 none, 1 the user's picture, 2 the
** built-in. MUIGUI_Open can only guess it: Dtpic.mui may be missing.
*/
STATIC STRPTR
TryLayout(BOOL AllowUserPic, BOOL AllowBuiltIn, BOOL WithScroller,
	LONG *ActualKind)
{
	Object *Banner = NULL;
	Object *Pages;
	Object *MenuStrip;
	BPTR lock;

	*ActualKind = 0;

	/* magicmenuprefs.pic through Dtpic.mui (MUI 4+), else the built-in
	   image through Bitmap.mui from 256 colours up, else none. */
	if(AllowUserPic && (lock = Lock(BANNER_USER_PIC, ACCESS_READ)))
	{
		BOOL Usable = FileHoldsAPicture(lock);

		UnLock(lock);

		if(Usable)
		{
			Banner = MUI_NewObject("Dtpic.mui",
				MUIA_Dtpic_Name, (ULONG)BANNER_USER_PIC,
			TAG_DONE);

			if(Banner)
				*ActualKind = 1;
		}
	}

	if(AllowBuiltIn && Banner == NULL &&
	   ScreenColourDepth(PubScreen) >= BANNER_MIN_DEPTH)
	{
		if((BannerBitMap = BuildBannerBitMap()))
		{
			/* Bitmap.mui clips unless it is told to be exactly
			   this big. */
			Banner = MUI_NewObject("Bitmap.mui",
				MUIA_Bitmap_Bitmap,       (ULONG)BannerBitMap,
				MUIA_Bitmap_Width,        BANNER_WIDTH,
				MUIA_Bitmap_Height,       BANNER_HEIGHT,
				MUIA_Bitmap_SourceColors, (ULONG)BannerColours,
				MUIA_Bitmap_Precision,    PRECISION_IMAGE,
				MUIA_Bitmap_UseFriend,    TRUE,
				MUIA_FixWidth,            BANNER_WIDTH,
				MUIA_FixHeight,           BANNER_HEIGHT,
			TAG_DONE);

			if(Banner == NULL)
			{
				FreeBannerBitMap(BannerBitMap);
				BannerBitMap = NULL;
			}
			else
				*ActualKind = 2;
		}
	}

	/* From here on an object that fails disposes of all it was given, up to
	   the application. */
	Pages = RegisterObject,
		MUIA_Register_Titles, (ULONG)PageTitles,
		Child, BuildLookPage(),
		Child, BuildBackdropColoursPage(),
		Child, BuildKeyboardPage(),
	End;

	/* The virtual group lets the window open on a small screen. MUI 4+
	   hides unneeded bars (AutoBars, V20). The buttons stay outside. */
	if(WithScroller)
		Pages = ScrollgroupObject,
			MUIA_Scrollgroup_AutoBars, TRUE,
			MUIA_Scrollgroup_Contents, (ULONG)(VGroupV,
				Child, Pages,
			End),
		End;

	App = ApplicationObject,
		MUIA_Application_Title,       (ULONG)"MagicMenuPrefs",
		MUIA_Application_Version,     (ULONG)(VersTag + 1),	/* no leading \0 for MUI */
		MUIA_Application_Copyright,   (ULONG)"\2511993-2009 MagicMenu Open Source Team, 2026 Jan Zahurancik / AmiKit",
		MUIA_Application_Author,      (ULONG)"MagicMenu Open Source Team, Jan Zahurancik / AmiKit",
		MUIA_Application_Description, (ULONG)"MagicMenu preferences",
		MUIA_Application_Base,        (ULONG)"MAGICMENUPREFS",
		/* No guide ships with MagicMenu; HELP opens this one when
		   it is there. */
		MUIA_Application_HelpFile,    (ULONG)"PROGDIR:MagicMenu.guide",
		MUIA_Application_Menustrip,   (ULONG)(MenuStrip = BuildMenus()),
		SubWindow, Win = WindowObject,
			MUIA_Window_Title, (ULONG)WinTitle,
			MUIA_Window_ID,    MAKE_ID('M','M','P','R'),
			/* The screen edit.c keeps locked. After
			   LockPubScreen(NULL) there is no name for
			   MUIA_Window_PublicScreen. */
			MUIA_Window_Screen, (ULONG)PubScreen,
			WindowContents, VGroup,
				Banner ? Child : TAG_IGNORE, Banner,
				Child, Pages,
				Child, HGroup,
					MUIA_Group_SameSize, TRUE,
					Child, SaveBtn   = MakeButton(GetString(MSG_SAVE_GAD), MSG_HELP_SAVE),
					Child, UseBtn    = MakeButton(GetString(MSG_USE_GAD), MSG_HELP_USE),
					Child, TestBtn   = MakeButton(GetString(MSG_TEST_GAD), MSG_HELP_TEST),
					Child, CancelBtn = MakeButton(GetString(MSG_CANCEL_GAD), MSG_HELP_CANCEL),
				End,
			End,
		End,
	End;

	/* Without its menu strip it would come up all the same. */
	if(App && !MenuStrip)
	{
		MUI_DisposeObject(App);
		App = NULL;
	}

	if(!App)
		return("MUI application");

	/* Close box and the four buttons. */
	NotifyID(Win, MUIA_Window_CloseRequest, TRUE, RID_Cancel);
	NotifyID(SaveBtn, MUIA_Pressed, FALSE, RID_Save);
	NotifyID(UseBtn, MUIA_Pressed, FALSE, RID_Use);
	NotifyID(TestBtn, MUIA_Pressed, FALSE, RID_Test);
	NotifyID(CancelBtn, MUIA_Pressed, FALSE, RID_Cancel);
	NotifyID(GetFile, MUIA_Pressed, FALSE, RID_GetFile);

	/* Anything a dependency hangs on re-evaluates the ghosting. */
	NotifyID(PDLook, MUIA_Cycle_Active, MUIV_EveryTime, RID_DepsChanged);
	NotifyID(PULook, MUIA_Cycle_Active, MUIV_EveryTime, RID_DepsChanged);
	NotifyID(PDBackground, MUIA_Cycle_Active, MUIV_EveryTime, RID_DepsChanged);
	NotifyID(PUBackground, MUIA_Cycle_Active, MUIV_EveryTime, RID_DepsChanged);
	NotifyID(PDShadows, MUIA_Cycle_Active, MUIV_EveryTime, RID_DepsChanged);
	NotifyID(PUShadows, MUIA_Cycle_Active, MUIV_EveryTime, RID_DepsChanged);
	/* Everything else UpdateDependencies reads, or the ghosting goes
	   stale. */
	NotifyID(KCEnabled, MUIA_Selected, MUIV_EveryTime, RID_DepsChanged);
	NotifyID(PDEnable, MUIA_Selected, MUIV_EveryTime, RID_PDEnable);
	NotifyID(PUEnable, MUIA_Selected, MUIV_EveryTime, RID_PUEnable);

	if(GotPens)
	{
		NotifyID(PreferScreenColours, MUIA_Selected, MUIV_EveryTime, RID_DepsChanged);
		NotifyID(WhichPenObj, MUIA_Cycle_Active, MUIV_EveryTime, RID_WhichPen);
		NotifyID(ColorAdj, MUIA_Coloradjust_RGB, MUIV_EveryTime, RID_ColorChanged);
	}

	GuiFromPrefs(&CurrentPrefs);

	set(Win, MUIA_Window_Open, TRUE);

	/* edit.c opens its requesters over this window. MUIGUI_Loop
	   refreshes it, because iconify replaces the window. */
	get(Win, MUIA_Window_Window, &Window);

	{
		ULONG opened = FALSE;

		get(Win, MUIA_Window_Open, &opened);

		if(!opened)
		{
			/* Does not fit: the next layout builds a new tree.
			   The source bitmap is ours and would leak. */
			MUI_DisposeObject(App);
			App = NULL;
			Window = NULL;

			FreeBannerBitMap(BannerBitMap);
			BannerBitMap = NULL;

			return((STRPTR)ScreenTooSmall);
		}
	}

	return(NULL);
}

/*
** Opens the GUI, degrading until the window fits the screen:
**
**   1. the built-in banner or the user's .pic, plain pages;
**   2. without the built-in banner;
**   3. the pages behind scrollbars;
**   4. without the user's .pic, which can be wider than the screen.
**
** An 800x600 screen or larger starts at 1, a smaller one at 3. What fits
** depends on the font, the MUI theme and the language, so each step really
** opens the window.
*/
STRPTR
MUIGUI_Open(VOID)
{
	STATIC struct
	{
		UBYTE UserPic, BuiltIn, Scroller;
	} Ladder[] =
	{
		{ TRUE,  TRUE,  FALSE },
		{ TRUE,  FALSE, FALSE },
		{ TRUE,  FALSE, TRUE  },
		{ FALSE, FALSE, TRUE  },
	};

	STRPTR Result = (STRPTR)ScreenTooSmall;
	BOOL UserPic = FALSE;
	BOOL BuiltInPossible;
	LONG LastKind = -1, LastScroller = -1;
	LONG First = 0;
	LONG i;
	BPTR lock;

	if(!(MUIMasterBase = OpenLibrary(MUIMASTER_NAME, MMPREFS_MUI_MINVER)))
		return("muimaster.library v19 (MUI 3.8)");

	if(!(DelayClass = MUI_CreateCustomClass(NULL, MUIC_Slider, NULL,
			sizeof(struct DelayData), (APTR)DelayDispatch)))
		return("MUI slider subclass");

	BuildLabelArrays();

	/* All arguments, for translations whose format still names the
	   revision or the popup key. */
	SPrintf(WinTitle, GetString(MSG_PREFSTITLE_TXT), VERSION, REVISION, CX_PopKey);

	/* To know what each step would show; TryLayout checks the file
	   itself. */
	if((lock = Lock(BANNER_USER_PIC, ACCESS_READ)))
	{
		UserPic = FileHoldsAPicture(lock);
		UnLock(lock);
	}

	BuiltInPossible = (BOOL)(ScreenColourDepth(PubScreen) >= BANNER_MIN_DEPTH);

	if(PubScreen->Width < 800 || PubScreen->Height < 600)
		First = 2;

	for(i = First ; i < 4 ; i++)
	{
		LONG Kind = (Ladder[i].UserPic && UserPic) ? 1 :
			((Ladder[i].BuiltIn && BuiltInPossible) ? 2 : 0);

		if(Kind == LastKind && (LONG)Ladder[i].Scroller == LastScroller)
			continue;

		LastScroller = Ladder[i].Scroller;

		/* The banner really shown: the next skip test compares
		   with it. */
		Result = TryLayout((BOOL)Ladder[i].UserPic,
			(BOOL)Ladder[i].BuiltIn, (BOOL)Ladder[i].Scroller,
			&LastKind);

		if(Result != (STRPTR)ScreenTooSmall)
			break;
	}

	return(Result);
}

VOID
MUIGUI_Loop(struct WBStartup *StartupMsg)
{
	BOOL Done = FALSE;
	ULONG sigs = 0;
	LONG Error;

	while(!Done)
	{
		LONG id = DoMethod(App, MUIM_Application_NewInput, &sigs);

		/* Iconify and Hide replace the window; NULL while
		   iconified is fine for the requesters. */
		get(Win, MUIA_Window_Window, &Window);

		switch(id)
		{
			case RID_Test:

				HandleTest(StartupMsg);
				break;

			case RID_Save:

				PrefsFromGui(&CurrentPrefs);

				if(Error = WritePrefs("ENVARC:MagicMenu.prefs", &CurrentPrefs))
				{
					ShowError(MSG_ERROR_WRITING_PREFERENCES_TXT, Error);
					break;
				}

				/* Falls through to Use. */

			case RID_Use:

				PrefsFromGui(&CurrentPrefs);

				if(Error = WritePrefs("ENV:MagicMenu.prefs", &CurrentPrefs))
					ShowError(MSG_ERROR_WRITING_PREFERENCES_TXT, Error);

				NewPrefs(&CurrentPrefs);
				TestPrefsValid = FALSE;

				/* Falls through to... */

			case RID_Cancel:
			case MUIV_Application_ReturnID_Quit:

				Done = TRUE;
				break;

			case RID_GetFile:

				HandleGetFile();
				break;

			case RID_PDEnable:

				EnforceEnable(PDEnable, PUEnable);
				UpdateDependencies();
				break;

			case RID_PUEnable:

				EnforceEnable(PUEnable, PDEnable);
				UpdateDependencies();
				break;

			case RID_DepsChanged:

				UpdateDependencies();
				break;

			case RID_WhichPen:

				HandleWhichPen();
				UpdateDependencies();	/* the Shadow pen may be dead */
				break;

			case RID_ColorChanged:

				HandleColorChanged();
				break;

			case RID_MenOpen:

				HandlePrefsFile(FALSE);
				break;

			case RID_MenSaveAs:

				HandlePrefsFile(TRUE);
				break;

			case RID_MenAbout:

				ShowRequest(Window, GetString(MSG_ABOUT_TXT), VERSION, REVISION, DATE);
				break;

			case RID_MenReset:

				CopyMem(&DefaultPrefs, &CurrentPrefs, sizeof(CurrentPrefs));
				GuiFromPrefs(&CurrentPrefs);
				break;

			case RID_MenLastSaved:

				if(!(Error = ReadPrefs("ENVARC:MagicMenu.prefs", &CurrentPrefs)))
					GuiFromPrefs(&CurrentPrefs);
				else
					ShowError(MSG_ERROR_READING_PREFERENCES_TXT, Error);
				break;

			case RID_MenRestore:

				CopyMem(&InitialPrefs, &CurrentPrefs, sizeof(CurrentPrefs));
				GuiFromPrefs(&CurrentPrefs);
				break;
		}

		if(!Done && sigs)
		{
			sigs = Wait(sigs | SIGBREAKF_CTRL_C | SIGBREAKF_CTRL_E | SIGBREAKF_CTRL_F);

			/* Ctrl-E comes from StopPrefs() of MagicMenu. */
			if(sigs & (SIGBREAKF_CTRL_C | SIGBREAKF_CTRL_E))
				Done = TRUE;

			/* Another MagicMenuPrefs or the hotkey wants us in front. */
			if(sigs & SIGBREAKF_CTRL_F)
			{
				set(App, MUIA_Application_Iconified, FALSE);
				set(Win, MUIA_Window_Open, TRUE);
			}
		}
	}

	if(TestPrefsValid)
		NewPrefs(&TestPrefs);
}

VOID
MUIGUI_Close(VOID)
{
	if(App)
	{
		MUI_DisposeObject(App);
		App = NULL;
		Window = NULL;
	}

	/* Bitmap.mui reads it for as long as its object lives. */
	FreeBannerBitMap(BannerBitMap);
	BannerBitMap = NULL;

	if(DelayClass)
	{
		MUI_DeleteCustomClass(DelayClass);
		DelayClass = NULL;
	}

	if(MUIMasterBase)
	{
		CloseLibrary(MUIMasterBase);
		MUIMasterBase = NULL;
	}
}
