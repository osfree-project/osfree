/*!
 * @file Fs_wnd.cpp
 * @brief Base Fs_Wnd and Fs_WndList factory/registry implementation.
 */
#include "pmserver.hpp"
#include "Fs_wnd_frame.hpp"
#include "Fs_wnd_titlebar.hpp"
#include "Fs_wnd_button.hpp"
#include "Fs_wnd_static.hpp"
#include "Fs_wnd_entryfield.hpp"
#include "Fs_wnd_menu.hpp"

#include <string.h>

/*! @brief Global server instance defined in pmserver.cpp. */
extern Fs_Server *g_pServer;

/* ======================================================================== */
/*  Fs_Wnd                                                                  */
/* ======================================================================== */

/*!
 * @brief Default constructor for an unused window slot.
 * @return Nothing.
 */
Fs_Wnd::Fs_Wnd()
    : m_bUsed(FALSE), m_iHwnd(0), m_iHab(0), m_hdc(NULL),
      m_x(0), m_y(0), m_cx(0), m_cy(0),
      m_bVisible(FALSE), m_flStyle(0),
      m_iParent(0), m_iOwner(0), m_lZOrder(0), m_atomClass(0), m_ulId(0),
      m_pCtlData(NULL), m_cbCtlData(0),
      m_pPresParams(NULL), m_cbPresParams(0),
      m_bUpdateSet(FALSE), m_pfnwp(NULL)
{
    m_szTitle[0] = '\0';
    m_rclUpdate.xLeft   = 0;
    m_rclUpdate.yBottom = 0;
    m_rclUpdate.xRight  = 0;
    m_rclUpdate.yTop    = 0;
}

/*!
 * @brief Destructor for the window.
 * @return Nothing.
 */
Fs_Wnd::~Fs_Wnd()
{
    Shutdown();
}

/*!
 * @brief Initialize window identity.
 * @param [in] iHwnd  Server-assigned window handle.
 * @param [in] iHab   Owning HAB identifier.
 * @return TRUE on success, FALSE if hwnd is 0.
 * @retval TRUE   Slot initialized.
 * @retval FALSE  hwnd is 0 (reserved for NULLHANDLE).
 */
BOOL Fs_Wnd::Init(ULONG iHwnd, ULONG iHab)
{
    if (iHwnd == 0) return FALSE;

    m_bUsed  = TRUE;
    m_iHwnd  = iHwnd;
    m_iHab   = iHab;
    return TRUE;
}

/*!
 * @brief Release owned HDC and memory blobs.
 */
void Fs_Wnd::Shutdown()
{
    if (m_pCtlData)    { DosFreeMem(m_pCtlData);    m_pCtlData    = NULL; }
    if (m_pPresParams) { DosFreeMem(m_pPresParams); m_pPresParams = NULL; }
    m_cbCtlData    = 0;
    m_cbPresParams = 0;

    if (m_hdc != NULLHANDLE) {
        GreCloseDC(m_hdc);
        m_hdc = NULLHANDLE;
    }

    m_bUsed = FALSE;
    m_iHwnd = 0;
    m_iHab  = 0;
}


/*!
 * @brief Compute the window's bottom-left origin in desktop (device) pels.
 * @param [out] px  Receives X coordinate in desktop pels.
 * @param [out] py  Receives Y coordinate in desktop pels.
 */
void Fs_Wnd::GetScreenOrigin(LONG *px, LONG *py) const
{
    LONG sx = m_x;
    LONG sy = m_y;
    ULONG parent = m_iParent;
    int guard = 0;

    if (g_pServer) {
        Fs_WndList *pWnds = g_pServer->GetWnds();
        while (parent != 0 && guard++ < F_MAX_WINDOWS) {
            Fs_Wnd *pParent = pWnds->Find(parent);
            if (!pParent) break;
            sx += pParent->GetX();
            sy += pParent->GetY();
            parent = pParent->GetParent();
        }
    }
    if (px) *px = sx;
    if (py) *py = sy;
}

/*!
 * @brief Ensure the window has a device context.
 * @return HDC handle, or NULLHANDLE on failure.
 * @retval !NULLHANDLE  DC created or already present.
 * @retval NULLHANDLE   DC creation failed.
 */
HDC Fs_Wnd::EnsureDC()
{
    HDC hdc;
    int ctx;

    ctx = F_DbgCtxEnterf(F_DBG_SEC_FS_SERVER, F_DBG_LVL_VERBOSE,
                         "[WND] EnsureDC(hwnd=%lu)",
                         (unsigned long)m_iHwnd);

    hdc = m_hdc;
    if (hdc != NULLHANDLE) {
        F_DbgCtxExitf(ctx, "HDC=%lu (existing)", (unsigned long)hdc);
        return hdc;
    }

    {
        PSZ pdop[2] = { (PSZ)"DISPLAY", (PSZ)"GRE2SDL" };
        hdc = GreOpenDC(NULLHANDLE, OD_DIRECT, (PSZ)"*", 2,
                        (PDEVOPENDATA)pdop);
    }
    if (hdc == NULLHANDLE || (ULONG)hdc == (ULONG)-1) {
        F_DbgCtxExitf(ctx, "NULLHANDLE (GreOpenDC failed, hdc=0x%lx)",
                      (unsigned long)hdc);
        return NULLHANDLE;
    }

    m_hdc = hdc;

    {
        RECTL rcl;
        LONG  sx, sy;
        GetScreenOrigin(&sx, &sy);
        rcl.xLeft   = 0;
        rcl.yBottom = 0;
        rcl.xRight  = m_cx;
        rcl.yTop    = m_cy;
        GreSetupDC(hdc, 0,
                   sx, sy,
                   &rcl,
                   SETUPDC_VISRGN | SETUPDC_ORIGIN);
    }

    F_DbgCtxExitf(ctx, "HDC=%lu (new)", (unsigned long)hdc);
    return hdc;
}

