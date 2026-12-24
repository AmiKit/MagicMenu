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

/* move.b d0,(a3)+ ; rts. An array of words, so it is at an even address. */
static const UWORD PutChProc[] = { 0x16C0, 0x4E75 };

VOID
SPrintf(STRPTR buffer,STRPTR formatString,...)
{
	va_list varArgs;

	va_start(varArgs,formatString);
	RawDoFmt(formatString,varArgs,(VOID (*)())PutChProc,buffer);
	va_end(varArgs);
}

STATIC LONG
GetLine(BPTR FileHandle,STRPTR Buffer)
{
	while(TRUE)
	{
		if(FGets(FileHandle,Buffer,1023) == NULL)
			return(IoErr() ? IoErr() : ERROR_KEY_NEEDS_ARG);	/* EOF: IoErr() is 0 */
		else
		{
			LONG Len;

			Len = strlen(Buffer);

			while(Len > 0 && Buffer[Len - 1] == '\n')
				Len--;

			if(Len > 0)
			{
				Buffer[Len] = 0;

				return(0);
			}
		}
	}
}

STATIC LONG
PrepareItem(APTR That,WORD Type,WORD Size,STRPTR String)
{
	if(Type == SIT_TEXT)
	{
		LONG Len;

		/* Without the opening quote (an empty value) the string
		   would be read past its end. */
		if(*String++ != '\"')
			return(ERROR_OBJECT_WRONG_TYPE);

		Len = strlen(String);

		if(Len > 0 && String[Len - 1] == '\"')
		{
			STRPTR There = (STRPTR)That;
			UBYTE c;

			String[Len - 1] = 0;

			Size--;

			while(Size > 0 && (c = *String++))
			{
				if(c == '\\')
				{
					if(c = *String++)
					{
						if(c == '\\')
							*There++ = c;
						else
						{
							if(c >= '0' && c <= '3' && String[0] >= '0' && String[0] <= '7' && String[1] >= '0' && String[1] <= '7')
							{
								*There++ = ((c & 3) << 6) + ((String[0] & 7) << 3) + (String[1] & 7);

								String += 2;
							}
							else
								return(ERROR_OBJECT_WRONG_TYPE);
						}
					}
					else
						return(ERROR_OBJECT_WRONG_TYPE);
				}
				else
					*There++ = c;

				Size--;
			}

			*There = 0;
		}
		else
			return(ERROR_OBJECT_WRONG_TYPE);
	}
	else if (Type == SIT_BOOLEAN)
	{
		BOOL Which;

		if(!Stricmp(String,"Yes"))
			Which = TRUE;
		else if (!Stricmp(String,"No"))
			Which = FALSE;
		else
			return(ERROR_OBJECT_WRONG_TYPE);

		*(UBYTE *)That = Which;
	}
	else
	{
		ULONG Value = 0;

		if(String[0] == '0' && String[1] == 'x')
		{
			UBYTE c;

			String += 2;

			while(c = *String++)
			{
				if(c <= '9')
					c = (c & 15);
				else
					c = (c & 15) + 9;

				Value = (Value * 16) + c;
			}
		}
		else
		{
			/* What StrToLong cannot parse stays zero:
			   rejecting the file would lose every other
			   setting. */
			StrToLong(String,(LONG *)&Value);
		}

		switch(Type)
		{
			case SIT_UBYTE:

				*(UBYTE *)That = Value;
				break;

			case SIT_WORD:

				*(WORD *)That = Value;
				break;

			case SIT_ULONG:

				*(ULONG *)That = Value;
				break;
		}
	}

	return(0);
}

/* A file with at least MinItems items is complete; the missing ones keep
   what DataPtr holds. */
LONG
RestoreData(STRPTR Name,STRPTR Type,LONG Version,struct StorageItem *Items,LONG NumItems,LONG MinItems,APTR DataPtr)
{
	STRPTR LocalBuffer;
	LONG NumFound = 0;
	LONG Error;

	if(!(LocalBuffer = (STRPTR)AllocVec(1024,MEMF_ANY)))
		Error = ERROR_NO_FREE_STORE;
	else
	{
		BPTR FileHandle;

		if(!(FileHandle = Open(Name,MODE_OLDFILE)))
			Error = IoErr();
		else
		{
			LONG ThisVersion;

			if(!(Error = GetLine(FileHandle,LocalBuffer)))
			{
				LONG Len;

				Len = strlen(LocalBuffer);

				Error = ERROR_OBJECT_WRONG_TYPE;

				if(!Strnicmp(LocalBuffer,Type,strlen(Type)) && LocalBuffer[Len - 1] == ':')
				{
					LocalBuffer[Len - 1] = 0;

					if(StrToLong(FilePart(LocalBuffer),&ThisVersion) > 0)
					{
						if(ThisVersion >= Version)
							Error = 0;
					}
				}
			}

			if(!Error)
			{
				STRPTR Buffer;
				LONG i;

				for(i = 0 ; i < NumItems ; i++)
					Items[i].si_Found = 0;

				while(!(Error = GetLine(FileHandle,LocalBuffer)))
				{
					Buffer = LocalBuffer;

					while(*Buffer == ' ' || *Buffer == '\t')
						Buffer++;

					if(LocalBuffer[0] == '#')
					{
						for(i = 0 ; i < NumItems ; i++)
						{
							if(Items[i].si_Found == 0 && NumFound < MinItems)
							{
								Error = ERROR_REQUIRED_ARG_MISSING;
								break;
							}
						}

						break;
					}
					else
					{
						STRPTR Argument = strchr(Buffer,'=');

						if(Argument == NULL)
						{
							Error = ERROR_KEY_NEEDS_ARG;
							break;
						}
						else
						{
							LONG Index = -1;

							*Argument++ = 0;

							for(i = 0 ; i < NumItems ; i++)
							{
								if(!Stricmp(Buffer,Items[i].si_Name))
								{
									Index = i;
									break;
								}
							}

							if(Index != -1)
							{
								if(Items[Index].si_Found++ > 0)
								{
									Error = ERROR_TOO_MANY_ARGS;
									break;
								}

								if(Error = PrepareItem((APTR)(((ULONG)DataPtr) + Items[Index].si_Offset),Items[Index].si_Type,Items[Index].si_Size,Argument))
									break;

								if(Index == 0 || Items[Index-1].si_Found)
									NumFound++;
							}
						}
					}
				}
			}

			Close(FileHandle);
		}

		FreeVec(LocalBuffer);
	}

	return(Error);
}
