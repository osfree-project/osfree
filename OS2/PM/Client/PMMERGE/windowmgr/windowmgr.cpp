#define INCL_PM
#include "F_platform.h"
#include "F_cmd.h"
#include "F_debug.h"
#include "pmclient.h"
#include <string.h>

#define DBG_TAG "PMMERGE"

extern "C"
{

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

/* ---- Window lifecycle proxies (PMMERGE) ---- */

/*! @brief 16-byte wire response header. */
struct FPM_RESP_HEADER {
    ULONG ulStatus;
    ULONG ulResult;
    ULONG cbPayload;
    ULONG ulLastError;
};

/*! @brief Send one async WIN command with payload; return server ulResult. */
static ULONG SendWinAsync(ULONG fnCode, ULONG data, const void *args, ULONG cbArgs)
{
    struct FPM_RESP_HEADER resp;
    LONG  received = 0;
    ULONG cb = cbArgs;

    if (Fc_SesPostCommand(F_CMD_WIN(fnCode), data) != 0) return 0;
    if (Fc_SesPostData(&cb, sizeof(cb)) != 0) return 0;
    if (cb > 0 && args && Fc_SesPostData((PVOID)args, cb) != 0) return 0;

    if (Fc_SesGetData(&resp, &received, sizeof(resp)) != 0) return 0;
    if (received < (LONG)sizeof(resp)) return 0;
    if (resp.ulStatus != 0) return 0;
    return resp.ulResult;
}

/*!
 * @brief Send one async WIN command; copy the reply payload back
 *        into `args` in place.
 *
 * The counterpart of SendWinAsync for commands whose server-side
 * reply includes an updated copy of the input argument structure
 * (currently NWinGetMsg, whose out QMSG is written back into
 * WinGetMsg_Args.qmsg). Uses cbArgs on the way out and
 * FPM_RESP_HEADER.cbPayload on the way back, matching HandleWinCall's
 * "in-place payload" contract.
 *
 * @param [in]     fnCode  NWin* opcode (async, no NWIN_SYNC_FLAG).
 * @param [in]     data    Primary handle for Fc_SesPostCommand.
 * @param [in,out] args    Input payload; receives the reply payload
 *                         when cbPayload > 0.
 * @param [in]     cbArgs  Size of `args` in bytes.
 * @return Server ulResult; 0 on transport error or cbPayload too large.
 * @retval 0  Transport error, status != 0, or reply larger than cbArgs.
 * @retval >0 Server ulResult (BOOL, handle, or MRESULT).
 */
static ULONG SendWinAsyncData(ULONG fnCode, ULONG data,
                               void *args, ULONG cbArgs)
{
    struct FPM_RESP_HEADER resp;
    LONG  received = 0;
    LONG  len      = 0;
    ULONG cb       = cbArgs;

    if (Fc_SesPostCommand(F_CMD_WIN(fnCode), data) != 0) return 0;
    if (Fc_SesPostData(&cb, sizeof(cb)) != 0) return 0;
    if (cb > 0 && args && Fc_SesPostData(args, cb) != 0) return 0;

    if (Fc_SesGetData(&resp, &received, sizeof(resp)) != 0) return 0;
    if (received < (LONG)sizeof(resp)) return 0;
    if (resp.ulStatus != 0) return 0;

    if (resp.cbPayload > 0) {
        if (!args || resp.cbPayload > cbArgs) return 0;
        if (Fc_SesGetData(args, &len, (LONG)resp.cbPayload) != 0) return 0;
    }
    return resp.ulResult;
}

/*!
 * @brief Create a window.
 *
 * Wire: hwndParent in `data`, variable-length payload.
 * Class/name lengths are explicit (no NUL in payload). pCtlData and
 * pPresParams are marshalled as opaque blobs; their own header (first
 * 2 bytes USHORT for ctlData, first 4 bytes ULONG for presParams)
 * gives the size, per WinCreateWindow contract.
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

    F_DbgEnterContext("class=%s title=%s style=0x%lx",
                            pszClass ? pszClass : "(null)",
                            pszName  ? pszName  : "(null)",
                            (unsigned long)flStyle);

    cbClass = pszClass ? (ULONG)strlen(pszClass) : 0;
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
    if (cbClass) { memcpy(buf + off, pszClass, cbClass); off += cbClass; }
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

HMQ APIENTRY Win32CreateMsgQueue(HAB hab, LONG cmsg)
{
    (void)cmsg;  /* PM v3+: lQueuesize is ignored */
    return (HMQ)Fc_SesSendCommand(F_CMD_WIN(NWinCreateMsgQueue), (ULONG)hab);
}

