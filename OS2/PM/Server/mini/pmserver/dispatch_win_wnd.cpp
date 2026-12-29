/*!
 * @file dispatch_win_wnd.cpp
 * @brief Win* window-lifecycle dispatcher.
 *
 * Handles NWinCreateWindow, NWinShowWindow, NWinSetWindowPos,
 * NWinDestroyWindow. The server stores geometry, visibility, style,
 * title, parent, Z-order, class, ctlData and presParams. No rendering:
 * the client draws via Gpi* on the PS created for this window's DC.
 */
#include "pmserver.hpp"

#include <string.h>

/*!
 * @brief Read `cb` bytes from payload and duplicate into a fresh blob.
 * @param [in] p   Pointer to the source bytes.
 * @param [in] cb  Number of bytes to copy.
 * @return Pointer to the newly allocated copy, or NULL on failure.
 * @retval NULL  cb is 0 or DosAllocMem failed.
 */
static PBYTE CopyBlob(PBYTE p, ULONG cb)
{
    PVOID pv = NULL;
    if (cb == 0) return NULL;
    if (DosAllocMem(&pv, cb, PAG_COMMIT | PAG_READ | PAG_WRITE) != 0)
        return NULL;
    memcpy(pv, p, cb);
    return (PBYTE)pv;
}

/*!
 * @brief Resolve a wire class string ("#ddddd", "!"+atom, or plain name)
 *        to its atom and registered Fs_ClassInfo for idClient.
 * @param [in]  pClasses   Class registry.
 * @param [in]  pSysAtoms  System atom table.
 * @param [in]  idClient   Calling process id.
 * @param [in]  pszClass   NUL-terminated class string from wire.
 * @param [out] patom      Receives the resolved atom (0 if not found).
 * @return Class info pointer, or NULL if class is not registered.
 * @retval NULL  Invalid class string, atom not found, or class not registered.
 */
static Fs_ClassInfo *ResolveServerClass(Fs_ClassList *pClasses,
                                        F_ATOMTABLE *pSysAtoms,
                                        ULONG idClient,
                                        const char *pszClass,
                                        ATOM *patom)
{
    ATOM atom = 0;
    int  fmt;
    if (patom) *patom = 0;
    if (!pszClass || !pszClass[0]) return NULL;

    fmt = F_AtomClassify(pszClass, &atom);
    if (fmt == F_ATOM_FMT_STR) {
        atom = F_AtomTableFind(pSysAtoms, pszClass, (ULONG)strlen(pszClass));
    }
    if (atom == 0) return NULL;
    if (patom) *patom = atom;
    return pClasses->Find(idClient, atom);
}

/*!
 * @brief Fill the current window rectangle with black.
 *
 * Simulation of the desktop repaint that in real PM redraws the area
 * uncovered by hiding or moving a window.  Saves the current line
 * colour, paints the DC's current window rectangle in black, and
 * restores the colour.
 *
 * Must be called while the DC origin still reflects the window's
 * current position (i.e., before a move updates the origin).
 *
 * The colour is passed as a raw 0x00BBGGRR value (0x00000000 = black),
 * not as an OS/2 CLR_* logical index: the presentation driver currently
 * interprets lColor as RGB (see Os2ColorToRgb in gre2sdl.cpp), so CLR_*
 * constants would produce meaningless results.
 *
 * @param [in] hdc  Device context of the window.
 * @param [in] pWnd Window whose rectangle should be painted.
 */
static void SrvEraseWindowRect(HDC hdc, Fs_Wnd *pWnd)
{
    LINEBUNDLE savedLb, lb;
    BOXPARAMS  box;
    POINTL     ptl00;

    memset(&savedLb, 0, sizeof(savedLb));
    memset(&lb,      0, sizeof(lb));

    GreDeviceGetAttributes(hdc, PRIM_LINE, LBB_COLOR, &savedLb);

    lb.lColor = 0x00000000L;
    GreDeviceSetAttributes(hdc, PRIM_LINE, LBB_COLOR, 0L, &lb);

    ptl00.x = 0;
    ptl00.y = 0;
    GreSetCurrentPosition(hdc, &ptl00);

    box.ptl.x   = pWnd->GetCx();
    box.ptl.y   = pWnd->GetCy();
    box.sizl.cx = 0;
    box.sizl.cy = 0;
    GreBoxInterior(hdc, &box);

    GreDeviceSetAttributes(hdc, PRIM_LINE, LBB_COLOR, 0L, &savedLb);
}

/*!
 * @brief Dispatch NWin* commands in the window lifecycle domain (0x01C0..0x01FF).
 * @param [in]  pRecvobj   Transport connection handle.
 * @param [in]  fnCode     NWin* opcode (with NWIN_SYNC_FLAG for destroy).
 * @param [in]  data       hwndParent for CreateWindow, hwnd for DestroyWindow.
 * @param [in]  pArgs      Payload for async commands.
 * @param [in]  cbArgs     Payload size.
 * @param [out] pcbPayload Always 0.
 * @return CreateWindow: HWND; ShowWindow / SetWindowPos / DestroyWindow: BOOL.
 * @retval 0  NULLHANDLE / failure (CreateWindow, ShowWindow, SetWindowPos,
 *            DestroyWindow, WindowFromID).
 * @retval 1  Success (ShowWindow, SetWindowPos, DestroyWindow).
 * @retval >1 HWND of the created window or frame (CreateWindow,
 *            CreateStdWindow, WindowFromID).
 */
