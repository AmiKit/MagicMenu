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

STATIC VOID ChangeAktItem(struct MenuItem *NewItem, UWORD NewItemNum);
STATIC VOID ChangeAktSubItem(struct MenuItem *NewItem, UWORD NewSubItemNum);

#ifndef min
#define min(a,b)	((a)<(b)?(a):(b))
#endif

STATIC BOOL MenuNotDrawn;
STATIC BOOL SubNotDrawn;

/* The blocking mode draws on the screen itself, clipped by this layer. */
STATIC struct Layer_Info *ScrLayerInfo;
STATIC struct Layer *ScrLayer;

/* The applications repair the area a closed menu window leaves only when
   their tasks run. A window opened right after it would copy the hole into
   its background, so the bitmap from under every closed window is kept
   until the end of the session and blitted over later snapshots, the
   earliest-opened last: they are the cleanest. Blocking mode has no
   windows. */

#define MAX_VACATED 4

struct VacatedWindow
{
	struct BitMap *	BitMap;
	LONG		Left, Top, Width, Height;
	LONG		OpenOrder;
};

STATIC struct VacatedWindow VacatedWindows[MAX_VACATED];
/* The same for the strip, the box and the sub-box that are open. */
STATIC struct VacatedWindow UnderWindows[3];
STATIC LONG WindowOpenCounter;

VOID
FlushVacatedWindows(VOID)
{
	LONG i;

	for(i = 0 ; i < MAX_VACATED ; i++)
	{
		if(VacatedWindows[i].BitMap != NULL)
		{
			disposeBitMap(VacatedWindows[i].BitMap, FALSE);
			VacatedWindows[i].BitMap = NULL;
		}
	}

	WindowOpenCounter = 0;
}

STATIC VOID
RecordVacatedWindow(struct VacatedWindow * v)
{
	struct VacatedWindow * slot = NULL;
	LONG i;

	for(i = 0 ; i < MAX_VACATED ; i++)
	{
		if(VacatedWindows[i].BitMap == NULL)
		{
			slot = &VacatedWindows[i];
			break;
		}
	}

	if(slot == NULL)
	{
		/* Full. The older records repair best: drop the newest
		   that is older than the arrival. */
		for(i = 0 ; i < MAX_VACATED ; i++)
		{
			if(VacatedWindows[i].OpenOrder >= v->OpenOrder)
				continue;

			if(slot == NULL || VacatedWindows[i].OpenOrder > slot->OpenOrder)
				slot = &VacatedWindows[i];
		}

		if(slot == NULL)
		{
			/* The arrival is older than all: drop the oldest,
			   most likely repainted by now. */
			for(i = 0 ; i < MAX_VACATED ; i++)
			{
				if(slot == NULL || VacatedWindows[i].OpenOrder < slot->OpenOrder)
					slot = &VacatedWindows[i];
			}
		}

		disposeBitMap(slot->BitMap, FALSE);
	}

	(*slot) = (*v);
}

/* A record holds what was under a window before it opened, so the areas of
   the open windows are copied from the screen again. They are
   SMART_REFRESH: what a window above them covered is already back. */
STATIC VOID
RestoreOpenWindows(struct BitMap * dst, LONG left, LONG top, LONG width, LONG height)
{
	struct Window * wins[3];
	LONG i;

	wins[0] = StripWin;
	wins[1] = BoxWin;
	wins[2] = SubBoxWin;

	for(i = 0 ; i < 3 ; i++)
	{
		struct Window * w = wins[i];
		LONG minX, minY, maxX, maxY;

		if(w == NULL)
			continue;

		minX = (left > w->LeftEdge) ? left : w->LeftEdge;
		minY = (top  > w->TopEdge)  ? top  : w->TopEdge;
		maxX = min(left + width  - 1, w->LeftEdge + w->Width  - 1);
		maxY = min(top  + height - 1, w->TopEdge  + w->Height - 1);

		if(minX <= maxX && minY <= maxY)
		{
			BltBitMap(MenScr->RastPort.BitMap,
				minX, minY,
				dst,
				minX - left, minY - top,
				maxX - minX + 1, maxY - minY + 1,
				MINTERM_COPY, ~0, NULL);
		}
	}
}

/* Returns FALSE when the snapshot needed no repair. */
STATIC BOOL
PatchVacatedWindows(struct BitMap * dst, LONG left, LONG top, LONG width, LONG height)
{
	BOOL done[MAX_VACATED];
	BOOL patched = FALSE;
	LONG i, n;

	for(i = 0 ; i < MAX_VACATED ; i++)
		done[i] = (VacatedWindows[i].BitMap == NULL);

	/* Earliest-opened last: the cleanest content wins. */
	for(n = 0 ; n < MAX_VACATED ; n++)
	{
		struct VacatedWindow * v;
		LONG best = -1;
		LONG minX, minY, maxX, maxY;

		for(i = 0 ; i < MAX_VACATED ; i++)
		{
			if(!done[i] && (best < 0 || VacatedWindows[i].OpenOrder > VacatedWindows[best].OpenOrder))
				best = i;
		}

		if(best < 0)
			break;

		done[best] = TRUE;
		v = &VacatedWindows[best];

		minX = (left > v->Left) ? left : v->Left;
		minY = (top  > v->Top)  ? top  : v->Top;
		maxX = min(left + width  - 1, v->Left + v->Width  - 1);
		maxY = min(top  + height - 1, v->Top  + v->Height - 1);

		if(minX <= maxX && minY <= maxY)
		{
			BltBitMap(v->BitMap,
				minX - v->Left, minY - v->Top,
				dst,
				minX - left, minY - top,
				maxX - minX + 1, maxY - minY + 1,
				MINTERM_COPY, ~0, NULL);

			patched = TRUE;
		}
	}

	return(patched);
}

STATIC VOID
CloseCommonWindow(
	LONG Level,
	struct Window ** windowPtr,
	struct BackgroundCover ** backgroundCoverPtr)
{
	if((*windowPtr) != NULL)
	{
		CloseWindow(*windowPtr);
		(*windowPtr) = NULL;

		/* Kept for later snapshots, see VacatedWindows. */
		if(UnderWindows[Level].BitMap != NULL)
			RecordVacatedWindow(&UnderWindows[Level]);
	}

	DeleteBackgroundCover(*backgroundCoverPtr);
	(*backgroundCoverPtr) = NULL;
}

STATIC BOOL
OpenCommonWindow(
	LONG Left,
	LONG Top,
	LONG Width,
	LONG Height,
	LONG Level,
	struct Window ** resultWindowPtr,
	struct BackgroundCover ** resultBackgroundCoverPtr)
{
	struct VacatedWindow * Under = &UnderWindows[Level];
	struct Window *Window;
	struct BackgroundCover * bgc = NULL;
	LONG OriginalWidth = Width,OriginalHeight = Height,ShadowSize;

	ENTER();

	ShadowSize = AddShadowSize(Left,Top,&Width,&Height);

	/* What is under the window shows only in its shadow and through a
	   transparent menu, which takes a truecolour screen. Without the memory
	   for it the menu has neither. */
	Under->BitMap = (ShadowSize > 0 || StripDepth >= 15) ?
		allocBitMap(StripDepth,Width,Height,MenScr->RastPort.BitMap,FALSE) : NULL;

	if(Under->BitMap != NULL)
	{
		Under->Left = Left;
		Under->Top = Top;
		Under->Width = Width;
		Under->Height = Height;
		Under->OpenOrder = ++WindowOpenCounter;

		BltBitMap(MenScr->RastPort.BitMap,Left,Top,Under->BitMap,0,0,Width,Height,MINTERM_COPY,~0,NULL);

		/* Before the background cover is built from it, see
		   VacatedWindows. */
		if(PatchVacatedWindows(Under->BitMap, Left, Top, Width, Height))
			RestoreOpenWindows(Under->BitMap, Left, Top, Width, Height);

		bgc = CreateBackgroundCover(Under->BitMap,0,0,OriginalWidth,OriginalHeight,Level==0&&!StripPopUp);
	}
	else
	{
		ShadowSize = 0;
		Width = OriginalWidth;
		Height = OriginalHeight;
	}

	Window = OpenWindowTags(NULL,
		WA_Left,			Left,
		WA_Top,				Top,
		WA_Width,			Width,
		WA_Height,			Height,
		WA_CustomScreen,	MenScr,
		/* Intuition restores the obscured parts itself. The repair
		   above relies on that. */
		WA_Flags,			WFLG_BORDERLESS | WFLG_RMBTRAP | WFLG_SMART_REFRESH,
		/* All of it is painted over right away. */
		WA_BackFill,		&NoFillHook,
		WA_ScreenTitle,		MenWin->ScreenTitle,
	TAG_DONE);

	if(Window == NULL)
	{
		DeleteBackgroundCover(bgc);
		bgc = NULL;	/* stored below, the users test only for NULL */
		disposeBitMap(Under->BitMap, FALSE);
	}
	else if(ShadowSize > 0)
		DrawBoxShadow(Under->BitMap,0,0,Window->RPort,OriginalWidth,OriginalHeight,Width,Height,ShadowSize);

	(*resultWindowPtr) = Window;
	(*resultBackgroundCoverPtr) = bgc;

	LEAVE();

	return(Window != NULL);
}

/* MenuColours and MenuPens: the eight colours of the XEN images, the seven of
   DerivedColours(), the six pens, the shadow. */
#define PEN_DERIVED 8
#define PEN_SIX 15
#define PEN_SHADOW 21
#define NUM_MENU_PENS 22

STATIC ULONG MenuColours[NUM_MENU_PENS][3];
STATIC LONG MenuPens[NUM_MENU_PENS];

STATIC VOID
ResetMenuColours (VOID)
{
	LONG i;

	/* A later plain 3D session would paint its shadow with a released
	   pen. */
	MenShadowCol = MenXENBlack = 0;

	for (i = 0; i < NUM_MENU_PENS; i++)
		MenuPens[i] = -1;
}

/* The first of the MenuColours that is the same as this one. Both have the same
   pen, obtained and released only for the first. */
STATIC LONG
SameColour (LONG i)
{
	LONG j = 0;

	while (MenuColours[j][0] != MenuColours[i][0] || MenuColours[j][1] != MenuColours[i][1] || MenuColours[j][2] != MenuColours[i][2])
		j++;

	return (j);
}

STATIC VOID
FreeMenuColours (struct ColorMap *cmap)
{
	LONG i;

	for (i = 0; i < NUM_MENU_PENS; i++)
	{
		if(MenuPens[i] != -1)
		{
			if (SameColour (i) == i)
				ReleasePen (cmap, MenuPens[i]);

			MenuPens[i] = -1;
		}
	}

	/* Among the released pens. ResetMenuColours runs before they are
	   assigned, and the multicolour look can still be abandoned after
	   that (the LookMC test below). */
	MenShadowCol = MenXENBlack = 0;
}

STATIC BOOL
AllocateMenuColours (struct ColorMap *cmap)
{
	ULONG Table[NUM_MENU_PENS * 4 + 1], *Next = Table;
	LONG i, Same;

	/* A native screen takes as long to set one colour as to set many. So,
	   while it has plenty of free pens, each colour gets one of its own and
	   all of them are set at once. */
	BOOL AtOnce = cmap->PalExtra->pe_NFree > 2 * NUM_MENU_PENS &&
		!(CyberGfxBase && GetCyberMapAttr (MenScr->RastPort.BitMap, CYBRMATTR_ISCYBERGFX));

	for (i = 0; i < NUM_MENU_PENS; i++)
	{
		if ((Same = SameColour (i)) < i)
			MenuPens[i] = MenuPens[Same];
		else if (AtOnce && (MenuPens[i] = ObtainPen (cmap, -1, 0, 0, 0, PENF_EXCLUSIVE | PENF_NO_SETCOLOR)) != -1)
		{
			*Next++ = 1L << 16 | MenuPens[i];
			*Next++ = MenuColours[i][0];
			*Next++ = MenuColours[i][1];
			*Next++ = MenuColours[i][2];
		}
		else if ((MenuPens[i] = AllocateColour(cmap, MenuColours[i][0], MenuColours[i][1], MenuColours[i][2])) == -1)
		{
			/* The look can do without it, see ShadowPen(). */
			if (i == PEN_SHADOW)
				break;

			FreeMenuColours (cmap);
			return (FALSE);
		}
	}

	if (AtOnce)
	{
		*Next = 0;
		LoadRGB32 (&MenScr->ViewPort, Table);
	}

	return (TRUE);
}

/* Warum eine eigene Routine? Das Original im ROM macht weit mehr als es muß
 * und außerdem brauche ich weiter unten TxBaseline. Man könnte noch ein paar
 * Optimierungen einbauen, aber das ist leider recht knifflig.
 */
