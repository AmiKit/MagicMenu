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

/* What MagicMenu and MagicMenuPrefs share. */

#include "system_headers.h"
#include "prefs.h"

extern struct ExecBase		*SysBase;
extern struct Library		*DOSBase;
extern struct IntuitionBase	*IntuitionBase;
extern struct GfxBase		*GfxBase;
extern struct Library		*LocaleBase;
extern struct Catalog		*Catalog;

struct MMPrefs DefaultPrefs =
{
	MMPREFS_MAGIC,				/* Magic */
	MMPREFS_VERSION,			/* Version */
	MT_AUTO,				/* MenuType */
	TRUE,					/* Enabled */
	TRUE,					/* MarkSub */
	FALSE,					/* DblBorder */
	TRUE,					/* NonBlocking */
	TRUE,					/* KCEnabled */
	TRUE,					/* KCGoTop */
	TRUE,					/* KCRAltRCommand */
	TRUE,					/* PUCenter */
	FALSE,					/* PreferScreenColours */
	FALSE,					/* Delayed */
	TRUE,					/* DrawFrame */
	TRUE,					/* CastShadows */

	MODE_STD,				/* PDMode */
	LOOK_MC,				/* PDLook */
	MODE_STD,				/* PUMode */
	LOOK_MC,				/* PULook */

	"rcommand space",			/* KCKeyStr; 2.04 does not know "ramiga" */

	PRECISION_GUI,				/* Precision */

	0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF,	/* LightEdge */
	0x00000000, 0x00000000, 0x00000000,	/* DarkEdge */
	0x95959595, 0x95959595, 0x95959595,	/* Background */
	0x00000000, 0x00000000, 0x00000000,	/* TextCol */
	0x00000000, 0x00000000, 0x00000000,	/* HiCol */
	0x3B3B3B3B, 0x67676767, 0xa3a3a3a3,	/* FillCol */

	FALSE,					/* Transparency */
	FALSE,					/* HighlightDisabled */
	0,					/* SeparatorBarStyle */
	FALSE,					/* VerifyPatches */
	FALSE,					/* FixPatches */
	"",
	TRUE,
	FALSE,
	FALSE
};

STRPTR
GetCatalogText (ULONG ID, STRPTR Builtin)
{
	if (Catalog)
	{
		STRPTR String = GetCatalogStr (Catalog, ID, Builtin);

		if (String[0])
			return (String);
	}

	return (Builtin);
}

/* This is how a linked list of directory search paths looks like. */

struct Path
{
	BPTR path_Next;	/* Pointer to next entry */
	BPTR path_Lock;	/* The drawer in question; may be NULL */
};

STATIC BPTR
ClonePath (BPTR StartPath)
{
	struct Path *First, *Last, *List, *New;

	for (List = BADDR (StartPath), First = Last = NULL; List; List = BADDR (List->path_Next))
	{
		if (List->path_Lock)
		{
			if (New = AllocVec (sizeof (struct Path), MEMF_ANY))
			{
				if (New->path_Lock = DupLock (List->path_Lock))
				{
					New->path_Next = NULL;

					if (Last)
						Last->path_Next = MKBADDR (New);

					if (!First)
						First = New;

					Last = New;
				}
				else
				{
					FreeVec (New);
					break;
				}
			}
			else
				break;
		}
	}

	return (MKBADDR (First));
}

