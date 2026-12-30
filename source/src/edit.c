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

#ifndef _SYSTEM_HEADERS_H
#include "system_headers.h"
#endif	/* _SYSTEM_HEADERS_H */

#include "MagicMenuPrefs_rev.h"

STRPTR VersTag = VERSTAG;

#define CATCOMP_ARRAY

#include "locale/magicmenu.h"

/* With less, MUI 5 shows a warning at every start. */
long __stack = 32000;

#if defined(__GNUC__)
/* libnix honours __stack only with __stkinit linked, "used" keeps it.
   __stdiowin 0: no console at Workbench start. */
extern void __stkinit(void);
void (*const __stkinit_ref)(void) __attribute__((used)) = __stkinit;
const char *__stdiowin = 0;
/* libnix would report a failed stack allocation through IntuitionBase,
   still NULL here. Without a message it exits with 20. */
void __request(const char *text) { (void)text; }
#endif

#ifndef _STORAGE_H
#include "storage.h"
#endif	/* _STORAGE_H */

#include "prefs.h"
#include "prefsgui.h"

struct MMPrefs CurrentPrefs;
struct MMPrefs InitialPrefs;

struct MMPrefs TestPrefs;
BOOL TestPrefsValid;

UBYTE MagicColours[8][3] =
{
	0x95,0x95,0x95,
	0x00,0x00,0x00,
	0xFF,0xFF,0xFF,
	0x3B,0x67,0xA2,
	0x7B,0x7B,0x7B,
	0xAF,0xAF,0xAF,
	0xAA,0x90,0x7C,
	0xFF,0xA9,0x97
};

struct StorageItem PrefsStorage[] =
{
#include "prefsitems.h"
};

#define NUM_ELEMENTS(a) (sizeof(a) / sizeof(a[0]))

#define SPREAD(c)	((c)<<24|(c)<<16|(c)<<8|c)	//(0x01010101UL * (c))

enum
{
	MODE_Edit,
	MODE_Save,
	MODE_Use
};

#define MAX_FILENAME_LENGTH 256

struct LoadThatColour
{
	WORD One,Which;
	ULONG RGB[3];
};

extern struct ExecBase	*SysBase;
extern struct Library	*DOSBase;

struct IntuitionBase	*IntuitionBase;
struct GfxBase		*GfxBase;
struct Library		*UtilityBase;
struct Library		*AslBase;
struct Library		*LocaleBase;
struct Library		*IconBase;

struct Catalog		*Catalog;

#define COLOUR_PENS	 21

LONG			 Pens[COLOUR_PENS];
BOOL			 GotPens;
BOOL			 ScreenIsTrueColour;

BOOL			 V39;
WORD			 ProgramMode;
BOOL			 CreateIcons;

UBYTE			 CX_PopKey[200];

struct Screen		*CustomScreen;
struct Screen		*PubScreen;
struct Window		*Window;

WORD			 WhichPen;

BPTR			 HomeDir;
UBYTE			 FileName[MAX_FILENAME_LENGTH];

extern struct Image	 Demo_8_Image;
extern struct Image	 Demo_11_Image;

struct BitMap		*SampleMenu;
LONG			 SampleMenuWidth,SampleMenuHeight;

struct MsgPort		*ReplyPort;
struct MsgPort		*GlobalPort;

STRPTR
GetString(ULONG ID)
{
	return(GetCatalogText(ID, CatCompArray[ID]));
}