STATIC LONG
LocalPrintIText(struct RastPort *rp,struct IntuiText *itext,WORD left,WORD top)
{
	struct TextFont *font, *oldfont = rp->Font;
	LONG Baseline;
	UBYTE style;

	do
	{
		SetPens(rp,itext->FrontPen,itext->BackPen,itext->DrawMode);

		if(itext->ITextFont)
		{
			if(font = OpenFont(itext->ITextFont))
			{
				SetFont(rp,font);

				if(style = itext->ITextFont->ta_Style & 0x3F)
					SetSoftStyle(rp,style,0x3F);
			}
		}
		else
			font = NULL;

		Baseline = rp->TxBaseline;
		Move(rp,left + itext->LeftEdge,top + itext->TopEdge + Baseline);
		Text(rp,itext->IText,strlen(itext->IText));

		if(font)
		{
			SetFont(rp,oldfont);	/* never left on a closed font; also drops the soft style */
			CloseFont(font);
		}
	}
	while(itext = itext->NextText);

	return(Baseline);
}

#define PrintIText LocalPrintIText

STATIC VOID
LocalDrawImage(
	struct RastPort * rp,
	struct Image * image,
	LONG left,
	LONG top)
{
	if(image->Depth != -1)
	{
		LONG x,y;

		x = left + image->LeftEdge;
		y = top + image->TopEdge;

		if(image->NextImage == (struct Image *)IMAGE_MAGIC)// && (NOT V39 || (GetBitMapAttr(rp->BitMap,BMA_FLAGS) & BMF_INTERLEAVED) == 0))
		{
			SHOWMSG("has magic");
			SHOWVALUE(image->PlanePick);

			if(image->PlanePick != 0)
			{
				PLANEPTR mask;

				mask = (PLANEPTR)image[1].ImageData;
				if(mask != NULL)
				{
					struct BitMap bm;

					CreateBitMapFromImage(image,&bm);

#define MINTERM_B_EQUALS_C (ABC|ANBNC|NABC|NANBNC)

			    /* This is to work around a fat bug in BltMaskBitMapRastPort() under V39 and V40.
			     * If the source is interleaved, BltMaskBitMapRastPort() will work to the effect
			     * that the mask should be interleaved as well. Difficult for a single plane mask,
			     * isn't it? Fixing up the modulo might help, but then not every mask qualifies
			     * for that.
			     */
					if(V39 && ((GetBitMapAttr(rp->BitMap,BMA_FLAGS) & BMF_INTERLEAVED) != 0))
					{
						struct BitMap	maskbm;
						LONG				i;

				    	InitBitMap( &maskbm, 8, image->Width, image->Height );
						bm.Depth = 8;	/* missing planes read as 0, so planes above the glyph stay clear */

				    	for( i = 0; i < 8; i++ )
				    		maskbm.Planes[i] = mask;

			       	BltBitMapRastPort(&bm,0,0,rp,x,y,image->Width,image->Height,MINTERM_B_EQUALS_C);
			        	BltBitMapRastPort(&maskbm,0,0,rp,x,y,image->Width,image->Height,MINTERM_B_OR_C);
        				BltBitMapRastPort(&bm,0,0,rp,x,y,image->Width,image->Height,MINTERM_B_EQUALS_C);
					}
					else
					{
						BltMaskBitMapRastPort(&bm,0,0,rp,x,y,image->Width,image->Height,ABC|ABNC|ANBC,mask);
					}
				}
			}
		}
		else
		{
			/* An application may hide its check mark with an image
			   of no size. */
			if(image->Width <= 0 || image->Height <= 0)
				return;

			if(image->PlanePick == 0)
			{
				LONG pen,mode;

				pen		= GetFgPen(rp);
				mode	= GetDrawMode(rp);

				SetFgPen(rp,image->PlaneOnOff);
				SetDrawMode(rp,JAM1);

				RectFill(rp,x,y,x+image->Width-1,y+image->Height-1); // Stephan

				SetFgPen(rp,pen);
				SetDrawMode(rp,mode);
			}
			else
			{
				struct BitMap bm;

				CreateBitMapFromImage(image,&bm);

				BltBitMapRastPort(&bm,0,0,rp,x,y,image->Width,image->Height,MINTERM_COPY);
			}
		}
	}
	else
	{
		DrawImage(rp,image,left,top);
	}
}

/* The top edge of a glyph in the line of an entry. */
STATIC LONG
GlyphTop (LONG TopEdge, struct Image *Image, struct MenuItem *Item)
{
	/* Unter den Eintrag sollte das Zeichen aber auch nicht rutschen. */
	if(TopEdge > 0 && TopEdge + Image->Height > Item->Height)
	{
		if((TopEdge = Item->Height - Image->Height) < 0)
			TopEdge = 0;
	}

	return (TopEdge);
}

/* What AmigaOS 3.2 shows with a shortcut that wants Shift as well: an arrow,
   here as high as a capital letter, left of x. */
STATIC VOID
DrawShift (struct RastPort *rp, LONG x, LONG y, LONG Baseline, LONG Pen)
{
	LONG i, w, Half = Baseline / 2;

	SetFgPen (rp, Pen);
	x -= Half + 2;

	for (i = 0; i <= Baseline; i++)
	{
		w = i <= Half ? i : Half / 2;
		DrawLine (rp, x - w, y + i, x + w, y + i);
	}
}

enum { GL_AMIGA, GL_CHECK, GL_ARROW, GL_MX, GL_NOMX, NUM_GLYPHS };
enum { GS_NORMAL, GS_GHOSTED, GS_ACTIVE, NUM_STATES };

/* Glyphs in the colours of the menu, freed with it. */
STATIC struct Image *OwnGlyphs[NUM_GLYPHS][NUM_STATES];

/* What the multicolour look makes its glyphs from, plain and ghosted, and how
   many bitplanes they need. */
STATIC struct Image * CONST (*MCGlyph)[2];
STATIC LONG MCDepth;

/* Image is the glyph of the other looks. The multicolour look has one for each
   state of an entry and makes it when it is needed for the first time. */
STATIC struct Image *
StateGlyph (LONG Glyph, struct Image *Image, BOOL Ghosted, BOOL Highlighted)
{
	LONG State = Ghosted ? GS_GHOSTED : Highlighted ? GS_ACTIVE : GS_NORMAL;
	struct Image **Own = &OwnGlyphs[Glyph][State];
	BOOL Ok = TRUE;

	if (!LookMC)
		return (Image);

	if (!*Own)
		MakeRemappedImage (&Ok, Own, MCGlyph[Glyph][State == GS_GHOSTED], MCDepth, State == GS_ACTIVE ? DreiDActiveRemapArray : StdRemapArray);

	/* Without memory for it nothing is drawn. */
	return (*Own ? *Own : &NoCheckImage2Pl);
}

STATIC VOID
DrawMenuItem (struct RastPort *rp, struct MenuItem *Item, LONG x, LONG y, UWORD CmdOffs, BOOL GhostIt, BOOL Highlighted, WORD Left,WORD Width)
{
	struct IntuiText *Text;
	struct IntuiText MyText;
	struct Image MyImage;
	struct Image *Image;
	UWORD StartX, StartY;
	UWORD ZwWidth, NW;
	LONG z1;
	LONG KeyLeft = 0;	/* where the shortcut begins */
	LONG Baseline = rp->TxBaseline;	/* of the text, which can have a font of its own */
	BOOL DrawCheck, Ghosted;

	/* Der Rest wird später initialisiert, wenn man ihn brauchen sollte. */
	CommandText.TopEdge = 0;
	CommandText.ITextFont = &MenTextAttr;

	StartX = x + Item->LeftEdge;
	StartY = y + Item->TopEdge;

	Ghosted = (GhostIt || !(Item->Flags & ITEMENABLED));

	DrawCheck = ((Item->Flags & CHECKIT) && (!Item->SubItem) && (Item->Flags & HIGHNONE) != HIGHNONE);
	if (Item->Flags & ITEMTEXT)
	{
		if (Highlighted && (Item->Flags & HIGHFLAGS) == HIGHIMAGE)
			Text = (struct IntuiText *) Item->SelectFill;
		else
			Text = (struct IntuiText *) Item->ItemFill;

		ZwWidth = 0;

		while (Text)
		{
			if(Text->IText != NULL) /* Der Idiotentest... */
			{
				MyText = *Text;

				MyText.NextText = NULL;

				if (!LookMC || !MarkSubOn(StripPopUp) || strcmp (MyText.IText, "»") != 0)
				{
					if (LookMC && Ghosted)
					{
						MyText.DrawMode = JAM1;
						MyText.FrontPen = MenStdGrey2;

						PrintIText (rp, &MyText, StartX + 1, StartY + 1);

						MyText.FrontPen = MenStdGrey0;

						Baseline = PrintIText (rp, &MyText, StartX, StartY);
					}
					else
					{
						if (LookMC)
						{
							MyText.FrontPen = (Highlighted) ? MenHiCol : MenTextCol;
							MyText.DrawMode = JAM1;
						}
						else if (Look3D)
						{
							if (MyText.BackPen == MenTextCol || MyText.DrawMode == JAM1 || MyText.DrawMode == COMPLEMENT)
							{
								if (MyText.DrawMode == COMPLEMENT)
									MyText.DrawMode = JAM1;

								MyText.FrontPen = MenTextCol;
								MyText.BackPen = MenBackGround;
							}
							else if (MyText.DrawMode == JAM2 && (MyText.BackPen == MenBackGround || (V39 && MyText.BackPen == 2)))
							{
								MyText.DrawMode = JAM1;
							}
						}
						else
						{
							if (MyText.DrawMode == COMPLEMENT)
								MyText.DrawMode = JAM1;
						}

						Baseline = PrintIText (rp, &MyText, StartX, StartY);
					}

					CommandText.ITextFont = MyText.ITextFont;
					CommandText.TopEdge = MyText.TopEdge;

					/* A shortcut such as F1 is a second text. */
					if (Text != (struct IntuiText *) Item->ItemFill)
						KeyLeft = StartX + MyText.LeftEdge;

					/* Only the mark of a sub-menu asks for the end of the text. */
					if (Item->SubItem && (NW = IntuiTextLength (&MyText) + MyText.LeftEdge) > ZwWidth)
						ZwWidth = NW;
				}

			}

			/* Outside the IText test, or a node without text
			   would loop forever. */
			Text = Text->NextText;
		}
	}
	else
	{
		if (Highlighted && (Item->Flags & HIGHFLAGS) == HIGHIMAGE)
			Image = (struct Image *) Item->SelectFill;
		else
			Image = (struct Image *) Item->ItemFill;

		for ( ; Image ; Image = Image->NextImage)
		{
			BOOL Bar = Look3D && Image->PlanePick == 0 && Image->Height <= 2;

			CommandText.TopEdge = Image->TopEdge;

			if (Bar && LookMC)
			{
				/* Double borders do not veto the
				   full-width separator. */
				if(SeparatorGap(StripPopUp))
				{
					LONG Top;

					Top = StartY + Image->TopEdge;

					SetFgPen (rp, MenDarkEdge);
					DrawLine(rp,Left + 1,Top,Left + Width - 1,Top);

					SetFgPen (rp, MenLightEdge);
					DrawLine(rp,Left,Top + 1,Left + Width - 2,Top + 1);

					SetFgPen (rp, MenSectGrey);
					WritePixel (rp,Left,Top);
					WritePixel (rp,Left + Width - 1,Top + 1);
				}
				else
				{
					SetFgPen (rp, MenSeparatorGrey0);
					DrawLine(rp,StartX + Image->LeftEdge, StartY + Image->TopEdge,
						StartX + Image->LeftEdge + Image->Width - 2, StartY + Image->TopEdge);
					WritePixel(rp,StartX + Image->LeftEdge, StartY + Image->TopEdge + 1);

					SetFgPen (rp, MenSeparatorGrey2);
					DrawLine (rp, StartX + Image->LeftEdge + 1, StartY + Image->TopEdge + 1,
						StartX + Image->LeftEdge + Image->Width - 1, StartY + Image->TopEdge + 1);
					WritePixel(rp,StartX + Image->LeftEdge + Image->Width - 1, StartY + Image->TopEdge);
				}
			}
			else if (Image->Depth == -1)
			{
				/* Never a copy: a BOOPSI image has its class in front
				   of it. The images behind it are drawn with it. */
				DrawImage (rp, Image, StartX, StartY);
				break;
			}
			else
			{
				MyImage = *Image;
				MyImage.NextImage = NULL;

				if (Bar && MyImage.PlaneOnOff == MenBackGround)
					MyImage.PlaneOnOff = MenTextCol;

				DrawImage (rp, &MyImage, StartX, StartY);
			}
		}
		ZwWidth = 0;
	}

	if (DrawCheck)
	{
		struct Image *WhichImage;

		/* The same image: a check mark of the application's own, which
		   stands for the radio buttons as well, or the system's. */
		if (Item->MutualExclude == 0 || MXImage == CheckImage)
			WhichImage = (Item->Flags & CHECKED) ? StateGlyph (GL_CHECK, CheckImage, Ghosted, Highlighted) : &NoCheckImage2Pl;
		else if (Item->Flags & CHECKED)
			WhichImage = StateGlyph (GL_MX, MXImage, Ghosted, Highlighted);
		else
			WhichImage = StateGlyph (GL_NOMX, NoMXImage, Ghosted, Highlighted);

		/* Das Checkmark-Zeichen wird an der Oberkante der Textzeile
		 * ausgerichtet.
		 */
		LocalDrawImage (rp, WhichImage, StartX, StartY + GlyphTop (CommandText.TopEdge, WhichImage, Item));
	}

	z1 = StartX + Item->Width;

	if (Item->Flags & COMMSEQ)
	{
		struct Image *WhichImage;
		LONG TopEdge;
		LONG BaseOffset;

		CommText[0] = Item->Command;

		CommText[1] = 0;

		WhichImage = StateGlyph (GL_AMIGA, CommandImage, Ghosted, Highlighted);

		CommandText.FrontPen = MenTextCol;
		CommandText.BackPen = MenBackGround;
		CommandText.DrawMode = JAM2;

		if (LookMC)
		{
			CommandText.DrawMode = JAM1;

			if (Ghosted)
			{
				CommandText.FrontPen = MenStdGrey2;
				PrintIText (rp, &CommandText, z1 - CmdOffs + 1, StartY + 1);

				CommandText.FrontPen = MenStdGrey0;
			}
			else
				CommandText.FrontPen = (Highlighted) ? MenHiCol : MenTextCol;
		}

		PrintIText (rp, &CommandText, z1 - CmdOffs, StartY);

		/* Das Amiga-Zeichen wird an der Grundlinie des Zeichensatzes
		 * ausgerichtet.
		 */

		BaseOffset = Baseline - (WhichImage->Height - 1);

		if(!LookMC)
		{
			if(BaseOffset < 0)
				BaseOffset = 0;
		}

		if((TopEdge = CommandText.TopEdge + BaseOffset) < 0)
			TopEdge = 0;

		KeyLeft = z1 - WhichImage->Width - CmdOffs - 2;

		LocalDrawImage (rp, WhichImage, KeyLeft, StartY + GlyphTop (TopEdge, WhichImage, Item));
	}
	/* From V47 on GadTools draws no mark of its own, it only asks for one. */
	else if (Item->SubItem && (MarkSubOn (StripPopUp) || (Item->Flags & SUBMENU)))
	{
		if (ZwWidth < Item->Width - SubArrowImage->Width - 5)
		{
			struct Image *WhichImage;
			LONG TopEdge;

			WhichImage = StateGlyph (GL_ARROW, SubArrowImage, Ghosted, Highlighted);

			/* Der Pfeil wird an der Grundlinie des Zeichensatzes
			 * ausgerichtet.
			 */
			if((TopEdge = CommandText.TopEdge + Baseline - WhichImage->Height) < 0)
				TopEdge = 0;

			LocalDrawImage (rp, WhichImage, z1 - WhichImage->Width - 3, StartY + GlyphTop (TopEdge, WhichImage, Item));
		}
	}

	if ((Item->Flags & MIF_SHIFTCOMMSEQ) && KeyLeft - Baseline - 2 >= StartX)
	{
		LONG Top = StartY + CommandText.TopEdge;

		if (LookMC && Ghosted)
			DrawShift (rp, KeyLeft + 1, Top + 1, Baseline, MenStdGrey2);

		DrawShift (rp, KeyLeft, Top, Baseline, !LookMC ? MenTextCol : Ghosted ? MenStdGrey0 : Highlighted ? MenHiCol : MenTextCol);
	}

	if (!LookMC && Ghosted)
		GhostRect (rp, StartX, StartY, Item->Width, Item->Height);
}