/*!
 * @brief Re-apply DC origin and clip from the current rectangle.
 */
void Fs_Wnd::ResetDC()
{
    RECTL rcl;
    LONG  sx, sy;

    if (m_hdc == NULLHANDLE) return;

    GetScreenOrigin(&sx, &sy);
    rcl.xLeft   = 0;
    rcl.yBottom = 0;
    rcl.xRight  = m_cx;
    rcl.yTop    = m_cy;
    GreSetupDC(m_hdc, 0,
               sx, sy,
               &rcl,
               SETUPDC_VISRGN | SETUPDC_ORIGIN);
}

/*!
 * @brief Begin a paint cycle for the window.
 * @param [in] hpsIn       Optional PS to reuse, or NULLHANDLE.
 * @param [in] prclBounds  Optional bounding rectangle, or NULL.
 * @return Paint PS handle, or NULLHANDLE on failure.
 * @retval !NULLHANDLE  Paint PS ready for drawing.
 * @retval NULLHANDLE   Paint already owned or PS creation failed.
 */
HPS Fs_Wnd::BeginPaint(HPS hpsIn, const RECTL *prclBounds)
{
    PGPI_PS ps;
    HDC     hdc;
    RECTL   rclWin, rclClip;

    if (m_hpsPaint != NULLHANDLE) return NULLHANDLE;

    rclWin.xLeft   = 0;
    rclWin.yBottom = 0;
    rclWin.xRight  = m_cx;
    rclWin.yTop    = m_cy;

    if (m_bUpdateSet) {
        rclClip = m_rclUpdate;
        /* WinBeginPaint sets the update region to NULL. */
        m_bUpdateSet = FALSE;
    } else {
        /* No pending update: the visible region stays empty. */
        rclClip.xLeft   = 0;
        rclClip.yBottom = 0;
        rclClip.xRight  = 0;
        rclClip.yTop    = 0;
    }

    if (prclBounds) {
        if (prclBounds->xLeft   > rclClip.xLeft)
            rclClip.xLeft   = prclBounds->xLeft;
        if (prclBounds->yBottom > rclClip.yBottom)
            rclClip.yBottom = prclBounds->yBottom;
        if (prclBounds->xRight  < rclClip.xRight)
            rclClip.xRight  = prclBounds->xRight;
        if (prclBounds->yTop    < rclClip.yTop)
            rclClip.yTop    = prclBounds->yTop;
    }

    if (rclClip.xLeft   < rclWin.xLeft)   rclClip.xLeft   = rclWin.xLeft;
    if (rclClip.yBottom < rclWin.yBottom) rclClip.yBottom = rclWin.yBottom;
    if (rclClip.xRight  > rclWin.xRight)  rclClip.xRight  = rclWin.xRight;
    if (rclClip.yTop    > rclWin.yTop)    rclClip.yTop    = rclWin.yTop;
    if (rclClip.xRight <= rclClip.xLeft || rclClip.yTop <= rclClip.yBottom) {
        rclClip.xLeft   = 0;
        rclClip.yBottom = 0;
        rclClip.xRight  = 0;
        rclClip.yTop    = 0;
    }

    if (hpsIn != NULLHANDLE) {
        ps = GpiPsFind(hpsIn);
        if (!ps) return NULLHANDLE;
        m_bPaintOwned = FALSE;
    } else {
        /* DEVIATION FROM OS/2 PM: real PM returns a cached micro PS
         * (GPIT_MICRO) here — no segment store, no retained mode,
         * no SavePS/RestorePS. The minimal server has only Normal PS
         * (GPI_PS has no ulPSType field, see spec3 §A4), so we create
         * a fresh Normal PS and destroy it in WinEndPaint.
         *
         * Consequence: GpiOpenSegment / GpiSetDrawingMode(DM_RETAIN)
         * / GpiBeginElement succeed where they should return
         * GPI_ERROR for a micro PS. Accepted as a known deviation
         * until micro PS support is added.
         *
         * No update-region tracking yet: the whole window is treated
         * as invalid, and rcl = {0, 0, cx, cy}. */
        ps = GpiPsCreate((HAB)m_iHab, NULL, m_hdc,
                         PU_PELS | GPIF_LONG | GPIA_ASSOC);
        if (!ps) return NULLHANDLE;
        m_bPaintOwned = TRUE;
    }

    hdc = (HDC)ps->goca.hdc;
    if (hdc == NULLHANDLE) return NULLHANDLE;

    {
        LONG sx, sy;
        GetScreenOrigin(&sx, &sy);
        GreSetupDC(hdc, 0, sx, sy, &rclClip,
                   SETUPDC_VISRGN | SETUPDC_ORIGIN);
    }

    m_hpsPaint = (hpsIn != NULLHANDLE) ? hpsIn : (HPS)ps;
    return m_hpsPaint;
}

/*!
 * @brief End a paint cycle.
 * @param [in] hps  Paint PS returned by BeginPaint.
 * @return TRUE on success, FALSE if hps does not match.
 * @retval TRUE   Paint cycle ended, PS released.
 * @retval FALSE  hps is NULLHANDLE or does not match the paint PS.
 */
BOOL Fs_Wnd::EndPaint(HPS hps)
{
    PGPI_PS ps;
    HDC     hdc;
    RECTL   rclWin;

    if (hps == NULLHANDLE || hps != m_hpsPaint) return FALSE;

    ps = GpiPsFind(hps);
    if (!ps) {
        m_hpsPaint    = NULLHANDLE;
        m_bPaintOwned = FALSE;
        return FALSE;
    }

    hdc = (HDC)ps->goca.hdc;
    if (hdc != NULLHANDLE) {
        LONG sx, sy;
        GetScreenOrigin(&sx, &sy);
        rclWin.xLeft   = 0;
        rclWin.yBottom = 0;
        rclWin.xRight  = m_cx;
        rclWin.yTop    = m_cy;
        GreSetupDC(hdc, 0, sx, sy, &rclWin,
                   SETUPDC_VISRGN | SETUPDC_ORIGIN);
    }

    if (m_bPaintOwned)
        /* DEVIATION FROM OS/2 PM: real PM releases the cached micro PS
         * back to PMWIN here; the minimal server destroys the Normal PS
         * it created in NWinBeginPaint. See the NWinBeginPaint comment. */
        GpiPsDestroy(hps);

    m_hpsPaint    = NULLHANDLE;
    m_bPaintOwned = FALSE;
    return TRUE;
}