VOID
AddIcon(STRPTR Name)
{
	STATIC UWORD DefaultPrefsIconI1Data[] =
	{
	/* Plane 0 */
	    0x0000,0x0000,0x0004,0x0000,0x0000,0x0000,0x0001,0x0000,
	    0x0000,0x07FF,0x8000,0x4000,0x0000,0x1800,0x6000,0x1000,
	    0x0000,0x20FC,0x1000,0x0800,0x0000,0x4102,0x0800,0x0C00,
	    0x0000,0x4082,0x0800,0x0C00,0x0000,0x4082,0x0800,0x0C00,
	    0x0000,0x2104,0x0800,0x0C00,0x0000,0x1E18,0x1000,0x0C00,
	    0x0000,0x0060,0x2000,0x0C00,0x0000,0x0080,0xC000,0x0C00,
	    0x0000,0x0103,0x0000,0x0C00,0x0000,0x021C,0x0000,0x0C00,
	    0x0000,0x0108,0x0000,0x0C00,0x0000,0x00F0,0x0000,0x0C00,
	    0x0000,0x0108,0x0000,0x0C00,0x0000,0x0108,0x0000,0x0C00,
	    0x4000,0x00F0,0x0000,0x0C00,0x1000,0x0000,0x0000,0x0C00,
	    0x0400,0x0000,0x0000,0x0C00,0x01FF,0xFFFF,0xFFFF,0xFC00,
	    0x0000,0x0000,0x0000,0x0000,
	/* Plane 1 */
	    0xFFFF,0xFFFF,0xFFF8,0x0000,0xD555,0x5555,0x5556,0x0000,
	    0xD555,0x5000,0x5555,0x8000,0xD555,0x47FF,0x9555,0x6000,
	    0xD555,0x5F03,0xE555,0x5000,0xD555,0x3E55,0xF555,0x5000,
	    0xD555,0x3F55,0xF555,0x5000,0xD555,0x3F55,0xF555,0x5000,
	    0xD555,0x5E53,0xF555,0x5000,0xD555,0x4147,0xE555,0x5000,
	    0xD555,0x551F,0xD555,0x5000,0xD555,0x557F,0x1555,0x5000,
	    0xD555,0x54FC,0x5555,0x5000,0xD555,0x55E1,0x5555,0x5000,
	    0xD555,0x54F5,0x5555,0x5000,0xD555,0x5505,0x5555,0x5000,
	    0xD555,0x54F5,0x5555,0x5000,0xD555,0x54F5,0x5555,0x5000,
	    0x3555,0x5505,0x5555,0x5000,0x0D55,0x5555,0x5555,0x5000,
	    0x0355,0x5555,0x5555,0x5000,0x0000,0x0000,0x0000,0x0000,
	    0x0000,0x0000,0x0000,0x0000
	};

	STATIC struct Image DefaultPrefsIconI1 =
	{
	    0, 0,			/* Upper left corner */
	    54, 23, 2,			/* Width, Height, Depth */
	    DefaultPrefsIconI1Data,		/* Image data */
	    0x0003, 0x0000,		/* PlanePick, PlaneOnOff */
	    NULL			/* Next image */
	};

	STATIC UBYTE *DefaultPrefsIconTools[] =
	{
	    "ACTION=USE",
	    NULL
	};

	STATIC struct DiskObject DefaultPrefsIcon =
	{
	    WB_DISKMAGIC,		/* Magic Number */
	    WB_DISKVERSION,		/* Version */
	    {				/* Embedded Gadget Structure */
		NULL,			/* Next Gadget Pointer */
		0, 0, 54, 23,		/* Left,Top,Width,Height */
		GFLG_GADGIMAGE | GADGBACKFILL,	/* Flags */
		GACT_RELVERIFY | GACT_IMMEDIATE,		/* Activation Flags */
		BOOLGADGET,		/* Gadget Type */
		(APTR)&DefaultPrefsIconI1,	/* Render Image */
		NULL,			/* Select Image */
		NULL,			/* Gadget Text */
		NULL,			/* Mutual Exclude */
		NULL,			/* Special Info */
		0,			/* Gadget ID */
		NULL,			/* User Data */
	    },
	    WBPROJECT,			/* Icon Type */
	    (char *)"MagicMenuPrefs",		/* Default Tool */
	    DefaultPrefsIconTools,			/* Tool Type Array */
	    NO_ICON_POSITION,		/* Current X */
	    NO_ICON_POSITION,		/* Current Y */
	    NULL,			/* Drawer Structure */
	    NULL,			/* Tool Window */
	    0				/* Stack Size */
	};

	if(CreateIcons)
	{
		if(IconBase = OpenLibrary("icon.library",37))
		{
			struct DiskObject *Icon;

			if(Icon = GetDiskObjectNew("ENV:sys/def_pref"))
			{
				Icon->do_DefaultTool = DefaultPrefsIcon.do_DefaultTool;

				PutDiskObject(Name,Icon);

				FreeDiskObject(Icon);
			}
			else
				PutDiskObject(Name,&DefaultPrefsIcon);

			CloseLibrary(IconBase);
		}
	}
}

