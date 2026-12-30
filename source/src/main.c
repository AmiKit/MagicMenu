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

STATIC VOID Complain(char *ErrTxt);
STATIC VOID ResetBrokerSetup(VOID);
STATIC VOID StopPrefs(VOID);

STRPTR VersTag = "\0$VER: " VERS " (" DATE ") Generic 68k version\r\n";

long __stack = 8192;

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

#define CATCOMP_NUMBERS
#define CATCOMP_STRINGS
#include "locale/magicmenu.h"

void LoadBackFill( STRPTR backfill )
{
	if (BackFillBM != NULL)
	{
		WaitBlit();
		FreeBitMap(BackFillBM);
		BackFillBM = NULL;
	}

	if (DataTypesBase != NULL && backfill[0] != '\0' && CyberGfxBase != NULL)
	{
		Object	*BackFillObj;

		if (BackFillObj = NewDTObject(backfill,
			DTA_SourceType, DTST_FILE,
			DTA_GroupID, GID_PICTURE,
			PDTA_Remap, FALSE,
			PDTA_DestMode, PMODE_V43,
			TAG_DONE))
		{
			struct BitMap			*bm = NULL;
			struct BitMapHeader	*bmh = NULL;
			ULONG						 mode;

			GetDTAttrs (BackFillObj,
				PDTA_BitMap, (ULONG) &bm,
				PDTA_BitMapHeader, (ULONG) &bmh,
				TAG_DONE);

			/* A picture.datatype before V43 knows neither
			   PDTA_DestMode nor PDTM_READPIXELARRAY below, and an
			   ILBM has its bitmap only after the layout. */
			if (bm == NULL && !GetAttr (PDTA_DestMode, BackFillObj, &mode))
			{
				DoMethod (BackFillObj, DTM_PROCLAYOUT, NULL, 1L);
				GetAttr (PDTA_BitMap, BackFillObj, (ULONG *) &bm);

				if (bm == NULL)
				{
					bmh = NULL;
					Complain( GetString( MSG_CANNOT_LOAD_BACKFILL ) );
				}
			}

			if( bmh != NULL )
			if( BackFillBM = AllocBitMap( bmh->bmh_Width, bmh->bmh_Height, 24L, SHIFT_PIXFMT(PIXFMT_RGB24)|BMF_MINPLANES|BMF_SPECIALFMT, NULL ) )
			{
				BFWidth = bmh->bmh_Width;
				BFHeight = bmh->bmh_Height;

				if(bm != NULL)
				{
					LONG	depth;

					if( ( depth = GetBitMapAttr(bm, BMA_DEPTH) ) > 8L )
					{
						BltBitMap( bm, 0,0, BackFillBM, 0,0, bmh->bmh_Width, bmh->bmh_Height, 0xc0, 0xff, NULL );
					}
					/* Wandle Daten nach 24bit, normalerweise macht das eigentlich der pictdt
					 * auch für uns. Nur leider nicht die cgx version :(
					 */
					else
					{
						UBYTE	*chunky, *cmap;

						GetAttr( PDTA_ColorRegisters, BackFillObj, (ULONG *) &cmap );

						if( chunky = AllocVecPooled( bmh->bmh_Width*4 + 16, MEMF_ANY ) )	/* ReadPixelLine8 writes whole 16-pixel groups */
						{
							struct BitMap	*tbm;

							if( tbm = AllocBitMap( bmh->bmh_Width, 1L, depth, BMF_CLEAR, bm ) )
							{
								struct RastPort	 trp, rp;
								UBYTE					*rgb = &chunky[bmh->bmh_Width];
								UWORD					 x, y;

								InitRastPort( &trp );
								trp.BitMap = tbm;
								rp = trp;

								for( y = 0; y < bmh->bmh_Height; y++ )
								{
									UBYTE	*p = rgb;

									rp.BitMap = bm;
									ReadPixelLine8( &rp, 0,y, bmh->bmh_Width, chunky, &trp );

									for( x = 0; x < bmh->bmh_Width; x++ )
									{
										UWORD	num = chunky[ x ] * 3;

										*p++ = cmap[ num ];
										*p++ = cmap[ num + 1 ];
										*p++ = cmap[ num + 2 ];
									}

									rp.BitMap = BackFillBM;
									WritePixelArray( rgb, 0,0,0, &rp, 0,y, bmh->bmh_Width, 1L, RECTFMT_RGB );
								}

								WaitBlit();
								FreeBitMap( tbm );
							}

							FreeVecPooled( chunky );
						}
					}
				}
				else
				{
					UBYTE	*rgb;
					/* Hiermit ersparen wir uns ein Layout, wenn _nicht_ der
					 * cgx pictdt installiert ist (dieser liefert sofort
					 * eine 24bit BitMap bei hi-/truecolor Daten).
					 */
					if( rgb = AllocVecPooled( bmh->bmh_Width * 3, MEMF_ANY ) )
					{
						struct RastPort	rp;
						UWORD					y;

						InitRastPort( &rp );
						rp.BitMap = BackFillBM;

						for( y = 0; y < bmh->bmh_Height; y++ )
						{
							DoMethod( BackFillObj, PDTM_READPIXELARRAY,
								(ULONG) rgb, PBPAFMT_RGB, 0, 0,y, bmh->bmh_Width, 1L );

							WritePixelArray( rgb, 0,0,0, &rp, 0,y, bmh->bmh_Width, 1L, RECTFMT_RGB );
						}

						FreeVecPooled( rgb );
					}
				}
			}

			DisposeDTObject( BackFillObj );
		}
		else Complain( GetString( MSG_CANNOT_LOAD_BACKFILL ) );
	}
}

/* "Verify patches" has switched MagicMenu off, the user does not know yet. */
STATIC BOOL SwitchedOff;

/* Intuition has the left button down, or its substitute on the keyboard: left
   Alt with either Amiga key, held until left Alt comes up. Written on the
   input.device task. */
STATIC volatile BOOL LeftDown, KeysDown;

STATIC VOID
Activate (VOID)
{
	if (!CxChanged)
	{
		MagicActive = (NOT AktPrefs.mmp_VerifyPatches || AllPatchesOnTop());
		SwitchedOff = NOT MagicActive;
		ActivateCxObj (Broker, MagicActive);
	}
}

STATIC VOID
Deactivate (VOID)
{
	if (!CxChanged)
	{
		ActivateCxObj (Broker, FALSE);
		MagicActive = FALSE;
	}
}

STATIC VOID
FreeMenuRemember (struct MenuRemember *Remember)
{
	struct MenuRmb *MenRmb, *NextMenu;
	struct ItemRmb *ItemRmb, *NextItem;

	ENTER();

	MenRmb = Remember->FirstMenu;

	while (MenRmb)
	{
		ItemRmb = MenRmb->FirstItem;

		while (ItemRmb)
		{
			NextItem = ItemRmb->NextItem;
			FreeVecPooled (ItemRmb);
			ItemRmb = NextItem;
		}

		NextMenu = MenRmb->NextMenu;
		FreeVecPooled (MenRmb);
		MenRmb = NextMenu;
	}

	LEAVE();

	FreeVecPooled (Remember);
}

/* Enlarges NW and NH to the right and lower edge of what an item draws. */
STATIC VOID
MeasureFill (APTR Fill, struct MenuItem *Item, LONG *NW, LONG *NH)
{
	struct IntuiText *IntTxt;
	struct Image *IntImg;
	LONG N1, N2;

	if (Item->Flags & ITEMTEXT)
	{
		for (IntTxt = (struct IntuiText *) Fill; IntTxt; IntTxt = IntTxt->NextText)
		{
			if (IntTxt->ITextFont == NULL)
			{
				IntTxt->ITextFont = &MenTextAttr;
				N1 = IntTxt->LeftEdge + IntuiTextLength (IntTxt) + Item->LeftEdge;
				N2 = IntTxt->TopEdge + IntTxt->ITextFont->ta_YSize + Item->TopEdge;
				IntTxt->ITextFont = NULL;
			}
			else
			{
				N1 = IntTxt->LeftEdge + IntuiTextLength (IntTxt) + Item->LeftEdge;
				N2 = IntTxt->TopEdge + IntTxt->ITextFont->ta_YSize + Item->TopEdge;
				CommandText.ITextFont = IntTxt->ITextFont;
			}

			if (N1 > *NW)
				*NW = N1;

			if (N2 > *NH)
				*NH = N2;
		}
	}
	else
	{
		for (IntImg = (struct Image *) Fill; IntImg; IntImg = IntImg->NextImage)
		{
			N1 = IntImg->LeftEdge + IntImg->Width + Item->LeftEdge;
			if (N1 > *NW)
				*NW = N1;

			N2 = IntImg->TopEdge + IntImg->Height + Item->TopEdge;
			if (N2 > *NH)
				*NH = N2;
		}
	}
}