/*!
@brief Add a rectangle to the update region.
@param [in] prcl  Rectangle in window coordinates; NULL means the whole window.
@return TRUE if the region was empty before this call.
@retval TRUE   Region was empty, now contains prcl.
@retval FALSE  Region already had rectangles, prcl merged in.
*/
BOOL Fs_Wnd::AddUpdateRect(const RECTL *prcl)
{
    RECTL rcl;
    BOOL  bWasEmpty;

    if (prcl) {
        rcl = *prcl;
    } else {
        rcl.xLeft   = 0;
        rcl.yBottom = 0;
        rcl.xRight  = m_cx;
        rcl.yTop    = m_cy;
    }

    if (rcl.xRight <= rcl.xLeft || rcl.yTop <= rcl.yBottom)
        return FALSE;

    bWasEmpty = m_bUpdateSet ? FALSE : TRUE;

    if (m_bUpdateSet) {
        if (rcl.xLeft   < m_rclUpdate.xLeft)
            m_rclUpdate.xLeft   = rcl.xLeft;
        if (rcl.yBottom < m_rclUpdate.yBottom)
            m_rclUpdate.yBottom = rcl.yBottom;
        if (rcl.xRight  > m_rclUpdate.xRight)
            m_rclUpdate.xRight  = rcl.xRight;
        if (rcl.yTop    > m_rclUpdate.yTop)
            m_rclUpdate.yTop    = rcl.yTop;
    } else {
        m_rclUpdate  = rcl;
        m_bUpdateSet = TRUE;
    }
    return bWasEmpty;
}

/*!
 * @brief Store the window title text.
 * @param [in] t  NUL-terminated title string.
 */
void Fs_Wnd::SetTitle(const char *t)
{
    if (!t) { m_szTitle[0] = '\0'; return; }
    strncpy(m_szTitle, t, sizeof(m_szTitle) - 1);
    m_szTitle[sizeof(m_szTitle) - 1] = '\0';
}


/*!
 * @brief Replace this window's procedure (WinSubclassWindow).
 * @param [in] pfnwpNew  New procedure, or NULL to revert to the
 *                       class virtual WndProc.
 * @return Previous procedure (NULL if none was set).
 */
PFNWNDPROC Fs_Wnd::SetWndProc(PFNWNDPROC pfnwpNew)
{
    PFNWNDPROC pfnwpOld = m_pfnwp;
    m_pfnwp = pfnwpNew;
    return pfnwpOld;
}
/*!
@brief Window procedure for message dispatch.
@param [in] pOwner  Owning registry.
@param [in] msg     Message identifier.
@param [in] mp1     First message parameter.
@param [in] mp2     Second message parameter.
@return Message result.
@retval 0              Default processing or no result.
@retval MRFROMSHORT    Short result packed in MRESULT.
@retval MRFROMLONG     Long result packed in MRESULT.
*/
MRESULT Fs_Wnd::WndProc(Fs_WndList *pOwner, ULONG msg,
                        MPARAM mp1, MPARAM mp2)
{
    int ctx;

    (void)mp2;

    ctx = F_DbgCtxEnterf(F_DBG_SEC_FS_SERVER, F_DBG_LVL_VERBOSE,
                         "[WND] DefWindowProc(hwnd=%lu, msg=0x%lx)",
                         (unsigned long)m_iHwnd, (unsigned long)msg);

    switch (msg) {

   
    /* https://www.edm2.com/index.php/WM_PAINT
     * The default window procedure issues the WinBeginPaint and
     * WinEndPaint functions, and then sets ulReserved to 0.
     */
    case WM_PAINT: {
        HPS hps = BeginPaint(NULLHANDLE, NULL);
        EndPaint(hps);
        F_DbgCtxExitf(ctx, "0 (WM_PAINT, update region emptied)");
        return 0;
    }

    /* https://www.edm2.com/index.php/WM_CLOSE
     * The default window procedure posts a WM_QUIT message 
     * to the appropriate queue and sets ulReserved to 0. 
     */
    case WM_CLOSE:
        if (pOwner) pOwner->PostQuit(m_iHwnd);
        F_DbgCtxExitf(ctx, "0 (WM_CLOSE -> WM_QUIT)");
        return 0;

    /* https://www.edm2.com/index.php/WM_HITTEST
     * The default window procedure takes no action on this message, other than to set ulresult
     * to HT_ERROR if the window is disabled, or to HT_NORMAL otherwise.
     */
    case WM_HITTEST: {
        USHORT ht = (m_flStyle & WS_DISABLED) ? HT_ERROR : HT_NORMAL;
        F_DbgCtxExitf(ctx, "0x%x (WM_HITTEST)", (unsigned)ht);
        return MRFROMSHORT(ht);
    }

    /* https://www.edm2.com/index.php/WM_QUERYWINDOWPARAMS
     * The default window procedure sets the cchText, cbPresParams, and cbCtlData parameters of
     * the WNDPARAMS data structure identified by the pwndparams to 0, and sets rc to FALSE. 
     */
    case WM_QUERYWINDOWPARAMS: {
        PWNDPARAMS pwp = (PWNDPARAMS)mp1;
        if (pwp) {
            pwp->cchText      = 0;
            pwp->cbPresParams = 0;
            pwp->cbCtlData    = 0;
        }
        F_DbgCtxExitf(ctx, "FALSE (WM_QUERYWINDOWPARAMS, counts zeroed)");
        return MRFROMLONG(FALSE);
    }

    /*+-----------------------------------------------------------------+*\
     *! All following messages mostly for debug purpose. It is possible !*
     *! to turn them off/disable later (or better to control via config !*
    \*+-----------------------------------------------------------------+*/

    /* https://www.edm2.com/index.php/WM_QUIT */
    /* The default window procedure takes no action on this message, other than to set MRESULT to 0. */
    case WM_QUIT:
        F_DbgCtxExitf(ctx, "0 (WM_QUIT)");
        return 0;

    /* https://www.edm2.com/index.php/WM_CREATE
     * The default window procedure takes no action on this message, other than to set rc to FALSE,
     * which is equivalent to continuing the creation of the window. 
     */
    case WM_CREATE:
        F_DbgCtxExitf(ctx, "FALSE (WM_CREATE)");
        return MRFROMLONG(FALSE);

    /* https://www.edm2.com/index.php/WM_ERASEBACKGROUND
     * The default window procedure takes no action on this message, other than to set rc to FALSE. 
     */
    case WM_ERASEBACKGROUND:
        F_DbgCtxExitf(ctx, "FALSE (WM_ERASEBACKGROUND)");
        return MRFROMLONG(FALSE);

    /* https://www.edm2.com/index.php/WM_SETWINDOWPARAMS
     * The default window procedure takes no action on this message, other than to set rc to FALSE. 
     */
    case WM_SETWINDOWPARAMS:
        F_DbgCtxExitf(ctx, "FALSE (WM_SETWINDOWPARAMS)");
        return MRFROMLONG(FALSE);

    /******************* Buttons **************************/

    /* https://www.edm2.com/index.php/BM_CLICK
     * The default window procedure does not expect to receive
     * this message and therefore takes no action on it, other
     * than to set ulReserved to the default value of 0.
     */
    case BM_CLICK:
        F_DbgCtxExitf(ctx, "FALSE (BM_CLICK)");
        return MRFROMLONG(FALSE);

    case WM_SYSCOMMAND: {
        USHORT usCmd = SHORT1FROMMP(mp1);
        if (usCmd == SC_CLOSE) {
            if (pOwner) pOwner->PostMsg(m_iHwnd, WM_CLOSE, 0, 0);
            F_DbgCtxExitf(ctx, "0 (WM_SYSCOMMAND SC_CLOSE -> WM_CLOSE)");
            return 0;
        }
        break;
    }

    default:
        break;
    }

    F_DbgCtxExitf(ctx, "0 (unhandled)");
    return 0;

}

