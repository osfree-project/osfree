#include "pmwinx.h"

/* =========================================================================
 * 1. МЕНЮ (CreateMenu, AppendMenu, SetMenu, TrackPopupMenu)
 * ========================================================================= */

/* Ординал @82: CreateMenu */
HMENU32 APIENTRY CREATEMENU(void) {
    HWND hmenu = WinCreateWindow(HWND_OBJECT, WC_MENU, "", 0, 0, 0, 0, 0,
                                 HWND_OBJECT, HWND_TOP, FID_MENU, NULL, NULL);
    return (HMENU32)hmenu;
}

/* Ординал @91: CreatePopupMenu */
HMENU32 APIENTRY CREATEPOPUPMENU(void) {
    HWND hmenu = WinCreateWindow(HWND_OBJECT, WC_MENU, "", MS_POPUP, 0, 0, 0, 0,
                                 HWND_OBJECT, HWND_TOP, 0, NULL, NULL);
    return (HMENU32)hmenu;
}

/* Ординал @9: AppendMenuA */
BOOL32 APIENTRY APPENDMENU(HMENU32 hMenu, UINT uFlags, UINT uIDNewItem, LPCSTR lpNewItem) {
    MENUITEM mi;
    memset(&mi, 0, sizeof(mi));
    mi.iPosition   = MIT_END;
    mi.afStyle     = MIS_TEXT;
    mi.id          = (USHORT)uIDNewItem;

    if (uFlags & 0x0800) { /* MF_SEPARATOR */
        mi.afStyle = MIS_SEPARATOR;
        lpNewItem  = NULL;
    }
    if (uFlags & 0x0010) { /* MF_POPUP */
        mi.afStyle  |= MIS_SUBMENU;
        mi.hwndSubMenu = (HWND)uIDNewItem;
    }
    if (uFlags & 0x0001) mi.afAttribute |= MIA_DISABLED; /* MF_GRAYED */
    if (uFlags & 0x0008) mi.afAttribute |= MIA_CHECKED;  /* MF_CHECKED */

    return (WinSendMsg((HWND)hMenu, MM_INSERTITEM, MPFROMP(&mi), MPFROMP(lpNewItem)) != (MRESULT)MIT_MEMERROR);
}

/* Ординал @420: InsertMenuA */
BOOL32 APIENTRY INSERTMENU(HMENU32 hMenu, UINT uPosition, UINT uFlags, UINT uIDNewItem, LPCSTR lpNewItem) {
    MENUITEM mi;
    memset(&mi, 0, sizeof(mi));
    mi.iPosition = (uFlags & 0x0400) ? (SHORT)uPosition : MIT_END; /* MF_BYPOSITION */
    mi.afStyle   = (uFlags & 0x0800) ? MIS_SEPARATOR : MIS_TEXT;
    mi.id        = (USHORT)uIDNewItem;
    return (WinSendMsg((HWND)hMenu, MM_INSERTITEM, MPFROMP(&mi), MPFROMP(lpNewItem)) != (MRESULT)MIT_MEMERROR);
}

/* Ординал @138: DeleteMenu / @565: RemoveMenu */
BOOL32 APIENTRY DELETEMENU(HMENU32 hMenu, UINT uPosition, UINT uFlags) {
    BOOL fIncludeSub = (uFlags & 0x0400) ? FALSE : TRUE;
    return (BOOL32)WinSendMsg((HWND)hMenu, MM_DELETEITEM, MPFROM2SHORT((USHORT)uPosition, fIncludeSub), 0);
}

BOOL32 APIENTRY REMOVEMENU(HMENU32 hMenu, UINT uPosition, UINT uFlags) {
    BOOL fIncludeSub = (uFlags & 0x0400) ? FALSE : TRUE;
    return (BOOL32)WinSendMsg((HWND)hMenu, MM_REMOVEITEM, MPFROM2SHORT((USHORT)uPosition, fIncludeSub), 0);
}

