/*!
 * @file Fs_dc.cpp
 */

#include "gre.hpp"
#include "Fs_dc.hpp"
#include <string.h>

/*!
 * @brief Construct an unused DC slot.
 * @return Nothing.
 * @retval (void)  No return value.
 */
Fs_Dc::Fs_Dc()
    : m_bUsed(FALSE), m_iHdc(0), m_iHwnd(0), m_iHab(0),
      m_pTarget(NULL), m_width(0), m_height(0), m_bpp(0), m_color(0),
      m_pClipRgn(NULL), m_pVisibleRgn(NULL),
      m_lComplexity(RGN_NULL), m_fDirty(FALSE),
      m_pSaveStack(NULL), m_ulSaveCount(0), m_ulSaveAlloc(0)
{
    m_curPos.x = m_curPos.y = 0;
    m_pInstance = NULL;
    m_rclDevice.xLeft = m_rclDevice.xRight = 0;
    m_rclDevice.yBottom = m_rclDevice.yTop = 0;
}

/*!
 * @brief Destroy and Shutdown if still used.
 * @return Nothing.
 * @retval (void)  No return value.
 */
Fs_Dc::~Fs_Dc()
{
    if (m_bUsed) Shutdown();
}

/*!
 * @brief Install a fresh DC into this slot.
 * @param [in] iHdc     Server-assigned HDC.
 * @param [in] iHwnd    Owning window id.
 * @param [in] iHab     Owning HAB id.
 * @param [in] pTarget  Target pixel buffer.
 * @param [in] width    Buffer width.
 * @param [in] height   Buffer height.
 * @param [in] bpp      Bytes per pixel.
 * @return Success indicator.
 * @retval TRUE   Populated.
 * @retval FALSE  Slot already used or iHdc == 0.
 */
BOOL Fs_Dc::Init(ULONG iHdc, ULONG iHwnd, ULONG iHab,
                 PBYTE pTarget, LONG width, LONG height, LONG bpp)
{
    if (m_bUsed)   return FALSE;
    if (iHdc == 0) return FALSE;

    m_bUsed  = TRUE;
    m_iHdc   = iHdc;
    m_iHwnd  = iHwnd;
    m_iHab   = iHab;
    m_pTarget = pTarget;
    m_width  = width;
    m_height = height;
    m_bpp    = bpp;
    m_color  = 0;
    m_curPos.x = m_curPos.y = 0;

    m_pClipRgn    = NULL;
    m_pVisibleRgn = NULL;
    m_dcRgn.Clear();
    m_rclDevice.xLeft   = 0;
    m_rclDevice.yBottom = 0;
    m_rclDevice.xRight  = width;
    m_rclDevice.yTop    = height;
    m_lComplexity = RGN_RECT;
    m_fDirty      = FALSE;

    m_Path.SetHdc(iHdc);
    m_Path.Init();
    m_Xform.Init();
    m_Area.Init();
    m_Area.SetPath(&m_Path);
    m_Arc.Init();
    m_Arc.SetPath(&m_Path);
    m_Line.Init();
    m_Line.SetPath(&m_Path); m_Line.SetHdc(iHdc);
    m_polygon.Init();
    m_polygon.SetPath(&m_Path);
    m_polygon.SetHdc(iHdc);
    m_Palette.Init();

    m_pSaveStack  = NULL;
    m_ulSaveCount = 0;
    m_ulSaveAlloc = 0;

    RecalcDCRegion();
    return TRUE;
}

/*!
 * @brief Release the slot and free clip regions.
 *
 * @par EDM2 Reference
 * GreCloseDC: "deletes any visible regions and clip regions selected into
 * the DC."
 */
void Fs_Dc::Shutdown()
{
    if (m_pClipRgn) {
        m_pClipRgn->SetClipSelected(FALSE);
        delete m_pClipRgn;
        m_pClipRgn = NULL;
    }
    if (m_pVisibleRgn) {
        delete m_pVisibleRgn;
        m_pVisibleRgn = NULL;
    }
    for (ULONG i = 0; i < m_ulSaveCount; i++)
        if (m_pSaveStack[i].pClipRgn) delete m_pSaveStack[i].pClipRgn;
    if (m_pSaveStack) { DosFreeMem((PVOID)m_pSaveStack); m_pSaveStack = NULL; }
    m_ulSaveCount = m_ulSaveAlloc = 0;
    m_dcRgn.Clear();

    m_Path.Shutdown();
    m_Xform.Shutdown();
    m_Area.Shutdown();
    m_Arc.Shutdown();
    m_Line.Shutdown();
    m_Palette.Shutdown();

    m_bUsed = FALSE;
    m_iHdc  = 0;
    m_iHwnd = 0;
    m_iHab  = 0;
    m_pTarget = NULL;
    m_width = m_height = m_bpp = 0;
    m_color = 0;
    m_curPos.x = m_curPos.y = 0;
    m_rclDevice.xLeft = m_rclDevice.xRight = 0;
    m_rclDevice.yBottom = m_rclDevice.yTop = 0;
    m_lComplexity = RGN_NULL;
    m_fDirty = FALSE;
    m_pInstance = NULL;
}

/*!
 * @brief Detach the clip region without destroying it.
 * @return Previously selected region.
 * @retval NULL     None was selected.
 * @retval non-NULL Caller takes ownership.
 */
Fs_Region *Fs_Dc::ReleaseClipRgn()
{
    Fs_Region *p = m_pClipRgn;
    m_pClipRgn = NULL;
    return p;
}

/*!
 * @brief Recompute DC region = device ∩ visible ∩ clip.
 */
void Fs_Dc::RecalcDCRegion()
{
    m_dcRgn.Clear();
    m_dcRgn.AddRect(m_rclDevice);
    if (m_pVisibleRgn) m_dcRgn.IntersectRegion(*m_pVisibleRgn);
    if (m_pClipRgn)    m_dcRgn.IntersectRegion(*m_pClipRgn);
    RECTL b;
    m_lComplexity = m_dcRgn.UpdateBounds(b);
}

/*!
 * @brief DC region bounding rectangle and complexity.
 * @param [out] out  Receives bounding rectangle.
 * @return Complexity code.
 * @retval RGN_NULL / RGN_RECT / RGN_COMPLEX.
 */
LONG Fs_Dc::GetClipBox(RECTL &out) const
{
    return m_dcRgn.UpdateBounds(out);
}

/*!
 * @brief Enumerate DC region rectangles.
 * @param [in]     prclBound  Bounding filter (NULL = all).
 * @param [in,out] pControl   RGNRECT.
 * @param [out]    parclRect  Output buffer (NULL = count only).
 * @return Success indicator.
 * @retval TRUE   Completed.
 * @retval FALSE  pControl is NULL.
 */