/* The box around a list of items or sub-items, measured when it opens for the
   first time: all of them at once would hold up the menu bar. Box arrives
   zeroed. What does not fit on the screen is cut off, but not before V39: there
   nothing keeps the blocking mode from drawing past the screen, and such a box
   does not open. */
VOID
MeasureBox (struct BoxSize *Box, struct MenuItem *Item)
{
	LONG NW, NH, Length;

	if (Box->TopBorder || !Item)
		return;

	Box->TopBorder = 3;
	Box->ZwTop = 0x7fff;
	Box->ZwLeft = 0x7fff;

	for ( ; Item; Item = Item->NextItem)
	{
		NW = Item->LeftEdge + Item->Width;
		NH = Item->TopEdge + Item->Height;

		/* Drawn while the entry is highlighted. Intuition makes room
		   for it as well. */
		if ((Item->Flags & HIGHFLAGS) == HIGHIMAGE)
			MeasureFill (Item->SelectFill, Item, &NW, &NH);

		CommandText.ITextFont = &MenTextAttr;
		MeasureFill (Item->ItemFill, Item, &NW, &NH);

		if (NW > Box->Width)
			Box->Width = NW;
		if (NH > Box->Height)
			Box->Height = NH;

		if (Item->LeftEdge < Box->ZwLeft)
			Box->ZwLeft = Item->LeftEdge;
		if (Item->TopEdge < Box->ZwTop)
			Box->ZwTop = Item->TopEdge;

		if (Item->Flags & COMMSEQ)
		{
			CommText[0] = Item->Command;
			CommText[1] = 0;

			Length = IntuiTextLength (&CommandText);
			if (Length > Box->CmdOffs)
				Box->CmdOffs = Length;
		}
	}

	Box->Height -= Box->ZwTop;
	Box->Width -= Box->ZwLeft;

	if (Box->Height != 0 && Box->Width != 0)
	{
		Box->LeftBorder = (MenScr->Flags & SCREENHIRES) ? 5 : 3;

		Box->Width += 2 * Box->LeftBorder;
		Box->Height += 2 * Box->TopBorder;

		if (V39)
		{
			if (Box->Width > MenScr->Width)
				Box->Width = MenScr->Width;
			if (Box->Height > MenScr->Height)
				Box->Height = MenScr->Height - MenScr->BarHeight - 1;
		}

		Box->TopOffs = Box->TopBorder - Box->ZwTop;
		Box->LeftOffs = Box->LeftBorder - Box->ZwLeft;
	}
}

STATIC struct MenuRemember *
MakeMenuRemember (struct Window *Win)
{
	struct MenuRemember *NewRemember;
	struct MenuRmb *NewMenRmb;
	struct ItemRmb *NewItemRmb;
	struct Menu *LookMenu;
	struct MenuItem *LookItem;

	if (Win->MenuStrip == NULL)
		return (NULL);

	if (!(NewRemember = AllocVecPooled (sizeof (struct MenuRemember), MEMF_CLEAR)))
		return (NULL);

	NewRemember->MenWindow = Win;
	NewRemember->MenuStrip = Win->MenuStrip;
	NewRemember->AktMenuNum = MENUNULL;

	for (LookMenu = Win->MenuStrip; LookMenu; LookMenu = LookMenu->NextMenu)
	{
		if (!(NewMenRmb = AllocVecPooled (sizeof (struct MenuRmb), MEMF_CLEAR)))
		{
			FreeMenuRemember (NewRemember);
			return (NULL);
		}

		NewMenRmb->Menu = LookMenu;

		NewMenRmb->NextMenu = NewRemember->FirstMenu;
		NewRemember->FirstMenu = NewMenRmb;

		for (LookItem = LookMenu->FirstItem; LookItem; LookItem = LookItem->NextItem)
		{
			if (!LookItem->SubItem)
				continue;

			if (!(NewItemRmb = AllocVecPooled (sizeof (struct ItemRmb), MEMF_CLEAR)))
			{
				FreeMenuRemember (NewRemember);
				return (NULL);
			}

			NewItemRmb->Item = LookItem;

			NewItemRmb->NextItem = NewMenRmb->FirstItem;
			NewMenRmb->FirstItem = NewItemRmb;
		}
	}

	return (NewRemember);
}

VOID
ClearRemember (struct Window * Win)
{
	struct MenuRemember *LookRemember;
	struct MenuRemember *LastRemember;
	struct MenuRemember *NextRemember;

	ENTER();

	ObtainSemaphore (RememberSemaphore);

	LookRemember = GlobalRemember;
	LastRemember = NULL;
	while (LookRemember)
	{
		NextRemember = LookRemember->NextRemember;
		if (LookRemember->MenWindow == Win)
		{
			if (LastRemember)
				LastRemember->NextRemember = LookRemember->NextRemember;
			else
				GlobalRemember = LookRemember->NextRemember;

			FreeMenuRemember (LookRemember);
		}
		else
			LastRemember = LookRemember;

		LookRemember = NextRemember;
	}

	ReleaseSemaphore (RememberSemaphore);

	LEAVE();
}

BOOL
UpdateRemember (struct Window *Window)
{
	struct MenuRemember *NewRemember;
	struct MenuRmb *LookMenRmb;
	struct ItemRmb *LookItemRmb;

	ENTER();

	ObtainSemaphore (RememberSemaphore);

	/* The old one goes last: without the memory for a new one, the open
	   menu still needs it. */
	if (!(NewRemember = MakeMenuRemember (Window)))
	{
		ReleaseSemaphore (RememberSemaphore);
		LEAVE();
		return (FALSE);
	}

	ClearRemember (Window);

	NewRemember->NextRemember = GlobalRemember;
	GlobalRemember = NewRemember;

	AktMenuRemember = NewRemember;

	if (AktMenu)
	{
		LookMenRmb = NewRemember->FirstMenu;
		AktMenRmb = NULL;
		while (LookMenRmb && (AktMenRmb == NULL))
		{
			if (LookMenRmb->Menu == AktMenu)
				AktMenRmb = LookMenRmb;
			LookMenRmb = LookMenRmb->NextMenu;
		}
		if (!AktMenRmb)
		{
			ReleaseSemaphore (RememberSemaphore);
			LEAVE();
			return (FALSE);
		}

		if (AktItem)
		{
			LookItemRmb = AktMenRmb->FirstItem;
			AktItemRmb = NULL;
			while (LookItemRmb && (AktItemRmb == NULL))
			{
				if (LookItemRmb->Item == AktItem)
					AktItemRmb = LookItemRmb;
				LookItemRmb = LookItemRmb->NextItem;
			}
		}
	}
	ReleaseSemaphore (RememberSemaphore);
	LEAVE();
	return (TRUE);
}

VOID
ResetMenu (struct Menu *Menu, BOOL MenNull)
{
	struct Menu *ZwMenu;
	struct MenuItem *ZwItem, *ZwSubItem;

	ENTER();

	ZwMenu = Menu;
	while (ZwMenu)
	{
		ZwItem = ZwMenu->FirstItem;
		while (ZwItem)
		{
			ZwSubItem = ZwItem->SubItem;
			while (ZwSubItem)
			{
				ZwSubItem->Flags &= ~(ISDRAWN | HIGHITEM | MENUTOGGLED);
				if (MenNull)
					ZwSubItem->NextSelect = MENUNULL;
				ZwSubItem = ZwSubItem->NextItem;
			}

			ZwItem->Flags &= ~(ISDRAWN | HIGHITEM | MENUTOGGLED);
			if (MenNull)
				ZwItem->NextSelect = MENUNULL;
			ZwItem = ZwItem->NextItem;
		}

		ZwMenu->Flags &= ~MIDRAWN;
		ZwMenu = ZwMenu->NextMenu;
	}

	LEAVE();
}

VOID
CleanUpMenu (VOID)
{
	ENTER();

	CleanUpMenuSubBox ();
	CleanUpMenuBox ();
	CleanUpMenuStrip ();

	if (LayersLocked)
	{
		/* First, see MMObtainGIRPort: who comes in now can draw. */
		LayersLocked = FALSE;
		UnlockLayers (&MenScr->LayerInfo);
		UnlockLayerInfo (&MenScr->LayerInfo);
	}

	MenWin->Flags &= ~WFLG_MENUSTATE;

	ResetBrokerSetup ();

	LEAVE();
}