BOOL APIENTRY Win32DestroyMsgQueue(HMQ hmq)
{
    return (BOOL)Fc_SesSendCommand(F_CMD_WIN(NWinDestroyMsgQueue), (ULONG)hmq);
}

/*!
 * @brief Post a message to a window's message queue.
 *
 * WinPostMsg returns immediately; the message is placed on the queue
 * owned by the HAB that created the window. The server-side queue
 * (Fs_Queue, one per HAB) is where the QMSG is stored.
 *
 * Wire: async NWinPostMsg, hwnd in `data`, WinPostMsg_Args as
 * payload. Uses SendWinAsync so the cbArgs prefix goes on the wire,
 * matching what HandleWinCall's async path expects.
 *
 * @param [in] hwnd  Target window handle.
 * @param [in] msg   Message id (WM_USER and above for user messages).
 * @param [in] mp1   First message parameter.
 * @param [in] mp2   Second message parameter.
 * @return TRUE if the message was queued, FALSE otherwise.
 * @retval TRUE   Message queued.
 * @retval FALSE  Message not queued (unknown hwnd, no queue on the
 *                owning HAB, or transport error).
 */
BOOL Win32PostMsg(HWND hwnd, ULONG msg, MPARAM mp1, MPARAM mp2)
{
    WinPostMsg_Args a;
    ULONG rc;

    a.hwnd = hwnd;
    a.msg  = msg;
    a.mp1  = mp1;
    a.mp2  = mp2;

    rc = SendWinAsync(NWinPostMsg, (ULONG)hwnd, &a, sizeof(a));
    return (rc == 1) ? TRUE : FALSE;
}

/*!
 * @brief Retrieve the next message from the calling thread's queue.
 *
 * Blocks until a message is available (the server side blocks on
 * Fs_Queue::Get via an event semaphore). Returns FALSE if WM_QUIT was
 * received; per EDM2 WinGetMsg, WM_QUIT terminates the loop without
 * being delivered to the caller.
 *
 * Message filtering (hwndFilter / msgFirst / msgLast) is accepted for
 * API compatibility but not applied yet.
 *
 * @param [in]  hab        Anchor block of the calling thread.
 * @param [out] pqmsg      Receives the extracted message.
 * @param [in]  hwndFilter Window filter (0 = any window).
 * @param [in]  msgFirst   First message id (0 = WM_FIRST).
 * @param [in]  msgLast    Last message id (0 = WM_LAST).
 * @return TRUE if a message was retrieved, FALSE otherwise.
 * @retval TRUE   Message delivered into *pqmsg.
 * @retval FALSE  pqmsg == NULL, no queue on the calling HAB, transport
 *                error, or WM_QUIT was received (no message delivered).
 */