STATIC VOID
InitMMMessage(struct MMMessage *Message)
{
	memset(Message,0,sizeof(*Message));

	Message->Message.mn_ReplyPort = ReplyPort;
	Message->Message.mn_Length = sizeof(*Message);
}

BOOL
AskPrefs(struct MMPrefs *Prefs,STRPTR CxPopKey)
{
	struct MsgPort *MMPort;
	struct MMMessage Message;
	BOOL Result;

	Result = FALSE;

	InitMMMessage(&Message);

	Message.Class = MMC_GETCONFIG;

	Forbid();

	if(MMPort = FindPort(MMPORT_NAME))
	{
		PutMsg(MMPort,(struct Message *)&Message);

		WaitPort(ReplyPort);
		GetMsg(ReplyPort);

		if(Message.Class == MMC_GETCONFIG)
		{
			ULONG size = Message.Arg2;

			if(size == 0)
				size = MMPREFS_SIZE_2X;
			else if(size > sizeof(*Prefs))
				size = sizeof(*Prefs);	/* newer peer */

			/* What the peer does not have stays zero, "never
			   set" in common.c. */
			memset(Prefs,0,sizeof(*Prefs));
			CopyMem(Message.Ptr1,Prefs,size);

			if(CxPopKey)
				strncpy(CxPopKey,Message.Ptr2,99);

			Result = TRUE;
		}
	}

	Permit();

	return(Result);
}

VOID
NewPrefs(struct MMPrefs *Prefs)
{
	struct MsgPort *MMPort;
	struct MMMessage Message;

	InitMMMessage(&Message);

	Message.Class = MMC_NEWCONFIG;
	Message.Ptr1 = Prefs;
	Message.Ptr2 = CX_PopKey;
	Message.Arg2 = sizeof(*Prefs);

	Prefs->mmp_Magic = MMPREFS_MAGIC;
	Prefs->mmp_Version = MMPREFS_VERSION;

	Forbid();

	if(MMPort = FindPort(MMPORT_NAME))
	{
		PutMsg(MMPort,(struct Message *)&Message);

		WaitPort(ReplyPort);
		GetMsg(ReplyPort);
	}

	Permit();
}

VOID
UpdateSample(struct MMPrefs *Prefs)
{
	struct LoadThatColour LoadTable[13+1];
	ULONG Colours[13][3];
	LONG i;

	DerivedColours((ULONG (*)[3])&Prefs->mmp_LightEdge,Colours);
	CopyMem(&Prefs->mmp_LightEdge,Colours[7],6 * sizeof(Colours[0]));

	for(i = 0 ; i < 13 ; i++)
	{
		LoadTable[i].One	= 1;
		LoadTable[i].Which	= Pens[8+i];
		CopyMem(Colours[i],LoadTable[i].RGB,sizeof(Colours[0]));
	}

	LoadTable[13].One = 0;

	LoadRGB32(&PubScreen->ViewPort,(ULONG *)LoadTable);
}

VOID
ShowError(LONG ID,LONG Error)
{
	UBYTE FaultBuffer[100];

	Fault(Error,NULL,FaultBuffer,sizeof(FaultBuffer));

	ShowRequest(Window,"%s\n%s",GetString(ID),FaultBuffer);
}

LONG
ReadPrefs(STRPTR Name,struct MMPrefs *HerePlease)
{
	struct MMPrefs LocalPrefs;
	LONG Error;

	memset(&LocalPrefs,0,sizeof(LocalPrefs));

	if(!(Error = RestoreData(Name,"MagicMenu",MMPREFS_VERSION,PrefsStorage,ITEM_TABLE_SIZE(PrefsStorage),MMPREFS_MIN_ITEMS,&LocalPrefs)))
		CopyMem(&LocalPrefs,HerePlease,sizeof(struct MMPrefs));

	return(Error);
}

