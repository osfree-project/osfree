/*!
 * @file Fs_wnd_titlebar.cpp
 * @brief WC_TITLEBAR window procedure implementation.
 */
#include "pmserver.hpp"
#include "Fs_wnd_titlebar.hpp"
#include "Fs_gpi.hpp"

#include <string.h>

/*!
 * @brief Construct a WC_TITLEBAR window (active highlight by default).
 * @return Nothing (constructor).
 */
Fs_WndTitleBar::Fs_WndTitleBar()
    : m_bHilited(TRUE),
      m_bCloseCaptured(FALSE),
      m_bClosePressed(FALSE)
{
}

/*!
 * @brief Destroy a WC_TITLEBAR window.
 * @return Nothing (destructor).
 */
Fs_WndTitleBar::~Fs_WndTitleBar()
{
}

/*!
 * @brief Compute the close-cross bounding box in window coordinates.
 * @param [out] prcl  Receives the close box rectangle.
 */
void Fs_WndTitleBar::GetCloseRect(PRECTL prcl) const
{
    LONG s  = m_cy - 2 * 2L;
    LONG x0;

    if (s < 4) s = 4;
    x0 = m_cx - s - 2L;
    if (x0 < 2L) x0 = 2L;

    prcl->xLeft   = x0;
    prcl->yBottom = 2L;
    prcl->xRight  = x0 + s;
    prcl->yTop    = 2L + s;
}

/*!
 * @brief Test whether window-relative point (x, y) lies inside the close box.
 * @param [in] x  X coordinate relative to title bar.
 * @param [in] y  Y coordinate relative to title bar.
 * @return TRUE if inside the close box, FALSE otherwise.
 */
BOOL Fs_WndTitleBar::IsPointInClose(SHORT x, SHORT y) const
{
    RECTL rcl;
    GetCloseRect(&rcl);
    return (x >= rcl.xLeft && x <= rcl.xRight &&
            y >= rcl.yBottom && y <= rcl.yTop) ? TRUE : FALSE;
}

/*!
 * @brief Title bar (WC_TITLEBAR) window procedure.
 * @param [in] pOwner  Owning registry.
 * @param [in] msg     Message id.
 * @param [in] mp1     First message parameter.
 * @param [in] mp2     Second message parameter.
 * @return Message result (MRESULT).
 * @retval 0            Handled with zero result or unhandled.
 * @retval MRFROMLONG   Boolean/state result (TBM_*, mouse, WM_SETWINDOWPARAMS).
 * @retval MRFROMSHORT  Hit-test code (HT_NORMAL / HT_ERROR).
 */