/* Ординал @166: EnableMenuItem / @33: CheckMenuItem */
BOOL32 APIENTRY ENABLEMENUITEM(HMENU32 hMenu, UINT uIDEnableItem, UINT uEnable) {
    USHORT attr = (uEnable & 0x0001) ? MIA_DISABLED : 0;
    return (BOOL32)WinSendMsg((HWND)hMenu, MM_SETITEMATTR,
                              MPFROM2SHORT((USHORT)uIDEnableItem, TRUE),
                              MPFROM2SHORT(MIA_DISABLED, attr));
}

DWORD APIENTRY CHECKMENUITEM(HMENU32 hMenu, UINT uIDCheckItem, UINT uCheck) {
    USHORT attr = (uCheck & 0x0008) ? MIA_CHECKED : 0;
    WinSendMsg((HWND)hMenu, MM_SETITEMATTR,
               MPFROM2SHORT((USHORT)uIDCheckItem, TRUE),
               MPFROM2SHORT(MIA_CHECKED, attr));
    return 0;
}

/* Ординал @628: SetMenu / @305: GetMenu / @145: DestroyMenu */
BOOL32 APIENTRY SETMENU(HWND32 hWnd, HMENU32 hMenu) {
    HWND hwndFrame = WinQueryWindow((HWND)hWnd, QW_PARENT);
    if (!hwndFrame || hwndFrame == HWND_DESKTOP) hwndFrame = (HWND)hWnd;
    WinSetParent((HWND)hMenu, hwndFrame, FALSE);
    WinSetWindowUShort((HWND)hMenu, QWS_ID, FID_MENU);
    WinSendMsg(hwndFrame, WM_UPDATEFRAME, MPFROMLONG(FCF_MENU), 0);
    return TRUE;
}

HMENU32 APIENTRY GETMENU(HWND32 hWnd) {
    HWND hwndFrame = WinQueryWindow((HWND)hWnd, QW_PARENT);
    if (!hwndFrame || hwndFrame == HWND_DESKTOP) hwndFrame = (HWND)hWnd;
    return (HMENU32)WinWindowFromID(hwndFrame, FID_MENU);
}

BOOL32 APIENTRY DESTROYMENU(HMENU32 hMenu) {
    return WinDestroyWindow((HWND)hMenu);
}

/* Ординал @696: TrackPopupMenu */
BOOL32 APIENTRY TRACKPOPUPMENU(HMENU32 hMenu, UINT uFlags, int x, int y, int nReserved, HWND32 hWnd, const RECT32 *prcRect) {
    LONG32 y_os2 = Win32YToOS2(HWND_DESKTOP, y);
    return WinPopupMenu(HWND_DESKTOP, (HWND)hWnd, (HWND)hMenu, x, y_os2, 0,
                        PU_HCONSTRAIN | PU_VCONSTRAIN | PU_MOUSEBUTTON1 | PU_KEYBOARD);
}

/* =========================================================================
 * 2. ДИАЛОГОВЫЕ ОКНА И ЭЛЕМЕНТЫ УПРАВЛЕНИЯ (DialogBox, GetDlgItem, MessageBox)
 * ========================================================================= */

/* Ординал @487: MessageBoxA */
int APIENTRY MESSAGEBOX(HWND32 hWnd, LPCSTR lpText, LPCSTR lpCaption, UINT uType) {
    ULONG flStyle = MB_OK;
    USHORT res;

    if ((uType & 0x0F) == 1) flStyle = MB_OKCANCEL;
    else if ((uType & 0x0F) == 2) flStyle = MB_ABORTRETRYIGNORE;
    else if ((uType & 0x0F) == 3) flStyle = MB_YESNOCANCEL;
    else if ((uType & 0x0F) == 4) flStyle = MB_YESNO;
    else if ((uType & 0x0F) == 5) flStyle = MB_RETRYCANCEL;

    if ((uType & 0xF0) == 0x10) flStyle |= MB_ERROR;
    else if ((uType & 0xF0) == 0x20) flStyle |= MB_QUERY;
    else if ((uType & 0xF0) == 0x30) flStyle |= MB_WARNING;
    else if ((uType & 0xF0) == 0x40) flStyle |= MB_INFORMATION;

    res = WinMessageBox(HWND_DESKTOP, (HWND)hWnd,
                        (PSZ)(lpText ? lpText : ""),
                        (PSZ)(lpCaption ? lpCaption : "Message"),
                        0, flStyle | MB_MOVEABLE);

    switch (res) {
        case MBID_OK:     return 1; /* IDOK */
        case MBID_CANCEL: return 2; /* IDCANCEL */
        case MBID_ABORT:  return 3; /* IDABORT */
        case MBID_RETRY:  return 4; /* IDRETRY */
        case MBID_IGNORE: return 5; /* IDIGNORE */
        case MBID_YES:    return 6; /* IDYES */
        case MBID_NO:     return 7; /* IDNO */
        default:          return 1;
    }
}

