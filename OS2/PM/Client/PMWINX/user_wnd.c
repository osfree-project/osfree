#include "pmwinx.h"

/* =========================================================================
 * 1. КОНСТАНТЫ WIN32 ДЛЯ ОКОН И СООБЩЕНИЙ
 * ========================================================================= */
#define WM32_NULL               0x0000
#define WM32_CREATE             0x0001
#define WM32_DESTROY            0x0002
#define WM32_MOVE               0x0003
#define WM32_SIZE               0x0005
#define WM32_SETFOCUS           0x0007
#define WM32_KILLFOCUS          0x0008
#define WM32_ENABLE             0x000A
#define WM32_SETTEXT            0x000C
#define WM32_GETTEXT            0x000D
#define WM32_PAINT              0x000F
#define WM32_CLOSE              0x0010
#define WM32_QUIT               0x0012
#define WM32_ERASEBKGND         0x0014
#define WM32_SHOWWINDOW         0x0018
#define WM32_KEYDOWN            0x0100
#define WM32_KEYUP              0x0101
#define WM32_CHAR               0x0102
#define WM32_COMMAND            0x0111
#define WM32_TIMER              0x0113
#define WM32_HSCROLL            0x0114
#define WM32_VSCROLL            0x0115
#define WM32_MOUSEMOVE          0x0200
#define WM32_LBUTTONDOWN        0x0201
#define WM32_LBUTTONUP          0x0202
#define WM32_RBUTTONDOWN        0x0204
#define WM32_RBUTTONUP          0x0205

#define WS32_OVERLAPPED         0x00000000L
#define WS32_POPUP              0x80000000L
#define WS32_CHILD              0x40000000L
#define WS32_MINIMIZE           0x20000000L
#define WS32_VISIBLE            0x10000000L
#define WS32_DISABLED           0x08000000L
#define WS32_CLIPSIBLINGS       0x04000000L
#define WS32_CLIPCHILDREN       0x02000000L
#define WS32_MAXIMIZE           0x01000000L
#define WS32_CAPTION            0x00C00000L
#define WS32_BORDER             0x00800000L
#define WS32_DLGFRAME           0x00400000L
#define WS32_VSCROLL            0x00200000L
#define WS32_HSCROLL            0x00100000L
#define WS32_SYSMENU            0x00080000L
#define WS32_THICKFRAME         0x00040000L
#define WS32_MINIMIZEBOX        0x00020000L
#define WS32_MAXIMIZEBOX        0x00010000L

#define CW_USEDEFAULT32         ((int)0x80000000)

typedef struct _WNDCLASS32 {
    UINT        style;
    WNDPROC32   lpfnWndProc;
    int         cbClsExtra;
    int         cbWndExtra;
    HINSTANCE32 hInstance;
    HICON32     hIcon;
    HCURSOR32   hCursor;
    HBRUSH32    hbrBackground;
    LPCSTR      lpszMenuName;
    LPCSTR      lpszClassName;
} WNDCLASS32, *LPWNDCLASS32;

typedef struct _CREATESTRUCT32 {
    LPVOID      lpCreateParams;
    HINSTANCE32 hInstance;
    HMENU32     hMenu;
    HWND32      hwndParent;
    int         cy;
    int         cx;
    int         y;
    int         x;
    LONG32      style;
    LPCSTR      lpszName;
    LPCSTR      lpszClass;
    DWORD       dwExStyle;
} CREATESTRUCT32, *LPCREATESTRUCT32;

typedef struct _PAINTSTRUCT32 {
    HDC32   hdc;
    BOOL32  fErase;
    RECT32  rcPaint;
    BOOL32  fRestore;
    BOOL32  fIncUpdate;
    BYTE    rgbReserved[32];
} PAINTSTRUCT32, *LPPAINTSTRUCT32;

/* Таблица зарегистрированных оконных классов Win32 */
#define MAX_WND_CLASSES 256
typedef struct _CLASS_ENTRY {
    BOOL      in_use;
    char      name[128];
    WNDPROC32 wndproc;
    UINT      style;
    HBRUSH32  hbrBackground;
} CLASS_ENTRY;

static CLASS_ENTRY g_classes[MAX_WND_CLASSES];

static CLASS_ENTRY *FindClassEntry(LPCSTR className) {
    int i;
    if (!className) return NULL;
    for (i = 0; i < MAX_WND_CLASSES; i++) {
        if (g_classes[i].in_use && stricmp(g_classes[i].name, className) == 0) {
            return &g_classes[i];
        }
    }
    return NULL;
}

