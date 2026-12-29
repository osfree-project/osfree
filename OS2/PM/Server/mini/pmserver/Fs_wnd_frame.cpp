/*!
 * @file Fs_wnd_frame.cpp
 * @brief WC_FRAME window procedure implementation.
 */
#include "pmserver.hpp"
#include "Fs_wnd_frame.hpp"
#include "Fs_gpi.hpp"

/*!
 * @def F_TITLEBAR_HEIGHT
 * @brief Title bar height in pels (fallback for SV_CYTITLEBAR).
 */
#define F_TITLEBAR_HEIGHT 18L

/*!
 * @brief Construct a WC_FRAME window.
 * @return Nothing (constructor).
 */
Fs_WndFrame::Fs_WndFrame()
{
}

/*!
 * @brief Destroy a WC_FRAME window.
 * @return Nothing (destructor).
 */
Fs_WndFrame::~Fs_WndFrame()
{
}

/*!
 * @def F_MENUBAR_HEIGHT
 * @brief Action-bar menu height in pels (fallback for SV_CYMENU).
 */
#define F_MENUBAR_HEIGHT  19L

/*!
 * @brief Compute frame border thickness (x, y) from FS_* style bits.
 */
static void GetFrameBorderSize(ULONG flStyle, LONG *pbx, LONG *pby)
{
    if (flStyle & FS_SIZEBORDER) {
        *pbx = 4L;
        *pby = 4L;
    } else if (flStyle & FS_DLGBORDER) {
        *pbx = 3L;
        *pby = 3L;
    } else if (flStyle & FS_BORDER) {
        *pbx = 1L;
        *pby = 1L;
    } else {
        *pbx = 0L;
        *pby = 0L;
    }
}

/*!
 * @brief Draw an OS/2 Warp 4 3D frame border around the window.
 * @param [in] hdc      Device context.
 * @param [in] cx       Window width in pels.
 * @param [in] cy       Window height in pels.
 * @param [in] bx       Horizontal border thickness in pels.
 * @param [in] by       Vertical border thickness in pels.
 * @param [in] bActive  TRUE if the frame window is active.
 */
static void DrawWarp4FrameBorder(HDC hdc, LONG cx, LONG cy,
                                 LONG bx, LONG by, BOOL bActive)
{
    LONG x1 = cx - 1;
    LONG y1 = cy - 1;
    LONG lBorderClr = bActive ? SYSCLR_ACTIVEBORDER : SYSCLR_INACTIVEBORDER;

    if (cx <= 0 || cy <= 0) return;

    /* Fill entire frame area with border background colour */
//    SrvFillWindow(hdc, cx, cy, lBorderClr);

    if (bx <= 0 || by <= 0) return;
/*
    if (bx == 1 && by == 1) {
        SrvSetColor(hdc, SYSCLR_WINDOWFRAME);
        SrvDrawLine(hdc, 0,  0,  x1 + 1, 0);
        SrvDrawLine(hdc, 0,  y1, x1 + 1, y1);
        SrvDrawLine(hdc, 0,  0,  0,  y1 + 1);
        SrvDrawLine(hdc, x1, 0,  x1, y1 + 1);
        return;
    }
*/
    /* Outer 1px 3D highlight (top & left white, bottom & right dark grey) */
    SrvSetColor(hdc, SYSCLR_BUTTONLIGHT);
    SrvDrawLine(hdc, 0, y1, x1 + 1, y1);
    SrvDrawLine(hdc, 0, 0,  0,  y1 + 1);

    SrvSetColor(hdc, SYSCLR_BUTTONDARK);
    SrvDrawLine(hdc, 0,  0, x1 + 1, 0);
    SrvDrawLine(hdc, x1, 0, x1, y1 + 1);

    /* Second outer bevel line for thick FS_SIZEBORDER / FS_DLGBORDER */
    if (bx >= 3 && by >= 3) {
        SrvSetColor(hdc, SYSCLR_BUTTONLIGHT);
        SrvDrawLine(hdc, 1, y1 - 1, x1,     y1 - 1);
        SrvDrawLine(hdc, 1, 1,      1,      y1);

        SrvSetColor(hdc, SYSCLR_BUTTONDARK);
        SrvDrawLine(hdc, 1,      1, x1,     1);
        SrvDrawLine(hdc, x1 - 1, 1, x1 - 1, y1);
    }

    /* Inner recessed 1px edge framing the interior controls */
/*    if (bx >= 4 && by >= 4) {
        LONG ix0 = bx - 1;
        LONG iy0 = by - 1;
        LONG ix1 = cx - bx;
        LONG iy1 = cy - by;
        if (ix1 > ix0 && iy1 > iy0) {
            SrvSetColor(hdc, SYSCLR_BUTTONDARK);
            SrvDrawLine(hdc, ix0, iy1, ix1 + 1, iy1);
            SrvDrawLine(hdc, ix0, iy0, ix0,     iy1 + 1);

            SrvSetColor(hdc, SYSCLR_BUTTONLIGHT);
            SrvDrawLine(hdc, ix0, iy0, ix1 + 1, iy0);
            SrvDrawLine(hdc, ix1, iy0, ix1,     iy1 + 1);
        }
    }*/
}


