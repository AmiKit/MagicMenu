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

struct MenuRemember
{
  struct Window *MenWindow;
  struct Menu *MenuStrip;

  struct Menu *AktMenu;

  struct MenuRmb *FirstMenu;

  struct MenuRemember *NextRemember;

  ULONG AktMenuNum;
};

/* Size and offsets of one menu box. */
struct BoxSize
{
  WORD Width, Height, TopOffs, LeftOffs, ZwLeft, ZwTop;
  WORD LeftBorder, TopBorder, CmdOffs;
};

struct MenuRmb
{
  struct Menu *Menu;

  struct MenuItem *AktItem;

  struct ItemRmb *FirstItem;

  struct MenuRmb *NextMenu;

  ULONG AktItemNum;

  struct BoxSize Size;
};

struct ItemRmb
{
  struct MenuItem *Item;

  struct MenuItem *AktSubItem;

  struct ItemRmb *NextItem;

  ULONG AktSubItemNum;

  struct BoxSize Size;
};

struct BackgroundCover
{
	UWORD		bgc_Left;
	UWORD		bgc_Top;
	struct BitMap *	bgc_BitMap;
};
