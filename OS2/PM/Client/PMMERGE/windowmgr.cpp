/*!
 * @file windowmgr.cpp
 * @brief Client-side window manager proxies (PMMERGE).
 *
 * Implements the Win* window-lifecycle entry points exported by
 * PMMERGE.DLL on the client. Each proxy packs its arguments into a
 * Win*_Args structure and posts it to the server via SendWinAsync /
 * Fc_SesSendCommand, then returns the server's ulResult.
 */
#define INCL_BASE
#define INCL_PM
#include "F_platform.h"
#include "F_cmd.h"
#include "F_debug.h"
#include "F_atom.h"
#include "pmclient.h"
#include <string.h>

#include "pmmerge.hpp"

extern "C"
{
 
/*!
 * @brief Safely normalise a PCSZ class argument (FFFF, "!", "#ddddd", or string)
 *        into a wire-safe byte buffer without dereferencing encoded pointers.
 * @param [in]  pszClass  Class name in any of the four PM atom forms.
 * @param [out] szBuf     Scratch buffer (>= 16 bytes) for formatted atoms.
 * @param [out] pcbOut    Receives byte length to copy onto the wire.
 * @return Pointer to the bytes to copy, or NULL if pszClass is NULL/empty.
 * @retval NULL  pszClass is NULL, empty, or invalid encoded atom.
 */
static const char *Fc_PackClassName(PCSZ pszClass, char szBuf[16], ULONG *pcbOut)
{
    ATOM atom = 0;
    int  fmt;
    if (pcbOut) *pcbOut = 0;
    if (!pszClass) return NULL;

    fmt = F_AtomClassify(pszClass, &atom);
    if (fmt == F_ATOM_FMT_FFFF || fmt == F_ATOM_FMT_BANG) {
        ULONG n;
        if (F_AtomIsInteger(atom)) {
            n = F_AtomFormatString(atom, szBuf, 16);
            if (pcbOut) *pcbOut = n;
            return (n > 0) ? szBuf : NULL;
        }
        if (F_AtomIsString(atom)) {
            szBuf[0] = '!';
            szBuf[1] = (char)(atom & 0xFF);
            szBuf[2] = (char)((atom >> 8) & 0xFF);
            szBuf[3] = '\0';
            if (pcbOut) *pcbOut = 3;
            return szBuf;
        }
        return NULL;
    }
    if (pszClass[0] == '\0') return NULL;
    if (pcbOut) *pcbOut = (ULONG)strlen(pszClass);
    return (const char *)pszClass;
}

/*!
 * @brief Open a device context for a window.
 * @param [in] hwnd  Window handle.
 * @return Valid HDC on success, NULLHANDLE on error (invalid hwnd
 *         or transport failure).
 */
HDC APIENTRY Win32OpenWindowDC(HWND hwnd)
{
    HDC hdc;

    F_DbgEnterContext("hwnd=%lu", (unsigned long)hwnd);

    hdc = (HDC)Fc_SesSendCommand(F_CMD_WIN(NWinOpenWindowDC), (ULONG)hwnd);
    if (hdc == (HDC)-1)
        hdc = NULLHANDLE;

    F_DbgExitContext("HDC=%lu", (unsigned long)hdc);
    return hdc;
}

/*!
 * @brief Create a window.
 */
HWND APIENTRY Win32CreateWindow(HWND hwndParent, PCSZ pszClass, PCSZ pszName,
                              ULONG flStyle,
                              LONG x, LONG y, LONG cx, LONG cy,
                              HWND hwndOwner, HWND hwndInsertBehind,
                              ULONG id, PVOID pCtlData, PVOID pPresParams)
{
    BYTE   buf[1024];
    WinCreateWindow_Args *a = (WinCreateWindow_Args *)buf;
    ULONG  off, cbClass, cbName;
    ULONG  cbCtlData    = 0;
    ULONG  cbPresParams = 0;
    BYTE   flPresent    = 0;
    HWND   hwnd;
    char szClsBuf[16];
    const char *pClsWire = Fc_PackClassName(pszClass, szClsBuf, &cbClass);

    F_DbgEnterContext("class=%p title=%s style=0x%lx",
                            (const void *)pszClass,
                            pszName  ? pszName  : "(null)",
                            (unsigned long)flStyle);

    cbName  = pszName  ? (ULONG)strlen(pszName)  : 0;
    if (cbClass > 255) cbClass = 255;
    if (cbName  > 255) cbName  = 255;

    if (pCtlData) {
        cbCtlData = (ULONG)(*(USHORT *)pCtlData);
        if (cbCtlData > 0) flPresent |= WCRF_HAS_CTLDATA;
    }
    if (pPresParams) {
        cbPresParams = *(ULONG *)pPresParams;
        if (cbPresParams > 0) flPresent |= WCRF_HAS_PRESPARAMS;
    }

    if (sizeof(WinCreateWindow_Args)
            + cbClass + cbName
            + ((flPresent & WCRF_HAS_CTLDATA)    ? 2 + cbCtlData    : 0)
            + ((flPresent & WCRF_HAS_PRESPARAMS) ? 4 + cbPresParams : 0)
        > sizeof(buf)) {
        F_DbgExitContext("NULLHANDLE (payload too large)");
        return NULLHANDLE;
    }

    a->cbClass          = cbClass;
    a->cbName           = cbName;
    a->flStyle          = flStyle;
    a->x = x; a->y = y; a->cx = cx; a->cy = cy;
    a->hwndOwner        = hwndOwner;
    a->hwndInsertBehind = hwndInsertBehind;
    a->id               = id;
    a->flPresent        = flPresent;

    off = sizeof(WinCreateWindow_Args);
    if (cbClass && pClsWire) { memcpy(buf + off, pClsWire, cbClass); off += cbClass; }
    if (cbName)  { memcpy(buf + off, pszName,  cbName);  off += cbName;  }

    if (flPresent & WCRF_HAS_CTLDATA) {
        *(USHORT *)(buf + off) = (USHORT)cbCtlData;
        off += 2;
        memcpy(buf + off, pCtlData, cbCtlData);
        off += cbCtlData;
    }
    if (flPresent & WCRF_HAS_PRESPARAMS) {
        *(ULONG *)(buf + off) = cbPresParams;
        off += 4;
        memcpy(buf + off, pPresParams, cbPresParams);
        off += cbPresParams;
    }

    hwnd = (HWND)SendWinAsync(NWinCreateWindow, (ULONG)hwndParent, buf, off);

    F_DbgExitContext("hwnd=%lu", (unsigned long)hwnd);
    return hwnd;
}

BOOL APIENTRY Win32ShowWindow(HWND hwnd, BOOL fShow)
{
    WinShowWindow_Args a;
    ULONG rc;

    F_DbgEnterContext("hwnd=%lu fShow=%d",
                            (unsigned long)hwnd, (int)fShow);
    a.hwnd  = hwnd;
    a.fShow = fShow ? TRUE : FALSE;
    rc = SendWinAsync(NWinShowWindow, 0, &a, sizeof(a));
    F_DbgExitContext("%s", rc == 1 ? "TRUE" : "FALSE");
    return (rc == 1) ? TRUE : FALSE;
}

BOOL APIENTRY Win32SetWindowPos(HWND hwnd, HWND hwndInsertBehind,
                              LONG x, LONG y, LONG cx, LONG cy, ULONG fl)
{
    WinSetWindowPos_Args a;
    ULONG rc;

    F_DbgEnterContext("hwnd=%lu fl=0x%lx",
                            (unsigned long)hwnd, (unsigned long)fl);
    a.hwnd             = hwnd;
    a.hwndInsertBehind = hwndInsertBehind;
    a.x = x; a.y = y; a.cx = cx; a.cy = cy;
    a.fl = fl;
    rc = SendWinAsync(NWinSetWindowPos, 0, &a, sizeof(a));
    F_DbgExitContext("%s", rc == 1 ? "TRUE" : "FALSE");
    return (rc == 1) ? TRUE : FALSE;
}

BOOL APIENTRY Win32DestroyWindow(HWND hwnd)
{
    ULONG rc;

    F_DbgEnterContext("hwnd=%lu", (unsigned long)hwnd);
    rc = Fc_SesSendCommand(F_CMD_WIN(NWinDestroyWindow), (ULONG)hwnd);
    F_DbgExitContext("%s", rc == 1 ? "TRUE" : "FALSE");
    return (rc == 1) ? TRUE : FALSE;
}




/*!
 * @brief Begin a paint cycle for a window.
 *
 * DEVIATION FROM OS/2 PM: real PM returns a cached micro presentation
 * space (GPIT_MICRO) with no segment store and no retained mode.
 * FreePM's minimal server has only Normal PS (see the server-side
 * NWinBeginPaint comment and spec3 $A4), so this call creates a fresh
 * Normal PS on the window's DC and WinEndPaint destroys it.
 *
 * Consequence: GpiOpenSegment / GpiSetDrawingMode(DM_RETAIN) /
 * GpiBeginElement succeed where they should return GPI_ERROR for a
 * micro PS. Accepted as a known deviation until micro PS support is
 * added.
 *
 * @param [in]  hwnd  Target window.
 * @param [in]  hps   Ignored (PM allows NULLHANDLE here; cached PS
 *                    is not supported).
 * @param [in] prcl   Sets the invalid rectangle. May be NULL.
 * @return HPS on success, NULLHANDLE on error.
 * @retval NULLHANDLE  hwnd not found, no DC, or PS allocation failed.
 * @retval !=NULLHANDLE Fresh Normal PS.
 */
HPS APIENTRY Win32BeginPaint(HWND hwnd, HPS hps, PRECTL prcl)
{
    WinBeginPaint_Args a;
    ULONG rc;

    F_DbgEnterContext("hwnd=%lu hps=%lu", hwnd, hps);

    a.hwnd = hwnd;
    a.hps  = hps;
    if (prcl) a.rcl = *prcl;

    rc = SendWinAsyncData(NWinBeginPaint, (ULONG)hwnd, &a, sizeof(a));
    if (rc == 0) {
        F_DbgExitContext("NULLHANDLE (rc=0)");
        return NULLHANDLE;
    }

    F_DbgExitContext("hps=%ul", rc);
    return (HPS)rc;
}


/*!
 * @brief End a paint cycle; destroys the PS returned by WinBeginPaint.
 *
 * See WinBeginPaint for the deviation from PM (Normal PS instead of
 * cached micro PS).
 *
 * @param [in] hps  PS returned by WinBeginPaint.
 * @return TRUE on success, FALSE on error (unknown HPS, transport
 *         failure).
 * @retval TRUE   PS destroyed.
 * @retval FALSE  PS not destroyed.
 */
BOOL APIENTRY Win32EndPaint(HPS hps)
{
    WinEndPaint_Args a;
    ULONG rc;

    F_DbgEnterContext("hps=%p", (void*)hps);

    a.hps = hps;

    rc = SendWinAsync(NWinEndPaint, (ULONG)hps, &a, sizeof(a));
    F_DbgExitContext("%s", rc == 1 ? "TRUE" : "FALSE");
    return (rc == 1) ? TRUE : FALSE;
}

/*!
 * @brief Create a standard frame window (frame + titlebar + client).
 *
 * Mirrors OS/2 PM WinCreateStdWindow:
 *   - flFrameStyle is flStyle (WS_* only),
 *   - flCreateFlags is in/out (FCF_*; on success *pflCreateFlags is
 *     updated by the server to what was actually honoured),
 *   - pszClientClass == NULL creates no client window,
 *   - phwndClient receives the client HWND (NULLHANDLE if none).
 *
 * @param [in]     hwndParent       Parent window (HWND_DESKTOP for main).
 * @param [in]     flStyle          Frame WS_* style.
 * @param [in,out] pflCreateFlags   FCF_* creation flags (in/out).
 * @param [in]     pszClientClass   Client window class, or NULL.
 * @param [in]     pszTitle         Frame title.
 * @param [in]     flClientStyle    Client WS_* style.
 * @param [in]     hmod             Resource module (unused).
 * @param [in]     idResources      Resource id (unused).
 * @param [out]    phwndClient      Receives the client HWND.
 * @return Frame HWND, or NULLHANDLE on failure.
 * @retval NULLHANDLE  Bad arguments, unsupported FCF_*, or transport
 *                     error.
 * @retval !=NULLHANDLE Frame HWND on success.
 */
HWND APIENTRY Win32CreateStdWindow(HWND hwndParent, ULONG flStyle,
                                 PULONG pflCreateFlags,
                                 PCSZ pszClientClass, PCSZ pszTitle,
                                 ULONG flClientStyle, HMODULE hmod,
                                 ULONG idResources, HWND *phwndClient)
{
    BYTE   buf[1024];
    WinCreateStdWindow_Args *a = (WinCreateStdWindow_Args *)buf;
    ULONG  off, cbClass, cbTitle;
    ULONG  rc;
    char   szClsBuf[16];
    const char *pClsWire = Fc_PackClassName(pszClientClass, szClsBuf, &cbClass);

    F_DbgEnterContext("parent=%lu style=0x%lx flags=0x%lx class=%p",
                      (unsigned long)hwndParent,
                      (unsigned long)flStyle,
                      (unsigned long)(pflCreateFlags ? *pflCreateFlags : 0),
                      (const void *)pszClientClass);

    if (phwndClient) *phwndClient = NULLHANDLE;

    cbTitle = pszTitle       ? (ULONG)strlen(pszTitle)       : 0;
    if (cbClass > 255) cbClass = 255;
    if (cbTitle > 255) cbTitle = 255;

    if (sizeof(WinCreateStdWindow_Args) + cbClass + cbTitle > sizeof(buf)) {
        F_DbgExitContext("NULLHANDLE (payload too large)");
        return NULLHANDLE;
    }

    a->hwndParent    = hwndParent;
    a->flStyle       = flStyle;
    a->flCreateFlags = pflCreateFlags ? *pflCreateFlags : 0;
    a->flClientStyle = flClientStyle;
    a->hmod          = hmod;
    a->idResources   = idResources;
    a->cbClass       = cbClass;
    a->cbTitle       = cbTitle;
    a->hwndClient    = NULLHANDLE;

    off = sizeof(*a);
    if (cbClass && pClsWire) { memcpy(buf + off, pClsWire, cbClass); off += cbClass; }
    if (cbTitle) { memcpy(buf + off, pszTitle,       cbTitle); off += cbTitle; }

    rc = SendWinAsyncData(NWinCreateStdWindow, 0, buf, off);
    if (rc == 0) {
        F_DbgExitContext("NULLHANDLE (rc=0)");
        return NULLHANDLE;
    }

    if (pflCreateFlags) *pflCreateFlags = a->flCreateFlags;
    if (phwndClient)    *phwndClient    = a->hwndClient;

    F_DbgExitContext("hwndFrame=%lu, hwndClient=%lu",
                     (unsigned long)rc,
                     (unsigned long)a->hwndClient);
    return (HWND)rc;
}

extern "C" HPS     APIENTRY Win32GetPS(HWND hwnd)
{
   return 0;
}

BOOL APIENTRY Win32RegisterClass(HAB hab, PCSZ pszClassName, PFNWP pfnWndProc,
                                  ULONG flStyle, ULONG cbWindowData)
{
    BYTE buf[sizeof(WinRegisterClass_Args) + 32];
    WinRegisterClass_Args *a = (WinRegisterClass_Args *)buf;
    ULONG cbClass, off, cbTotal, rc;
    char szClsBuf[16];
    const char *pClsWire = Fc_PackClassName(pszClassName, szClsBuf, &cbClass);

    F_DbgEnterContext("hab=%lu class=%p",
                      (unsigned long)hab,
                      (const void *)pszClassName);

    if (!pClsWire) {
        F_DbgExitContext("FALSE (null class name)");
        return FALSE;
    }
    if (cbClass == 0 || cbClass > 31) {
        F_DbgExitContext("FALSE (bad class name length)");
        return FALSE;
    }

    a->iHab        = (ULONG)hab;
    a->cbClass     = cbClass;
    a->pfnWndProc  = (ULONG)pfnWndProc;
    a->flStyle     = flStyle;
    a->cbWindowData = cbWindowData;
    off = sizeof(*a) - 1;  /* szClass[1] is placeholder */
    memcpy(buf + off, pClsWire, cbClass);
    cbTotal = off + cbClass;

    rc = SendWinAsync(NWinRegisterClass, (ULONG)hab, buf, cbTotal);
    F_DbgExitContext("%s", rc == 1 ? "TRUE" : "FALSE");
    return (rc == 1) ? TRUE : FALSE;
}

/*!
 * @brief Query information about a registered window class.
 * @param [in]  hab          Anchor block handle.
 * @param [in]  pszClassName Class name (NUL-terminated).
 * @param [out] pClassInfo   Receives class style, window procedure,
 *                           and extra data size.
 * @return TRUE on success, FALSE if class not found or transport error.
 */
BOOL APIENTRY Win32QueryClassInfo(HAB hab, PCSZ pszClassName,
                                   PCLASSINFO pClassInfo)
{
    BYTE  buf[sizeof(WinQueryClassInfo_Args) + 32 + sizeof(ULONG) * 3];
    WinQueryClassInfo_Args *a = (WinQueryClassInfo_Args *)buf;
    ULONG cbClass, off, cbTotal, rc;
    char szClsBuf[16];
    const char *pClsWire = Fc_PackClassName(pszClassName, szClsBuf, &cbClass);

    F_DbgEnterContext("hab=%lu class=%p",
                      (unsigned long)hab,
                      (const void *)pszClassName);

    if (!pClsWire || !pClassInfo) {
        F_DbgExitContext("FALSE (bad args)");
        return FALSE;
    }
    if (cbClass == 0 || cbClass > 31) {
        F_DbgExitContext("FALSE (bad class name length)");
        return FALSE;
    }

    a->iHab    = (ULONG)hab;
    a->cbClass = cbClass;
    off = sizeof(ULONG) * 2;
    memcpy(buf + off, pClsWire, cbClass);
    cbTotal = off + cbClass;

    rc = SendWinAsyncData(NWinQueryClassInfo, (ULONG)hab, buf, cbTotal);
    if (rc != 1) {
        F_DbgExitContext("FALSE (class not found)");
        return FALSE;
    }

    /* Unpack CLASSINFO from reply payload (written in-place by server). */
    struct { ULONG fl; ULONG pfn; ULONG cb; } ci;
    memcpy(&ci, buf, sizeof(ci));
    pClassInfo->flClassStyle  = ci.fl;
    pClassInfo->pfnWindowProc = (PFNWP)ci.pfn;
    pClassInfo->cbWindowData  = ci.cb;

    F_DbgExitContext("TRUE (style=0x%lx, pfn=0x%lx, cb=%lu)",
                     (unsigned long)ci.fl,
                     (unsigned long)ci.pfn,
                     (unsigned long)ci.cb);
    return TRUE;
}

/*!
 * @brief Replace the window procedure for a specific window instance.
 *
 * The server stores the new procedure as the window's subclass proc.
 * The previous subclass procedure is returned. The client-side
 * pfnWndProc registered via WinRegisterClass is stored separately
 * in the class registry and is not affected by this call.
 *
 * @param [in] hwnd       Target window.
 * @param [in] pfnWndProc New window procedure.
 * @return Previous window procedure, or NULL if none was set.
 */
PFNWP APIENTRY Win32SubclassWindow(HWND hwnd, PFNWP pfnWndProc)
{
    WinSubclassWindow_Args a;
    ULONG rc;

    F_DbgEnterContext("hwnd=%lu pfn=0x%lx",
                      (unsigned long)hwnd,
                      (unsigned long)pfnWndProc);

    a.hwnd       = hwnd;
    a.pfnWndProc = (ULONG)pfnWndProc;
    a.pfnOldProc = 0;

    rc = SendWinAsyncData(NWinSubclassWindow, (ULONG)hwnd, &a, sizeof(a));
    if (rc == 0) {
        F_DbgExitContext("NULL (hwnd not found or bad args)");
        return NULL;
    }

    F_DbgExitContext("old=0x%lx (new=0x%lx)",
                     (unsigned long)a.pfnOldProc,
                     (unsigned long)pfnWndProc);
    return (PFNWP)a.pfnOldProc;
}

/*!
 * @brief Call the default window procedure for a window.
 *
 * Routes the message through the window's base WndProc on the server
 * (Fs_Wnd::WndProc, which handles WM_PAINT, WM_CLOSE, WM_HITTEST, etc.).
 *
 * @param [in] hwnd  Target window.
 * @param [in] msg   Message identifier.
 * @param [in] mp1   First message parameter.
 * @param [in] mp2   Second message parameter.
 * @return MRESULT from the default window procedure.
 */
MRESULT APIENTRY Win32DefWindowProc(HWND hwnd, ULONG msg,
                                     MPARAM mp1, MPARAM mp2)
{
    WinDefWindowProc_Args a;
    ULONG rc;

    F_DbgEnterContext("hwnd=%lu msg=0x%lx",
                      (unsigned long)hwnd, (unsigned long)msg);

    a.hwnd = hwnd;
    a.msg  = msg;
    a.mp1  = mp1;
    a.mp2  = mp2;

    rc = SendWinAsync(NWinDefWindowProc, (ULONG)hwnd, &a, sizeof(a));
    F_DbgExitContext("0x%lx", (unsigned long)rc);
    return (MRESULT)rc;
}

/*!
 * @brief Find a child window by its parent and ID.
 * @param [in] hwndParent  Parent window handle.
 * @param [in] id          Child window ID.
 * @return Child window handle, or NULLHANDLE if not found.
 */
HWND APIENTRY Win32WindowFromID(HWND hwndParent, ULONG id)
{
    WinWindowFromID_Args a;
    ULONG rc;
    F_DbgEnterContext("parent=%lu id=0x%lx",
                      (unsigned long)hwndParent, (unsigned long)id);
    a.hwndParent = hwndParent;
    a.id         = id;
    rc = SendWinAsync(NWinWindowFromID, (ULONG)hwndParent, &a, sizeof(a));
    F_DbgExitContext("hwnd=%lu", (unsigned long)rc);
    return (HWND)rc;
}

/* ========================================================================== */
/*  Built-in class proxies                                                    */
/* ========================================================================== */

/*!
 * @brief Client-side proxy for the WC_FRAME window class.
 *
 * Public PM classes are implemented on the server. The proxy gives the
 * client a callable PFNWP for such a class, so WinSubclassWindow can
 * return an address the application is able to chain to. No logging
 * here: Win32DefWindowProc already opens the debug context.
 *
 * @param [in] hwnd  Target window.
 * @param [in] msg   Message identifier.
 * @param [in] mp1   First message parameter.
 * @param [in] mp2   Second message parameter.
 * @return MRESULT produced by the server-side class procedure.
 */

#undef EXPENTRY
#if defined(__OS2__) || defined(__OS2V2__)
#define EXPENTRY _syscall
#else
#define EXPENTRY _stdcall
#endif

static MRESULT EXPENTRY Fc_FrameWndProc(HWND hwnd, ULONG msg,
                                        MPARAM mp1, MPARAM mp2)
{
    return Win32DefWindowProc(hwnd, msg, mp1, mp2);
}

/*!
 * @brief Client-side proxy for the WC_TITLEBAR window class.
 * @param [in] hwnd  Target window.
 * @param [in] msg   Message identifier.
 * @param [in] mp1   First message parameter.
 * @param [in] mp2   Second message parameter.
 * @return MRESULT produced by the server-side class procedure.
 */
static MRESULT EXPENTRY Fc_TitleBarWndProc(HWND hwnd, ULONG msg,
                                           MPARAM mp1, MPARAM mp2)
{
    return Win32DefWindowProc(hwnd, msg, mp1, mp2);
}

/*!
 * @brief Client-side proxy for the WC_BUTTON window class.
 * @param [in] hwnd  Target window.
 * @param [in] msg   Message identifier.
 * @param [in] mp1   First message parameter.
 * @param [in] mp2   Second message parameter.
 * @return MRESULT produced by the server-side class procedure.
 */
static MRESULT EXPENTRY Fc_ButtonWndProc(HWND hwnd, ULONG msg,
                                         MPARAM mp1, MPARAM mp2)
{
    return Win32DefWindowProc(hwnd, msg, mp1, mp2);
}

/*!
 * @brief Client-side proxy for the WC_STATIC window class.
 * @param [in] hwnd  Target window.
 * @param [in] msg   Message identifier.
 * @param [in] mp1   First message parameter.
 * @param [in] mp2   Second message parameter.
 * @return MRESULT produced by the server-side class procedure.
 */
static MRESULT EXPENTRY Fc_StaticWndProc(HWND hwnd, ULONG msg,
                                         MPARAM mp1, MPARAM mp2)
{
    return Win32DefWindowProc(hwnd, msg, mp1, mp2);
}

/*!
 * @brief Client-side proxy for the WC_ENTRYFIELD window class.
 * @param [in] hwnd  Target window.
 * @param [in] msg   Message identifier.
 * @param [in] mp1   First message parameter.
 * @param [in] mp2   Second message parameter.
 * @return MRESULT produced by the server-side class procedure.
 */
static MRESULT EXPENTRY Fc_EntryFieldWndProc(HWND hwnd, ULONG msg,
                                             MPARAM mp1, MPARAM mp2)
{
    return Win32DefWindowProc(hwnd, msg, mp1, mp2);
}

/*!
 * @brief Client-side proxy for the WC_MENU window class.
 * @param [in] hwnd  Target window.
 * @param [in] msg   Message identifier.
 * @param [in] mp1   First message parameter.
 * @param [in] mp2   Second message parameter.
 * @return MRESULT produced by the server-side class procedure.
 */
static MRESULT EXPENTRY Fc_MenuWndProc(HWND hwnd, ULONG msg,
                                       MPARAM mp1, MPARAM mp2)
{
    return Win32DefWindowProc(hwnd, msg, mp1, mp2);
}

/*!
 * @brief Client-side proxy for the WC_COMBOBOX window class.
 * @param [in] hwnd  Target window.
 * @param [in] msg   Message identifier.
 * @param [in] mp1   First message parameter.
 * @param [in] mp2   Second message parameter.
 * @return MRESULT produced by the server-side class procedure.
 */
static MRESULT EXPENTRY Fc_ComboBoxWndProc(HWND hwnd, ULONG msg,
                                           MPARAM mp1, MPARAM mp2)
{
    return Win32DefWindowProc(hwnd, msg, mp1, mp2);
}

/*!
 * @brief Client-side proxy for the WC_LISTBOX window class.
 * @param [in] hwnd  Target window.
 * @param [in] msg   Message identifier.
 * @param [in] mp1   First message parameter.
 * @param [in] mp2   Second message parameter.
 * @return MRESULT produced by the server-side class procedure.
 */
static MRESULT EXPENTRY Fc_ListBoxWndProc(HWND hwnd, ULONG msg,
                                          MPARAM mp1, MPARAM mp2)
{
    return Win32DefWindowProc(hwnd, msg, mp1, mp2);
}

/*!
 * @brief Client-side proxy for the WC_SCROLLBAR window class.
 * @param [in] hwnd  Target window.
 * @param [in] msg   Message identifier.
 * @param [in] mp1   First message parameter.
 * @param [in] mp2   Second message parameter.
 * @return MRESULT produced by the server-side class procedure.
 */
static MRESULT EXPENTRY Fc_ScrollBarWndProc(HWND hwnd, ULONG msg,
                                            MPARAM mp1, MPARAM mp2)
{
    return Win32DefWindowProc(hwnd, msg, mp1, mp2);
}

/*!
 * @brief Client-side proxy for the WC_MLE window class.
 * @param [in] hwnd  Target window.
 * @param [in] msg   Message identifier.
 * @param [in] mp1   First message parameter.
 * @param [in] mp2   Second message parameter.
 * @return MRESULT produced by the server-side class procedure.
 */
static MRESULT EXPENTRY Fc_MleWndProc(HWND hwnd, ULONG msg,
                                      MPARAM mp1, MPARAM mp2)
{
    return Win32DefWindowProc(hwnd, msg, mp1, mp2);
}

/*!
 * @brief Mapping of a built-in PM class atom to its client-side proxy.
 */
typedef struct _FC_CLASSPROXY {
    ATOM  atom;
    PFNWP pfnwp;
} FC_CLASSPROXY;

/*!
 * @brief Built-in PM classes and their client-side proxy procedures.
 *
 * Keys are the native integer atoms LOUSHORT(WC_*) — the same values the
 * server registers in Fs_Server::Fs_Server(), so both sides agree by
 * construction. Only integer forms resolve here: a plain "WC_FRAME"
 * string is a string atom in PM and is not a public class name.
 *
 * Distinct functions per class rather than one shared body: the
 * addresses must be distinguishable through WinQueryClassInfo, and
 * per-class client-side pre-processing gets a place to live.
 */
static const FC_CLASSPROXY Fc_aClassProxies[] = {
    { (ATOM)LOUSHORT((ULONG)(const void *)WC_FRAME),      Fc_FrameWndProc      },
    { (ATOM)LOUSHORT((ULONG)(const void *)WC_TITLEBAR),   Fc_TitleBarWndProc   },
    { (ATOM)LOUSHORT((ULONG)(const void *)WC_BUTTON),     Fc_ButtonWndProc     },
    { (ATOM)LOUSHORT((ULONG)(const void *)WC_STATIC),     Fc_StaticWndProc     },
    { (ATOM)LOUSHORT((ULONG)(const void *)WC_ENTRYFIELD), Fc_EntryFieldWndProc },
    { (ATOM)LOUSHORT((ULONG)(const void *)WC_MENU),       Fc_MenuWndProc       },
    { (ATOM)LOUSHORT((ULONG)(const void *)WC_COMBOBOX),   Fc_ComboBoxWndProc   },
    { (ATOM)LOUSHORT((ULONG)(const void *)WC_LISTBOX),    Fc_ListBoxWndProc    },
    { (ATOM)LOUSHORT((ULONG)(const void *)WC_SCROLLBAR),  Fc_ScrollBarWndProc  },
    { (ATOM)LOUSHORT((ULONG)(const void *)WC_MLE),        Fc_MleWndProc        }
};

/*!
 * @brief Return the client-side proxy procedure of a built-in PM class.
 *
 * Read-only table, no initialisation and no locking required. The atom
 * is supplied by the caller; resolution of a class name to an atom is
 * done elsewhere.
 *
 * @param [in] atom  Class atom; only integer atoms (WC_*) are built-in.
 * @return Proxy procedure, or NULL if the class is not a built-in one.
 * @retval NULL  atom is zero, a string atom, or an unknown integer atom.
 */
PFNWP Fc_QueryClassProxy(ATOM atom)
{
    int i;
    int cEntries;

    if (!F_AtomIsInteger(atom)) return NULL;

    cEntries = (int)(sizeof(Fc_aClassProxies) / sizeof(Fc_aClassProxies[0]));
    for (i = 0; i < cEntries; i++) {
        if (Fc_aClassProxies[i].atom == atom)
            return Fc_aClassProxies[i].pfnwp;
    }
    return NULL;
}

}

