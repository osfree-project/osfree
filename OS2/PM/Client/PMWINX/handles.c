#include "pmwinx.h"

HAB   g_hab = NULLHANDLE;
HMQ   g_hmq = NULLHANDLE;
DWORD g_last_error = 0;
static int g_translate_mode = 1;

void SetLastError32(DWORD err) {
    g_last_error = err;
}

/* Ординал @300: GetLastError */
DWORD APIENTRY GETLASTERROR(void) {
    return g_last_error;
}

/* Ординал @624: SetLastError */
void APIENTRY SETLASTERROR(DWORD dwErrCode) {
    g_last_error = dwErrCode;
}

/* Пересчет координаты Y из Win32 (верх-лево) в OS/2 PM (низ-лево) */
LONG32 Win32YToOS2(HWND hwnd, LONG32 y_win32) {
    SWP swp;
    if (hwnd == NULLHANDLE || hwnd == HWND_DESKTOP) {
        LONG32 screen_h = WinQuerySysValue(HWND_DESKTOP, SV_CYSCREEN);
        return screen_h - y_win32;
    }
    if (WinQueryWindowPos(hwnd, &swp)) {
        return swp.cy - y_win32;
    }
    return y_win32;
}

/* Пересчет координаты Y из OS/2 PM в Win32 */
LONG32 OS2YToWin32(HWND hwnd, LONG32 y_os2) {
    return Win32YToOS2(hwnd, y_os2);
}

void Win32RectToOS2(HWND hwnd, const RECT32 *rcWin, RECTL *rcOS2) {
    SWP swp;
    LONG32 h = 0;
    if (hwnd == NULLHANDLE || hwnd == HWND_DESKTOP) {
        h = WinQuerySysValue(HWND_DESKTOP, SV_CYSCREEN);
    } else if (WinQueryWindowPos(hwnd, &swp)) {
        h = swp.cy;
    }
    rcOS2->xLeft   = rcWin->left;
    rcOS2->xRight  = rcWin->right;
    rcOS2->yTop    = h - rcWin->top;
    rcOS2->yBottom = h - rcWin->bottom;
}

void OS2RectToWin32(HWND hwnd, const RECTL *rcOS2, RECT32 *rcWin) {
    SWP swp;
    LONG32 h = 0;
    if (hwnd == NULLHANDLE || hwnd == HWND_DESKTOP) {
        h = WinQuerySysValue(HWND_DESKTOP, SV_CYSCREEN);
    } else if (WinQueryWindowPos(hwnd, &swp)) {
        h = swp.cy;
    }
    rcWin->left   = rcOS2->xLeft;
    rcWin->right  = rcOS2->xRight;
    rcWin->top    = h - rcOS2->yTop;
    rcWin->bottom = h - rcOS2->yBottom;
}

/* =========================================================================
 * СЛУЖЕБНЫЕ ФУНКЦИИ OPEN32 / DAX (@1022, @6000 - @6011)
 * ========================================================================= */

/* Ординал @6009: WinInitializeOpen32 */
BOOL32 APIENTRY WININITIALIZEOPEN32(void) {
    if (g_hab == NULLHANDLE) {
        g_hab = WinInitialize(0);
        if (g_hab == NULLHANDLE) return FALSE;
        g_hmq = WinCreateMsgQueue(g_hab, 0);
        if (g_hmq == NULLHANDLE) {
            WinTerminate(g_hab);
            g_hab = NULLHANDLE;
            return FALSE;
        }
    }
    return TRUE;
}

/* Ординал @6010: WinTerminateOpen32 */
BOOL32 APIENTRY WINTERMINATEOPEN32(void) {
    if (g_hmq != NULLHANDLE) {
        WinDestroyMsgQueue(g_hmq);
        g_hmq = NULLHANDLE;
    }
    if (g_hab != NULLHANDLE) {
        WinTerminate(g_hab);
        g_hab = NULLHANDLE;
    }
    return TRUE;
}

/* Ординал @6001: WinQueryTranslateMode */
int APIENTRY WINQUERYTRANSLATEMODE(void) {
    return g_translate_mode;
}

/* Ординал @6002: WinSetTranslateMode */
int APIENTRY WINSETTRANSLATEMODE(int mode) {
    int old = g_translate_mode;
    g_translate_mode = mode;
    return old;
}

/* Ординал @6003: WinTranslateDevicePoints */
BOOL32 APIENTRY WINTRANSLATEDEVICEPOINTS(HWND hwnd, POINTL *pts, int count) {
    int i;
    SWP swp;
    if (!WinQueryWindowPos(hwnd, &swp)) return FALSE;
    for (i = 0; i < count; i++) {
        pts[i].y = swp.cy - pts[i].y;
    }
    return TRUE;
}

/* Ординал @6004: WinTranslateDeviceRects */
BOOL32 APIENTRY WINTRANSLATEDEVICERECTS(HWND hwnd, RECTL *rects, int count) {
    int i;
    SWP swp;
    if (!WinQueryWindowPos(hwnd, &swp)) return FALSE;
    for (i = 0; i < count; i++) {
        LONG32 tmp = rects[i].yTop;
        rects[i].yTop    = swp.cy - rects[i].yBottom;
        rects[i].yBottom = swp.cy - tmp;
    }
    return TRUE;
}

/* Ординал @1022: HpsToHdc */
HDC32 APIENTRY HPSTOHDC(HPS hps) {
    SIZEL sz = {0, 0};
    WIN32_DC *pdc = (WIN32_DC *)calloc(1, sizeof(WIN32_DC));
    if (!pdc) return 0;

    pdc->hdr.magic     = OBJ_MAGIC;
    pdc->hdr.type      = HTYPE_DC;
    pdc->hdr.ref_count = 1;
    pdc->hps           = hps;
    pdc->hdc_os2       = GpiQueryDevice(hps);
    pdc->is_allocated  = FALSE;
    pdc->bk_mode       = 2; /* OPAQUE */
    pdc->bk_color      = 0x00FFFFFFUL;

    if (GpiQueryPS(hps, &sz)) {
        pdc->width  = sz.cx;
        pdc->height = sz.cy;
    }
    return (HDC32)pdc;
}

/* Точка входа DLL OS/2 */
unsigned _System _DLL_InitTerm(unsigned long hmod, unsigned long flag) {
    if (flag == 0) {
        return WININITIALIZEOPEN32() ? 1 : 0;
    } else if (flag == 1) {
        WINTERMINATEOPEN32();
        return 1;
    }
    return 0;
}