BOOL Fs_Dc::EnumClipRects(const RECTL *prclBound, PRGNRECT pControl,
                          PRECTL parclRect) const
{
    return m_dcRgn.EnumRects(prclBound, pControl, parclRect);
}

/*!
 * @brief Point visibility test.
 * @param [in] pt  Point.
 * @return Visibility code.
 * @retval PVIS_VISIBLE / PVIS_INVISIBLE.
 */
LONG Fs_Dc::PtVisible(const POINTL &pt) const
{
    return m_dcRgn.Contains(pt) ? PVIS_VISIBLE : PVIS_INVISIBLE;
}

/*!
 * @brief Rectangle visibility test.
 * @param [in] rc  Rectangle.
 * @return Visibility code.
 * @retval RVIS_VISIBLE    Rectangle is fully visible.
 * @retval RVIS_PARTIAL    Rectangle is partially visible.
 * @retval RVIS_INVISIBLE  Rectangle is fully invisible.
 */
LONG Fs_Dc::RectVisible(const RECTL &rc) const
{
    RECTL nr = rc;
    Fs_Region::NormalizeRect(nr);
    Fs_Region orig;
    orig.AddRect(nr);
    Fs_Region rem = orig;
    rem.SubtractRegion(m_dcRgn);

    if (rem.IsEmpty()) return RVIS_VISIBLE;
    if (rem.Count() == orig.Count() &&
        memcmp(rem.Data(), orig.Data(), rem.Count() * sizeof(RECTL)) == 0)
        return RVIS_INVISIBLE;
    return RVIS_PARTIAL;
}

/*!
 * @brief Offset the clip region.
 * @param [in] dx  X delta.
 * @param [in] dy  Y delta.
 * @return Complexity of the new DC region.
 * @retval RGN_NULL / RGN_RECT / RGN_COMPLEX.
 */
LONG Fs_Dc::OffsetClipRegion(LONG dx, LONG dy)
{
    if (m_pClipRgn) m_pClipRgn->Offset(dx, dy);
    RecalcDCRegion();
    RECTL b;
    return m_dcRgn.UpdateBounds(b);
}

/*!
 * @brief Select a clip region.
 * @param [in]  pNew   New clip region (NULL = clear).
 * @param [out] ppOld  Receives previous region (caller owns) when non-NULL;
 *                     otherwise old is deleted.
 * @return Complexity of the new DC region.
 * @retval RGN_NULL / RGN_RECT / RGN_COMPLEX.
 */
LONG Fs_Dc::SelectClipRegion(Fs_Region *pNew, Fs_Region **ppOld)
{
    if (m_pClipRgn) {
        m_pClipRgn->SetClipSelected(FALSE);
        if (ppOld) *ppOld = m_pClipRgn;
        else       delete m_pClipRgn;
    } else if (ppOld) {
        *ppOld = NULL;
    }
    m_pClipRgn = pNew;
    if (m_pClipRgn) m_pClipRgn->SetClipSelected(TRUE);
    RecalcDCRegion();
    RECTL b;
    return m_dcRgn.UpdateBounds(b);
}

/*!
 * @brief Intersect the clip region with a rectangle.
 * @param [in] rc  Rectangle.
 * @return Complexity of the new DC region.
 * @retval RGN_NULL / RGN_RECT / RGN_COMPLEX.
 */
LONG Fs_Dc::IntersectClipRectangle(const RECTL &rc)
{
    RECTL nr = rc;
    Fs_Region::NormalizeRect(nr);
    if (!m_pClipRgn) {
        m_pClipRgn = new Fs_Region(nr);
        if (m_pClipRgn) m_pClipRgn->SetClipSelected(TRUE);
    } else {
        m_pClipRgn->IntersectRect(nr);
    }
    RecalcDCRegion();
    RECTL b;
    return m_dcRgn.UpdateBounds(b);
}

/*!
 * @brief Exclude a rectangle from the clip region.
 * @param [in] rc  Rectangle.
 * @return Complexity of the new DC region.
 * @retval RGN_NULL / RGN_RECT / RGN_COMPLEX.
 */
LONG Fs_Dc::ExcludeClipRectangle(const RECTL &rc)
{
    RECTL nr = rc;
    Fs_Region::NormalizeRect(nr);
    if (!m_pClipRgn) {
        m_pClipRgn = new Fs_Region(m_rclDevice);
        if (m_pClipRgn) m_pClipRgn->SetClipSelected(TRUE);
    }
    if (m_pClipRgn) m_pClipRgn->SubtractRect(nr);
    RecalcDCRegion();
    RECTL b;
    return m_dcRgn.UpdateBounds(b);
}

/*!
 * @brief Intersect DC region with a device rectangle.
 * @param [in] rc  Rectangle.
 * @return Complexity of the new DC region.
 * @retval RGN_NULL / RGN_RECT / RGN_COMPLEX.
 */
LONG Fs_Dc::SetXformRect(const RECTL &rc)
{
    return IntersectClipRectangle(rc);
}

/*!
 * @brief Copy visible / clip / DC region into destination.
 * @param [in] dst        Destination (cleared first).
 * @param [in] flOptions  COPYCRGN_* selector.
 * @return Complexity of the DC region.
 * @retval RGN_ERROR                          Unknown flOptions.
 * @retval RGN_NULL / RGN_RECT / RGN_COMPLEX  DC complexity.
 */
LONG Fs_Dc::CopyClipRegion(Fs_Region &dst, ULONG flOptions) const
{
    const Fs_Region *pSrc = NULL;
    switch (flOptions) {
    case COPYCRGN_ALLINTERSECT:
    case COPYCRGN_CLIPRGN:
        pSrc = &m_dcRgn;
        break;
    case COPYCRGN_VISRGN:
        pSrc = m_pVisibleRgn;
        break;
    default:
        return RGN_ERROR;
    }
    dst.Clear();
    if (pSrc) dst.AddRegion(*pSrc);
    RECTL b;
    return m_dcRgn.UpdateBounds(b);
}

/*!
 * @brief Initialize DC region from visible region and origin.
 * @param [in] pVis        New visible region (ownership transferred).
 * @param [in] xOrg        DC origin X (screen coordinates).
 * @param [in] yOrg        DC origin Y (screen coordinates).
 * @param [in] prclBounds  Device bounds (may be NULL).
 * @param [in] flOptions   SETUPDC_* flags.
 * @return TRUE.
 * @retval TRUE  Always.
 *
 * @par EDM2 Reference
 * GreSetupDC — see header.
 */
