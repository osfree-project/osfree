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
#define F_TITLEBAR_HEIGHT 20L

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
        HDC hdc = EnsureDC();
        if (hdc == NULLHANDLE) {
            F_DbgCtxExitf(ctx, "0 (no DC)");
            return 0;
        }
        SrvFrameWindow(hdc, m_cx, m_cy, SYSCLR_WINDOWFRAME);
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
        MRESULT mres = Fs_Wnd::WndProc(pOwner, msg, mp1, mp2);
        F_DbgCtxExitf(ctx, "0x%lx (default)", (unsigned long)mres);
        return mres;
    }
}
