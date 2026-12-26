/*!
 * @file Fs_wnd_static.cpp
 * @brief WC_STATIC window procedure implementation.
 */
#include "pmserver.hpp"
#include "Fs_wnd_static.hpp"
#include "Fs_gpi.hpp"

/*!
 * @brief Construct a WC_STATIC window.
 * @return Nothing (constructor).
 */
Fs_WndStatic::Fs_WndStatic()
    : m_hGraphic(0)
{
}

/*!
 * @brief Destroy a WC_STATIC window.
 * @return Nothing (destructor).
 */
Fs_WndStatic::~Fs_WndStatic()
{
}

/*!
 * @brief Helper: fill rectangle with a 50% halftone dither pattern.
 * @param [in] hdc     Device context.
 * @param [in] cx      Width in pels.
 * @param [in] cy      Height in pels.
 * @param [in] lColor  Foreground colour.
 */
static void SrvHalftoneFill(HDC hdc, LONG cx, LONG cy, LONG lColor)
{
    LONG x, y;
    SrvSetColor(hdc, lColor);
    for (y = 0; y < cy; y++) {
        for (x = (y & 1); x < cx; x += 2) {
            SrvDrawLine(hdc, x, y, x, y);
        }
    }
}

/*!
 * @brief Static control (WC_STATIC) window procedure.
 * @param [in] pOwner  Owning registry.
 * @param [in] msg     Message id.
 * @param [in] mp1     First message parameter.
 * @param [in] mp2     Second message parameter.
 * @return Message result (MRESULT).
 * @retval 0                  Default processing (WM_PAINT, WM_HITTEST transparent).
 * @retval MRFROMLONG(hOld)   SM_SETHANDLE returns previous handle.
 * @retval MRFROMLONG(hGraphic) SM_QUERYHANDLE returns current handle.
 * @retval MRFROMSHORT(HT_TRANSPARENT) WM_HITTEST for static controls.
 * @retval mres               Result from base Fs_Wnd::WndProc for unhandled messages.
 */
MRESULT Fs_WndStatic::WndProc(Fs_WndList *pOwner, ULONG msg,
                              MPARAM mp1, MPARAM mp2)
{
    int   ctx;
    ULONG staticType = m_flStyle & 0x000FL;

    ctx = F_DbgCtxEnterf(F_DBG_SEC_FS_SERVER, F_DBG_LVL_VERBOSE,
                         "[WND] StaticWndProc(hwnd=%lu, msg=0x%lx, type=0x%lx)",
                         (unsigned long)m_iHwnd, (unsigned long)msg,
                         (unsigned long)staticType);

    switch (msg) {

    case WM_PAINT: {
        HDC  hdc;
        LONG cx, cy;

        hdc = EnsureDC();
        if (hdc == NULLHANDLE) {
            F_DbgCtxExitf(ctx, "0 (no DC)");
            return 0;
        }
        cx = m_cx;
        cy = m_cy;

        switch (staticType) {

        case SS_FGNDRECT:
            SrvFillWindow(hdc, cx, cy, SYSCLR_WINDOWFRAME);
            break;

        case SS_BKGNDRECT:
            SrvFillWindow(hdc, cx, cy, SYSCLR_WINDOW);
            break;

        case SS_HALFTONERECT:
            SrvFillWindow(hdc, cx, cy, SYSCLR_DIALOGBACKGROUND);
            SrvHalftoneFill(hdc, cx, cy, SYSCLR_WINDOWFRAME);
            break;

        case SS_FGNDFRAME:
            SrvFrameWindow(hdc, cx, cy, SYSCLR_WINDOWFRAME);
            break;

        case SS_HALFTONEFRAME: {
            LONG x, y;
            SrvSetColor(hdc, SYSCLR_WINDOWFRAME);
            for (x = 0; x < cx; x += 2) {
                SrvDrawLine(hdc, x, 0, x, 0);
                if (cy > 1) SrvDrawLine(hdc, x, cy - 1, x, cy - 1);
            }
            for (y = 0; y < cy; y += 2) {
                SrvDrawLine(hdc, 0, y, 0, y);
                if (cx > 1) SrvDrawLine(hdc, cx - 1, y, cx - 1, y);
            }
            break;
        }

        case SS_GROUPBOX: {
            /* Etched 3D group box (top edge inset by 6 pels for caption) */
            LONG topY = (cy > 8) ? (cy - 6) : (cy - 1);
            if (cx > 3 && topY > 2) {
                /* Outer dark groove */
                SrvSetColor(hdc, SYSCLR_BUTTONDARK);
                SrvDrawLine(hdc, 0, 1, 0, topY);
                SrvDrawLine(hdc, 0, topY, cx - 2, topY);
                SrvDrawLine(hdc, 0, 1, cx - 2, 1);
                SrvDrawLine(hdc, cx - 2, 1, cx - 2, topY);

                /* Inner light highlight (shifted +1 X, -1 Y) */
                SrvSetColor(hdc, SYSCLR_BUTTONLIGHT);
                SrvDrawLine(hdc, 1, 2, 1, topY - 1);
                SrvDrawLine(hdc, 1, topY - 1, cx - 3, topY - 1);
                SrvDrawLine(hdc, 0, 0, cx - 1, 0);
                SrvDrawLine(hdc, cx - 1, 0, cx - 1, topY);
            }
            break;
        }

        case SS_ICON:
        case SS_BITMAP:
        case SS_SYSICON:
            /* Placeholder frame until bitmap/icon blitting is wired */
            SrvFillWindow(hdc, cx, cy, SYSCLR_DIALOGBACKGROUND);
            if (cx > 2 && cy > 2)
                SrvFrameWindow(hdc, cx, cy, SYSCLR_BUTTONDARK);
            break;

        case SS_TEXT:
        default:
            /* Fill text label background (glyph rendering follows font path) */
            SrvFillWindow(hdc, cx, cy, SYSCLR_DIALOGBACKGROUND);
            break;
        }

        F_DbgCtxExitf(ctx, "0 (painted static %ldx%ld, style=0x%lx)",
                      (long)cx, (long)cy, (unsigned long)staticType);
        return 0;
    }

    case SM_SETHANDLE: {
        ULONG hOld = m_hGraphic;
        m_hGraphic = LONGFROMMP(mp1);
        if (hOld != m_hGraphic && pOwner)
            pOwner->PostMsg(m_iHwnd, WM_PAINT, 0, 0);
        F_DbgCtxExitf(ctx, "0x%lx (SM_SETHANDLE -> 0x%lx)",
                      (unsigned long)hOld, (unsigned long)m_hGraphic);
        return MRFROMLONG(hOld);
    }

    case SM_QUERYHANDLE:
        F_DbgCtxExitf(ctx, "0x%lx (SM_QUERYHANDLE)", (unsigned long)m_hGraphic);
        return MRFROMLONG(m_hGraphic);

    case WM_HITTEST:
        /* Static controls are transparent to mouse hit-testing in OS/2 PM */
        F_DbgCtxExitf(ctx, "HT_TRANSPARENT");
        return MRFROMSHORT(HT_TRANSPARENT);

    default:
        break;
    }

    {
        MRESULT mres = Fs_Wnd::WndProc(pOwner, msg, mp1, mp2);
        F_DbgCtxExitf(ctx, "0x%lx (default)", (unsigned long)mres);
        return mres;
    }
}