LONG
WritePrefs(STRPTR Name,struct MMPrefs *ThisPlease)
{
	return(StoreData(Name,"MagicMenu",MMPREFS_VERSION,PrefsStorage,ITEM_TABLE_SIZE(PrefsStorage),ThisPlease));
}

VOID
DeleteBitMap(struct BitMap *BitMap, LONG Width, LONG Height)
{
	if(BitMap)
	{
		LONG i;

		WaitBlit();

		for(i = 0 ; i < BitMap->Depth ; i++)
		{
			if(BitMap->Planes[i])
				FreeRaster(BitMap->Planes[i], Width, Height);
		}

		FreeVec(BitMap);
	}
}

/* Below V39 there is no GetBitMapAttr, but no RTG either: BitMap->Depth is
   exact. */
LONG
ScreenColourDepth(struct Screen *Screen)
{
	struct BitMap *BitMap = Screen->RastPort.BitMap;

	if(V39)
		return((LONG)GetBitMapAttr(BitMap, BMA_DEPTH));

	return((LONG)BitMap->Depth);
}

struct BitMap *
CreateBitMap(LONG Depth,LONG Width,LONG Height)
{
	struct BitMap *BitMap;
	LONG Extra;

	if(Depth > 8)
		Extra = sizeof(PLANEPTR) * (Depth - 8);
	else
		Extra = 0;

	if(BitMap = AllocVec(sizeof(struct BitMap) + Extra,MEMF_ANY|MEMF_CLEAR|MEMF_PUBLIC))
	{
		LONG i;

		InitBitMap(BitMap,Depth,Width,Height);

		for(i = 0 ; i < BitMap->Depth ; i++)
		{
			if(!(BitMap->Planes[i] = AllocRaster(Width,Height)))
			{
				DeleteBitMap(BitMap,Width,Height);

				return(NULL);
			}
		}
	}

	return(BitMap);
}

STATIC VOID
ReleasePens(struct ColorMap *ColorMap)
{
	LONG i;

	for(i = 0 ; i < COLOUR_PENS ; i++)
	{
		if(Pens[i] != -1)
		{
			ReleasePen(ColorMap,Pens[i]);
			Pens[i] = -1;
		}
	}

}

STATIC BOOL
AllocatePens(struct ColorMap *ColorMap)
{
	STATIC Tag Tags[] =
	{
		OBP_Precision, PRECISION_IMAGE,
		OBP_FailIfBad, TRUE,

		TAG_DONE
	};

	BOOL GotPens;
	LONG i;

	for(i = 0 ; i < 8 ; i++)
		Pens[i] = ObtainBestPenA(ColorMap,SPREAD(MagicColours[i][0]),SPREAD(MagicColours[i][1]),SPREAD(MagicColours[i][2]),(struct TagItem *)Tags);

	for(i = 8 ; i < COLOUR_PENS ; i++)
		Pens[i] = ObtainPen(ColorMap,-1,0,0,0,PEN_EXCLUSIVE|PEN_NO_SETCOLOR);

	GotPens = TRUE;

	for(i = 0 ; i < COLOUR_PENS ; i++)
	{
		if(Pens[i] == -1)
		{
			GotPens = FALSE;
			break;
		}
	}

	if(!GotPens)
		ReleasePens(ColorMap);

	return(GotPens);
}

STATIC VOID
CloseAll(VOID)
{
	DeleteMsgPort(ReplyPort);

	if(GlobalPort)
	{
		Forbid();

		RemPort(GlobalPort);
		FreeVec(GlobalPort);

		Permit();
	}

	MUIGUI_Close();

	DeleteBitMap(SampleMenu,SampleMenuWidth,SampleMenuHeight);

	if(V39 && PubScreen)
		ReleasePens(PubScreen->ViewPort.ColorMap);

	if(IntuitionBase)
	{
		if(CustomScreen)
			CloseScreen(CustomScreen);
		else
			UnlockPubScreen(NULL,PubScreen);
	}

	if(HomeDir)
		CurrentDir(HomeDir);

	if(Catalog)
		CloseCatalog(Catalog);

	CloseLibrary(LocaleBase);

	CloseLibrary(AslBase);

	CloseLibrary(UtilityBase);

	CloseLibrary(GfxBase);

	CloseLibrary(IntuitionBase);
}