ULONG Fs_Server::DispatchWinWnd(void *pRecvobj, ULONG fnCode, ULONG data,
                                PBYTE pArgs, ULONG cbArgs,
                                PULONG pcbPayload)
{
    Fs_Connection *pConn   = m_conns.FindByRecvobj(pRecvobj);
    Fs_Thread     *pThread = pConn ? pConn->GetThread() : NULL;
    Fs_Process    *pProc   = pThread ? pThread->GetProcess() : NULL;

    if (pcbPayload) *pcbPayload = 0;
    if (!pProc || !pThread || !pThread->GetHab()) return 0;

    switch (fnCode) {

    case NWinCreateWindow: {
        PWinCreateWindow_Args a;
        ULONG  off, cbClass, cbName;
        PBYTE  pbCtlData = NULL, pbPresParams = NULL;
        ULONG  cbCtlData = 0, cbPresParams = 0;
        char   szClass[32], szTitle[64];
        ULONG  hwndParent, hwndBehind;
        Fs_Wnd *pParent, *pBehind;
        Fs_Wnd *pWnd;
        ULONG   hwnd = 0;
        int     ctx;

        if (!pArgs || cbArgs < sizeof(WinCreateWindow_Args)) return 0;
        a = (PWinCreateWindow_Args)pArgs;

        cbClass = a->cbClass;
        cbName  = a->cbName;
        off     = sizeof(WinCreateWindow_Args);

        /* Class name must fit m_szClass (31 chars + NUL). */
        if (cbClass >= sizeof(szClass)) return 0;
        if (cbName  > 255)              return 0;
        if (off + cbClass + cbName > cbArgs) return 0;

        memcpy(szClass, pArgs + off, cbClass);
        szClass[cbClass] = '\0';
        off += cbClass;

        {
            ULONG nCopy = cbName < (sizeof(szTitle) - 1)
                        ? cbName : (ULONG)(sizeof(szTitle) - 1);
            if (nCopy) memcpy(szTitle, pArgs + off, nCopy);
            szTitle[nCopy] = '\0';
            off += cbName;
        }

        if (a->flPresent & WCRF_HAS_CTLDATA) {
            USHORT us;
            if (off + 2 > cbArgs) return 0;
            us = *(USHORT *)(pArgs + off);
            off += 2;
            if (off + us > cbArgs) return 0;
            pbCtlData = pArgs + off;
            cbCtlData = us;
            off += us;
        }

        if (a->flPresent & WCRF_HAS_PRESPARAMS) {
            ULONG cb;
            if (off + 4 > cbArgs) return 0;
            cb = *(ULONG *)(pArgs + off);
            off += 4;
            if (off + cb > cbArgs) return 0;
            pbPresParams = pArgs + off;
            cbPresParams = cb;
            off += cb;
        }

        ctx = F_DbgCtxEnterf(F_DBG_SEC_DISPATCH, F_DBG_LVL_VERBOSE,
                             "[PMSERVER] NWinCreateWindow(parent=%lu, "
                             "class=%s, title=%s, %ld,%ld %ldx%ld, "
                             "behind=%lu, cbCtl=%lu, cbPres=%lu)",
                             (unsigned long)data, szClass, szTitle,
                             (long)a->x, (long)a->y, (long)a->cx, (long)a->cy,
                             (unsigned long)a->hwndInsertBehind,
                             (unsigned long)cbCtlData,
                             (unsigned long)cbPresParams);

        /* Validate parent (OS/2 PM WinCreateWindow: parent must be
         * HWND_DESKTOP, HWND_OBJECT or a child of the caller).
         * HWND_DESKTOP is server-owned (iHab == 0); any other parent
         * must exist and belong to the caller's HAB. */
        hwndParent = (ULONG)data;
        if (hwndParent != m_iHwndDesktop) {
            pParent = m_wnds.Find(hwndParent);
            if (!pParent || !pParent->IsUsed() ||
                pParent->GetHab() != pThread->GetIHab()) {
                F_DbgCtxExitf(ctx, "NULLHANDLE (bad parent=%lu)",
                              (unsigned long)hwndParent);
                return 0;
            }
        }

        /* Validate hwndInsertBehind (OS/2 PM WinCreateWindow: "This
         * parameter must be HWND_TOP, HWND_BOTTOM, or a child of
         * hwndParent"). NULLHANDLE is not in the set. */
        hwndBehind = (ULONG)a->hwndInsertBehind;
        if (hwndBehind != (ULONG)HWND_TOP &&
            hwndBehind != (ULONG)HWND_BOTTOM) {
            pBehind = m_wnds.Find(hwndBehind);
            if (!pBehind || !pBehind->IsUsed() ||
                pBehind->GetParent() != hwndParent) {
                F_DbgCtxExitf(ctx, "NULLHANDLE (bad hwndInsertBehind=%lu)",
                              (unsigned long)hwndBehind);
                return 0;
            }
        }

        {
            ATOM atomClass = 0;
            Fs_ClassInfo *pCls = ResolveServerClass(&m_classes, GetSystemAtoms(),
                                                    pProc->GetIdClient(),
                                                    szClass, &atomClass);
            if (!pCls) {
                F_DbgCtxExitf(ctx, "NULLHANDLE (unknown class '%s')", szClass);
                return 0;
            }

            pWnd = m_wnds.Create(pThread->GetIHab(), atomClass, &hwnd);
            if (!pWnd) {
                F_DbgCtxExitf(ctx, "NULLHANDLE (m_wnds.Create failed)");
                return 0;
             }

            pWnd->SetRect(a->x, a->y, a->cx, a->cy);
            pWnd->SetStyle(a->flStyle | (pCls->flStyle & ~CS_PUBLIC));
        }

        pWnd->SetVisible((a->flStyle & WS_VISIBLE) ? TRUE : FALSE);
        pWnd->SetTitle(szTitle);
        pWnd->SetParent(hwndParent);
        pWnd->SetOwner((ULONG)a->hwndOwner);
        pWnd->SetId(a->id);

        if (cbCtlData) {
            PBYTE p = CopyBlob(pbCtlData, cbCtlData);
            if (p) pWnd->SetCtlData(p, cbCtlData);
        }
        if (cbPresParams) {
            PBYTE p = CopyBlob(pbPresParams, cbPresParams);
            if (p) pWnd->SetPresParams(p, cbPresParams);
        }

        /* hwndInsertBehind was validated above; PlaceWindow only
         * re-orders siblings. */
        m_wnds.PlaceWindow(hwnd, hwndBehind);

        if ((a->flStyle & WS_VISIBLE) && a->cx > 0 && a->cy > 0) {
            m_wnds.InvalidateRect(hwnd, NULL, TRUE);
        }

        F_DbgCtxExitf(ctx, "hwnd=%lu", (unsigned long)hwnd);
        return hwnd;
    }

    case NWinCreateStdWindow: {
        PWinCreateStdWindow_Args a = (PWinCreateStdWindow_Args)pArgs;
        ULONG  off, cbClass, cbTitle;
        char   szClass[32], szTitle[64];
        ULONG  hwndParent;
        ULONG  hwndFrame = 0, hwndTitle = 0, hwndClient = 0;
        Fs_Wnd *pParent, *pFrame, *pTitle, *pClient;
        ULONG  flSupported = FCF_TITLEBAR
                           | FCF_SYSMENU
                           | FCF_MINBUTTON
                           | FCF_MAXBUTTON
                           | FCF_CLOSEBUTTON
                           | FCF_SIZEBORDER
                           | FCF_DLGBORDER
                           | FCF_BORDER
                           | FCF_MENU
                           | FCF_ICON
                           | FCF_ACCELTABLE
                           | FCF_SHELLPOSITION
                           | FCF_TASKLIST
                           | FCF_SCREENALIGN
                           | FCF_MOUSEALIGN
                           | FCF_SYSMODAL
                           | FCF_NOBYTEALIGN;
        ULONG  flFrameStyle;
        LONG   fx = 0, fy = 0, fcx = 0, fcy = 0;
        int    ctx;

        if (!a || cbArgs < sizeof(*a)) return 0;

        cbClass = a->cbClass;
        cbTitle = a->cbTitle;
        off     = sizeof(*a);

        if (cbClass >= sizeof(szClass)) return 0;
        if (cbTitle >= sizeof(szTitle)) return 0;
        if (off + cbClass + cbTitle > cbArgs) return 0;

        if (cbClass) {
            memcpy(szClass, pArgs + off, cbClass);
            szClass[cbClass] = '\0';
        } else {
            szClass[0] = '\0';
        }
        off += cbClass;

        if (cbTitle) {
            memcpy(szTitle, pArgs + off, cbTitle);
            szTitle[cbTitle] = '\0';
        } else {
            szTitle[0] = '\0';
        }
        off += cbTitle;

        ctx = F_DbgCtxEnterf(F_DBG_SEC_DISPATCH, F_DBG_LVL_VERBOSE,
                             "[PMSERVER] NWinCreateStdWindow(parent=%lu, "
                             "flStyle=0x%lx, flCreateFlags=0x%lx, "
                             "flClientStyle=0x%lx, class=%s, title=%s, "
                             "cbClass=%lu, cbTitle=%lu)",
                             (unsigned long)a->hwndParent,
                             (unsigned long)a->flStyle,
                             (unsigned long)a->flCreateFlags,
                             (unsigned long)a->flClientStyle,
                             szClass, szTitle,
                             (unsigned long)cbClass,
                             (unsigned long)cbTitle);

        /* Reject any FCF_* bit we cannot honour. Per PM, WinCreateStdWindow
         * returns NULLHANDLE and WinGetLastError yields PMERR_INVALID_FLAG. */
        if (a->flCreateFlags & ~flSupported) {
            F_DbgCtxExitf(ctx, "NULLHANDLE (unsupported FCF_* 0x%lx)",
                          (unsigned long)(a->flCreateFlags & ~flSupported));
            return 0;
        }

        /* Validate parent. */
        hwndParent = (ULONG)a->hwndParent;
        if (hwndParent != m_iHwndDesktop) {
            pParent = m_wnds.Find(hwndParent);
            if (!pParent || !pParent->IsUsed() ||
                pParent->GetHab() != pThread->GetIHab()) {
                F_DbgCtxExitf(ctx, "NULLHANDLE (bad parent=%lu)",
                              (unsigned long)hwndParent);
                return 0;
            }
        }

        /* Map frame-specific FCF_* bits onto the frame window's FS_* style. */
        flFrameStyle = a->flStyle;
        if (a->flCreateFlags & FCF_SIZEBORDER)  flFrameStyle |= FS_SIZEBORDER;
        if (a->flCreateFlags & FCF_DLGBORDER)   flFrameStyle |= FS_DLGBORDER;
        if (a->flCreateFlags & FCF_BORDER)      flFrameStyle |= FS_BORDER;
        if (a->flCreateFlags & FCF_SCREENALIGN) flFrameStyle |= FS_SCREENALIGN;
        if (a->flCreateFlags & FCF_MOUSEALIGN)  flFrameStyle |= FS_MOUSEALIGN;
        if (a->flCreateFlags & FCF_SYSMODAL)    flFrameStyle |= FS_SYSMODAL;
        if (a->flCreateFlags & FCF_NOBYTEALIGN) flFrameStyle |= FS_NOBYTEALIGN;
        if (a->flCreateFlags & FCF_ICON)        flFrameStyle |= FS_ICON;
        if (a->flCreateFlags & FCF_ACCELTABLE)  flFrameStyle |= FS_ACCELTABLE;
        if (a->flCreateFlags & FCF_TASKLIST)    flFrameStyle |= FS_TASKLIST;

        if (a->flCreateFlags & FCF_SHELLPOSITION) {
            fx  = 40;
            fy  = 40;
            fcx = 480;
            fcy = 320;
        }

        /* Frame: WC_FRAME. Per PM: without FCF_SHELLPOSITION the frame
         * is created 0x0; the caller sizes it with WinSetWindowPos. */
        pFrame = m_wnds.Create(pThread->GetIHab(),
                               LOUSHORT((ULONG)(const void *)WC_FRAME),
                               &hwndFrame);
        if (!pFrame) {
            F_DbgCtxExitf(ctx, "NULLHANDLE (frame create failed)");
            return 0;
       }
        pFrame->SetRect(fx, fy, fcx, fcy);
        pFrame->SetStyle(flFrameStyle);
        pFrame->SetVisible((a->flStyle & WS_VISIBLE) ? TRUE : FALSE);
        pFrame->SetTitle(szTitle);
        pFrame->SetParent(hwndParent);
        pFrame->SetOwner(0);
        pFrame->SetId(0);
        m_wnds.PlaceWindow(hwndFrame, (ULONG)HWND_TOP);

        /* Client (only when a client class was supplied). */
        if (cbClass > 0) {
            ATOM atomClient = 0;
            Fs_ClassInfo *pCls = ResolveServerClass(&m_classes, GetSystemAtoms(),
                                                    pProc->GetIdClient(),
                                                    szClass, &atomClient);
            if (!pCls) {
                F_DbgCtxExitf(ctx, "NULLHANDLE (unknown client class '%s')", szClass);
                m_wnds.DestroyTree(hwndFrame);
                return 0;
            }
            pClient = m_wnds.Create(pThread->GetIHab(), atomClient, &hwndClient);
            if (!pClient) {
                F_DbgCtxExitf(ctx, "NULLHANDLE (client create failed)");
                m_wnds.DestroyTree(hwndFrame);
                return 0;
            }
            pClient->SetRect(0, 0, 0, 0);
            pClient->SetStyle(a->flClientStyle | (pCls->flStyle & ~CS_PUBLIC));
            pClient->SetVisible(TRUE);
            pClient->SetTitle(szTitle);
            pClient->SetParent(hwndFrame);
            pClient->SetOwner(hwndFrame);
            pClient->SetId(FID_CLIENT);
            m_wnds.PlaceWindow(hwndClient, (ULONG)HWND_TOP);
        }

        /* System menu (FID_SYSMENU). */
        if (a->flCreateFlags & FCF_SYSMENU) {
            ULONG hwndSysMenu = 0;
            Fs_WndMenu *pSysMenu = (Fs_WndMenu *)m_wnds.Create(
                                       pThread->GetIHab(),
                                       LOUSHORT((ULONG)(const void *)WC_MENU),
                                       &hwndSysMenu);
            if (!pSysMenu) {
                m_wnds.DestroyTree(hwndFrame);
                return 0;
            }
            pSysMenu->SetRect(0, 0, 0, 0);
            pSysMenu->SetStyle(MS_ACTIONBAR | WS_VISIBLE);
            pSysMenu->SetVisible(TRUE);
            pSysMenu->SetParent(hwndFrame);
            pSysMenu->SetOwner(hwndFrame);
            pSysMenu->SetId(FID_SYSMENU);
            pSysMenu->InsertEntry(MIT_END, MIS_BITMAP | MIS_SYSCOMMAND, 0,
                                  SC_CLOSE, NULLHANDLE, 0, NULL);
            m_wnds.PlaceWindow(hwndSysMenu, (ULONG)HWND_TOP);
        }

        /* Title bar (only when FCF_TITLEBAR is requested). */
        if (a->flCreateFlags & FCF_TITLEBAR) {
            pTitle = m_wnds.Create(pThread->GetIHab(),
                                   LOUSHORT((ULONG)(const void *)WC_TITLEBAR),
                                   &hwndTitle);
            if (!pTitle) {
                F_DbgCtxExitf(ctx, "NULLHANDLE (titlebar create failed)");
                m_wnds.DestroyTree(hwndFrame);
                return 0;
            }
            pTitle->SetRect(0, 0, 0, 0);
            pTitle->SetStyle(WS_VISIBLE);
            pTitle->SetVisible(TRUE);
            pTitle->SetTitle(szTitle);
            pTitle->SetParent(hwndFrame);
            pTitle->SetOwner(hwndFrame);
            pTitle->SetId(FID_TITLEBAR);
            m_wnds.PlaceWindow(hwndTitle, (ULONG)HWND_TOP);
        }

        /* Min/Max/Close buttons (FID_MINMAX). */
        if (a->flCreateFlags & (FCF_MINBUTTON | FCF_MAXBUTTON | FCF_CLOSEBUTTON)) {
            ULONG hwndMinMax = 0;
            Fs_WndMenu *pMinMax = (Fs_WndMenu *)m_wnds.Create(
                                      pThread->GetIHab(),
                                      LOUSHORT((ULONG)(const void *)WC_MENU),
                                      &hwndMinMax);
            if (!pMinMax) {
                m_wnds.DestroyTree(hwndFrame);
                return 0;
            }
            pMinMax->SetRect(0, 0, 0, 0);
            pMinMax->SetStyle(MS_ACTIONBAR | WS_VISIBLE);
            pMinMax->SetVisible(TRUE);
            pMinMax->SetParent(hwndFrame);
            pMinMax->SetOwner(hwndFrame);
            pMinMax->SetId(FID_MINMAX);
            if (a->flCreateFlags & FCF_CLOSEBUTTON) {
                pMinMax->InsertEntry(MIT_END, MIS_BITMAP | MIS_SYSCOMMAND, 0,
                                     SC_CLOSE, NULLHANDLE, 0, NULL);
            }
            if (a->flCreateFlags & FCF_MINBUTTON) {
                pMinMax->InsertEntry(MIT_END, MIS_BITMAP | MIS_SYSCOMMAND, 0,
                                      SC_MINIMIZE, NULLHANDLE, 0, NULL);
            }
            if (a->flCreateFlags & FCF_MAXBUTTON) {
                USHORT usMaxId = (flFrameStyle & WS_MAXIMIZED)
                                 ? SC_RESTORE : SC_MAXIMIZE;
                pMinMax->InsertEntry(MIT_END, MIS_BITMAP | MIS_SYSCOMMAND, 0,
                                     usMaxId, NULLHANDLE, 0, NULL);
            }
            m_wnds.PlaceWindow(hwndMinMax, (ULONG)HWND_TOP);
        }

        /* Action-bar menu (FID_MENU). */
        if (a->flCreateFlags & FCF_MENU) {
            ULONG hwndMenu = 0;
            Fs_Wnd *pMenu = m_wnds.Create(pThread->GetIHab(),
                                          LOUSHORT((ULONG)(const void *)WC_MENU),
                                          &hwndMenu);
            if (!pMenu) {
                m_wnds.DestroyTree(hwndFrame);
                return 0;
            }
            pMenu->SetRect(0, 0, 0, 0);
            pMenu->SetStyle(MS_ACTIONBAR | WS_VISIBLE);
            pMenu->SetVisible(TRUE);
            pMenu->SetParent(hwndFrame);
            pMenu->SetOwner(hwndFrame);
            pMenu->SetId(FID_MENU);
            m_wnds.PlaceWindow(hwndMenu, (ULONG)HWND_TOP);
        }

        if (a->flCreateFlags & FCF_SHELLPOSITION) {
            ((Fs_WndFrame *)pFrame)->FormatFrame(&m_wnds);
            if (a->flStyle & WS_VISIBLE) {
                m_wnds.InvalidateTree(hwndFrame);
            }
        }

        /* Per OS/2 PM (EDM2 WinCreateStdWindow), one-shot creation flags
         * are cleared in the returned flCreateFlags. */
        a->flCreateFlags &= ~(FCF_SHELLPOSITION | FCF_TASKLIST);

        /* hwndClient is an out field; pcbPayload = cbArgs so the caller
         * gets the whole struct back. hwndFrame is the ulResult. */
        a->hwndClient = (HWND)hwndClient;
        if (pcbPayload) *pcbPayload = cbArgs;

        F_DbgCtxExitf(ctx, "hwndFrame=%lu, hwndClient=%lu, hwndTitle=%lu",
                      (unsigned long)hwndFrame,
                      (unsigned long)hwndClient,
                      (unsigned long)hwndTitle);
        return hwndFrame;
    }

    case NWinShowWindow: {
        PWinShowWindow_Args a;
        Fs_Wnd *pWnd;
        HDC     hdc;
        BOOL    bWasVisible, bNewVisible;

        if (!pArgs || cbArgs < sizeof(WinShowWindow_Args)) return 0;
        a = (PWinShowWindow_Args)pArgs;
        pWnd = m_wnds.Find((ULONG)a->hwnd);
        if (!pWnd) return 0;

        hdc = pWnd->GetDC();
        bWasVisible = pWnd->IsVisible();
        bNewVisible = a->fShow ? TRUE : FALSE;

        if (hdc != NULLHANDLE && bWasVisible && !bNewVisible) {
            /* Hide: erase the window rectangle (simulated desktop
             * repaint) and clear the visible region. */
            RECTL rclEmpty;
            SrvEraseWindowRect(hdc, pWnd);
            rclEmpty.xLeft   = 0;
            rclEmpty.yBottom = 0;
            rclEmpty.xRight  = 0;
            rclEmpty.yTop    = 0;
            GreSetupDC(hdc, 0,
                       (LONG)pWnd->GetX(), (LONG)pWnd->GetY(),
                       &rclEmpty,
                       SETUPDC_VISRGN);
        } else if (hdc != NULLHANDLE && !bWasVisible && bNewVisible) {
            /* Show: restore the visible region to the full window rect.
             * The canvas content was erased on hide; the client is
             * expected to redraw. */
            RECTL rcl;
            rcl.xLeft   = 0;
            rcl.yBottom = 0;
            rcl.xRight  = pWnd->GetCx();
            rcl.yTop    = pWnd->GetCy();
            GreSetupDC(hdc, 0,
                       (LONG)pWnd->GetX(), (LONG)pWnd->GetY(),
                       &rcl,
                       SETUPDC_VISRGN | SETUPDC_ORIGIN);
        }

        pWnd->SetVisible(bNewVisible);
        if (!bWasVisible && bNewVisible) {
            m_wnds.InvalidateTree((ULONG)a->hwnd);
        } else if (bWasVisible && !bNewVisible) {
            LONG sx, sy;
            pWnd->GetScreenOrigin(&sx, &sy);
            m_wnds.InvalidateRect(sx, sy, pWnd->GetCx(), pWnd->GetCy(), (ULONG)a->hwnd);
        }
        return 1;
    }

    case NWinSetWindowPos: {
        PWinSetWindowPos_Args a;
        Fs_Wnd *pWnd;
        HDC     hdc;
        BOOL    bWasVisible, bNewVisible;
        LONG    oldSx, oldSy;
        LONG    oldCx, oldCy;

        if (!pArgs || cbArgs < sizeof(WinSetWindowPos_Args)) return 0;
        a = (PWinSetWindowPos_Args)pArgs;
        pWnd = m_wnds.Find((ULONG)a->hwnd);
        if (!pWnd) return 0;

        hdc = pWnd->GetDC();
        bWasVisible = pWnd->IsVisible();
        bNewVisible = bWasVisible;
        pWnd->GetScreenOrigin(&oldSx, &oldSy);
        oldCx = pWnd->GetCx();
        oldCy = pWnd->GetCy();
        if (a->fl & SWP_SHOW) bNewVisible = TRUE;
        if (a->fl & SWP_HIDE) bNewVisible = FALSE;

        if (hdc != NULLHANDLE && bWasVisible) {
            /* Erase the old rectangle while the DC origin still
             * reflects the old position (simulated desktop repaint). */
            SrvEraseWindowRect(hdc, pWnd);
        }

        if (a->fl & SWP_MOVE) pWnd->SetPos(a->x, a->y);
        if (a->fl & SWP_SIZE) pWnd->SetSize(a->cx, a->cy);
        pWnd->SetVisible(bNewVisible);

        /* Per OS/2 PM (EDM2 WinSetWindowPos), WM_SIZE is sent synchronously
         * when SWP_SIZE changes the window size. */
        if (a->fl & SWP_SIZE) {
            Fs_Hab *pHabSize = m_habs.FindByIHab(pWnd->GetHab());
            m_wnds.DispatchMsg(a->hwnd, WM_SIZE,
                               MPFROM2SHORT((USHORT)oldCx, (USHORT)oldCy),
                               MPFROM2SHORT((USHORT)pWnd->GetCx(), (USHORT)pWnd->GetCy()));
        }

        if (hdc != NULLHANDLE) {
            if (bNewVisible) {
                /* Re-setup DC with the new origin and clip. */
                LONG sx, sy;
                RECTL rcl;
                pWnd->GetScreenOrigin(&sx, &sy);
                rcl.xLeft   = 0;
                rcl.yBottom = 0;
                rcl.xRight  = pWnd->GetCx();
                rcl.yTop    = pWnd->GetCy();
                GreSetupDC(hdc, 0,
                           sx, sy,
                           &rcl,
                           SETUPDC_VISRGN | SETUPDC_ORIGIN);
            } else {
                RECTL rclEmpty;
                LONG sx, sy;
                pWnd->GetScreenOrigin(&sx, &sy);
                rclEmpty.xLeft   = 0;
                rclEmpty.yBottom = 0;
                rclEmpty.xRight  = 0;
                rclEmpty.yTop    = 0;
                GreSetupDC(hdc, 0,
                           sx, sy,
                           &rclEmpty,
                           SETUPDC_VISRGN);
            }
        }

        if (a->fl & (SWP_MOVE | SWP_SIZE))
            m_wnds.ResetTreeDC((ULONG)a->hwnd);

        /* SWP_ZORDER: hwndInsertBehind is honoured only when
         * SWP_ZORDER is selected, per OS/2 PM WinSetWindowPos. */
        if (a->fl & SWP_ZORDER)
            m_wnds.PlaceWindow((ULONG)a->hwnd, (ULONG)a->hwndInsertBehind);

        /* Per OS/2 PM (EDM2 WinSetWindowPos): expose uncovered area and
         * invalidate the window/children when shown, moved or resized. */
        if (bWasVisible && (!bNewVisible || (a->fl & (SWP_MOVE | SWP_SIZE)))) {
            if (oldCx > 0 && oldCy > 0)
                m_wnds.InvalidateRect(oldSx, oldSy, oldCx, oldCy, (ULONG)a->hwnd);
        }
        if (bNewVisible &&
            (!bWasVisible || (a->fl & (SWP_MOVE | SWP_SIZE | SWP_SHOW)))) {
            m_wnds.InvalidateTree((ULONG)a->hwnd);
        }

        return 1;
    }

    case NWinDestroyWindow: {
        Fs_Wnd *pWnd;
        Fs_Hab *pHab;
        ULONG   iHab;

        pWnd = m_wnds.Find((ULONG)data);
        if (!pWnd) return 0;

        /* OS/2 PM WinDestroyWindow: "The window to be destroyed must
         * have been created by the thread that is issuing this call."
         * Verified via the window's HAB back-ref: HWND -> iHab ->
         * Fs_Hab -> tid. HWND_DESKTOP is server-owned (iHab == 0),
         * so no client thread can match it. */
        iHab = pWnd->GetHab();
        if (iHab == 0) return 0;

        pHab = m_habs.FindByIHab(iHab);
        if (!pHab || pHab->GetTid() != pThread->GetTid()) return 0;

        /* Destroy the window and all of its descendants, per OS/2 PM
         * WinDestroyWindow ("A window is destroyed before its parent"). */
        m_wnds.DestroyTree((ULONG)data);
        return 1;
    }

    case NWinWindowFromID: {
        PWinWindowFromID_Args a = (PWinWindowFromID_Args)pArgs;
        Fs_Wnd *pChild;
        int     ctx;

        ctx = F_DbgCtxEnterf(F_DBG_SEC_DISPATCH, F_DBG_LVL_VERBOSE,
                             "[PMSERVER] NWinWindowFromID(recvobj=%p, cbArgs=%u)",
                             pRecvobj, (unsigned)cbArgs);

        if (!a || cbArgs < sizeof(*a)) {
            F_DbgCtxExitf(ctx, "NULLHANDLE (bad args)");
            return 0;
        }

        pChild = m_wnds.WindowFromID((ULONG)a->hwndParent, a->id);
        if (!pChild) {
            F_DbgCtxExitf(ctx, "NULLHANDLE (parent=%lu, id=0x%lx)",
                          (unsigned long)a->hwndParent,
                          (unsigned long)a->id);
            return 0;
        }

        F_DbgCtxExitf(ctx, "hwnd=%lu (parent=%lu, id=0x%lx)",
                      (unsigned long)pChild->GetHwnd(),
                      (unsigned long)a->hwndParent,
                      (unsigned long)a->id);
        return pChild->GetHwnd();
    }

    case NWinRegisterClass: {
        /* Wire: [iHab][cbClass][szClass bytes][pfnWndProc][flStyle][cbWindowData] */
        PWinRegisterClass_Args a = (PWinRegisterClass_Args)pArgs;
        char szClass[32];
        ATOM atom = 0;
        int  fmt;
        BOOL bOk = FALSE, bUpdated = FALSE;
        int ctx;

        ctx = F_DbgCtxEnterf(F_DBG_SEC_DISPATCH, F_DBG_LVL_VERBOSE,
                             "[PMSERVER] NWinRegisterClass(cbClass=%lu)",
                             a ? (unsigned long)a->cbClass : 0);
        if (!a || cbArgs < sizeof(*a)) {
            F_DbgCtxExitf(ctx, "FALSE (bad args)");
            return 0;
        }
        if (a->cbClass == 0 || a->cbClass >= sizeof(szClass)) {
            F_DbgCtxExitf(ctx, "FALSE (bad class name length)");
            return 0;
        }
        memcpy(szClass, a->szClass, a->cbClass);
        szClass[a->cbClass] = '\0';

        fmt = F_AtomClassify(szClass, &atom);
        /* Integer atoms (WC_* / "#ddddd") cannot be registered by applications. */
        if (fmt == F_ATOM_FMT_HASH || fmt == F_ATOM_FMT_FFFF || F_AtomIsInteger(atom)) {
            F_DbgCtxExitf(ctx, "FALSE (cannot register integer/system class '%s')", szClass);
            return 0;
        }
        if (fmt == F_ATOM_FMT_BANG) {
            if (!F_AtomIsString(atom) || F_AtomTableQueryUsage(GetSystemAtoms(), atom) == 0) {
                F_DbgCtxExitf(ctx, "FALSE (invalid '!' atom)");
                return 0;
            }
            bOk = m_classes.Register(pProc->GetIdClient(), atom,
                                     (ULONG)a->pfnWndProc, a->flStyle,
                                     a->cbWindowData, &bUpdated);
            if (bOk && !bUpdated)
                F_AtomTableTouchByValue(GetSystemAtoms(), atom, TRUE);
        } else {
            atom = F_AtomTableAdd(GetSystemAtoms(), szClass, (ULONG)strlen(szClass));
            if (atom != 0) {
                bOk = m_classes.Register(pProc->GetIdClient(), atom,
                                         (ULONG)a->pfnWndProc, a->flStyle,
                                         a->cbWindowData, &bUpdated);
                if (!bOk || bUpdated) {
                    /* Undo extra usage increment on failure or in-place update. */
                    F_AtomTableDelete(GetSystemAtoms(), atom);
                }
            }
        }

        F_DbgCtxExitf(ctx, "%s", bOk ? "TRUE" : "FALSE");
        return bOk ? 1 : 0;
    }

    case NWinQueryClassInfo: {
        /* Wire: [iHab][cbClass][szClass bytes]
         * Reply: CLASSINFO { flClassStyle, pfnWndProc, cbWindowData } */
        PWinQueryClassInfo_Args a = (PWinQueryClassInfo_Args)pArgs;
        char szClass[32];
        Fs_ClassInfo *pCls;
        ULONG offClass;
        int ctx;

        ctx = F_DbgCtxEnterf(F_DBG_SEC_DISPATCH, F_DBG_LVL_VERBOSE,
                             "[PMSERVER] NWinQueryClassInfo(cbClass=%lu)",
                             a ? (unsigned long)a->cbClass : 0);
        offClass = sizeof(ULONG) * 2;
        if (!a || cbArgs < offClass) {
            F_DbgCtxExitf(ctx, "FALSE (bad args)");
            return 0;
        }
        if (a->cbClass == 0 || a->cbClass >= sizeof(szClass)) {
            F_DbgCtxExitf(ctx, "FALSE (bad class name length)");
            return 0;
        }
        if (offClass + a->cbClass > cbArgs) {
            F_DbgCtxExitf(ctx, "FALSE (truncated payload)");
            return 0;
        }
        memcpy(szClass, pArgs + offClass, a->cbClass);
        szClass[a->cbClass] = '\0';

        {
            ATOM atom = 0;
            pCls = ResolveServerClass(&m_classes, GetSystemAtoms(),
                                      pProc->GetIdClient(), szClass, &atom);
        }
        if (!pCls) {
            F_DbgCtxExitf(ctx, "FALSE (class '%s' not found)", szClass);
            return 0;
        }

        /* Pack CLASSINFO into pArgs as reply payload. */
        struct { ULONG fl; ULONG pfn; ULONG cb; } ci;
        ci.fl  = pCls->flStyle;
        ci.pfn = pCls->pfnWndProc;
        ci.cb  = pCls->cbWindowData;
        ULONG cbOut = sizeof(ci);
        if (cbOut > cbArgs) cbOut = cbArgs;
        memcpy(pArgs, &ci, cbOut);
        if (pcbPayload) *pcbPayload = cbOut;
    
        F_DbgCtxExitf(ctx, "TRUE (class=%s, style=0x%lx)",
                      szClass, (unsigned long)pCls->flStyle);
        return 1;
    }

    case NWinDefWindowProc: {
        /* Async: pArgs = WinDefWindowProc_Args + [cbBlob1][blob1][cbBlob2][blob2]. */
        PWinDefWindowProc_Args a = (PWinDefWindowProc_Args)pArgs;
        Fs_Wnd *pWnd;
        MRESULT mres;
        int ctx;

        ctx = F_DbgCtxEnterf(F_DBG_SEC_DISPATCH, F_DBG_LVL_VERBOSE,
                             "[PMSERVER] NWinDefWindowProc(hwnd=%lu, msg=0x%lx)",
                             a ? (unsigned long)a->hwnd : 0,
                             a ? (unsigned long)a->msg : 0);
        if (!a || cbArgs < sizeof(*a)) {
            F_DbgCtxExitf(ctx, "0 (bad args)");
            return 0;
        }
        pWnd = m_wnds.Find((ULONG)a->hwnd);
        if (!pWnd) {
            F_DbgCtxExitf(ctx, "0 (hwnd not found)");
            return 0;
        }

        F_PmTypeInit();
        const FS_MSGDESC *pDesc = F_PmTypeFindMsg(a->msg);
        MPARAM mp1 = a->mp1;
        MPARAM mp2 = a->mp2;
        BYTE unpackBuf1[F_PM_MAX_MARSHAL];
        BYTE unpackBuf2[F_PM_MAX_MARSHAL];
        BOOL bMarshalled1 = FALSE;
        BOOL bMarshalled2 = FALSE;
        ULONG off = sizeof(*a);
        ULONG cbBlob1 = 0, cbBlob2 = 0;
        PBYTE pBlob1 = NULL, pBlob2 = NULL;

        if (off + sizeof(ULONG) <= cbArgs) {
            cbBlob1 = *(ULONG *)(pArgs + off);
            off += sizeof(ULONG);
            if (cbBlob1 > 0 && off + cbBlob1 <= cbArgs) {
                pBlob1 = pArgs + off;
                off += cbBlob1;
            }
        }
        if (off + sizeof(ULONG) <= cbArgs) {
            cbBlob2 = *(ULONG *)(pArgs + off);
            off += sizeof(ULONG);
            if (cbBlob2 > 0 && off + cbBlob2 <= cbArgs) {
                pBlob2 = pArgs + off;
                off += cbBlob2;
            }
        }

        if (pDesc && F_PmTypeIsPointer(pDesc->dt1) && a->mp1 == 0) {
            if (pDesc->dir1 == RUM_IN || pDesc->dir1 == RUM_INOUT) {
                if (cbBlob1 > 0 && pBlob1 != NULL &&
                    F_PmUnpackParam(pDesc->dt1, pBlob1, cbBlob1, unpackBuf1)) {
                    mp1 = (MPARAM)unpackBuf1;
                    bMarshalled1 = TRUE;
                }
            } else if (pDesc->dir1 == RUM_OUT) {
                memset(unpackBuf1, 0, sizeof(unpackBuf1));
                mp1 = (MPARAM)unpackBuf1;
                bMarshalled1 = TRUE;
            }
        }
        if (pDesc && F_PmTypeIsPointer(pDesc->dt2) && a->mp2 == 0) {
            if (pDesc->dir2 == RUM_IN || pDesc->dir2 == RUM_INOUT) {
                if (cbBlob2 > 0 && pBlob2 != NULL &&
                    F_PmUnpackParam(pDesc->dt2, pBlob2, cbBlob2, unpackBuf2)) {
                    mp2 = (MPARAM)unpackBuf2;
                    bMarshalled2 = TRUE;
                }
            } else if (pDesc->dir2 == RUM_OUT) {
                memset(unpackBuf2, 0, sizeof(unpackBuf2));
                mp2 = (MPARAM)unpackBuf2;
                bMarshalled2 = TRUE;
            }
        }

        /* Call default windows proc of Fs_Wnd, not virtual method. */
        mres = pWnd->Fs_Wnd::WndProc(&m_wnds, a->msg, mp1, mp2);

        if ((bMarshalled1 && pDesc && (pDesc->dir1 == RUM_INOUT || pDesc->dir1 == RUM_OUT)) ||
            (bMarshalled2 && pDesc && (pDesc->dir2 == RUM_INOUT || pDesc->dir2 == RUM_OUT))) {
            ULONG cbReply = sizeof(*a);
            PBYTE pOut = pArgs + sizeof(*a);
            ULONG cbOut1 = 0, cbOut2 = 0;

            if (bMarshalled1 && pDesc &&
                (pDesc->dir1 == RUM_INOUT || pDesc->dir1 == RUM_OUT) &&
                cbArgs >= sizeof(*a) + sizeof(ULONG) * 2) {
                ULONG maxBlob1 = cbArgs - sizeof(*a) - sizeof(ULONG) * 2;
                cbOut1 = F_PmPackParam(pDesc->dt1, unpackBuf1,
                                       pOut + sizeof(ULONG), maxBlob1);
            }
            if (cbReply + sizeof(ULONG) + cbOut1 <= cbArgs) {
                *(ULONG *)pOut = cbOut1;
                pOut += sizeof(ULONG) + cbOut1;
                cbReply += sizeof(ULONG) + cbOut1;
            }

            if (bMarshalled2 && pDesc &&
                (pDesc->dir2 == RUM_INOUT || pDesc->dir2 == RUM_OUT)) {
                ULONG maxBlob2 = (cbReply + sizeof(ULONG) <= cbArgs)
                               ? cbArgs - cbReply - sizeof(ULONG) : 0;
                cbOut2 = F_PmPackParam(pDesc->dt2, unpackBuf2,
                                       pOut + sizeof(ULONG), maxBlob2);
            }
            if (cbReply + sizeof(ULONG) + cbOut2 <= cbArgs) {
                *(ULONG *)pOut = cbOut2;
                cbReply += sizeof(ULONG) + cbOut2;
            }
            if (pcbPayload) *pcbPayload = cbReply;
        }

        F_DbgCtxExitf(ctx, "0x%lx", (unsigned long)mres);
        return (ULONG)mres;
    }

    default:
        return 0;
    }
}
