/*!
 * @file Fs_stdctl.cpp
 * @brief Standard window-class procedures (WC_FRAME, WC_TITLEBAR) and
 *        the per-window message dispatcher.
 *
 * Fs_Wnd::DispatchMsg switches on the window class name and calls the
 * matching per-class handler; Fs_Wnd::DefWindowProc is the leaf
 * fallback.
 *
 * The class names are still strings ("WC_FRAME", "WC_TITLEBAR"); the
 * real OS/2 PM classes are atoms (0xFFFFxxxx). Switching to atoms is
 * planned; until then, NWinCreateWindow and the client carry the
 * string form.
 *
 * No text yet: the title bar draws its background and the close cross,
 * not the title string (the font path is a separate step).
 * No mouse: WM_BUTTONDOWN / WM_MOUSEMOVE / WM_BUTTONUP are not handled
 * here yet (drag & drop and the close-button hit test are later).
 */
#include "pmserver.hpp"

#include <string.h>

// @todo Make via SV_CYTITLEBAR!
/*!
 * @def F_TITLEBAR_HEIGHT
 * @brief Title bar height in pels (fallback for SV_CYTITLEBAR).
 */
#define F_TITLEBAR_HEIGHT 20L

/*!
 * @brief Set the foreground line-bundle colour on a DC.
 *
 * gre2sdl interprets lColor as raw 0x00BBGGRR (see Os2ColorToRgb in
 * gre2sdl.cpp), not as a PM CLR_* logical index. Callers therefore
 * pass packed RGB values, not CLR_* constants.
 *
 * @param [in] hdc     Device context.
 * @param [in] lColor  Colour in 0x00BBGGRR.
 */
static void SrvSetColor(HDC hdc, LONG lColor)
{
    LINEBUNDLE lb;
    AREABUNDLE ab;

    memset(&lb, 0, sizeof(lb));
    lb.lColor = lColor;
    GreSetAttributes(hdc, PRIM_LINE, 0L, LBB_COLOR, &lb);

    memset(&ab, 0, sizeof(ab));
    ab.lColor = lColor;
    GreSetAttributes(hdc, PRIM_AREA, 0L, ABB_COLOR, &ab);
}
/*!
 * @brief Fill the whole window rectangle with lColor.
 *
 * @param [in] hdc     Device context.
 * @param [in] cx      Width in pels.
 * @param [in] cy      Height in pels.
 * @param [in] lColor  Colour in 0x00BBGGRR.
 */
static void SrvFillWindow(HDC hdc, LONG cx, LONG cy, LONG lColor)
{
    POINTL    ptl00;
    BOXPARAMS box;

    SrvSetColor(hdc, lColor);

    ptl00.x = 0;
    ptl00.y = 0;
    GreSetCurrentPosition(hdc, &ptl00);

    box.ptl.x   = cx;
    box.ptl.y   = cy;
    box.sizl.cx = 0;
    box.sizl.cy = 0;
    GreBoxInterior(hdc, &box);
}

/*!
 * @brief Outline the whole window rectangle with lColor.
 *
 * @param [in] hdc     Device context.
 * @param [in] cx      Width in pels.
 * @param [in] cy      Height in pels.
 * @param [in] lColor  Colour in 0x00BBGGRR.
 */
static void SrvFrameWindow(HDC hdc, LONG cx, LONG cy, LONG lColor)
{
    POINTL    ptl00;
    BOXPARAMS box;

    SrvSetColor(hdc, lColor);

    ptl00.x = 0;
    ptl00.y = 0;
    GreSetCurrentPosition(hdc, &ptl00);

    box.ptl.x   = cx;
    box.ptl.y   = cy;
    box.sizl.cx = 0;
    box.sizl.cy = 0;
    GreBoxBoundary(hdc, &box);
}

/*!
 * @brief Draw one straight line, colour already set by the caller.
 *
 * GrePolyLine draws starting from the DC's current position, so we
 * move to (x0, y0) via GreSetCurrentPosition first and pass the single
 * endpoint (x1, y1) to GrePolyLine.
 *
 * @param [in] hdc  Device context.
 * @param [in] x0   Start X.
 * @param [in] y0   Start Y.
 * @param [in] x1   End X.
 * @param [in] y1   End Y.
 */
