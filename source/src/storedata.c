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

#ifndef _STORAGE_H
#include "storage.h"
#endif	/* _STORAGE_H */

extern struct Library	*SysBase;
extern struct Library	*DOSBase;
extern struct Library	*UtilityBase;

STATIC LONG
LPrintf(LONG Error,BPTR FileHandle,STRPTR FormatString,...)
{
	if(Error == 0)
	{
		va_list VarArgs;

		va_start(VarArgs,FormatString);

		if(VFPrintf(FileHandle,FormatString,VarArgs) < 0)
			Error = IoErr();

		va_end(VarArgs);
	}

	return(Error);
}

/* Written beside Name and renamed over it only when complete: a failed
   save keeps the old file. */
#define TEMP_NAME "MagicMenu.prefs.tmp"

LONG
StoreData(STRPTR Name,STRPTR Type,LONG Version,struct StorageItem *Items,LONG NumItems,APTR DataPtr)
{
	STRPTR LocalBuffer;
	LONG Error;

	if(!(LocalBuffer = (STRPTR)AllocVec(1024 + strlen(Name) + sizeof(TEMP_NAME),MEMF_ANY)))
		Error = ERROR_NO_FREE_STORE;
	else
	{
		STRPTR TempName = &LocalBuffer[1024];
		BPTR FileHandle;

		strcpy(TempName,Name);
		strcpy(FilePart(TempName),TEMP_NAME);

		if(!Stricmp(TempName,Name))
			TempName = Name;

		if(!(FileHandle = Open(TempName,MODE_NEWFILE)))
			Error = IoErr();
		else
		{
			APTR That;
			LONG i,j,k,Len;
			STRPTR String;

			SetVBuf(FileHandle,NULL,BUF_FULL,1024);

			Error = LPrintf(0,FileHandle,"%s/%ld:\n",Type,Version);

			for(i = 0 ; i < NumItems ; i++)
			{
				That = (APTR)(((ULONG)DataPtr) + Items[i].si_Offset);

				Error = LPrintf(Error,FileHandle,"\t%s=",Items[i].si_Name);

				switch(Items[i].si_Type)
				{
					case SIT_UBYTE:

						Error = LPrintf(Error,FileHandle,"0x%02lx\n",*(UBYTE *)That);
						break;

					case SIT_WORD:

						Error = LPrintf(Error,FileHandle,"%ld\n",*(WORD *)That);
						break;

					case SIT_BOOLEAN:

						Error = LPrintf(Error,FileHandle,"%s\n",*(UBYTE *)That ? "Yes" : "No");
						break;

					case SIT_ULONG:

						Error = LPrintf(Error,FileHandle,"0x%08lx\n",*(ULONG *)That);
						break;

					case SIT_TEXT:

						String = (STRPTR)That;
						Len = strlen(String);

						/* Each pass can append four bytes,
						   then comes the terminator. */
						for(j = k = 0 ; k < 1023 - 3 && j < Len ; j++)
						{
							if(String[j] < ' ' || String[j] == '\"' || String[j] == '*' || (String[j] >= 127 && String[j] <= 160))
							{
								LocalBuffer[k++] = '\\';
								LocalBuffer[k++] = '0' + (String[j] >> 6);
								LocalBuffer[k++] = '0' + ((String[j] >> 3) & 7);
								LocalBuffer[k++] = '0' + (String[j] & 7);
							}
							else if (String[j] == '\\')
							{
								LocalBuffer[k++] = '\\';
								LocalBuffer[k++] = '\\';
							}
							else
							{
								LocalBuffer[k++] = String[j];
							}
						}

						LocalBuffer[k] = 0;

						Error = LPrintf(Error,FileHandle,"\"%s\"\n",LocalBuffer);

						break;
				}
			}

			Error = LPrintf(Error,FileHandle,"#\n");

			if(!Close(FileHandle))
				Error = IoErr();

			/* Rename() fails on an existing name, so the old
			   file goes first. Open() tells it from an empty
			   drawer, which DeleteFile() would remove too. If
			   Rename() fails then, TempName is the only copy
			   and stays. */
			if(Error == 0 && TempName != Name)
			{
				if(FileHandle = Open(Name,MODE_OLDFILE))
				{
					Close(FileHandle);

					if(!DeleteFile(Name))
						Error = IoErr();
				}
				else if(IoErr() != ERROR_OBJECT_NOT_FOUND)
					Error = IoErr();

				if(Error == 0 && !Rename(TempName,Name))
				{
					Error = IoErr();
					TempName = NULL;
				}
			}

			if(Error != 0 && TempName != NULL)
				DeleteFile(TempName);
		}

		FreeVec(LocalBuffer);
	}

	return(Error);
}