STATIC STRPTR
OpenAll(struct WBStartup *StartupMsg)
{
	LONG i,Error;
	BOOL NewFileName;
	STRPTR Result;
	struct MsgPort *SomePort;

	for(i = 0 ; i < NUM_ELEMENTS(Pens) ; i++)
		Pens[i] = -1;

	ProgramMode = MODE_Edit;
	CreateIcons = TRUE;

	strcpy(CX_PopKey,"control alt space");

	NewFileName = FALSE;

	strcpy(FileName,"ENV:MagicMenu.prefs");

	if(!(IntuitionBase = (struct IntuitionBase *)OpenLibrary("intuition.library",37)))
		return("intuition.library V37");

	if(!(GfxBase = (struct GfxBase *)OpenLibrary("graphics.library",37)))
		return("graphics.library V37");

	V39 = (BOOL)(GfxBase->LibNode.lib_Version >= 39);

	if(!(UtilityBase = OpenLibrary("utility.library",37)))
		return("utility.library V37");

	if(!(AslBase = OpenLibrary("asl.library",37)))
		return("asl.library V37");

	if(LocaleBase = OpenLibrary("locale.library",38))
		Catalog = OpenCatalogA(NULL,"magicmenu.catalog",NULL);

	if(StartupMsg)
	{
		if(IconBase = OpenLibrary("icon.library",0))
		{
			struct DiskObject *Icon;
			LONG WhichArg;

			if(StartupMsg->sm_NumArgs > 1)
			{
				WhichArg = 1;

				strcpy(FileName,StartupMsg->sm_ArgList[WhichArg].wa_Name);

				NewFileName = TRUE;
			}
			else
				WhichArg = 0;

			HomeDir = CurrentDir(StartupMsg->sm_ArgList[WhichArg].wa_Lock);

			if(Icon = GetDiskObject(StartupMsg->sm_ArgList[WhichArg].wa_Name))
			{
				char *Result;

				if(WhichArg)
				{
					if(Result = FindToolType(Icon->do_ToolTypes,"ACTION"))
					{
						if(MatchToolValue(Result,"EDIT"))
							ProgramMode = MODE_Edit;
						else if (MatchToolValue(Result,"SAVE"))
							ProgramMode = MODE_Save;
						else if (MatchToolValue(Result,"USE"))
							ProgramMode = MODE_Use;
					}
				}
				else
				{
					if(FindToolType(Icon->do_ToolTypes,"EDIT"))
						ProgramMode = MODE_Edit;
					else if (FindToolType(Icon->do_ToolTypes,"SAVE"))
						ProgramMode = MODE_Save;
					else if (FindToolType(Icon->do_ToolTypes,"USE"))
						ProgramMode = MODE_Use;

					if(Result = FindToolType(Icon->do_ToolTypes,"CREATEICONS"))
					{
						if(MatchToolValue(Result,"NO"))
							CreateIcons = FALSE;
					}

					if(Result = FindToolType(Icon->do_ToolTypes,"PUBSCREEN"))
						PubScreen = LockPubScreen(Result);
				}

				if(Result = FindToolType(Icon->do_ToolTypes,"CX_POPKEY"))
				{
					strncpy(CX_PopKey,Result,sizeof(CX_PopKey) - 1);
					CX_PopKey[sizeof(CX_PopKey) - 1] = '\0';
				}

				FreeDiskObject(Icon);
			}

			CloseLibrary(IconBase);
		}
	}
	else
	{
		struct
		{
			STRPTR From;
			LONG Edit;
			LONG Use;
			LONG Save;
			STRPTR PubScreen;
			LONG *CX_Priority;	/* accepted, without effect */
			STRPTR CX_PopKey;
			STRPTR CX_PopUp;	/* accepted, without effect */
		} Params;

		struct RDArgs *Args;

		memset(&Params,0,sizeof(Params));

		if(Args = ReadArgs("FROM,EDIT/S,USE/S,SAVE/S,PUBSCREEN/K,CX_PRIORITY/N/K,CX_POPKEY/K,CX_POPUP/K",(LONG *)&Params,NULL))
		{
			if(Params.From)
			{
				strncpy(FileName,Params.From,sizeof(FileName) - 1);
				FileName[sizeof(FileName) - 1] = '\0';
				NewFileName = TRUE;
			}

			if(Params.Edit)
				ProgramMode = MODE_Edit;
			else if (Params.Use)
				ProgramMode = MODE_Use;
			else if (Params.Save)
				ProgramMode = MODE_Save;

			if(Params.PubScreen)
				PubScreen = LockPubScreen(Params.PubScreen);

			if(Params.CX_PopKey)
			{
				strncpy(CX_PopKey,Params.CX_PopKey,sizeof(CX_PopKey) - 1);
				CX_PopKey[sizeof(CX_PopKey) - 1] = '\0';
			}

			FreeArgs(Args);
		}
	}

	if(!(ReplyPort = CreateMsgPort()))
		return("reply port");

	CopyMem(&DefaultPrefs,&CurrentPrefs,sizeof(CurrentPrefs));

	if(NewFileName || !AskPrefs(&CurrentPrefs,CX_PopKey))
	{
		Error = ReadPrefs(FileName,&CurrentPrefs);

		/* Only the editor may start with a file that does not
		   exist: saving or using one would store the defaults. */
		if(Error != 0 && (Error != ERROR_OBJECT_NOT_FOUND || ProgramMode != MODE_Edit))
		{
			ShowError(MSG_ERROR_READING_PREFERENCES_TXT,Error);

			ProgramMode = MODE_Edit;
		}
	}

	/* Save and Use do their work beside an open editor. */
	if(ProgramMode != MODE_Edit)
		return(NULL);

	Forbid();

	if(SomePort = FindPort("« MagicMenu Preferences »"))
	{
		Signal(SomePort->mp_SigTask,SIGBREAKF_CTRL_F);
		Permit();

		return("");
	}

	if(GlobalPort = (struct MsgPort *)AllocVec(sizeof(struct MsgPort),MEMF_ANY|MEMF_PUBLIC|MEMF_CLEAR))
	{
		GlobalPort->mp_Node.ln_Name = "« MagicMenu Preferences »";
		GlobalPort->mp_Node.ln_Pri = 1;
		GlobalPort->mp_SigTask = FindTask(NULL);
		GlobalPort->mp_Flags = PA_IGNORE;

		AddPort(GlobalPort);
	}

	Permit();

	if(!GlobalPort)
		return("global port");

	CopyMem(&CurrentPrefs,&InitialPrefs,sizeof(CurrentPrefs));

	if(!PubScreen)
	{
		if(!(PubScreen = LockPubScreen(NULL)))
			return("public screen");
	}

	if(V39)
	{
		struct Screen *WhichScreen;
		struct ColorMap *CMap;

		WhichScreen = PubScreen;

		CMap = PubScreen->ViewPort.ColorMap;

		GotPens = AllocatePens(CMap);

		if(!GotPens)
		{
			if(CustomScreen = OpenScreenTags(NULL,
				SA_LikeWorkbench,	TRUE,
				SA_Depth,		5,
				SA_Title,		VERS " (" DATE ")",
				SA_SharePens,		TRUE,
				SA_Behind,		TRUE,
/*				SA_Colors32,		Colours,*/
			TAG_DONE))
			{
				if(GotPens = AllocatePens(CustomScreen->ViewPort.ColorMap))
				{
					CMap = CustomScreen->ViewPort.ColorMap;

					WhichScreen = CustomScreen;
				}
			}
		}

		if(GotPens)
		{
			struct Image *WhichImage;
			LONG MaxDepth = 1;

			/* Deep enough for the highest pen. */
			for(i = 0 ; i < COLOUR_PENS ; i++)
			{
				while(Pens[i] >= (1 << MaxDepth))
					MaxDepth++;
			}

			if(WhichScreen->Font->ta_YSize >= 11)
				WhichImage = &Demo_11_Image;
			else
				WhichImage = &Demo_8_Image;

			if(SampleMenu = CreateBitMap(MaxDepth,SampleMenuWidth = WhichImage->Width,SampleMenuHeight = WhichImage->Height))
			{
				struct BitMap WhichBitMap;
				UBYTE Mapping[32];
				LONG i;

				memset(Mapping,0,sizeof(Mapping));

				for(i = 0 ; i < 21 ; i++)
					Mapping[i+1] = Pens[i];

				CreateBitMapFromImage(WhichImage,&WhichBitMap);

				RecolourBitMap(&WhichBitMap,SampleMenu,Mapping,SampleMenuWidth);
			}
			else
				GotPens = FALSE;

			if(CustomScreen && GotPens)
			{
				UnlockPubScreen(NULL,PubScreen);
				PubScreen = CustomScreen;
			}
		}

		if(!GotPens)
		{
			ReleasePens(CMap);

			if(CustomScreen)
			{
				CloseScreen(CustomScreen);
				CustomScreen = NULL;
			}
		}
	}

	/* For the precision and the Shadow pen, see prefsgui.c. */
	ScreenIsTrueColour = (ScreenColourDepth(PubScreen) >= 15);

	if(GotPens)
		UpdateSample(&CurrentPrefs);

	/* Not before it has a window. */
	if(!(Result = MUIGUI_Open()) && CustomScreen)
		ScreenToFront(CustomScreen);

	return(Result);
}