BOOL Fs_Dc::SetupDC(Fs_Region *pVis, LONG xOrg, LONG yOrg,
                    const RECTL *prclBounds, ULONG flOptions)
{
    if (flOptions & SETUPDC_VISRGN) {
        if (m_pVisibleRgn && m_pVisibleRgn != pVis) delete m_pVisibleRgn;
        m_pVisibleRgn = pVis;
    }

    if (flOptions & SETUPDC_ORIGIN) {
        if (prclBounds) {
            m_rclDevice.xLeft   = prclBounds->xLeft   + xOrg;
            m_rclDevice.yBottom = prclBounds->yBottom + yOrg;
            m_rclDevice.xRight  = prclBounds->xRight  + xOrg;
            m_rclDevice.yTop    = prclBounds->yTop    + yOrg;
        }
        /* Per EDM2: visible region coordinates are screen-based; the engine
         * adjusts the origin and passes device-space bounds.  Translate the
         * visible region by the same offset to keep the two in sync. */
        if (m_pVisibleRgn) m_pVisibleRgn->Offset(xOrg, yOrg);
    }

    if (flOptions & SETUPDC_CLEANDC) m_fDirty = FALSE;

    RecalcDCRegion();
    return TRUE;
}

/*!
 * @brief Select or reset the clip path.
 * @param [in] idPath     Path id (0 = clear; 1 = merge current path).
 * @param [in] flOptions  SCP_AND / SCP_RESET.
 * @return Success indicator.
 * @retval TRUE   Applied.
 * @retval FALSE  idPath not 0 or 1, or path→region conversion failed.
 *
 * @par EDM2 Reference
 * GreSelectClipPath — see header.
 */
BOOL Fs_Dc::SelectClipPath(ULONG idPath, ULONG flOptions)
{
    if (idPath == 0) {
        if (m_pClipRgn) {
            m_pClipRgn->SetClipSelected(FALSE);
            delete m_pClipRgn;
            m_pClipRgn = NULL;
        }
        RecalcDCRegion();
        return TRUE;
    }

    if (idPath != 1) return FALSE;

    Fs_Region pathRgn;
    if (!m_Path.ToRegion(pathRgn)) return FALSE;

    if (flOptions & SCP_AND) {
        if (!m_pClipRgn) {
            m_pClipRgn = new Fs_Region();
            m_pClipRgn->SetClipSelected(TRUE);
        }
        m_pClipRgn->IntersectRegion(pathRgn);
    } else {
        if (m_pClipRgn) {
            m_pClipRgn->SetClipSelected(FALSE);
            delete m_pClipRgn;
        }
        m_pClipRgn = new Fs_Region(pathRgn);
        m_pClipRgn->SetClipSelected(TRUE);
    }

    /* Path is consumed once selected as clip. */
    m_Path.EndPath(0);
    RecalcDCRegion();
    return TRUE;
}

/*!
 * @brief Merge a path-derived region into the clip region.
 * @param [in] pPath  Path-derived region.
 * @return Success indicator.
 * @retval TRUE   Merged.
 * @retval FALSE  pPath is NULL or allocation failure.
 */
BOOL Fs_Dc::SelectPathRegion(Fs_Region *pPath)
{
    if (!pPath) return FALSE;
    if (!m_pClipRgn) {
        m_pClipRgn = new Fs_Region();
        if (!m_pClipRgn) return FALSE;
        m_pClipRgn->SetClipSelected(TRUE);
    }
    m_pClipRgn->AddRegion(*pPath);
    RecalcDCRegion();
    return TRUE;
}

/*!
 * @brief Notify that a new bitmap was selected into the DC.
 * @return TRUE.
 * @retval TRUE  Always.
 */
BOOL Fs_Dc::RegionSelectBitmap()
{
    if (m_pVisibleRgn) {
        delete m_pVisibleRgn;
        m_pVisibleRgn = NULL;
    }
    m_dcRgn.Clear();
    m_rclDevice.xLeft = m_rclDevice.xRight = 0;
    m_rclDevice.yBottom = m_rclDevice.yTop = 0;
    return TRUE;
}

/*!
 * @brief Notify a clip-change event.
 * @param [in] idClipPath  NCC_CLEANDC clears the dirty flag.
 */
void Fs_Dc::NotifyClipChange(ULONG idClipPath)
{
    if (idClipPath == NCC_CLEANDC) m_fDirty = FALSE;
}

/*!
 * @brief Push current clip state onto the save stack.
 * @return Success indicator.
 * @retval TRUE   Pushed.
 * @retval FALSE  DosAllocMem failure.
 */
BOOL Fs_Dc::SaveRegionState()
{
    if (m_ulSaveCount >= m_ulSaveAlloc) {
        ULONG cNew = m_ulSaveAlloc ? m_ulSaveAlloc * 2 : 4;
        PVOID pv = NULL;
        if (DosAllocMem(&pv, cNew * sizeof(SaveState),
                        PAG_READ | PAG_WRITE | PAG_COMMIT) != 0) return FALSE;
        if (m_pSaveStack)
            memcpy(pv, m_pSaveStack, m_ulSaveCount * sizeof(SaveState));
        if (m_pSaveStack) DosFreeMem((PVOID)m_pSaveStack);
        m_pSaveStack  = (SaveState *)pv;
        m_ulSaveAlloc = cNew;
    }

    SaveState &s = m_pSaveStack[m_ulSaveCount];
    s.pClipRgn    = m_pClipRgn ? m_pClipRgn->Clone() : NULL;
    s.rclDevice   = m_rclDevice;
    s.lComplexity = m_lComplexity;
    s.fDirty      = m_fDirty;
    m_ulSaveCount++;
    return TRUE;
}

/*!
 * @brief Restore clip state from a save level.
 * @param [in] cSaveLevel  -1/0/1 = reset; N>=2 = restore level N.
 * @return Success indicator.
 * @retval TRUE   Restored.
 * @retval FALSE  Level out of range.
 */
BOOL Fs_Dc::RestoreRegionState(LONG cSaveLevel)
{
    if (cSaveLevel <= 0 || cSaveLevel == 1) return InitRegionState();

    ULONG targetIdx = (ULONG)cSaveLevel - 2;
    if (targetIdx >= m_ulSaveCount) return FALSE;

    Fs_Region *pRestored  = m_pSaveStack[targetIdx].pClipRgn;
    RECTL      rDev       = m_pSaveStack[targetIdx].rclDevice;
    LONG       lC         = m_pSaveStack[targetIdx].lComplexity;
    BOOL       f          = m_pSaveStack[targetIdx].fDirty;
    m_pSaveStack[targetIdx].pClipRgn = NULL;

    for (ULONG i = targetIdx + 1; i < m_ulSaveCount; i++)
        if (m_pSaveStack[i].pClipRgn) delete m_pSaveStack[i].pClipRgn;
    m_ulSaveCount = targetIdx + 1;

    if (m_pClipRgn) {
        m_pClipRgn->SetClipSelected(FALSE);
        delete m_pClipRgn;
    }
    m_pClipRgn = pRestored;
    if (m_pClipRgn) m_pClipRgn->SetClipSelected(TRUE);

    m_rclDevice   = rDev;
    m_lComplexity = lC;
    m_fDirty      = f;

    RecalcDCRegion();
    return TRUE;
}