STATIC BOOL
MenuSelected (BOOL LastSelect)
{
	struct MenuItem *SelItem, *ZwItem;
	BOOL SubItem;
	ULONG MExcl;

	ENTER();

	SelItem = NULL;

	if (AktSubItem)
	{
		SelItem = AktSubItem;
		SubItem = TRUE;
	}
	else if (AktItem && (!AktItem->SubItem))
	{
		SelItem = AktItem;
		SubItem = FALSE;
	}
	else
	{
		SubItem = FALSE;
	}

	if (!SelItem)
		return (FALSE);

	if (!(SelItem->Flags & ITEMENABLED))
		return (FALSE);

	if (SubItem && SubBoxGhosted)
		return (FALSE);

	if (BoxGhosted)
		return (FALSE);

	if (SelItem->Flags & CHECKIT)
	{
		if (LastSelect && (SelItem->Flags & MENUTOGGLED))
			return (TRUE);

		/* Only a MENUTOGGLE item can be unchecked. */
		if (!(SelItem->Flags & CHECKED) || (SelItem->Flags & MENUTOGGLE))
		{
			SelItem->Flags ^= CHECKED;

			DrawNormItem (SelItem, SubItem);
			DrawHiItem (SelItem, SubItem);
		}
	}

	/* Any item can exclude others, also one that is checked already or has no
	   check mark at all: Intuition does the same. */
	MExcl = SelItem->MutualExclude;

	for (ZwItem = SubItem ? SubBoxItems : BoxItems; ZwItem && MExcl; ZwItem = ZwItem->NextItem)
	{
		if (ZwItem != SelItem && (MExcl & 0x1) && (ZwItem->Flags & CHECKIT) && (ZwItem->Flags & CHECKED))
		{
			ZwItem->Flags &= ~CHECKED;
			RedrawItem (ZwItem, SubItem);
		}

		MExcl = MExcl >> 1;
	}

	if (SelItem->Flags & MENUTOGGLED)
		return (TRUE);

	SelItem->Flags |= MENUTOGGLED;

	SelItem->NextSelect = MENUNULL;

	if (!FirstSelectedMenu)
	{
		FirstSelectedMenu = SelItem;
		FirstMenuNum = FULLMENUNUM (MenuNum, ItemNum, SubItemNum);
	}

	if (LastSelectedMenu)
		LastSelectedMenu->NextSelect = FULLMENUNUM (MenuNum, ItemNum, SubItemNum);

	LastSelectedMenu = SelItem;

	LEAVE();

	return (TRUE);
}

/* The cursor keys: to the neighbour and over the end of the row, with Shift to
   the last one in that direction. */
STATIC VOID
StepMenu (BOOL Right, BOOL Shift)
{
	UWORD Old = MenuNum;

	if (Shift)
	{
		if (Right)
			SelectPrevMenu (0x7f);
		else
			SelectNextMenu (-1);
	}
	else if (Right)
	{
		if (SelectNextMenu (Old) == Old)
			SelectNextMenu (-1);
	}
	else if (SelectPrevMenu (Old) == Old)
		SelectPrevMenu (0x7f);
}

STATIC VOID
StepItem (BOOL Down, BOOL Shift, BOOL Sub)
{
	UWORD Old = Sub ? SubItemNum : ItemNum;

	if (Shift)
	{
		if (Down)
			SelectPrevItem (0x7f, Sub);
		else
			SelectNextItem (-1, Sub);
	}
	else if (Down)
	{
		if (SelectNextItem (Old, Sub) == Old)
			SelectNextItem (-1, Sub);
	}
	else if (SelectPrevItem (Old, Sub) == Old)
		SelectPrevItem (0x7f, Sub);
}

STATIC BOOL
CheckCxMsgAct (CxMsg * Msg, BOOL * Cancel)
{
	ULONG MsgID, MsgType;
	APTR MsgData;
	struct InputEvent Event;
	BOOL Shift, Ende, IsSingle, OutOfBounds, Box, Sub;
	char CharBuf[12];
	struct MenuItem *SavItem, *SavSubItem;
	struct Menu *SavMenu;
	UWORD SavMenuNum, SavItemNum, SavSubItemNum;
	ULONG CurrSecs, CurrMics;

	ENTER();

	*Cancel = FALSE;
	Ende = FALSE;

	MsgID = CxMsgID (Msg);
	MsgType = CxMsgType (Msg);
	MsgData = CxMsgData (Msg);
	/* CXM_COMMAND arrives here too: CxMsgData() is undefined for it. */
	if (MsgType == CXM_IEVENT)
	{
		Event = *((struct InputEvent *) MsgData);
	}
	ReplyMsg ((struct Message *) Msg);

	if (MsgType == CXM_IEVENT)
	{
		switch (MsgID)
		{
		case EVT_KEYBOARD:
			Shift = (NULL != (Event.ie_Qualifier & (IEQUALIFIER_RSHIFT | IEQUALIFIER_LSHIFT)));
			if (Event.ie_Code == HELP && (MenWin->IDCMPFlags & IDCMP_MENUHELP) != NULL)
			{
				Ende = HelpPressed = TRUE;
				FirstMenuNum = FULLMENUNUM (MenuNum, ItemNum, SubItemNum);
				break;
			}

			Box = MenuBoxSwapped;
			Sub = MenuSubBoxSwapped;

			if (Event.ie_Code == CTRL && ((StripPopUp && AktPrefs.mmp_PULook != LOOK_2D) || (!StripPopUp && AktPrefs.mmp_PDLook != LOOK_2D)))
			{
				SavSubItem = AktSubItem;
				SavSubItemNum = SubItemNum;
				SavItem = AktItem;
				SavItemNum = ItemNum;
				SavMenu = AktMenu;
				SavMenuNum = MenuNum;

				CleanUpMenuSubBox ();
				CleanUpMenuBox ();
				CleanUpMenuStrip ();
				Ende = !DrawMenuStrip (StripPopUp, (Look3D == LOOK_3D) ? LOOK_2D :
				 (StripPopUp) ? AktPrefs.mmp_PULook : AktPrefs.mmp_PDLook, FALSE);
				if (!Ende && SavMenu)
				{
					DrawHiMenu (AktMenu = SavMenu);
					MenuNum = SavMenuNum;

					/* With the mouse it may be about to open,
					   and the new strip has forgotten that. */
					if (Box || MenuMode != MODE_KEYBOARD)
						DrawMenuBox (AktMenu, FALSE);

					if (MenuBoxSwapped && SavItem)
					{
						DrawHiItem (AktItem = SavItem, FALSE);
						ItemNum = SavItemNum;
						SavItem->Flags |= HIGHITEM;
						if (Sub || MenuMode != MODE_KEYBOARD)
							DrawMenuSubBox (SavItem, FALSE);

						if (MenuSubBoxSwapped && SavSubItem)
						{
							DrawHiItem (AktSubItem = SavSubItem, TRUE);
							AktSubItem->Flags |= HIGHITEM;
							SubItemNum = SavSubItemNum;
						}
					}
				}
			}

			if ((!StripPopUp) && (MenuMode == MODE_KEYBOARD))
			{
				switch (Event.ie_Code)
				{
				case KEYCODE_RETURN:
				case KEYCODE_ENTER:
					if (!Box)
						DrawMenuBox (AktMenu, TRUE);
					else if (!Sub && AktItem && AktItem->SubItem)	/* no item when all are HIGHNONE */
						DrawMenuSubBox (AktItem, TRUE);
					else
						Ende = (MenuSelected (!Shift) && (!Shift));
					break;

				case ESC:
					if (Sub && !Shift)
						CleanUpMenuSubBox ();
					else if (Box && !Sub)
						CleanUpMenuBox ();
					else
						*Cancel = Ende = TRUE;
					break;

				case CRSLEFT:
				case CRSRIGHT:
					CleanUpMenuSubBox ();
					CleanUpMenuBox ();
					StepMenu (Event.ie_Code == CRSRIGHT, Shift);
					if (Box)
						DrawMenuBox (AktMenu, TRUE);
					break;

				case CRSUP:
				case CRSDOWN:
					if (Box)
						StepItem (Event.ie_Code == CRSDOWN, Shift, Sub);
					else if (Event.ie_Code == CRSDOWN)
						DrawMenuBox (AktMenu, TRUE);
					break;

				default:
					if (MapRawKey (&Event, CharBuf, 10, NULL) != 1)
						break;

					if (!Box)
					{
						if (FindMenuChar (CharBuf[0], &IsSingle) && IsSingle)
							DrawMenuBox (AktMenu, TRUE);
					}
					else if (FindItemChar (CharBuf[0], &IsSingle, Sub) && IsSingle)
					{
						if (!Sub && AktItem && AktItem->SubItem)
							DrawMenuSubBox (AktItem, TRUE);
						else
							Ende = (MenuSelected (!Shift) && (!Shift));
					}
					break;
				}
			}
			else if (Event.ie_Code == ESC)
				Ende = *Cancel = TRUE;
			break;

		case EVT_MOUSEMENU:
			if ((Event.ie_Code == IECODE_RBUTTON) && (MenWin->DMRequest != NULL))
			{
				CurrentTime (&CurrSecs, &CurrMics);
				if (DoubleClick (DMROldSecs, DMROldMics, CurrSecs, CurrMics))
				{
					GlobalDMRequest = TRUE;
					Ende = TRUE;
					*Cancel = TRUE;
					break;
				}
			}
			Shift = (NULL != (Event.ie_Qualifier & (IEQUALIFIER_RSHIFT | IEQUALIFIER_LSHIFT)));
			if (SelectSpecial)
			{
				OutOfBounds = LookMouse (FALSE);
				if (Event.ie_Code == (IECODE_RBUTTON | IECODE_UP_PREFIX))
				{
					SelectSpecial = FALSE;
					Ende = (OutOfBounds || MenuSelected (TRUE));
					*Cancel = OutOfBounds;
				}
				else
				{
					if (Event.ie_Code == IECODE_LBUTTON)
						MenuSelected (FALSE);
				}
			}
			else if (MenuMode == MODE_STD)
			{
				Ende = (Event.ie_Code == (IECODE_RBUTTON | IECODE_UP_PREFIX));

				LookMouse (TRUE);
				if (Event.ie_Code == IECODE_LBUTTON)
					MenuSelected (FALSE);

				if (Ende)
					MenuSelected (TRUE);
			}
			else if (MenuMode == MODE_STICKY)
			{
				Ende = (Event.ie_Code == IECODE_RBUTTON);

				OutOfBounds = LookMouse (TRUE);
				if (Event.ie_Code == IECODE_LBUTTON)
					Ende = OutOfBounds || (MenuSelected (!Shift) && (!Shift));
				else if (Ende)
					MenuSelected (TRUE);
			}
			else if (MenuMode == MODE_SELECT || MenuMode == MODE_KEYBOARD)
			{
				Ende = *Cancel = (Event.ie_Code == IECODE_RBUTTON);

				if ((Event.ie_Code & ~IECODE_UP_PREFIX) == IECODE_LBUTTON)
				{
					MenuMode = MODE_SELECT;
					if (Event.ie_Code == IECODE_LBUTTON)
						Ende = LookMouse (TRUE);
					else
						Ende = (MenuSelected (!Shift) && (!Shift));
				}
			}
			break;

		case EVT_MOUSEMOVE:

			Shift = (NULL != (Event.ie_Qualifier & (IEQUALIFIER_RSHIFT | IEQUALIFIER_LSHIFT)));

			if ((MenuMode != MODE_SELECT || SelectSpecial) && MenuMode != MODE_KEYBOARD)
				LookMouse (TRUE);

			if (MenuMode == MODE_STD)
			{
				Ende = (!(Event.ie_Qualifier & IEQUALIFIER_RBUTTON));

				if (Ende || (Event.ie_Qualifier & IEQUALIFIER_LEFTBUTTON) != NULL)
					MenuSelected (TRUE);
			}

			if (MenuMode == MODE_STICKY)
			{
				if (!Shift && (Event.ie_Qualifier & IEQUALIFIER_LEFTBUTTON))
					Ende = MenuSelected (TRUE);
				else if (Shift && (Event.ie_Qualifier & IEQUALIFIER_LEFTBUTTON))
					MenuSelected (TRUE);
			}

			if (MenuMode == MODE_SELECT && (Event.ie_Qualifier & IEQUALIFIER_LEFTBUTTON))
				LookMouse (FALSE);

			break;

		case EVT_KBDMENU:
			Ende = TRUE;
			*Cancel = TRUE;
			break;
		default:
			break;
		}
	}

	LEAVE();

	return (Ende);
}

