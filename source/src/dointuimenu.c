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

/* WFLG_MENUSTATE: Intuition itself has the menu button. It holds back every
   OpenWindow() until the button is released, and with our menu open it would
   not hear of that. */
STATIC BOOL
MenuPossible (struct Window *Win)
{
  return (Win->MenuStrip && !(Win->Flags & (WFLG_RMBTRAP | WFLG_MENUSTATE)) && Win->ReqCount == 0);
}

BOOL
DoIntuiMenu (UWORD NewMenuMode, BOOL PopUp)
{
  struct Window *Win, *ZwWin;
  UWORD Code, Err;
  ENTER();
  /* Intuition anhalten. */
  IBaseLock = LockIBase (NULL);

  /* Ist gerade ein Fenster aktiv? */
  if (!(Win = IntuitionBase->ActiveWindow))
  {
    /* Falls nicht, die ganze Prozedur rückgängig machen. */
    UnlockIBase (IBaseLock);
    return (TRUE);
  }

  /* Leiht dem Fenster ein anderes seine Menüs? */
  if(V39)
  {
    struct Window *OtherGuy;

    /* The trap and the requesters of the window itself go first, as in
       Intuition. */
    if(!(Win->Flags & WFLG_RMBTRAP) && Win->ReqCount == 0 && (OtherGuy = FindLending(Win)))
    {
      SHOWMSG("menu lending active");

      D(("this window 0x%08lx |%s|",Win,Win->Title));

      Win = OtherGuy;

      D(("Other window 0x%08lx |%s|",Win,Win->Title));
    }
  }

  /* Ist mit diesem Fenster etwas zu machen? */
  if (!MenuPossible (Win))
  {
    /* Intuition wieder starten. */
    UnlockIBase (IBaseLock);
	LEAVE();
    return (FALSE);
  }

  /* Not earlier: while they are set, the patches wait for the menu. */
  MenWin = Win;
  MenScr = Win->WScreen;

  MenuMode = NewMenuMode & 3;	/* a file written by hand can hold any number */
  KeyboardMenu = (MenuMode == MODE_KEYBOARD);

  FirstSelectedMenu = NULL;
  LastSelectedMenu = NULL;
  FirstMenuNum = MENUNULL;
  MenuNum = NOMENU;
  ItemNum = NOITEM;
  SubItemNum = NOSUB;

  if (MenWin->IDCMPFlags & IDCMP_MENUVERIFY)
  {
    D(("has menuverify"));
    /* Nachricht verschicken (beinhaltet UnlockIBase()) */
    Code = MENUHOT;
    Err = SendIntuiMessage (IDCMP_MENUVERIFY, &Code, NULL, MenWin, IBaseLock, TRUE);

    if (Code == MENUCANCEL || Err != SENDINTUI_OK)
    {
      D(("code=%ld err=%ld", Code, Err));
      EndIntuiMenu (FALSE);
	  LEAVE();
      return (TRUE);
    }

    D(("get going again"));
  }
  else
    UnlockIBase (IBaseLock);

  /* Das Menü wird jetzt endlich aktiv; Operationen in diesem
   * Bildschirm, in diesem Fenster, in diesem Menü werden
   * warten müssen.
   */
  ObtainSemaphore (MenuActSemaphore);

  IBaseLock = LockIBase (NULL);

  /* The application had up to 3 s for MENUVERIFY: it could swap its menu
     strip or close the window. */
  if (!RealWindow (MenWin) || !MenuPossible (MenWin))
  {
    UnlockIBase (IBaseLock);
    EndIntuiMenu (TRUE);
    LEAVE();
    return (TRUE);
  }

  /* A new window at the same address can be on another screen. */
  MenScr = MenWin->WScreen;
  MenStrip = MenWin->MenuStrip;

  /* Jetzt werden alle inaktiven Fenster des Bildschirms
   * benachrichtigt, die IDCMP_MENUVERIFY gesetzt haben.
   */

  for (ZwWin = MenScr->FirstWindow; ZwWin != NULL; ZwWin = ZwWin->NextWindow)
  {
    if (ZwWin != MenWin && (ZwWin->IDCMPFlags & IDCMP_MENUVERIFY))
    {
      /* Nachricht verschicken; fire and forget. */
      Code = MENUWAITING;
      SendIntuiMessage (IDCMP_MENUVERIFY, &Code, NULL, ZwWin, NULL, FALSE);
    }
  }

  /* Das war die letzte Handlung, zu der Intuition
   * gesperrt werden mußte.
   */
  UnlockIBase (IBaseLock);

  MenWin->Flags |= WFLG_MENUSTATE;

  GlobalLastWinDMREnable = (MenWin->DMRequest != NULL);

  HelpPressed = FALSE;

  /* Before the layers are locked: a commodity that waits for them inside the
     input stream holds the semaphore this needs. */
  ChangeBrokerSetup ();

  if (IsBlocking)
  {
    /* First, see MMObtainGIRPort: from here on nobody may wait for them
       on the input.device. */
    LayersLocked = TRUE;
    LockLayerInfo (&MenScr->LayerInfo);
    LockLayers (&MenScr->LayerInfo);
  }

  ResetMenu (MenStrip, TRUE);

  if (DrawMenuStrip (PopUp, ((PopUp) ? AktPrefs.mmp_PULook : AktPrefs.mmp_PDLook), TRUE))
  {
    SelectSpecial = (MenuMode == MODE_SELECT);
    ProcessIntuiMenu ();
  }

  CleanUpMenu ();

  ResetMenu (MenStrip, FALSE);

  /* Intuition gives an IECLASS_MENULIST to the active window, whatever its
     ie_EventAddress says. That is another one when the menu is lent, or when
     a program has activated its own window while the menu was open. */
  if(IntuitionBase->ActiveWindow != MenWin)
  {
    Code = FirstMenuNum;

    IBaseLock = LockIBase (NULL);
    if (RealWindow (MenWin))
      SendIntuiMessage ((HelpPressed) ? IDCMP_MENUHELP : IDCMP_MENUPICK, &Code, MenWin, MenWin, NULL, FALSE);
    UnlockIBase (IBaseLock);
  }
  /* Das hier ist der Knackpunkt. Das Fenster kann verschwinden (!) bevor
   * die IntuiMessage erzeugt und ausgeliefert ist. Vielleicht wäre es
   * besser, die IntuiMessage selbst zu erzeugen und auszuliefern.
   *
   * Eigentlich nicht. Intuition ist schlau genug, damit klarzukommen.
   */
  else
  {
    struct InputEvent Pick;

    D(("sending with window 0x%08lx |%s|",MenWin,MenWin->Title));

    memset (&Pick, 0, sizeof (Pick));
    Pick.ie_Class = (HelpPressed) ? IECLASS_MENUHELP : IECLASS_MENULIST;
    Pick.ie_Code = FirstMenuNum;
    Pick.ie_EventAddress = MenWin;
    Pick.ie_Qualifier = PeekQualifier ();
    WriteEvent (&Pick);
  }

  /* Jetzt kommt die letzte Maßnahme. Die Fenster, die vorher die
   * MENUVERIFY/MENUWAITING-Nachricht bekommen hatten, erhalten jetzt
   * noch MOUSEBUTTONS/MENUUP.
   */

  IBaseLock = LockIBase (NULL);

  for (ZwWin = MenScr->FirstWindow; ZwWin != NULL; ZwWin = ZwWin->NextWindow)
  {
    if (ZwWin != MenWin && (ZwWin->IDCMPFlags & (IDCMP_MENUVERIFY | IDCMP_MOUSEBUTTONS)) == (IDCMP_MENUVERIFY | IDCMP_MOUSEBUTTONS))
    {
      /* Nachricht verschicken; fire and forget. */
      Code = MENUUP;
      SendIntuiMessage (IDCMP_MOUSEBUTTONS, &Code, NULL, ZwWin, NULL, FALSE);
    }
  }

  UnlockIBase (IBaseLock);

  /* Before EndIntuiMenu releases MenuActSemaphore: then another task can
     already be reading them. */
  FlushVacatedWindows ();
  FreeShadowBuffer ();

  EndIntuiMenu (TRUE);

  LEAVE();
  return (TRUE);
}