/*!
 * @brief Lay out frame controls and client in frame-relative coordinates.
 */
void Fs_WndFrame::FormatFrame(Fs_WndList *pOwner)
{
    Fs_Wnd *pSysMenu;
    Fs_Wnd *pMinMax;
    Fs_Wnd *pTitle;
    Fs_Wnd *pMenu;
    Fs_Wnd *pClient;
    LONG    bx, by;
    LONG    inX, inY, inCx, inCy;
    LONG    curTop;

    if (!pOwner) return;

    GetFrameBorderSize(m_flStyle, &bx, &by);
    inX    = bx;
    inY    = by;
    inCx   = (m_cx > 2 * bx) ? (m_cx - 2 * bx) : 0L;
    inCy   = (m_cy > 2 * by) ? (m_cy - 2 * by) : 0L;
    curTop = inY + inCy;

    pSysMenu = pOwner->WindowFromID(m_iHwnd, FID_SYSMENU);
    pMinMax  = pOwner->WindowFromID(m_iHwnd, FID_MINMAX);
    pTitle   = pOwner->WindowFromID(m_iHwnd, FID_TITLEBAR);
    pMenu    = pOwner->WindowFromID(m_iHwnd, FID_MENU);
    pClient  = pOwner->WindowFromID(m_iHwnd, FID_CLIENT);

    /* Top band: FID_SYSMENU | FID_TITLEBAR | FID_MINMAX */
    if (pTitle || pSysMenu || pMinMax) {
        LONG tbH   = (F_TITLEBAR_HEIGHT <= inCy) ? F_TITLEBAR_HEIGHT : inCy;
        LONG tbY   = curTop - tbH;
        LONG leftX = inX;
        LONG rightX = inX + inCx;

        if (pSysMenu) {
            LONG smW = (tbH <= (rightX - leftX)) ? tbH : (rightX - leftX);
            pSysMenu->SetRect(leftX, tbY, smW, tbH);
            pSysMenu->ResetDC();
            leftX += smW;
        }
        if (pMinMax) {
            LONG nBtns = SHORT1FROMMR(pMinMax->WndProc(pOwner, MM_QUERYITEMCOUNT, 0, 0));
            LONG gap   = (nBtns > 1) ? (nBtns - 1) : 0L;
            LONG wantW = (nBtns > 0) ? (tbH * nBtns + gap) : (tbH * 2L + 1L);
            LONG mmW   = (wantW <= (rightX - leftX)) ? wantW : (rightX - leftX);
            rightX -= mmW;
            pMinMax->SetRect(rightX, tbY, mmW, tbH);
            pMinMax->ResetDC();
        }
        if (pTitle) {
            LONG tbW = (rightX > leftX) ? (rightX - leftX) : 0L;
            pTitle->SetRect(leftX, tbY, tbW, tbH);
            pTitle->ResetDC();
        }
        curTop = tbY;
    }

    /* Action-bar menu band below title bar */
    if (pMenu) {
        LONG availH = (curTop > inY) ? (curTop - inY) : 0L;
        LONG menuH  = (F_MENUBAR_HEIGHT <= availH) ? F_MENUBAR_HEIGHT : availH;
        LONG menuY  = curTop - menuH;
        pMenu->SetRect(inX, menuY, inCx, menuH);
        pMenu->ResetDC();
        curTop = menuY;
    }

    /* Remaining interior goes to FID_CLIENT */
    if (pClient) {
        LONG oldClientCx = pClient->GetCx();
        LONG oldClientCy = pClient->GetCy();
        LONG newClientCy = (curTop > inY) ? (curTop - inY) : 0L;
        pClient->SetRect(inX, inY, inCx, newClientCy);
        pClient->ResetDC();
        if (oldClientCx != inCx || oldClientCy != newClientCy) {
            pClient->WndProc(pOwner, WM_SIZE,
                             MPFROM2SHORT((USHORT)oldClientCx, (USHORT)oldClientCy),
                             MPFROM2SHORT((USHORT)inCx, (USHORT)newClientCy));
        }
    }
}