/* ======================================================================== */
/*  Fs_WndList                                                              */
/* ======================================================================== */

/*!
@brief Create the window registry and its OS/2 mutex.
@return Nothing (constructor).
*/
Fs_WndList::Fs_WndList()
    : m_ulNextHwnd(1)
{
    int i;
    for (i = 0; i < F_MAX_WINDOWS; i++)
        m_apWnds[i] = NULL;

    m_hmtx = NULL;
    if (DosCreateMutexSem(NULL, &m_hmtx, 0, FALSE) != 0) {
        F_DbgPrint(F_DBG_SEC_FS_SERVER, F_DBG_LVL_ERROR,
                   "[WNDLIST] ERROR: DosCreateMutexSem failed");
        m_hmtx = NULL;
    }
}

/*!
@brief Delete all remaining windows and close the registry mutex.
@return Nothing (destructor).
*/
Fs_WndList::~Fs_WndList()
{
    int i;
    for (i = 0; i < F_MAX_WINDOWS; i++) {
        if (m_apWnds[i]) {
            delete m_apWnds[i];
            m_apWnds[i] = NULL;
        }
    }
    if (m_hmtx) {
        DosCloseMutexSem(m_hmtx);
        m_hmtx = NULL;
    }
}

/*!
 * @brief Acquire the registry mutex.
 */
void Fs_WndList::Lock()
{
    if (m_hmtx) DosRequestMutexSem(m_hmtx, SEM_INDEFINITE_WAIT);
}

/*!
 * @brief Release the registry mutex.
 */
void Fs_WndList::Unlock()
{
    if (m_hmtx) DosReleaseMutexSem(m_hmtx);
}

/*!
 * @brief Factory helper: instantiate the C++ class matching atomClass.
 *
 * @param [in] atomClass  Window class atom (0 for base Fs_Wnd).
 * @return Newly allocated Fs_Wnd subclass instance, or NULL on OOM.
 */
static Fs_Wnd *CreateWndInstance(ATOM atomClass)
{
    switch (atomClass) {
    case LOUSHORT((ULONG)(const void *)WC_FRAME):      return new Fs_WndFrame();
    case LOUSHORT((ULONG)(const void *)WC_TITLEBAR):   return new Fs_WndTitleBar();
    case LOUSHORT((ULONG)(const void *)WC_BUTTON):     return new Fs_WndButton();
    case LOUSHORT((ULONG)(const void *)WC_STATIC):     return new Fs_WndStatic();
    case LOUSHORT((ULONG)(const void *)WC_ENTRYFIELD): return new Fs_WndEntryField();
    case LOUSHORT((ULONG)(const void *)WC_MENU):       return new Fs_WndMenu();
    default:                                           return new Fs_Wnd();
    }
}

/*!
 * @brief Create a new window in the registry.
 * @param [in] iHab      Owning HAB identifier.
 * @param [in] atomClass Window class atom, or 0 for base class.
 * @param [out] pNewHwnd Receives the new window handle.
 * @return Pointer to the new window, or NULL on failure.
 * @retval !NULL  Window created and registered.
 * @retval NULL   No free slot or registry limit reached.
 */