/* Ординал @14: Beep / @486: MessageBeep */
BOOL32 APIENTRY BEEP(DWORD dwFreq, DWORD dwDuration) {
    return (DosBeep(dwFreq, dwDuration) == NO_ERROR);
}

BOOL32 APIENTRY MESSAGEBEEP(UINT uType) {
    WinAlarm(HWND_DESKTOP, WA_NOTE);
    return TRUE;
}

/* Ординалы @273, @272, @611, @275: GetDlgItem / GetDlgCtrlID / SetDlgItemText / GetDlgItemText */
HWND32 APIENTRY GETDLGITEM(HWND32 hDlg, int nIDDlgItem) {
    return (HWND32)WinWindowFromID((HWND)hDlg, (USHORT)nIDDlgItem);
}

int APIENTRY GETDLGCTRLID(HWND32 hwndCtl) {
    return (int)WinQueryWindowUShort((HWND)hwndCtl, QWS_ID);
}

BOOL32 APIENTRY SETDLGITEMTEXT(HWND32 hDlg, int nIDDlgItem, LPCSTR lpString) {
    return WinSetDlgItemText((HWND)hDlg, (USHORT)nIDDlgItem, (PSZ)lpString);
}

UINT APIENTRY GETDLGITEMTEXT(HWND32 hDlg, int nIDDlgItem, LPSTR lpString, int nMaxCount) {
    return (UINT)WinQueryDlgItemText((HWND)hDlg, (USHORT)nIDDlgItem, nMaxCount, (PSZ)lpString);
}

/* Ординалы @610, @274: SetDlgItemInt / GetDlgItemInt */
BOOL32 APIENTRY SETDLGITEMINT(HWND32 hDlg, int nIDDlgItem, UINT uValue, BOOL32 bSigned) {
    return WinSetDlgItemShort((HWND)hDlg, (USHORT)nIDDlgItem, (SHORT)uValue, bSigned);
}

UINT APIENTRY GETDLGITEMINT(HWND32 hDlg, int nIDDlgItem, BOOL32 *lpTranslated, BOOL32 bSigned) {
    SHORT val = 0;
    BOOL ok = WinQueryDlgItemShort((HWND)hDlg, (USHORT)nIDDlgItem, &val, bSigned);
    if (lpTranslated) *lpTranslated = ok;
    return (UINT)(USHORT)val;
}

/* Ординалы @32, @444, @34: CheckDlgButton / IsDlgButtonChecked / CheckRadioButton */
BOOL32 APIENTRY CHECKDLGBUTTON(HWND32 hDlg, int nIDButton, UINT uCheck) {
    return WinCheckButton((HWND)hDlg, (USHORT)nIDButton, (USHORT)uCheck);
}

UINT APIENTRY ISDLGBUTTONCHECKED(HWND32 hDlg, int nIDButton) {
    return (UINT)WinQueryButtonCheckstate((HWND)hDlg, (USHORT)nIDButton);
}

BOOL32 APIENTRY CHECKRADIOBUTTON(HWND32 hDlg, int nIDFirstButton, int nIDLastButton, int nIDCheckButton) {
    int id;
    for (id = nIDFirstButton; id <= nIDLastButton; id++) {
        WinCheckButton((HWND)hDlg, (USHORT)id, (id == nIDCheckButton) ? 1 : 0);
    }
    return TRUE;
}