/* Settling state of the opening delay; RestartSettling() restarts it for
   every deferred box. */
STATIC BOOL SettlingActive;
STATIC ULONG SettleFromSecs, SettleFromMicros;

VOID
RestartSettling (VOID)
{
	SettlingActive = FALSE;
}

VOID
ProcessIntuiMenu (VOID)
{
	ULONG SigMask, Signals;
	BOOL Ende;
	BOOL Cancel;
	ULONG TickCounter;
	ULONG TimeMask;
	BOOL Poll, Ticking;
	LONG LastX,LastY,NewX,NewY,DeltaX,DeltaY;
	ULONG PrevSecs,PrevMicros,WaitMs;

	ENTER();

	Ende = FALSE;
	Cancel = FALSE;
	Ticking = TRUE;

	TimeMask = PORTMASK (TimerPort);
	SigMask = CxSignalMask | TickSigMask | TimeMask;

	TickCounter = 0;

	/* With 0,0 the first tick would see a false movement or a false
	   quiet. */
	LastX = MenScr->MouseX;
	LastY = MenScr->MouseY;

	RestartSettling ();
	CurrentTime (&PrevSecs, &PrevMicros);

	StartTimeRequest (TimerIO, 0, MILLION / 4);

	/* The button can be up again before the menu is open. Its message is
	   in the port then, the signal may be spent already. */
	Poll = TRUE;

	while (!Ende)
	{
		if (Poll)
			Signals = SetSignal (0, SigMask) & SigMask;
		else
			Signals = Wait (SigMask);

		if (Signals & TimeMask)
		{
			WaitIO (TimerIO);

			if (TickCounter++ > 2)
			{
				Cancel = TRUE;

				Ticking = FALSE;

				break;
			}
			else
			{
				StartTimeRequest (TimerIO, 0, MILLION / 4);
			}
		}

		if (Signals & TickSigMask)
		{
			TickCounter = 0;

			if((WaitMs = OpenDelay(&AktPrefs, StripPopUp) * MMP_DELAY_UNIT_MS) > 0)
			{
				ULONG NowSecs,NowMicros;
				BOOL Quiet;

				NewX = MenScr->MouseX;
				NewY = MenScr->MouseY;

				DeltaX = abs(LastX - NewX);
				DeltaY = abs(LastY - NewY);

				LastX = NewX;
				LastY = NewY;

				/* A pop-up strip is a vertical list: only
				   vertical travel counts. */
				if(StripPopUp)
					Quiet = (DeltaY < 3);
				else
					Quiet = (DeltaX < 3 && DeltaY < 3);

				CurrentTime (&NowSecs, &NowMicros);

				if(Quiet)
				{
					/* Still since the previous sample: the
					   delay counts from that stamp, by the
					   clock, because the timer events come
					   irregularly. */
					if(!SettlingActive)
					{
						SettlingActive = TRUE;
						SettleFromSecs = PrevSecs;
						SettleFromMicros = PrevMicros;
					}

					if(ElapsedMillis(SettleFromSecs,SettleFromMicros,NowSecs,NowMicros) >= WaitMs)
						Shoot();
				}
				else
					RestartSettling ();

				PrevSecs = NowSecs;
				PrevMicros = NowMicros;
			}
		}

		if ((Signals & CxSignalMask) || Poll)
		{
			struct Message *Msg;

			if (Msg = GetMsg (CxMsgPort))
			{
				TickCounter = 0;

				Ende = CheckCxMsgAct ((CxMsg *) Msg, &Cancel);
				Poll = TRUE;
			}
			else
				Poll = FALSE;
		}
	}

	if (Ticking)
		StopTimeRequest (TimerIO);

	if (Cancel)
	{
		FirstSelectedMenu = NULL;
		LastSelectedMenu = NULL;
		FirstMenuNum = MENUNULL;
	}

	LEAVE();
}

VOID
EndIntuiMenu (BOOL ReleaseMenuAct)
{
	ENTER();

	MenScr = NULL;
	MenWin = NULL;
	MenStrip = NULL;

	if (ReleaseMenuAct)
		ReleaseSemaphore (MenuActSemaphore);

	LEAVE();
}

STATIC BOOL
RealScreen (struct Screen *ThisScreen)
{
	struct Screen *Screen;
	ULONG IntuiLock;

	IntuiLock = LockIBase (NULL);

	for (Screen = IntuitionBase->FirstScreen; Screen && Screen != ThisScreen; Screen = Screen->NextScreen);

	UnlockIBase (IntuiLock);

	return ((BOOL) (Screen != NULL));
}

/* After the menu session: the menu item may already have closed the
   screen. */
STATIC VOID
MoveScreenBack (struct Screen *Screen, WORD LeftEdge, WORD TopEdge)
{
	if (RealScreen (Screen))
		MoveScreen (Screen, LeftEdge - Screen->LeftEdge, TopEdge - Screen->TopEdge);
}

/* Has the user let the button go? The message about it is still in the port. */
STATIC BOOL
ButtonIsUp (VOID)
{
	struct Node *Node;
	BOOL Up = FALSE;

	Forbid ();

	for (Node = CxMsgPort->mp_MsgList.lh_Head; Node->ln_Succ; Node = Node->ln_Succ)
	{
		CxMsg *Msg = (CxMsg *) Node;
		struct InputEvent *Event = CxMsgData (Msg);

		if (CxMsgType (Msg) == CXM_IEVENT && CxMsgID (Msg) == EVT_MOUSEMENU &&
		    (Event->ie_Code & IECODE_UP_PREFIX))
			Up = TRUE;
	}

	Permit ();

	return (Up);
}