Fs_Wnd *Fs_WndList::Create(ULONG iHab, ATOM atomClass, ULONG *pNewHwnd)
{
    Fs_Wnd *pWnd  = NULL;
    ULONG   iHwnd = 0;
    int     i, freeSlot = -1, nUsed = 0;

    if (pNewHwnd) *pNewHwnd = 0;

    Lock();
    for (i = 0; i < F_MAX_WINDOWS; i++) {
        if (m_apWnds[i]) nUsed++;
        else if (freeSlot < 0) freeSlot = i;
    }

    if (nUsed >= F_MAX_WINDOWS || freeSlot < 0) {
        Unlock();
        F_DbgPrint(F_DBG_SEC_FS_SERVER, F_DBG_LVL_ERROR,
                   "[WNDLIST] limit reached (%d/%d)", nUsed, F_MAX_WINDOWS);
        return NULL;
    }

    pWnd = CreateWndInstance(atomClass);
    if (!pWnd) {
        Unlock();
        F_DbgPrint(F_DBG_SEC_FS_SERVER, F_DBG_LVL_ERROR,
                   "[WNDLIST] ERROR: out of memory creating atom=0x%04X",
                   (unsigned)atomClass);
        return NULL;
    }

    iHwnd = m_ulNextHwnd++;
    if (iHwnd == 0) iHwnd = m_ulNextHwnd++;

    pWnd->Init(iHwnd, iHab);
    pWnd->SetClassAtom(atomClass);

    m_apWnds[freeSlot] = pWnd;
    if (pNewHwnd) *pNewHwnd = iHwnd;
    Unlock();

    F_DbgPrint(F_DBG_SEC_FS_SERVER, F_DBG_LVL_VERBOSE,
               "[WNDLIST] Create iHab=%lu atom=0x%04X -> hwnd=%lu",
               (unsigned long)iHab, (unsigned)atomClass,
               (unsigned long)iHwnd);
    return pWnd;
}

/*!
 * @brief Find a window by handle.
 * @param [in] iHwnd  Window handle.
 * @return Window pointer, or NULL if not found.
 * @retval !NULL  Window with the given handle.
 * @retval NULL   iHwnd is 0 or no window matches.
 */
Fs_Wnd *Fs_WndList::Find(ULONG iHwnd)
{
    Fs_Wnd *pFound = NULL;
    int     i;

    if (iHwnd == 0) return NULL;

    Lock();
    for (i = 0; i < F_MAX_WINDOWS; i++) {
        if (m_apWnds[i] && m_apWnds[i]->GetHwnd() == iHwnd) {
            pFound = m_apWnds[i];
            break;
        }
    }
    Unlock();
    return pFound;
}

/*!
 * @brief Find a child window by parent and ID.
 * @param [in] hwndParent  Parent window handle.
 * @param [in] id          Child window ID.
 * @return Child window pointer, or NULL if not found.
 * @retval !NULL  Child window with the given parent and ID.
 * @retval NULL   No matching child window.
 */
Fs_Wnd *Fs_WndList::WindowFromID(ULONG hwndParent, ULONG id)
{
    Fs_Wnd *pFound = NULL;
    int     i;

    if (hwndParent == 0) return NULL;

    Lock();
    for (i = 0; i < F_MAX_WINDOWS; i++) {
        if (m_apWnds[i] &&
            m_apWnds[i]->GetParent() == hwndParent &&
            m_apWnds[i]->GetId()     == id) {
            pFound = m_apWnds[i];
            break;
        }
    }
    Unlock();
    return pFound;
}

/*!
 * @brief Destroy a window and remove it from the registry.
 * @param [in] iHwnd  Window handle to destroy.
 * @return TRUE on success, FALSE if the window was not found.
 * @retval TRUE   Window destroyed and slot freed.
 * @retval FALSE  iHwnd is 0 or no window matches.
 */
BOOL Fs_WndList::Destroy(ULONG iHwnd)
{
    Fs_Wnd *pWnd = NULL;
    int     i;

    if (iHwnd == 0) return FALSE;

    Lock();
    for (i = 0; i < F_MAX_WINDOWS; i++) {
        if (m_apWnds[i] && m_apWnds[i]->GetHwnd() == iHwnd) {
            pWnd = m_apWnds[i];
            m_apWnds[i] = NULL;
            break;
        }
    }
    Unlock();

    if (!pWnd) return FALSE;

    /* Remember the rectangle before deletion for expose repaints. */
    LONG x  = pWnd->GetX();
    LONG y  = pWnd->GetY();
    LONG cx = pWnd->GetCx();
    LONG cy = pWnd->GetCy();

    delete pWnd;

    /* Expose underlying windows that were obscured by this one. */
    InvalidateRect(x, y, cx, cy, iHwnd);

    F_DbgPrint(F_DBG_SEC_FS_SERVER, F_DBG_LVL_VERBOSE,
               "[WNDLIST] Destroy hwnd=%lu", (unsigned long)iHwnd);
    return TRUE;
}

/*!
 * @brief Destroy all windows owned by a HAB.
 * @param [in] iHab  HAB identifier.
 * @return Number of windows destroyed.
 * @retval 0   No windows owned by iHab.
 * @retval >0  Count of destroyed windows.
 */
int Fs_WndList::DestroyByHab(ULONG iHab)
{
Fs_Wnd *apToDelete[F_MAX_WINDOWS];
int     n = 0, i;if (iHab == 0) return 0;Lock();
for (i = 0; i < F_MAX_WINDOWS; i++) {
if (m_apWnds[i] && m_apWnds[i]->GetHab() == iHab) {
apToDelete[n++] = m_apWnds[i];
m_apWnds[i] = NULL;
}
}
Unlock();for (i = 0; i < n; i++)
delete apToDelete[i];F_DbgPrint(F_DBG_SEC_FS_SERVER, F_DBG_LVL_VERBOSE,
"[WNDLIST] DestroyByHab iHab=%lu -> %d windows",
(unsigned long)iHab, n);
return n;
}