STATIC VOID
AttachCLI (struct WBStartup * Startup)
{
	struct CommandLineInterface *DestCLI;

	/* Note: FreeDosObject can't free it, but the DOS */
	/*       process termination code can. */

	if (DestCLI = AllocDosObject (DOS_CLI, NULL))
	{
		struct MsgPort *ReplyPort;
		struct Process *Dest;

		DestCLI->cli_DefaultStack = 4096 / sizeof (ULONG);

		Dest = (struct Process *) FindTask (NULL);

		Dest->pr_CLI = MKBADDR (DestCLI);
		Dest->pr_Flags |= PRF_FREECLI;  /* Mark for cleanup */

		Forbid ();

		ReplyPort = Startup->sm_Message.mn_ReplyPort;

		/* Does the reply port data point somewhere sensible? */

		if (ReplyPort && (ReplyPort->mp_Flags & PF_ACTION) == PA_SIGNAL && TypeOfMem (ReplyPort->mp_SigTask))
		{
			struct Process *Father;

			/* Get the address of the process that sent the startup message */

			Father = (struct Process *) ReplyPort->mp_SigTask;

			/* Just to be on the safe side... */

			if (Father->pr_Task.tc_Node.ln_Type == NT_PROCESS)
			{
				struct CommandLineInterface *SourceCLI;

				/* Is there a CLI attached? */

				if (SourceCLI = BADDR (Father->pr_CLI))
				{
					STRPTR Prompt;

					/* Clone the other CLI data. */

					if (Prompt = (STRPTR) BADDR (SourceCLI->cli_Prompt))
						SetPrompt (&Prompt[1]);

					if (SourceCLI->cli_DefaultStack > DestCLI->cli_DefaultStack)
						DestCLI->cli_DefaultStack = SourceCLI->cli_DefaultStack;

					if (SourceCLI->cli_CommandDir)
						DestCLI->cli_CommandDir = ClonePath (SourceCLI->cli_CommandDir);
				}
			}
		}

		Permit ();
	}
}

/* Starts another program without waiting for it. Started from an icon we
   have no command path, so it gets a copy of Workbench's. When the user has
   Asked for it, a window opens for what it prints: why it did not start. */
VOID
StartProgram (STRPTR Name, struct WBStartup * Startup, BOOL Asked)
{
	BPTR In, Out;

	if (In = Open ("NIL:", MODE_NEWFILE))
	{
		if (!Asked || !(Out = Open ("CON:////MagicMenu/AUTO/CLOSE/WAIT", MODE_NEWFILE)))
			Out = Open ("NIL:", MODE_NEWFILE);

		if (Out)
		{
			if (Startup && !Cli ())
				AttachCLI (Startup);

			SystemTags (Name,
				SYS_Input, In,
				SYS_Output, Out,
				SYS_Asynch, TRUE,
				NP_Name, Name,
				NP_StackSize, 8192L,
				TAG_DONE);
		}
		else
			Close (In);
	}
}

VOID
CreateBitMapFromImage (struct Image * Image, struct BitMap * BitMap)
{
	PLANEPTR Data;
	ULONG Modulo;
	LONG i, Mask;

	LONG Depth = Image->Depth;

	/* The Image is foreign, struct BitMap has Planes[8]. */
	if (Depth > 8)
		Depth = 8;

	memset(BitMap,0,sizeof(*BitMap));
	InitBitMap (BitMap, Depth, Image->Width, Image->Height);

	Modulo = BitMap->BytesPerRow * BitMap->Rows;
	Data = (PLANEPTR) Image->ImageData;

	for (i = 0, Mask = 1; i < BitMap->Depth; i++, Mask += Mask)
	{
		if (Image->PlanePick & Mask)
		{
			BitMap->Planes[i] = Data;

			Data += Modulo;
		}
		else
		{
			if (Image->PlaneOnOff & Mask)
				BitMap->Planes[i] = (PLANEPTR) ~ 0;
		}
	}
}

VOID
RecolourBitMap (struct BitMap *Src, struct BitMap *Dst, UBYTE * Mapping, LONG Width)
{
	extern VOID __ASM RemapBitMap(REG(a0, struct BitMap *srcbm),REG(a1, struct BitMap *destbm),REG(a2, UBYTE *table),REG(d0, LONG width));

	/* remap.a checks nothing: a depth of 0 or over 8 leaves its jump
	   tables, zero columns or rows loop 65536 times, and the images
	   are foreign. The glyph stays undrawn; *good = FALSE would keep the
	   whole menu closed. */
	if (Src->Depth < 1 || Src->Depth > 8 || Dst->Depth < 1 || Dst->Depth > 8)
		return;

	if (Width <= 0 || Src->Rows == 0 || Dst->Rows == 0)
		return;

	WaitBlit();
	RemapBitMap(Src,Dst,Mapping,Width);
}

VOID
ShowRequest(struct Window *Window,STRPTR Text,...)
{
	struct EasyStruct Easy;
	va_list VarArgs;

	Easy.es_StructSize	= sizeof(struct EasyStruct);
	Easy.es_Flags		= NULL;
	Easy.es_Title		= "MagicMenu";
	Easy.es_TextFormat	= Text;
	Easy.es_GadgetFormat	= "Ok";

	va_start(VarArgs,Text);
	EasyRequestArgs(Window,&Easy,NULL,(APTR)VarArgs);
	va_end(VarArgs);
}