/*!
 * @brief Frame (WC_FRAME) window procedure.
 * @param [in] pOwner  Owning registry.
 * @param [in] msg     Message id.
 * @param [in] mp1     First message parameter.
 * @param [in] mp2     Second message parameter.
 * @return Message result (MRESULT).
 * @retval 0  Default processing or unhandled message.
 */
MRESULT Fs_WndFrame::WndProc(Fs_WndList *pOwner, ULONG msg,
                             MPARAM mp1, MPARAM mp2)
{
    int ctx;

    ctx = F_DbgCtxEnterf(F_DBG_SEC_FS_SERVER, F_DBG_LVL_VERBOSE,
                         "[WND] FrameWndProc(hwnd=%lu, msg=0x%lx)",
                         (unsigned long)m_iHwnd, (unsigned long)msg);

    switch (msg) {

    case WM_PAINT: {
        HDC  hdc = EnsureDC();
        LONG bx, by;
        if (hdc == NULLHANDLE) {
            F_DbgCtxExitf(ctx, "0 (no DC)");
            return 0;
        }
        GetFrameBorderSize(m_flStyle, &bx, &by);
        DrawWarp4FrameBorder(hdc, m_cx, m_cy, bx, by, TRUE);
        F_DbgCtxExitf(ctx, "0 (painted %ldx%ld)", (long)m_cx, (long)m_cy);
        return 0;
    }

    case WM_SIZE: {
        FormatFrame(pOwner);
        if (pOwner) pOwner->PostMsg(m_iHwnd, WM_PAINT, 0, 0);
        F_DbgCtxExitf(ctx, "0 (WM_SIZE: %ldx%ld)", (long)m_cx, (long)m_cy);
        return 0;
    }

    case WM_FORMATFRAME:
    case WM_UPDATEFRAME: {
        FormatFrame(pOwner);
        F_DbgCtxExitf(ctx, "0 (WM_FORMATFRAME/WM_UPDATEFRAME)");
        return 0;
    }

    case WM_SYSCOMMAND: {
        USHORT usCmd = SHORT1FROMMP(mp1);
        if (usCmd == SC_CLOSE) {
            MRESULT mres = WndProc(pOwner, WM_CLOSE, 0, 0);
            F_DbgCtxExitf(ctx, "0x%lx (WM_SYSCOMMAND SC_CLOSE)", (unsigned long)mres);
            return mres;
        }
        break;
    }

    case WM_CLOSE: {
        /* Per OS/2 PM (EDM2 WM_CLOSE in Frame Controls):
         * Send WM_CLOSE to FID_CLIENT if it exists, otherwise call DefWindowProc. */
        Fs_Wnd *pClient = pOwner
                        ? pOwner->WindowFromID(m_iHwnd, FID_CLIENT)
                        : NULL;
        if (pClient) {
            MRESULT mres = pClient->WndProc(pOwner, WM_CLOSE, mp1, mp2);
            F_DbgCtxExitf(ctx, "0x%lx (WM_CLOSE -> FID_CLIENT)", (unsigned long)mres);
            return mres;
        }
        break;
    }

    default:
        break;
    }

    {
        MRESULT mres = Fs_Wnd::WndProc(pOwner, msg, mp1, mp2);
        F_DbgCtxExitf(ctx, "0x%lx (default)", (unsigned long)mres);
        return mres;
    }
}