/*!
 * @brief Count windows owned by a HAB.
 * @param [in] iHab  Owning HAB id.
 * @return Count of matching windows.
 * @retval 0   No windows owned by iHab.
 * @retval >0  Count of windows.
 */
int Fs_WndList::CountByHab(ULONG iHab)
{
int n = 0, i;if (iHab == 0) return 0;Lock();
for (i = 0; i < F_MAX_WINDOWS; i++) {
if (m_apWnds[i] && m_apWnds[i]->GetHab() == iHab)
n++;
}
Unlock();
return n;
}

/*!
 * @brief Count all active windows in the registry.
 * @return Number of used slots.
 * @retval 0   Registry is empty.
 * @retval >0  Count of active windows.
 */
int Fs_WndList::CountActive()
{
int n = 0, i;Lock();
for (i = 0; i < F_MAX_WINDOWS; i++)
if (m_apWnds[i]) n++;
Unlock();
return n;
}

/*!
 * @brief Place a window in the sibling Z-order.
 * @param [in] hwnd              Window to move.
 * @param [in] hwndInsertBehind  HWND_TOP, HWND_BOTTOM, or a sibling.
 */
void Fs_WndList::PlaceWindow(ULONG hwnd, ULONG hwndInsertBehind)
{
int   hwndSlot = -1;
ULONG parent;
int   sibSlot[F_MAX_WINDOWS];
LONG  sibZ[F_MAX_WINDOWS];
int   nSib = 0, pos, i, j, ctx;ctx = F_DbgCtxEnterf(F_DBG_SEC_FS_SERVER, F_DBG_LVL_VERBOSE,
"[WNDLIST] PlaceWindow(hwnd=%lu, behind=%lu)",
(unsigned long)hwnd,
(unsigned long)hwndInsertBehind);if (hwnd == 0) {
F_DbgCtxExitf(ctx, "no-op (hwnd=0)");
return;
}Lock();
for (i = 0; i < F_MAX_WINDOWS; i++) {
if (m_apWnds[i] && m_apWnds[i]->GetHwnd() == hwnd) {
hwndSlot = i;
break;
}
}
if (hwndSlot < 0) {
Unlock();
F_DbgCtxExitf(ctx, "no-op (hwnd not found)");
return;
}
parent = m_apWnds[hwndSlot]->GetParent();for (i = 0; i < F_MAX_WINDOWS; i++) {
if (!m_apWnds[i]) continue;
if (i == hwndSlot) continue;
if (m_apWnds[i]->GetParent() != parent) continue;
sibSlot[nSib] = i;
sibZ[nSib]    = m_apWnds[i]->GetZOrder();
nSib++;
}for (i = 0; i < nSib - 1; i++) {
for (j = 0; j < nSib - 1 - i; j++) {
if (sibZ[j] < sibZ[j + 1]) {
int  ts = sibSlot[j]; sibSlot[j] = sibSlot[j + 1]; sibSlot[j + 1] = ts;
LONG tz = sibZ[j];    sibZ[j]    = sibZ[j + 1];    sibZ[j + 1]    = tz;
}
}
}if (hwndInsertBehind == (ULONG)HWND_TOP) {
pos = 0;
} else if (hwndInsertBehind == (ULONG)HWND_BOTTOM) {
pos = nSib;
} else {
pos = -1;
for (i = 0; i < nSib; i++) {
if (m_apWnds[sibSlot[i]]->GetHwnd() == hwndInsertBehind) {
pos = i + 1;
break;
}
}
if (pos < 0) {
Unlock();
F_DbgCtxExitf(ctx, "no-op (behind=%lu not a sibling)",
(unsigned long)hwndInsertBehind);
return;
}
}for (i = 0; i < pos; i++)
m_apWnds[sibSlot[i]]->SetZOrder((LONG)(nSib + 1 - i));
m_apWnds[hwndSlot]->SetZOrder((LONG)(nSib + 1 - pos));
for (i = pos; i < nSib; i++)
m_apWnds[sibSlot[i]]->SetZOrder((LONG)(nSib - i));Unlock();
F_DbgCtxExitf(ctx, "pos=%d of %d sibling(s)", pos, nSib);
}
/*!
 * @brief Destroy hwnd and all descendants (children before parent).
 * @param [in] hwnd  Window handle.
 */
void Fs_WndList::DestroyTree(ULONG hwnd)
{
ULONG stack[F_MAX_WINDOWS];
ULONG toDestroy[F_MAX_WINDOWS];
int   nStack = 0, nDestroy = 0, i, ctx;ctx = F_DbgCtxEnterf(F_DBG_SEC_FS_SERVER, F_DBG_LVL_VERBOSE,
"[WNDLIST] DestroyTree(hwnd=%lu)",
(unsigned long)hwnd);if (hwnd == 0) {
F_DbgCtxExitf(ctx, "no-op (hwnd=0)");
return;
}Lock();
stack[nStack++] = hwnd;
while (nStack > 0) {
ULONG cur = stack[--nStack];
if (nDestroy < F_MAX_WINDOWS)
toDestroy[nDestroy++] = cur;
for (i = 0; i < F_MAX_WINDOWS; i++) {
if (m_apWnds[i] &&
m_apWnds[i]->GetParent() == cur &&
nStack < F_MAX_WINDOWS) {
stack[nStack++] = m_apWnds[i]->GetHwnd();
}
}
}
Unlock();for (i = nDestroy - 1; i >= 0; i--)
Destroy(toDestroy[i]);F_DbgCtxExitf(ctx, "%d window(s) destroyed", nDestroy);
}

/*!
 * @brief Dispatch a message to a window.
 * @param [in] hwnd  Target window handle.
 * @param [in] msg   Message identifier.
 * @param [in] mp1   First message parameter.
 * @param [in] mp2   Second message parameter.
 * @return Message result from the window procedure.
 * @retval 0   Window not found or default processing.
 */