/*!
 * @brief Reset clip state to post-OpenDC initial.
 * @return TRUE.
 * @retval TRUE  Always.
 */
BOOL Fs_Dc::InitRegionState()
{
    if (m_pClipRgn) {
        m_pClipRgn->SetClipSelected(FALSE);
        delete m_pClipRgn;
        m_pClipRgn = NULL;
    }
    if (m_pVisibleRgn) {
        delete m_pVisibleRgn;
        m_pVisibleRgn = NULL;
    }
    for (ULONG i = 0; i < m_ulSaveCount; i++)
        if (m_pSaveStack[i].pClipRgn) delete m_pSaveStack[i].pClipRgn;
    m_ulSaveCount = 0;

    m_rclDevice.xLeft   = 0;
    m_rclDevice.yBottom = 0;
    m_rclDevice.xRight  = m_width;
    m_rclDevice.yTop    = m_height;
    m_fDirty = FALSE;

    RecalcDCRegion();
    return TRUE;
}

/* ==================================================================== */
/*  Fs_DcList                                                           */
/* ==================================================================== */

/*!
 * @brief Create the DC registry and its mutex.
 * @return Nothing (constructor).
 * @retval (void)  No return value.
 */
Fs_DcList::Fs_DcList() : m_ulNextHdc(1)
{
    m_hmtx = NULL;
    if (DosCreateMutexSem(NULL, &m_hmtx, 0, FALSE) != 0) {
        F_DbgPrint(F_DBG_SEC_FS_SERVER, F_DBG_LVL_ERROR,
                   "[DCLIST] ERROR: DosCreateMutexSem failed");
        m_hmtx = NULL;
    }
}

/*!
 * @brief Close the registry mutex.
 * @return Nothing (destructor).
 * @retval (void)  No return value.
 */
Fs_DcList::~Fs_DcList()
{
    if (m_hmtx) { DosCloseMutexSem(m_hmtx); m_hmtx = NULL; }
}

/*!
 * @brief Acquire the registry mutex.
 */
void Fs_DcList::Lock()
{ if (m_hmtx) DosRequestMutexSem(m_hmtx, SEM_INDEFINITE_WAIT); }

/*!
 * @brief Release the registry mutex.
 */
void Fs_DcList::Unlock()
{ if (m_hmtx) DosReleaseMutexSem(m_hmtx); }

/*!
 * @brief Allocate a new DC slot.
 * @param [in]  iHwnd     Owning window id.
 * @param [in]  iHab      Owning HAB id.
 * @param [in]  pTarget   Target pixel buffer.
 * @param [in]  width     Buffer width.
 * @param [in]  height    Buffer height.
 * @param [in]  bpp       Bytes per pixel.
 * @param [out] pNewHdc   Receives the new HDC.
 * @return Slot pointer.
 * @retval NULL     Table full.
 * @retval non-NULL Allocated DC.
 */
Fs_Dc *Fs_DcList::Create(ULONG iHwnd, ULONG iHab,
                         PBYTE pTarget, LONG width, LONG height, LONG bpp,
                         HDC *pNewHdc)
{
    Fs_Dc *pFound = NULL;
    ULONG  iHdc = 0;
    int    i, nUsed = 0;

    if (pNewHdc) *pNewHdc = 0;
    Lock();
    for (i = 0; i < F_MAX_DCS; i++) if (m_aDcs[i].IsUsed()) nUsed++;
    if (nUsed >= F_MAX_DCS) {
        Unlock();
        F_DbgPrint(F_DBG_SEC_FS_SERVER, F_DBG_LVL_ERROR,
                   "[DCLIST] limit reached (%d/%d)", nUsed, F_MAX_DCS);
        return NULL;
    }
    for (i = 0; i < F_MAX_DCS; i++) {
        if (m_aDcs[i].IsUsed()) continue;
        iHdc = m_ulNextHdc++;
        if (iHdc == 0) iHdc = m_ulNextHdc++;
        if (m_aDcs[i].Init(iHdc, iHwnd, iHab, pTarget, width, height, bpp)) {
            pFound = &m_aDcs[i];
            if (pNewHdc) *pNewHdc = (HDC)iHdc;
            break;
        }
    }
    Unlock();
    if (!pFound) {
        F_DbgPrint(F_DBG_SEC_FS_SERVER, F_DBG_LVL_ERROR,
                   "[DCLIST] ERROR: table full (%d slots)", F_MAX_DCS);
        return NULL;
    }
    F_DbgPrint(F_DBG_SEC_FS_SERVER, F_DBG_LVL_VERBOSE,
               "[DCLIST] Create hwnd=%lu iHab=%lu -> hdc=%lu",
               (unsigned long)iHwnd, (unsigned long)iHab, (unsigned long)iHdc);
    return pFound;
}

/*!
 * @brief Find a DC by HDC.
 * @param [in] hdc  HDC value.
 * @return Slot pointer.
 * @retval NULL     Not found.
 * @retval non-NULL Matching slot.
 */
Fs_Dc *Fs_DcList::Find(HDC hdc)
{
    Fs_Dc *pFound = NULL;
    int    i;
    ULONG  iHdc = (ULONG)hdc;
    if (iHdc == 0) return NULL;
    Lock();
    for (i = 0; i < F_MAX_DCS; i++) {
        if (m_aDcs[i].IsUsed() && m_aDcs[i].GetHdc() == iHdc) {
            pFound = &m_aDcs[i];
            break;
        }
    }
    Unlock();
    return pFound;
}

/*!
 * @brief Destroy one DC slot.
 * @param [in] hdc  HDC value.
 * @return Success indicator.
 * @retval TRUE   Slot freed.
 * @retval FALSE  No such DC.
 */
BOOL Fs_DcList::Destroy(HDC hdc)
{
    Fs_Dc *pDc = NULL;
    int    i;
    ULONG  iHdc = (ULONG)hdc;
    if (iHdc == 0) return FALSE;
    Lock();
    for (i = 0; i < F_MAX_DCS; i++) {
        if (m_aDcs[i].IsUsed() && m_aDcs[i].GetHdc() == iHdc) {
            pDc = &m_aDcs[i];
            pDc->Shutdown();
            break;
        }
    }
    Unlock();
    if (!pDc) return FALSE;
    F_DbgPrint(F_DBG_SEC_FS_SERVER, F_DBG_LVL_VERBOSE,
               "[DCLIST] Destroy hdc=%lu", (unsigned long)iHdc);
    return TRUE;
}

/*!
 * @brief Destroy all DCs owned by a given HAB.
 * @param [in] iHab  Owning HAB id.
 * @return Count of freed slots.
 * @retval 0    No DCs owned by iHab, or iHab == 0.
 * @retval >0   Count.
 */
