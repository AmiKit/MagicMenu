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

#ifndef _GLOBAL_H
#include "global.h"
#endif /* _GLOBAL_H */

STATIC struct ClipRect *GetClipRect(struct BitMap *BitMap, LONG x1, LONG y1, LONG x2, LONG y2);
STATIC VOID HighlightBackground(struct RastPort *rp, LONG minX, LONG minY, LONG maxX, LONG maxY, struct BackgroundCover *bgc);

#ifndef max
#define max(a,b)	((a)>(b)?(a):(b))
#endif

#ifndef min
#define min(a,b)	((a)<(b)?(a):(b))
#endif

#define CATCOMP_NUMBERS
#define CATCOMP_STRINGS
#include "locale/magicmenu.h"

ULONG __ASM CallOpenWindow (REG(a0, struct NewWindow *NW), REG(a6, struct IntuitionBase *IntuitionBase));
ULONG __ASM CallOpenWindowTagList (REG(a0, struct NewWindow *NW), REG(a1, struct TagItem *TI), REG(a6, struct IntuitionBase *IntuitionBase));
ULONG __ASM CallClearMenuStrip (REG(a0, struct Window *W), REG(a6, struct IntuitionBase *IntuitionBase));
ULONG __ASM CallSetMenuStrip (REG(a0, struct Window *W), REG(a1, struct Menu *MS), REG(a6, struct IntuitionBase *IntuitionBase));
ULONG __ASM CallResetMenuStrip (REG(a0, struct Window *W), REG(a1, struct Menu *MS), REG(a6, struct IntuitionBase *IntuitionBase));
ULONG __ASM CallCloseWindow (REG(a0, struct Window *W), REG(a6, struct IntuitionBase *IntuitionBase));
ULONG __ASM CallActivateWindow (REG(a0, struct Window *W), REG(a6, struct IntuitionBase *IntuitionBase));
ULONG __ASM CallWindowToFront (REG(a0, struct Window *W), REG(a6, struct IntuitionBase *IntuitionBase));
ULONG __ASM CallWindowToBack (REG(a0, struct Window *W), REG(a6, struct IntuitionBase *IntuitionBase));
ULONG __ASM CallModifyIDCMP (REG(a0, struct Window *window), REG(d0, ULONG flags), REG(a6, struct IntuitionBase *IntuitionBase));
ULONG __ASM CallOffMenu (REG(a0, struct Window *window), REG(d0, ULONG number), REG(a6, struct IntuitionBase *IntuitionBase));
ULONG __ASM CallOnMenu (REG(a0, struct Window *window), REG(d0, ULONG number), REG(a6, struct IntuitionBase *IntuitionBase));
LONG __ASM CallLendMenus (REG(a0, struct Window *FromWindow),REG(a1, struct Window *ToWindow), REG(a6, struct IntuitionBase *IntuitionBase));
ULONG __ASM CallRefreshWindowFrame (REG(a0, struct Window *), REG(a6, struct IntuitionBase *));
ULONG __ASM CallSetWindowTitles (REG(a0, struct Window *), REG(a1, STRPTR), REG(a2, STRPTR), REG(a6, struct IntuitionBase *));
struct RastPort *__ASM CallObtainGIRPort (REG(a0, struct GadgetInfo *GInfo), REG(a6, struct IntuitionBase *IntuitionBase));
ULONG __ASM CallOpenScreen (REG(a0, struct NewScreen *NS), REG(a6, struct IntuitionBase *IntuitionBase));
ULONG __ASM CallOpenScreenTagList (REG(a0, struct NewScreen *NS), REG(a1, struct TagItem *TI), REG(a6, struct IntuitionBase *IntuitionBase));
ULONG __ASM CallCloseScreen (REG(a0, struct Screen *S), REG(a6, struct IntuitionBase *IntuitionBase));
ULONG __ASM CallScreenToFront (REG(a0, struct Screen *S), REG(a6, struct IntuitionBase *IntuitionBase));
ULONG __ASM CallScreenToBack (REG(a0, struct Screen *S), REG(a6, struct IntuitionBase *IntuitionBase));
ULONG __ASM CallScreenDepth (REG(a0, struct Screen *S), REG(d0, ULONG flags), REG(a1, APTR reserved), REG(a6, struct IntuitionBase *IntuitionBase));

/* For a call that must not run while the menu is open, except our own. TRUE:
   release MenuActSemaphore after it. input.device, where Intuition itself
   calls ScreenDepth(), never waits: the menu needs its events, and so does a
   program that holds the semaphore inside OpenScreen(). */
STATIC BOOL
WaitForMenu (BOOL Wait)
{
	struct Task *Caller;

	if (!Wait || (Caller = FindTask (NULL)) == ThisTask || Caller == InputTask)
		return (FALSE);

	ObtainSemaphore (MenuActSemaphore);

	return (TRUE);
}

ULONG __ASM SAVEDS
MMOpenWindow (REG(a0, struct NewWindow * NW))
{
	ULONG Win;
	BOOL Locked;

	D(("|%s| in OpenWindow patch",FindTask (NULL)->tc_Node.ln_Name));

	Locked = WaitForMenu (MenScr != NULL);
	Win = CallOpenWindow (NW, IntuitionBase);

	if (Locked)
		ReleaseSemaphore (MenuActSemaphore);

	if (Win)
		RegisterGlyphs ((struct Window *) Win, NW, NULL);

	return (Win);
}

ULONG __ASM SAVEDS
MMOpenWindowTagList (
	REG(a0, struct NewWindow * NW),
	REG(a1, struct TagItem * TI))
{
	ULONG Win;
	BOOL Locked;

	D(("|%s| in OpenWindowTagList patch", FindTask (NULL)->tc_Node.ln_Name));
	Locked = WaitForMenu (MenScr != NULL);
	Win = CallOpenWindowTagList (NW, TI, IntuitionBase);

	if (Locked)
		ReleaseSemaphore (MenuActSemaphore);

	if (Win && (FindTask(NULL) != ThisTask))
		RegisterGlyphs ((struct Window *) Win, NW, TI);

	return (Win);
}

ULONG __ASM SAVEDS
MMClearMenuStrip (REG(a0, struct Window * W))
{
	ULONG Res;
	BOOL Locked;

	D(("|%s| in ClearMenuStrip patch", FindTask (NULL)->tc_Node.ln_Name));
	Locked = WaitForMenu (MenWin == W);
	Res = CallClearMenuStrip (W, IntuitionBase);

	if (Locked)
		ReleaseSemaphore (MenuActSemaphore);

	return (Res);
}

ULONG __ASM SAVEDS
MMSetMenuStrip (
	REG(a0, struct Window * W),
	REG(a1, struct Menu * MI))
{
	ULONG Res;
	BOOL Locked;

	D(("|%s| in SetMenuStrip patch", FindTask (NULL)->tc_Node.ln_Name));
	Locked = WaitForMenu (MenWin == W);

	/* Before the call: a menu opened right after it would use the
	   record freed here. */
	ClearRemember (W);
	Res = CallSetMenuStrip (W, MI, IntuitionBase);

	if (Locked)
		ReleaseSemaphore (MenuActSemaphore);

	return (Res);
}

ULONG __ASM SAVEDS
MMResetMenuStrip (
	REG(a0, struct Window * W),
	REG(a1, struct Menu * MI))
{
	ULONG Res;
	BOOL Locked;

	D(("|%s| in ResetMenuStrip patch", FindTask (NULL)->tc_Node.ln_Name));
	Locked = WaitForMenu (MenWin == W);
	Res = CallResetMenuStrip (W, MI, IntuitionBase);

	if (Locked)
		ReleaseSemaphore (MenuActSemaphore);

	return (Res);
}

ULONG __ASM SAVEDS
MMCloseWindow (REG(a0, struct Window * W))
{
	ULONG Res;
	BOOL Locked;

	D(("%s| in CloseWindow patch", FindTask (NULL)->tc_Node.ln_Name));
	Locked = WaitForMenu (MenScr != NULL);

	/* Before the call: afterwards a new window can have the same
	   address. */
	if (FindTask (NULL) != ThisTask)
	{
		ClearRemember (W);
		DiscardWindowGlyphs (W);
	}

	Res = CallCloseWindow (W, IntuitionBase);

	if (Locked)
		ReleaseSemaphore (MenuActSemaphore);

	return (Res);
}