MRESULT Fs_WndList::DispatchMsg(HWND hwnd, ULONG msg, MPARAM mp1, MPARAM mp2)
{
    Fs_Wnd *pWnd;
    MRESULT mres;
    int     ctx;

    ctx = F_DbgCtxEnterf(F_DBG_SEC_FS_SERVER, F_DBG_LVL_VERBOSE,
            "[WNDLIST] DispatchMsg(hwnd=%lu, msg=0x%lx)",
            (unsigned long)hwnd, (unsigned long)msg);pWnd = Find((ULONG)hwnd);

    if (!pWnd) {
        F_DbgCtxExitf(ctx, "0 (hwnd not found)");
        return 0;
    }

    PFNWNDPROC pfnwp = pWnd->GetWndProc();
    if (pfnwp != NULL)
        mres = pfnwp(pWnd, this, msg, mp1, mp2);
    else
        mres = pWnd->WndProc(this, msg, mp1, mp2);

    F_DbgCtxExitf(ctx, "0x%lx (atom=0x%04X)",
            (unsigned long)mres, (unsigned)pWnd->GetClassAtom());
    return mres;
}

/*! @brief Global server instance defined in pmserver.cpp. */
extern Fs_Server *g_pServer;

/*!
 * @brief Post a message to a window's queue.
 * @param [in] hwnd  Target window handle.
 * @param [in] msg   Message identifier.
 * @param [in] mp1   First message parameter.
 * @param [in] mp2   Second message parameter.
 * @return TRUE on success, FALSE if the window or queue was not found.
 * @retval TRUE   Message posted to the queue.
 * @retval FALSE  Window not found, no queue, or queue full.
 */
BOOL Fs_WndList::PostMsg(ULONG hwnd, ULONG msg, MPARAM mp1, MPARAM mp2)
{
    Fs_Wnd   *pWnd = Find(hwnd);
    ULONG     iHab;
    Fs_Hab   *pHab;
    Fs_Queue *pQ;
    QMSG      qmsg;

    if (!pWnd || !g_pServer) return FALSE;

    iHab = pWnd->GetHab();
    if (iHab == 0) return FALSE;

    pHab = g_pServer->GetHabs()->FindByIHab(iHab);
    pQ   = pHab ? pHab->GetQueue() : NULL;
    if (!pQ) return FALSE;

    memset(&qmsg, 0, sizeof(qmsg));
    qmsg.hwnd = (HWND)hwnd;
    qmsg.msg  = msg;
    qmsg.mp1  = mp1;
    qmsg.mp2  = mp2;

    return pQ->Add(&qmsg);
}

/*!
 * @brief Post WM_QUIT to the queue of the HAB that owns iHwnd.
 * @param [in] iHwnd  Window whose owning HAB queue receives WM_QUIT.
 * @return TRUE if the message was queued, FALSE otherwise.
 * @retval TRUE   WM_QUIT queued.
 * @retval FALSE  Window not found, HAB is 0, or no queue.
 */
BOOL Fs_WndList::PostQuit(ULONG iHwnd)
{
    Fs_Wnd   *pWnd;
    Fs_Hab   *pHab;
    Fs_Queue *pQ;
    QMSG      qmsg;
    ULONG     iHab;

    pWnd = Find(iHwnd);
    if (!pWnd || !g_pServer) return FALSE;

    iHab = pWnd->GetHab();
    if (iHab == 0) return FALSE;

    pHab = g_pServer->GetHabs()->FindByIHab(iHab);
    pQ   = pHab ? pHab->GetQueue() : NULL;
    if (!pQ) return FALSE;

    memset(&qmsg, 0, sizeof(qmsg));
    qmsg.hwnd = NULLHANDLE;
    qmsg.msg  = WM_QUIT;

    return pQ->Add(&qmsg);
}

/*!
@brief Post WM_PAINT to all visible windows intersecting a region.
@param [in] x           Left edge of the invalidated region.
@param [in] y           Bottom edge of the invalidated region.
@param [in] cx          Width of the invalidated region.
@param [in] cy          Height of the invalidated region.
@param [in] hwndExclude Window to skip (0 to skip none).
*/
void Fs_WndList::InvalidateRect(LONG x, LONG y, LONG cx, LONG cy,
                                ULONG hwndExclude)
{
    int i;
    LONG rx, ry, rcx, rcy;
    LONG ix0, iy0, ix1, iy1;

    if (cx <= 0 || cy <= 0) return;

    Lock();
    for (i = 0; i < F_MAX_WINDOWS; i++) {
        Fs_Wnd *pWnd = m_apWnds[i];
        if (!pWnd) continue;
        if (pWnd->GetHwnd() == hwndExclude) continue;
        if (!pWnd->IsVisible()) continue;

        pWnd->GetScreenOrigin(&rx, &ry);
        rcx = pWnd->GetCx();
        rcy = pWnd->GetCy();
        if (rcx <= 0 || rcy <= 0) continue;

        /* Compute intersection of the two rectangles. */
        ix0 = (rx > x) ? rx : x;
        iy0 = (ry > y) ? ry : y;
        ix1 = ((rx + rcx) < (x + cx)) ? (rx + rcx) : (x + cx);
        iy1 = ((ry + rcy) < (y + cy)) ? (ry + rcy) : (y + cy);

        if (ix1 > ix0 && iy1 > iy0) {
            /* Rectangles intersect: schedule a repaint. */
            if (pWnd->AddUpdateRect(NULL))
                PostMsg(pWnd->GetHwnd(), WM_PAINT, 0, 0);
        }
    }
    Unlock();
}

/*!
 * @brief Set the window visibility state.
 * @param [in] hwnd      Window handle.
 * @param [in] bVisible  TRUE to show, FALSE to hide.
 * @return TRUE if the state changed, FALSE if already in that state.
 * @retval TRUE   Visibility changed.
 * @retval FALSE  Window not found or already in requested state.
 */