static void SrvDrawLine(HDC hdc, LONG x0, LONG y0, LONG x1, LONG y1)
{
    POINTL pt0, pt1;

    pt0.x = x0; pt0.y = y0;
    GreSetCurrentPosition(hdc, &pt0);

    pt1.x = x1; pt1.y = y1;
    GrePolyLine(hdc, &pt1, 1);
}

/* ======================================================================== */
/*  Fs_Wnd::DispatchMsg                                                     */
/* ======================================================================== */

/*!
 * @brief Dispatch one message to the per-class handler.
 *
 * Switches on m_szClass and calls FrameWndProc / TitleBarWndProc.
 * Unknown classes fall through to DefWindowProc.
 *
 * @param [in] pOwner  Owning registry (passed through to handlers;
 *                     needed for DestroyTree on WM_CLOSE).
 * @param [in] msg     Message id.
 * @param [in] mp1     First message parameter.
 * @param [in] mp2     Second message parameter.
 * @return Message result (MRESULT).
 * @retval 0  Message not handled, or handled with a zero result.
 */
MRESULT Fs_Wnd::DispatchMsg(Fs_WndList *pOwner, ULONG msg,
                            MPARAM mp1, MPARAM mp2)
{
    int ctx;

    ctx = F_DbgCtxEnterf(F_DBG_SEC_FS_SERVER, F_DBG_LVL_VERBOSE,
                         "[WND] DispatchMsg(hwnd=%lu, class=%s, msg=0x%lx)",
                         (unsigned long)m_iHwnd, m_szClass,
                         (unsigned long)msg);

    if (strcmp(m_szClass, "WC_FRAME") == 0) {
        MRESULT mres = FrameWndProc(pOwner, msg, mp1, mp2);
        F_DbgCtxExitf(ctx, "0x%lx (frame)", (unsigned long)mres);
        return mres;
    }
    if (strcmp(m_szClass, "WC_TITLEBAR") == 0) {
        MRESULT mres = TitleBarWndProc(pOwner, msg, mp1, mp2);
        F_DbgCtxExitf(ctx, "0x%lx (titlebar)", (unsigned long)mres);
        return mres;
    }
    if (strcmp(m_szClass, "WC_BUTTON") == 0) {
        MRESULT mres = ButtonWndProc(pOwner, msg, mp1, mp2);
        F_DbgCtxExitf(ctx, "0x%lx (button)", (unsigned long)mres);
        return mres;
    }

    {
        MRESULT mres = DefWindowProc(pOwner, msg, mp1, mp2);
        F_DbgCtxExitf(ctx, "0x%lx (default)", (unsigned long)mres);
        return mres;
    }
}

/* ======================================================================== */
/*  Fs_Wnd::FrameWndProc                                                    */
/* ======================================================================== */

/*!
 * @brief Frame (WC_FRAME) window procedure.
 *
 * WM_PAINT  outlines the window rectangle (frame border). The client
 *           area and title bar are separate child windows and paint
 *           themselves.
 * WM_CLOSE  destroys the window tree via pOwner->DestroyTree.
 * All other messages fall through to DefWindowProc.
 *
 * @param [in] pOwner  Owning registry.
 * @param [in] msg     Message id.
 * @param [in] mp1     First message parameter.
 * @param [in] mp2     Second message parameter.
 * @return Message result (MRESULT).
 * @retval 0  Handled with a zero result, or not handled.
 */