STATIC BOOL
CheckCxMsg (CxMsg * Msg)
{
	BOOL Ende;
	ULONG MsgID, MsgType;
	APTR MsgData;
	ULONG MyLock;
	BOOL Ok = FALSE;

	ULONG CurrSecs, CurrMics;

	static WORD MenSaveMouseX = -1;
	static WORD MenSaveMouseY = -1;

	struct ViewPortExtra *VPExtra;
	struct ColorMap *cm;
	struct Screen *Scr;

	static struct InputEvent Event;
	static BOOL IgnoreMouse = FALSE;
	static BOOL DoWait = FALSE;
	static struct Screen *OldMenScr = NULL;

	static WORD OrigLeftEdge = 0;
	static WORD OrigTopEdge = 0;

	static struct TagItem ti[] =
	{VTAG_VIEWPORTEXTRA_GET, NULL,
	 VTAG_END_CM, NULL};

	ENTER();

	Ende = FALSE;

	MsgID = CxMsgID (Msg);
	MsgType = CxMsgType (Msg);
	MsgData = CxMsgData (Msg);
	if (MsgType == CXM_IEVENT)
	{
		Event = *((struct InputEvent *) MsgData);
	}

	ReplyMsg ((struct Message *) Msg);

	MyLock = LockIBase (0);
	if (IntuitionBase->ActiveWindow)
		Scr = IntuitionBase->ActiveWindow->WScreen;
	else
		Scr = NULL;

	UnlockIBase (MyLock);

	if (OldMenScr != Scr)
	{
		IgnoreMouse = DoWait = FALSE;
	}

	GlobalDMRequest = FALSE;

	/* The menu button before the menu key has come round again with the
	   pointer in the bar: the menu of the key. */
	if (IgnoreMouse && MsgType == CXM_IEVENT && MsgID == EVT_MOUSEMENU && !(Event.ie_Code & IECODE_UP_PREFIX))
		MsgID = EVT_KBDMENU;

	switch (MsgType)
	{
	case CXM_IEVENT:
		switch (MsgID)
		{
		case EVT_KBDMENU:
			if (Scr != NULL)
			{
				if (!IgnoreMouse)
				{
					OrigTopEdge = Scr->TopEdge;
					OrigLeftEdge = Scr->LeftEdge;
				}
				cm = Scr->ViewPort.ColorMap;
				ti[0].ti_Tag = VTAG_VIEWPORTEXTRA_GET;
				ti[0].ti_Data = NULL;
				ti[1].ti_Tag = VTAG_END_CM;
				if (VideoControl (cm, ti) == NULL)
				{
					VPExtra = (struct ViewPortExtra *) ti[0].ti_Data;
					MenDispClip = VPExtra->DisplayClip;
					if (!IgnoreMouse)
						MoveScreen (Scr, (OrigLeftEdge < 0) ? (-OrigLeftEdge) : 0,
										(OrigTopEdge < 0) ? (-OrigTopEdge) : 0);
				}
				else
				{
					MenDispClip.MinX = 0;
					MenDispClip.MinY = 0;
					MenDispClip.MaxX = Scr->Width - 1;
					MenDispClip.MaxY = Scr->Height - 1;
				}

				if (AktPrefs.mmp_KCGoTop && Scr->MouseY > Scr->BarHeight)
				{
					MenSaveMouseX = Scr->MouseX;
					MenSaveMouseY = Scr->MouseY;
					MoveMouse (MenDispClip.MaxX - 16 - Scr->LeftEdge, Scr->BarHeight - 1, &Event, Scr);
					DoWait = TRUE;
					IgnoreMouse = TRUE;
					OldMenScr = Scr;

				}
				else
				{
					if (DoWait)
						Delay (1);
					DoWait = FALSE;
					OldMenScr = Scr;
					DoIntuiMenu (MODE_KEYBOARD, FALSE);
					IgnoreMouse = FALSE;

					if (MenSaveMouseX != -1)
					{
						if (RealScreen (OldMenScr))
							MoveMouse (MenSaveMouseX, MenSaveMouseY, NULL, OldMenScr);
						MenSaveMouseX = -1;
					}

					MoveScreenBack (OldMenScr, OrigLeftEdge, OrigTopEdge);
				}
			}
			break;

		case EVT_MOUSEMENU:

			/* Only an open menu and ButtonIsUp() want the release. */
			if (Event.ie_Code & IECODE_UP_PREFIX)
				break;

			if (Scr != NULL)
			{
				CurrentTime (&CurrSecs, &CurrMics);

				if (GlobalLastWinDMREnable && DoubleClick (DMROldSecs, DMROldMics, CurrSecs, CurrMics))
				{
					GlobalDMRequest = TRUE;
				}
				else
				{
					DMROldSecs = CurrSecs;
					DMROldMics = CurrMics;

					if ((AktPrefs.mmp_MenuType == MT_AUTO && Scr->MouseY <= Scr->BarHeight) || AktPrefs.mmp_MenuType == MT_PULLDOWN)
						Ok = DoIntuiMenu (AktPrefs.mmp_PDMode, FALSE);
					else
						Ok = DoIntuiMenu (AktPrefs.mmp_PUMode, TRUE);
				}

				/* The press, or the double click for the requester, is
				   for Intuition, marked for our own filters. Without a
				   release behind it Intuition lets no window open. */
				if (GlobalDMRequest || !Ok)
				{
					struct InputEvent Release = Event;

					Release.ie_Code |= IECODE_UP_PREFIX;
					Release.ie_Qualifier = PeekQualifier () | IEQUALIFIER_INTERRUPT;
					Event.ie_Qualifier |= IEQUALIFIER_INTERRUPT;

					if (GlobalDMRequest)
					{
						WriteEvent (&Event);
						WriteEvent (&Release);
					}
					WriteEvent (&Event);

					if (GlobalDMRequest || ButtonIsUp ())
						WriteEvent (&Release);
				}
			}
			break;
		case EVT_POPPREFS:
			StartProgram ("MagicMenuPrefs", WBMsg, TRUE);
			break;
		default:
			break;
		}
		break;
	case CXM_COMMAND:
		switch (MsgID)
		{
		case CXCMD_DISABLE:
			Deactivate ();
			break;
		case CXCMD_ENABLE:
			Activate ();
			break;
		case CXCMD_KILL:
			Ende = CheckEnde ();
			break;
		case CXCMD_UNIQUE:
		case CXCMD_APPEAR:
			StartProgram ("MagicMenuPrefs", WBMsg, TRUE);
			break;
		case CXCMD_DISAPPEAR:
			StopPrefs ();
			break;
		default:
			break;
		}
		break;
	}

	LEAVE();

	return (Ende);
}

STATIC BOOL
CheckMMMsgPort (struct MMMessage * MMMsg)
{
	BOOL Ende;

	ENTER();

	Ende = FALSE;

	switch (MMMsg->Class)
	{
	case MMC_REMOVE:
		ReplyMsg (MMMsg);
		Ende = CheckEnde ();
		break;
	case MMC_NEWCONFIG:

		if(((struct MMPrefs *) MMMsg->Ptr1)->mmp_Magic != MMPREFS_MAGIC || ((struct MMPrefs *) MMMsg->Ptr1)->mmp_Version < MMPREFS_VERSION)
		{
			ReplyMsg (MMMsg);
			break;
		}

		ActivateCxObj (Broker, FALSE);

		if (Stricmp (((struct MMPrefs *) MMMsg->Ptr1)->mmp_KCKeyStr, AktPrefs.mmp_KCKeyStr))
		{
			/* In any case: the new sequence can be empty or
			   invalid. HotKey() made three objects,
			   DeleteCxObj() would free only the filter. */
			DeleteCxObjAll (KbdFilter);
			KbdFilter = NULL;

			/* AmigaOS 2.04 takes an empty sequence for the first
			   key of the keyboard. */
			if (((struct MMPrefs *) MMMsg->Ptr1)->mmp_KCKeyStr[0] && (KbdFilter = HotKey (((struct MMPrefs *) MMMsg->Ptr1)->mmp_KCKeyStr, CxMsgPort, EVT_KBDMENU)))
				AttachCxObj (Broker, KbdFilter);
		}

		if (Stricmp (((struct MMPrefs *) MMMsg->Ptr1)->mmp_BackFill, AktPrefs.mmp_BackFill))
		{
			LoadBackFill( ((struct MMPrefs *) MMMsg->Ptr1)->mmp_BackFill );
		}

		{
			ULONG size = MMMsg->Arg2;

			/* An editor before 3.0 leaves Arg2 at zero. What
			   it does not carry stays zero, "never set" in
			   common.c. */
			if(size == 0)
				size = MMPREFS_SIZE_2X;
			else if(size > sizeof(AktPrefs))
				size = sizeof(AktPrefs);	/* newer peer */

			memset(&AktPrefs,0,sizeof(AktPrefs));
			CopyMem(MMMsg->Ptr1,&AktPrefs,size);
		}

		ActivateCxObj(StdKbdFilter, (AktPrefs.mmp_KCRAltRCommand != FALSE) && (AktPrefs.mmp_KCEnabled != FALSE));

		if(KbdFilter)
			ActivateCxObj(KbdFilter, AktPrefs.mmp_KCEnabled != FALSE);

		ActivateCxObj (Broker, MagicActive);

		ReplyMsg (MMMsg);
		break;
	case MMC_GETCONFIG:
		MMMsg->Ptr1 = &AktPrefs;
		MMMsg->Arg1 = MagicActive;
		MMMsg->Arg2 = sizeof(AktPrefs);
		MMMsg->Ptr2 = Cx_Popkey;
		ReplyMsg (MMMsg);
		break;
	case MMC_ENABLE:
		if (MMMsg->Arg1)
			Activate ();
		else
			Deactivate ();
		ReplyMsg (MMMsg);
		break;
	}

	LEAVE();

	return (Ende);
}