/* What can be seen of an entry; FALSE: nothing. Sub, here and below: the
   sub-item box instead of the item box. */
STATIC BOOL
GetItemContCoor (struct MenuItem *Item, BOOL Sub, LONG * t, LONG * l, LONG * w, LONG * h)
{
	LONG Right, Bottom;

	*t = Item->TopEdge + (Sub ? SubBoxTopOffs : BoxTopOffs);
	*l = Item->LeftEdge + (Sub ? SubBoxLeftOffs : BoxLeftOffs);
	*h = Item->Height;
	*w = Item->Width;

	/* Not the frame of the box. */
	Right = (Sub ? SubBoxWidth : BoxWidth) - *l - BoxLeftBorder + 1;
	Bottom = (Sub ? SubBoxHeight : BoxHeight) - *t - BoxTopBorder + 1;

	if (*t < 0 || *l < 0 || Right <= 0 || Bottom <= 0)
		return (FALSE);

	if (*w > Right || *h > Bottom)
	{
		/* See MeasureBox. */
		if (!V39)
			return (FALSE);

		*w = min (*w, Right);
		*h = min (*h, Bottom);
	}

	(*t) += Sub ? SubBoxDrawTop : BoxDrawTop;
	(*l) += Sub ? SubBoxDrawLeft : BoxDrawLeft;

	return (TRUE);
}

STATIC VOID
DrawBoxItem (struct MenuItem *Item, BOOL Sub, BOOL Highlighted)
{
	if (Sub)
		DrawMenuItem (SubBoxDrawRPort, Item, SubBoxDrawLeft + SubBoxLeftOffs, SubBoxDrawTop + SubBoxTopOffs, SubBoxCmdOffs, SubBoxGhosted, Highlighted, SubBoxDrawLeft, SubBoxWidth);
	else
		DrawMenuItem (BoxDrawRPort, Item, BoxDrawLeft + BoxLeftOffs, BoxDrawTop + BoxTopOffs, BoxCmdOffs, BoxGhosted, Highlighted, BoxDrawLeft, BoxWidth);
}

/* Draws an entry again, not highlighted, on a clean background. */
VOID
RedrawItem (struct MenuItem *Item, BOOL Sub)
{
	LONG t, l, h, w;

	if (GetItemContCoor (Item, Sub, &t, &l, &w, &h))
	{
		HiRect (Sub ? SubBoxDrawRPort : BoxDrawRPort, l, t, w, h, FALSE, Sub ? SubBoxBackground : BoxBackground);
		DrawBoxItem (Item, Sub, FALSE);
	}
}

BOOL
DrawHiItem (struct MenuItem *Item, BOOL Sub)
{
	struct RastPort *RPort = Sub ? SubBoxDrawRPort : BoxDrawRPort;
	LONG t, l, h, w;
	UWORD HiFlags;
	BOOL Enabled;

	D(("%s",__FUNC__));

	if (!GetItemContCoor (Item, Sub, &t, &l, &w, &h))
		return (FALSE);

	if (MenuMode == MODE_KEYBOARD)
	{
		if (Sub)
			CheckDispClipVisible (l + (SubBoxLeft - SubBoxDrawLeft), t + (SubBoxTop - SubBoxDrawTop), w, h);
		else
			CheckDispClipVisible (l + (BoxLeft - BoxDrawLeft), t + (BoxTop - BoxDrawTop), w, h);
	}

	HiFlags = Item->Flags & HIGHFLAGS;
	Enabled = (Item->Flags & ITEMENABLED) && !(Sub ? SubBoxGhosted : BoxGhosted);

	if (HiFlags == HIGHNONE || (!Enabled && !KeyboardMenu))
		return (TRUE);

	if (Look3D)
	{
		if (Enabled)
		{
			if (LookMC)
				HiRect (RPort, l, t, w, h, TRUE, Sub ? SubBoxBackground : BoxBackground);

			if (LookMC || HiFlags == HIGHIMAGE)
				DrawBoxItem (Item, Sub, TRUE);
			else
				CompRect (RPort, l, t, w, h);
		}

		if (DrawFramesOn (StripPopUp))
			Draw3DRect (RPort, l, t, w, h, DblBorder, FALSE);

		if (!Enabled && !LookMC)
			GhostRect (RPort, l, t, w, h);
	}
	else if (HiFlags == HIGHIMAGE)
		DrawBoxItem (Item, Sub, TRUE);
	else
	{
		if (HiFlags == HIGHBOX)
			CompRect (RPort, l - BoxLeftBorder + 1, t - 2, w + 2 * BoxLeftBorder - 2, h + 4);

		CompRect (RPort, l, t, w, h);
	}

	return (TRUE);
}

/* Takes the highlighting of DrawHiItem back. */
VOID
DrawNormItem (struct MenuItem *Item, BOOL Sub)
{
	LONG t, l, h, w;
	UWORD HiFlags;
	BOOL Enabled;

	D(("%s",__FUNC__));

	HiFlags = Item->Flags & HIGHFLAGS;
	Enabled = (Item->Flags & ITEMENABLED) && !(Sub ? SubBoxGhosted : BoxGhosted);

	if (HiFlags == HIGHNONE || (!Enabled && !KeyboardMenu))
		return;

	if (!Look3D && HiFlags == HIGHBOX && GetItemContCoor (Item, Sub, &t, &l, &w, &h))
		CompRect (Sub ? SubBoxDrawRPort : BoxDrawRPort, l - BoxLeftBorder + 1, t - 2, w + 2 * BoxLeftBorder - 2, h + 4);

	/* Anti-aliased text drawn over itself would get bolder. */
	RedrawItem (Item, Sub);
}

VOID
CleanUpMenuSubBox (VOID)
{
	ENTER();

	if (AktItemRmb)
	{
		if (AktSubItem)
		{
			AktItemRmb->AktSubItemNum = SubItemNum;
			AktItemRmb->AktSubItem = AktSubItem;
		}
		AktItemRmb = NULL;
	}

	if (MenuSubBoxSwapped)
	{
		if (AktPrefs.mmp_NonBlocking)
		{
			CloseCommonWindow (2, &SubBoxWin, &SubBoxBackground);
		}
		else
		{
			SwapRPortClipRect (&ScrRPort, SubBoxCRect);
			FreeVecPooled (SubBoxCRect);
			SubBoxCRect = NULL;
		}

		MenuSubBoxSwapped = NULL;
	}

	if (SubBoxRPort)
	{
		FreeRPort (SubBoxBitMap, SubBoxLayerInfo, SubBoxLayer, &SubBoxBackground);
		SubBoxRPort = NULL;
	}

	if (AktItem)
		AktItem->Flags &= ~ISDRAWN;
	AktSubItem = NULL;
	SubItemNum = NOSUB;

	LEAVE();
}

STATIC VOID
DrawMenuSubBoxContents (struct MenuItem *Item, struct RastPort *RPort, UWORD Left, UWORD Top)
{
	struct MenuItem *ZwItem;

	FillBackground(RPort, Left, Top, Left + SubBoxWidth - 1, Top + SubBoxHeight - 1,SubBoxBackground);

	SetFont (RPort, MenFont);
	DrawSmooth3DRect (RPort, Left, Top, SubBoxWidth, SubBoxHeight);

	SubBoxGhosted = BoxGhosted || !(Item->Flags & ITEMENABLED);

	ZwItem = SubBoxItems;
	while (ZwItem)
	{
		DrawMenuItem (RPort, ZwItem, SubBoxLeftOffs + Left, SubBoxTopOffs + Top, SubBoxCmdOffs, SubBoxGhosted, FALSE, 0, SubBoxWidth);
		ZwItem = ZwItem->NextItem;
	}
}

