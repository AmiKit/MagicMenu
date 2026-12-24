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
#define _SYSTEM_HEADERS_H 1

#include <dos/filehandler.h>
#include <dos/dosextens.h>
#include <dos/datetime.h>
#include <dos/dostags.h>
#include <dos/dosasl.h>
#include <dos/stdio.h>
#include <dos/rdargs.h>

#include <exec/execbase.h>
#include <exec/memory.h>

#include <intuition/intuitionbase.h>
#include <intuition/gadgetclass.h>
#include <intuition/imageclass.h>
#include <intuition/intuition.h>
#include <intuition/screens.h>

#include <graphics/videocontrol.h>
#include <graphics/gfxmacros.h>
#include <graphics/gfxbase.h>
#include <graphics/modeid.h>

#include <datatypes/datatypes.h>
#include <datatypes/pictureclass.h>

#include <libraries/commodities.h>
#include <libraries/gadtools.h>
#include <libraries/locale.h>
#include <libraries/asl.h>

#include <devices/inputevent.h>
#include <devices/input.h>

#include <hardware/blit.h>

#include <workbench/startup.h>
#include <workbench/workbench.h>

#include <gadgets/gradientslider.h>
#include <gadgets/colorwheel.h>

/* src/data.h declares the library bases; the proto/ headers would do it
   with stricter types. */
#define __NOLIBBASE__

#include <proto/commodities.h>
#include <proto/gadtools.h>
#include <proto/intuition.h>
#include <proto/graphics.h>
#include <proto/utility.h>
#include <proto/keymap.h>
#include <proto/locale.h>
#include <proto/layers.h>
#include <proto/input.h>
#include <proto/icon.h>
#include <proto/exec.h>
#include <proto/dos.h>
#include <proto/asl.h>
#include <proto/colorwheel.h>
#include <proto/datatypes.h>

/* amiga.lib functions are linked, they have no proto/ form. */
#include <clib/alib_protos.h>

#include <string.h>
#include <stdlib.h>
#include <stdarg.h>
#include <stddef.h>

#include <cybergraphx/cybergraphics.h>
#include <proto/cybergraphics.h>

#include "SDI_compiler.h"

/* The code uses NULL as an integer, which GCC 14+ rejects for libnix's
   (void*)0. */
#undef NULL
#define NULL 0L

/* Longword alignment for the remap tables in data.c; libnix's sys/cdefs.h
   has a function-like __aligned(x). */
#undef __aligned
#define __aligned __attribute__((aligned(4)))

#endif	/* _SYSTEM_HEADERS_H */
