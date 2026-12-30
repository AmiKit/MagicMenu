/* StoreData on a simulated volume (every way a save can fail must keep the old file), and
   RestoreData on an empty text value at the end of the line buffer (ASan). Exit 1 on failure. */
#include "storage.h"
#include "prefs.h"

struct FsFile Fs[8];
struct FsHandle Fh[4];
long FsIoErr, FsLimit;
int FsNoMem, FsCloseFail, FsRenameFail, FsNoSeek;

struct StorageItem PrefsStorage[] =
{
#include "prefsitems.h"
};

static int bad;
static struct MMPrefs P;

static void reset(void)
{
	int i;
	memset(Fs, 0, sizeof(Fs));
	for(i = 0; i < 4; i++) Fh[i].file = -1;
	FsIoErr = 0; FsLimit = -1; FsNoMem = FsCloseFail = FsRenameFail = FsNoSeek = 0;
}

static void put(const char *n, const char *d, int noDelete)
{
	int f; for(f = 0; Fs[f].used; f++);
	Fs[f].used = 1; Fs[f].noDelete = noDelete; strcpy(Fs[f].name, n); strcpy(Fs[f].data, d); Fs[f].len = strlen(d);
}

static const char *content(const char *n)	/* "-" = no such file, "NEW" = a complete StoreData file */
{
	static char b[16384]; int f = FsFind(n);
	if(f < 0) return "-";
	memcpy(b, Fs[f].data, Fs[f].len); b[Fs[f].len] = 0;
	if(!strncmp(b, "MagicMenu/", 10) && Fs[f].len > 2 && !strcmp(b + Fs[f].len - 2, "#\n")) return "NEW";
	return b;
}

static int files(void) { int i, n = 0; for(i = 0; i < 8; i++) n += Fs[i].used; return n; }

static void expect(const char *what, long err, long want, const char *n1, const char *c1, const char *n2, const char *c2, int nfiles)
{
	int ok = err == want && !strcmp(content(n1), c1) && (!n2 || !strcmp(content(n2), c2)) && files() == nfiles;
	printf("%s  %-44s error %3ld  %s=%s%s%s  files %d\n", ok ? "PASS" : "FAIL", what, err, n1, content(n1),
	       n2 ? "  tmp=" : "", n2 ? content(n2) : "", files());
	if(!ok) bad++;
}

#define SAVE(n) StoreData((STRPTR)(n), (STRPTR)"MagicMenu", MMPREFS_VERSION, PrefsStorage, ITEM_TABLE_SIZE(PrefsStorage), &P)
#define LOAD(p) RestoreData((STRPTR)E, (STRPTR)"MagicMenu", MMPREFS_VERSION, PrefsStorage, ITEM_TABLE_SIZE(PrefsStorage), MMPREFS_MIN_ITEMS, p)
#define E "ENVARC:MagicMenu.prefs"
#define T "ENVARC:MagicMenu.prefs.tmp"