MRESULT Fs_Wnd::FrameWndProc(Fs_WndList *pOwner, ULONG msg,
                             MPARAM mp1, MPARAM mp2)
{
    int ctx;

    ctx = F_DbgCtxEnterf(F_DBG_SEC_FS_SERVER, F_DBG_LVL_VERBOSE,
                         "[WND] FrameWndProc(hwnd=%lu, msg=0x%lx)",
                         (unsigned long)m_iHwnd, (unsigned long)msg);

    switch (msg) {

    case WM_PAINT: {
        HDC hdc = EnsureDC();
        if (hdc == NULLHANDLE) {
            F_DbgCtxExitf(ctx, "0 (no DC)");
            return 0;
        }
        SrvFrameWindow(hdc, m_cx, m_cy, 0x00808080L);
        F_DbgCtxExitf(ctx, "0 (painted %ldx%ld)", (long)m_cx, (long)m_cy);
        return 0;
    }

    case WM_SIZE: {
        Fs_Wnd *pTitle  = pOwner
                        ? pOwner->WindowFromID(m_iHwnd, FID_TITLEBAR)
                        : NULL;
        Fs_Wnd *pClient = pOwner
                        ? pOwner->WindowFromID(m_iHwnd, FID_CLIENT)
                        : NULL;
        LONG    tbH     = F_TITLEBAR_HEIGHT;

        /* Safety: never make the title bar taller than the frame. */
        if (tbH > m_cy) tbH = m_cy;

        if (pTitle) {
            pTitle->SetRect(m_x, m_y + m_cy - tbH, m_cx, tbH);
            pTitle->ResetDC();
        }
        if (pClient) {
            pClient->SetRect(m_x, m_y, m_cx, m_cy - tbH);
            pClient->ResetDC();
        }

        F_DbgCtxExitf(ctx, "0 (WM_SIZE: %ldx%ld, tbH=%ld)",
                      (long)m_cx, (long)m_cy, (long)tbH);
        return 0;
    }

    case WM_CLOSE:
        if (pOwner) pOwner->DestroyTree(m_iHwnd);
        F_DbgCtxExitf(ctx, "0 (WM_CLOSE)");
        return 0;

    default:
        break;
    }

    {
        MRESULT mres = DefWindowProc(pOwner, msg, mp1, mp2);
        F_DbgCtxExitf(ctx, "0x%lx (default)", (unsigned long)mres);
        return mres;
    }
}

/* ======================================================================== */
/*  Fs_Wnd::TitleBarWndProc                                                 */
/* ======================================================================== */

/*!
 * @brief Title bar (WC_TITLEBAR) window procedure.
 *
 * WM_PAINT  fills the background and draws the close cross at the
 *           right end. No title text yet — the font path is a
 *           separate step.
 * All other messages fall through to DefWindowProc.
 *
 * @param [in] pOwner  Owning registry.
 * @param [in] msg     Message id.
 * @param [in] mp1     First message parameter.
 * @param [in] mp2     Second message parameter.
 * @return Message result (MRESULT).
 * @retval 0  Handled with a zero result, or not handled.
 */
MRESULT Fs_Wnd::TitleBarWndProc(Fs_WndList *pOwner, ULONG msg,
                                MPARAM mp1, MPARAM mp2)
{
    int ctx;

    ctx = F_DbgCtxEnterf(F_DBG_SEC_FS_SERVER, F_DBG_LVL_VERBOSE,
                         "[WND] TitleBarWndProc(hwnd=%lu, msg=0x%lx)",
                         (unsigned long)m_iHwnd, (unsigned long)msg);

    switch (msg) {

    case WM_PAINT: {
        HDC   hdc;
        LONG  cx, cy, s, x0, y0, x1, y1;

        hdc = EnsureDC();
        if (hdc == NULLHANDLE) {
            F_DbgCtxExitf(ctx, "0 (no DC)");
            return 0;
        }
        cx = m_cx;
        cy = m_cy;

        /* Background. */
        SrvFillWindow(hdc, cx, cy, 0x00C08040L);

        /* Close cross at the right end of the bar. Square box of side
         * s; right/top/bottom margin 2 pels. */
        s = cy - 2 * 2L;
        if (s < 4) s = 4;
        x0 = cx - s - 2L;
        if (x0 < 2L) x0 = 2L;
        y0 = 2L;
        x1 = x0 + s;
        y1 = y0 + s;

        SrvSetColor(hdc, 0x00FFFFFFL);
        SrvDrawLine(hdc, x0, y0, x1, y1);
        SrvDrawLine(hdc, x1, y0, x0, y1);

        F_DbgCtxExitf(ctx, "0 (painted %ldx%ld, cross %ld..%ld,%ld..%ld)",
                      (long)cx, (long)cy,
                      (long)x0, (long)x1, (long)y0, (long)y1);
        return 0;
    }

    default:
        break;
    }

    {
        MRESULT mres = DefWindowProc(pOwner, msg, mp1, mp2);
        F_DbgCtxExitf(ctx, "0x%lx (default)", (unsigned long)mres);
        return mres;
    }
}

