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

#ifndef SDI_COMPILER_H
#include <SDI_compiler.h>
#endif

/* main.c */
/* The built-in text goes along, so only the texts in use are linked. */
#define GetString(id) GetCatalogText(id, (STRPTR)id##_STR)
VOID Activate(VOID);
VOID Deactivate(VOID);
VOID ClearRemember(struct Window *Win);
BOOL UpdateRemember(struct Window *Window);
VOID ResetMenu(struct Menu *Menu, BOOL MenNull);
VOID CleanUpMenu(VOID);
BOOL MenuSelected(BOOL LastSelect);
BOOL CheckCxMsgAct(CxMsg *Msg, BOOL *Cancel);
VOID ProcessIntuiMenu(VOID);
VOID EndIntuiMenu(BOOL ReleaseMenuAct);
BOOL CheckCxMsg(CxMsg *Msg);
BOOL CheckMMMsgPort(struct MMMessage *MMMsg);
BOOL RealWindow(struct Window *ThisWindow);
BOOL RealWindowLocked(struct Window *ThisWindow);
VOID ProcessCommodity(VOID);
VOID StopPrefs(VOID);
VOID CheckArguments(struct WBStartup *startupMsg);
BOOL LoadPrefs(char *Name, BOOL Report);
VOID ResetBrokerSetup(VOID);
VOID ChangeBrokerSetup(VOID);
BOOL SetupMenuActiveData(VOID);
VOID CloseAll(VOID);
VOID Complain(char *ErrTxt);
VOID ErrorPrc(char *ErrTxt);
int main(int argc, char **argv);

