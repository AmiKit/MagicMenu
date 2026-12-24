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

#include <exec/memory.h>
#include <exec/semaphores.h>
#include <exec/execbase.h>

#include <clib/alib_protos.h>
#include <clib/exec_protos.h>

#include <pragmas/exec_pragmas.h>

#include <string.h>

#include <SDI_compiler.h>

extern struct ExecBase *SysBase;


/* amiga.lib's pools: exec has none below V39. */

STATIC struct SignalSemaphore MemorySemaphore;
STATIC APTR MemoryPool;

APTR
AllocVecPooled (ULONG Size, ULONG Flags)
{
  ULONG *Chunk;

  if (!Size)
    return (NULL);

  Size = (Size + 7) & ~7;

  ObtainSemaphore (&MemorySemaphore);
  Chunk = LibAllocPooled (MemoryPool, sizeof (ULONG) + Size);
  ReleaseSemaphore (&MemorySemaphore);

  if (Chunk)
  {
    *Chunk++ = sizeof (ULONG) + Size;

    if (Flags & MEMF_CLEAR)
      memset (Chunk, 0, Size);
  }

  return (Chunk);
}

VOID
FreeVecPooled (APTR Memory)
{
  if (Memory)
  {
    ULONG *Chunk = Memory;

    ObtainSemaphore (&MemorySemaphore);
    LibFreePooled (MemoryPool, &Chunk[-1], Chunk[-1]);
    ReleaseSemaphore (&MemorySemaphore);
  }
}

/* With everything in it. Nobody is inside the patches any more. */
VOID
MemoryExit (VOID)
{
  if (MemoryPool)
    LibDeletePool (MemoryPool);
}

BOOL
MemoryInit (VOID)
{
  InitSemaphore (&MemorySemaphore);

  MemoryPool = LibCreatePool (MEMF_ANY | MEMF_PUBLIC, 8192, 8192);

  return (MemoryPool!=NULL);
}