BOOL
RealWindow (struct Window * ThisWindow)
{
	if (TypeOfMem (ThisWindow))
	{
		struct Screen *Screen;

		for (Screen = IntuitionBase->FirstScreen; Screen; Screen = Screen->NextScreen)
		{
			if (Screen == ThisWindow->WScreen)
			{
				struct Window *Window;

				for (Window = Screen->FirstWindow; Window; Window = Window->NextWindow)
				{
					if (Window == ThisWindow)
						return (TRUE);
				}

				return (FALSE);
			}
		}
	}

	return (FALSE);
}

/* For the wedge bodies, on the caller's task. LockIBase is released before
   any MagicMenu semaphore is taken: DoIntuiMenu takes the semaphore first.
   The window can still close after the unlock. */
BOOL
RealWindowLocked (struct Window * ThisWindow)
{
	BOOL Result;
	ULONG IntuiLock;

	IntuiLock = LockIBase (NULL);
	Result = RealWindow (ThisWindow);
	UnlockIBase (IntuiLock);

	return (Result);
}

STATIC VOID
ProcessCommodity (VOID)
{
	ULONG SigMask, SigRec, MMMsgPortMask, IMsgReplyMask;
	BOOL Ende, DoWait;
	struct Message *Msg;
	struct MMMessage *MMMsg;
	struct IntuiMessage *IMsg;

	ENTER();

	MMMsgPortMask = PORTMASK (MMMsgPort);
	IMsgReplyMask = PORTMASK (IMsgReplyPort);

	Ende = FALSE;

	while (!Ende)
	{
		SigMask = CxSignalMask | MMMsgPortMask | SIGBREAKF_CTRL_C | IMsgReplyMask;

		DoWait = TRUE;

		/* Another program may have put a patch on top meanwhile. */
		if (MagicActive)
			Activate ();

		if (Msg = GetMsg (CxMsgPort))
		{
			DoWait = FALSE;
			Ende = CheckCxMsg ((CxMsg *) Msg);
		}

		if (MMMsg = (struct MMMessage *) GetMsg (MMMsgPort))
		{
			DoWait = FALSE;
			/* OR: a TRUE from CheckCxMsg must survive. */
			Ende |= CheckMMMsgPort (MMMsg);
		}

		/* Was hier zurückkommt, sollten Verify-Messages sein. */
		while (IMsg = (struct IntuiMessage *) GetMsg (IMsgReplyPort))
		{
			/* Wer zu spät kommt, den bestraft das Leben. Hier werden die
			 * zu spät beantworteten IDCMP_MENUVERIFY-Messages
			 * abgewickelt.
			 */
			if (IMsg->Class == IDCMP_MENUVERIFY && (IMsg->Code == MENUHOT || IMsg->Code == MENUCANCEL))
			{
				ULONG IntuiLock;

				/* Nötig für RealWindow() und damit das Fenster bis zum Schluß vorhanden bleibt. */
				IntuiLock = LockIBase (NULL);

				/* Gibt es das Fenster noch? */
				if (RealWindow (IMsg->IDCMPWindow))
				{
					UWORD Code;

					/* Falls das Menü abgebrochen wurde, kommt zuerst IDCMP_MOUSEBUTTONS. */
					if (IMsg->Code == MENUCANCEL)
					{
						Code = MENUUP;
						SendIntuiMessage (IDCMP_MOUSEBUTTONS, &Code, NULL, IMsg->IDCMPWindow, NULL, FALSE);
					}

					/* Standardbehandlung... */
					Code = MENUNULL;
					SendIntuiMessage (IDCMP_MENUPICK, &Code, NULL, IMsg->IDCMPWindow, NULL, FALSE);
				}

				UnlockIBase (IntuiLock);
			}

			FreeVecPooled (IMsg);
			IMsgReplyCount--;
		}

		if (DoWait)
		{
			/* Only now: the click that woke us still opens its menu. */
			if (SwitchedOff)
			{
				SwitchedOff = FALSE;
				ShowRequest (NULL, GetString (MSG_SWITCHED_OFF_TXT));
			}

			SigRec = Wait (SigMask);

			if (SigRec & SIGBREAKF_CTRL_C)
			{
				Ende = CheckEnde ();
			}
		}
	}

	LEAVE();
}

STATIC VOID
StopPrefs (VOID)
{
	struct MsgPort *SomePort;

	Forbid ();

	if (SomePort = FindPort ("« MagicMenu Preferences »"))
		/* Not Ctrl-C, which crashes MUI 5 while the editor starts. */
		Signal (SomePort->mp_SigTask, SIGBREAKF_CTRL_E);

	Permit ();
}

STATIC VOID
CheckArguments (struct WBStartup * startupMsg)
{
	UBYTE FName[MAX_FILENAME_LENGTH];
	struct DiskObject *DiskObj;
	STRPTR Found;
	BPTR cd;

	if(startupMsg != NULL)
	{
		/* Stephan: Muß in das ProgVerzeichnis cd'en, sonst
		 * geht's nicht. StormC spezifisch ?
		 */
		cd = CurrentDir( startupMsg->sm_ArgList[0].wa_Lock );
		strcpy (FName, startupMsg->sm_ArgList[0].wa_Name);
	}
	else
	{
		strcpy (FName, "PROGDIR:");
		strcat (FName, ProgName);
	}

	IconBase = OpenLibrary ("icon.library", 0);
	if (IconBase != NULL)
	{
		DiskObj = GetDiskObject (FName);
		if (DiskObj != NULL)
		{
			if (Found = FindToolType (DiskObj->do_ToolTypes, TT_CX_PRI))
				StrToLong (Found, &Cx_Pri);

			/* nb_Pri is a BYTE: 128 would become -128. */
			if (Cx_Pri > 127)  Cx_Pri = 127;
			if (Cx_Pri < -128) Cx_Pri = -128;

			Found = FindToolType (DiskObj->do_ToolTypes, TT_CX_POPUP);
			Cx_Popup = (!Found || !Stricmp (Found, "YES"));

			Found = FindToolType (DiskObj->do_ToolTypes, TT_CX_POPKEY);
			strncpy (Cx_Popkey, Found ? Found : (STRPTR) DT_CX_POPKEY, LONGANSWER_LEN);

			FreeDiskObject (DiskObj);
		}

		CloseLibrary (IconBase);
	}

	if(startupMsg != NULL)
		CurrentDir(cd);
}

STATIC BOOL
LoadPrefs (char *Name)
{
	STATIC struct StorageItem PrefsStorage[] =
	{
#include "prefsitems.h"
	};

	struct MMPrefs LocalPrefs;

	memset(&LocalPrefs,0,sizeof(LocalPrefs));

	if(RestoreData(Name,"MagicMenu",MMPREFS_VERSION,PrefsStorage,ITEM_TABLE_SIZE(PrefsStorage),MMPREFS_MIN_ITEMS,&LocalPrefs) != 0)
		return(FALSE);

	CopyMem(&LocalPrefs,&AktPrefs,sizeof(struct MMPrefs));
	return(TRUE);
}

STATIC VOID
ReplyCxMsgs (VOID)
{
	struct Message *Msg;

	while (Msg = GetMsg (CxMsgPort))
		ReplyMsg (Msg);
}

STATIC VOID
ResetBrokerSetup ()
{
	ENTER();

	if (CxChanged)
	{
		ReplyCxMsgs ();

		ActivateCxObj (Broker, FALSE);

		SetFilterIX (MouseFilter, &MouseIX);

		RemoveCxObj (ActKbdFilter);

		RemoveCxObj (MouseMoveFilter);

		RemoveCxObj (MousePositionFilter);

		RemoveCxObj (MouseNewPositionFilter);

		RemoveCxObj (TickFilter);

		ReplyCxMsgs ();

		/* FALSE: "Verify patches" has switched MagicMenu off, that was
		   its last menu. */
		ActivateCxObj (Broker, MagicActive);

		CxChanged = FALSE;
	}

	LEAVE();
}

VOID
ChangeBrokerSetup ()
{
	ENTER();

	if (!CxChanged)
	{
		/* For ClearMark(). */
		CxChanged = TRUE;

		/* The broker stays on and the port keeps its messages: the
		   release of the button must not get lost. */
		SetFilterIX (MouseFilter, &ActiveMouseIX);
		AttachCxObj (Broker, ActKbdFilter);

		/* Nothing presses the left button of Intuition any more, but
		   its release is swallowed as well. Intuition would wait for
		   it and hold back every window. Before the next filters,
		   which would hear of this one. */
		if (LeftDown || KeysDown)
			WriteEvent (&LeftRelease);

		AttachCxObj (Broker, MouseMoveFilter);
		AttachCxObj (Broker, MousePositionFilter);
		AttachCxObj (Broker, MouseNewPositionFilter);
		AttachCxObj (Broker, TickFilter);

		ActivateCxObj (Broker, TRUE);
	}

	LEAVE();
}

