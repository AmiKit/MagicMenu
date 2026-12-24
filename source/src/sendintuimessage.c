/***************************************************************************

 MagicMenu - The Intuition Menus Enhancer
 Copyright (C) 1993-1997 by Martin Korndörfer
 Copyright (C) 1997-2001 by Olaf 'Olsen' Barthel
 Copyright (C) 2001-2009 by Stephan Rupprecht, Jens Langner
 Copyright (C) 2009      by MagicMenu Open Source Team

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

UWORD
SendIntuiMessage (
		   ULONG Class,
		   UWORD * Code,
		   APTR IAddress,
		   struct Window *ReceivingWindow,
		   ULONG IntuiLock,
		   BOOL WaitForReply)
{
  struct IntuiMessage *Sent;
  ULONG TimeMask;
  ULONG ReplyMask;
  UWORD Result;
  struct Message *Message;
  ULONG Signals;
  BOOL Done;

  ENTER();

  if (!(Sent = AllocVecPooled (sizeof (struct ExtIntuiMessage), MEMF_PUBLIC | MEMF_CLEAR)))
  {
	LEAVE();
    if (WaitForReply)
      UnlockIBase (IntuiLock);

    return (SENDINTUI_NOPORT);
  }

  Sent->ExecMessage.mn_Node.ln_Type = NT_MESSAGE;
  Sent->ExecMessage.mn_Length = sizeof (struct IntuiMessage) - sizeof (struct Message);		/* Intuition macht's auch so... */
  Sent->ExecMessage.mn_ReplyPort = IMsgReplyPort;

  Sent->Class = Class;
  Sent->Code = *Code;
  Sent->Qualifier = PeekQualifier () | IEQUALIFIER_RELATIVEMOUSE;
  Sent->IAddress = IAddress;

  CurrentTime (&Sent->Seconds, &Sent->Micros);

  if (!(ReceivingWindow->IDCMPFlags & IDCMP_DELTAMOVE))
  {
    Sent->MouseX = ReceivingWindow->MouseX;
    Sent->MouseY = ReceivingWindow->MouseY;
  }

  Sent->IDCMPWindow = ReceivingWindow;

  Result = SENDINTUI_OK;

  Forbid ();

  /* The flags as well: a window that gives up its IDCMP has them at 0 first,
     then the port is emptied and deleted. A message in between would be lost. */
  if (ReceivingWindow->UserPort && (ReceivingWindow->IDCMPFlags & Class))
  {
    PutMsg (ReceivingWindow->UserPort, Sent);
    IMsgReplyCount++;
  }
  else
  {
    /* Permit() first: FreeVecPooled may Wait. Sent is still ours. */
    Permit ();

    if (WaitForReply)
      UnlockIBase (IntuiLock);

    FreeVecPooled (Sent);
	LEAVE();
    return(Result);	/* Es kann keine Antwort geben. */
  }

  Permit ();

  if (WaitForReply)
  {
    UnlockIBase (IntuiLock);

    TimeMask = PORTMASK (TimerPort);
    ReplyMask = PORTMASK (IMsgReplyPort);

    StartTimeRequest (TimerIO, 3, 0);

    Done = FALSE;

    do
    {
      Signals = Wait (ReplyMask | TimeMask);

      if (Signals & ReplyMask)
      {
	while (Message = GetMsg (IMsgReplyPort))
	{
	  /* Sent begins with its ExecMessage: the same address seen
	     through two types. */
	  if (Message == (struct Message *)Sent)
	  {
	    Done = TRUE;

	    *Code = Sent->Code;
	  }

	  FreeVecPooled (Message);
	  IMsgReplyCount--;
	}

	if (Done)
	  break;
      }

      if (Signals & TimeMask)
      {
	Done = TRUE;

	Result = SENDINTUI_TIMEOUT;
      }
    }
    while (!Done);

    StopTimeRequest (TimerIO);
  }
  LEAVE();
  return (Result);
}