BOOL Fs_WndList::SetWindowVisible(ULONG hwnd, BOOL bVisible)
{
    Fs_Wnd *pWnd;
    LONG x, y, cx, cy;
    BOOL bWasVisible;

    pWnd = Find(hwnd);
    if (!pWnd) return FALSE;

    bWasVisible = pWnd->IsVisible();
    if (bWasVisible == bVisible) return TRUE;

    if (bVisible) {
        /* Showing: mark visible and repaint self (it paints on top). */
        pWnd->SetVisible(TRUE);
        PostMsg(hwnd, WM_PAINT, 0, 0);
    } else {
        /* Hiding: remember the rectangle, hide, then expose underlying. */
        x  = pWnd->GetX();
        y  = pWnd->GetY();
        cx = pWnd->GetCx();
        cy = pWnd->GetCy();
        pWnd->SetVisible(FALSE);
        InvalidateRect(x, y, cx, cy, hwnd);
    }
    return TRUE;
}

/*!
@brief Invalidate a rectangle for repaint.
@param [in] hwnd      Target window handle.
@param [in] prcl      Rectangle to invalidate, or NULL for the whole window.
@param [in] bErase    TRUE to erase the background.
@return TRUE if the rectangle was added to the update region.
@retval TRUE   Rectangle invalidated.
@retval FALSE  Invalid rectangle or window not visible.
*/
BOOL Fs_WndList::InvalidateRect(ULONG hwnd, const RECTL *prcl, BOOL bErase)
{
    Fs_Wnd *pWnd;
    BOOL    bWasEmpty;

    (void)bErase;

    pWnd = Find(hwnd);
    if (!pWnd) return FALSE;

    bWasEmpty = pWnd->AddUpdateRect(prcl);
    if (bWasEmpty)
        PostMsg(hwnd, WM_PAINT, 0, 0);
    return TRUE;
}

/*!
 * @brief Find a window by its paint PS handle.
 * @param [in] hps  Paint PS handle.
 * @return Window pointer, or NULL if not found.
 * @retval !NULL  Window with the given paint PS.
 * @retval NULL   hps is NULLHANDLE or no window matches.
 */
Fs_Wnd *Fs_WndList::FindByPaintPS(HPS hps)
{
    Fs_Wnd *pFound = NULL;
    int     i;

    if (hps == NULLHANDLE) return NULL;

    Lock();
    for (i = 0; i < F_MAX_WINDOWS; i++) {
        if (m_apWnds[i] && m_apWnds[i]->GetPaintPS() == hps) {
            pFound = m_apWnds[i];
            break;
        }
    }
    Unlock();
    return pFound;
}

/*!
 * @brief Test whether hwndChild is a strict descendant of hwndAncestor.
 * @param [in] hwndChild     Candidate child window handle.
 * @param [in] hwndAncestor  Candidate ancestor window handle.
 * @return TRUE if hwndAncestor appears in the parent chain of hwndChild.
 * @retval TRUE   hwndAncestor found in the parent chain.
 * @retval FALSE  Either handle is 0, hwndChild == hwndAncestor,
 *                the chain is broken, or ancestor not found.
 */
BOOL Fs_WndList::IsDescendant(ULONG hwndChild, ULONG hwndAncestor)
{
    Fs_Wnd *pWnd;
    ULONG   hwndParent;
    int     guard = 0;

    if (hwndChild == 0 || hwndAncestor == 0) return FALSE;
    if (hwndChild == hwndAncestor) return FALSE;

    pWnd = Find(hwndChild);
    if (!pWnd) return FALSE;
    hwndParent = pWnd->GetParent();
    while (hwndParent != 0 && guard++ < F_MAX_WINDOWS) {
        if (hwndParent == hwndAncestor) return TRUE;
        pWnd = Find(hwndParent);
        if (!pWnd) return FALSE;
        hwndParent = pWnd->GetParent();
    }
    return FALSE;
}


/*!
 * @brief Re-apply DC origin and clip for hwnd and all its descendants.
 * @param [in] hwnd  Root window handle.
 */
void Fs_WndList::ResetTreeDC(ULONG hwnd)
{
    ULONG stack[F_MAX_WINDOWS];
    int   nStack = 0, i;

    if (hwnd == 0) return;
    stack[nStack++] = hwnd;
    while (nStack > 0) {
        ULONG cur = stack[--nStack];
        Fs_Wnd *pCur = Find(cur);
        if (pCur) pCur->ResetDC();
        for (i = 0; i < F_MAX_WINDOWS; i++) {
            if (m_apWnds[i] &&
                m_apWnds[i]->GetParent() == cur &&
                nStack < F_MAX_WINDOWS) {
                stack[nStack++] = m_apWnds[i]->GetHwnd();
            }
        }
    }
}

/*!
 * @brief Invalidate hwnd and all visible descendants top-down (parent before children).
 * @param [in] hwnd  Root window handle.
 */
void Fs_WndList::InvalidateTree(ULONG hwnd)
{
    ULONG queue[F_MAX_WINDOWS];
    int   head = 0, tail = 0, i;

    if (hwnd == 0) return;
    queue[tail++] = hwnd;
    while (head < tail) {
        ULONG cur = queue[head++];
        Fs_Wnd *pCur = Find(cur);
        if (!pCur || !pCur->IsVisible())
            continue;
        if (pCur->GetCx() > 0 && pCur->GetCy() > 0) {
            InvalidateRect(cur, NULL, TRUE);
        }
        for (i = 0; i < F_MAX_WINDOWS; i++) {
            if (m_apWnds[i] &&
                m_apWnds[i]->GetParent() == cur &&
                m_apWnds[i]->IsVisible() &&
                tail < F_MAX_WINDOWS) {
                queue[tail++] = m_apWnds[i]->GetHwnd();
            }
        }
    }
}