VOID
DrawMenuSubBox (struct MenuItem *Item, BOOL ActivateItem)
{
	LONG ZwLeft, ZwTop;
	struct ItemRmb *LookItemRmb;
	LONG ItemY1;
	struct MenuItem *ZwItem;

	SubNotDrawn = FALSE;

	MenuSubBoxSwapped = FALSE;

	Item->Flags |= ISDRAWN;

	/* AktMenRmb: NULL when the application took the menu out of its strip. */
	if (!(SubBoxItems = Item->SubItem) || !AktMenRmb)
		return;

	ObtainSemaphore (RememberSemaphore);

	LookItemRmb = AktMenRmb->FirstItem;
	AktItemRmb = NULL;
	while (LookItemRmb && AktItemRmb == NULL)
	{
		if (LookItemRmb->Item == Item)
			AktItemRmb = LookItemRmb;
		LookItemRmb = LookItemRmb->NextItem;
	}

	ReleaseSemaphore (RememberSemaphore);

	if (AktItemRmb == NULL)
	{
		if (!UpdateRemember (MenWin) || !AktItemRmb)
		{
			DisplayBeep (NULL);
			return;
		}
	}

	MeasureBox (&AktItemRmb->Size, SubBoxItems);

	SubBoxHeight = AktItemRmb->Size.Height;
	SubBoxWidth = AktItemRmb->Size.Width;
	SubBoxCmdOffs = AktItemRmb->Size.CmdOffs;

	SubBoxTopOffs = AktItemRmb->Size.TopOffs;
	SubBoxLeftOffs = AktItemRmb->Size.LeftOffs;

	if (!Look3D)
	{
		SubBoxWidth -= 2;
		SubBoxHeight -= 2;
		SubBoxLeftOffs -= 1;
		SubBoxTopOffs -= 1;
	}

	/* See DrawMenuBox. */
	if (SubBoxHeight == 0 || SubBoxWidth == 0)
		return;

	if (CenterOn(StripPopUp))
	{
		ItemY1 = Item->TopEdge + BoxTop + BoxTopOffs;
		ZwItem = AktItemRmb->AktSubItem;
		if (ZwItem)
			ZwTop = ItemY1 + Item->Height / 2 - (ZwItem->TopEdge + ZwItem->Height / 2) - SubBoxTopOffs;
		else
			ZwTop = ItemY1 + Item->Height / 2 - SubBoxHeight / 2;

		SubBoxTop = (ZwTop >= 0) ? ZwTop : 0;
	}
	else
		SubBoxTop = BoxTop + StripTopOffs - 1 + Item->TopEdge + BoxTopOffs - BoxTopBorder + AktItemRmb->Size.ZwTop;

	ZwLeft = BoxLeft + Item->LeftEdge + BoxLeftOffs - BoxLeftBorder + AktItemRmb->Size.ZwLeft;

	if (ZwLeft + SubBoxWidth > MenScr->Width - 1)
	{
		ZwLeft = AktItem->LeftEdge + BoxLeft - SubBoxWidth + BoxLeftOffs + LEFT_OVERLAP;
		SubBoxLeft = (ZwLeft >= 0) ? ZwLeft : 0;
	}
	else if (ZwLeft < 0)
	{
		ZwLeft = AktItem->LeftEdge + AktItem->Width + BoxLeft + BoxLeftOffs - LEFT_OVERLAP;
		SubBoxLeft = (ZwLeft + SubBoxWidth <= MenScr->Width - 1) ? ZwLeft : MenScr->Width - 1 - SubBoxWidth;
	}
	else
		SubBoxLeft = ZwLeft;


	if (SubBoxTop + SubBoxHeight > MenScr->Height - 1)
		SubBoxTop = MenScr->Height - SubBoxHeight;

	/* Items with a negative TopEdge. */
	if (SubBoxTop < 0)
		SubBoxTop = 0;

	if (SubBoxLeft < 0)
		SubBoxLeft = 0;

	if (SubBoxHeight > MenScr->Height || SubBoxLeft + SubBoxWidth > MenScr->Width)
		return;

	if (AktPrefs.mmp_NonBlocking)
	{
		if(CANNOT OpenCommonWindow(SubBoxLeft,SubBoxTop,SubBoxWidth,SubBoxHeight,2,&SubBoxWin,&SubBoxBackground))
		{
			CleanUpMenuSubBox ();
			return;
		}

		SubBoxDrawRPort = SubBoxWin->RPort;
		SubBoxDrawLeft = 0;
		SubBoxDrawTop = 0;

		DrawMenuSubBoxContents (Item, SubBoxDrawRPort, SubBoxDrawLeft, SubBoxDrawTop);
	}
	else
	{
		if (!InstallRPort (SubBoxLeft, SubBoxTop, SubBoxWidth, SubBoxHeight, &SubBoxRPort, &SubBoxBitMap, &SubBoxLayerInfo, &SubBoxLayer, &SubBoxCRect,
											&SubBoxBackground, 2))
		{
			CleanUpMenuSubBox ();
			return;
		}

		if(SubBoxBackground != NULL)
		{
			SubBoxBackground->bgc_Left = 0;
			SubBoxBackground->bgc_Top = 0;
		}

		DrawMenuSubBoxContents (Item, SubBoxRPort, 0, 0);

		SwapRPortClipRect (&ScrRPort, SubBoxCRect);
		SubBoxDrawRPort = &ScrRPort;
		SubBoxDrawLeft = SubBoxLeft;
		SubBoxDrawTop = SubBoxTop;

		if(SubBoxBackground != NULL)
		{
			SubBoxBackground->bgc_Left = SubBoxDrawLeft;
			SubBoxBackground->bgc_Top = SubBoxDrawTop;
		}
	}

	SetFont (SubBoxDrawRPort, MenFont);
	SetPens (SubBoxDrawRPort, MenTextCol, 0, JAM1);

	MenuSubBoxSwapped = TRUE;

	AktSubItem = NULL;


	if (ActivateItem)
	{
		if (MenuMode == MODE_KEYBOARD)
		{
			if (AktItemRmb->AktSubItem != NULL)
				ChangeAktSubItem (AktItemRmb->AktSubItem, AktItemRmb->AktSubItemNum);
			else
				SelectNextItem (-1, TRUE);
		}
		else if (MenuMode != MODE_SELECT || SelectSpecial)
			LookMouse (TRUE);
	}
}

VOID
CleanUpMenuBox (VOID)
{
	if (AktMenRmb)
	{
		if (AktItem)
		{
			AktMenRmb->AktItemNum = ItemNum;
			AktMenRmb->AktItem = AktItem;
		}
		AktMenRmb = NULL;
	}

	if (MenuBoxSwapped)
	{
		if (AktPrefs.mmp_NonBlocking)
		{
			CloseCommonWindow (1, &BoxWin, &BoxBackground);
		}
		else
		{
			SwapRPortClipRect (&ScrRPort, BoxCRect);
			FreeVecPooled (BoxCRect);
			BoxCRect = NULL;
		}
		MenuBoxSwapped = NULL;
	}

	if (BoxRPort)
	{
		FreeRPort (BoxBitMap, BoxLayerInfo, BoxLayer, &BoxBackground);
		BoxRPort = NULL;
	}

	if (AktMenu)
		AktMenu->Flags &= ~MIDRAWN;
	AktItem = NULL;
	ItemNum = NOITEM;
}

STATIC VOID
DrawMenuBoxContents (struct RastPort *RPort, UWORD Left, UWORD Top)
{
	struct MenuItem *ZwItem;

	FillBackground(RPort, Left, Top, Left + BoxWidth - 1, Top + BoxHeight - 1,BoxBackground);

	SetFont (RPort, MenFont);
	DrawSmooth3DRect (RPort, Left, Top, BoxWidth, BoxHeight);

	SetPens (RPort, MenBackGround, 0, JAM1);

	ZwItem = BoxItems;
	while (ZwItem)
	{
		DrawMenuItem (RPort, ZwItem, BoxLeftOffs + Left, BoxTopOffs + Top, BoxCmdOffs, BoxGhosted, FALSE, 0, BoxWidth);
		ZwItem = ZwItem->NextItem;
	}
}

VOID
DrawMenuBox (struct Menu *Menu, BOOL ActivateItem)
{
	LONG ZwLeft, ZwTop;
	struct MenuRmb *LookMenRmb;
	LONG MenuY1;
	struct MenuItem *ZwItem;

	MenuNotDrawn = FALSE;

	MenuBoxSwapped = FALSE;

	BoxItems = Menu->FirstItem;

	Menu->Flags |= MIDRAWN;

	ObtainSemaphore (RememberSemaphore);

	LookMenRmb = AktMenuRemember->FirstMenu;
	AktMenRmb = NULL;
	while (LookMenRmb != NULL && AktMenRmb == NULL)
	{
		if (LookMenRmb->Menu == Menu)
			AktMenRmb = LookMenRmb;
		LookMenRmb = LookMenRmb->NextMenu;
	}

	ReleaseSemaphore (RememberSemaphore);

	if (AktMenRmb == NULL)
	{
		if (!UpdateRemember (MenWin))
		{
			DisplayBeep (NULL);
			return;
		}
	}

	MeasureBox (&AktMenRmb->Size, BoxItems);

	BoxHeight = AktMenRmb->Size.Height;
	BoxWidth = AktMenRmb->Size.Width;
	BoxCmdOffs = AktMenRmb->Size.CmdOffs;

	BoxLeftBorder = AktMenRmb->Size.LeftBorder;
	BoxTopBorder = AktMenRmb->Size.TopBorder;

	BoxTopOffs = AktMenRmb->Size.TopOffs;
	BoxLeftOffs = AktMenRmb->Size.LeftOffs;

	if (!Look3D)
	{
		BoxWidth -= 2;
		BoxHeight -= 2;
		BoxLeftOffs -= 1;
		BoxTopOffs -= 1;
	}

	/* A size below 0 wraps to a huge UWORD, which the check below stops. */
	if (BoxHeight == 0 || BoxWidth == 0)
		return;

	if (!StripPopUp)
	{
		if (Menu->Width > BoxWidth)
			BoxWidth = Menu->Width;

		BoxTop = StripMinHeight + StripTopOffs - 1 + AktMenRmb->Size.ZwTop;
		if (LookMC)
			BoxTop += 2;

		ZwLeft = Menu->LeftEdge + AktMenRmb->Size.ZwLeft;

		if (ZwLeft + BoxWidth > MenScr->Width - 1)
			BoxLeft = MenScr->Width - BoxWidth;
		else if (ZwLeft < 0)
			BoxLeft = 0;
		else
			BoxLeft = ZwLeft;

	}
	else
	{
		MenuY1 = MenuNum * (MenFont->tf_YSize + STRIP_YDIST) + StripTop + StripTopOffs;

		if (CenterOn(TRUE))
		{
			ZwItem = AktMenRmb->AktItem;
			if (ZwItem)
				ZwTop = MenuY1 + StripMinHeight / 2 - (ZwItem->TopEdge + ZwItem->Height / 2) - BoxTopOffs;
			else
				ZwTop = MenuY1 + StripMinHeight / 2 - BoxHeight / 2;
			BoxTop = (ZwTop >= 0) ? ZwTop : 0;
		}
		else
			BoxTop = MenuY1 - 3;

		ZwLeft = StripLeft + StripMinWidth - 5;

		if (ZwLeft + BoxWidth > MenScr->Width - 1)
		{
			ZwLeft = StripLeft - BoxWidth + StripLeftOffs + LEFT_OVERLAP;
			BoxLeft = (ZwLeft >= 0) ? ZwLeft : 0;
		}
		else if (ZwLeft < 0)
			BoxLeft = 0;
		else
			BoxLeft = ZwLeft;
	}

	if (BoxTop + BoxHeight > MenScr->Height - 1)
		BoxTop = MenScr->Height - BoxHeight;

	/* See DrawMenuSubBox. */
	if (BoxTop < 0)
		BoxTop = 0;

	if (BoxWidth > MenScr->Width || BoxHeight > MenScr->Height)
		return;

	BoxGhosted = !(Menu->Flags & MENUENABLED);

	if (AktPrefs.mmp_NonBlocking)
	{
		if(CANNOT OpenCommonWindow(BoxLeft,BoxTop,BoxWidth,BoxHeight,1,&BoxWin,&BoxBackground))
		{
			CleanUpMenuBox ();
			return;
		}

		BoxDrawRPort = BoxWin->RPort;
		BoxDrawLeft = 0;
		BoxDrawTop = 0;

		DrawMenuBoxContents (BoxDrawRPort, BoxDrawLeft, BoxDrawTop);
	}
	else
	{
		if (!InstallRPort (BoxLeft, BoxTop, BoxWidth, BoxHeight, &BoxRPort, &BoxBitMap, &BoxLayerInfo, &BoxLayer, &BoxCRect,
											&BoxBackground, 1))
		{
			CleanUpMenuBox ();
			return;
		}

		if(BoxBackground != NULL)
		{
			BoxBackground->bgc_Left = 0;
			BoxBackground->bgc_Top = 0;
		}

		DrawMenuBoxContents (BoxRPort, 0, 0);

		SwapRPortClipRect (&ScrRPort, BoxCRect);
		BoxDrawRPort = &ScrRPort;
		BoxDrawLeft = BoxLeft;
		BoxDrawTop = BoxTop;

		if(BoxBackground != NULL)
		{
			BoxBackground->bgc_Left = BoxDrawLeft;
			BoxBackground->bgc_Top = BoxDrawTop;
		}
	}

	SetFont (BoxDrawRPort, MenFont);
	SetPens (BoxDrawRPort, MenTextCol, 0, JAM1);

	MenuBoxSwapped = TRUE;

	AktItem = NULL;

	if (ActivateItem)
	{
		if (MenuMode == MODE_KEYBOARD)
		{
			if (AktMenRmb->AktItem != NULL)
				ChangeAktItem (AktMenRmb->AktItem, AktMenRmb->AktItemNum);
			else
				SelectNextItem (-1, FALSE);
		}
		else if (MenuMode != MODE_SELECT || SelectSpecial)
			LookMouse (TRUE);
	}
}