int Fs_DcList::DestroyByHab(ULONG iHab)
{
    int n = 0, i;
    if (iHab == 0) return 0;
    Lock();
    for (i = 0; i < F_MAX_DCS; i++) {
        if (m_aDcs[i].IsUsed() && m_aDcs[i].GetHab() == iHab) {
            m_aDcs[i].Shutdown();
            n++;
        }
    }
    Unlock();
    F_DbgPrint(F_DBG_SEC_FS_SERVER, F_DBG_LVL_VERBOSE,
               "[DCLIST] DestroyByHab iHab=%lu -> %d DCs",
               (unsigned long)iHab, n);
    return n;
}

/*!
 * @brief Count DCs owned by a given HAB.
 * @param [in] iHab  Owning HAB id.
 * @return Count.
 * @retval 0    No DCs, or iHab == 0.
 * @retval >0   Count.
 */
int Fs_DcList::CountByHab(ULONG iHab)
{
    int n = 0, i;
    if (iHab == 0) return 0;
    Lock();
    for (i = 0; i < F_MAX_DCS; i++)
        if (m_aDcs[i].IsUsed() && m_aDcs[i].GetHab() == iHab) n++;
    Unlock();
    return n;
}

/*!
 * @brief Count active DCs.
 * @return Count.
 * @retval >=0  Number of used slots.
 */
int Fs_DcList::CountActive()
{
    int n = 0, i;
    Lock();
    for (i = 0; i < F_MAX_DCS; i++) if (m_aDcs[i].IsUsed()) n++;
    Unlock();
    return n;
}



/*!
 * @brief Default GreSetupDC implementation in GRE.
 *
 * If the presentation driver does not override slot 0x81 in
 * FillLogicalDeviceBlock, GRE simulates the operation through the
 * mandatory driver hooks GreDeviceSetDCOrigin (0x40BB) and
 * GreNotifyClipChange (0x40A4). If the driver does override the slot,
 * this function is never invoked.
 *
 * @param [in] hdc         Device context handle.
 * @param [in] hrgnVis     Visible region handle (not used; region
 *                         support is a separate step).
 * @param [in] xOrg        DC origin X.
 * @param [in] yOrg        DC origin Y.
 * @param [in] prclBounds  Visible bounds rectangle (may be NULL).
 * @param [in] flFlags     SETUPDC_* flags.
 * @param [in] pInstance   Driver instance (passed by Gre32Entry8).
 * @param [in] fnCode      NGreSetupDC (0x4081).
 * @return GPI_OK on success, GPI_ERROR otherwise.
 * @retval GPI_OK    All requested suboperations succeeded.
 * @retval GPI_ERROR At least one mandatory Gre hook returned failure.
 */
#if 0
ULONG __cdecl SetupDC(HDC hdc, HRGN hrgnVis,
                                    ULONG xOrg, ULONG yOrg,
                                    const RECTL * prclBounds, ULONG flFlags,
                                    ULONG pInstance, ULONG fnCode)
{
    int  ctx = F_DbgCtxEnterf(F_DBG_SEC_GRE, F_DBG_LVL_VERBOSE,
                              "[GRE] GreSetupDC(hdc=%lu, fl=0x%lx, fn=0x%lx)",
                              (unsigned long)hdc, (unsigned long)flFlags,
                              (unsigned long)fnCode);

    Fs_Dc *pDc = g_greDcs.Find(hdc);
    (void)pInstance;

    if (!pDc) return (ULONG)GPI_ERROR;

    BOOL ok = pDc->SetupDC(Fs_Region::FromHandle(hrgnVis), xOrg, yOrg,
                           prclBounds, flFlags);

    if (flFlags & SETUPDC_ORIGIN) {
        POINTL ptl;
        ptl.x = (LONG)xOrg;
        ptl.y = (LONG)yOrg;
        if (!GreDeviceSetDCOrigin((HDC)hdc, &ptl))
            ok = FALSE;
    }

    if (flFlags & SETUPDC_VISRGN) {
        RECTL rcl;
        /* GreSetupDC receives prclBounds in device coordinates;
         * GreNotifyClipChange expects screen coordinates.
         * Convert device -> screen by adding the DC origin. */
        if (prclBounds) {
            PRECTL p = (PRECTL)prclBounds;
            rcl.xLeft   = p->xLeft   + (LONG)xOrg;
            rcl.yBottom = p->yBottom + (LONG)yOrg;
            rcl.xRight  = p->xRight  + (LONG)xOrg;
            rcl.yTop    = p->yTop    + (LONG)yOrg;
        } else {
            rcl.xLeft   = 0;
            rcl.yBottom = 0;
            rcl.xRight  = 0;
            rcl.yTop    = 0;
        }
        if (!GreNotifyClipChange((HDC)hdc, &rcl, 1, 0))
            ok = FALSE;
    }

    F_DbgCtxExitf(ctx, "%d", ok ? 1 : 0);
    return ok ? (ULONG)GPI_OK : (ULONG)GPI_ERROR;
}
#endif

/*!
 * @brief GRE-side default implementation of GreNotifyClipChange.
 *
 * This is the "default dispatch table" entry that a presentation
 * driver is expected to save (in FillLogicalDeviceBlock) and
 * re-dispatch to after its own processing, per OS/2 PM Ref Vol. 2
 * ("On completion, the handling routine must re-dispatch this call
 * to the graphics engine using the pointer supplied in the default
 * dispatch table").
 *
 * The minimal GRE keeps no DC-side clip state: the driver is
 * responsible for caching the rectangles.  The default entry
 * therefore only accepts the notification and reports success, which
 * matches the documented contract for drivers that do not cache
 * clip rectangles ("should return TRUE, if there are no errors").
 *
 * @param [in] hdc        Device context handle.
 * @param [in] prclBound  Bounding rectangle of the new clip region
 *                        in screen coordinates.
 * @param [in] cRect      Number of rectangles in the new clip region.
 * @param [in] idClipPath Current ClipPath ID.
 * @param [in] pInstance  Per-DC instance data (driver-owned).
 * @param [in] fnCode     NGreNotifyClipChange.
 * @return GPI_OK unconditionally.
 * @retval GPI_OK Notification accepted.
 */

ULONG __cdecl NotifyClipChange(HDC hdc, ULONG prclBound,
                                             ULONG cRect, ULONG idClipPath,
                                             ULONG pInstance, ULONG fnCode)
{
    int ctx = F_DbgCtxEnterf(F_DBG_SEC_GRE, F_DBG_LVL_VERBOSE,
                             "[GRE] GreNotifyClipChange(hdc=%lu, "
                             "cRect=%lu, idClipPath=%lu, fn=0x%lx)",
                             (unsigned long)hdc, (unsigned long)cRect,
                             (unsigned long)idClipPath,
                             (unsigned long)fnCode);
    (void)prclBound; (void)pInstance;
    F_DbgCtxExitf(ctx, "GPI_OK");
    return (ULONG)GPI_OK;
}

