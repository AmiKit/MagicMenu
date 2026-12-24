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

typedef struct WindowGlyphNode
{
  struct MinNode Link;

  struct Window *Window;
  struct Image *AmigaGlyph;
  struct Window *LendingTo;
} WindowGlyphNode;

STATIC struct SignalSemaphore WindowGlyphSemaphore;
STATIC struct MinList WindowGlyphList;

VOID
WindowGlyphInit ()
{
  InitSemaphore (&WindowGlyphSemaphore);

  NewList ((struct List *) &WindowGlyphList);
}

VOID
DiscardWindowGlyphs (struct Window *Window)
{
  WindowGlyphNode *Node, *Next;

  ObtainSemaphore (&WindowGlyphSemaphore);

  /* No break: on OS 3.2 OpenWindow runs through OpenWindowTagList,
     so one window can own two nodes. */
  for (Node = (WindowGlyphNode *) WindowGlyphList.mlh_Head; Next = (WindowGlyphNode *) Node->Link.mln_Succ; Node = Next)
  {
    if (Node->Window == Window)
    {
      Remove ((struct Node *) Node);

      FreeVecPooled (Node);
    }
    else if (Node->LendingTo == Window)
      Node->LendingTo = NULL;
  }

  ReleaseSemaphore (&WindowGlyphSemaphore);
}

VOID
ObtainGlyphs (struct Window *Window, struct Image **TickGlyph, struct Image **AmigaGlyph)
{
  WindowGlyphNode *Node;

  *TickGlyph = *AmigaGlyph = NULL;

  SafeObtainSemaphoreShared (&WindowGlyphSemaphore);

  for (Node = (WindowGlyphNode *) WindowGlyphList.mlh_Head; Node->Link.mln_Succ; Node = (WindowGlyphNode *) Node->Link.mln_Succ)
  {
    if (Node->Window == Window)
    {
      *AmigaGlyph = Node->AmigaGlyph;

      *TickGlyph = Window->CheckMark;

      break;
    }
  }

  ReleaseSemaphore (&WindowGlyphSemaphore);
}

struct Window *
FindLending(struct Window *From)
{
	WindowGlyphNode *Node;
	struct Window *Result;

	Result = NULL;

	SafeObtainSemaphoreShared (&WindowGlyphSemaphore);

	for (Node = (WindowGlyphNode *) WindowGlyphList.mlh_Head; Node->Link.mln_Succ; Node = (WindowGlyphNode *) Node->Link.mln_Succ)
	{
		if (Node->Window == From)
		{
			Result = Node->LendingTo;
			break;
		}
	}

	ReleaseSemaphore (&WindowGlyphSemaphore);

	if(Result != NULL)
	{
		D(("window 0x%08lx |%s| uses menus of window 0x%08lx |%s|",From,From->Title,Result,Result->Title));
	}
	else
	{
		SHOWMSG("no menu lending for this one");
	}

	return(Result);
}

VOID
RegisterLending(struct Window *From,struct Window *To)
{
	WindowGlyphNode *Node;
	BOOL GotIt;

	GotIt = FALSE;

	ObtainSemaphore (&WindowGlyphSemaphore);

	D(("window 0x%08lx |%s| lending menus to 0x%08lx |%s|",From,From->Title,To,To->Title));

	for (Node = (WindowGlyphNode *) WindowGlyphList.mlh_Head; Node->Link.mln_Succ; Node = (WindowGlyphNode *) Node->Link.mln_Succ)
	{
		if (Node->Window == From)
		{
			GotIt = TRUE;
			Node->LendingTo = To;
			break;
		}
	}

	/* Don't create a new node if we're not lending the
	 * node to any window.
	 */
	if(!GotIt && To != NULL)
	{
		if (Node = (WindowGlyphNode *) AllocVecPooled (sizeof (WindowGlyphNode), MEMF_ANY | MEMF_PUBLIC | MEMF_CLEAR))
		{
			Node->Window = From;
			Node->LendingTo = To;

			AddTail ((struct List *) &WindowGlyphList, (struct Node *) Node);
		}
	}

	ReleaseSemaphore (&WindowGlyphSemaphore);
}

VOID
RegisterGlyphs (struct Window *Window, struct NewWindow *NewWindow, struct TagItem *Tags)
{
  if (NewWindow && !Tags)
  {
    if (NewWindow->Flags & WFLG_NW_EXTENDED)
    {
      struct ExtNewWindow *ExtNewWindow = (struct ExtNewWindow *) NewWindow;

      if (TypeOfMem (ExtNewWindow->Extension))
	Tags = ExtNewWindow->Extension;
    }
  }

  if (Tags)
  {
    struct Image *AmigaGlyph;

    if (AmigaGlyph = (struct Image *) GetTagData (WA_AmigaKey, NULL, Tags))
    {
      WindowGlyphNode *Node;

      if (Node = (WindowGlyphNode *) AllocVecPooled (sizeof (WindowGlyphNode), MEMF_ANY | MEMF_PUBLIC | MEMF_CLEAR))
      {
	Node->Window = Window;
	Node->AmigaGlyph = AmigaGlyph;

	ObtainSemaphore (&WindowGlyphSemaphore);

	AddTail ((struct List *) &WindowGlyphList, (struct Node *) Node);

	ReleaseSemaphore (&WindowGlyphSemaphore);
      }
    }
  }
}