STATIC VOID
GetMenuContCoor (struct Menu * Menu, LONG * t, LONG * l, LONG * w, LONG * h)
{
	struct Menu *ZwMen;

	if (!StripPopUp)
	{
		*t = StripTopOffs;	/* Menu->TopEdge does not count, as in Intuition. */
		*l = Menu->LeftEdge + StripLeftOffs;
		*h = StripMinHeight;
		*w = Menu->Width;
	}
	else
	{
		*t = StripTopOffs;
		ZwMen = MenStrip;
		while (ZwMen && ZwMen != Menu)
		{
			(*t) += MenFont->tf_YSize + STRIP_YDIST;
			ZwMen = ZwMen->NextMenu;
		}
		*l = StripLeftOffs;
		*h = (*t + StripMinHeight <= StripHeight) ? StripMinHeight : StripHeight - *t;
		*w = (*l + StripMinWidth <= StripWidth) ? StripMinWidth : StripWidth - *l;
	}
	if (*t < 0)
		*t = 0;
	if (*l < 0)
		*l = 0;
	/* Drawn are h + 1 rows. */
	if (*t + *h >= StripHeight)
		*h = StripHeight - 1 - *t;
	if (*l + *w > StripWidth)
		*w = StripWidth - *l;
}

/* A title in Pen, the one of a disabled menu engraved in the multicolour
   look. */
STATIC VOID
DrawTitle (struct RastPort *RPort, LONG X, LONG Y, struct Menu *Menu, LONG Pen)
{
	if (LookMC && !(Menu->Flags & MENUENABLED))
	{
		SetFgPen (RPort, MenStdGrey2);
		PlaceText (RPort, X + 1, Y + 1, Menu->MenuName);

		Pen = MenStdGrey0;
	}

	SetFgPen (RPort, Pen);
	PlaceText (RPort, X, Y, Menu->MenuName);
}

VOID
DrawHiMenu (struct Menu * Menu)
{
	LONG t, l, h, w, offset;

	D(("%s",__FUNC__));

	GetMenuContCoor (Menu, &t, &l, &w, &h);

	/* Neu in 2.22: In LoRes werden die Menütitel korrekt positioniert. */
	if (!ScrHiRes && !StripPopUp)
		offset = 2;
	else
		offset = 4;

	t += StripDrawTop;
	l += StripDrawLeft;
	if (MenuMode == MODE_KEYBOARD)
		CheckDispClipVisible (l + (StripLeft - StripDrawLeft), t + (StripTop - StripDrawTop), w, h);

	if(!(Menu->Flags & MENUENABLED) && !KeyboardMenu)
	{
		D(("->abort"));
		return;
	}

	if (LookMC)
	{
		SetFont (StripDrawRPort, MenFont);
		SetDrawMode (StripDrawRPort, JAM1);

		HiRect (StripDrawRPort, l, t, StripPopUp ? w : w - 1, h + 1, (Menu->Flags & MENUENABLED) != 0, StripBackground);
		DrawTitle (StripDrawRPort, l + offset, t + 1 + StripDrawRPort->TxBaseline, Menu, MenHiCol);

		if (StripPopUp)
		{
			if(DrawFramesOn(StripPopUp))
				Draw3DRect (StripDrawRPort, l, t, w, h + 1, DblBorderOn(StripPopUp), FALSE);
		}
		else
		{
			Draw3DRect (StripDrawRPort, l, t, w - 1, h + 1, TRUE, FALSE);
			SetFgPen (StripDrawRPort, MenStdGrey0);

			SetDrawMode (StripDrawRPort, JAM1);

			DrawLine (StripDrawRPort, l + w - 1, t + 1,
								l + w - 1, t + h - 1);
		}
	}
	else if (Look3D)
	{
		if (Menu->Flags & MENUENABLED)
			CompRect (StripDrawRPort, l, t, w, h);
		if(!StripPopUp || DrawFramesOn(StripPopUp))
			Draw3DRect (StripDrawRPort, l, t, w, h, (DblBorderOn(StripPopUp) || (!StripPopUp)), FALSE);
		if (!(Menu->Flags & MENUENABLED))
			GhostRect (StripDrawRPort, l, t, w, h);
	}
	else
	{
		if (Menu->Flags & MENUENABLED)
			CompRect (StripDrawRPort, l, t, w, h);
	}
}

STATIC VOID
GhostMenu (struct Menu * Menu, struct RastPort * RPort, UWORD Left, UWORD Top)
{
	LONG t, l, h, w;

	GetMenuContCoor (Menu, &t, &l, &w, &h);
	GhostRect (RPort, Left + l, Top + t, w, h);
}

STATIC VOID
DrawNormMenu (struct Menu *Menu)
{
	LONG t, l, h, w, offset;

	D(("%s",__FUNC__));

	GetMenuContCoor (Menu, &t, &l, &w, &h);
	if (t < StripHeight && l < StripWidth)
	{
		/* Neu in 2.22: In LoRes werden die Menütitel korrekt positioniert. */
		if (!ScrHiRes && !StripPopUp)
			offset = 2;
		else
			offset = 4;

		t += StripDrawTop;
		l += StripDrawLeft;

		if(!(Menu->Flags & MENUENABLED) && !KeyboardMenu)
		{
			D(("->abort"));
			return;
		}

		if (LookMC)
		{
			SetFont (StripDrawRPort, MenFont);
			HiRect (StripDrawRPort, l, t, w, h + 1, FALSE, StripBackground);
			SetDrawMode (StripDrawRPort, JAM1);

			DrawTitle (StripDrawRPort, l + offset, t + 1 + StripDrawRPort->TxBaseline, Menu, MenTextCol);

			if (!StripPopUp && w > 0)
			{
				SetFgPen (StripDrawRPort, MenDarkEdge);

				RectFill (StripDrawRPort, l, t + h, l + w - 1, t + h);
				SetFgPen (StripDrawRPort, MenLightEdge);

				RectFill (StripDrawRPort, l, t, l + w - 1, t);
			}
		}
		else if (Look3D)
		{
			if (StripPopUp)
			{
				if (Menu->Flags & MENUENABLED)
					CompRect (StripDrawRPort, l, t, w, h);
				DrawNormRect (StripDrawRPort, l, t, w, h);
			}
			else
			{
				HiRect (StripDrawRPort, l, t, w, h, FALSE, StripBackground);
				SetFgPen (StripDrawRPort, MenTextCol);

				SetFont (StripDrawRPort, MenFont);

				PlaceText (StripDrawRPort, Menu->LeftEdge + StripLeftOffs + offset, StripTopOffs + 1 + StripDrawRPort->TxBaseline, Menu->MenuName);

				if (!(Menu->Flags & MENUENABLED))
					GhostRect (StripDrawRPort, l, t, w, h);
			}
		}
		else
		{
			if (Menu->Flags & MENUENABLED)
				CompRect (StripDrawRPort, l, t, w, h);
		}
	}
}

VOID
CleanUpMenuStrip (VOID)
{
	LONG i, State;

	ENTER();

	if (AktMenuRemember)
	{
		if (AktMenu)
		{
			AktMenuRemember->AktMenuNum = MenuNum;
			AktMenuRemember->AktMenu = AktMenu;
		}
		AktMenuRemember = NULL;
	}

	for (i = 0; i < NUM_GLYPHS; i++)
	{
		for (State = 0; State < NUM_STATES; State++)
		{
			FreeRemappedImage (OwnGlyphs[i][State]);
			OwnGlyphs[i][State] = NULL;
		}
	}

	if (MenuStripSwapped)
	{
		if (AktPrefs.mmp_NonBlocking)
		{
			CloseCommonWindow (0, &StripWin, &StripBackground);
		}
		else
		{
			SwapRPortClipRect (&ScrRPort, StripCRect);
			FreeVecPooled (StripCRect);
			StripCRect = NULL;
		}
		MenuStripSwapped = FALSE;
	}

	if (StripRPort)
	{
		FreeRPort (StripBitMap, StripLayerInfo, StripLayer, &StripBackground);
		StripRPort = NULL;
	}

	/* Not before the menu is gone: a free pen can get another colour. */
	FreeMenuColours (MenScr->ViewPort.ColorMap);

	if (ScrLayer)
		DeleteLayer (NULL, ScrLayer);
	if (ScrLayerInfo)
		DisposeLayerInfo (ScrLayerInfo);
	ScrLayer = NULL;
	ScrLayerInfo = NULL;

	AktMenu = NULL;

	if (MenOpenedFont)
	{
		CloseFont (MenOpenedFont);
		MenOpenedFont = NULL;
	}

	/* VacatedWindows stays: the CTRL toggle closes and re-opens
	   everything inside one input event. DoIntuiMenu flushes it. */

	LEAVE();
}

STATIC VOID
ChangeAktSubItem (struct MenuItem *NewItem, UWORD NewSubItemNum)
{
	if (AktSubItem)
	{
		DrawNormItem (AktSubItem, TRUE);
		AktSubItem->Flags &= ~HIGHITEM;
		AktSubItem = NULL;
		SubItemNum = NOSUB;
	}

	if (NewItem)
	{
		SubItemNum = NewSubItemNum;

		if (DrawHiItem (AktSubItem = NewItem, TRUE))
			AktSubItem->Flags |= HIGHITEM;
		else
		{
			SubItemNum = NOSUB;
			AktSubItem = NULL;
		}
	}
}

STATIC VOID
ChangeAktItem (struct MenuItem *NewItem, UWORD NewItemNum)
{
	if (AktItem)
	{
		if (!AktPrefs.mmp_NonBlocking)
			CleanUpMenuSubBox ();

		DrawNormItem (AktItem, FALSE);
		AktItem->Flags &= ~HIGHITEM;
		AktItem = NULL;
		ItemNum = NOITEM;

		CleanUpMenuSubBox ();
	}

	if (NewItem)
	{
		ItemNum = NewItemNum;

		if (DrawHiItem (AktItem = NewItem, FALSE))
		{
			AktItem->Flags |= HIGHITEM;
			if (MenuMode != MODE_KEYBOARD)
			{
				if(OpenDelay(&AktPrefs, StripPopUp) > 0)
				{
					SubNotDrawn = TRUE;
					RestartSettling ();
				}
				else
					DrawMenuSubBox (AktItem, TRUE);
			}
		}
		else
		{
			ItemNum = NOITEM;
			AktItem = NULL;
		}
	}
}

STATIC VOID
ChangeItem (struct MenuItem *NewItem, UWORD NewItemNum, BOOL Sub)
{
	if (Sub)
		ChangeAktSubItem (NewItem, NewItemNum);
	else
		ChangeAktItem (NewItem, NewItemNum);
}

BOOL
FindItemChar (UBYTE Search, BOOL * Single, BOOL Sub)
{
	struct MenuItem *ZwItem, *OldAktItem;
	UWORD ZwItemNum;
	BOOL FirstFound, AnotherFound, Found, Again = FALSE;
	LONG t, l, h, w;
	UBYTE LookChar;

	Search = ToUpper (Search);

	if (!(OldAktItem = Sub ? AktSubItem : AktItem))
		return (FALSE);

	ZwItem = OldAktItem;
	ZwItemNum = Sub ? SubItemNum : ItemNum;

	AnotherFound = FALSE;
	FirstFound = FALSE;

	do
	{
		ZwItem = ZwItem->NextItem;
		ZwItemNum++;

		if (ZwItem == NULL)
		{
			/* A second time: the application took OldAktItem out of
			   the list. */
			if (Again)
				break;

			Again = TRUE;
			ZwItem = Sub ? SubBoxItems : BoxItems;
			ZwItemNum = 0;
		}

		if (ZwItem && (ZwItem->Flags & ITEMTEXT) != NULL && ZwItem->ItemFill && ((struct IntuiText *) ZwItem->ItemFill)->IText)
		{
			LookChar = ((struct IntuiText *) ZwItem->ItemFill)->IText[0];
			/* Not what the edge of the box hides, see SkipItem. */
			Found = ToUpper (LookChar) == Search && GetItemContCoor (ZwItem, Sub, &t, &l, &w, &h);
		}
		else
			Found = FALSE;

		if (Found)
		{
			if (!FirstFound)
			{
				FirstFound = TRUE;
				ChangeItem (ZwItem, ZwItemNum, Sub);
			}
			else
				AnotherFound = TRUE;
		}
	}
	while (ZwItem && ZwItem != OldAktItem && (!AnotherFound));

	*Single = (!AnotherFound);
	return (FirstFound);
}

/* The cursor keys pass over it: HIGHNONE, or hidden by the edge of a box
   that would be larger than the screen. */
