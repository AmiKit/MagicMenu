/* Host shim for src/storage.c and src/storedata.c with a small simulated AmigaDOS volume: the calls
   StoreData and RestoreData make, with the autodoc semantics (Rename fails on an existing name,
   DeleteFile on a missing or delete-protected one; FGets: NULL at EOF with IoErr() 0). What is written goes
   through a buffer as in the real one: of a full disk only VFPrintf() tells, when it had to empty the buffer. */
#ifndef FSSHIM_H
#define FSSHIM_H
#define _SYSTEM_HEADERS_H 1
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <stdarg.h>
#include <stddef.h>

typedef unsigned long ULONG;
typedef long LONG;
typedef unsigned short UWORD;
typedef short WORD;
typedef unsigned char UBYTE;
typedef short BOOL;
typedef unsigned char *STRPTR;
typedef void *APTR;
typedef void VOID;
typedef long BPTR;
struct Message { char pad[20]; };
#define STATIC static
#define TRUE 1
#define FALSE 0
#undef NULL
#define NULL 0L
#define MEMF_ANY 0
#define MODE_OLDFILE 1005
#define MODE_NEWFILE 1006
#define OFFSET_CURRENT 0
#define BUF_FULL 1
#define ERROR_NO_FREE_STORE 103
#define ERROR_REQUIRED_ARG_MISSING 116
#define ERROR_KEY_NEEDS_ARG 117
#define ERROR_TOO_MANY_ARGS 118
#define ERROR_OBJECT_EXISTS 203
#define ERROR_OBJECT_NOT_FOUND 205
#define ERROR_OBJECT_WRONG_TYPE 212
#define ERROR_ACTION_NOT_KNOWN 209
#define ERROR_DISK_FULL 221
#define ERROR_DELETE_PROTECTED 222
#define ERROR_SEEK_ERROR 219

struct FsFile { char name[128]; char data[16384]; long len; int used, noDelete; };
struct FsHandle { int file; long pos, pend; };	/* pend: bytes in the buffer */
extern struct FsFile Fs[8];
extern struct FsHandle Fh[4];
extern long FsIoErr, FsLimit;	/* FsLimit: bytes the volume takes in all, -1 = unlimited */
extern int FsNoMem, FsCloseFail, FsRenameFail, FsNoSeek;	/* FsNoSeek 1: the handler does not know Seek(), 2: Seek() fails */

static inline int FsFind(const char *n) { int i; for(i = 0; i < 8; i++) if(Fs[i].used && !strcasecmp(Fs[i].name, n)) return i; return -1; }
static inline long FsUsed(void) { long t = 0; int i; for(i = 0; i < 8; i++) if(Fs[i].used) t += Fs[i].len; return t; }

