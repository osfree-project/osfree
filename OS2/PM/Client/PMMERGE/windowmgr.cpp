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
#include "F_pmtype.h"
#include "F_debug.h"
#include "F_atom.h"
#include "pmclient.h"
#include <string.h>

#include "pmmerge.hpp"

extern "C"
{

/*!
@brief Return the client-side proxy procedure of a built-in PM class.
Defined at the bottom of this file after the proxy table; declared
here so the class-registry helpers below can resolve built-in
classes during window creation.
@param [in] atom  Class atom (integer atoms only).
@return Proxy procedure, or NULL for a non-built-in class.
*/
PFNWP Fc_QueryClassProxy(ATOM atom);
 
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

/* ======================================================================== */
/*  Client-side class registry and hwnd->procedure table                    */
/* ======================================================================== */

/*! @brief Maximum classes tracked on the client. */
#define FC_MAX_CLASSES    64
/*! @brief Maximum window procedure slots. */
#define FC_MAX_WNDPROCS   256

/*!
@brief One registered class on the client.
Key is the canonical wire bytes produced by Fc_PackClassName.
*/
typedef struct _FC_CLASS_ENTRY {
    BOOL   bUsed;          /*!< TRUE if slot occupied. */
    char   szKey[32];      /*!< Canonical class key bytes. */
    ULONG  cbKey;          /*!< Key length. */
    PFNWP  pfnWndProc;     /*!< Application window procedure. */
    ULONG  flStyle;        /*!< Class style flags. */
    ULONG  cbWindowData;   /*!< Extra window data bytes. */
} FC_CLASS_ENTRY;

/*!
@brief One window procedure slot, keyed by HWND.
*/
typedef struct _FC_WNDPROC_SLOT {
    BOOL  bUsed;           /*!< TRUE if slot occupied. */
    HWND  hwnd;            /*!< Window handle. */
    HWND  hwndParent;      /*!< Parent window handle (for cascade removal). */
    PFNWP pfnEffective;    /*!< Current effective procedure. */
} FC_WNDPROC_SLOT;

/*! @brief Client class registry. */
static FC_CLASS_ENTRY  Fc_aClasses[FC_MAX_CLASSES];
/*! @brief Client window procedure table. */
static FC_WNDPROC_SLOT Fc_aWndProcs[FC_MAX_WNDPROCS];

/*! @brief Acquire the client registry lock. */
static void Fc_Lock(void)   { DosEnterCritSec(); }
/*! @brief Release the client registry lock. */
static void Fc_Unlock(void) { DosExitCritSec();  }

/*!
@brief Find a class entry by canonical key (caller holds lock).
@param [in] pszKey  Key bytes.
@param [in] cbKey   Key length.
@return Entry pointer or NULL if not found.
@retval NULL  Empty key or no match.
*/
static FC_CLASS_ENTRY *Fc_ClassFind(const char *pszKey, ULONG cbKey)
{
    int i;
    if (!pszKey || cbKey == 0) return NULL;
    for (i = 0; i < FC_MAX_CLASSES; i++) {
        if (Fc_aClasses[i].bUsed &&
            Fc_aClasses[i].cbKey == cbKey &&
            memcmp(Fc_aClasses[i].szKey, pszKey, cbKey) == 0)
            return &Fc_aClasses[i];
    }
    return NULL;
}

/*!
@brief Register or update a class in the client registry.
@param [in] pszKey       Canonical key bytes.
@param [in] cbKey        Key length.
@param [in] pfnWndProc   Application window procedure.
@param [in] flStyle      Class style.
@param [in] cbWindowData Extra data size.
@return TRUE on success, FALSE if key invalid or table full.
*/
static BOOL Fc_ClassRegister(const char *pszKey, ULONG cbKey,
                             PFNWP pfnWndProc, ULONG flStyle, ULONG cbWindowData)
{
    FC_CLASS_ENTRY *pEntry;
    int i, iFree = -1;

    if (!pszKey || cbKey == 0 || cbKey >= sizeof(Fc_aClasses[0].szKey))
        return FALSE;

    Fc_Lock();
    pEntry = Fc_ClassFind(pszKey, cbKey);
    if (pEntry) {
        pEntry->pfnWndProc   = pfnWndProc;
        pEntry->flStyle      = flStyle;
        pEntry->cbWindowData = cbWindowData;
        Fc_Unlock();
        return TRUE;
    }
    for (i = 0; i < FC_MAX_CLASSES; i++) {
        if (!Fc_aClasses[i].bUsed) { iFree = i; break; }
    }
    if (iFree < 0) {
        Fc_Unlock();
        return FALSE;
    }
    Fc_aClasses[iFree].bUsed        = TRUE;
    Fc_aClasses[iFree].cbKey        = cbKey;
    memcpy(Fc_aClasses[iFree].szKey, pszKey, cbKey);
    Fc_aClasses[iFree].pfnWndProc   = pfnWndProc;
    Fc_aClasses[iFree].flStyle      = flStyle;
    Fc_aClasses[iFree].cbWindowData = cbWindowData;
    Fc_Unlock();
    return TRUE;
}

/*!
@brief Resolve the effective client-side procedure for a class key.
Built-in integer-atom classes resolve to their Fc_QueryClassProxy
proxy; user classes resolve from the local registry.
@param [in] pszKey  Canonical key bytes.
@param [in] cbKey   Key length.
@return Callable PFNWP or NULL if the class has no local procedure.
*/
static PFNWP Fc_ClassResolveProc(const char *pszKey, ULONG cbKey)
{
    ATOM atom = 0;
    PFNWP pfnProxy;
    FC_CLASS_ENTRY *pEntry;

    if (!pszKey || cbKey == 0) return NULL;

    if (pszKey[0] == '#') {
        atom = F_AtomFromHashString(pszKey);
        pfnProxy = Fc_QueryClassProxy(atom);
        if (pfnProxy) return pfnProxy;
    } else if (pszKey[0] == '!' && cbKey == 3) {
        atom = (ATOM)(((UCHAR)pszKey[1]) | ((UCHAR)pszKey[2] << 8));
        pfnProxy = Fc_QueryClassProxy(atom);
        if (pfnProxy) return pfnProxy;
    }

    Fc_Lock();
    pEntry = Fc_ClassFind(pszKey, cbKey);
    Fc_Unlock();
    return pEntry ? pEntry->pfnWndProc : NULL;
}

/*!
@brief Record a window's effective procedure.
@param [in] hwnd  Window handle.
@param [in] hwndParent  Parent window handle.
@param [in] pfn   Effective procedure (must be non-NULL).
*/
static void Fc_WndRecord(HWND hwnd, HWND hwndParent, PFNWP pfn)
{
    int i, iFree = -1;
    if (!hwnd || !pfn) return;
    Fc_Lock();
    for (i = 0; i < FC_MAX_WNDPROCS; i++) {
        if (Fc_aWndProcs[i].bUsed && Fc_aWndProcs[i].hwnd == hwnd) {
            Fc_aWndProcs[i].hwndParent   = hwndParent;
            Fc_aWndProcs[i].pfnEffective = pfn;
            Fc_Unlock();
            return;
        }
        if (!Fc_aWndProcs[i].bUsed && iFree < 0) iFree = i;
    }
    if (iFree >= 0) {
        Fc_aWndProcs[iFree].bUsed        = TRUE;
        Fc_aWndProcs[iFree].hwnd         = hwnd;
        Fc_aWndProcs[iFree].hwndParent   = hwndParent;
        Fc_aWndProcs[iFree].pfnEffective = pfn;
    }
    Fc_Unlock();
}

/*!
 * @brief Recursively remove descendants of hwnd from the client table (caller holds lock).
 */
static void Fc_WndRemoveChildrenLocked(HWND hwnd)
{
    int i;
    if (!hwnd) return;
    for (i = 0; i < FC_MAX_WNDPROCS; i++) {
        if (Fc_aWndProcs[i].bUsed && Fc_aWndProcs[i].hwndParent == hwnd) {
           HWND child = Fc_aWndProcs[i].hwnd;
            Fc_aWndProcs[i].bUsed        = FALSE;
            Fc_aWndProcs[i].hwnd         = NULLHANDLE;
            Fc_aWndProcs[i].hwndParent   = NULLHANDLE;
            Fc_aWndProcs[i].pfnEffective = NULL;
            Fc_WndRemoveChildrenLocked(child);
        }
    }
}

/*!
 * @brief Remove a window and its descendants from the client table.
 * @param [in] hwnd  Window handle.
 */
static void Fc_WndRemove(HWND hwnd)
{
    int i;
    if (!hwnd) return;
    Fc_Lock();
    Fc_WndRemoveChildrenLocked(hwnd);
    for (i = 0; i < FC_MAX_WNDPROCS; i++) {
        if (Fc_aWndProcs[i].bUsed && Fc_aWndProcs[i].hwnd == hwnd) {
            Fc_aWndProcs[i].bUsed        = FALSE;
            Fc_aWndProcs[i].hwnd         = NULLHANDLE;
            Fc_aWndProcs[i].hwndParent   = NULLHANDLE;
            Fc_aWndProcs[i].pfnEffective = NULL;
            break;
        }
    }
    Fc_Unlock();
}

/*!
@brief Query the effective procedure for a window.
Used by the local dispatch path in the message-queue domain.
@param [in] hwnd  Window handle.
@return Effective procedure or NULL if the window is not local.
*/
PFNWP Fc_WndQueryProc(HWND hwnd)
{
    int i;
    PFNWP pfn = NULL;
    if (!hwnd) return NULL;
    Fc_Lock();
    for (i = 0; i < FC_MAX_WNDPROCS; i++) {
        if (Fc_aWndProcs[i].bUsed && Fc_aWndProcs[i].hwnd == hwnd) {
            pfn = Fc_aWndProcs[i].pfnEffective;
            break;
        }
    }
    Fc_Unlock();
    return pfn;
}

/*!
@brief Replace a window's effective procedure (client-side subclass).
@param [in] hwnd     Window handle.
@param [in] pfnNew   New procedure.
@return Previous effective procedure, or NULL if hwnd is not local.
*/
static PFNWP Fc_WndSetProc(HWND hwnd, PFNWP pfnNew)
{
    int i;
    PFNWP pfnOld = NULL;
    if (!hwnd) return NULL;
    Fc_Lock();
    for (i = 0; i < FC_MAX_WNDPROCS; i++) {
        if (Fc_aWndProcs[i].bUsed && Fc_aWndProcs[i].hwnd == hwnd) {
            pfnOld = Fc_aWndProcs[i].pfnEffective;
            Fc_aWndProcs[i].pfnEffective = pfnNew;
            break;
        }
    }
    Fc_Unlock();
    return pfnOld;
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
    PFNWP pfnClass;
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
    if (hwnd != NULLHANDLE && pClsWire != NULL) {
        pfnClass = Fc_ClassResolveProc(pClsWire, cbClass);
        if (pfnClass) Fc_WndRecord(hwnd, hwndParent, pfnClass);
    }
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

    F_DbgEnterContext("hwnd=%lu", hwnd);

    rc = Fc_SesSendCommand(F_CMD_WIN(NWinDestroyWindow), (ULONG)hwnd);
    if (rc == 1) Fc_WndRemove(hwnd);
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
    PFNWP pfnClient;
    const char *pClsWire = Fc_PackClassName(pszClientClass, szClsBuf, &cbClass);

    F_DbgEnterContext("parent=%lu style=0x%lx flags=0x%lx class=%p",
                      (unsigned long)hwndParent,
                      (unsigned long)flStyle,
                      (unsigned long)(pflCreateFlags ? *pflCreateFlags : 0),
                      (const void *)pszClientClass);

    if (phwndClient) *phwndClient = NULLHANDLE;

    if (!pflCreateFlags) {
        F_DbgExitContext("NULLHANDLE (null pflCreateFlags)");
        return NULLHANDLE;
    }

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
    Fc_WndRecord((HWND)rc, hwndParent,
                 Fc_QueryClassProxy((ATOM)LOUSHORT((ULONG)(const void *)WC_FRAME)));
    if (a->hwndClient != NULLHANDLE && pClsWire != NULL) {
        pfnClient = Fc_ClassResolveProc(pClsWire, cbClass);
        if (pfnClient) Fc_WndRecord(a->hwndClient, (HWND)rc, pfnClient);
    }
    if (a->flCreateFlags & FCF_TITLEBAR) {
        HWND hwndTb = Win32WindowFromID((HWND)rc, FID_TITLEBAR);
        if (hwndTb)
            Fc_WndRecord(hwndTb, (HWND)rc,
                         Fc_QueryClassProxy((ATOM)LOUSHORT((ULONG)(const void *)WC_TITLEBAR)));
    }
    if (a->flCreateFlags & FCF_SYSMENU) {
        HWND hwndSm = Win32WindowFromID((HWND)rc, FID_SYSMENU);
        if (hwndSm)
            Fc_WndRecord(hwndSm, (HWND)rc,
                         Fc_QueryClassProxy((ATOM)LOUSHORT((ULONG)(const void *)WC_MENU)));
    }
    if (a->flCreateFlags & (FCF_MINBUTTON | FCF_MAXBUTTON)) {
        HWND hwndMm = Win32WindowFromID((HWND)rc, FID_MINMAX);
        if (hwndMm)
            Fc_WndRecord(hwndMm, (HWND)rc,
                         Fc_QueryClassProxy((ATOM)LOUSHORT((ULONG)(const void *)WC_MENU)));
    }
    if (a->flCreateFlags & FCF_MENU) {
        HWND hwndMn = Win32WindowFromID((HWND)rc, FID_MENU);
        if (hwndMn)
            Fc_WndRecord(hwndMn, (HWND)rc,
                         Fc_QueryClassProxy((ATOM)LOUSHORT((ULONG)(const void *)WC_MENU)));
    }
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

    a->iHab         = (ULONG)hab;
    a->cbClass      = cbClass;
    a->pfnWndProc   = (ULONG)pfnWndProc;
    a->flStyle      = flStyle;
    a->cbWindowData = cbWindowData;
    off = sizeof(ULONG) * 5;  /* offsetof(szClass) = 20 */
    memcpy(buf + off, pClsWire, cbClass);
    cbTotal = off + cbClass;

    rc = SendWinAsync(NWinRegisterClass, (ULONG)hab, buf, cbTotal);
    if (rc == 1)
        Fc_ClassRegister(pClsWire, cbClass, pfnWndProc, flStyle, cbWindowData);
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
    /* Built-in classes carry no client procedure on the server;
     * substitute the local proxy so the returned pointer is callable. */
    if (ci.pfn == 0) {
        ATOM atomSub = 0;
        if (pClsWire[0] == '#') {
            atomSub = F_AtomFromHashString(pClsWire);
        } else if (cbClass == 3 && pClsWire[0] == '!') {
            atomSub = (ATOM)(((UCHAR)pClsWire[1]) | ((UCHAR)pClsWire[2] << 8));
        }
        if (atomSub != 0) ci.pfn = (ULONG)Fc_QueryClassProxy(atomSub);
    }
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
@brief Replace the window procedure for a specific window instance.
Performed entirely on the client: the effective procedure is stored
in the local hwnd table, so local dispatch picks up the new head of
the subclass chain. The previous procedure is returned and remains
callable for chaining.
@param [in] hwnd       Target window.
@param [in] pfnWndProc New window procedure.
@return Previous window procedure, or NULL if hwnd is not a locally
        created window.
@retval NULL  hwnd not found in the local table.
*/
PFNWP APIENTRY Win32SubclassWindow(HWND hwnd, PFNWP pfnWndProc)
{
    PFNWP pfnOld;
    F_DbgEnterContext("hwnd=%lu pfn=0x%lx",
                      (unsigned long)hwnd,
                      (unsigned long)pfnWndProc);
    pfnOld = Fc_WndSetProc(hwnd, pfnWndProc);
    if (pfnOld == NULL) {
        F_DbgExitContext("NULL (hwnd not local)");
        return NULL;
    }
    F_DbgExitContext("old=0x%lx (new=0x%lx)",
                     (unsigned long)pfnOld,
                     (unsigned long)pfnWndProc);
    return pfnOld;
}

/*!
 * @brief Shared marshalling helper for NWinDefWindowProc and NWinSendMsg.
 *
 * Both wire structures share the exact same 16-byte header layout
 * { HWND hwnd; ULONG msg; MPARAM mp1; MPARAM mp2; } followed by
 * [cbBlob1][blob1][cbBlob2][blob2].
 *
 * @param [in] fnCode  NWinDefWindowProc or NWinSendMsg.
 * @param [in] hwnd    Target window.
 * @param [in] msg     Message identifier.
 * @param [in] mp1     First message parameter.
 * @param [in] mp2     Second message parameter.
 * @return MRESULT from the server-side procedure.
 */

static MRESULT Fc_SendServerWndCall(ULONG fnCode, HWND hwnd, ULONG msg,
                                    MPARAM mp1, MPARAM mp2)
{
    F_DbgEnterContext("hwnd=%lu msg=0x%lx",
                      (unsigned long)hwnd, (unsigned long)msg);

    F_PmTypeInit();
    const FS_MSGDESC *pDesc = F_PmTypeFindMsg(msg);

    BYTE   blob1[F_PM_MAX_MARSHAL];
    BYTE   blob2[F_PM_MAX_MARSHAL];
    ULONG  cbBlob1 = 0, cbBlob2 = 0;
    MPARAM wireMp1 = mp1;
    MPARAM wireMp2 = mp2;

    if (pDesc && F_PmTypeIsPointer(pDesc->dt1) && mp1 != 0) {
        if (pDesc->dir1 == RUM_IN || pDesc->dir1 == RUM_INOUT) {
            cbBlob1 = F_PmPackParam(pDesc->dt1, (PVOID)mp1,
                                    blob1, sizeof(blob1));
            if (cbBlob1 == 0) {
                F_DbgExitContext("0 (pack mp1 failed)");
                return 0;
            }
        }
        wireMp1 = 0;
    }
    if (pDesc && F_PmTypeIsPointer(pDesc->dt2) && mp2 != 0) {
        if (pDesc->dir2 == RUM_IN || pDesc->dir2 == RUM_INOUT) {
            cbBlob2 = F_PmPackParam(pDesc->dt2, (PVOID)mp2,
                                    blob2, sizeof(blob2));
            if (cbBlob2 == 0) {
                F_DbgExitContext("0 (pack mp2 failed)");
                return 0;
            }
        }
        wireMp2 = 0;
    }

    ULONG outReserve = 0;
    if (pDesc) {
        if (F_PmTypeIsPointer(pDesc->dt1) && mp1 != 0 &&
            (pDesc->dir1 == RUM_INOUT || pDesc->dir1 == RUM_OUT))
            outReserve += F_PM_MAX_MARSHAL;
        if (F_PmTypeIsPointer(pDesc->dt2) && mp2 != 0 &&
            (pDesc->dir2 == RUM_INOUT || pDesc->dir2 == RUM_OUT))
            outReserve += F_PM_MAX_MARSHAL;
    }

    ULONG cbTotal = sizeof(WinSendMsg_Args)
                  + sizeof(ULONG) + cbBlob1
                  + sizeof(ULONG) + cbBlob2
                  + outReserve;
    BYTE buf[sizeof(WinSendMsg_Args) + sizeof(ULONG) * 2 + F_PM_MAX_MARSHAL * 2];
    if (cbTotal > sizeof(buf)) {
        F_DbgExitContext("0 (payload too large)");
        return 0;
    }

    WinSendMsg_Args *a = (WinSendMsg_Args *)buf;
    a->hwnd = hwnd;
    a->msg  = msg;
    a->mp1  = wireMp1;
    a->mp2  = wireMp2;

    ULONG off = sizeof(WinSendMsg_Args);
    *(ULONG *)(buf + off) = cbBlob1; off += sizeof(ULONG);
    if (cbBlob1 > 0) { memcpy(buf + off, blob1, cbBlob1); off += cbBlob1; }
    *(ULONG *)(buf + off) = cbBlob2; off += sizeof(ULONG);
    if (cbBlob2 > 0) { memcpy(buf + off, blob2, cbBlob2); off += cbBlob2; }

    ULONG rc = (fnCode == NWinSendMsg || outReserve > 0)
             ? SendWinAsyncData(fnCode, (ULONG)hwnd, buf, cbTotal)
             : SendWinAsync(fnCode, (ULONG)hwnd, buf, cbTotal);

    if (pDesc && rc != 0 && outReserve > 0) {
        off = sizeof(WinSendMsg_Args);
        ULONG rCbBlob1 = *(ULONG *)(buf + off); off += sizeof(ULONG);
        PBYTE pReply1  = buf + off;             off += rCbBlob1;
        ULONG rCbBlob2 = *(ULONG *)(buf + off); off += sizeof(ULONG);
        PBYTE pReply2  = buf + off;

        if ((pDesc->dir1 == RUM_INOUT || pDesc->dir1 == RUM_OUT) &&
            mp1 != 0 && rCbBlob1 > 0) {
            F_PmUnpackReplyParam(pDesc->dt1, pReply1, rCbBlob1, (PVOID)mp1);
        }
        if ((pDesc->dir2 == RUM_INOUT || pDesc->dir2 == RUM_OUT) &&
            mp2 != 0 && rCbBlob2 > 0) {
            F_PmUnpackReplyParam(pDesc->dt2, pReply2, rCbBlob2, (PVOID)mp2);
        }
    }

    F_DbgExitContext("0x%lx", (unsigned long)rc);
    return (MRESULT)rc;
}

/*!
 * @brief Call the default window procedure for a window.
 *
 * Routes the message strictly through the base Fs_Wnd::WndProc on the
 * server (handling WM_PAINT, WM_CLOSE, WM_HITTEST, etc.), bypassing
 * class-specific overrides.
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
    MRESULT mres;
    F_DbgEnterContext("hwnd=%lu msg=0x%lx",
                      (unsigned long)hwnd, (unsigned long)msg);
    mres = Fc_SendServerWndCall(NWinDefWindowProc, hwnd, msg, mp1, mp2);
    F_DbgExitContext("0x%lx", (unsigned long)mres);
    return mres;
}

HAB APIENTRY Win32Initialize(ULONG flOptions)
{
    PTIB ptib;
    PPIB ppib;
    ULONG iHab;

    F_DbgEnterContext("flOptions=%lu)", flOptions);

    if (Fc_SesConnect(NULL) != 0) {
        F_DbgExitContext("NULLHANDLE (Fc_SesConnect failed)");
        return NULLHANDLE;
    }

    DosGetInfoBlocks(&ptib, &ppib);
    if (ptib->tib_ptib2->tib2_ultid == 0) {
        Fc_SesDisconnect();
        F_DbgExitContext("NULLHANDLE (tid=0)");
        return NULLHANDLE;
    }

    iHab = Fc_SesSendCommand(F_CMD_WIN(NWinInitialize), ptib->tib_ptib2->tib2_ultid);
    if (iHab == 0 || iHab == (ULONG)-1) {
        Fc_SesDisconnect();
        F_DbgExitContext("NULLHANDLE (NWinInitialize, tid=%lu, rc=0x%lx)",
                      ptib->tib_ptib2->tib2_ultid, (unsigned long)iHab);
        return NULLHANDLE;
    }

    F_DbgExitContext("HAB=%lu (tid=%lu)", (unsigned long)iHab, ptib->tib_ptib2->tib2_ultid);
    return (HAB)iHab;
}

BOOL APIENTRY Win32Terminate(HAB hab)
{
    ULONG rc;

    F_DbgEnterContext("hab=%lu", (unsigned long)hab);

    rc = Fc_SesSendCommand(F_CMD_WIN(NWinTerminate), (ULONG)hab);
    Fc_SesDisconnect();

    F_DbgExitContext("%s (rc=0x%lx)", (rc == 1) ? "TRUE" : "FALSE", (unsigned long)rc);
    return (rc == 1) ? TRUE : FALSE;
}

/* ========================================================================== */
/*  Built-in class proxies                                                    */
/* ========================================================================== */

/*!
 * @brief Client-side proxy for the WC_FRAME window class.
 *
 * Public PM classes are implemented on the server. The proxy gives the
 * client a callable PFNWP for such a class, so WinSubclassWindow can
 * return an address the application is able to chain to.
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
    return Fc_SendServerWndCall(NWinSendMsg, hwnd, msg, mp1, mp2);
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
    return Fc_SendServerWndCall(NWinSendMsg, hwnd, msg, mp1, mp2);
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
    return Fc_SendServerWndCall(NWinSendMsg, hwnd, msg, mp1, mp2);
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
    return Fc_SendServerWndCall(NWinSendMsg, hwnd, msg, mp1, mp2);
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
    return Fc_SendServerWndCall(NWinSendMsg, hwnd, msg, mp1, mp2);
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
    return Fc_SendServerWndCall(NWinSendMsg, hwnd, msg, mp1, mp2);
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
    return Fc_SendServerWndCall(NWinSendMsg, hwnd, msg, mp1, mp2);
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
    return Fc_SendServerWndCall(NWinSendMsg, hwnd, msg, mp1, mp2);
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
    return Fc_SendServerWndCall(NWinSendMsg, hwnd, msg, mp1, mp2);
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
    return Fc_SendServerWndCall(NWinSendMsg, hwnd, msg, mp1, mp2);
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