/* =========================================================================
 * 2. ТРАНСЛЯТОР СООБЩЕНИЙ PM <-> WIN32 (@6007, @6011) И ОКОННЫЙ МОСТ
 * ========================================================================= */

/* Ординал @6011: WinXTranslateMsg — перевод нативного QMSG в Win32 MSG */
BOOL32 APIENTRY WINXTRANSLATEMSG(const QMSG *pqmsg, LPMSG32 pmsg32) {
    if (!pqmsg || !pmsg32) return FALSE;

    pmsg32->hwnd = (HWND32)pqmsg->hwnd;
    pmsg32->time = pqmsg->time;
    pmsg32->pt.x = pqmsg->ptl.x;
    pmsg32->pt.y = OS2YToWin32(HWND_DESKTOP, pqmsg->ptl.y);
    pmsg32->wParam = (WPARAM)pqmsg->mp1;
    pmsg32->lParam = (LPARAM)pqmsg->mp2;

    switch (pqmsg->msg) {
        case WM_PAINT:       pmsg32->message = WM32_PAINT; break;
        case WM_SIZE:        pmsg32->message = WM32_SIZE; break;
        case WM_MOVE:        pmsg32->message = WM32_MOVE; break;
        case WM_CLOSE:       pmsg32->message = WM32_CLOSE; break;
        case WM_QUIT:        pmsg32->message = WM32_QUIT; break;
        case WM_COMMAND:
            pmsg32->message = WM32_COMMAND;
            pmsg32->wParam = SHORT1FROMMP(pqmsg->mp1);
            pmsg32->lParam = (LPARAM)pqmsg->mp2;
            break;
        case WM_MOUSEMOVE:
            pmsg32->message = WM32_MOUSEMOVE;
            pmsg32->lParam = ((OS2YToWin32(pqmsg->hwnd, SHORT2FROMMP(pqmsg->mp1)) & 0xFFFF) << 16) |
                             (SHORT1FROMMP(pqmsg->mp1) & 0xFFFF);
            break;
        case WM_BUTTON1DOWN:
            pmsg32->message = WM32_LBUTTONDOWN;
            pmsg32->wParam = 0x0001; /* MK_LBUTTON */
            pmsg32->lParam = ((OS2YToWin32(pqmsg->hwnd, SHORT2FROMMP(pqmsg->mp1)) & 0xFFFF) << 16) |
                             (SHORT1FROMMP(pqmsg->mp1) & 0xFFFF);
            break;
        case WM_BUTTON1UP:
            pmsg32->message = WM32_LBUTTONUP;
            pmsg32->lParam = ((OS2YToWin32(pqmsg->hwnd, SHORT2FROMMP(pqmsg->mp1)) & 0xFFFF) << 16) |
                             (SHORT1FROMMP(pqmsg->mp1) & 0xFFFF);
            break;
        case WM_BUTTON2DOWN:
            pmsg32->message = WM32_RBUTTONDOWN;
            pmsg32->wParam = 0x0002; /* MK_RBUTTON */
            break;
        case WM_BUTTON2UP:
            pmsg32->message = WM32_RBUTTONUP;
            break;
        case WM_CHAR: {
            USHORT fs = SHORT1FROMMP(pqmsg->mp1);
            UCHAR  ch = CHAR1FROMMP(pqmsg->mp2);
            USHORT vk = SHORT2FROMMP(pqmsg->mp2);
            if (fs & KC_KEYUP) {
                pmsg32->message = WM32_KEYUP;
                pmsg32->wParam  = vk;
            } else if (fs & KC_CHAR) {
                pmsg32->message = WM32_CHAR;
                pmsg32->wParam  = ch;
            } else {
                pmsg32->message = WM32_KEYDOWN;
                pmsg32->wParam  = vk;
            }
            break;
        }
        default:
            pmsg32->message = pqmsg->msg;
            break;
    }
    return TRUE;
}