BOOL APIENTRY Win32GetMsg(HAB hab, PQMSG pqmsg, HWND hwndFilter,
                        ULONG msgFirst, ULONG msgLast)
{
    WinGetMsg_Args a;
    ULONG rc;

    F_DbgEnterContext("hab=%lu filter=%lu first=0x%lx last=0x%lx",
                      (unsigned long)hab, (unsigned long)hwndFilter,
                      (unsigned long)msgFirst, (unsigned long)msgLast);

    if (!pqmsg) {
        F_DbgExitContext("FALSE (pqmsg NULL)");
        return FALSE;
    }

    a.iHab       = (ULONG)hab;
    a.hwndFilter = hwndFilter;
    a.msgFirst   = msgFirst;
    a.msgLast    = msgLast;
    /* a.qmsg is out; zero it so a failed Get is observably "no message". */
    a.qmsg.hwnd       = NULLHANDLE;
    a.qmsg.msg        = 0;
    a.qmsg.mp1        = 0;
    a.qmsg.mp2        = 0;
    a.qmsg.time       = 0;
    a.qmsg.ptl.x      = 0;
    a.qmsg.ptl.y      = 0;

    rc = SendWinAsyncData(NWinGetMsg, 0, &a, sizeof(a));
    if (rc != 1) {
        F_DbgExitContext("FALSE (rc=0x%lx)", (unsigned long)rc);
        return FALSE;
    }

    *pqmsg = a.qmsg;
    F_DbgExitContext("TRUE (hwnd=%lu, msg=0x%lx)",
                     (unsigned long)a.qmsg.hwnd,
                     (unsigned long)a.qmsg.msg);
    return TRUE;
}

/*!
 * @brief Dispatch a message to its target window's procedure.
 *
 * Sends the QMSG to the server, which calls the server-side default
 * window procedure (Fs_WndList::DefWindowProc) and returns the
 * message result. Until per-class Server*WndProc implementations
 * appear (Phase 5 / D3), every message goes through the default
 * handler. The server-side default is the analogue of PMWIN's
 * WinDefWindowProc.
 *
 * @param [in] hab    Anchor block of the calling thread.
 * @param [in] pqmsg  Message to dispatch.
 * @return Message result (MRESULT); 0 on transport error.
 * @retval 0  Transport error, or handled with a zero result.
 * @retval !=0 Message result returned by the window procedure.
 */