/* Ординал @170: EndDialog / @148: DialogBoxParamA */
BOOL32 APIENTRY ENDDIALOG(HWND32 hDlg, int nResult) {
    return WinDismissDlg((HWND)hDlg, (ULONG)nResult);
}

int APIENTRY DIALOGBOXPARAM(HINSTANCE32 hInstance, LPCSTR lpTemplateName, HWND32 hWndParent,
                            DLGPROC32 lpDialogFunc, LPARAM dwInitParam) {
    ULONG id = ((ULONG)lpTemplateName <= 0xFFFFUL) ? (ULONG)lpTemplateName : 1;
    return (int)WinDlgBox(HWND_DESKTOP, (HWND)hWndParent, (PFNWP)lpDialogFunc,
                          (HMODULE)hInstance, id, (PVOID)dwInitParam);
}

/* =========================================================================
 * 3. БУФЕР ОБМЕНА (OpenClipboard, CloseClipboard, EmptyClipboard, Set/GetClipboardData)
 * ========================================================================= */

/* Ординал @502: OpenClipboard */
BOOL32 APIENTRY OPENCLIPBOARD(HWND32 hWndNewOwner) {
    return WinOpenClipbrd(g_hab);
}

/* Ординал @41: CloseClipboard */
BOOL32 APIENTRY CLOSECLIPBOARD(void) {
    return WinCloseClipbrd(g_hab);
}

/* Ординал @165: EmptyClipboard */
BOOL32 APIENTRY EMPTYCLIPBOARD(void) {
    return WinEmptyClipbrd(g_hab);
}

/* Ординал @602: SetClipboardData */
HANDLE32 APIENTRY SETCLIPBOARDDATA(UINT uFormat, HANDLE32 hMem) {
    if (uFormat == 1 && hMem) { /* CF_TEXT */
        char *src = (char *)hMem;
        ULONG len = strlen(src) + 1;
        PVOID shared = NULL;
        if (DosAllocSharedMem(&shared, NULL, len, PAG_COMMIT | PAG_READ | PAG_WRITE | OBJ_GIVEABLE) == NO_ERROR) {
            memcpy(shared, src, len);
            WinSetClipbrdData(g_hab, (ULONG)shared, CF_TEXT, CFI_POINTER);
            return hMem;
        }
    }
    return 0;
}

/* Ординал @248: GetClipboardData */
HANDLE32 APIENTRY GETCLIPBOARDDATA(UINT uFormat) {
    if (uFormat == 1) { /* CF_TEXT */
        return (HANDLE32)WinQueryClipbrdData(g_hab, CF_TEXT);
    }
    return 0;
}