ULONG __ASM SAVEDS
MMActivateWindow (REG(a0, struct Window * W))
{
	ULONG Result;

	D(("|%s| in ActivateWindow patch", FindTask (NULL)->tc_Node.ln_Name));
	if (AttemptSemaphore (MenuActSemaphore))
	{
		Result = CallActivateWindow (W, IntuitionBase);
		ReleaseSemaphore (MenuActSemaphore);
	}
	else if (AktPrefs.mmp_NonBlocking)
	{
		/* The open menu holds no layer locks. */
		Result = CallActivateWindow (W, IntuitionBase);
	}
	else
	{
		/* A blocking menu holds the screen's layers: Intuition
		   would wait on them and the menu would time out. Dropped. */
		Result = FALSE;
	}

	return (Result);
}

ULONG __ASM SAVEDS
MMWindowToFront (REG(a0, struct Window * W))
{
	ULONG Result;
	BOOL Locked;

	/* Bug-Kompatibilität :( */
	if(!RealWindowLocked(W))
		return(FALSE);

	D(("|%s| in WindowToFront patch", FindTask (NULL)->tc_Node.ln_Name));

	/* A commodity raising a window from inside the input stream would
	   act over the open menu. Dropped. */
	if (MenScr != NULL && FindTask (NULL) == InputTask)
		return (FALSE);

	Locked = WaitForMenu (MenScr == W->WScreen);

	Result = CallWindowToFront (W, IntuitionBase);

	if (Locked)
		ReleaseSemaphore (MenuActSemaphore);

	return (Result);
}

ULONG __ASM SAVEDS
MMWindowToBack (REG(a0, struct Window * W))
{
	ULONG Result;
	BOOL Locked;

	D(("|%s| in WindowToBack patch", FindTask (NULL)->tc_Node.ln_Name));

	/* See MMWindowToFront. */
	if (MenScr != NULL && FindTask (NULL) == InputTask)
		return (FALSE);

	Locked = WaitForMenu (MenScr == W->WScreen);

	Result = CallWindowToBack (W, IntuitionBase);

	if (Locked)
		ReleaseSemaphore (MenuActSemaphore);

	return (Result);
}

ULONG __ASM SAVEDS
MMModifyIDCMP (
	REG(a0, struct Window * window),
	REG(d0, ULONG flags))
{
	ULONG Result;
	BOOL Locked;

	D(("|%s| in ModifyIDCMP patch",FindTask (NULL)->tc_Node.ln_Name));

	Locked = WaitForMenu (MenWin == window);
	Result = CallModifyIDCMP (window, flags, IntuitionBase);

	if (Locked)
		ReleaseSemaphore (MenuActSemaphore);

	return (Result);
}

ULONG __ASM SAVEDS
MMOffMenu (
	REG(a0, struct Window * window),
	REG(d0, ULONG number))
{
	ULONG Result;
	BOOL Locked;

	D(("%s| in OffMenu patch", FindTask (NULL)->tc_Node.ln_Name));

	Locked = WaitForMenu (MenWin == window);
	Result = CallOffMenu (window, number, IntuitionBase);

	if (Locked)
		ReleaseSemaphore (MenuActSemaphore);

	return (Result);
}

ULONG __ASM SAVEDS
MMOnMenu (
	REG(a0, struct Window * window),
	REG(d0, ULONG number))
{
	ULONG Result;
	BOOL Locked;

	D(("|%s| in OnMenu patch", FindTask (NULL)->tc_Node.ln_Name));
	Locked = WaitForMenu (MenWin == window);
	Result = CallOnMenu (window, number, IntuitionBase);

	if (Locked)
		ReleaseSemaphore (MenuActSemaphore);

	return (Result);
}

struct RastPort *__ASM SAVEDS
MMObtainGIRPort (REG(a0, struct GadgetInfo *GInfo))
{
	D(("|%s| in ObtainGIRPort patch", FindTask (NULL)->tc_Node.ln_Name));

	/* A blocking menu holds the layers until it closes: the input.device
	   would wait for ever. Only while it does, and with V47 nobody else:
	   that Intuition itself draws gadgets without a look at the result,
	   and NULL is address 0.
	   GInfo kann tatsächlich (!) NULL sein. */
	if (LayersLocked && GInfo && MenScr == GInfo->gi_Screen &&
	    (IntuitionBase->LibNode.lib_Version < 47 || FindTask (NULL) == InputTask))
		return (NULL);

	return (CallObtainGIRPort (GInfo, IntuitionBase));
}

ULONG __ASM SAVEDS
MMRefreshWindowFrame (REG(a0, struct Window * W))
{
	ULONG Result;
	BOOL Locked;

	/* Bug-Kompatibilität :( */
	if(!RealWindowLocked(W))
		return(FALSE);

	D(("|%s| in RefreshWindowFrame patch", FindTask (NULL)->tc_Node.ln_Name));
	Locked = WaitForMenu (IsBlocking && MenScr == W->WScreen);
	Result = CallRefreshWindowFrame (W, IntuitionBase);

	if (Locked)
		ReleaseSemaphore (MenuActSemaphore);

	return (Result);
}

ULONG __ASM SAVEDS
MMSetWindowTitles (
	REG(a0, struct Window * W),
	REG(a1, STRPTR WindowTitle),
	REG(a2, STRPTR ScreenTitle))
{
	ULONG Result;
	BOOL Locked;

	/* Bug-Kompatibilität :( */
	if(!RealWindowLocked(W))
		return(FALSE);

	D(("|%s| in SetWindowTitles patch", FindTask (NULL)->tc_Node.ln_Name));

	Locked = WaitForMenu (IsBlocking && MenScr == W->WScreen);
	Result = CallSetWindowTitles (W, WindowTitle, ScreenTitle, IntuitionBase);

	if (Locked)
		ReleaseSemaphore (MenuActSemaphore);

	return (Result);
}

ULONG __ASM SAVEDS
MMOpenScreen (REG(a0, struct NewScreen *NS))
{
	ULONG Scr;
	BOOL Locked;

	Locked = WaitForMenu (MenScr != NULL);
	Scr = CallOpenScreen (NS, IntuitionBase);

	if (Locked)
		ReleaseSemaphore (MenuActSemaphore);

	return(Scr);
}

ULONG __ASM SAVEDS
MMOpenScreenTagList (
	REG(a0, struct NewScreen *NS),
	REG(a1, struct TagItem *TI))
{
	ULONG Scr;
	BOOL Locked;

	Locked = WaitForMenu (MenScr != NULL);
	Scr = CallOpenScreenTagList (NS, TI, IntuitionBase);

	if (Locked)
		ReleaseSemaphore (MenuActSemaphore);

	return(Scr);
}

ULONG __ASM SAVEDS
MMCloseScreen (REG(a0, struct Screen *S))
{
	ULONG rc;
	BOOL Locked;

	Locked = WaitForMenu (MenScr != NULL);
	rc = CallCloseScreen(S,IntuitionBase);

	if (Locked)
		ReleaseSemaphore (MenuActSemaphore);

	return(rc);
}

ULONG __ASM SAVEDS
MMScreenToFront (REG(a0, struct Screen *S))
{
	ULONG rc;
	BOOL Locked;

	Locked = WaitForMenu (MenScr != NULL);
	rc = CallScreenToFront(S,IntuitionBase);

	if (Locked)
		ReleaseSemaphore (MenuActSemaphore);

	return(rc);
}

ULONG __ASM SAVEDS
MMScreenToBack (REG(a0, struct Screen *S))
{
	ULONG rc;
	BOOL Locked;

	Locked = WaitForMenu (MenScr != NULL);
	rc = CallScreenToBack(S,IntuitionBase);

	if (Locked)
		ReleaseSemaphore (MenuActSemaphore);

	return(rc);
}