int main(void)
{
	long err, len; char f[256];

	setvbuf(stdout, NULL, _IOLBF, 0);	/* the lines before an ASan abort must reach the pipe */

	reset(); err = SAVE(E);
	expect("first save, no old file", err, 0, E, "NEW", T, "-", 1);
	len = Fs[FsFind(E)].len;

	reset(); put(E, "OLD", 0); err = SAVE(E);
	expect("save over the old file", err, 0, E, "NEW", T, "-", 1);

	reset(); put(E, "OLD", 0); FsLimit = 200; err = SAVE(E);
	expect("disk full while writing", err, ERROR_DISK_FULL, E, "OLD", T, "-", 1);

	reset(); put(E, "OLD", 0); FsLimit = 3 + len - 1; err = SAVE(E);
	expect("disk full at the last byte", err, ERROR_DISK_FULL, E, "OLD", T, "-", 1);

	reset(); put(E, "OLD", 0); FsNoSeek = 1; err = SAVE(E);
	expect("a handler that cannot Seek()", err, 0, E, "NEW", T, "-", 1);

	reset(); put(E, "OLD", 0); FsNoSeek = 1; FsLimit = 200; err = SAVE(E);
	expect("... and the disk is full while writing", err, ERROR_DISK_FULL, E, "OLD", T, "-", 1);

	reset(); put(E, "OLD", 0); FsNoSeek = 2; FsLimit = 3 + len - 1; err = SAVE(E);
	expect("Seek() fails, as on a full FAT disk", err, ERROR_DISK_FULL, E, "OLD", T, "-", 1);

	reset(); put(E, "OLD", 0); FsCloseFail = 1; err = SAVE(E);
	expect("Close() fails", err, ERROR_SEEK_ERROR, E, "OLD", T, "-", 1);

	reset(); put(E, "OLD", 1); err = SAVE(E);
	expect("old file delete-protected", err, ERROR_DELETE_PROTECTED, E, "OLD", T, "-", 1);

	reset(); put(E, "OLD", 0); FsRenameFail = 1; err = SAVE(E);
	expect("Rename() fails after the delete", err, ERROR_DISK_FULL, E, "-", T, "NEW", 1);

	reset(); put(E, "OLD", 0); put(T, "STALE", 0); err = SAVE(E);
	expect("stale .tmp from an earlier failure", err, 0, E, "NEW", T, "-", 1);

	reset(); put(T, "OLD", 0); err = SAVE(T);
	expect("the file IS named MagicMenu.prefs.tmp", err, 0, T, "NEW", NULL, NULL, 1);

	reset(); put(T, "OLD", 0); FsLimit = 200; err = SAVE(T);
	expect("... and the disk is full: written in place", err, ERROR_DISK_FULL, T, "-", NULL, NULL, 0);

	reset(); err = SAVE("my.prefs");
	expect("relative name, no directory", err, 0, "my.prefs", "NEW", "MagicMenu.prefs.tmp", "-", 1);

	reset(); err = SAVE("Work:a/b/c.prefs");
	expect("name in a sub-directory", err, 0, "Work:a/b/c.prefs", "NEW", "Work:a/b/MagicMenu.prefs.tmp", "-", 1);

	reset(); FsNoMem = 1; err = SAVE(E);
	expect("no memory", err, ERROR_NO_FREE_STORE, E, "-", T, "-", 0);

	/* the round trip: what StoreData writes RestoreData reads back, with a value of its own in every item */
	reset(); memset(&P, 0, sizeof(P));
	{ int i; for(i = 0; i < ITEM_TABLE_SIZE(PrefsStorage); i++) {
	  struct StorageItem *it = &PrefsStorage[i]; UBYTE *p = (UBYTE *)&P + it->si_Offset;
	  if(*p) { printf("FAIL  %s has the field of another item\n", it->si_Name); bad++; }
	  memset(p, it->si_Type == SIT_BOOLEAN ? 1 : 'A' + i % 26, it->si_Type == SIT_TEXT ? 5 : it->si_Size); } }
	P.mmp_Enabled = 1; strcpy(P.mmp_KCKeyStr, "lcommand \"x\" \\ \xe9"); SAVE(E);
	{ struct MMPrefs Q; memset(&Q, 0, sizeof(Q));
	  err = LOAD(&Q);
	  int ok = err == 0 && !memcmp(&P, &Q, sizeof(Q));
	  printf("%s  round trip: error %ld, KCKeyStr |%s|\n", ok ? "PASS" : "FAIL", err, Q.mmp_KCKeyStr); if(!ok) bad++; }

	/* the oldest file ends before Transparency; one item less is a broken one */
	{ int n; for(n = MMPREFS_MIN_ITEMS ; n >= MMPREFS_MIN_ITEMS - 1 ; n--) {
	  long want = n == MMPREFS_MIN_ITEMS ? 0 : ERROR_REQUIRED_ARG_MISSING;
	  reset(); StoreData((STRPTR)E, (STRPTR)"MagicMenu", MMPREFS_VERSION, PrefsStorage, n, &P); err = LOAD(&P);
	  printf("%s  file with the first %d items: error %ld (want %ld)\n", err == want ? "PASS" : "FAIL", n, err, want);
	  if(err != want) bad++; } }

	/* empty text value on the longest line so far and the last line of the file, without a newline:
	   only there is the byte after its terminator one that FGets never wrote */
	reset(); snprintf(f, sizeof(f), "MagicMenu/%d:\n\t\t\t\t\t\t\t\t\t\tKCKeyStr=", MMPREFS_VERSION); put(E, f, 0);
	err = LOAD(&P);
	printf("%s  empty KCKeyStr= value: error %ld (want %d)\n", err == ERROR_OBJECT_WRONG_TYPE ? "PASS" : "FAIL", err, ERROR_OBJECT_WRONG_TYPE);
	if(err != ERROR_OBJECT_WRONG_TYPE) bad++;

	printf(bad ? "storetest: %d FAILED\n" : "storetest: all passed\n", bad);
	return bad != 0;
}