/* Нативная оконная процедура-мост OS/2 PM, вызывающая Win32 WndProc */
static MRESULT EXPENTRY PMToWin32BridgeProc(HWND hwnd, ULONG msg, MPARAM mp1, MPARAM mp2) {
    WIN32_WND *pwnd = (WIN32_WND *)WinQueryWindowULong(hwnd, QWL_USER);

    if (pwnd && pwnd->hdr.magic == OBJ_MAGIC && pwnd->wndproc) {
        QMSG qmsg;
        MSG32 msg32;

        qmsg.hwnd = hwnd;
        qmsg.msg  = msg;
        qmsg.mp1  = mp1;
        qmsg.mp2  = mp2;
        qmsg.time = 0;
        qmsg.ptl.x = 0;
        qmsg.ptl.y = 0;

        if (msg == WM_CREATE) {
            return (MRESULT)pwnd->wndproc((HWND32)hwnd, WM32_CREATE, 0, (LPARAM)mp1);
        }
        if (msg == WM_DESTROY) {
            LRESULT res = pwnd->wndproc((HWND32)hwnd, WM32_DESTROY, 0, 0);
            free(pwnd);
            WinSetWindowULong(hwnd, QWL_USER, 0);
            return (MRESULT)res;
        }
        if (msg == WM_SIZE) {
            USHORT cx = SHORT1FROMMP(mp2);
            USHORT cy = SHORT2FROMMP(mp2);
            return (MRESULT)pwnd->wndproc((HWND32)hwnd, WM32_SIZE, 0, ((LPARAM)cy << 16) | cx);
        }

        WINXTRANSLATEMSG(&qmsg, &msg32);
        return (MRESULT)pwnd->wndproc((HWND32)hwnd, msg32.message, msg32.wParam, msg32.lParam);
    }

    return WinDefWindowProc(hwnd, msg, mp1, mp2);
}

/* =========================================================================
 * 3. РЕГИСТРАЦИЯ КЛАССОВ И СОЗДАНИЕ ОКОН (RegisterClass, CreateWindowEx)
 * ========================================================================= */

/* Ординал @556: RegisterClassA */
ATOM32 APIENTRY REGISTERCLASS(const WNDCLASS32 *lpWndClass) {
    int i;
    CLASS_ENTRY *ce;

    if (!lpWndClass || !lpWndClass->lpszClassName) return 0;

    ce = FindClassEntry(lpWndClass->lpszClassName);
    if (!ce) {
        for (i = 0; i < MAX_WND_CLASSES; i++) {
            if (!g_classes[i].in_use) {
                ce = &g_classes[i];
                break;
            }
        }
    }
    if (!ce) return 0;

    ce->in_use        = TRUE;
    ce->wndproc       = lpWndClass->lpfnWndProc;
    ce->style         = lpWndClass->style;
    ce->hbrBackground = lpWndClass->hbrBackground;
    strncpy(ce->name, lpWndClass->lpszClassName, sizeof(ce->name) - 1);

    WinRegisterClass(g_hab, (PSZ)ce->name, PMToWin32BridgeProc, CS_SIZEREDRAW, sizeof(ULONG));
    return (ATOM32)(ce - g_classes + 1);
}

/* Ординал @729: RegisterClassAlias */
ATOM32 APIENTRY REGISTERCLASSALIAS(LPCSTR lpAlias, LPCSTR lpOrigClass) {
    CLASS_ENTRY *orig = FindClassEntry(lpOrigClass);
    WNDCLASS32 wc;
    if (!orig) return 0;
    memset(&wc, 0, sizeof(wc));
    wc.lpfnWndProc   = orig->wndproc;
    wc.style         = orig->style;
    wc.hbrBackground = orig->hbrBackground;
    wc.lpszClassName = lpAlias;
    return REGISTERCLASS(&wc);
}