ULONG __ASM SAVEDS
MMScreenDepth (
	REG(a0, struct Screen *S),
	REG(d0, ULONG flags),
	REG(a1, ULONG reserved))
{
	ULONG rc;
	BOOL Locked;

	Locked = WaitForMenu (MenScr != NULL);
	rc = CallScreenDepth(S,flags,(APTR)reserved,IntuitionBase);

	if (Locked)
		ReleaseSemaphore (MenuActSemaphore);

	return(rc);
}

LONG __ASM SAVEDS
MMLendMenus (
	REG(a0, struct Window *FromWindow),
	REG(a1, struct Window *ToWindow))
{
	D(("|%s| in LendMenus patch", FindTask (NULL)->tc_Node.ln_Name));

	RegisterLending(FromWindow,ToWindow);

	return (CallLendMenus (FromWindow, ToWindow, IntuitionBase));
}

struct FatImage {
	struct Image	Image;
	struct Image	Mask;
	UWORD				BytesPerRow;
	UWORD				Rows;
};


VOID
MakeRemappedImage(
	BOOL *			good,
	struct Image **	DestImage,
	struct Image *	SrcImage,
	UWORD			Depth,
	UBYTE *			RemapArray)
{
	if(NOT (*good))
		return;

	if (Depth > 8)
		Depth = 8;

	(*DestImage) = (struct Image *) AllocVecPooled (sizeof (struct FatImage), MEMF_ANY | MEMF_CLEAR);
	if ((*DestImage) != NULL)
	{
		struct Image * image;
		struct Image * mask;

		image	= (*DestImage);
		mask	= image + 1;

		image->LeftEdge = SrcImage->LeftEdge;
		image->TopEdge = SrcImage->TopEdge;
		image->Width = SrcImage->Width;
		image->Height = SrcImage->Height;
		image->Depth = Depth;
		image->NextImage = (struct Image *)IMAGE_MAGIC;

		(*mask) = (*image);
		mask->Depth = 1;
		mask->PlanePick = 1;

		/* An application may hide its glyph with an image of no size:
		   nothing to copy, LocalDrawImage tests the size. */
		if ((SrcImage->PlanePick || SrcImage->Depth == -1) && SrcImage->Width > 0 && SrcImage->Height > 0)
		{
			struct BitMap Dst;

			image->PlanePick = (1L << Depth) - 1;

			memset(&Dst,0,sizeof(Dst));
			InitBitMap (&Dst, Depth, SrcImage->Width, SrcImage->Height);

			/* Stephan: Mittels AllocRaster können wir auch FASTRAM bekommen */
			image->ImageData = (UWORD *) AllocRaster( Dst.BytesPerRow * 8 * Dst.Depth, Dst.Rows );
			mask->ImageData = (UWORD *) AllocRaster( Dst.BytesPerRow * 8, Dst.Rows );

			((struct FatImage *)image)->BytesPerRow = Dst.BytesPerRow;
			((struct FatImage *)image)->Rows = Dst.Rows;

			if (image->ImageData != NULL && mask->ImageData != NULL)
			{
				/* A clear mask draws nothing if RecolourBitMap refuses the source. */
				memset(mask->ImageData, 0, Dst.BytesPerRow * Dst.Rows);

				/* Indexed with the full pixel value.
				   Opaque (1) except pen 8. */
				STATIC UBYTE MaskRemapArray[256] =
				{
					1,1,1,1,1,1,1,1,0,1,1,1,1,1,1,1,
					1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,
					1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,
					1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,
					1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,
					1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,
					1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,
					1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,
					1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,
					1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,
					1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,
					1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,
					1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,
					1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,
					1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,
					1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1
				};

				UBYTE Mask;

				CreateBitMapFromImage (image, &Dst);

				if(SrcImage->Depth == -1)
					Mask = 0xFF;
				else
					Mask = (1L<<SrcImage->Depth)-1;

				if (SrcImage->Depth == -1 || ((SrcImage->PlanePick & Mask) != Mask))
				{
					struct RastPort TempRPort;

					InitRastPort (&TempRPort);

					if (TempRPort.BitMap = allocBitMap (Depth, SrcImage->Width, SrcImage->Height, NULL, TRUE))
					{
						/* A class may draw only a part of its box, the
						   rest is transparent from 16 colours up. */
						SetRast (&TempRPort, 8);

						/* Only this one: DrawImage() would go on to the
						   images behind it, outside the bitmap. */
						if (SrcImage->Depth == -1)
							DoMethod ((Object *) SrcImage, IM_DRAW, &TempRPort,
								((ULONG) -SrcImage->LeftEdge << 16) | (UWORD) -SrcImage->TopEdge, IDS_NORMAL, NULL);
						else
						{
							struct Image Single = *SrcImage;

							Single.NextImage = NULL;
							DrawImage (&TempRPort, &Single, -SrcImage->LeftEdge, -SrcImage->TopEdge);
						}

						RecolourBitMap (TempRPort.BitMap, &Dst, RemapArray, SrcImage->Width);

						CreateBitMapFromImage (mask, &Dst);
						RecolourBitMap (TempRPort.BitMap, &Dst, MaskRemapArray, SrcImage->Width);

						disposeBitMap (TempRPort.BitMap, TRUE);

						return;
					}
				}
				else
				{
					struct BitMap Src;

					CreateBitMapFromImage (SrcImage, &Src);

					RecolourBitMap (&Src, &Dst, RemapArray, SrcImage->Width);

					CreateBitMapFromImage (mask, &Dst);
					RecolourBitMap (&Src, &Dst, MaskRemapArray, SrcImage->Width);

					return;
				}
			}
		}
		else
		{
			/* A plain rectangle, LocalDrawImage fills it. */
			image->NextImage = NULL;
			image->PlaneOnOff = RemapArray[SrcImage->PlaneOnOff];

			return;
		}

		FreeRemappedImage (*DestImage);
		(*DestImage) = NULL;
	}

	(*good) = FALSE;
}

VOID
FreeRemappedImage(struct Image * Image)
{
	if(Image != NULL)
	{
		WaitBlit();

		/* Either plane can be NULL, which FreeRaster is not
		   documented to accept. */
		if( Image[0].ImageData != NULL )
			FreeRaster( Image[0].ImageData, ((struct FatImage *)Image)->BytesPerRow * 8 * Image[0].Depth, ((struct FatImage *)Image)->Rows );
		if( Image[1].ImageData != NULL )
			FreeRaster( Image[1].ImageData, ((struct FatImage *)Image)->BytesPerRow * 8, ((struct FatImage *)Image)->Rows );

		FreeVecPooled(Image);
	}
}

VOID
StartTimeRequest(struct timerequest *TimeRequest,ULONG Seconds,ULONG Micros)
{
	TimeRequest->tr_node.io_Command	= TR_ADDREQUEST;
	TimeRequest->tr_time.tv_secs	= Seconds;
	TimeRequest->tr_time.tv_micro	= Micros;

	SetSignal(0,PORTMASK(TimeRequest->tr_node.io_Message.mn_ReplyPort));
	SendIO(TimeRequest);
}

VOID
StopTimeRequest(struct timerequest *TimeRequest)
{
	if(!CheckIO(TimeRequest))
		AbortIO(TimeRequest);

	WaitIO(TimeRequest);
}

BOOL
CheckEnde (void)
{
	if (IMsgReplyCount > 0)
	{
		ShowRequest (NULL, GetString(MSG_CANNOT_UNINSTALL_TXT));

		return (FALSE);
	}

	return (TRUE);
}

struct FatBitMap
{
	UWORD         Width;
	UWORD         Height;
	struct BitMap BitMap;
};

void
disposeBitMap (struct BitMap *BitMap, BOOL IsChipMem)
{
	WaitBlit ();

	if (V39 && !IsChipMem)
		FreeBitMap (BitMap);
	else
	{
		if(BitMap != NULL)
		{
			struct FatBitMap * fat;
			LONG i;

			fat = (struct FatBitMap *)(((ULONG)BitMap) - offsetof(struct FatBitMap,BitMap));

			for(i = 0 ; i < BitMap->Depth ; i++)
			{
				if(BitMap->Planes[i] != NULL)
					FreeRaster(BitMap->Planes[i], fat->Width, fat->Height);
			}

			FreeVecPooled(fat);
		}
	}
}

