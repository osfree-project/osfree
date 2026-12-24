/*!
 * @file dispatch_win_ps.cpp
 * @brief Win* PS / DC dispatcher.
 *
 * NWinOpenWindowDC associates an HDC with a window and returns it.
 * The association is 1:1: subsequent calls for the same HWND return
 * the existing HDC. The DC itself is owned by Fs_Wnd and opened by
 * Fs_Wnd::EnsureDC (GreOpenDC + GreSetupDC with the window origin
 * and full-window clip).
 *
 * Sync path in HandleWinCall: HWND travels in `data`, no payload, and
 * the reply is a bare 4-byte ulResult (the HDC).
 */
#include "pmserver.hpp"


/*!
 * @brief Dispatch NWin* commands in the PS / DC domain (0x0060..0x007F).
 *
 * @param [in]  pRecvobj   Transport connection handle.
 * @param [in]  fnCode     NWin* opcode (with NWIN_SYNC_FLAG).
 * @param [in]  data       HWND for NWinOpenWindowDC.
 * @param [in]  pArgs      Payload for NWinBeginPaint / NWinEndPaint.
 * @param [in]  cbArgs     Payload size.
 * @param [out] pcbPayload sizeof(WinBeginPaint_Args) for NWinBeginPaint,
 *                         0 otherwise.
 * @return Function-specific result (HDC, HPS, or BOOL).
 * @retval 0    NULLHANDLE / failure (no HAB, window not found, window not
 *              visible, GreOpenDC / GpiPsCreate failed, bad args, or
 *              unknown fnCode).
 * @retval 1    Success (NWinEndPaint).
 * @retval >1   Valid HDC (NWinOpenWindowDC) or HPS (NWinBeginPaint).
 */
ULONG Fs_Server::DispatchWinPs(void *pRecvobj, ULONG fnCode, ULONG data,
                                PBYTE pArgs, ULONG cbArgs,
                                PULONG pcbPayload)
{
    Fs_Connection *pConn   = m_conns.FindByRecvobj(pRecvobj);
    Fs_Thread     *pThread = pConn ? pConn->GetThread() : NULL;
    Fs_Process    *pProc   = pThread ? pThread->GetProcess() : NULL;

    if (pcbPayload) *pcbPayload = 0;

    switch (fnCode) {

    case NWinOpenWindowDC: {
        HWND    hwnd = (HWND)data;
        Fs_Wnd *pWnd;
        HDC     hdc, hdcOld;
        int     ctx;

        ctx = F_DbgCtxEnterf(F_DBG_SEC_DISPATCH, F_DBG_LVL_VERBOSE,
                             "[PMSERVER] NWinOpenWindowDC(recvobj=%p, "
                             "hwnd=%lu)", pRecvobj, (unsigned long)hwnd);

        if (!pProc || !pThread || !pThread->GetHab()) {
            F_DbgCtxExitf(ctx, "NULLHANDLE (no HAB)");
            return 0;
        }

        pWnd = m_wnds.Find((ULONG)hwnd);
        if (!pWnd) {
            F_DbgCtxExitf(ctx, "NULLHANDLE (window not found)");
            return 0;
        }
        if (!pWnd->IsVisible()) {
            F_DbgCtxExitf(ctx, "NULLHANDLE (window not visible)");
            return 0;
        }

        /* HWND -> HDC association is 1:1; EnsureDC returns the existing
         * HDC or opens a fresh one and sets it up. */
        hdcOld = pWnd->GetDC();
        hdc = pWnd->EnsureDC();
        if (hdc == NULLHANDLE) {
            F_DbgCtxExitf(ctx, "NULLHANDLE (GreOpenDC failed)");
            return 0;
        }

        F_DbgCtxExitf(ctx, "HDC=%lu (%s)", (unsigned long)hdc,
                      (hdcOld != NULLHANDLE) ? "existing" : "new");
        return (ULONG)hdc;
    }

    case NWinBeginPaint: {
        /* Async: pArgs = WinBeginPaint_Args (hwnd, hpsIn, bounds). */
        PWinBeginPaint_Args a = (PWinBeginPaint_Args)pArgs;
        Fs_Wnd *pWnd;
        HPS     hps;
        BOOL    bHasRcl;
        int     ctx;

        ctx = F_DbgCtxEnterf(F_DBG_SEC_DISPATCH, F_DBG_LVL_VERBOSE,
                             "[PMSERVER] NWinBeginPaint(recvobj=%p, "
                             "cbArgs=%u)", pRecvobj, (unsigned)cbArgs);

        if (!a || cbArgs < sizeof(*a)) {
            F_DbgCtxExitf(ctx, "NULLHANDLE (bad args)");
            return 0;
        }

        pWnd = m_wnds.Find((ULONG)a->hwnd);
        if (!pWnd) {
            F_DbgCtxExitf(ctx, "NULLHANDLE (hwnd=%lu not found)",
                          (unsigned long)a->hwnd);
            return 0;
        }

        /* An all-zero rcl means the caller passed prcl == NULL. */
        bHasRcl = (a->rcl.xLeft  != 0 || a->rcl.yBottom != 0 ||
                   a->rcl.xRight != 0 || a->rcl.yTop    != 0);
        hps = pWnd->BeginPaint(a->hps, bHasRcl ? &a->rcl : NULL);
        if (hps == NULLHANDLE) {
            F_DbgCtxExitf(ctx, "NULLHANDLE (BeginPaint failed)");
            return 0;
        }

        a->hps = hps;
        if (pcbPayload) *pcbPayload = sizeof(*a);
        F_DbgCtxExitf(ctx, "hps=%p (hwnd=%lu, callerPs=%d)",
                      (void*)hps, (unsigned long)a->hwnd,
                      (int)(a->hps != NULLHANDLE));
        return (ULONG)hps;
    }

    case NWinEndPaint: {
        /* Async: pArgs = WinEndPaint_Args (hps in payload). */
        PWinEndPaint_Args a = (PWinEndPaint_Args)pArgs;
        Fs_Wnd *pWnd;
        BOOL    ok;
        int     ctx;

        ctx = F_DbgCtxEnterf(F_DBG_SEC_DISPATCH, F_DBG_LVL_VERBOSE,
                             "[PMSERVER] NWinEndPaint(recvobj=%p, "
                             "cbArgs=%u)", pRecvobj, (unsigned)cbArgs);

        if (!a || cbArgs < sizeof(*a)) {
            F_DbgCtxExitf(ctx, "0 (bad args)");
            return 0;
        }

        pWnd = m_wnds.FindByPaintPS(a->hps);
        if (!pWnd) {
            F_DbgCtxExitf(ctx, "0 (hps=%p is not a paint PS)",
                          (void*)a->hps);
            return 0;
        }

        ok = pWnd->EndPaint(a->hps);
        F_DbgCtxExitf(ctx, "%d (hps=%p)", (int)ok, (void*)a->hps);
        return ok ? 1 : 0;
    }

    default:
        return 0;
    }
}