static inline APTR AllocVec(ULONG n, ULONG f) { (void)f; if(FsNoMem) return 0; unsigned char *p = malloc(n); if(p) memset(p, 0xAA, n); return p; }
static inline void FreeVec(APTR p) { free(p); }
static inline LONG IoErr(void) { return FsIoErr; }
static inline BPTR Open(STRPTR n, LONG m)
{
	int f = FsFind((char *)n), h;
	if(m == MODE_OLDFILE && f < 0) { FsIoErr = ERROR_OBJECT_NOT_FOUND; return 0; }
	if(m == MODE_NEWFILE)
	{
		if(f < 0) { for(f = 0; f < 8 && Fs[f].used; f++); if(f == 8) abort(); memset(&Fs[f], 0, sizeof(Fs[f])); Fs[f].used = 1; strcpy(Fs[f].name, (char *)n); }
		Fs[f].len = 0;
	}
	for(h = 0; h < 4 && Fh[h].file >= 0; h++); if(h == 4) abort();
	Fh[h].file = f; Fh[h].pos = Fh[h].pend = 0;
	return h + 1;
}
static inline LONG Flush(BPTR fh)
{
	struct FsHandle *H = &Fh[fh - 1]; long room = FsLimit < 0 ? H->pend : FsLimit - FsUsed();
	if(room > H->pend) room = H->pend;
	if(room > 0) Fs[H->file].len += room;
	H->pend = 0; return 1;
}
static inline LONG Seek(BPTR fh, LONG o, LONG m)
{
	(void)o; (void)m;
	FsIoErr = FsNoSeek == 1 ? ERROR_ACTION_NOT_KNOWN : FsNoSeek ? ERROR_SEEK_ERROR : 0;
	return FsNoSeek == 1 ? 0 : FsNoSeek ? -1 : Fs[Fh[fh - 1].file].len;
}
static inline LONG Close(BPTR fh) { Flush(fh); Fh[fh - 1].file = -1; if(FsCloseFail) { FsIoErr = ERROR_SEEK_ERROR; return 0; } return 1; }
static inline LONG DeleteFile(STRPTR n)
{
	int f = FsFind((char *)n);
	if(f < 0) { FsIoErr = ERROR_OBJECT_NOT_FOUND; return 0; }
	if(Fs[f].noDelete) { FsIoErr = ERROR_DELETE_PROTECTED; return 0; }
	Fs[f].used = 0; return 1;
}
static inline LONG Rename(STRPTR o, STRPTR n)
{
	int f = FsFind((char *)o);
	if(FsRenameFail) { FsIoErr = ERROR_DISK_FULL; return 0; }
	if(f < 0) { FsIoErr = ERROR_OBJECT_NOT_FOUND; return 0; }
	if(FsFind((char *)n) >= 0) { FsIoErr = ERROR_OBJECT_EXISTS; return 0; }
	strcpy(Fs[f].name, (char *)n); return 1;
}
static inline LONG SetVBuf(BPTR f, STRPTR b, LONG t, LONG s) { (void)f; (void)b; (void)t; (void)s; return 0; }
static inline LONG VFPrintf(BPTR fh, STRPTR fmt, va_list a)
{
	struct FsHandle *H = &Fh[fh - 1]; struct FsFile *F = &Fs[H->file];
	long n = vsnprintf(F->data + F->len + H->pend, 2048, (char *)fmt, a), want = F->len + (H->pend += n);
	if(H->pend < 1024) return n;
	Flush(fh); FsIoErr = 0; return F->len < want ? -1 : n;
}
static inline STRPTR FGets(BPTR fh, STRPTR buf, ULONG len)
{
	struct FsHandle *H = &Fh[fh - 1]; struct FsFile *F = &Fs[H->file]; ULONG n = 0;
	if(H->pos >= F->len) { FsIoErr = 0; return (STRPTR)0; }
	while(n < len - 1 && H->pos < F->len) { unsigned char c = F->data[H->pos++]; buf[n++] = c; if(c == '\n') break; }
	buf[n] = 0;
	return buf;
}
static inline LONG Stricmp(STRPTR a, STRPTR b) { return strcasecmp((char *)a, (char *)b); }
static inline LONG Strnicmp(STRPTR a, STRPTR b, LONG n) { return strncasecmp((char *)a, (char *)b, n); }
static inline STRPTR FilePart(STRPTR p) { STRPTR r = p; for(; *p; p++) if(*p == '/' || *p == ':') r = p + 1; return r; }
static inline LONG StrToLong(STRPTR s, LONG *v)
{
	STRPTR p = s; long sign = 1, x = 0, d = 0;
	while(*p == ' ' || *p == '\t') p++;
	if(*p == '-') { sign = -1; p++; } else if(*p == '+') p++;
	while(*p >= '0' && *p <= '9') { x = x * 10 + (*p++ - '0'); d++; }
	if(!d) { *v = 0; return -1; }
	*v = sign * x; return p - s;
}
#define strlen(s) strlen((const char *)(s))
#define strcpy(d, s) strcpy((char *)(d), (const char *)(s))
#endif