struct BitMap *
allocBitMap (LONG Depth, LONG Width, LONG Height, struct BitMap *Friend, BOOL WantChipMem)
{
	struct FatBitMap *fat;
	LONG i;

	if (V39 && !WantChipMem)
		return (AllocBitMap (Width, Height, Depth, BMF_MINPLANES|BMF_DISPLAYABLE, Friend));

	/* struct BitMap has Planes[8]. */
	if (!(fat = AllocVecPooled (sizeof (*fat) + (Depth > 8 ? sizeof (PLANEPTR) * (Depth - 8) : 0), MEMF_ANY|MEMF_CLEAR)))
		return (NULL);

	fat->Width  = Width;
	fat->Height = Height;

	InitBitMap (&fat->BitMap, Depth, Width, Height);

	for (i = 0; i < Depth; i++)
	{
		if (!(fat->BitMap.Planes[i] = (PLANEPTR) AllocRaster (Width, Height)))
		{
			disposeBitMap (&fat->BitMap, TRUE);
			return (NULL);
		}
	}

	return (&fat->BitMap);
}

void
FreeRPort (
	struct BitMap *BitMap,
	struct Layer_Info *LayerInfo,
	struct Layer *Layer,
	struct BackgroundCover ** BackgroundCoverPtr)
{
	if (Layer)
		DeleteLayer (NULL, Layer);

	if (LayerInfo)
		DisposeLayerInfo (LayerInfo);

	disposeBitMap (BitMap, FALSE);

	DeleteBackgroundCover((*BackgroundCoverPtr));
	(*BackgroundCoverPtr) = NULL;
}

STATIC ULONG
Dummy (VOID)
{
	return (0);
}

/* For a layer that is painted over right away. LAYERS_NOBACKFILL works only from
   V39 on. */
struct Hook NoFillHook =
{
	{NULL}, (HOOKFUNC) Dummy
};

BOOL
InstallRPort (
	LONG Left,
	LONG Top,
	LONG Width,
	LONG Height,
	struct RastPort ** RastPortPtr,
	struct BitMap ** BitMapPtr,
	struct Layer_Info ** LayerInfoPtr,
	struct Layer ** LayerPtr,
	struct ClipRect ** ClipRectPtr,
	struct BackgroundCover ** BackgroundCoverPtr,
	LONG Level)
{
	struct BitMap *Friend;
	struct BitMap *BitMap;
	struct Layer_Info *LayerInfo;
	struct Layer *Layer;
	struct ClipRect * ClipRect;
	LONG OriginalWidth = Width,OriginalHeight = Height,ShadowSize;
	BOOL success = FALSE;

	Friend = MenScr->RastPort.BitMap;

	ShadowSize = AddShadowSize(Left,Top,&Width,&Height);

	(*BitMapPtr) = NULL;
	(*RastPortPtr) = NULL;
	(*LayerPtr) = NULL;
	(*LayerInfoPtr) = NULL;
	(*ClipRectPtr) = NULL;
	(*BackgroundCoverPtr) = NULL;

	BitMap = allocBitMap (GetBitMapDepth (Friend), Width, Height, Friend, FALSE);
	if (BitMap != NULL)
	{
		ClipRect = GetClipRect(BitMap,Left,Top,Left + Width - 1,Top + Height - 1);
		if(ClipRect != NULL)
		{
			LayerInfo = NewLayerInfo ();
			if (LayerInfo != NULL)
			{
				Layer = CreateUpfrontHookLayer (LayerInfo, BitMap, 0, 0, Width - 1, Height - 1, LAYERSIMPLE, &NoFillHook, NULL);
				if (Layer != NULL)
				{
					struct BackgroundCover *bgc;

					bgc = CreateBackgroundCover(Friend,Left,Top,OriginalWidth,OriginalHeight,Level==0&&!StripPopUp);

					(*BitMapPtr) = BitMap;
					(*RastPortPtr) = Layer->rp;
					(*LayerPtr) = Layer;
					(*LayerInfoPtr) = LayerInfo;
					(*ClipRectPtr) = ClipRect;
					(*BackgroundCoverPtr) = bgc;

					if(ShadowSize > 0)
						DrawBoxShadow(Friend,Left,Top,Layer->rp,OriginalWidth,OriginalHeight,Width,Height,ShadowSize);

					success = TRUE;
				}
				else
				{
					DisposeLayerInfo (LayerInfo);
				}
			}

			if(NO success)
				FreeVecPooled(ClipRect);	/* pool memory, see GetClipRect */
		}

		if(NO success)
			disposeBitMap (BitMap, FALSE);
	}

	return (success);
}

void
SwapRPortClipRect(struct RastPort *RPort,struct ClipRect *ClipRect)
{
	struct BitMap *Temp;
	LONG Left,Top,Width,Height;

	Left	= ClipRect->bounds.MinX;
	Top	= ClipRect->bounds.MinY;
	Width	= ClipRect->bounds.MaxX - ClipRect->bounds.MinX + 1;
	Height	= ClipRect->bounds.MaxY - ClipRect->bounds.MinY + 1;

	if(Temp = allocBitMap(GetBitMapDepth(RPort->BitMap),Width,Height,RPort->BitMap,FALSE))
	{
		BltBitMap(RPort->BitMap,Left,Top,Temp,0,0,Width,Height,MINTERM_COPY,~0,NULL);
		BltBitMap(ClipRect->BitMap,0,0,RPort->BitMap,Left,Top,Width,Height,MINTERM_COPY,~0,NULL);
		BltBitMap(Temp,0,0,ClipRect->BitMap,0,0,Width,Height,MINTERM_COPY,~0,NULL);

		disposeBitMap(Temp,FALSE);
	}
	else
	{
		BltBitMap(RPort->BitMap,Left,Top,ClipRect->BitMap,0,0,Width,Height,MINTERM_B_XOR_C,~0,NULL);
		BltBitMap(ClipRect->BitMap,0,0,RPort->BitMap,Left,Top,Width,Height,MINTERM_B_XOR_C,~0,NULL);
		BltBitMap(RPort->BitMap,Left,Top,ClipRect->BitMap,0,0,Width,Height,MINTERM_B_XOR_C,~0,NULL);
	}
}

STATIC struct ClipRect *
GetClipRect (
	struct BitMap *BitMap,
	LONG x1,
	LONG y1,
	LONG x2,
	LONG y2)
{
	struct ClipRect *CRect;

	if (CRect = AllocVecPooled (sizeof (struct ClipRect), MEMF_CLEAR))
	{
		CRect->BitMap = BitMap;
		CRect->bounds.MinX = x1;
		CRect->bounds.MinY = y1;
		CRect->bounds.MaxX = x2;
		CRect->bounds.MaxY = y2;
	}
	return (CRect);
}

void
CheckDispClipVisible (WORD MinX, WORD MinY, WORD Width, WORD Height)
{
	WORD MaxX = MinX + Width - 1, MaxY = MinY + Height - 1;
	WORD x1, y1, x2, y2;

	x1 = -MenScr->LeftEdge;
	y1 = -MenScr->TopEdge;

	x2 = MenDispClip.MaxX + x1;
	y2 = MenDispClip.MaxY + y1;

	if (MinX < x1 || MinY < y1 || MaxX > x2 || MaxY > y2)
	{
		x1 = MinX + (MaxX - MinX) / 2 - MenDispClip.MaxX / 2;
		if (x1 < 0)
			x1 = 0;

		y1 = MinY + (MaxY - MinY) / 2 - MenDispClip.MaxY / 2;
		if (y1 < 0)
			y1 = 0;

		MoveScreen (MenScr, -MenScr->LeftEdge - x1, -MenScr->TopEdge - y1);
	}
}