/*!
 * @brief Forward a FillLogicalDeviceBlock request to the loaded
 *        presentation driver.
 *
 * @param [in]  ulVersion      GRE version in BCD, passed to the driver
 *                             as flParams.Version.
 * @param [in]  cTableSize     Number of entries in the dispatch table,
 *                             passed as flParams.TableSize.
 * @param [out] pusFlags       Receives the logical-device flags written
 *                             by the driver.
 * @param [in]  pDispatchTable Driver dispatch table to be filled by the
 *                             driver; PFN array of size cTableSize.
 *
 * @return Driver return code.
 * @retval 0         Driver accepted FillLogicalDeviceBlock.
 * @retval non-zero  Error returned by the driver.
 *
 * @note Wraps g_pfnEnable(EN_FILL_LDB, ...).  The pDispatchTable
 *       argument is passed by pointer so that the driver can fill
 *       the caller's table in place.  Called by LoadGre2Sdl once, on
 *       the first NGreOpenDC.
 */
LONG FillLogicalDeviceBlock(ULONG ulVersion, USHORT cTableSize, PUSHORT pusFlags, PFN *pDispatchTable)
{    
    FLParamsLst  flParams;
    FLReturnsLst flReturns;

    flParams.Version   = ulVersion;
    flParams.TableSize = cTableSize;

    flReturns.Flags   = pusFlags;
    flReturns.DispTab = pDispatchTable;

    return g_pfnEnable(EN_FILL_LDB, &flParams, &flReturns);
}

/*!
 * @brief Load GRE2SDL.DLL and initialize the driver dispatch table.
 *
 * @return Success indicator.
 * @retval TRUE   Driver loaded and mandatory slots verified.
 * @retval FALSE  Loading failed or mandatory slots missing.
 *
 * @note Idempotent: if g_bDriverLoaded is TRUE, returns TRUE
 *       immediately.  On first call performs:
 *       - DosLoadModule("GRE2SDL.DLL")
 *       - DosQueryProcAddr(ordinal 200) -> g_pfnEnable
 *       - snapshot g_tblDriver into g_tblDriverBefore
 *       - FillLogicalDeviceBlock with GRE version 0x0210 and table
 *         size MAXTABLEENTRIES
 *       - check g_mandatorySlots and g_mandatoryDisplaySlots
 *       - set g_bDriverLoaded = TRUE
 *       On any failure, the module handle is freed and g_pfnEnable
 *       is reset to NULL so a subsequent attempt can retry.
 */
static BOOL LoadGre2Sdl(void)
{
    CHAR         szError[256];
    APIRET       rc;
    USHORT       fsDeviceFlags = 0;
    ULONG        drvRc;
    int          i;
    int          nBad;

    if (g_bDriverLoaded) return TRUE;

    memset(szError, 0, sizeof(szError));

    rc = DosLoadModule(szError, sizeof(szError), "GRE2SDL", &g_hmodGre2Sdl);
    if (rc != 0) {
        F_DbgPrint(F_DBG_SEC_GRE, F_DBG_LVL_ERROR,
                   "[GRE] DosLoadModule(GRE2SDL) failed rc=%lu (%s)",
                   (unsigned long)rc, szError);
        return FALSE;
    }

    rc = DosQueryProcAddr(g_hmodGre2Sdl, 200, NULL, (PFN *)&g_pfnEnable);
    if (rc != 0 || g_pfnEnable == NULL) {
        F_DbgPrint(F_DBG_SEC_GRE, F_DBG_LVL_ERROR,
                   "[GRE] GRE2SDL: ordinal 200 not found, rc=%lu",
                   (unsigned long)rc);
        DosFreeModule(g_hmodGre2Sdl);
        g_hmodGre2Sdl = 0;
        return FALSE;
    }

    memcpy(g_tblDriverBefore, g_tblDriver.pfnTblEntry, sizeof(g_tblDriver));

    drvRc = FillLogicalDeviceBlock(0x00000210, MAXTABLEENTRIES, &fsDeviceFlags, g_tblDriver.pfnTblEntry);

    if (drvRc != 0) {
        F_DbgPrint(F_DBG_SEC_GRE, F_DBG_LVL_ERROR,
                   "[GRE] GRE2SDL: FillLogicalDeviceBlock failed rc=%lu",
                   (unsigned long)drvRc);
        DosFreeModule(g_hmodGre2Sdl);
        g_hmodGre2Sdl = 0;
        g_pfnEnable   = NULL;
        return FALSE;
    }

    nBad = 0;
    for (i = 0; i < MandatoryCount(); i++) {
        ULONG fc = MandatorySlot(i);
        if (g_tblDriver.pfnTblEntry[fc & 0xFF] == g_tblDriverBefore[fc & 0xFF]) {
            F_DbgPrint(F_DBG_SEC_GRE, F_DBG_LVL_ERROR,
                       "[GRE] GRE2SDL: mandatory NGre 0x%04lx(%s) not hooked by driver",
                       (unsigned long)fc, GreFuncName(fc));
            nBad++;
        }
    }

   /* GRE2SDL is a display driver, so the display-mandatory slots
     * also apply.  If this mini-server ever loads a non-display
     * driver, guard this loop with the appropriate device-type flag
     * from fsDeviceFlags. */
    for (i = 0; i < MandatoryDisplayCount(); i++) {
        ULONG fc = MandatoryDisplaySlot(i);
        if (g_tblDriver.pfnTblEntry[fc & 0xFF] == g_tblDriverBefore[fc & 0xFF]) {
            F_DbgPrint(F_DBG_SEC_GRE, F_DBG_LVL_ERROR,
                       "[GRE] GRE2SDL: display-mandatory NGre 0x%04lx(%s) "
                       "not hooked by driver",
                       (unsigned long)fc, GreFuncName(fc));
            nBad++;
        }
    }


    if (nBad > 0) {
        F_DbgPrint(F_DBG_SEC_GRE, F_DBG_LVL_ERROR,
                   "[GRE] GRE2SDL: %d mandatory slot(s) missing, "
                   "rejecting driver", nBad);
        DosFreeModule(g_hmodGre2Sdl);
        g_hmodGre2Sdl = 0;
        g_pfnEnable   = NULL;
        return FALSE;
    }

    F_DbgPrint(F_DBG_SEC_GRE, F_DBG_LVL_INFO,
               "[GRE] GRE2SDL loaded, flags=0x%04x, %d driver hooks",
               (unsigned)fsDeviceFlags, HookedCount());

    g_bDriverLoaded = TRUE;
    return TRUE;
}