STATIC ULONG
Component(LONG v)
{
	return((v < 0 ? 0 : v > 255 ? 255 : v) * 0x01010101UL);
}

/* What follows from the six pens (mmp_LightEdge and behind it): the corner
   between the two edges, then Background and Fill, each darker, as it is and
   brighter. */
VOID
DerivedColours(ULONG Pens[][3], ULONG Out[][3])
{
	/* Nothing is darker than black. There the two greys change places, for
	   disabled entries are written in the darker one. */
	LONG Step = (Pens[2][0] | Pens[2][1] | Pens[2][2]) >> 24 ? 26 : -26;
	LONG c, i;

	for(c = 0 ; c < 3 ; c++)
	{
		Out[0][c] = Component(((Pens[0][c] >> 24) + (Pens[1][c] >> 24) + 1) / 2);

		for(i = -1 ; i <= 1 ; i++)
		{
			Out[2 + i][c] = Component((LONG)(Pens[2][c] >> 24) + Step * i);
			Out[5 + i][c] = Component((LONG)(Pens[5][c] >> 24) + 26 * i);
		}
	}
}

/* The accessors below turn a missing value (zero, from an older file) or a
   garbage one into the default. Read these fields only through them. */

/* An unwritten field defers to the old global switch. Returns 0 or 1, the
   index of the editor's cycles. */
BOOL
SplitBool(UBYTE v, BOOL Legacy)
{
	if(v == MMP_SPLIT_OFF)
		return(FALSE);

	if(v == MMP_SPLIT_ON)
		return(TRUE);

	return(Legacy != FALSE);
}

/* Per-type value, else the pre-3.0 global, else the default. */
UBYTE
ShadowDistance(struct MMPrefs *Prefs, BOOL PopUp)
{
	UBYTE d = PopUp ? Prefs->mmp_PUShadowDist : Prefs->mmp_PDShadowDist;

	if(d < MMP_SHADOW_DIST_MIN || d > MMP_SHADOW_DIST_MAX)
		d = Prefs->mmp_ShadowDistance;

	if(d < MMP_SHADOW_DIST_MIN || d > MMP_SHADOW_DIST_MAX)
		d = MMP_SHADOW_DIST_DEFAULT;

	return(d);
}

UBYTE
ShadowIntensity(struct MMPrefs *Prefs, BOOL PopUp)
{
	UBYTE i = PopUp ? Prefs->mmp_PUShadowInt : Prefs->mmp_PDShadowInt;

	if(i < MMP_SHADOW_INT_MIN || i > MMP_SHADOW_INT_MAX)
		i = Prefs->mmp_ShadowIntensity;

	if(i < MMP_SHADOW_INT_MIN || i > MMP_SHADOW_INT_MAX)
		i = MMP_SHADOW_INT_DEFAULT;

	return(i);
}

/* How long the pointer must rest before a delayed menu opens, in units of
   MMP_DELAY_UNIT_MS; 0 = at once. */
UBYTE
OpenDelay(struct MMPrefs *Prefs, BOOL PopUp)
{
	UBYTE d = PopUp ? Prefs->mmp_PUOpenDelay : Prefs->mmp_PDOpenDelay;

	if(d == MMP_DELAY_OFF)
		return(0);

	if(d < MMP_DELAY_MIN || d > MMP_DELAY_MAX)
		return(Prefs->mmp_Delayed ? MMP_DELAY_DEFAULT : 0);

	return(d);
}

/* What this menu type is filled with; an unwritten field falls back to the
   three old booleans. HasImage: the editor has a path, the commodity a
   loaded picture. */
UBYTE
BackgroundMode(struct MMPrefs *Prefs, BOOL PopUp, BOOL HasImage)
{
	UBYTE m = PopUp ? Prefs->mmp_PUBackground : Prefs->mmp_PDBackground;

	if(m >= MMP_BG_COLOUR && m <= MMP_BG_SEEIMAGE)
		return(m);

	if(HasImage)
		return(Prefs->mmp_TransBackfill ? MMP_BG_SEEIMAGE : MMP_BG_IMAGE);

	if(!Prefs->mmp_Transparency || (!PopUp && !Prefs->mmp_PDTransparent))
		return(MMP_BG_COLOUR);

	return(MMP_BG_SEE);
}
