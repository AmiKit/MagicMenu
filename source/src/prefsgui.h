/*
** MagicMenu - The Intuition Menus Enhancer
**
** Shared declarations between edit.c (logic) and prefsgui.c (MUI GUI).
** See the copyright header in prefsgui.c.
*/

#ifndef PREFSGUI_H
#define PREFSGUI_H

/* edit.c globals the GUI binds to. */
extern STRPTR VersTag;
extern struct MMPrefs InitialPrefs;
extern struct MMPrefs CurrentPrefs;
extern struct MMPrefs TestPrefs;
extern BOOL TestPrefsValid;
extern BOOL GotPens;
extern BOOL ScreenIsTrueColour;
extern UBYTE CX_PopKey[200];
extern WORD WhichPen;
extern struct BitMap *SampleMenu;
/* The screen the editor runs on: its own one, or the locked public screen
   (the PUBSCREEN tooltype). */
extern struct Screen *PubScreen;
/* edit.c's requesters open over this; set while the GUI window exists. */
extern struct Window *Window;
extern LONG SampleMenuWidth, SampleMenuHeight;

/* edit.c logic the GUI calls. */
STRPTR GetString(ULONG ID);
VOID SPrintf(STRPTR buffer, STRPTR formatString, ...);
VOID ShowError(LONG ID, LONG Error);
LONG ReadPrefs(STRPTR Name, struct MMPrefs *HerePlease);
LONG WritePrefs(STRPTR Name, struct MMPrefs *ThisPlease);
VOID NewPrefs(struct MMPrefs *Prefs);
BOOL AskPrefs(struct MMPrefs *Prefs, STRPTR CxPopKey);
VOID AddIcon(STRPTR Name);
VOID UpdateSample(struct MMPrefs *Prefs);
LONG ScreenColourDepth(struct Screen *Screen);

/* From prefsgui.c. edit.c compares the pointer and shows this text without
   the MSG_SETUP_FAILURE_TXT format. */
extern char ScreenTooSmall[];

/* prefsgui.c entry points used by edit.c. */
STRPTR MUIGUI_Open(VOID);
VOID MUIGUI_Loop(struct WBStartup *StartupMsg);
VOID MUIGUI_Close(VOID);

#endif /* PREFSGUI_H */