/* ======================================================================== */
/*  Fs_Wnd::ButtonWndProc                                                   */
/* ======================================================================== */

/*!
 * @brief Helper: trigger a button click action (toggle auto-states and
 *        notify owner via WM_COMMAND / WM_SYSCOMMAND / WM_CONTROL).
 */
static void SrvButtonPerformClick(Fs_Wnd *pBtn, Fs_WndList *pOwner)
{
    ULONG  flStyle = pBtn->GetStyle();
    ULONG  btnType = flStyle & 0x000FL;
    ULONG  hwndNotify = pBtn->GetOwner() ? pBtn->GetOwner() : pBtn->GetParent();
    USHORT usId = (USHORT)pBtn->GetId();

    /* Auto state transitions */
    if (btnType == BS_AUTOCHECKBOX) {
        USHORT next = (pBtn->BtnGetCheck() == 0) ? 1 : 0;
        pBtn->BtnSetCheck(next);
        if (pOwner) pOwner->PostMsg(pBtn->GetHwnd(), WM_PAINT, 0, 0);
    } else if (btnType == BS_AUTO3STATE) {
        USHORT next = (USHORT)((pBtn->BtnGetCheck() + 1) % 3);
        pBtn->BtnSetCheck(next);
        if (pOwner) pOwner->PostMsg(pBtn->GetHwnd(), WM_PAINT, 0, 0);
    } else if (btnType == BS_AUTORADIOBUTTON) {
        if (pOwner) pOwner->UncheckRadioGroup(pBtn->GetHwnd());
        pBtn->BtnSetCheck(1);
        if (pOwner) pOwner->PostMsg(pBtn->GetHwnd(), WM_PAINT, 0, 0);
    }

    if (!pOwner || hwndNotify == 0) return;

    /* Owner notifications per OS/2 PM specification */
    if (btnType == BS_PUSHBUTTON) {
        ULONG cmdMsg = (flStyle & BS_SYSCOMMAND) ? WM_SYSCOMMAND : WM_COMMAND;
        pOwner->PostMsg(hwndNotify, cmdMsg,
                        MPFROM2SHORT(usId, 0),
                        MPFROM2SHORT(CMDSRC_PUSHBUTTON, TRUE));
    } else {
        pOwner->PostMsg(hwndNotify, WM_CONTROL,
                        MPFROM2SHORT(usId, BN_CLICKED),
                        MPFROMLONG(pBtn->GetHwnd()));
    }
}

/*!
 * @brief Button (WC_BUTTON) window procedure.
 *
 * WM_PAINT  draws a standard 3D push-button bevel (unless BS_NOBORDER
 *           is set) using SYSCLR_BUTTON* indices directly via GRE.
 * All other messages fall through to DefWindowProc.
 *
 * @param [in] pOwner  Owning registry.
 * @param [in] msg     Message id.
 * @param [in] mp1     First message parameter.
 * @param [in] mp2     Second message parameter.
 * @return Message result (MRESULT).
 * @retval 0  Handled with a zero result, or not handled.
 */