STATIC BOOL
SkipItem (struct MenuItem *Item, BOOL Sub)
{
	LONG t, l, h, w;

	return ((BOOL) ((Item->Flags & HIGHFLAGS) == HIGHNONE || !GetItemContCoor (Item, Sub, &t, &l, &w, &h)));
}

UWORD
SelectNextItem (WORD NeuItemNum, BOOL Sub)
{
	struct MenuItem *ZwItem;
	WORD z1;

	ZwItem = Sub ? SubBoxItems : BoxItems;

	z1 = 0;
	while (ZwItem && (z1 <= NeuItemNum || SkipItem (ZwItem, Sub)))
	{
		ZwItem = ZwItem->NextItem;
		z1++;
	}
	if (ZwItem && (z1 != (Sub ? SubItemNum : ItemNum) || (Sub ? AktSubItem : AktItem) == NULL))
	{
		ChangeItem (ZwItem, z1, Sub);
		return ((UWORD) z1);
	}
	return (Sub ? SubItemNum : ItemNum);
}

UWORD
SelectPrevItem (WORD NeuItemNum, BOOL Sub)
{
	struct MenuItem *ZwItem, *PrevItem;
	WORD z1, PrevNum;

	ZwItem = Sub ? SubBoxItems : BoxItems;
	PrevItem = Sub ? AktSubItem : AktItem;
	PrevNum = Sub ? SubItemNum : ItemNum;

	z1 = 0;
	while (ZwItem && z1 < NeuItemNum)
	{
		if (!SkipItem (ZwItem, Sub))
		{
			PrevItem = ZwItem;
			PrevNum = z1;
		}
		ZwItem = ZwItem->NextItem;
		z1++;
	}

	if (PrevNum != (Sub ? SubItemNum : ItemNum) || (Sub ? AktSubItem : AktItem) == NULL)
	{
		ChangeItem (PrevItem, PrevNum, Sub);
		return ((UWORD) PrevNum);
	}
	return (Sub ? SubItemNum : ItemNum);
}

STATIC VOID
ChangeAktMenu (struct Menu *NewMenu, UWORD NewMenuNum)
{
	if (AktMenu)
	{
		if (!AktPrefs.mmp_NonBlocking)
		{
			CleanUpMenuSubBox ();
			CleanUpMenuBox ();
		}

		DrawNormMenu (AktMenu);
		AktMenu = NULL;
		MenuNum = NOMENU;

		CleanUpMenuSubBox ();
		CleanUpMenuBox ();
	}

	if (NewMenu)
	{
		MenuNum = NewMenuNum;
		DrawHiMenu (AktMenu = NewMenu);

		if (MenuMode != MODE_KEYBOARD)
		{
			if(OpenDelay(&AktPrefs, StripPopUp) > 0)
			{
				MenuNotDrawn = TRUE;
				RestartSettling ();
			}
			else
				DrawMenuBox (AktMenu, TRUE);
		}
	}
}

BOOL
FindMenuChar (UBYTE Search, BOOL * Single)
{
	struct Menu *ZwMenu, *OldAktMenu;
	UWORD ZwMenuNum;
	BOOL FirstFound, AnotherFound, Found, Again = FALSE;

	Search = ToUpper (Search);

	if (!AktMenu)
		return (FALSE);

	OldAktMenu = AktMenu;

	ZwMenu = AktMenu;
	ZwMenuNum = MenuNum;

	AnotherFound = FALSE;
	FirstFound = FALSE;

	do
	{
		ZwMenu = ZwMenu->NextMenu;
		ZwMenuNum++;

		if (ZwMenu == NULL)
		{
			/* See FindItemChar. */
			if (Again)
				break;

			Again = TRUE;
			ZwMenu = MenStrip;
			ZwMenuNum = 0;
		}

		Found = (ZwMenu && ToUpper (ZwMenu->MenuName[0]) == Search);

		if (Found)
		{
			if (!FirstFound)
			{
				FirstFound = TRUE;
				ChangeAktMenu (ZwMenu, ZwMenuNum);
			}
			else
				AnotherFound = TRUE;
		}
	}
	while (ZwMenu != OldAktMenu && (!AnotherFound));

	*Single = (!AnotherFound);
	return (FirstFound);
}

UWORD
SelectNextMenu (WORD NeuMenuNum)
{
	struct Menu *ZwMen;
	WORD z1;

	ZwMen = MenStrip;

	z1 = 0;
	while (ZwMen && z1 <= NeuMenuNum)
	{
		ZwMen = ZwMen->NextMenu;
		z1++;
	}
	if (ZwMen && z1 != MenuNum)
	{
		ChangeAktMenu (ZwMen, z1);
		return ((UWORD) z1);
	}
	return (MenuNum);
}

UWORD
SelectPrevMenu (WORD NeuMenuNum)
{
	struct Menu *ZwMen, *PrevMen;
	WORD z1, PrevNum;

	ZwMen = PrevMen = MenStrip;

	PrevNum = z1 = 0;
	while (ZwMen && z1 < NeuMenuNum)
	{
		PrevMen = ZwMen;
		PrevNum = z1;
		ZwMen = ZwMen->NextMenu;
		z1++;
	}

	if (PrevNum != MenuNum)
	{
		ChangeAktMenu (PrevMen, PrevNum);
		return ((UWORD) PrevNum);
	}
	return (MenuNum);
}

/* The pointer, read once for each LookMouse(). */
STATIC WORD MouseX, MouseY;

STATIC BOOL
MouseIn (LONG Left, LONG Top, LONG Width, LONG Height)
{
	return ((BOOL) (MouseX >= Left && MouseX < Left + Width && MouseY >= Top && MouseY < Top + Height));
}

#define MouseInStrip() MouseIn (StripLeft, StripTop, StripWidth, StripHeight)
#define MouseInBox() MouseIn (BoxLeft, BoxTop, BoxWidth, BoxHeight)
#define MouseInSubBox() MouseIn (SubBoxLeft, SubBoxTop, SubBoxWidth, SubBoxHeight)

STATIC BOOL
MouseOnItem (struct MenuItem *Item, BOOL Sub)
{
	if (Sub)
		return (MouseIn (Item->LeftEdge + SubBoxLeftOffs + SubBoxLeft, Item->TopEdge + SubBoxTopOffs + SubBoxTop, Item->Width, Item->Height));
	else
		return (MouseIn (Item->LeftEdge + BoxLeftOffs + BoxLeft, Item->TopEdge + BoxTopOffs + BoxTop, Item->Width, Item->Height));
}

STATIC BOOL
MouseOnMenu (struct Menu *Menu)
{
	struct Menu *ZwMen;
	LONG Top;

	/* StripTopOffs lasse ich weg, besser zu bedienen */
	if (!StripPopUp)
		return (MouseIn (Menu->LeftEdge + StripLeftOffs, 0, Menu->Width, StripMinHeight + StripTopOffs + 1));

	Top = StripTop + StripTopOffs;
	for (ZwMen = MenStrip; ZwMen && ZwMen != Menu; ZwMen = ZwMen->NextMenu)
		Top += MenFont->tf_YSize + STRIP_YDIST;

	return (MouseIn (StripLeft + StripLeftOffs, Top, StripMinWidth + 1, StripMinHeight + 1));
}

BOOL
LookMouse (BOOL NewSelect) /* True, wenn ausserhalb des Menüs */
{
	UWORD z1;
	struct Menu *ZwMenu;
	struct MenuItem *ZwItem;

	MouseX = MenScr->MouseX;
	MouseY = MenScr->MouseY;

	if (MenuSubBoxSwapped)
	{
		if (AktSubItem && MouseOnItem (AktSubItem, TRUE))
			return (FALSE);

		for (ZwItem = NewSelect ? SubBoxItems : NULL, z1 = 0; ZwItem; ZwItem = ZwItem->NextItem, z1++)
		{
			if (MouseOnItem (ZwItem, TRUE))
			{
				ChangeAktSubItem (ZwItem, z1);
				return (FALSE);
			}
		}

		ChangeAktSubItem (NULL, NOSUB);

		if (MouseInSubBox ())
			return (FALSE);

		if (!NewSelect)
			return ((BOOL) (!MouseInBox () && !MouseInStrip ()));
	}

	if (MenuBoxSwapped)
	{
		if (AktItem && MouseOnItem (AktItem, FALSE))
			return (FALSE);

		if (!NewSelect)
		{
			ChangeAktItem (NULL, NOITEM);
			return ((BOOL) (!MouseInBox () && !MouseInStrip ()));
		}

		for (ZwItem = BoxItems, z1 = 0; ZwItem; ZwItem = ZwItem->NextItem, z1++)
		{
			if (MouseOnItem (ZwItem, FALSE))
			{
				ChangeAktItem (ZwItem, z1);
				return (FALSE);
			}
		}

		if (AktItem && (!AktItem->SubItem))
			ChangeAktItem (NULL, NOITEM);

		if (MouseInBox ())
			return (FALSE);
	}

	if (AktMenu && MouseOnMenu (AktMenu))
		return (FALSE);

	if (!NewSelect)
		ChangeAktMenu (NULL, NOMENU);
	else
	{
		for (ZwMenu = MenStrip, z1 = 0; ZwMenu; ZwMenu = ZwMenu->NextMenu, z1++)
		{
			if (MouseOnMenu (ZwMenu))
			{
				ChangeAktMenu (ZwMenu, z1);
				return (FALSE);
			}
		}
	}

	return ((BOOL) !MouseInStrip ());
}

STATIC VOID
DrawMenuStripContents (struct RastPort *RPort, UWORD Left, UWORD Top)
{
	struct Menu *ZwMenu;
	UWORD ZwY, X, Y;

	FillBackground(RPort, Left, Top, Left + StripWidth - 1, Top + StripHeight - 1,StripBackground);

	SetFont (RPort, MenFont);

	if (StripPopUp)
		DrawSmooth3DRect (RPort, Left, Top, StripWidth, StripHeight);
	else
	{
		if (LookMC)
		{
			SetDrawMode (RPort, JAM1);

			SetFgPen (RPort, MenLightEdge);
			DrawLinePairs (RPort, 3, Left, Top + StripHeight - 2,
										Left, Top,
										Left + StripWidth - 2, Top);
			SetFgPen (RPort, MenDarkEdge);
			DrawLinePairs (RPort, 3, Left + 1, Top + StripHeight - 1,
										Left + StripWidth - 1, Top + StripHeight - 1,
										Left + StripWidth - 1, Top + 1);

			SetFgPen (RPort, MenSectGrey);
			WritePixel (RPort, Left, Top + StripHeight - 1);
			WritePixel (RPort, Left + StripWidth - 1, Top);
		}
		else
		{
			SetFgPen (RPort, MenTrimPen);
			SetDrawMode (RPort, JAM1);

			DrawLine (RPort, Left, Top + StripHeight - 1,
								Left + StripWidth - 1, Top + StripHeight - 1);
		}
	}

	SetDrawMode (RPort, JAM1);

	ZwMenu = MenStrip;
	ZwY = StripTopOffs;
	while (ZwMenu)
	{
		if (!StripPopUp)
		{
			X = ZwMenu->LeftEdge + StripLeftOffs + 4;
			Y = Top + StripTopOffs + 1 + RPort->TxBaseline;

			/* Neu in 2.22: die Titel für LoRes-Menüs werden richtig
			 *              positioniert.
			 */
			if (!ScrHiRes)
				X -= 2;
		}
		else
		{
			X = Left + StripLeftOffs + 4;
			Y = Top + ZwY + 1 + RPort->TxBaseline;
			ZwY += MenFont->tf_YSize + STRIP_YDIST;
		}

		DrawTitle (RPort, X, Y, ZwMenu, MenTextCol);

		if (!LookMC && !(ZwMenu->Flags & MENUENABLED))
			GhostMenu (ZwMenu, RPort, Left, Top);

		ZwMenu = ZwMenu->NextMenu;
	}
}

STATIC VOID
SetMCPens(BOOL Vanilla)
{
	LONG i;

	for(i = 0 ; i < 8 ; i++)
		StdRemapArray[i] = MenuPens[i];

	StdRemapArray[8] = MenBackGround;

	for(i = 0 ; i < 3 ; i++)
		StdRemapArray[9 + i] = MenuPens[PEN_DERIVED + 1 + i];

	CopyMem(StdRemapArray,DreiDRemapArray,sizeof(StdRemapArray));
	CopyMem(StdRemapArray,DreiDGhostedRemapArray,sizeof(StdRemapArray));
	CopyMem(StdRemapArray,DreiDActiveRemapArray,sizeof(StdRemapArray));

	DreiDActiveRemapArray[ 8] = MenFillCol;

	for(i = 0 ; i < 3 ; i++)
		DreiDActiveRemapArray[9 + i] = MenuPens[PEN_DERIVED + 4 + i];

	if(Vanilla)
	{
		DreiDRemapArray[MenMenuTextCol] = MenTextCol;
		DreiDRemapArray[MenMenuBackCol] = MenBackGround;

		DreiDActiveRemapArray[MenMenuTextCol] = MenHiCol;
		DreiDActiveRemapArray[MenMenuBackCol] = MenFillCol;

		DreiDGhostedRemapArray[MenMenuTextCol] = MenStdGrey0;
		DreiDGhostedRemapArray[MenMenuBackCol] = MenBackGround;
	}
}