/* Ординал @441: IsClipboardFormatAvailable */
BOOL32 APIENTRY ISCLIPBOARDFORMATAVAILABLE(UINT uFormat) {
ULONG fmtInfo = 0;
if (uFormat == 1) return WinQueryClipbrdFmtInfo(g_hab, CF_TEXT, &fmtInfo);
return FALSE;
}
/* =========================================================================
• 
	4. ТАЙМЕРЫ, КУРСОРЫ, ФОКУС И КЛАВИАТУРА (SetTimer, SetCursor, SetFocus, GetKeyState)
• ========================================================================= */
/* Ординал @653: SetTimer / @452: KillTimer */
UINT APIENTRY SETTIMER(HWND32 hWnd, UINT nIDEvent, UINT uElapse, LPVOID lpTimerFunc) {
return (UINT)WinStartTimer(g_hab, (HWND)hWnd, nIDEvent, uElapse);
}
BOOL32 APIENTRY KILLTIMER(HWND32 hWnd, UINT uIDEvent) {
return WinStopTimer(g_hab, (HWND)hWnd, uIDEvent);
}
/* Ординалы @605, @668, @262, @606, @40: Курсор */
HCURSOR32 APIENTRY SETCURSOR(HCURSOR32 hCursor) {
HCURSOR32 prev = (HCURSOR32)WinQueryPointer(HWND_DESKTOP);
WinSetPointer(HWND_DESKTOP, hCursor ? (HPOINTER)hCursor : WinQuerySysPointer(HWND_DESKTOP, SPTR_ARROW, FALSE));
return prev;
}
int APIENTRY SHOWCURSOR(BOOL32 bShow) {
WinShowPointer(HWND_DESKTOP, bShow);
return bShow ? 1 : 0;
}
BOOL32 APIENTRY GETCURSORPOS(LPPOINT32 lpPoint) {
POINTL ptl;
if (!lpPoint || !WinQueryPointerPos(HWND_DESKTOP, &ptl)) return FALSE;
lpPoint->x = ptl.x;
lpPoint->y = OS2YToWin32(HWND_DESKTOP, ptl.y);
return TRUE;
}
BOOL32 APIENTRY SETCURSORPOS(int X, int Y) {
return WinSetPointerPos(HWND_DESKTOP, X, Win32YToOS2(HWND_DESKTOP, Y));
}
BOOL32 APIENTRY CLIPCURSOR(const RECT32 lpRect) {
return TRUE; / OS/2 PM не ограничивает системный указатель без хука */
}
/* Ординалы @620, @290, @589, @225, @597, @559: Фокус и захват мыши */
HWND32 APIENTRY SETFOCUS(HWND32 hWnd) {
HWND prev = WinQueryFocus(HWND_DESKTOP);
WinSetFocus(HWND_DESKTOP, (HWND)hWnd);
return (HWND32)prev;
}
HWND32 APIENTRY GETFOCUS(void) {
return (HWND32)WinQueryFocus(HWND_DESKTOP);
}
HWND32 APIENTRY SETACTIVEWINDOW(HWND32 hWnd) {
HWND prev = WinQueryActiveWindow(HWND_DESKTOP);
WinSetActiveWindow(HWND_DESKTOP, (HWND)hWnd);
return (HWND32)prev;
}
HWND32 APIENTRY GETACTIVEWINDOW(void) {
return (HWND32)WinQueryActiveWindow(HWND_DESKTOP);
}
HWND32 APIENTRY SETCAPTURE(HWND32 hWnd) {
HWND prev = WinQueryCapture(HWND_DESKTOP);
WinSetCapture(HWND_DESKTOP, (HWND)hWnd);
return (HWND32)prev;
}
BOOL32 APIENTRY RELEASECAPTURE(void) {
return WinSetCapture(HWND_DESKTOP, NULLHANDLE);
}
/* Ординалы @297, @1012: GetKeyState / GetAsyncKeyState */
short APIENTRY GETKEYSTATE(int nVirtKey) {
LONG state = WinGetKeyState(HWND_DESKTOP, nVirtKey);
return (short)((state & 0x8000) ? 0x8000 : (state & 0x0001));
}
short APIENTRY GETASYNCKEYSTATE(int vKey) {
LONG state = WinGetPhysKeyState(HWND_DESKTOP, vKey);
return (short)((state & 0x8000) ? 0x8000 : 0);
}
/* Ординал @359: GetSystemMetrics /
int APIENTRY GETSYSTEMMETRICS(int nIndex) {
switch (nIndex) {
case 0:  return (int)WinQuerySysValue(HWND_DESKTOP, SV_CXSCREEN);    / SM_CXSCREEN /
case 1:  return (int)WinQuerySysValue(HWND_DESKTOP, SV_CYSCREEN);    / SM_CYSCREEN /
case 2:  return (int)WinQuerySysValue(HWND_DESKTOP, SV_CXVSCROLL);   / SM_CXVSCROLL /
case 3:  return (int)WinQuerySysValue(HWND_DESKTOP, SV_CYHSCROLL);   / SM_CYHSCROLL /
case 4:  return (int)WinQuerySysValue(HWND_DESKTOP, SV_CYTITLEBAR);  / SM_CYCAPTION /
case 15: return (int)WinQuerySysValue(HWND_DESKTOP, SV_CYMENU);      / SM_CYMENU */
default: return 0;
}
}