MRESULT Fs_Wnd::ButtonWndProc(Fs_WndList *pOwner, ULONG msg,
                              MPARAM mp1, MPARAM mp2)
{
    int   ctx;
    ULONG btnType = m_flStyle & 0x000FL;

    ctx = F_DbgCtxEnterf(F_DBG_SEC_FS_SERVER, F_DBG_LVL_VERBOSE,
                         "[WND] ButtonWndProc(hwnd=%lu, msg=0x%lx)",
                         (unsigned long)m_iHwnd, (unsigned long)msg);

    switch (msg) {

    case WM_PAINT: {
        HDC   hdc;
        LONG  cx, cy;
        BOOL  bHilited = m_ctl.btn.bHilited;
        USHORT usCheck = m_ctl.btn.usCheck;

        hdc = EnsureDC();
        if (hdc == NULLHANDLE) {
            F_DbgCtxExitf(ctx, "0 (no DC)");
            return 0;
        }
        cx = m_cx;
        cy = m_cy;

        if (btnType == BS_USERBUTTON) {
            ULONG hwndNotify = m_iOwner ? m_iOwner : m_iParent;
            if (pOwner && hwndNotify != 0) {
                pOwner->PostMsg(hwndNotify, WM_CONTROL,
                                MPFROM2SHORT((USHORT)m_ulId, BN_PAINT),
                                MPFROMLONG(m_iHwnd));
            }
            F_DbgCtxExitf(ctx, "0 (BS_USERBUTTON BN_PAINT)");
            return 0;
        }

        if (btnType == BS_CHECKBOX || btnType == BS_AUTOCHECKBOX ||
            btnType == BS_3STATE   || btnType == BS_AUTO3STATE) {
            /* Dialog/window background + 12x12 check box on the left */
            LONG boxSize = 12;
            LONG bx = 2;
            LONG by = (cy - boxSize) / 2;
            if (by < 1) by = 1;

            SrvFillWindow(hdc, cx, cy, SYSCLR_DIALOGBACKGROUND);

            if (cx > bx + boxSize && cy >= boxSize) {
                POINTL p0;
                BOXPARAMS bp;

                /* Box interior */
                SrvSetColor(hdc, bHilited ? SYSCLR_BUTTONMIDDLE : SYSCLR_WINDOW);
                p0.x = bx; p0.y = by;
                GreSetCurrentPosition(hdc, &p0);
                bp.ptl.x = bx + boxSize; bp.ptl.y = by + boxSize;
                bp.sizl.cx = 0; bp.sizl.cy = 0;
                GreBoxInterior(hdc, &bp);

                /* 3D sunken border around the box */
                SrvSetColor(hdc, SYSCLR_BUTTONDARK);
                SrvDrawLine(hdc, bx, by, bx, by + boxSize - 1);
                SrvDrawLine(hdc, bx, by + boxSize - 1, bx + boxSize - 1, by + boxSize - 1);

                SrvSetColor(hdc, SYSCLR_BUTTONLIGHT);
                SrvDrawLine(hdc, bx, by, bx + boxSize - 1, by);
                SrvDrawLine(hdc, bx + boxSize - 1, by, bx + boxSize - 1, by + boxSize - 1);

                /* Checkmark (state 1) or indeterminate hatch (state 2) */
                if (usCheck == 1) {
                    SrvSetColor(hdc, SYSCLR_WINDOWTEXT);
                    SrvDrawLine(hdc, bx + 2, by + 5, bx + 5, by + 2);
                    SrvDrawLine(hdc, bx + 5, by + 2, bx + 9, by + 9);
                    SrvDrawLine(hdc, bx + 2, by + 6, bx + 5, by + 3);
                    SrvDrawLine(hdc, bx + 5, by + 3, bx + 9, by + 10);
                } else if (usCheck == 2) {
                    LONG ix, iy;
                    SrvSetColor(hdc, SYSCLR_BUTTONDARK);
                    for (iy = by + 2; iy < by + boxSize - 2; iy += 2) {
                        for (ix = bx + 2 + (iy & 1); ix < bx + boxSize - 2; ix += 2) {
                            SrvDrawLine(hdc, ix, iy, ix, iy);
                        }
                    }
                }
            }
            F_DbgCtxExitf(ctx, "0 (painted checkbox %ldx%ld, check=%u)",
                          (long)cx, (long)cy, (unsigned)usCheck);
            return 0;
        }

        if (btnType == BS_RADIOBUTTON || btnType == BS_AUTORADIOBUTTON) {
            /* Dialog background + 12x12 diamond radio indicator on the left */
            LONG rSize = 12;
            LONG rx = 2;
            LONG ry = (cy - rSize) / 2;
            if (ry < 1) ry = 1;

            SrvFillWindow(hdc, cx, cy, SYSCLR_DIALOGBACKGROUND);

            if (cx > rx + rSize && cy >= rSize) {
                LONG midX = rx + rSize / 2;
                LONG midY = ry + rSize / 2;
                LONG half = rSize / 2 - 1;

                /* Top-left dark arc (diamond) */
                SrvSetColor(hdc, SYSCLR_BUTTONDARK);
                SrvDrawLine(hdc, rx + 1, midY, midX, ry + rSize - 1);
                SrvDrawLine(hdc, midX, ry + rSize - 1, rx + rSize - 1, midY);

                /* Bottom-right light arc (diamond) */
                SrvSetColor(hdc, SYSCLR_BUTTONLIGHT);
                SrvDrawLine(hdc, rx + 1, midY, midX, ry + 1);
                SrvDrawLine(hdc, midX, ry + 1, rx + rSize - 1, midY);

                if (usCheck == 1) {
                    SrvSetColor(hdc, SYSCLR_WINDOWTEXT);
                    SrvDrawLine(hdc, midX - 2, midY, midX + 2, midY);
                    SrvDrawLine(hdc, midX, midY - 2, midX, midY + 2);
                    SrvDrawLine(hdc, midX - 1, midY - 1, midX + 1, midY + 1);
                    SrvDrawLine(hdc, midX - 1, midY + 1, midX + 1, midY - 1);
                }
                (void)half;
            }
            F_DbgCtxExitf(ctx, "0 (painted radiobutton %ldx%ld, check=%u)",
                          (long)cx, (long)cy, (unsigned)usCheck);
            return 0;
        }

        /* Default: BS_PUSHBUTTON */
        SrvFillWindow(hdc, cx, cy, SYSCLR_BUTTONMIDDLE);

        if (!(m_flStyle & BS_NOBORDER) && cx > 4 && cy > 4) {
            LONG inset = 0;
            LONG clrTopLeft     = bHilited ? SYSCLR_BUTTONDARK  : SYSCLR_BUTTONLIGHT;
            LONG clrBottomRight = bHilited ? SYSCLR_BUTTONLIGHT : SYSCLR_BUTTONDARK;

            /* Thick black border for BS_DEFAULT */
            if (m_flStyle & BS_DEFAULT) {
                SrvFrameWindow(hdc, cx, cy, SYSCLR_BUTTONDEFAULT);
                inset = 1;
            }

            /* Outer frame */
            SrvSetColor(hdc, SYSCLR_WINDOWFRAME);
            SrvDrawLine(hdc, inset, inset, cx - 1 - inset, inset);
            SrvDrawLine(hdc, inset, cy - 1 - inset, cx - 1 - inset, cy - 1 - inset);
            SrvDrawLine(hdc, inset, inset, inset, cy - 1 - inset);
            SrvDrawLine(hdc, cx - 1 - inset, inset, cx - 1 - inset, cy - 1 - inset);

            /* 3D inner bevel (PM origin (0,0) is bottom-left) */
            SrvSetColor(hdc, clrTopLeft);
            SrvDrawLine(hdc, inset + 1, inset + 1, inset + 1, cy - 2 - inset);
            SrvDrawLine(hdc, inset + 1, cy - 2 - inset, cx - 2 - inset, cy - 2 - inset);

            SrvSetColor(hdc, clrBottomRight);
            SrvDrawLine(hdc, inset + 1, inset + 1, cx - 2 - inset, inset + 1);
            SrvDrawLine(hdc, cx - 2 - inset, inset + 1, cx - 2 - inset, cy - 2 - inset);
        }

        F_DbgCtxExitf(ctx, "0 (painted pushbutton %ldx%ld, hilite=%d)",
                      (long)cx, (long)cy, (int)bHilited);
        return 0;
    }

    case BM_SETHILITE: {
        BOOL bOld = m_ctl.btn.bHilited;
        BOOL bNew = (SHORT1FROMMP(mp1) != 0);
        m_ctl.btn.bHilited = bNew;
        if (bOld != bNew && pOwner) {
            pOwner->PostMsg(m_iHwnd, WM_PAINT, 0, 0);
        }
        F_DbgCtxExitf(ctx, "0x%lx (BM_SETHILITE -> %d)",
                      (unsigned long)bOld, (int)bNew);
        return MRFROMLONG(bOld);
    }

    case BM_QUERYHILITE: {
        BOOL bCur = m_ctl.btn.bHilited;
        F_DbgCtxExitf(ctx, "0x%lx (BM_QUERYHILITE)", (unsigned long)bCur);
        return MRFROMLONG(bCur);
    }

    case BM_SETCHECK: {
        USHORT usOld = m_ctl.btn.usCheck;
        USHORT usNew = SHORT1FROMMP(mp1);
        if (btnType == BS_3STATE || btnType == BS_AUTO3STATE) {
            if (usNew > 2) usNew = 2;
        } else {
            usNew = (usNew != 0) ? 1 : 0;
        }
        m_ctl.btn.usCheck = usNew;
        if (usOld != usNew && pOwner) {
            pOwner->PostMsg(m_iHwnd, WM_PAINT, 0, 0);
        }
        F_DbgCtxExitf(ctx, "0x%lx (BM_SETCHECK -> %u)",
                      (unsigned long)usOld, (unsigned)usNew);
        return MRFROMSHORT(usOld);
    }

    case BM_QUERYCHECK: {
        USHORT usCur = m_ctl.btn.usCheck;

        F_DbgCtxExitf(ctx, "0x%lx (BM_QUERYCHECK)", (unsigned long)usCur);
        return MRFROMSHORT(usCur);
    }

    case BM_QUERYCHECKINDEX: {
        LONG idx = pOwner ? pOwner->QueryRadioCheckIndex(m_iHwnd) : -1;
        F_DbgCtxExitf(ctx, "%ld (BM_QUERYCHECKINDEX)", (long)idx);
        return MRFROMLONG(idx);
    }

    case BM_SETDEFAULT: {
        BOOL bDef = (SHORT1FROMMP(mp1) != 0);
        ULONG flOld = m_flStyle;
        if (bDef) m_flStyle |= BS_DEFAULT;
        else      m_flStyle &= ~BS_DEFAULT;
        if (flOld != m_flStyle && pOwner) {
            pOwner->PostMsg(m_iHwnd, WM_PAINT, 0, 0);
        }
        F_DbgCtxExitf(ctx, "1 (BM_SETDEFAULT -> %d)", (int)bDef);
        return MRFROMLONG(TRUE);
    }

    case BM_CLICK: {
        SrvButtonPerformClick(this, pOwner);
        F_DbgCtxExitf(ctx, "0 (BM_CLICK)");
        return 0;
    }

    case WM_BUTTON1DOWN: {
        m_ctl.btn.bCaptured = TRUE;
        if (!m_ctl.btn.bHilited) {
            m_ctl.btn.bHilited = TRUE;
            if (pOwner) pOwner->PostMsg(m_iHwnd, WM_PAINT, 0, 0);
        }
        F_DbgCtxExitf(ctx, "1 (WM_BUTTON1DOWN)");
        return MRFROMLONG(TRUE);
    }

    case WM_MOUSEMOVE: {
        if (m_ctl.btn.bCaptured) {
            SHORT mx = SHORT1FROMMP(mp1);
            SHORT my = SHORT2FROMMP(mp1);
            BOOL bInside = (mx >= 0 && mx < m_cx && my >= 0 && my < m_cy);
            if (m_ctl.btn.bHilited != bInside) {
                m_ctl.btn.bHilited = bInside;
                if (pOwner) pOwner->PostMsg(m_iHwnd, WM_PAINT, 0, 0);
            }
        }
        break;
    }

    case WM_BUTTON1UP: {
        if (m_ctl.btn.bCaptured) {
            SHORT mx = SHORT1FROMMP(mp1);
            SHORT my = SHORT2FROMMP(mp1);
            BOOL bInside = (mx >= 0 && mx < m_cx && my >= 0 && my < m_cy);
            m_ctl.btn.bCaptured = FALSE;
            if (m_ctl.btn.bHilited) {
                m_ctl.btn.bHilited = FALSE;
                if (pOwner) pOwner->PostMsg(m_iHwnd, WM_PAINT, 0, 0);
            }
            if (bInside) {
                SrvButtonPerformClick(this, pOwner);
            }
            F_DbgCtxExitf(ctx, "1 (WM_BUTTON1UP inside=%d)", (int)bInside);
            return MRFROMLONG(TRUE);
        }
        break;
    }

    case WM_BUTTON1DBLCLK: {
        if (btnType == BS_USERBUTTON || btnType == BS_RADIOBUTTON ||
            btnType == BS_AUTORADIOBUTTON) {
            ULONG hwndNotify = m_iOwner ? m_iOwner : m_iParent;
            if (pOwner && hwndNotify != 0) {
                pOwner->PostMsg(hwndNotify, WM_CONTROL,
                MPFROM2SHORT((USHORT)m_ulId, BN_DBLCLICKED),
                MPFROMLONG(m_iHwnd));
            }
        }
        F_DbgCtxExitf(ctx, "1 (WM_BUTTON1DBLCLK)");
        return MRFROMLONG(TRUE);
    }

    case WM_CHAR: {
        USHORT fsFlags = SHORT1FROMMP(mp1);
        USHORT usVk    = SHORT2FROMMP(mp2);
        if ((fsFlags & KC_VIRTUALKEY) && usVk == VK_SPACE) {
            BOOL bKeyUp = ((fsFlags & KC_KEYUP) != 0);
            if (!bKeyUp && !m_ctl.btn.bHilited) {
                m_ctl.btn.bHilited = TRUE;
                if (pOwner) pOwner->PostMsg(m_iHwnd, WM_PAINT, 0, 0);
            } else if (bKeyUp && m_ctl.btn.bHilited) {
                m_ctl.btn.bHilited = FALSE;
                if (pOwner) pOwner->PostMsg(m_iHwnd, WM_PAINT, 0, 0);
                SrvButtonPerformClick(this, pOwner);
            }
            F_DbgCtxExitf(ctx, "1 (WM_CHAR VK_SPACE)");
            return MRFROMLONG(TRUE);
        }
        break;
    }

    default:
        break;
    }

    {
        MRESULT mres = DefWindowProc(pOwner, msg, mp1, mp2);
        F_DbgCtxExitf(ctx, "0x%lx (default)", (unsigned long)mres);
        return mres;
    }
}