void
Draw3DRect (struct RastPort *rp, LONG x, LONG y, LONG Width, LONG Height,
						BOOL Upward, BOOL DoubleBorder)
{
	BOOL HiRes = ScrHiRes && !Look3D;

	if (Width <= 0 || Height <= 0)
		return;

	if (Upward)
		SetFgPen (rp, MenLightEdge);

	else
		SetFgPen (rp, MenDarkEdge);

	if (HiRes)
	{
		//      2<------1-
		//      |4
		//      ||
		//      ||
		//      |v
		//      v5
		//      3

		DrawLinePairs (rp, 3, x + Width - 2, y,
		                      x, y,
		                      x, y + Height - 1);

		DrawLine (rp, x + 1, y + 1,
		              x + 1, y + Height - 2);
	}
	else
	{
		//      2<----1
		//      |
		//      |
		//      |
		//      |
		//      v
		//      3

		DrawLinePairs (rp, 3, x + Width - 1, y,
		                      x, y,
		                      x, y + Height - 1);

		if (DoubleBorder)
		{
			//      2<----1
			//      |    4
			//      |    |
			//      |    |
			//      |    v
			//      v6<--5
			//      3

			DrawLinePairs (rp, 3, x + Width - 2, y + 1,
			                      x + Width - 2, y + Height - 2,
			                      x + 1, y + Height - 2);
		}
	}

	if (Upward)
		SetFgPen (rp, MenDarkEdge);

	else
		SetFgPen (rp, MenLightEdge);

	if (HiRes)
	{
		//                 3
		//                5^
		//                ^|
		//                ||
		//                ||
		//                4|
		//      -1-------->2

		DrawLinePairs (rp, 3, x + 1, y + Height - 1,
		                      x + Width - 1, y + Height - 1,
		                      x + Width - 1, y);

		DrawLine (rp, x + Width - 2, y + Height - 2,
		              x + Width - 2, y + 1);
	}
	else
	{
		//                 |
		//                 3
		//                 ^
		//                 |
		//                 |
		//                 |
		//      -1-------->2

		DrawLinePairs (rp, 3, x + 1, y + Height - 1,
		                      x + Width - 1, y + Height - 1,
		                      x + Width - 1, y + 1);

		if (DoubleBorder)
		{
			//                 |
			//       5------->63
			//       ^         ^
			//       |         |
			//       |         |
			//       4         |
			//      -1-------->2

			DrawLinePairs (rp, 3, x + 1, y + Height - 2,
			                      x + 1, y + 1,
			                      x + Width - 2, y + 1);
		}
	}

	if (LookMC && !DoubleBorder)
	{
		SetFgPen (rp, MenSectGrey);
		WritePixel (rp, x, y + Height - 1);
		WritePixel (rp, x + Width - 1, y);
	}
}

void
DrawSmooth3DRect (
	struct RastPort *rp,
	LONG x,
	LONG y,
	LONG Width,
	LONG Height)
{
	Draw3DRect (rp,x,y,Width,Height,TRUE,DblBorder);

	if (LookMC && !DblBorder)
	{
		SetFgPen (rp, MenStdGrey0);

		DrawLinePairs(rp, 3,
			x+2,y+Height-2,
			x+Width-2,y+Height-2,
			x+Width-2,y+2);

		SetFgPen (rp, MenStdGrey2);

		DrawLinePairs(rp, 3,
			x+Width-3,y+1,
			x+1,y+1,
			x+1,y+Height-3);
	}
}

void
DrawNormRect (struct RastPort *rp, LONG x, LONG y, LONG Width, LONG Height)
{
	if (Width <= 0 || Height <= 0)
		return;

	SetFgPen (rp, MenBackGround);

	//      1-------->2
	//      ^         |
	//      |         |
	//      |         |
	//      |         v
	//      4<--------3

	DrawLinePairs (rp, 5, x, y,
	                      x + Width - 1, y,
	                      x + Width - 1, y + Height - 1,
	                      x, y + Height - 1,
	                      x, y);
}

void
GhostRect (struct RastPort *rp, LONG x, LONG y, LONG Width, LONG Height)
{
	static UWORD GhostPattern[] = {0x1111, 0x4444};

	if (Width <= 0 || Height <= 0)
		return;

	SetAfPt (rp, Look3D ? Crosshatch : GhostPattern, 1);

	// Hier gibt es ein Konsistenzproblem. Das Ghosting der Menüs,
	// wie es Intuition durchführt, ist an sich schon inkonsistent
	// mit dem von Gadgets. Macht man es wie Intuition, muß man
	// hier den Pen MenBackGround nehmen. Versucht man es konsistent
	// zu halten, sollte man eigentlich MenDarkEdge nehmen.
	//    -olsen

	SetPens(rp, MenBackGround, 0, JAM1);
	RectFill(rp, x, y, x + Width - 1, y + Height - 1);

	SetAfPt (rp, NULL, 0);
	SetFgPen (rp, MenTextCol);
}

void
CompRect (struct RastPort *rp, LONG x, LONG y, LONG Width, LONG Height)
{
	if (Width > 0 && Height > 0)
	{
		SetDrawMask (rp, MenComplMsk);

		SetPens (rp, MenComplMsk, 0, COMPLEMENT);

		RectFill (rp, x, y, x + Width - 1, y + Height - 1);

		SetDrawMask (rp, ~0);

		SetDrMd (rp, JAM1);
	}
}

VOID
HiRect (struct RastPort *rp, LONG x, LONG y, LONG Width, LONG Height, BOOL Highlighted, struct BackgroundCover * bgc)
{
	if (Width > 0 && Height > 0)
	{
		if(Highlighted)
			HighlightBackground (rp, x, y, x + Width - 1, y + Height - 1,bgc);
		else
			FillBackground (rp, x, y, x + Width - 1, y + Height - 1,bgc);
	}
}

/* A copy: the input.device destroys the event it gets. */
VOID
WriteEvent (struct InputEvent *Event)
{
	struct InputEvent Copy = *Event;

	Copy.ie_NextEvent = NULL;

	InputIO->io_Command = IND_WRITEEVENT;
	InputIO->io_Data = (APTR) &Copy;
	InputIO->io_Length = sizeof (struct InputEvent);
	DoIO ((struct IORequest *) InputIO);
}

/* Event, if any, is sent again after the move. */
VOID
MoveMouse (LONG NewX, LONG NewY, struct InputEvent *Event, struct Screen *Scr)
{
	struct InputEvent Move;
	struct IEPointerPixel Pixel;

	Pixel.iepp_Screen = Scr;
	Pixel.iepp_Position.X = max(0,NewX);
	Pixel.iepp_Position.Y = max(0,NewY);

	memset (&Move, 0, sizeof (Move));
	Move.ie_Class = IECLASS_NEWPOINTERPOS;
	Move.ie_SubClass = IESUBCLASS_PIXEL;
	Move.ie_Code = IECODE_NOBUTTON;
	Move.ie_EventAddress = (APTR) &Pixel;
	WriteEvent (&Move);

	if (Event != NULL)
		WriteEvent (Event);
}

VOID
SetPens (struct RastPort * RPort, ULONG FgPen, ULONG BgPen, ULONG DrawMode)
{
	if (V39)
		SetABPenDrMd (RPort, FgPen, BgPen, DrawMode);
	else
	{
		if (FgPen != RPort->FgPen)
			SetAPen (RPort, FgPen);

		if (BgPen != RPort->BgPen)
			SetBPen (RPort, BgPen);

		if (DrawMode != RPort->DrawMode)
			SetDrMd (RPort, DrawMode);
	}
}

LONG
GetDrawMode(struct RastPort *rp)
{
	LONG old;

	if (V39)
		old = GetDrMd (rp);
	else
		old = rp->DrawMode;

	return(old);
}

LONG
GetFgPen(struct RastPort * rp)
{
	LONG old;

	if (V39)
		old = GetAPen (rp);
	else
		old = rp->FgPen;

	return(old);
}

VOID
SetFgPen (struct RastPort *rp, LONG pen)
{
	if (GetFgPen (rp) != pen)
		SetAPen (rp, pen);
}

VOID
SetDrawMode (struct RastPort *rp, LONG mode)
{
	if (GetDrawMode (rp) != mode)
		SetDrMd (rp, mode);
}