/* Multicolour, plain and ghosted: for fonts from 11 lines up, for smaller
   ones. */
STATIC struct Image * CONST MCGlyphs[2][NUM_GLYPHS][2] =
{
	{
		{ &AmigaNormal, &AmigaGhosted },
		{ &CheckNormal, &CheckGhosted },
		{ &ArrowNormal, &ArrowGhosted },
		{ &MXDownNormal, &MXDownGhosted },
		{ &MXUpNormal, &MXUpGhosted }
	},
	{
		{ &Amiga8_Normal, &Amiga8_Ghosted },
		{ &Check8_Normal, &Check8_Ghosted },
		{ &Arrow8_Normal, &Arrow8_Ghosted },
		{ &MXDown8_Normal, &MXDown8_Ghosted },
		{ &MXUp8_Normal, &MXUp8_Ghosted }
	}
};

/* 3D: for fonts from 11 lines up, for smaller ones, for low resolution. */
STATIC struct Image * CONST Glyphs3D[3][NUM_GLYPHS] =
{
	{ &AmigaNormal4, &CheckNormal4, &ArrowNormal4, &MXDownNormal4, &MXUpNormal4 },
	{ &AmigaNormal8_4, &CheckNormal8_4, &ArrowNormal8_4, &MXDownNormal8_4, &MXUpNormal8_4 },
	{ &AmigaImageLow2Pl, &CheckImageLow2Pl, &SubArrowImageLow2Pl, &MXImageLow2Pl, &NoMXImageLow2Pl }
};