/*!
 * @brief Create a new DC slot and enable it in the presentation driver.
 *
 * @param [in] iHab    Owning HAB id.
 * @param [in] ulType  DC type (OD_QUEUED, OD_DIRECT, OD_INFO,
 *                     OD_MEMORY).
 *
 * @return New HDC, or (ULONG)-1 on failure.
 * @retval non-zero  New HDC value.
 * @retval (ULONG)-1 Error.
 *
 * @note Allocates the slot through g_greDcs.Create with a fixed
 *       640x480x32 buffer (TODO: query the driver or display for
 *       real dimensions), then calls EnableDeviceContext
 *       (EN_ENABLE_CTX) and CompleteOpenDC (EN_COMPLETE_OPENDC).
 *       If EnableDeviceContext fails, the slot is destroyed and
 *       (ULONG)-1 is returned.
 */
static HDC NewDc(ULONG iHab, ULONG ulType)
{
    HDC      newHdc = (HDC)0;
    Fs_Dc    *pDc;
    DENPARAMS den;
    PVOID     pInstance;

    if (!g_pfnEnable) return (HDC)0;

    pDc = g_greDcs.Create(0, iHab, NULL, 640, 480, 32, &newHdc);
    if (!pDc) return (HDC)0;

    den.ulStateInfo = 0;
    den.ulType      = ulType;
    den.ulHDC       = (ULONG)newHdc;

    pInstance = (PVOID)g_pfnEnable(EN_ENABLE_CTX, &den, NULL);
    if (pInstance == (PVOID)-1) {
        F_DbgPrint(F_DBG_SEC_GRE, F_DBG_LVL_ERROR,
                   "[GRE] NewDc: EnableDeviceContext failed");
        g_greDcs.Destroy(newHdc);
        return (HDC)0;
    }

    g_pfnEnable(EN_COMPLETE_OPENDC, (PVOID)newHdc, pInstance);
    pDc->SetInstance(pInstance);
    return newHdc;
}

/*!
 * @brief GreOpenDC - create an output device context (DC).
 *
 * @param [in] hdcComp    Device context handle. When ulType is OD_MEMORY,
 *                        the new DC is compatible with bitmaps that are
 *                        used with this device context. If this is NULL,
 *                        compatibility with the display is assumed.
 * @param [in] lType      Type of DC being opened:
 *                        - OD_QUEUED: DC for a hardcopy device for which
 *                          output is to be queued by the spooler
 *                        - OD_DIRECT: DC for a device for which output is
 *                          not to be queued by the spooler
 *                        - OD_INFO: similar to OD_DIRECT except that it is
 *                          only used to retrieve information such as font
 *                          metrics. Drawing can be done to a presentation
 *                          space associated with such a DC but no output
 *                          medium is updated
 *                        - OD_MEMORY: the new DC is a memory DC used to
 *                          contain a bitmap. The hdc parameter identifies
 *                          the device with which the bitmap is to be
 *                          compatible
 * @param [in] pszToken   This parameter is ignored by the graphics engine.
 * @param [in] lCount     Number of elements in the data structure.
 * @param [in] pdop       Pointer to a DEVOPENDATA structure:
 *                        - pszLogAddress: pointer to logical address
 *                          (e.g., LPT1Q)
 *                        - pszDriverName: pointer to presentation driver
 *                          name (e.g., LASERJET)
 *                        - pdriv: pointer to a DRIVDATA structure
 *                        - pszDataType: pointer to data type of queued file
 *                        - pszComment: pointer to description of the file
 *                        - pszQueueProcName: pointer to queue processor name
 *                        - pszQueueProcParams: pointer to queue processor
 *                          parameters
 *                        - pszSpoolerParams: pointer to spooler parameters
 *                        - pszNetworkParams: pointer to networking parameters
 * @param [in] pInstance  Pointer to instance data.
 * @param [in] fnCode     High-order WORD=flags; low-order
 *                        WORD=NGreOpenDC.
 *
 * @return Handle of the new device context (HDC), or DEV_ERROR if an error
 *         occurs.
 * @retval HDC        Handle to the newly created device context.
 * @retval DEV_ERROR  Error occurred during DC creation.
 *
 * @par EDM2 Reference
 * GreOpenDC (https://www.edm2.com/index.php/GreOpenDC):
 * "GreOpenDC creates an output device context (DC)."
 * "The new device context inherits the current code page of the process
 * that created it."
 *
 * @par Support
 * | Simulated | Hooked | Chained |
 * |-----------|--------|---------|
 * |    No     |   No   |   No    |
 *
 * @par Possible Errors
 * When an error is detected, the graphics engine calls WinSetErrorInfo to
 * post the condition. Reasons for failure of this function include:
 * - PMERR_BASE_ERROR
 * - PMERR_BITMAP_IS_SELECTED
 * - PMERR_COORDINATE_OVERFLOW
 * - PMERR_DEV_FUNC_NOT_INSTALLED
 * - PMERR_EXCEEDS_MAX_SEG_LENGTH
 * - PMERR_HBITMAP_BUSY
 * - PMERR_HDC_BUSY
 * - PMERR_HUGE_FONTS_NOT_SUPPORTED
 * - PMERR_INSUFFICIENT_MEMORY
 * - PMERR_INV_BACKGROUND_COL_ATTR
 * - PMERR_INV_BACKGROUND_MIX_ATTR
 * - PMERR_INV_BITMAP_DIMENSION
 * - PMERR_INV_CHAR_DIRECTION_ATTR
 * - PMERR_INV_CHAR_MODE_ATTR
 * - PMERR_INV_CODEPAGE
 * - PMERR_INV_COLOR_ATTR
 * - PMERR_INV_COORD_SPACE
 * - PMERR_INV_COORDINATE
 * - PMERR_INV_DC_DATA
 * - PMERR_INV_DC_TYPE
 * - PMERR_INV_DRIVER_NAME
 * - PMERR_INV_HBITMAP
 * - PMERR_INV_HDC
 * - PMERR_INV_HRGN
 * - PMERR_INV_ID
 * - PMERR_INV_IN_AREA
 * - PMERR_INV_IN_PATH
 * - PMERR_INV_INFO_TABLE
 * - PMERR_INV_LENGTH_OR_COUNT
 * - PMERR_INV_LINE_TYPE_ATTR
 * - PMERR_INV_MIX_ATTR
 * - PMERR_INV_PATTERN_REF_PT_ATTR
 * - PMERR_INV_PATTERN_SET_ATTR
 * - PMERR_INV_PATTERN_SET_FONT
 * - PMERR_INV_RECT
 * - PMERR_INV_REGION_CONTROL
 * - PMERR_INV_SCAN_START
 *
 * Refer to the "Error Explanations" section in the Presentation Manager
 * Programming Reference for further explanation.
 *
 * @par Remarks
 * "Subsequent calls to DosSetCp do not alter the code page of an existing
 * DC."
 * "Default VIO and KBD code pages are always in the last code page set by
 * any application process."
 *
 */