MRESULT Fs_WndTitleBar::WndProc(Fs_WndList *pOwner, ULONG msg,
                                MPARAM mp1, MPARAM mp2)
{
    int   ctx;
    ULONG hwndNotify = m_iOwner ? m_iOwner : m_iParent;

    ctx = F_DbgCtxEnterf(F_DBG_SEC_FS_SERVER, F_DBG_LVL_VERBOSE,
                         "[WND] TitleBarWndProc(hwnd=%lu, msg=0x%lx)",
                         (unsigned long)m_iHwnd, (unsigned long)msg);

    switch (msg) {

    case WM_PAINT: {
        HDC   hdc;
        RECTL rclClose;

        hdc = EnsureDC();
        if (hdc == NULLHANDLE) {
            F_DbgCtxExitf(ctx, "0 (no DC)");
            return 0;
        }

        /* Background */
        SrvFillWindow(hdc, m_cx, m_cy,
                      m_bHilited ? SYSCLR_ACTIVETITLE : SYSCLR_INACTIVETITLE);

        /* Close cross at the right end of the bar */
        GetCloseRect(&rclClose);

        if (m_bClosePressed) {
            POINTL    p0;
            BOXPARAMS bp;

            SrvSetColor(hdc, SYSCLR_BUTTONDARK);
            p0.x = rclClose.xLeft; p0.y = rclClose.yBottom;
            GreSetCurrentPosition(hdc, &p0);
            bp.ptl.x = rclClose.xRight; bp.ptl.y = rclClose.yTop;
            bp.sizl.cx = 0; bp.sizl.cy = 0;
            GreBoxInterior(hdc, &bp);
        }

        SrvSetColor(hdc, SYSCLR_TITLETEXT);
        SrvDrawLine(hdc, rclClose.xLeft,  rclClose.yBottom,
                         rclClose.xRight, rclClose.yTop);
        SrvDrawLine(hdc, rclClose.xRight, rclClose.yBottom,
                         rclClose.xLeft,  rclClose.yTop);

        F_DbgCtxExitf(ctx, "0 (painted %ldx%ld, hilite=%d, closePressed=%d)",
                      (long)m_cx, (long)m_cy,
                      (int)m_bHilited, (int)m_bClosePressed);
        return 0;
    }

    case TBM_SETHILITE: {
        BOOL bOld = m_bHilited;
        BOOL bNew = (SHORT1FROMMP(mp1) != 0);
        m_bHilited = bNew;
        if (bOld != bNew && pOwner)
            pOwner->PostMsg(m_iHwnd, WM_PAINT, 0, 0);
        F_DbgCtxExitf(ctx, "0x%lx (TBM_SETHILITE -> %d)",
                      (unsigned long)bOld, (int)bNew);
        return MRFROMLONG(bOld);
    }

    case TBM_QUERYHILITE:
        F_DbgCtxExitf(ctx, "0x%lx (TBM_QUERYHILITE)", (unsigned long)m_bHilited);
        return MRFROMLONG(m_bHilited);

    case WM_BUTTON1DOWN: {
        SHORT mx = SHORT1FROMMP(mp1);
        SHORT my = SHORT2FROMMP(mp1);

        if (IsPointInClose(mx, my)) {
            m_bCloseCaptured = TRUE;
            m_bClosePressed  = TRUE;
            if (pOwner) pOwner->PostMsg(m_iHwnd, WM_PAINT, 0, 0);
            F_DbgCtxExitf(ctx, "1 (WM_BUTTON1DOWN on close)");
            return MRFROMLONG(TRUE);
        }

        /* Drag title bar -> initiate frame move tracking */
        if (pOwner && hwndNotify != 0) {
            pOwner->PostMsg(hwndNotify, WM_TRACKFRAME,
                            MPFROMSHORT(TF_MOVE), 0);
        }
        F_DbgCtxExitf(ctx, "1 (WM_BUTTON1DOWN -> WM_TRACKFRAME TF_MOVE)");
        return MRFROMLONG(TRUE);
    }

    case WM_MOUSEMOVE: {
        if (m_bCloseCaptured) {
            SHORT mx = SHORT1FROMMP(mp1);
            SHORT my = SHORT2FROMMP(mp1);
            BOOL  bInside = IsPointInClose(mx, my);
            if (m_bClosePressed != bInside) {
                m_bClosePressed = bInside;
                if (pOwner) pOwner->PostMsg(m_iHwnd, WM_PAINT, 0, 0);
            }
            F_DbgCtxExitf(ctx, "1 (WM_MOUSEMOVE closePressed=%d)", (int)bInside);
            return MRFROMLONG(TRUE);
        }
        break;
    }

    case WM_BUTTON1UP: {
        if (m_bCloseCaptured) {
            SHORT mx = SHORT1FROMMP(mp1);
            SHORT my = SHORT2FROMMP(mp1);
            BOOL  bInside = IsPointInClose(mx, my);

            m_bCloseCaptured = FALSE;
            if (m_bClosePressed) {
                m_bClosePressed = FALSE;
                if (pOwner) pOwner->PostMsg(m_iHwnd, WM_PAINT, 0, 0);
            }
            if (bInside && pOwner && hwndNotify != 0) {
                pOwner->PostMsg(hwndNotify, WM_SYSCOMMAND,
                                MPFROMSHORT(SC_CLOSE),
                                MPFROM2SHORT(CMDSRC_OTHER, TRUE));
            }
            F_DbgCtxExitf(ctx, "1 (WM_BUTTON1UP close inside=%d)", (int)bInside);
            return MRFROMLONG(TRUE);
        }
        break;
    }

    case WM_BUTTON1DBLCLK: {
        SHORT mx = SHORT1FROMMP(mp1);
        SHORT my = SHORT2FROMMP(mp1);

        if (!IsPointInClose(mx, my) && pOwner && hwndNotify != 0) {
            Fs_Wnd *pFrame = pOwner->Find(hwndNotify);
            USHORT  usCmd  = (pFrame && (pFrame->GetStyle() & WS_MAXIMIZED))
                             ? SC_RESTORE : SC_MAXIMIZE;
            pOwner->PostMsg(hwndNotify, WM_SYSCOMMAND,
                            MPFROMSHORT(usCmd),
                            MPFROM2SHORT(CMDSRC_OTHER, TRUE));
        }
        F_DbgCtxExitf(ctx, "1 (WM_BUTTON1DBLCLK)");
        return MRFROMLONG(TRUE);
    }

    case WM_SETWINDOWPARAMS:
    case WM_QUERYWINDOWPARAMS:
        /* TODO: unmarshal WNDPARAMS payload from client address space */
        F_DbgCtxExitf(ctx, "0 (WM_*WINDOWPARAMS stub)");
        return 0;
//        WNDPARAMS * pwp = (WNDPARAMS *)PVOIDFROMMP(mp1);
//        if (pwp && (pwp->fsStatus & WPM_TEXT)) {
//            SetTitle(pwp->pszText);
//            if (pOwner) pOwner->PostMsg(m_iHwnd, WM_PAINT, 0, 0);
//            F_DbgCtxExitf(ctx, "1 (WM_SETWINDOWPARAMS WPM_TEXT)");
//            return MRFROMLONG(TRUE);
//        }
//        break;
//    }

//    case WM_QUERYWINDOWPARAMS: {
//        WNDPARAMS *pwp = (WNDPARAMS *)PVOIDFROMMP(mp1);
//        if (pwp) {
//            if (pwp->fsStatus & WPM_CCHTEXT) {
//                pwp->cchText = (ULONG)strlen(m_szTitle);
//            }
//            if ((pwp->fsStatus & WPM_TEXT) && pwp->pszText && pwp->cchText > 0) {
//                strncpy(pwp->pszText, m_szTitle, pwp->cchText - 1);
//                pwp->pszText[pwp->cchText - 1] = '\0';
//            }
//            F_DbgCtxExitf(ctx, "1 (WM_QUERYWINDOWPARAMS)");
//            return MRFROMLONG(TRUE);
//        }
//        break;
//    }

    case WM_HITTEST: {
        USHORT ht = (m_flStyle & WS_DISABLED) ? HT_ERROR : HT_NORMAL;
        F_DbgCtxExitf(ctx, "0x%x (WM_HITTEST)", (unsigned)ht);
        return MRFROMSHORT(ht);
    }

    case WM_SYSCOLORCHANGE:
    case WM_PRESPARAMCHANGED:
        if (pOwner) pOwner->PostMsg(m_iHwnd, WM_PAINT, 0, 0);
        F_DbgCtxExitf(ctx, "0 (repaint scheduled)");
        return 0;

    default:
        break;
    }

    {
        MRESULT mres = Fs_Wnd::WndProc(pOwner, msg, mp1, mp2);
        F_DbgCtxExitf(ctx, "0x%lx (default)", (unsigned long)mres);
        return mres;
    }
}