/* misc.c */
ULONG __ASM SAVEDS MMOpenWindow(REG (a0,struct NewWindow *NW));
ULONG __ASM SAVEDS MMOpenWindowTagList(REG (a0,struct NewWindow *NW), REG (a1, struct TagItem *TI));
ULONG __ASM SAVEDS MMClearMenuStrip(REG (a0,struct Window *W));
ULONG __ASM SAVEDS MMSetMenuStrip(REG (a0,struct Window *W), REG (a1,struct Menu *MI));
ULONG __ASM SAVEDS MMResetMenuStrip(REG (a0,struct Window *W), REG (a1,struct Menu *MI));
ULONG __ASM SAVEDS MMCloseWindow(REG (a0, struct Window *W));
ULONG __ASM SAVEDS MMActivateWindow(REG (a0,struct Window *W));
ULONG __ASM SAVEDS MMWindowToFront(REG (a0,struct Window *W));
ULONG __ASM SAVEDS MMWindowToBack(REG (a0,struct Window *W));
ULONG __ASM SAVEDS MMModifyIDCMP(REG (a0,struct Window *window), REG (d0,ULONG flags));
ULONG __ASM SAVEDS MMOffMenu(REG (a0,struct Window *window), REG (d0,ULONG number));
ULONG __ASM SAVEDS MMOnMenu(REG (a0,struct Window *window), REG (d0,ULONG number));
struct RastPort *__ASM SAVEDS MMObtainGIRPort(REG (a0,struct GadgetInfo *GInfo));
ULONG __ASM SAVEDS MMRefreshWindowFrame(REG (a0,struct Window *W));
ULONG __ASM SAVEDS MMSetWindowTitles(REG (a0,struct Window *W), REG (a1,STRPTR WindowTitle), REG (a2,STRPTR ScreenTitle));
ULONG __ASM SAVEDS MMOpenScreen(REG (a0,struct NewScreen *NS));
ULONG __ASM SAVEDS MMOpenScreenTagList(REG (a0,struct NewScreen *NS), REG (a1,struct TagItem *TI));
ULONG __ASM SAVEDS MMCloseScreen(REG (a0,struct Screen *S));
ULONG __ASM SAVEDS MMScreenToFront(REG (a0,struct Screen *S));
ULONG __ASM SAVEDS MMScreenToBack(REG (a0,struct Screen *S));
ULONG __ASM SAVEDS MMScreenDepth(REG (a0,struct Screen *S), REG (d0,ULONG flags), REG (a1,ULONG reserved));
LONG __ASM SAVEDS MMLendMenus(REG (a0,struct Window *FromWindow), REG (a1,struct Window *ToWindow));
VOID MakeRemappedImage(BOOL *good, struct Image **DestImage, struct Image *SrcImage, UWORD Depth, UBYTE *RemapArray);
VOID FreeRemappedImage(struct Image *Image);
VOID StartTimeRequest(struct timerequest *TimeRequest, ULONG Seconds, ULONG Micros);
VOID StopTimeRequest(struct timerequest *TimeRequest);
BOOL CheckEnde(void);
void disposeBitMap(struct BitMap *BitMap, BOOL IsChipMem);
struct BitMap *allocBitMap(LONG Depth, LONG Width, LONG Height, struct BitMap *Friend, BOOL WantChipMem);
void FreeRPort(struct BitMap *BitMap, struct Layer_Info *LayerInfo, struct Layer *Layer, struct BackgroundCover **BackgroundCoverPtr);
extern struct Hook NoFillHook;
BOOL InstallRPort(LONG Left, LONG Top, LONG Width, LONG Height, struct RastPort **RastPortPtr, struct BitMap **BitMapPtr, struct Layer_Info **LayerInfoPtr, struct Layer **LayerPtr, struct ClipRect **ClipRectPtr, struct BackgroundCover **BackgroundCoverPtr, LONG Level);
void SwapRPortClipRect(struct RastPort *RPort, struct ClipRect *ClipRect);
struct ClipRect *GetClipRect(struct BitMap *BitMap, LONG x1, LONG y1, LONG x2, LONG y2);
void CheckDispClipVisible(WORD MinX, WORD MinY, WORD Width, WORD Height);
void Draw3DRect(struct RastPort *rp, LONG x, LONG y, LONG Width, LONG Height, BOOL Upward, BOOL DoubleBorder);
void DrawSmooth3DRect(struct RastPort *rp, LONG x, LONG y, LONG Width, LONG Height);
void DrawNormRect(struct RastPort *rp, LONG x, LONG y, LONG Width, LONG Height);
void GhostRect(struct RastPort *rp, LONG x, LONG y, LONG Width, LONG Height);
void CompRect(struct RastPort *rp, LONG x, LONG y, LONG Width, LONG Height);
VOID HiRect(struct RastPort *rp, LONG x, LONG y, LONG Width, LONG Height, BOOL Highlighted, struct BackgroundCover *bgc);
VOID WriteEvent(struct InputEvent *Event);
VOID MoveMouse(LONG NewX, LONG NewY, struct InputEvent *Event, struct Screen *Scr);
VOID SPrintf(STRPTR buffer, STRPTR formatString, ...);
VOID SetPens(struct RastPort *RPort, ULONG FgPen, ULONG BgPen, ULONG DrawMode);
LONG GetDrawMode(struct RastPort *rp);
LONG GetFgPen(struct RastPort *rp);
VOID SetFgPen(struct RastPort *rp, LONG pen);
VOID SetDrawMode(struct RastPort *rp, LONG mode);
VOID SetDrawMask(struct RastPort *rp, LONG mask);
ULONG GetBitMapDepth(struct BitMap *BitMap);
VOID SafeObtainSemaphoreShared(struct SignalSemaphore *Semaphore);
VOID DrawLine(struct RastPort *rp, LONG x0, LONG y0, LONG x1, LONG y1);
VOID DrawLinePairs(struct RastPort *rp, LONG totalPairs, LONG left, LONG top, ...);
VOID PlaceText(struct RastPort *RPort, LONG Left, LONG Top, STRPTR String);
LONG AllocateColour(struct ColorMap *ColorMap, ULONG Red, ULONG Green, ULONG Blue);
BOOL AllocateShadowBuffer(LONG width, LONG height);
VOID FillBackground(struct RastPort *rp, LONG minX, LONG minY, LONG maxX, LONG maxY, struct BackgroundCover *bgc);
VOID DeleteBackgroundCover(struct BackgroundCover *bgc);
struct BackgroundCover *CreateBackgroundCover(struct BitMap *friend, LONG left, LONG top, LONG width, LONG height,BOOL strip);
LONG AddShadowSize(LONG Left, LONG Top, LONG *Width, LONG *Height);
VOID DrawBoxShadow(struct BitMap *Under, LONG Left, LONG Top, struct RastPort *RPort, LONG BoxWidth, LONG BoxHeight, LONG Width, LONG Height, LONG ShadowSize);
VOID FreeShadowBuffer(VOID);
VOID RestartSettling(VOID);
BOOL SelectionColourOn(BOOL PopUp);
VOID FlushVacatedWindows(VOID);
ULONG ElapsedMillis(ULONG FromSecs,ULONG FromMicros,ULONG ToSecs,ULONG ToMicros);
BOOL CenterOn(BOOL PopUp);
BOOL SeparatorGap(BOOL PopUp);
BOOL MarkSubOn(BOOL PopUp);
BOOL DblBorderOn(BOOL PopUp);
BOOL DrawFramesOn(BOOL PopUp);
BOOL CastShadowsOn(BOOL PopUp);
VOID HighlightBackground(struct RastPort *rp, LONG minX, LONG minY, LONG maxX, LONG maxY, struct BackgroundCover *bgc);