/* ======================================================================== */
/*  Fs_Wnd::DefWindowProc                                                   */
/* ======================================================================== */

/*!
 * @brief Server-side default window procedure (leaf).
 *
 * Analogue of PMWIN's WinDefWindowProc for the server side. Every
 * window in PM shares certain fundamental behaviour defined by the
 * default window procedure; FreePM houses that behaviour here. This is
 * a leaf: it does not dispatch into any per-class handler.
 *
 * Handles the small set of messages the server can meaningfully act
 * on today:
 *
 *   WM_CLOSE  destroys the target window tree via
 *             pOwner->DestroyTree and returns 0.
 *
 * All other messages are accepted as "not handled" and return 0.
 *
 * @param [in] pOwner  Owning registry.
 * @param [in] msg     Message id.
 * @param [in] mp1     First message parameter.
 * @param [in] mp2     Second message parameter.
 * @return Message result (MRESULT).
 * @retval 0  Message not handled, or handled with a zero result.
 */
MRESULT Fs_Wnd::DefWindowProc(Fs_WndList *pOwner, ULONG msg,
                              MPARAM mp1, MPARAM mp2)
{
    int ctx;

    (void)mp1;
    (void)mp2;

    ctx = F_DbgCtxEnterf(F_DBG_SEC_FS_SERVER, F_DBG_LVL_VERBOSE,
                         "[WND] DefWindowProc(hwnd=%lu, msg=0x%lx)",
                         (unsigned long)m_iHwnd, (unsigned long)msg);

    switch (msg) {

    case WM_CLOSE:
        if (pOwner) pOwner->DestroyTree(m_iHwnd);
        F_DbgCtxExitf(ctx, "0 (WM_CLOSE)");
        return 0;

    default:
        F_DbgCtxExitf(ctx, "0 (unhandled)");
        return 0;
    }
}