/* A filter for the events of Ix with Action behind it, NULL without the
   memory. */
STATIC CxObj *
MakeFilter (IX *Ix, CxObj *Action)
{
	CxObj *Filter;

	if (!(Filter = CxFilter (NULL)))
	{
		DeleteCxObjAll (Action);
		return (NULL);
	}

	SetFilterIX (Filter, Ix);
	AttachCxObj (Filter, Action);

	/* Also when Action was NULL. */
	if (CxObjError (Filter))
	{
		DeleteCxObjAll (Filter);
		return (NULL);
	}

	return (Filter);
}

/* The mark in MouseIX is for our own mouse filters only, so this comes behind
   them. MUI 5 sends the press that we give back a second time: still marked,
   it would pass them as well. Runs on the input.device task, for every event
   that they let through. */
STATIC VOID
ClearMark (CxMsg * Msg)
{
	struct InputEvent *Event = CxMsgData (Msg);

	Event->ie_Qualifier &= ~IEQUALIFIER_INTERRUPT;

	if (Event->ie_Class == IECLASS_RAWMOUSE && (Event->ie_Code & ~IECODE_UP_PREFIX) == IECODE_LBUTTON)
		LeftDown = !(Event->ie_Code & IECODE_UP_PREFIX);
	else if (Event->ie_Class == IECLASS_RAWKEY)
	{
		/* To Intuition any event of a key with an Alt and an Amiga key
		   held is a press of a mouse button. Keys that go down do not
		   get past an open menu, keys that come up do. */
		if (CxChanged && (Event->ie_Code & IECODE_UP_PREFIX))
			Event->ie_Qualifier &= ~(IEQUALIFIER_LALT | IEQUALIFIER_RALT);

		KeysDown = (Event->ie_Qualifier & IEQUALIFIER_LALT) &&
		           (KeysDown || (Event->ie_Qualifier & (IEQUALIFIER_LCOMMAND | IEQUALIFIER_RCOMMAND)));
	}
}

STATIC BOOL
SetupMenuActiveData ()
{
	if (!(ActKbdFilter = MakeFilter (&ActiveKbdIX, CxSender (CxMsgPort, EVT_KEYBOARD))))
		return (FALSE);

	/* Nobody else gets the keys of an open menu. */
	AttachCxObj (ActKbdFilter, CxTranslate (NULL));
	if (CxObjError (ActKbdFilter))
		return (FALSE);

	if (!(MouseMoveFilter = MakeFilter (&ActiveMouseMoveIX, CxSender (CxMsgPort, EVT_MOUSEMOVE))) ||
	    !(MousePositionFilter = MakeFilter (&ActiveMousePositionIX, CxSender (CxMsgPort, EVT_MOUSEMOVE))) ||
	    !(MouseNewPositionFilter = MakeFilter (&ActiveMouseNewPositionIX, CxSender (CxMsgPort, EVT_MOUSEMOVE))))
		return (FALSE);

	if ((TickSigNum = AllocSignal (-1)) == -1)
		return (FALSE);

	TickSigMask = 1L << TickSigNum;

	return ((BOOL) (NULL != (TickFilter = MakeFilter (&TickIX, CxSignal (FindTask (NULL), TickSigNum)))));
}

STATIC VOID
CloseAll (VOID)
{
	struct MMMessage *MMMsg;

	if (LocaleBase)
		CloseCatalog (Catalog);
	CloseLibrary (LocaleBase);

	RemovePatches ();

	if (MMMsgPort)
	{
		RemPort (MMMsgPort);
		while (MMMsg = (struct MMMessage *) GetMsg (MMMsgPort))
		{
			MMMsg->Class = MMC_VOID;
			ReplyMsg (MMMsg);
		}
		DeleteMsgPort (MMMsgPort);
	}

	if (CxBase)
	{
		DeleteCxObjAll (ActKbdFilter);
		DeleteCxObjAll (MouseMoveFilter);
		DeleteCxObjAll (MousePositionFilter);
		DeleteCxObjAll (MouseNewPositionFilter);
		DeleteCxObjAll (TickFilter);
		DeleteCxObjAll (Broker);

		FreeSignal (TickSigNum);
	}

	/* After the broker, which swallows the menu button until it is gone,
	   and before everything the patches use. */
	WaitPatches ();

	if (CxMsgPort)
	{
		ReplyCxMsgs ();
		DeleteMsgPort (CxMsgPort);
	}

	/* Safe after a failed OpenDevice(), too. */
	if (InputIO)
		CloseDevice ((struct IORequest *) InputIO);
	DeleteIORequest ((struct IORequest *) InputIO);
	DeleteMsgPort (InputPort);

	if (TimerIO)
		CloseDevice ((struct IORequest *) TimerIO);
	DeleteIORequest ((struct IORequest *) TimerIO);
	DeleteMsgPort (TimerPort);

	DeleteMsgPort (IMsgReplyPort);

	LoadBackFill ("");	/* frees the loaded picture */

	CloseLibrary (CyberGfxBase);
	CloseLibrary (KeymapBase);
	CloseLibrary (GadToolsBase);
	CloseLibrary (CxBase);
	CloseLibrary (UtilityBase);
	CloseLibrary (LayersBase);
	CloseLibrary ((struct Library *) GfxBase);
	CloseLibrary ((struct Library *) IntuitionBase);
	CloseLibrary (DataTypesBase);

	MemoryExit ();
}

STATIC VOID
Complain (char *ErrTxt)
{
	if (IntuitionBase && ErrTxt[0])
		ShowRequest (NULL, GetString (MSG_SETUP_FAILURE_TXT), ErrTxt);
}

STATIC VOID
ErrorPrc (char *ErrTxt)
{
	Complain (ErrTxt);

	CloseAll ();

	exit (RETURN_FAIL);
}

/*
** Case-insensitive match against "QUIT" without utility.library: no library
** is open yet.
*/
STATIC BOOL
IsQuitArgument (const char *Arg)
{
	STATIC const char Want[] = "QUIT";
	LONG i;

	for (i = 0 ; i < 4 ; i++)
	{
		char c = Arg[i];

		if (c >= 'a' && c <= 'z')
			c = (char) (c - 'a' + 'A');

		if (c != Want[i])
			return (FALSE);
	}

	return ((BOOL) (Arg[4] == '\0'));
}

/*
** Asks a running MagicMenu to quit with MMC_REMOVE. Returns once it is gone,
** or when a wait runs out.
**
** It replies before it tears anything down and may still wait for Intuition
** messages: after the reply, watch for its port to disappear.
**
** Without a reply the receiver still owns the message. Message and port are
** one block, left allocated then, and with PA_IGNORE a late ReplyMsg signals
** nobody.
*/
STATIC VOID
AskRunningMagicMenuToQuit (VOID)
{
	struct QuitRequest
	{
		struct MsgPort Port;
		struct MMMessage Message;
	} *Req;
	struct MsgPort *MMPort;
	BOOL Asked = FALSE;
	BOOL Replied = FALSE;
	LONG Tries;

	if ((Req = AllocVec (sizeof (*Req), MEMF_ANY | MEMF_PUBLIC | MEMF_CLEAR)))
	{
		Req->Port.mp_Node.ln_Type = NT_MSGPORT;
		Req->Port.mp_Flags = PA_IGNORE;
		NewList (&Req->Port.mp_MsgList);

		Req->Message.Message.mn_ReplyPort = &Req->Port;
		Req->Message.Message.mn_Length = sizeof (Req->Message);
		Req->Message.Class = MMC_REMOVE;

		/* The port must not go away between FindPort and PutMsg. */
		Forbid ();

		if ((MMPort = FindPort ((STRPTR) MMPORT_NAME)))
		{
			PutMsg (MMPort, (struct Message *) &Req->Message);
			Asked = TRUE;
		}

		Permit ();

		if (Asked)
		{
			/* A pulled-down menu can hold up the reply: ten
			   seconds. */
			for (Tries = 0 ; Tries < 100 ; Tries++)
			{
				if (GetMsg (&Req->Port))
				{
					Replied = TRUE;
					break;
				}

				Delay (5);
			}
		}

		if (!Asked || Replied)
			FreeVec (Req);

		/* No reply: the block stays allocated, see above. */
	}

	if (Replied)
	{
		/* Five seconds for the patches and the windows. */
		for (Tries = 0 ; Tries < 50 ; Tries++)
		{
			Forbid ();
			MMPort = FindPort ((STRPTR) MMPORT_NAME);
			Permit ();

			if (!MMPort)
				break;

			Delay (5);
		}
	}
}