VOID
SetDrawMask (struct RastPort *rp, LONG mask)
{
	if (V39)
		SetWriteMask (rp, mask);
	else
		rp->Mask = mask;
}

ULONG
GetBitMapDepth (struct BitMap *bm)
{
	if (V39)
	{
		UWORD	d;

		d = GetBitMapAttr( bm, BMA_DEPTH );

		if( CyberGfxBase )
		{
			if( GetCyberMapAttr( bm, CYBRMATTR_ISCYBERGFX ) )
			{
				UWORD t;

				t = GetCyberMapAttr( bm, CYBRMATTR_DEPTH );
				/*
				**	Need this when SAVEMEM is activated
				*/
				if( t > 8 ) d = t;
			}
		}

		return d;
	}

	return (bm->Depth);
}

VOID
SafeObtainSemaphoreShared (struct SignalSemaphore * Semaphore)
{
	if (SysBase->lib_Version >= 39)
		ObtainSemaphoreShared (Semaphore);
	else
	{
		if (!AttemptSemaphoreShared (Semaphore))
		{
			if (!AttemptSemaphore (Semaphore))
				ObtainSemaphoreShared (Semaphore);
		}
	}
}

VOID
DrawLine (struct RastPort *rp, LONG x0, LONG y0, LONG x1, LONG y1)
{
	if (x0 == x1 || y0 == y1)
	{
		if (x0 > x1)
			x0 ^= x1, x1 ^= x0, x0 ^= x1;

		if (y0 > y1)
			y0 ^= y1, y1 ^= y0, y0 ^= y1;

		RectFill (rp, x0, y0, x1, y1);
	}
	else
	{
		Move (rp, x0, y0);
		Draw (rp, x1, y1);
	}
}

VOID
DrawLinePairs (struct RastPort *rp, LONG totalPairs, LONG left, LONG top,...)
{
	LONG x0, y0, x1, y1;
	LONG *pairs;
	va_list args;

	x0 = left;
	y0 = top;

	va_start (args, top);

	pairs = (LONG *) args;

	while (--totalPairs > 0)
	{
		x1 = *pairs++;
		y1 = *pairs++;

		DrawLine (rp, x0, y0, x1, y1);

		x0 = x1;
		y0 = y1;
	}

	va_end (args);
}

VOID
PlaceText (struct RastPort *RPort, LONG Left, LONG Top, STRPTR String)
{
	LONG Len = strlen (String);

	/* Below V39 the blocking mode draws on the screen without a layer:
	   nothing clips a title that crosses the right edge. */
	if (RPort->Layer == NULL && Left + TextLength (RPort, String, Len) > MenScr->Width)
	{
		struct TextExtent Extent;

		Len = (Left < MenScr->Width) ? TextFit (RPort, String, Len, &Extent, NULL, 1, MenScr->Width - Left, 0x7FFF) : 0;
	}

	if (Len > 0)
	{
		Move (RPort, Left, Top);
		Text (RPort, String, Len);
	}
}

LONG
AllocateColour(struct ColorMap *ColorMap,ULONG Red,ULONG Green,ULONG Blue)
{
	LONG colour;

	/* The setting is for palettes only: a truecolour screen shows every
	   colour as it is. */
	colour = ObtainBestPen(ColorMap, Red, Green, Blue,
		OBP_FailIfBad,	TRUE,
		OBP_Precision,	StripDepth < 15 ? AktPrefs.mmp_Precision : PRECISION_EXACT,
	TAG_DONE);

	return(colour);
}

STATIC APTR ShadowBuffer = NULL;
STATIC LONG ShadowBufferSize = 0;

STATIC BOOL
AllocateShadowBuffer(LONG width,LONG height)
{
	LONG bytesNeeded = 3 * width * height;
	BOOL success;

	if(ShadowBuffer == NULL || ShadowBufferSize < bytesNeeded)
	{
		FreeVecPooled(ShadowBuffer);
		ShadowBuffer = AllocVecPooled(bytesNeeded,MEMF_ANY);
		if(ShadowBuffer != NULL)
			ShadowBufferSize = bytesNeeded;
	}

	success = (BOOL)(ShadowBuffer != NULL);

	return(success);
}

VOID
FreeShadowBuffer(VOID)
{
	FreeVecPooled(ShadowBuffer);
	ShadowBuffer = NULL;
}

VOID
FillBackground(struct RastPort * rp,LONG minX,LONG minY,LONG maxX,LONG maxY,struct BackgroundCover * bgc)
{
	SetPens (rp, MenBackGround, 0, JAM1);

	SHOWVALUE(minX);
	SHOWVALUE(minY);

	if(bgc != NULL)
	{
		SHOWVALUE(bgc->bgc_Left);
		SHOWVALUE(bgc->bgc_Top);

		BltBitMapRastPort(bgc->bgc_BitMap,minX - bgc->bgc_Left,minY - bgc->bgc_Top,rp,minX,minY,maxX-minX+1,maxY-minY+1,MINTERM_COPY);
	}
	else
	{
		RectFill (rp, minX, minY, maxX, maxY);
	}
}

VOID
DeleteBackgroundCover(struct BackgroundCover * bgc)
{
	if(bgc != NULL)
	{
		disposeBitMap(bgc->bgc_BitMap, FALSE);
		FreeVecPooled(bgc);
	}
}

/* Every pixel becomes the average of the 3x3 around it, the ones above and
   left of it already averaged. The sums of the columns move along. Not
   inlined: there the loop would not fit into the registers. */
STATIC VOID __attribute__((noinline))
BlurPixelBuffer(UBYTE * pix,LONG width,LONG height,LONG mod)
{
	LONG x,y,c;

	for(y = 1 ; y < height-1 ; y++)
	{
		for(c = 0 ; c < 3 ; c++)
		{
			UBYTE *p = pix + y*mod + c;
			UWORD left = p[0], here = p[3], right;
			/* above + below, in three columns */
			UWORD ends0 = p[-mod] + p[mod], ends1 = p[3-mod] + p[3+mod], ends2;

			for(x = 2 ; x < width ; x++)
			{
				p += 3;
				right = p[3];
				ends2 = p[3-mod] + p[3+mod];

				/* n/9 as a reciprocal multiply, exact for
				   every n = sum+8 <= 9*255+8. */
				left = ((ULONG)(UWORD)(ends0 + ends1 + ends2 + left + here + right + 8) * 7282) >> 16;
				*p = left;

				ends0 = ends1;
				ends1 = ends2;
				here = right;
			}
		}
	}
}

/* Every byte grows by 63, but not past 255, four at a time. The top bits stay
   out of the sum: a byte that has one and gets another is full. */
STATIC VOID
BrightenLongs(ULONG * pix,LONG count)
{
	while(count-- > 0)
	{
		ULONG top = *pix & 0x80808080, sum = (*pix ^ top) + 0x3F3F3F3F, full = sum & top;

		*pix++ = sum | top | (full - (full >> 7));
	}
}

/* Every byte becomes the mean of itself and the one in the tile, rounded up,
   four at a time: (a + b + 1) / 2 is (a | b) - (a ^ b) / 2. The tile repeats
   after period longwords. */
STATIC VOID
TintLongs(ULONG * pix,LONG count,ULONG * tile,LONG period)
{
	ULONG *t = tile, *end = tile + period;

	while(count-- > 0)
	{
		ULONG a = *pix, b = *t++;

		*pix++ = (a | b) - (((a ^ b) >> 1) & 0x7F7F7F7F);

		if(t == end)
			t = tile;
	}
}

/* width must be a multiple of 4, as in TintPixelBuffer2. */
STATIC VOID
TintPixelBuffer(UBYTE * pix,LONG width,LONG height,ULONG r,ULONG g,ULONG b)
{
	ULONG tile[3];	/* four pixels */

	tile[0] = (r << 24) | (g << 16) | (b << 8) | r;
	tile[1] = (g << 24) | (b << 16) | (r << 8) | g;
	tile[2] = (b << 24) | (r << 16) | (g << 8) | b;

	TintLongs((ULONG *)pix, width*height*3/4, tile, 3);
}