/* wedge.c */
VOID RemovePatches(VOID);
VOID WaitPatches(VOID);
BOOL InstallPatches(VOID);
BOOL AllPatchesOnTop(VOID);

/* windowglyphs.c */
VOID WindowGlyphInit(VOID);
VOID DiscardWindowGlyphs(struct Window *Window);
VOID ObtainGlyphs(struct Window *Window, struct Image **TickGlyph, struct Image **AmigaGlyph);
struct Window *FindLending(struct Window *From);
VOID RegisterLending(struct Window *From, struct Window *To);
VOID RegisterGlyphs(struct Window *Window, struct NewWindow *NewWindow, struct TagItem *Tags);

/* memory.c */
APTR AllocVecPooled(ULONG Size, ULONG Flags);
VOID FreeVecPooled(APTR Memory);
VOID MemoryExit(VOID);
BOOL MemoryInit(VOID);

/* menuboxes.c */
VOID LocalPrintIText(struct RastPort *rp, struct IntuiText *itext, WORD left, WORD top);
VOID DrawMenuItem(struct RastPort *rp, struct MenuItem *Item, LONG x, LONG y, UWORD CmdOffs, BOOL GhostIt, BOOL Highlighted, WORD Left, WORD Width);
VOID RedrawItem(struct MenuItem *Item, BOOL Sub);
BOOL DrawHiItem(struct MenuItem *Item, BOOL Sub);
VOID DrawNormItem(struct MenuItem *Item, BOOL Sub);
VOID CleanUpMenuSubBox(VOID);
VOID DrawMenuSubBoxContents(struct MenuItem *Item, struct RastPort *RPort, UWORD Left, UWORD Top);
VOID DrawMenuSubBox(struct MenuItem *Item, BOOL ActivateItem);
VOID CleanUpMenuBox(VOID);
VOID DrawMenuBoxContents(struct RastPort *RPort, UWORD Left, UWORD Top);
VOID DrawMenuBox(struct Menu *Menu, BOOL ActivateItem);
VOID DrawHiMenu(struct Menu *Menu);
VOID DrawNormMenu(struct Menu *Menu);
VOID CleanUpMenuStrip(VOID);
VOID ChangeAktSubItem(struct MenuItem *NewItem, UWORD NewSubItemNum);
VOID ChangeAktItem(struct MenuItem *NewItem, UWORD NewItemNum);
BOOL FindItemChar(UBYTE Search, BOOL *Single, BOOL Sub);
UWORD SelectNextItem(WORD NeuItemNum, BOOL Sub);
UWORD SelectPrevItem(WORD NeuItemNum, BOOL Sub);
VOID ChangeAktMenu(struct Menu *NewMenu, UWORD NewMenuNum);
BOOL FindMenuChar(UBYTE Search, BOOL *Single);
UWORD SelectNextMenu(WORD NeuMenuNum);
UWORD SelectPrevMenu(WORD NeuMenuNum);
BOOL LookMouse(BOOL NewSelect);
VOID DrawMenuStripContents(struct RastPort *RPort, UWORD Left, UWORD Top);
VOID SetMCPens(BOOL Vanilla);
BOOL DrawMenuStrip(BOOL PopUp, UBYTE NewLook, BOOL ActivateMenu);
VOID Shoot(VOID);

/* dointuimenu.c */
BOOL DoIntuiMenu(UWORD NewMenuMode, BOOL PopUp);

/* sendintuimessage.c */
UWORD SendIntuiMessage(ULONG Class, UWORD *Code, APTR IAddress, struct Window *ReceivingWindow, ULONG IntuiLock, BOOL WaitForReply);