int
main (int argc, char **argv)
{
	BOOL Ok;
	LONG error;
	LONG z1;
	char *SPtr;

	ENTER();

	if(SysBase->lib_Version < 37)
	{
		((struct Process *)FindTask(NULL))->pr_Result2 = ERROR_INVALID_RESIDENT_LIBRARY;
		return(RETURN_FAIL);
	}

	if (argc == 0)
	{
		WBMsg = (struct WBStartup *) argv;
		strncpy (ProgName, WBMsg->sm_ArgList->wa_Name, 31);
	}
	else
	{
		WBMsg = NULL;
		z1 = strlen (argv[0]);
		SPtr = (char *) argv[0];
		while (z1 >= 0 && SPtr[z1] != '/' && SPtr[z1] != ':')
			z1--;
		strncpy (ProgName, &argv[0][z1 + 1], 31);
	}

	/* "MagicMenu QUIT" retires a running copy. Shell only: from
	   Workbench there are no arguments. */
	if (argc > 1 && IsQuitArgument (argv[1]))
	{
		AskRunningMagicMenuToQuit ();

		return (RETURN_OK);
	}

	if (!(MMMsgPort = CreateMsgPort ()))
		return (RETURN_FAIL);

	MMMsgPort->mp_Node.ln_Name = MMPORT_NAME;

	/* In one step, or two started at the same time would both go on. */
	Forbid();

	if(FindPort(MMPORT_NAME))
	{
		Permit();

		DeleteMsgPort (MMMsgPort);

		StartProgram ("MagicMenuPrefs", WBMsg, TRUE);

		return(RETURN_OK);
	}

	AddPort (MMMsgPort);

	Permit();

	SetProgramName("MagicMenu");

	WindowGlyphInit ();

	if (LocaleBase = OpenLibrary ("locale.library", 38))
		Catalog = OpenCatalogA (NULL, "magicmenu.catalog", NULL);

	if (!(IntuitionBase = (struct IntuitionBase *) OpenLibrary ("intuition.library", 37)))
		ErrorPrc ("");

	{
		/* Only with the semaphore there: OpenLibrary would search
		   the disk. FindSemaphore needs the Forbid. */
		BOOL CyberGfxResident;

		Forbid ();
		CyberGfxResident = (FindSemaphore ("cybergraphics.library") != NULL);
		Permit ();

		if (CyberGfxResident)
			CyberGfxBase = OpenLibrary("cybergraphics.library",0);
	}

	if (!(GfxBase = (struct GfxBase *) OpenLibrary ("graphics.library", 37)))
		ErrorPrc ("graphics.library V37");

	if (!(UtilityBase = OpenLibrary ("utility.library", 37)))
		ErrorPrc ("utility.library V37");

	DataTypesBase = OpenLibrary ("datatypes.library", 39);

	V39 = (BOOL) (GfxBase->LibNode.lib_Version >= 39);

	if (!MemoryInit ())
		ErrorPrc ("memory allocator");

	if (!(LayersBase = (struct Library *) OpenLibrary ("layers.library", 37)))
		ErrorPrc ("layers.library V37");

	if (!(GadToolsBase = (struct Library *) OpenLibrary ("gadtools.library", 37)))
		ErrorPrc ("gadtools.library V37");

	if (!(CxBase = OpenLibrary ("commodities.library", 37L)))
		ErrorPrc ("commodities.library V37");

	if (!(KeymapBase = OpenLibrary ("keymap.library", 37L)))
		ErrorPrc ("keymap.library V37");

	if (!(MenuActSemaphore = AllocVecPooled (sizeof (struct SignalSemaphore), MEMF_PUBLIC | MEMF_CLEAR)))
		ErrorPrc ("semaphore #1");

	InitSemaphore (MenuActSemaphore);

	/* The patches must not wait for a menu on this task: the menu waits
	   for input. Only compared, never dereferenced. */
	InputTask = FindTask ((STRPTR) "input.device");

	if (!(RememberSemaphore = AllocVecPooled (sizeof (struct SignalSemaphore), MEMF_PUBLIC | MEMF_CLEAR)))
		ErrorPrc ("semaphore #2");

	InitSemaphore (RememberSemaphore);

	if (!(IMsgReplyPort = CreateMsgPort ()))
		ErrorPrc ("IMsg reply port");

	Ok = (NULL != (TimerPort = CreateMsgPort ()));

	if (Ok)
		Ok = (NULL != (TimerIO = (struct timerequest *)CreateIORequest (TimerPort, sizeof (struct timerequest))));

	if (Ok)
		Ok = (NULL == OpenDevice ((char *) TIMERNAME, UNIT_VBLANK, TimerIO, 0));

	if (!Ok)
		ErrorPrc ("timer.device");

	Ok = (NULL != (InputPort = CreateMsgPort ()));

	if (Ok)
		Ok = (NULL != (InputIO = (struct IOStdReq *)CreateIORequest (InputPort, sizeof (struct IOStdReq))));

	if (Ok)
		Ok = (NULL == OpenDevice ((char *) INPUTNAME, NULL, InputIO, 0));
	if (!Ok)
		ErrorPrc ("input.device");

	InputBase = (struct Library *) InputIO->io_Device;

	CheckArguments ((argc == 0) ? ((struct WBStartup *)argv) : NULL);

	if (!LoadPrefs ("ENV:MagicMenu.prefs"))
		Cx_Popup = TRUE;

	if (!(CxMsgPort = CreateMsgPort ()))
		ErrorPrc ("CxMsgPort");

	CxSignalMask = 1l << CxMsgPort->mp_SigBit;

	LoadBackFill( AktPrefs.mmp_BackFill );

	if (!InstallPatches ())
		ErrorPrc ("system patches");

	SPrintf (TitleText, "MagicMenu %ld.%ld (%s)", VERSION, REVISION, DATE);
	NewBroker.nb_Title = TitleText;

	NewBroker.nb_Port = CxMsgPort;
	NewBroker.nb_Pri = Cx_Pri;

	if (!(Broker = (LONG *) CxBroker (&NewBroker, &error)))
	{
		if (error != CBERR_DUP)
			ErrorPrc ("input broker");

		CloseAll ();

		/* CBERR_DUP only means that MagicMenu is already running. */
		return (0);
	}

	if (!(MouseFilter = MakeFilter (&MouseIX, CxSender (CxMsgPort, EVT_MOUSEMENU))))
		ErrorPrc ("mouse filter");
	AttachCxObj (Broker, MouseFilter);

	AttachCxObj (MouseFilter, CxTranslate (NULL));
	if (CxObjError (MouseFilter))
		ErrorPrc ("mouse translator");

	/* MagicMenu only hears of the release, Intuition gets it as well.
	   Behind MouseFilter, which swallows it while a menu is open. */
	AttachCxObj (Broker, MakeFilter (&MouseUpIX, CxSender (CxMsgPort, EVT_MOUSEMENU)));
	AttachCxObj (Broker, CxCustom (ClearMark, 0));
	if (CxObjError (Broker))
		ErrorPrc ("mouse filter");

	if(AktPrefs.mmp_KCKeyStr[0])
	{
		if (!(KbdFilter = HotKey (AktPrefs.mmp_KCKeyStr, CxMsgPort, EVT_KBDMENU)))
			Complain (GetString (MSG_KEYBOARD_HOTKEY_SEQUENCE_INVALID_TXT));
		else
			AttachCxObj (Broker, KbdFilter);
	}

	if (!(StdKbdFilter = MakeFilter (&StdKbdIX, CxSender (CxMsgPort, EVT_KBDMENU))))
		ErrorPrc ("RAmiga - RCommand keyboard filter");
	/* At once: DeleteCxObjAll(Broker) cannot see an unattached filter. */
	AttachCxObj (Broker, StdKbdFilter);

	AttachCxObj (StdKbdFilter, CxTranslate (NULL));
	if (CxObjError (StdKbdFilter))
		ErrorPrc ("RAmiga - RCommand keyboard translator");

	ActivateCxObj(StdKbdFilter, (AktPrefs.mmp_KCRAltRCommand != FALSE) && (AktPrefs.mmp_KCEnabled != FALSE));

	if(KbdFilter)
		ActivateCxObj(KbdFilter, AktPrefs.mmp_KCEnabled != FALSE);

	if(Cx_Popkey[0] != '\0')
	{
		if (!(PrefsFilter = HotKey (Cx_Popkey, CxMsgPort, EVT_POPPREFS)))
			Complain (GetString (MSG_POPUP_HOTKEY_SEQUENCE_INVALID_TXT));
		else
			AttachCxObj (Broker, PrefsFilter);
	}

	if (!(SetupMenuActiveData ()))
		ErrorPrc ("active menu data");

	Activate ();

	if (Cx_Popup)
		StartProgram ("MagicMenuPrefs", WBMsg, FALSE);

	ProcessCommodity ();

	LEAVE();

	CloseAll ();

	return (0);
}