STATIC VOID
TintPixelBuffer2(UBYTE * pix,LONG width,LONG height,struct BitMap *bm, LONG bwidth, LONG bheight)
{
	struct RastPort	rp;
	LONG	cols = min(width,bwidth);	/* the only part of the tile the box reaches */
	LONG	rows = min(height,bheight);
	LONG	period = cols, tilemod, x, y;
	UBYTE	*tile;
	BOOL	All;

	/* So many tiles side by side that they repeat in whole longwords. */
	while(period < width && (period & 3))
		period += cols;

	tilemod = (period*3 + 3) & ~3;

	InitRastPort( &rp );
	rp.BitMap = bm;

	/* The whole tile is read once; without the memory for it a line at
	   a time. */
	tile = AllocVecPooled( tilemod*rows, MEMF_PUBLIC );
	All = (BOOL)(tile != NULL);

	if(All)
		ReadPixelArray( tile, 0,0, tilemod, &rp, 0, 0, cols, rows, RECTFMT_RGB );
	else
		tile = AllocVecPooled( tilemod, MEMF_PUBLIC );

	if(tile != NULL)
	{
		for(y = 0 ; y < height ; y++, pix += width*3)
		{
			UBYTE *line = tile;

			if(All)
				line += (y % bheight) * tilemod;
			else
				ReadPixelArray( line, 0,0, tilemod, &rp, 0, y % bheight, cols, 1, RECTFMT_RGB );

			if(y < rows || !All)
			{
				for(x = cols*3 ; x < period*3 ; x++)
					line[x] = line[x - cols*3];
			}

			TintLongs((ULONG *)pix, width*3/4, (ULONG *)line, tilemod/4);
		}

		FreeVecPooled( tile );
	}
}

/* Fills Dst with copies of the tile, from the top left corner on. */
STATIC VOID
CopyTiledBitMap(struct BitMap *Src, LONG TileWidth, LONG TileHeight, struct BitMap *Dst, LONG Width, LONG Height)
{
	LONG Pos, Size;

	TileWidth = min(TileWidth, Width);
	TileHeight = min(TileHeight, Height);

	BltBitMap(Src, 0, 0, Dst, 0, 0, TileWidth, TileHeight, MINTERM_COPY, ~0, NULL);

	/* Each pass doubles what is there, first the row, then downwards. */
	for(Pos = TileWidth ; Pos < Width ; Pos += Size)
	{
		Size = min(Pos, Width - Pos);
		BltBitMap(Dst, 0, 0, Dst, Pos, 0, Size, TileHeight, MINTERM_COPY, ~0, NULL);
	}

	for(Pos = TileHeight ; Pos < Height ; Pos += Size)
	{
		Size = min(Pos, Height - Pos);
		BltBitMap(Dst, 0, 0, Dst, 0, Pos, Width, Size, MINTERM_COPY, ~0, NULL);
	}
}

struct BackgroundCover *
CreateBackgroundCover(
	struct BitMap *	friend,
	LONG left,
	LONG top,
	LONG width,
	LONG height,
	BOOL strip)
{
	struct BackgroundCover * bgc = NULL;
	LONG cols = (width + 3) & ~3;	/* in the pixel buffer, for the tint */

	UBYTE mode = BackgroundMode(&AktPrefs, StripPopUp, BackFillBM != NULL);

	/* A picture that did not load must not leave the menu transparent. */
	if(BackFillBM == NULL)
	{
		if(mode == MMP_BG_IMAGE)
			mode = MMP_BG_COLOUR;
		else if(mode == MMP_BG_SEEIMAGE)
			mode = MMP_BG_SEE;
	}

	/* MMP_BG_COLOUR wants no cover; the rest needs a truecolour
	   screen, cybergraphics and the multicolour look. */
	if(mode != MMP_BG_COLOUR && LookMC && CyberGfxBase != NULL && (GetBitMapDepth(friend) >= 15))
	{
		bgc = AllocVecPooled(sizeof(*bgc),MEMF_ANY|MEMF_CLEAR);
		if(bgc != NULL)
		{
			bgc->bgc_BitMap = allocBitMap(GetBitMapDepth(friend), width, height, friend, FALSE);
			if(bgc->bgc_BitMap != NULL)
			{
				struct RastPort	rp;

				InitRastPort(&rp);
				rp.BitMap = bgc->bgc_BitMap;

				if(mode == MMP_BG_IMAGE)
				{
					/* The test above guarantees BackFillBM here. */
					CopyTiledBitMap( BackFillBM, BFWidth,BFHeight, bgc->bgc_BitMap, width,height );
					return bgc;
				}
				/* Fülle den Hintergrund mit BARBLOCKPEN, wenn wir den
				 * MenuStrip eines PullDownMenüs haben. Dies sieht (wohl?)
				 * besser aus, da der Titeltext nicht mehr durchscheint.
				 */
				if(strip && mode != MMP_BG_SEEIMAGE)
				{
					ULONG	tab[3], r, g, b;

					GetRGB32( MenScr->ViewPort.ColorMap, MenMenuBackCol, 1, tab );
					r = ( ( tab[0] >> 24 ) + ( AktPrefs.mmp_Background.R >> 24 ) + 1 ) / 2;
					g = ( ( tab[1] >> 24 ) + ( AktPrefs.mmp_Background.G >> 24 ) + 1 ) / 2;
					b = ( ( tab[2] >> 24 ) + ( AktPrefs.mmp_Background.B >> 24 ) + 1 ) / 2;
					FillPixelArray(&rp,0,0,width,height,r<<16|g<<8|b);

					return bgc;
				}

				if( ! AllocateShadowBuffer(cols,height) )
				{
					DeleteBackgroundCover(bgc);
					return NULL;
				}

				rp.BitMap = friend;
				ReadPixelArray(ShadowBuffer,0,0,cols*3,&rp,left,top,width,height,RECTFMT_RGB);

				BlurPixelBuffer(ShadowBuffer,width,height,cols*3);
				if( mode == MMP_BG_SEEIMAGE ) TintPixelBuffer2(ShadowBuffer,cols,height,BackFillBM,BFWidth,BFHeight);
				else TintPixelBuffer(ShadowBuffer,cols,height,AktPrefs.mmp_Background.R >> 24,AktPrefs.mmp_Background.G >> 24,AktPrefs.mmp_Background.B >> 24);

				rp.BitMap = bgc->bgc_BitMap;
				WritePixelArray(ShadowBuffer,0,0,cols*3,&rp,0,0,width,height,RECTFMT_RGB);
			}
			else
			{
				FreeVecPooled(bgc);
				bgc = NULL;
			}
		}
	}

	return(bgc);
}

STATIC VOID
DarkenPixelBufferRect(UBYTE * pix,LONG left,LONG top,LONG width,LONG height,LONG mod,LONG delta)
{
	UBYTE * p;
	LONG x,y;

	pix += 3*left + mod*top;

	for(y = 0 ; y < height ; y++)
	{
		p = pix;

		for(x = 0 ; x < width ; x++)
		{
			(*p) = max(0,((WORD)(*p)) - delta); p++;
			(*p) = max(0,((WORD)(*p)) - delta); p++;
			(*p) = max(0,((WORD)(*p)) - delta); p++;
		}

		pix += mod;
	}
}

/* Whether the entry under the pointer is tinted with the Selected
   background colour instead of brightened. Only with a cover. */
STATIC BOOL
SelectionColourOn(BOOL PopUp)
{
	return(SplitBool(PopUp ? AktPrefs.mmp_PUSelColour : AktPrefs.mmp_PDSelColour,
		AktPrefs.mmp_TransHighlight));
}

/* Pen of the drop shadow on a palette screen: the Shadow pen, else XEN
   black or Dark edges; 0 = none. On a truecolour screen DrawShadow darkens
   the real pixels. */
STATIC LONG
ShadowPen(VOID)
{
	LONG Black;

	if(MenShadowCol)
		Black = MenShadowCol;
	else if(V39 && MenXENBlack)
		Black = MenXENBlack;
	else
	{
		Black = MenDarkEdge;

		if(Black == MenLightEdge)
			Black = 0;
	}

	return(Black);
}