BOOL
DrawMenuStrip (BOOL PopUp, UBYTE NewLook, BOOL ActivateMenu)
{
	struct DrawInfo *DrawInfo;
	struct MenuRemember *LookRemember;
	struct Image *ZwCheckImage, *ZwCommandImage;
	struct ColorMap *ColorMap;
	BOOL Ok;
	BOOL DoFlipCheck, DoFlipCommand, DoFlipMX;
	WORD ZwWert;
	struct Menu *ZwMenu;
	UWORD *Pens;
	LONG MaxMapPen,MaxMapDepth;
	ENTER();
	ThisTask = FindTask(NULL);

	memset(StdRemapArray,0,sizeof(StdRemapArray));

	ResetMenuColours();

	MenuStripSwapped = FALSE;

	ScrRPort = MenScr->RastPort;

	/* Not below V39: there DeleteLayer() would clear the screen. */
	if (IsBlocking && LayersBase->lib_Version >= 39)
	{
		if (!(ScrLayerInfo = NewLayerInfo ()) ||
		    !(ScrLayer = CreateUpfrontHookLayer (ScrLayerInfo, ScrRPort.BitMap, 0, 0, MenScr->Width - 1, MenScr->Height - 1, LAYERSIMPLE, LAYERS_NOBACKFILL, NULL)))
			return (FALSE);

		InstallLayerInfoHook (ScrLayerInfo, LAYERS_NOBACKFILL);
		ScrRPort = *ScrLayer->rp;
	}

	SetDrawMask (&ScrRPort, ~0);

	SetDrawMode (&ScrRPort, JAM1);

	SetAfPt (&ScrRPort, NULL, 0);

	StripDepth = GetBitMapDepth (MenScr->RastPort.BitMap);
	ScrHiRes = (MenScr->Flags & SCREENHIRES) != NULL;

	if(!(DrawInfo = GetScreenDrawInfo (MenScr)))
		return(FALSE);

	Pens = DrawInfo->dri_Pens;

	/* dri_Pens has the pens of the bar from V39 on. Before that menus
	   are drawn with those of their window. */
	MenMenuTextCol = DrawInfo->dri_Version >= 2 ? Pens[BARDETAILPEN] : MenWin->DetailPen;
	MenMenuBackCol = DrawInfo->dri_Version >= 2 ? Pens[BARBLOCKPEN] : MenWin->BlockPen;

	if (MenOpenedFont = OpenFont (MenScr->Font))
		MenFont = MenOpenedFont;
	else
		MenFont = DrawInfo->dri_Font;

	SetFont (&ScrRPort, MenFont);
	AskFont (&ScrRPort, &MenTextAttr);

	Look3D = FALSE;
	LookMC = FALSE;

	Ok = TRUE;

	CheckImage = MXImage = NoMXImage = CommandImage = NULL;

	DoFlipCheck = DoFlipCommand = DoFlipMX = FALSE;

	ColorMap = MenScr->ViewPort.ColorMap;

	if (NewLook == LOOK_MC && StripDepth >= 2 && V39 && ScrHiRes)
	{
		/* The XEN colours, then what stands for the derived ones on
		   up to eight colours. */
		STATIC CONST UBYTE Fixed[PEN_SIX][3] =
		{
			{ 0x95, 0x95, 0x95 }, { 0x00, 0x00, 0x00 }, { 0xFF, 0xFF, 0xFF }, { 0x3B, 0x67, 0xA2 },
			{ 0x7B, 0x7B, 0x7B }, { 0xAF, 0xAF, 0xAF }, { 0xAA, 0x90, 0x7C }, { 0xFF, 0xA9, 0x97 },
			{ 0x7B, 0x7B, 0x7B },
			{ 0x7B, 0x7B, 0x7B }, { 0x95, 0x95, 0x95 }, { 0xAF, 0xAF, 0xAF },
			{ 0x7B, 0x7B, 0x7B }, { 0x95, 0x95, 0x95 }, { 0xAF, 0xAF, 0xAF }
		};
		LONG i, c;

		for(i = 0 ; i < PEN_SIX ; i++)
			for(c = 0 ; c < 3 ; c++)
				MenuColours[i][c] = Fixed[i][c] * 0x01010101UL;

		if(AktPrefs.mmp_PreferScreenColours)
		{
			STATIC CONST UWORD SixPens[] = { SHINEPEN, SHADOWPEN, BACKGROUNDPEN, TEXTPEN, FILLTEXTPEN, FILLPEN};

			for(i = 0 ; i < 6 ; i++)
				GetRGB32(ColorMap,Pens[SixPens[i]],1,MenuColours[PEN_SIX + i]);

			CopyMem(MenuColours[PEN_SIX + 1],MenuColours[PEN_SHADOW],sizeof(MenuColours[0]));
		}
		else
		{
			CopyMem(&AktPrefs.mmp_LightEdge,MenuColours[PEN_SIX],6 * sizeof(MenuColours[0]));
			CopyMem(&AktPrefs.mmp_ShadowCol,MenuColours[PEN_SHADOW],sizeof(MenuColours[0]));
		}

		if(StripDepth > 3)
			DerivedColours(&MenuColours[PEN_SIX],&MenuColours[PEN_DERIVED]);

		Look3D = TRUE;

		if (AllocateMenuColours (ColorMap))
		{
			MenXENBlack = MenuPens[1];

			MenSectGrey = MenuPens[PEN_DERIVED];
			MenStdGrey0 = MenuPens[PEN_DERIVED + 1];
			MenStdGrey2 = MenuPens[PEN_DERIVED + 3];

			MenLightEdge = MenuPens[PEN_SIX];
			MenDarkEdge = MenuPens[PEN_SIX + 1];
			MenBackGround = MenuPens[PEN_SIX + 2];
			MenTextCol = MenuPens[PEN_SIX + 3];
			MenHiCol = MenuPens[PEN_SIX + 4];
			MenFillCol = MenuPens[PEN_SIX + 5];

			/* -1: AllocateMenuColours did without it;
			   ShadowPen() tests for 0. */
			MenShadowCol = (MenuPens[PEN_SHADOW] >= 0) ? MenuPens[PEN_SHADOW] : 0;

			MenSeparatorGrey0 = MenStdGrey0;
			MenSeparatorGrey2 = MenStdGrey2;

			if(MenSeparatorGrey0 == MenBackGround || MenSeparatorGrey2 == MenBackGround)
			{
				MenSeparatorGrey0 = MenDarkEdge;
				MenSeparatorGrey2 = MenLightEdge;
			}

/*    LookMC = (MenTextCol != MenBackGround && MenBackGround != MenFillCol && MenHiCol != MenFillCol && MenStdGrey0 != MenStdGrey2);*/
			/* 2.23: Eigentlich sollte es reichen, wenn man den Text lesen kann und
			 *       sieht, welchen Eintrag man gerade am Wickel hat.
			 *
			 * Stephan 2.36: 2te Bedingung auskommentiert. Erscheint mir nicht sinnvoll und man
			 * kann dann nicht beide Farben gleichsetzen (User request).
			 */
			LookMC = (MenTextCol != MenBackGround && /*MenTextCol != MenFillCol &&*/ MenHiCol != MenFillCol && MenStdGrey0 != MenBackGround);

			if(LookMC)
			{
				LONG i;

				MaxMapPen = -1;
				for(i = 0 ; i < NUM_MENU_PENS ; i++)
				{
					if(MenuPens[i] > MaxMapPen)
						MaxMapPen = MenuPens[i];
				}

				MaxMapDepth = min(8,StripDepth);

				for(i = 1 ; i <= 8 ; i++)
				{
					if(MaxMapPen <= (1<<i)-1)
					{
						MaxMapDepth = i;
						break;
					}
				}
			}
		}

		if (!LookMC)
			FreeMenuColours (ColorMap);

		DblBorder = DblBorderOn(PopUp);
	}

	if ((NewLook == LOOK_3D || NewLook == LOOK_MC) && (!LookMC) && StripDepth >= 2)
	{
		MenLightEdge = Pens[SHINEPEN];
		MenDarkEdge = Pens[SHADOWPEN];
		MenBackGround = Pens[BACKGROUNDPEN];
		MenTextCol = Pens[TEXTPEN];
		MenHiCol = Pens[HIGHLIGHTTEXTPEN];
		MenFillCol = Pens[FILLPEN];
		MenBlockPen = Pens[BLOCKPEN];
		MenDetailPen = Pens[DETAILPEN];

		MenTrimPen = MenBlockPen;
		MenComplMsk = MenFillCol;
		Look3D = (MenTextCol != MenBackGround && MenLightEdge != MenDarkEdge);
		DblBorder = DblBorderOn(PopUp);
	}

	if (Look3D)
	{
		if (LookMC)
		{
			SetMCPens(TRUE);
		}
		else
		{
			StdRemapArray[0] = MenBackGround;
			StdRemapArray[1] = MenDarkEdge;
			StdRemapArray[2] = MenLightEdge;
			StdRemapArray[3] = MenFillCol;

			CopyMem(StdRemapArray,DreiDRemapArray,sizeof(StdRemapArray));

			DreiDRemapArray[MenMenuTextCol] = MenTextCol;
			DreiDRemapArray[MenMenuBackCol] = MenBackGround;
		}

		ObtainGlyphs (MenWin, &CheckImage, &CommandImage);

		if (CheckImage)
		{
			MakeRemappedImage (&Ok, &OwnGlyphs[GL_CHECK][GS_NORMAL], CheckImage, StripDepth, DreiDRemapArray);
			NoMXImage = &NoCheckImage2Pl;

			if (LookMC)
			{
				MakeRemappedImage (&Ok, &OwnGlyphs[GL_CHECK][GS_GHOSTED], CheckImage, StripDepth, DreiDGhostedRemapArray);
				MakeRemappedImage (&Ok, &OwnGlyphs[GL_CHECK][GS_ACTIVE], CheckImage, StripDepth, DreiDActiveRemapArray);
			}

			CheckImage = OwnGlyphs[GL_CHECK][GS_NORMAL];
			MXImage = CheckImage;
		}

		if (CommandImage)
		{
			MakeRemappedImage (&Ok, &OwnGlyphs[GL_AMIGA][GS_NORMAL], CommandImage, StripDepth, DreiDRemapArray);
			if (LookMC)
			{
				MakeRemappedImage (&Ok, &OwnGlyphs[GL_AMIGA][GS_GHOSTED], CommandImage, StripDepth, DreiDGhostedRemapArray);
				MakeRemappedImage (&Ok, &OwnGlyphs[GL_AMIGA][GS_ACTIVE], CommandImage, StripDepth, DreiDActiveRemapArray);
			}

			CommandImage = OwnGlyphs[GL_AMIGA][GS_NORMAL];
		}

		if (LookMC)
		{
			SetMCPens(FALSE);

			MCGlyph = MCGlyphs[MenFont->tf_YSize < 11];
			MCDepth = MaxMapDepth;

			/* Only for their size, StateGlyph() makes the ones that
			   are drawn. */
			if (!CheckImage)
			{
				CheckImage = MCGlyph[GL_CHECK][0];
				MXImage = MCGlyph[GL_MX][0];
			}

			SubArrowImage = MCGlyph[GL_ARROW][0];
		}
		else
		{
			struct Image * CONST *Glyphs = Glyphs3D[ScrHiRes ? (MenFont->tf_YSize < 11) : 2];

			if (!CheckImage)
			{
				CheckImage = Glyphs[GL_CHECK];
				DoFlipCheck = TRUE;
			}

			if (!MXImage)
			{
				MXImage = Glyphs[GL_MX];
				NoMXImage = Glyphs[GL_NOMX];
				DoFlipMX = TRUE;
			}

			if (!CommandImage)
			{
				CommandImage = Glyphs[GL_AMIGA];
				DoFlipCommand = TRUE;
			}

			SubArrowImage = Glyphs[GL_ARROW];
		}
	}
	else
	{
		/* The pens of the bar are Pens[9..11]. With a DrawInfo that
		   has fewer, the colours stay as they were. */
		if (DrawInfo->dri_Version >= 2 && DrawInfo->dri_NumPens > BARTRIMPEN && V39)
		{
			MenLightEdge = Pens[BARDETAILPEN];
			MenDarkEdge = Pens[BARDETAILPEN];
			MenBackGround = Pens[BARBLOCKPEN];
			MenTextCol = Pens[BARDETAILPEN];
			MenFillCol = Pens[BARBLOCKPEN];
			MenBlockPen = Pens[BARBLOCKPEN];
			MenDetailPen = Pens[BARDETAILPEN];
			MenTrimPen = Pens[BARTRIMPEN];
			MenComplMsk = (MenTextCol | MenBackGround);
/*			CheckImage = DrawInfo->dri_CheckMark;
			if (!CheckImage)
				CheckImage = MenWin->CheckMark;*/

			/* Stephan: MenWin->CheckMark ersetzt
			 * DrawInfo->dri_CheckMark! Eigentlich
			 * ist MenWin->CheckMark immer != NULL
			 * von daher ist diese Prüfung eigentlich
			 * nicht notwendig (siehe Intuition/screens.c).
			 * Aber man weiß ja nie...
			 */
			if(MenWin->CheckMark)
				CheckImage = MenWin->CheckMark;
			else
				CheckImage = DrawInfo->dri_CheckMark;

			MXImage = CheckImage;

			CommandImage = DrawInfo->dri_AmigaKey;

			StdRemapArray[0] = MenBlockPen;
			StdRemapArray[1] = MenDetailPen;
		}
		if (!V39 || (MenWin->Flags & WFLG_NEWLOOKMENUS) == 0)
		{
			MenLightEdge = MenWin->DetailPen;
			MenDarkEdge = MenWin->DetailPen;
			MenBackGround = MenWin->BlockPen;
			MenTextCol = MenWin->DetailPen;
			MenFillCol = MenWin->BlockPen;
			MenBlockPen = MenWin->BlockPen;
			MenDetailPen = MenWin->DetailPen;
			MenTrimPen = MenWin->BlockPen;
			MenComplMsk = 0xff;

			CheckImage = MenWin->CheckMark;
			MXImage = CheckImage;

			StdRemapArray[0] = MenBlockPen;
			StdRemapArray[1] = MenDetailPen;
		}
		DblBorder = FALSE;


		ObtainGlyphs (MenWin, &ZwCheckImage, &ZwCommandImage);
		if (ZwCheckImage)
			CheckImage = ZwCheckImage;
		if (ZwCommandImage)
			CommandImage = ZwCommandImage;

		if (ScrHiRes)
		{
			if (!CommandImage)
			{
				CommandImage = &AmigaImage1Pl;
				DoFlipCommand = TRUE;
			}

			SubArrowImage = &SubArrowImage1Pl;
		}
		else
		{
			if (!CommandImage)
			{
				CommandImage = &AmigaImageLow1Pl;
				DoFlipCommand = TRUE;
			}

			SubArrowImage = &SubArrowImageLow1Pl;
		}

		NoMXImage = &NoCheckImage2Pl;
	}

	FreeScreenDrawInfo (MenScr, DrawInfo);

	/* Stands for a check mark that is not set: LocalDrawImage fills
	   its place with the menu colour, or with IMAGE_MAGIC draws
	   nothing. */
	NoCheckImage2Pl.PlaneOnOff = MenBackGround;
	NoCheckImage2Pl.NextImage = LookMC ? (struct Image *)IMAGE_MAGIC : NULL;

	/* NULL when the memory ran out. */
	if (CheckImage)
	{
		NoCheckImage2Pl.LeftEdge = CheckImage->LeftEdge;
		NoCheckImage2Pl.TopEdge = CheckImage->TopEdge;
		NoCheckImage2Pl.Width = CheckImage->Width;
		NoCheckImage2Pl.Height = CheckImage->Height;
	}

	if (!LookMC)
	{
		if (DoFlipMX)
		{
			MakeRemappedImage (&Ok, &OwnGlyphs[GL_MX][GS_NORMAL], MXImage, StripDepth, StdRemapArray);
			MakeRemappedImage (&Ok, &OwnGlyphs[GL_NOMX][GS_NORMAL], NoMXImage, StripDepth, StdRemapArray);

			MXImage = OwnGlyphs[GL_MX][GS_NORMAL];
			NoMXImage = OwnGlyphs[GL_NOMX][GS_NORMAL];
		}

		if (DoFlipCommand)
		{
			MakeRemappedImage (&Ok, &OwnGlyphs[GL_AMIGA][GS_NORMAL], CommandImage, StripDepth, StdRemapArray);
			CommandImage = OwnGlyphs[GL_AMIGA][GS_NORMAL];
		}

		if (DoFlipCheck)
		{
			MakeRemappedImage (&Ok, &OwnGlyphs[GL_CHECK][GS_NORMAL], CheckImage, StripDepth, StdRemapArray);
			CheckImage = OwnGlyphs[GL_CHECK][GS_NORMAL];
		}

		MakeRemappedImage (&Ok, &OwnGlyphs[GL_ARROW][GS_NORMAL], SubArrowImage, StripDepth, StdRemapArray);
		SubArrowImage = OwnGlyphs[GL_ARROW][GS_NORMAL];
	}

	if (!Ok)
	{
		CleanUpMenuStrip ();
		DisplayBeep (NULL);
		LEAVE();
		return (FALSE);
	}

	ObtainSemaphore (RememberSemaphore);

	LookRemember = GlobalRemember;
	AktMenuRemember = NULL;
	while (LookRemember && !AktMenuRemember)
	{
		if (LookRemember->MenWindow == MenWin && LookRemember->MenuStrip == MenStrip)
			AktMenuRemember = LookRemember;
		LookRemember = LookRemember->NextRemember;
	}

	ReleaseSemaphore (RememberSemaphore);

	if (AktMenuRemember == NULL)
	{
		if (!UpdateRemember (MenWin))
		{
			CleanUpMenuStrip ();
			LEAVE();
			DisplayBeep (NULL);
			return (FALSE);
		}
	}

	if (!PopUp)
	{
		LONG height;

		/* Neu in 2.16: Höhe der Menüs in der Bildschirmtitelzeile
		 *              wird aus der Höhe der Screen-Titelzeile
		 *              "errechnet".
		 */
		height = MenScr->BarHeight+1;

		StripPopUp = FALSE;
		StripHeight = height;
		StripWidth = MenScr->Width;
		StripTopOffs = 0;
		StripLeftOffs = 0;
		StripMinHeight = height-1;
		StripMinWidth = 0;
		StripLeft = 0;
		StripTop = 0;
	}
	else
	{
		StripPopUp = TRUE;
		StripHeight = 0;
		StripWidth = 0;

		ZwMenu = MenStrip;

		while (ZwMenu)
		{
			/* An application can claim less than the title takes
			   in this font. */
			ZwWert = TextLength (&ScrRPort, ZwMenu->MenuName, strlen (ZwMenu->MenuName)) + 8;
			if (ZwWert < ZwMenu->Width)
				ZwWert = ZwMenu->Width;
			if (ZwWert > StripWidth)
				StripWidth = ZwWert;
			StripHeight += MenFont->tf_YSize + STRIP_YDIST;
			ZwMenu = ZwMenu->NextMenu;
		}

		if (ScrHiRes)
		{
			StripWidth += 10;
			StripHeight += 6;
			StripLeftOffs = 5;
			StripTopOffs = 3;
			StripMinWidth = StripWidth - 10;
		}
		else
		{
			StripWidth += 6;
			StripHeight += 6;
			StripLeftOffs = 3;
			StripTopOffs = 3;
			StripMinWidth = StripWidth - 6;
		}

		StripMinHeight = MenFont->tf_YSize + 2;

		if (AktMenuRemember->AktMenu)
			ZwWert = (LONG) (MenScr->MouseY) - (AktMenuRemember->AktMenuNum * (MenFont->tf_YSize + STRIP_YDIST) + StripTopOffs + ((MenFont->tf_YSize + STRIP_YDIST) / 2));
		else
			ZwWert = MenScr->MouseY - StripHeight / 2;
		StripTop = (ZwWert > 0) ? ZwWert : 0;
		ZwWert = (LONG) MenScr->MouseX - StripWidth / 2;
		StripLeft = (ZwWert > 0) ? ZwWert : 0;

		if (StripTop + StripHeight >= MenScr->Height)
			StripTop = MenScr->Height - StripHeight - 1;
		if (StripLeft + StripWidth >= MenScr->Width)
			StripLeft = MenScr->Width - StripWidth - 1;

		if(LookMC)
			StripHeight++;
	}

	/* The clamps above make a strip larger than the screen negative,
	   and StripTop/StripLeft are UWORD: the sums catch that. */
	if (StripWidth > MenScr->Width || StripHeight > MenScr->Height ||
	    StripTop + StripHeight > MenScr->Height ||
	    StripLeft + StripWidth > MenScr->Width)
	{
		CleanUpMenuStrip ();
		return (FALSE);
	}

	if (AktPrefs.mmp_NonBlocking)
	{
		if(CANNOT OpenCommonWindow(StripLeft,StripTop,StripWidth,StripHeight,0,&StripWin,&StripBackground))
		{
			CleanUpMenuStrip ();
			return (FALSE);
		}

		StripDrawRPort = StripWin->RPort;
		StripDrawLeft = 0;
		StripDrawTop = 0;

		DrawMenuStripContents (StripDrawRPort, StripDrawLeft, StripDrawTop);
	}
	else
	{
		if (!InstallRPort (StripLeft, StripTop, StripWidth, StripHeight, &StripRPort, &StripBitMap, &StripLayerInfo, &StripLayer, &StripCRect,
											&StripBackground, 0))
		{
			CleanUpMenuStrip ();
			return (FALSE);
		}

		if(StripBackground != NULL)
		{
			StripBackground->bgc_Left = 0;
			StripBackground->bgc_Top = 0;
		}

		DrawMenuStripContents (StripRPort, 0, 0);

		SwapRPortClipRect (&ScrRPort, StripCRect);
		StripDrawRPort = &ScrRPort;
		StripDrawLeft = StripLeft;
		StripDrawTop = StripTop;

		if(StripBackground != NULL)
		{
			StripBackground->bgc_Left = StripLeft;
			StripBackground->bgc_Top = StripTop;
		}
	}

	SetFont (StripDrawRPort, MenFont);
	SetPens (StripDrawRPort, MenTextCol, 0, JAM1);

	AktMenu = NULL;
	MenuStripSwapped = TRUE;

	/* An abandoned session must not leave these set for the next one. */
	MenuNotDrawn = SubNotDrawn = FALSE;

	if (ActivateMenu)
	{
		if (MenuMode == MODE_KEYBOARD)
		{
			if (AktMenuRemember->AktMenu != NULL)
				ChangeAktMenu (AktMenuRemember->AktMenu, AktMenuRemember->AktMenuNum);
			else
				SelectNextMenu (-1);
		}
		else if (MenuMode != MODE_SELECT || SelectSpecial)
			LookMouse (TRUE);
	}

	LEAVE();

	return (TRUE);
}

VOID
Shoot()
{
	ENTER();

	/* One box per call, or the sub-box would open without its delay. */
	if(MenuNotDrawn)
	{
		if(AktMenu)
			DrawMenuBox (AktMenu, TRUE);
		else
			MenuNotDrawn = FALSE;

		LEAVE();
		return;
	}

	if(SubNotDrawn)
	{
		if(AktMenu && AktItem)
			DrawMenuSubBox (AktItem, TRUE);
		else
			SubNotDrawn = FALSE;
	}

	LEAVE();
}