MRESULT APIENTRY Win32DispatchMsg(HAB hab, PQMSG pqmsg)
{
    WinDispatchMsg_Args a;
    ULONG rc;

    F_DbgEnterContext("hab=%lu", (unsigned long)hab);

    if (!pqmsg) {
        F_DbgExitContext("0 (pqmsg NULL)");
        return 0;
    }

    a.iHab = (ULONG)hab;
    a.qmsg = *pqmsg;

    rc = SendWinAsync(NWinDispatchMsg, 0, &a, sizeof(a));
    F_DbgExitContext("0x%lx (hwnd=%lu, msg=0x%lx)",
                     (unsigned long)rc,
                     (unsigned long)pqmsg->hwnd,
                     (unsigned long)pqmsg->msg);
    return (MRESULT)rc;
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
 * The returned rcl is the full window rectangle in device
 * coordinates; no update-region tracking is performed yet.
 *
 * @param [in]  hwnd  Target window.
 * @param [in]  hps   Ignored (PM allows NULLHANDLE here; cached PS
 *                    is not supported).
 * @param [out] prcl  Receives the invalid rectangle (full window).
 *                    May be NULL.
 * @return HPS on success, NULLHANDLE on error.
 * @retval NULLHANDLE  hwnd not found, no DC, or PS allocation failed.
 * @retval !=NULLHANDLE Fresh Normal PS.
 */
HPS APIENTRY Win32BeginPaint(HWND hwnd, HPS hps, PRECTL prcl)
{
    WinBeginPaint_Args a;
    ULONG rc;

    F_DbgEnterContext("hwnd=%lu", (unsigned long)hwnd);

    a.hwnd = hwnd;
    a.hps  = hps;
    /* rcl is out; zero it so a failed call is observably "no rect". */
    a.rcl.xLeft   = 0;
    a.rcl.yBottom = 0;
    a.rcl.xRight  = 0;
    a.rcl.yTop    = 0;

    rc = SendWinAsyncData(NWinBeginPaint, (ULONG)hwnd, &a, sizeof(a));
    if (rc == 0) {
        F_DbgExitContext("NULLHANDLE (rc=0)");
        return NULLHANDLE;
    }

    if (prcl) *prcl = a.rcl;

    F_DbgExitContext("hps=%p (rcl={%ld,%ld,%ld,%ld})",
                     (void*)a.hps,
                     (long)a.rcl.xLeft, (long)a.rcl.yBottom,
                     (long)a.rcl.xRight, (long)a.rcl.yTop);
    return a.hps;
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

    F_DbgEnterContext("parent=%lu style=0x%lx flags=0x%lx class=%s",
                      (unsigned long)hwndParent,
                      (unsigned long)flStyle,
                      (unsigned long)(pflCreateFlags ? *pflCreateFlags : 0),
                      pszClientClass ? pszClientClass : "(null)");

    if (phwndClient) *phwndClient = NULLHANDLE;

    cbClass = pszClientClass ? (ULONG)strlen(pszClientClass) : 0;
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
    if (cbClass) { memcpy(buf + off, pszClientClass, cbClass); off += cbClass; }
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

}

#if 0
// old code
#include <FreePM.hpp>
#include <pmclient.h>
//#include <habmgr.hpp>
#include <F_hab.hpp>

//#define debug(...)

#include "F_def.hpp"
#include "debug.h"

extern class _FreePM_HAB  _hab;

extern "C" BOOL    APIENTRY Win32ShowWindow(HWND hwnd, BOOL fShow)
{
 debug(6, 2)( __FUNCTION__ "is not yet implemented\n");
   //todo
    return TRUE;
}


extern "C" BOOL    APIENTRY Win32QueryWindowRect(HWND hwnd, PRECTL prclDest)
{
 debug(6, 2)( __FUNCTION__ "is not yet implemented\n");
   //todo
    return TRUE;
}

extern "C" BOOL   APIENTRY Win32QueryWindowPos(HWND hwnd,
                                  PSWP pswp)
{
 debug(6, 2)( __FUNCTION__ "is not yet implemented\n");
   //todo
    return TRUE;
}


extern "C" BOOL   APIENTRY Win32SetMultWindowPos(HAB hab,
                                    PSWP pswp,
                                    ULONG cswp)
{
 debug(6, 2)( __FUNCTION__ "is not yet implemented\n");
   //todo
    return TRUE;
}

/////////////////////////////WinSetWindowPos//////////////////////////////////////
/*
 If a window created with the CS_SAVEBITS style is reduced, the screen image saved is used to redraw
 the area uncovered when the window size changes, if those bits are still valid.

 If the CS_SIZEREDRAW style is present, the entire window area is assumed invalid if sized. Otherwise,
 WM_CALCVALIDRECTS is sent to the window to inform the window manager which bits it may be
 possible to preserve.

 Messages sent from WinSetWindowPos and WinSetMultWindowPos have specific orderings within the
 window-positioning process.  The process begins with redundancy checks and precalculations on every
 window for each requested operation. For example, if SWP_SHOW is present but the window is already
 visible, SWP_SHOW is turned off. If SWP_SIZE is present, and the new size is equal to the old size,
 SWP_SIZE is turned off.

 If the operations create new results, the information is calculated and stored (for instance, when sizing or
 moving, the new window rectangle is stored for later use).  It is at this point that the
 WM_ADJUSTWINDOWPOS message is sent to any window that is sizing or moving.  It is also at this
 point that the WM_CALCVALIDRECTS message is sent to any window that is sizing and does not have
 the CS_SIZEREDRAW window style.

 When all the new window states are calculated, the window-management process begins.  Window areas
 that can be preserved are moved from the old to the new positions, window areas that are invalidated by
 these operations are calculated and distributed as update regions. When this is finished, and before any
 synchronous-paint windows are repainted, the WM_SIZE message is sent to any windows that have
 changed size. Next, all the synchronous-paint windows that can be are repainted, and the process is
 complete.

 If a synchronous-paint parent window has a size-sensitive area displayed that includes synchronous-paint
 child windows, the parent needs to reposition those windows when it receives the WM_SIZE message.
 Their invalid regions are added to the parent's invalid region, resulting in one update after the parent's
 WM_SIZE message, rather than many independent (and later, duplicated) updates.

 Note:  Some windows will not be positioned precisely to the parameters of this function, but according to
        the behavior of their window procedure.  For example, frame windows without a style creation flag
        of FCF_NOBYTEALIGN will not position to any specific screen coordinate. Similarly, frame windows
        with zero size and position are created by the WinCreateStdWindow function and therefore these
        values are treated as a special case by the frame window procedure.

  Messages sent by this function are:

  WM_ACTIVATE             Sent if a different window becomes the active window. See also
                          WinSetActiveWindow.

  WM_ADJUSTWINDOWPOS Not sent if SWP_NOADJUST is specified.  The message contains an SWP
                          structure that has been filled in by this function with the proposed move/size data.
                          The window can adjust this new position by changing the contents of the SWP
                          structure. If hwnd specifies a frame window, this function recalculates the sizes and
                          positions of the frame controls. If the new window rectangle for any frame control is
                          empty, instead of resizing or repositioning that control, it is hidden if SWP_HIDE is
                          specified. This eliminates needless processing of windows that are not visible. The
                          window rectangle of the control in question is left in its original state.  For example,
                          if WinSetWindowPos is issued to change the size of a standard-frame window to
                          an empty rectangle, and WinQueryWindowRect is issued against the client window,
                          the rectangle returned is not an empty rectangle, but the original client rectangle
                          before WinSetWindowPos was issued.

  WM_CALCVALIDRECTS Sent to determine the area of a window that may be possible to preserve as the
                          window is sized.

  WM_SIZE                 Sent if the size of the window has changed, after the change has been made.

  WM_MOVE                 Sent when a window with CS_MOVENOTIFY class style moves its absolute
                          position.
*/
///////////////////////////////////////////////////////////////////


extern "C" BOOL   APIENTRY Win32SetWindowPos(HWND hwnd,
                                HWND hwndInsertBehind,
                                LONG x,
                                LONG y,
                                LONG cx,
                                LONG cy,
                                ULONG fl)
{   int rc,rc1,rc0=FALSE,indwind,len;
    int data[7];

/* проверим все окна, принадлежащие  _hab на предмет принадлежности hwnd текущей задаче */
  rc = _hab.QueryIndexesHwnd(hwnd, indwind);
  if(rc > 0) /* внутреннее окно вызовем FPM_Window::WinSetWindowPos */
  {   rc0 = _hab.hab[rc-1].pHwnd[indwind].pw->WinSetWindowPos(hwndInsertBehind, x, y, cx, cy, fl);
  } else {  /* внешнее окно */
    debug(6, 2)( __FUNCTION__ " is not yet implemented for extrnal hwnd\n");

  }
/*
    rc = F_SendCmdToServer(client_obj, F_CMD_WIN_SET_WND_POS, hwnd);
    if(rc)
    {  if(rc == ERROR_BROKEN_PIPE)
       {      / * todo: attempt to reconnect till timeout * /
       }
       debug(3, 0)("WARNING:__FUNCTION__:SendCmdToServer Error: %s\n",GetOS2ErrorMessage(rc));
       fatal("SendCmdToServer Error\n");
    }
    data[0] = hwndInsertBehind;
    data[1] = (int) x;
    data[2] = (int) y;
    data[3] = (int) cx;
    data[4] = (int) cy;
    data[5] = (int) fl;
    data[6] = 0;    / * z * /

    rc =  F_SendDataToServer(client_obj, (void *)&data, sizeof(data));
    if(rc)
    {  if(rc == ERROR_BROKEN_PIPE)
       {      / * todo: attempt to reconnect till timeout * /
       }
       debug(3, 0)("WARNING:__FUNCTION__:F_SendDataToServer Error: %s\n",GetOS2ErrorMessage(rc));
       fatal("F_SendDataToServer Error\n");
    }
    rc = F_RecvDataFromServer(client_obj, &rc1, &len, sizeof(HPS));
    if(!rc && rc1 == TRUE)
          rc0 = TRUE;
*/

    return rc0;
}

extern "C" BOOL   APIENTRY Win32SetOwner(HWND hwnd,
                            HWND hwndNewOwner)
{
 debug(6, 2)( __FUNCTION__ "is not yet implemented\n");
   //todo
    return TRUE;
}

extern "C" BOOL   APIENTRY Win32IsChild(HWND hwnd,
                           HWND hwndParent)
{
 debug(6, 2)( __FUNCTION__ "is not yet implemented\n");
   //todo
    return TRUE;
}

extern "C" BOOL   APIENTRY Win32SetParent(HWND hwnd,
                             HWND hwndNewParent,
                             BOOL fRedraw)
{
 debug(6, 2)( __FUNCTION__ "is not yet implemented\n");
   //todo
    return TRUE;
}


extern "C" LONG    APIENTRY Win32MultWindowFromIDs(HWND hwndParent,
                                      PHWND prghwnd,
                                      ULONG idFirst,
                                      ULONG idLast)
{
 debug(6, 2)( __FUNCTION__ "is not yet implemented\n");
   //todo
    return 0;
}

extern "C" HWND    APIENTRY Win32QueryWindow(HWND hwnd,
                                LONG cmd)
{
 debug(6, 2)( __FUNCTION__ "is not yet implemented\n");
   //todo
    return NULL;
}

extern "C" BOOL    APIENTRY Win32IsWindow(HAB hab,
                             HWND hwnd)
{
   debug(6, 0)( __FUNCTION__ " called\n");

   if (!_hab.QueryHwnd(hwnd))
     return FALSE;

   return TRUE;
}


/*
 This function returns the device context for a given window.

 HWND    hwnd;   Window handle.
 HDC     hdc;    Device-context handle.
*/
extern "C" HDC     APIENTRY Win32QueryWindowDC(HWND hwnd)
{
 debug(6, 2)( __FUNCTION__ "is not yet implemented\n");
   //todo
    return NULL;
}


extern "C" HWND    APIENTRY Win32WindowFromDC(HDC hdc)
{
 debug(6, 2)( __FUNCTION__ "is not yet implemented\n");
   //todo
    return NULL;
}

extern "C" HWND    APIENTRY Win32WindowFromID(HWND hwndParent,
                                 ULONG id)
{
 debug(6, 2)( __FUNCTION__ "is not yet implemented\n");
   //todo
    return NULL;
}

extern "C" LONG    APIENTRY Win32QueryWindowTextLength(HWND hwnd)
{
 debug(6, 2)( __FUNCTION__ "is not yet implemented\n");
   //todo
    return 0;
}


extern "C" BOOL    APIENTRY Win32SetWindowText(HWND hwnd,
                                  PCSZ  pszText)
{
 debug(6, 2)( __FUNCTION__ "is not yet implemented\n");
   //todo
    return TRUE;
}


extern "C" LONG    APIENTRY Win32QueryWindowText(HWND hwnd,
                                    LONG cchBufferMax,
                                    PCH pchBuffer)
{
 debug(6, 2)( __FUNCTION__ "is not yet implemented\n");
   //todo
    return 0;
}

extern "C" BOOL    APIENTRY Win32IsWindowVisible(HWND hwnd)
{
 debug(6, 2)( __FUNCTION__ "is not yet implemented\n");
   //todo
    return TRUE;
}

extern "C" BOOL    APIENTRY Win32EnableWindowUpdate(HWND hwnd, BOOL fEnable)
{
 debug(6, 2)( __FUNCTION__ "is not yet implemented\n");
   //todo
    return TRUE;
}

extern "C" BOOL    APIENTRY Win32IsWindowEnabled(HWND hwnd)
{
 debug(6, 2)( __FUNCTION__ "is not yet implemented\n");
   //todo
    return TRUE;
}

extern "C" BOOL    APIENTRY Win32EnableWindow(HWND hwnd,  BOOL fEnable)
{
 debug(6, 2)( __FUNCTION__ "is not yet implemented\n");
   //todo
    return TRUE;
}

extern "C" BOOL    APIENTRY Win32EndPaint(HPS hps)
{
 debug(6, 2)( __FUNCTION__ "is not yet implemented\n");
   //todo
    return TRUE;
}

extern "C" BOOL    APIENTRY Win32ReleasePS(HPS hps)
{   int rc;
    rc =  F_SendGenCmdToServer(client_obj, F_CMD_RELEASE_HPS, hps);
    return rc;
}


#endif