/* Milliseconds between two CurrentTime() stamps: zero when the second is
   not newer, capped, or the multiply would overflow. */
ULONG
ElapsedMillis(ULONG FromSecs,ULONG FromMicros,ULONG ToSecs,ULONG ToMicros)
{
	ULONG secs;

	if(ToMicros < FromMicros)
	{
		if(ToSecs == 0)
			return(0);

		ToMicros += MILLION;
		ToSecs--;
	}

	if(ToSecs < FromSecs)
		return(0);

	secs = ToSecs - FromSecs;

	if(secs > 60)
		return(60000);

	return(secs * 1000 + (ToMicros - FromMicros) / 1000);
}

BOOL
CenterOn(BOOL PopUp)
{
	/* Pull-down has no legacy switch: off. */
	if(PopUp)
		return(SplitBool(AktPrefs.mmp_PUCenterBox, AktPrefs.mmp_PUCenter));

	return(SplitBool(AktPrefs.mmp_PDCenterBox, FALSE));
}

BOOL
SeparatorGap(BOOL PopUp)
{
	return(SplitBool(PopUp ? AktPrefs.mmp_PUSeparatorStyle : AktPrefs.mmp_PDSeparatorStyle,
		AktPrefs.mmp_SeparatorBarStyle != 0));
}

BOOL
MarkSubOn(BOOL PopUp)
{
	return(SplitBool(PopUp ? AktPrefs.mmp_PUMarkSub : AktPrefs.mmp_PDMarkSub,
		AktPrefs.mmp_MarkSub));
}

BOOL
DblBorderOn(BOOL PopUp)
{
	return(SplitBool(PopUp ? AktPrefs.mmp_PUDblBorder : AktPrefs.mmp_PDDblBorder,
		AktPrefs.mmp_DblBorder));
}

BOOL
DrawFramesOn(BOOL PopUp)
{
	return(SplitBool(PopUp ? AktPrefs.mmp_PUDrawFrames : AktPrefs.mmp_PDDrawFrames,
		AktPrefs.mmp_DrawFrames));
}

STATIC BOOL
CastShadowsOn(BOOL PopUp)
{
	return(SplitBool(PopUp ? AktPrefs.mmp_PUCastShadows : AktPrefs.mmp_PDCastShadows,
		AktPrefs.mmp_CastShadows));
}

STATIC VOID
DrawShadow(struct RastPort * rp,LONG minX,LONG minY,LONG maxX,LONG maxY,LONG part)
{
	BOOL done = FALSE;

	if(maxX < minX || maxY < minY)	/* box not taller or wider than the shadow offset */
		return;

	if(CyberGfxBase != NULL)
	{
		LONG width,height;

		width	= (maxX - minX) + 1;
		height	= (maxY - minY) + 1;

		if(GetBitMapDepth(rp->BitMap) >= 15 && AllocateShadowBuffer(width,height))
		{
			const int shadowLevel = (256 * ShadowIntensity(&AktPrefs, StripPopUp)) / 100;

			ReadPixelArray(ShadowBuffer,0,0,width*3,rp,minX,minY,width,height,RECTFMT_RGB);

			if(width < 2 || height < 2)
			{
				/* The taper needs a pixel to spare in both
				   directions, or the shadow would be half
				   as dark. */
				DarkenPixelBufferRect(ShadowBuffer,0,0,width,height,width*3,shadowLevel-1);
			}
			else if(part == RIGHT_PART)
			{
				DarkenPixelBufferRect(ShadowBuffer,0,1,width-1,height-1,width*3,shadowLevel-1);
				DarkenPixelBufferRect(ShadowBuffer,0,0,width-1,1,width*3,(shadowLevel/2)-1);
				DarkenPixelBufferRect(ShadowBuffer,width-1,1,1,height-1,width*3,(shadowLevel/2)-1);
			}
			else
			{
				DarkenPixelBufferRect(ShadowBuffer,1,0,width-2,height-1,width*3,shadowLevel-1);
				DarkenPixelBufferRect(ShadowBuffer,0,0,1,height-1,width*3,(shadowLevel/2)-1);
				DarkenPixelBufferRect(ShadowBuffer,width-1,0,1,height-1,width*3,(shadowLevel/2)-1);
				DarkenPixelBufferRect(ShadowBuffer,1,height-1,width-2,1,width*3,(shadowLevel/2)-1);
			}

			WritePixelArray(ShadowBuffer,0,0,width*3,rp,minX,minY,width,height,RECTFMT_RGB);
			done = TRUE;
		}
	}

	if(NOT done)
		RectFill(rp,minX,minY,maxX,maxY);
}

/* Enlarges a box by its drop shadow, as far as the screen goes. Returns
   the shadow distance for DrawBoxShadow, 0 for none. */
LONG
AddShadowSize(LONG Left,LONG Top,LONG *Width,LONG *Height)
{
	LONG ShadowSize;

	if(!Look3D || !CastShadowsOn(StripPopUp) || ShadowPen() == 0)
		return(0);

	ShadowSize = ShadowDistance(&AktPrefs, StripPopUp);

	(*Width) = min((*Width) + ShadowSize, MenScr->Width - Left);
	(*Height) = min((*Height) + ShadowSize, MenScr->Height - Top);

	return(ShadowSize);
}

/* Width and Height are what AddShadowSize made of the size of the box. Under has
   what the shadow falls on, from Left and Top on. */
VOID
DrawBoxShadow(struct BitMap *Under,LONG Left,LONG Top,struct RastPort *RPort,LONG BoxWidth,LONG BoxHeight,LONG Width,LONG Height,LONG ShadowSize)
{
	if(BoxWidth < Width)
		BltBitMapRastPort(Under,Left + BoxWidth,Top,RPort,BoxWidth,0,Width - BoxWidth,Height,MINTERM_COPY);

	if(BoxHeight < Height)
		BltBitMapRastPort(Under,Left,Top + BoxHeight,RPort,0,BoxHeight,Width,Height - BoxHeight,MINTERM_COPY);

	SetPens(RPort, ShadowPen(), 0, JAM1);
	SetAfPt(RPort, Crosshatch, 1);

	DrawShadow(RPort, BoxWidth, ShadowSize, Width - 1, BoxHeight - 1, RIGHT_PART);
	DrawShadow(RPort, ShadowSize, BoxHeight, Width - 1, Height - 1, BOTTOM_PART);

	SetAfPt(RPort, NULL, 0);
}

STATIC VOID
HighlightBackground(struct RastPort * rp,LONG minX,LONG minY,LONG maxX,LONG maxY,struct BackgroundCover * bgc)
{
	BOOL done = FALSE;

	if(bgc != NULL)
	{
		LONG width,height,cols;

		width = maxX-minX+1;
		height = maxY-minY+1;
		cols = (width + 3) & ~3;	/* whole longwords */

		if(AllocateShadowBuffer(cols,height))
		{
			struct RastPort cover;

			/* Not from rp: the entry is drawn there already and
			   would show through the highlighted one. */
			InitRastPort(&cover);
			cover.BitMap = bgc->bgc_BitMap;

			ReadPixelArray(ShadowBuffer,0,0,cols*3,&cover,minX - bgc->bgc_Left,minY - bgc->bgc_Top,width,height,RECTFMT_RGB);

			if( ! SelectionColourOn(StripPopUp) )
				BrightenLongs((ULONG *)ShadowBuffer,cols*height*3/4);
			else
				TintPixelBuffer(ShadowBuffer,cols,height, AktPrefs.mmp_FillCol.R >> 24, AktPrefs.mmp_FillCol.G >> 24, AktPrefs.mmp_FillCol.B >> 24);

			WritePixelArray(ShadowBuffer,0,0,cols*3,rp,minX,minY,width,height,RECTFMT_RGB);

			done = TRUE;
		}
	}

	if(NOT done)
	{
		SetPens (rp, MenFillCol, 0, JAM1);
		RectFill (rp, minX, minY, maxX, maxY);
	}
}