int
main(int argc,char **argv)
{
	struct WBStartup *StartupMsg;
	STRPTR Result;
	LONG Error;
	int ReturnCode;

	if(SysBase->LibNode.lib_Version < 37)
	{
		((struct Process *)FindTask(NULL))->pr_Result2 = ERROR_INVALID_RESIDENT_LIBRARY;
		return(RETURN_FAIL);
	}

	SetProgramName("MagicMenuPrefs");

	ReturnCode = RETURN_OK;

	if(argc)
		StartupMsg = NULL;
	else
		StartupMsg = (struct WBStartup *)argv;

	Result = OpenAll(StartupMsg);

	if(Result)
	{
		if(Result[0])
		{
			/* A whole sentence, so without the "Error
			   initializing %s" frame. */
			if(argc)
			{
				Printf("MagicMenu: ");
				if(Result == (STRPTR)ScreenTooSmall)
					Printf(Result);
				else
					Printf(GetString(MSG_SETUP_FAILURE_TXT),Result);
				Printf("\n");
			}
			else
			{
				if(IntuitionBase)
				{
					if(Result == (STRPTR)ScreenTooSmall)
						ShowRequest(Window,Result);
					else
						ShowRequest(Window,GetString(MSG_SETUP_FAILURE_TXT),Result);
				}
			}

			ReturnCode = RETURN_FAIL;
		}
	}
	else
	{
		switch(ProgramMode)
		{
			case MODE_Edit:

				MUIGUI_Loop(StartupMsg);
				break;

			case MODE_Save:

				if(Error = WritePrefs("ENVARC:MagicMenu.prefs",&CurrentPrefs))
				{
					ShowError(MSG_ERROR_WRITING_PREFERENCES_TXT,Error);
					ReturnCode = RETURN_ERROR;
					break;
				}

				/* Falls through to Use, like the buttons of the GUI. */

			case MODE_Use:

				if(Error = WritePrefs("ENV:MagicMenu.prefs",&CurrentPrefs))
				{
					ShowError(MSG_ERROR_WRITING_PREFERENCES_TXT,Error);
					ReturnCode = RETURN_ERROR;
				}

				NewPrefs(&CurrentPrefs);
				break;
		}
	}

	CloseAll();

	return(ReturnCode);
}