/* Ординал @99: CreateWindowExA */
HWND32 APIENTRY CREATEWINDOWEX(DWORD dwExStyle, LPCSTR lpClassName, LPCSTR lpWindowName,
                               DWORD dwStyle, int x, int y, int nWidth, int nHeight,
                               HWND32 hWndParent, HMENU32 hMenu, HINSTANCE32 hInstance, LPVOID lpParam) {
    CLASS_ENTRY *ce = FindClassEntry(lpClassName);
    WIN32_WND *pwnd;
    HWND hwndFrame = NULLHANDLE;
    HWND hwndClient = NULLHANDLE;
    ULONG flFrameFlags = FCF_TASKLIST;
    ULONG flStyleOS2 = 0;
    HWND hwndParentOS2 = hWndParent ? (HWND)hWndParent : HWND_DESKTOP;
    LONG32 y_os2;

if (!g_hab) WININITIALIZEOPEN32();
pwnd = (WIN32_WND *)calloc(1, sizeof(WIN32_WND));
if (!pwnd) return 0;
pwnd->hdr.magic = OBJ_MAGIC;
pwnd->hdr.type  = HTYPE_WINDOW;
pwnd->style     = dwStyle;
pwnd->ex_style  = dwExStyle;
pwnd->hmenu     = hMenu;
pwnd->hinstance = hInstance;
if (ce) pwnd->wndproc = ce->wndproc;
if (lpClassName) strncpy(pwnd->class_name, lpClassName, sizeof(pwnd->class_name) - 1);
if (dwStyle & WS32_VISIBLE) flStyleOS2 |= WS_VISIBLE;
if (dwStyle & WS32_DISABLED) flStyleOS2 |= WS_DISABLED;
if (x == CW_USEDEFAULT32) x = 50;
if (y == CW_USEDEFAULT32) y = 50;
if (nWidth == CW_USEDEFAULT32) nWidth = 640;
if (nHeight == CW_USEDEFAULT32) nHeight = 480;
/* Инверсия Y для левого нижнего угла OS/2 */
y_os2 = Win32YToOS2(hwndParentOS2, y + nHeight);
if (dwStyle & WS32_CHILD) {
/* Дочернее окно или элемент управления */
PSZ os2Class = (PSZ)lpClassName;
if (stricmp(lpClassName, "BUTTON") == 0) os2Class = WC_BUTTON;
else if (stricmp(lpClassName, "EDIT") == 0) os2Class = WC_ENTRYFIELD;
else if (stricmp(lpClassName, "STATIC") == 0) os2Class = WC_STATIC;
else if (stricmp(lpClassName, "LISTBOX") == 0) os2Class = WC_LISTBOX;
else if (stricmp(lpClassName, "COMBOBOX") == 0) os2Class = WC_COMBOBOX;
hwndClient = WinCreateWindow(hwndParentOS2, os2Class, (PSZ)(lpWindowName ? lpWindowName : ""),
flStyleOS2, x, y_os2, nWidth, nHeight,
hwndParentOS2, HWND_TOP, (USHORT)(ULONG)hMenu, lpParam, NULL);
pwnd->hwnd_client = hwndClient;
if (ce) WinSetWindowULong(hwndClient, QWL_USER, (ULONG)pwnd);
return (HWND32)hwndClient;
}
/* Окно верхнего уровня с рамкой */
if ((dwStyle & WS32_CAPTION) == WS32_CAPTION) flFrameFlags |= FCF_TITLEBAR;
if (dwStyle & WS32_SYSMENU)     flFrameFlags |= FCF_SYSMENU;
if (dwStyle & WS32_THICKFRAME)  flFrameFlags |= FCF_SIZEBORDER;
else if (dwStyle & WS32_BORDER) flFrameFlags |= FCF_BORDER;
if (dwStyle & WS32_MINIMIZEBOX) flFrameFlags |= FCF_MINBUTTON;
if (dwStyle & WS32_MAXIMIZEBOX) flFrameFlags |= FCF_MAXBUTTON;
if (dwStyle & WS32_VSCROLL)     flFrameFlags |= FCF_VERTSCROLL;
if (dwStyle & WS32_HSCROLL)     flFrameFlags |= FCF_HORZSCROLL;
hwndFrame = WinCreateStdWindow(hwndParentOS2, 0, &flFrameFlags,
(PSZ)(ce ? ce->name : lpClassName),
(PSZ)(lpWindowName ? lpWindowName : ""),
flStyleOS2, NULLHANDLE, 1, &hwndClient);
if (!hwndFrame) {
free(pwnd);
return 0;
}
pwnd->hwnd_frame  = hwndFrame;
pwnd->hwnd_client = hwndClient;
WinSetWindowULong(hwndClient, QWL_USER, (ULONG)pwnd);
WinSetWindowPos(hwndFrame, HWND_TOP, x, y_os2, nWidth, nHeight,
SWP_SIZE | SWP_MOVE | ((dwStyle & WS32_VISIBLE) ? SWP_SHOW : 0));
return (HWND32)hwndClient;
}
/* =========================================================================
• 
	4. ЦИКЛ СООБЩЕНИЙ И УПРАВЛЕНИЕ ОКНАМИ (GetMessage, DispatchMessage, SendMessage)
• ========================================================================= */
/* Ординал @311: GetMessageA /
BOOL32 APIENTRY GETMESSAGE(LPMSG32 lpMsg, HWND32 hWnd, UINT wMsgFilterMin, UINT wMsgFilterMax) {
QMSG qmsg;
BOOL rc = WinGetMsg(g_hab, &qmsg, (HWND)hWnd, wMsgFilterMin, wMsgFilterMax);
WINXTRANSLATEMSG(&qmsg, lpMsg);
return rc; / FALSE при WM_QUIT */
}
/* Ординал @513: PeekMessageA */
BOOL32 APIENTRY PEEKMESSAGE(LPMSG32 lpMsg, HWND32 hWnd, UINT wMsgFilterMin, UINT wMsgFilterMax, UINT wRemoveMsg) {
QMSG qmsg;
ULONG opt = (wRemoveMsg & 0x0001) ? PM_REMOVE : PM_NOREMOVE;
if (WinPeekMsg(g_hab, &qmsg, (HWND)hWnd, wMsgFilterMin, wMsgFilterMax, opt)) {
WINXTRANSLATEMSG(&qmsg, lpMsg);
return TRUE;
}
return FALSE;
}
/* Ординал @699: TranslateMessage */
BOOL32 APIENTRY TRANSLATEMESSAGE(const MSG32 *lpMsg) {
return TRUE;
}
/* Ординал @149: DispatchMessageA */
LRESULT APIENTRY DISPATCHMESSAGE(const MSG32 *lpMsg) {
QMSG qmsg;
if (!lpMsg) return 0;
qmsg.hwnd = (HWND)lpMsg->hwnd;
qmsg.msg  = lpMsg->message;
qmsg.mp1  = (MPARAM)lpMsg->wParam;
qmsg.mp2  = (MPARAM)lpMsg->lParam;
return (LRESULT)WinDispatchMsg(g_hab, &qmsg);
}
/* Ординал @588: SendMessageA */
LRESULT APIENTRY SENDMESSAGE(HWND32 hWnd, UINT Msg, WPARAM wParam, LPARAM lParam) {
WIN32_WND *pwnd = (WIN32_WND *)WinQueryWindowULong((HWND)hWnd, QWL_USER);
if (pwnd && pwnd->hdr.magic == OBJ_MAGIC && pwnd->wndproc) {
return pwnd->wndproc(hWnd, Msg, wParam, lParam);
}
if (Msg == WM32_SETTEXT) {
return (LRESULT)WinSetWindowText((HWND)hWnd, (PSZ)lParam);
}
if (Msg == WM32_GETTEXT) {
return (LRESULT)WinQueryWindowText((HWND)hWnd, (LONG)wParam, (PSZ)lParam);
}
return (LRESULT)WinSendMsg((HWND)hWnd, Msg, (MPARAM)wParam, (MPARAM)lParam);
}
/* Ординал @527: PostMessageA */
BOOL32 APIENTRY POSTMESSAGE(HWND32 hWnd, UINT Msg, WPARAM wParam, LPARAM lParam) {
ULONG os2_msg = (Msg == WM32_QUIT) ? WM_QUIT : (Msg == WM32_CLOSE) ? WM_CLOSE : Msg;
return WinPostMsg((HWND)hWnd, os2_msg, (MPARAM)wParam, (MPARAM)lParam);
}
/* Ординал @528: PostQuitMessage */
void APIENTRY POSTQUITMESSAGE(int nExitCode) {
WinPostQueueMsg(g_hmq, WM_QUIT, (MPARAM)nExitCode, 0);
}
/* Ординал @131: DefWindowProcA */
LRESULT APIENTRY DEFWINDOWPROC(HWND32 hWnd, UINT Msg, WPARAM wParam, LPARAM lParam) {
if (Msg == WM32_CLOSE) {
WinDestroyWindow(WinQueryWindow((HWND)hWnd, QW_PARENT));
return 0;
}
if (Msg == WM32_DESTROY) {
POSTQUITMESSAGE(0);
return 0;
}
return (LRESULT)WinDefWindowProc((HWND)hWnd, Msg, (MPARAM)wParam, (MPARAM)lParam);
}
/* Ординал @22: CallWindowProcA */
LRESULT APIENTRY CALLWINDOWPROC(WNDPROC32 lpPrevWndFunc, HWND32 hWnd, UINT Msg, WPARAM wParam, LPARAM lParam) {
if (!lpPrevWndFunc) return 0;
return lpPrevWndFunc(hWnd, Msg, wParam, lParam);
}
/* =========================================================================
• 
	5. ОТРИСОВКА ОКНА, ГЕОМЕТРИЯ И СВОЙСТВА (BeginPaint, ShowWindow, GetClientRect)
• ========================================================================= */
/* Ординал @16: BeginPaint */
HDC32 APIENTRY BEGINPAINT(HWND32 hWnd, LPPAINTSTRUCT32 lpPaint) {
RECTL rcl;
HPS hps = WinBeginPaint((HWND)hWnd, NULLHANDLE, &rcl);
HDC32 hdc;
if (!hps || !lpPaint) return 0;
hdc = HPSTOHDC(hps);
((WIN32_DC *)hdc)->hwnd_os2 = (HWND)hWnd;
lpPaint->hdc    = hdc;
lpPaint->fErase = TRUE;
OS2RectToWin32((HWND)hWnd, &rcl, &lpPaint->rcPaint);
return hdc;
}
/* Ординал @173: EndPaint */
BOOL32 APIENTRY ENDPAINT(HWND32 hWnd, const PAINTSTRUCT32 *lpPaint) {
WIN32_DC *pdc;
if (!lpPaint || !lpPaint->hdc) return FALSE;
pdc = (WIN32_DC *)lpPaint->hdc;
WinEndPaint(pdc->hps);
free(pdc);
return TRUE;
}
/* Ординал @671: ShowWindow */
BOOL32 APIENTRY SHOWWINDOW(HWND32 hWnd, int nCmdShow) {
HWND hwndTarget = WinQueryWindow((HWND)hWnd, QW_PARENT);
if (!hwndTarget || hwndTarget == HWND_DESKTOP) hwndTarget = (HWND)hWnd;
if (nCmdShow == 0) { /* SW_HIDE /
return WinShowWindow(hwndTarget, FALSE);
}
WinShowWindow(hwndTarget, TRUE);
if (nCmdShow == 3) { / SW_MAXIMIZE /
WinSetWindowPos(hwndTarget, HWND_TOP, 0, 0, 0, 0, SWP_MAXIMIZE | SWP_ACTIVATE);
} else if (nCmdShow == 6) { / SW_MINIMIZE */
WinSetWindowPos(hwndTarget, HWND_TOP, 0, 0, 0, 0, SWP_MINIMIZE);
}
return TRUE;
}
/* Ординал @706: UpdateWindow */
BOOL32 APIENTRY UPDATEWINDOW(HWND32 hWnd) {
return WinUpdateWindow((HWND)hWnd);
}
/* Ординал @426: InvalidateRect */
BOOL32 APIENTRY INVALIDATERECT(HWND32 hWnd, const RECT32 *lpRect, BOOL32 bErase) {
RECTL rcl;
if (!lpRect) {
return WinInvalidateRect((HWND)hWnd, NULL, bErase);
}
Win32RectToOS2((HWND)hWnd, lpRect, &rcl);
return WinInvalidateRect((HWND)hWnd, &rcl, bErase);
}
/* Ординал @244: GetClientRect */
BOOL32 APIENTRY GETCLIENTRECT(HWND32 hWnd, LPRECT32 lpRect) {
SWP swp;
if (!lpRect || !WinQueryWindowPos((HWND)hWnd, &swp)) return FALSE;
lpRect->left   = 0;
lpRect->top    = 0;
lpRect->right  = swp.cx;
lpRect->bottom = swp.cy;
return TRUE;
}
/* Ординал @388: GetWindowRect */
BOOL32 APIENTRY GETWINDOWRECT(HWND32 hWnd, LPRECT32 lpRect) {
SWP swp;
HWND hwndFrame = WinQueryWindow((HWND)hWnd, QW_PARENT);
if (!hwndFrame || hwndFrame == HWND_DESKTOP) hwndFrame = (HWND)hWnd;
if (!lpRect || !WinQueryWindowPos(hwndFrame, &swp)) return FALSE;
lpRect->left   = swp.x;
lpRect->right  = swp.x + swp.cx;
lpRect->top    = OS2YToWin32(HWND_DESKTOP, swp.y + swp.cy);
lpRect->bottom = OS2YToWin32(HWND_DESKTOP, swp.y);
return TRUE;
}
/* Ординал @492: MoveWindow */
BOOL32 APIENTRY MOVEWINDOW(HWND32 hWnd, int X, int Y, int nWidth, int nHeight, BOOL32 bRepaint) {
HWND hwndTarget = WinQueryWindow((HWND)hWnd, QW_PARENT);
LONG32 y_os2;
if (!hwndTarget || hwndTarget == HWND_DESKTOP) hwndTarget = (HWND)hWnd;
y_os2 = Win32YToOS2(WinQueryWindow(hwndTarget, QW_PARENT), Y + nHeight);
return WinSetWindowPos(hwndTarget, HWND_TOP, X, y_os2, nWidth, nHeight, SWP_MOVE | SWP_SIZE);
}
/* Ординал @663, @389, @390: SetWindowText / GetWindowText / GetWindowTextLength */
BOOL32 APIENTRY SETWINDOWTEXT(HWND32 hWnd, LPCSTR lpString) {
HWND hwndFrame = WinQueryWindow((HWND)hWnd, QW_PARENT);
if (hwndFrame && hwndFrame != HWND_DESKTOP) {
WinSetWindowText(hwndFrame, (PSZ)lpString);
}
return WinSetWindowText((HWND)hWnd, (PSZ)lpString);
}
int APIENTRY GETWINDOWTEXT(HWND32 hWnd, LPSTR lpString, int nMaxCount) {
return (int)WinQueryWindowText((HWND)hWnd, nMaxCount, (PSZ)lpString);
}
int APIENTRY GETWINDOWTEXTLENGTH(HWND32 hWnd) {
return (int)WinQueryWindowTextLength((HWND)hWnd);
}
/* Ординалы @146, @168, @448, @449, @450: DestroyWindow / EnableWindow / IsWindow* */
BOOL32 APIENTRY DESTROYWINDOW(HWND32 hWnd) {
HWND hwndFrame = WinQueryWindow((HWND)hWnd, QW_PARENT);
if (hwndFrame && hwndFrame != HWND_DESKTOP) return WinDestroyWindow(hwndFrame);
return WinDestroyWindow((HWND)hWnd);
}
BOOL32 APIENTRY ENABLEWINDOW(HWND32 hWnd, BOOL32 bEnable) {
return WinEnableWindow((HWND)hWnd, bEnable);
}
BOOL32 APIENTRY ISWINDOW(HWND32 hWnd) {
return WinIsWindow(g_hab, (HWND)hWnd);
}
BOOL32 APIENTRY ISWINDOWENABLED(HWND32 hWnd) {
return WinIsWindowEnabled((HWND)hWnd);
}
BOOL32 APIENTRY ISWINDOWVISIBLE(HWND32 hWnd) {
return WinIsWindowVisible((HWND)hWnd);
}
/* Ординалы @385, @659: GetWindowLong / SetWindowLong */
LONG32 APIENTRY GETWINDOWLONG(HWND32 hWnd, int nIndex) {
WIN32_WND *pwnd = (WIN32_WND )WinQueryWindowULong((HWND)hWnd, QWL_USER);
if (!pwnd || pwnd->hdr.magic != OBJ_MAGIC) return 0;
if (nIndex == -4) return (LONG32)pwnd->wndproc;   / GWL_WNDPROC /
if (nIndex == -16) return pwnd->style;            / GWL_STYLE /
if (nIndex == -21) return pwnd->user_data;        / GWL_USERDATA /
if (nIndex == -12) return pwnd->wnd_id;           / GWL_ID */
return 0;
}
LONG32 APIENTRY SETWINDOWLONG(HWND32 hWnd, int nIndex, LONG32 dwNewLong) {
WIN32_WND *pwnd = (WIN32_WND *)WinQueryWindowULong((HWND)hWnd, QWL_USER);
LONG32 old = 0;
if (!pwnd || pwnd->hdr.magic != OBJ_MAGIC) return 0;
if (nIndex == -4) { old = (LONG32)pwnd->wndproc; pwnd->wndproc = (WNDPROC32)dwNewLong; }
else if (nIndex == -16) { old = pwnd->style; pwnd->style = dwNewLong; }
else if (nIndex == -21) { old = pwnd->user_data; pwnd->user_data = dwNewLong; }
else if (nIndex == -12) { old = pwnd->wnd_id; pwnd->wnd_id = dwNewLong; }
return old;
}