HDC __cdecl OpenDC(HDC hdcComp, ULONG lType,
                                    PSZ   pszToken, LONG lCount,
                                    PDEVOPENDATA pdop, PVOID pInstance,
                                    ULONG fnCode)
{
    int ctx = F_DbgCtxEnterf(F_DBG_SEC_GRE, F_DBG_LVL_VERBOSE,
                             "[GRE] GreOpenDC(ulType=0x%lx, fn=0x%lx)",
                             (unsigned long)lType, (unsigned long)fnCode);
    HDC newHdc;

    (void)hdcComp; (void)pszToken; (void)lCount; (void)pdop;
    (void)pInstance;

    if (!g_bDriverLoaded && !LoadGre2Sdl()) {
        F_DbgCtxExitf(ctx, "GPI_ERROR (driver load failed)");
        return DEV_ERROR;
    }
    newHdc = NewDc(0, lType);
    if (!newHdc) {
        F_DbgCtxExitf(ctx, "GPI_ERROR (NewDc failed)");
        return DEV_ERROR;
    }
    F_DbgCtxExitf(ctx, "hdc=%lu", (unsigned long)newHdc);
    return (HDC)newHdc;
}

/*!
 * @brief Destroy a DC slot and notify the presentation driver.
 *
 * @param [in] hdc  Device context handle to destroy.
 *
 * @return Success indicator.
 * @retval TRUE   Slot destroyed.
 * @retval FALSE  No such DC.
 *
 * @note Calls BeginCloseDC (EN_BEGIN_CLOSEDC) and
 *       DisableDeviceContext (EN_DISABLE_CTX), then removes the slot
 *       from g_greDcs.  Called by CloseDC.
 */
static BOOL DestroyDc(HDC hdc)
{
    Fs_Dc *pDc = g_greDcs.Find(hdc);
    if (!pDc) return FALSE;

    if (g_pfnEnable) {
        g_pfnEnable(EN_BEGIN_CLOSEDC, (PVOID)hdc, pDc->GetInstance());
        g_pfnEnable(EN_DISABLE_CTX,   pDc->GetInstance(), NULL);
    }
    g_greDcs.Destroy(hdc);
    return TRUE;
}

/*!
 * @brief GreCloseDC - closes a device context.
 *
 * @param [in] hdc        Device context handle.
 * @param [in] pInstance  Pointer to instance data.
 * @param [in] fnCode     High-order WORD=flags; low-order WORD=NGreCloseDC.
 *
 * @return Boolean success indicator.
 * @retval TRUE   Successful.
 * @retval FALSE  Error.
 *
 * @par EDM2 Reference
 * GreCloseDC (https://www.edm2.com/index.php/GreCloseDC):
 * "GreCloseDC closes a device context."
 *
 * @par Support
 * | Simulated | Hooked | Chained |
 * |-----------|--------|---------|
 * |    No     |   No   |   No    |
 *
 * @par Possible Errors
 * When an error is detected, the handling routine must call WinSetErrorInfo
 * to post the condition. Error codes for conditions that the handling
 * routine is expected to check include:
 * - PMERR_BASE_ERROR
 * - PMERR_BITMAP_IS_SELECTED
 * - PMERR_DEV_FUNC_NOT_INSTALLED
 * - PMERR_EXCEEDS_MAX_SEG_LENGTH
 * - PMERR_HBITMAP_BUSY
 * - PMERR_HDC_BUSY
 * - PMERR_INSUFFICIENT_MEMORY
 * - PMERR_INV_BITMAP_DIMENSION
 * - PMERR_INV_CODEPAGE
 * - PMERR_INV_COORDINATE
 * - PMERR_INV_DC_TYPE
 * - PMERR_INV_HBITMAP
 * - PMERR_INV_HDC
 * - PMERR_INV_HRGN
 * - PMERR_INV_ID
 * - PMERR_INV_IN_AREA
 * - PMERR_INV_IN_PATH
 * - PMERR_INV_INFO_TABLE
 * - PMERR_INV_LENGTH_OR_COUNT
 * - PMERR_INV_RECT
 * - PMERR_INV_REGION_CONTROL
 * - PMERR_INV_SCAN_START
 *
 * Refer to the "Error Explanations" section of the Presentation Manager
 * Programming Reference for further explanation.
 *
 * @par Remarks
 * "If the device context is a memory DC that has a bit map selected, the
 * engine deselects the bit map before destroying the DC."
 * "This function deletes any visible regions and clip regions selected into
 * the DC."
 *
 */
BOOL __cdecl CloseDC(HDC hdc, PVOID pInstance, ULONG fnCode)
{
    int ctx = F_DbgCtxEnterf(F_DBG_SEC_GRE, F_DBG_LVL_VERBOSE,
                             "[GRE] GreCloseDC(hdc=%lu, fn=0x%lx)",
                             (unsigned long)hdc, fnCode);
    BOOL ok;
    (void)pInstance;
    ok = DestroyDc(hdc);
    F_DbgCtxExitf(ctx, "%s", (ok ? "TRUE" : "FALSE"));
    return ok;
}

/*!
 * @brief Change the owning HAB of a DC.
 *
 * @param [in] hdc        Device context handle.
 * @param [in] newOwner   New HAB id.
 * @param [in] pInstance  Pointer to instance data (unused).
 * @param [in] fnCode     High-order WORD=flags; low-order
 *                        WORD=NGreSetDCOwner.
 *
 * @return ULONG result.
 * @retval GPI_OK    Owner updated.
 * @retval GPI_ERROR No such DC.
 *
 * @note Internal GRE handler for GreSetDCOwner; installed in
 *       g_tblInternal slot 0x0B.  Updates only the Fs_Dc slot's
 *       owner field; the presentation driver is not notified.
 */
ULONG __cdecl SetDCOwner(HDC hdc, ULONG newOwner,
                                       ULONG pInstance, ULONG fnCode)
{
    int ctx = F_DbgCtxEnterf(F_DBG_SEC_GRE, F_DBG_LVL_VERBOSE,
                             "[GRE] GreSetDCOwner(hdc=%lu, owner=%lu, fn=0x%lx)",
                             (unsigned long)hdc, (unsigned long)newOwner,
                             (unsigned long)fnCode);
    Fs_Dc *pDc;
    (void)pInstance;
    pDc = g_greDcs.Find(hdc);
    if (!pDc) {
        F_DbgCtxExitf(ctx, "GPI_ERROR (no DC)");
        return (ULONG)GPI_ERROR;
    }
    pDc->SetHab(newOwner);
    F_DbgCtxExitf(ctx, "GPI_OK");
    return (ULONG)GPI_OK;
}
