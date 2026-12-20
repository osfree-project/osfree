/*!
 * @file Fs_clip.cpp
 * @brief Clip DC state implementation.
 */

#include "gre.hpp"
#include "Fs_clip.hpp"

/*!
 * @brief Dispatch for GreGetClipBox — get the DC region bounding box.
 *
 * @param [in]  hdc        Device context handle.
 * @param [out] prclRect   Pointer to a RECTL structure that receives the
 *                         dimensions of the tightest rectangle around the
 *                         DC region. The rectangle is always returned in
 *                         device coordinates.
 * @param [in]  pInstance  Pointer to instance data.
 * @param [in]  lFunction  High-order WORD=flags; low-order
 *                         WORD=NGreGetClipBox.
 *
 * @return Integer (lComplexity) indicating the complexity of the region.
 * @retval RGN_ERROR   Error.
 * @retval RGN_NULL    Null region.
 * @retval RGN_RECT    Rectangular region.
 * @retval RGN_COMPLEX Complex region (more than 1 rectangle).
 *
 * @par EDM2 Reference
 * GreGetClipBox (https://www.edm2.com/index.php/GreGetClipBox):
 * "The DC region is defined as the intersection of the visible region,
 * clip region, viewing limits, graphics field, and clip path."
 *
 * @par Support
 * | Simulated | Hooked | Chained |
 * |-----------|--------|---------|
 * |    Yes    |  Can   |   Can   |
 *
 * @par Possible Errors
 * When an error is detected, the handling routine must call WinSetErrorInfo
 * to post the condition. Error codes for conditions that the handling
 * routine is expected to check include:
 * - PMERR_COORDINATE_OVERFLOW
 * - PMERR_DEV_FUNC_NOT_INSTALLED
 * - PMERR_HDC_BUSY
 * - PMERR_INV_COORD_SPACE
 *
 * Refer to the "Error Explanations" section in the Presentation Manager
 * Programming Reference for further explanation.
 */
LONG __cdecl GetClipBox(HDC hdc, PRECTL prclRect, PVOID pInstance,
                        ULONG lFunction)
{
    Fs_Dc *pDc = g_greDcs.Find(hdc);
    (void)pInstance; (void)lFunction;
    if (!pDc || !prclRect) return RGN_ERROR;
    return pDc->GetClipBox(*prclRect);
}

/*!
 * @brief Dispatch for GreGetClipRects — enumerate the DC region rectangles.
 *
 * @param [in]     hdc        Device context handle.
 * @param [in]     prclBound  Pointer to a RECTL structure that limits the
 *                            rectangles returned.
 * @param [in,out] pControl   Pointer to a RGNRECT structure that controls
 *                            the enumeration.
 * @param [out]    parclRect  Pointer to an array of RECTL structures that
 *                            receives the rectangles.
 * @param [in]     pInstance  Pointer to instance data.
 * @param [in]     lFunction  High-order WORD=flags; low-order
 *                            WORD=NGreGetClipRects.
 *
 * @return Integer result.
 * @retval GPI_OK    Successful.
 * @retval GPI_ERROR Error.
 *
 * @par EDM2 Reference
 * GreGetClipRects (https://www.edm2.com/index.php/GreGetClipRects):
 * "GreGetClipRects fills the array pointed to by prclRect with a list of
 * (X,Y) coordinate pairs specifying the rectangles that together define
 * the region associated with the DC region."
 *
 * @par Support
 * | Simulated | Hooked | Chained |
 * |-----------|--------|---------|
 * |    Yes    |  Can   |   Can   |
 *
 * @par Possible Errors
 * When an error is detected, the handling routine must call WinSetErrorInfo
 * to post the condition. Error codes for conditions that the handling
 * routine is expected to check include:
 * - PMERR_DEV_FUNC_NOT_INSTALLED
 * - PMERR_HDC_BUSY
 * - PMERR_INV_COORDINATE
 * - PMERR_INV_HDC
 * - PMERR_INV_RECT
 * - PMERR_INV_REGION_CONTROL
 *
 * Refer to the "Error Explanations" section in the Presentation Manager
 * Programming Reference for further explanation.
 */
LONG __cdecl GetClipRects(HDC hdc, PRECTL prclBound, PRGNRECT pControl,
                          PRECTL parclRect, PVOID pInstance,
                          ULONG lFunction)
{
    Fs_Dc *pDc = g_greDcs.Find(hdc);
    (void)pInstance; (void)lFunction;
    if (!pDc) return GPI_ERROR;
    return (LONG)pDc->EnumClipRects((const RECTL *)prclBound,
                                    pControl, parclRect);
}

/*!
 * @brief Dispatch for GreOffsetClipRegion — move the clip region.
 *
 * @param [in] hdc        Device context handle.
 * @param [in] pdpt       Pointer to a POINTL structure giving the offset
 *                        (dx, dy) by which the clip region is to be moved.
 * @param [in] pInstance  Pointer to instance data.
 * @param [in] lFunction  High-order WORD=flags; low-order
 *                        WORD=NGreOffsetClipRegion.
 *
 * @return Integer result.
 * @retval GPI_OK    Successful.
 * @retval GPI_ERROR Error.
 * @retval RGN_ERROR Error (no DC or NULL offset).
 *
 * @par EDM2 Reference
 * GreOffsetClipRegion (https://www.edm2.com/index.php/GreOffsetClipRegion):
 * "GreOffsetClipRegion moves the given region by the specified amounts."
 *
 * @par Support
 * | Simulated | Hooked | Chained |
 * |-----------|--------|---------|
 * |    Yes    |   Can  |   Can   |
 *
 * @par Possible Errors
 * When an error is detected, the handling routine must call WinSetErrorInfo
 * to post the condition. Error codes for conditions that the handling
 * routine is expected to check include:
 * - PMERR_COORDINATE_OVERFLOW
 * - PMERR_DEV_FUNC_NOT_INSTALLED
 * - PMERR_HDC_BUSY
 * - PMERR_INSUFFICIENT_MEMORY
 * - PMERR_INV_COORD_OFFSET
 *
 * Refer to the "Error Explanations" section in the Presentation Manager
 * Programming Reference for further explanation.
 */
LONG __cdecl OffsetClipRegion(HDC hdc, PPOINTL pdpt, PVOID pInstance,
                              ULONG lFunction)
{
    Fs_Dc *pDc = g_greDcs.Find(hdc);
    (void)pInstance; (void)lFunction;
    if (!pDc || !pdpt) return RGN_ERROR;
    return pDc->OffsetClipRegion(pdpt->x, pdpt->y);
}

/*!
 * @brief Dispatch for GrePtVisible — test point visibility against the DC
 *        region.
 *
 * @param [in] hdc        Device context handle.
 * @param [in] pptlPoint  Pointer to a POINTL structure giving the (x, y)
 *                        point to test, specified in device coordinates.
 * @param [in] pInstance  Pointer to instance data.
 * @param [in] lFunction  High-order WORD=flags; low-order
 *                        WORD=NGrePtVisible.
 *
 * @return Integer result.
 * @retval PVIS_VISIBLE    Point is visible.
 * @retval PVIS_INVISIBLE  Point is not visible.
 * @retval PVIS_ERROR      Error.
 *
 * @par EDM2 Reference
 * GrePtVisible (https://www.edm2.com/index.php/GrePtVisible):
 * "GrePtVisible checks whether a point lies within the DC region."
 *
 * @par Support
 * | Simulated | Hooked | Chained |
 * |-----------|--------|---------|
 * |    Yes    |  Can   |   Can   |
 *
 * @par Possible Errors
 * When an error is detected, the handling routine must call WinSetErrorInfo
 * to post the condition. Error codes for conditions that the handling
 * routine is expected to check include:
 * - PMERR_COORDINATE_OVERFLOW
 * - PMERR_DEV_FUNC_NOT_INSTALLED
 * - PMERR_HDC_BUSY
 * - PMERR_INV_COORD_SPACE
 *
 * Refer to the "Error Explanations" section in the Presentation Manager
 * Programming Reference for further explanation.
 */
LONG __cdecl PtVisible(HDC hdc, PPOINTL pptlPoint, PVOID pInstance,
                       ULONG lFunction)
{
    Fs_Dc *pDc = g_greDcs.Find(hdc);
    (void)pInstance; (void)lFunction;
    if (!pDc || !pptlPoint) return PVIS_ERROR;
    return pDc->PtVisible(*pptlPoint);
}

/*!
 * @brief Dispatch for GreRectVisible — test rectangle visibility against
 *        the DC region.
 *
 * @param [in] hdc        Device context handle.
 * @param [in] prclRect   Pointer to a RECTL structure giving the rectangle
 *                        to test, specified in device coordinates.
 * @param [in] pInstance  Pointer to instance data.
 * @param [in] lFunction  High-order WORD=flags; low-order
 *                        WORD=NGreRectVisible.
 *
 * @return Integer result.
 * @retval RVIS_VISIBLE    Rectangle is fully visible.
 * @retval RVIS_PARTIAL    Rectangle is partially visible.
 * @retval RVIS_INVISIBLE  Rectangle is fully invisible.
 * @retval RVIS_ERROR      Error.
 *
 * @par EDM2 Reference
 * GreRectVisible (https://www.edm2.com/index.php/GreRectVisible):
 * "GreRectVisible checks whether a rectangle is visible in the DC region."
 *
 * @par Support
 * | Simulated | Hooked | Chained |
 * |-----------|--------|---------|
 * |    Yes    |  Can   |   Can   |
 *
 * @par Possible Errors
 * When an error is detected, the handling routine must call WinSetErrorInfo
 * to post the condition. Error codes for conditions that the handling
 * routine is expected to check include:
 * - PMERR_COORDINATE_OVERFLOW
 * - PMERR_DEV_FUNC_NOT_INSTALLED
 * - PMERR_HDC_BUSY
 * - PMERR_INV_COORD_SPACE
 *
 * Refer to the "Error Explanations" section in the Presentation Manager
 * Programming Reference for further explanation.
 */
LONG __cdecl RectVisible(HDC hdc, PRECTL prclRect, PVOID pInstance,
                         ULONG lFunction)
{
    Fs_Dc *pDc = g_greDcs.Find(hdc);
    (void)pInstance; (void)lFunction;
    if (!pDc || !prclRect) return RVIS_ERROR;
    return pDc->RectVisible(*prclRect);
}

/*!
 * @brief Dispatch for GreQueryClipRegion — query the DC clip region handle.
 *
 * @param [in] hdc        Device context handle.
 * @param [in] pInstance  Pointer to instance data.
 * @param [in] lFunction  High-order WORD=flags; low-order
 *                        WORD=NGreQueryClipRegion.
 *
 * @return HRGN handle of the currently selected clip region, or NULL if
 *         no clip region is selected.
 * @retval NULL        No clip region selected.
 * @retval HRGN_ERROR  Error (no such DC).
 *
 * @par EDM2 Reference
 * GreQueryClipRegion (https://www.edm2.com/index.php/GreQueryClipRegion):
 * "GreQueryClipRegion returns the handle to the currently selected clip
 * region."
 *
 * @par Support
 * | Simulated | Hooked | Chained |
 * |-----------|--------|---------|
 * |    Yes    |  Can   |   Can   |
 *
 * @par Possible Errors
 * When an error is detected, the handling routine must call WinSetErrorInfo
 * to post the condition. Error codes for conditions that the handling
 * routine is expected to check include:
 * - PMERR_HDC_BUSY
 * - PMERR_INV_HDC
 *
 * Refer to the "Error Explanations" section in the Presentation Manager
 * Programming Reference for further explanation.
 */
HRGN __cdecl QueryClipRegion(HDC hdc, PVOID pInstance, ULONG lFunction)
{
    Fs_Dc *pDc = g_greDcs.Find(hdc);
    (void)pInstance; (void)lFunction;
    if (!pDc) return HRGN_ERROR;
    Fs_Region *p = pDc->QueryClipRegion();
    return p ? p->ToHandle() : (HRGN)NULL;
}

/*!
 * @brief Dispatch for GreSelectClipRegion — select a clip region.
 *
 * @param [in]  hdc        Device context handle.
 * @param [in]  hrgn       Region handle.
 * @param [out] phrgnOld   Pointer to a HRGN that receives the handle of
 *                         the previously selected clip region.
 * @param [in]  pInstance  Pointer to instance data.
 * @param [in]  lFunction  High-order WORD=flags; low-order
 *                         WORD=NGreSelectClipRegion.
 *
 * @return Integer (lComplexity) indicating the complexity of the new DC
 *         region.
 * @retval RGN_ERROR   Error.
 * @retval RGN_NULL    Null region.
 * @retval RGN_RECT    Rectangular region.
 * @retval RGN_COMPLEX Complex region (more than 1 rectangle).
 *
 * @par EDM2 Reference
 * GreSelectClipRegion (https://www.edm2.com/index.php/GreSelectClipRegion):
 * "GreSelectClipRegion passes the handle of the previously selected clip
 * region back to the calling routine at the location addressed by
 * phrgnOld. If this handle is not NULL, the calling routine is responsible
 * for deleting the previous clip region."
 *
 * @par Support
 * | Simulated | Hooked | Chained |
 * |-----------|--------|---------|
 * |    Yes    |  Can   |   Can   |
 *
 * @par Possible Errors
 * When an error is detected, the handling routine must call WinSetErrorInfo
 * to post the condition. Error codes for conditions that the handling
 * routine is expected to check include:
 * - PMERR_DEV_FUNC_NOT_INSTALLED
 * - PMERR_HDC_BUSY
 *
 * Refer to the "Error Explanations" section in the Presentation Manager
 * Programming Reference for further explanation.
 */
LONG __cdecl SelectClipRegion(HDC hdc, HRGN hrgn, PHRGN phrgnOld,
                              PVOID pInstance, ULONG lFunction)
{
    Fs_Dc *pDc = g_greDcs.Find(hdc);
    Fs_Region *pOld = NULL;
    (void)pInstance; (void)lFunction;
    if (!pDc) return RGN_ERROR;
    LONG lC = pDc->SelectClipRegion(Fs_Region::FromHandle(hrgn),
                                    phrgnOld ? &pOld : NULL);
    if (phrgnOld) *phrgnOld = pOld ? pOld->ToHandle() : (HRGN)NULL;
    return lC;
}

/*!
 * @brief Dispatch for GreIntersectClipRectangle — intersect the clip
 *        region with a rectangle.
 *
 * @param [in] hdc        Device context handle.
 * @param [in] prclRect   Pointer to a RECTL structure defining the
 *                        rectangle.
 * @param [in] pInstance  Pointer to instance data.
 * @param [in] lFunction  High-order WORD=flags; low-order
 *                        WORD=NGreIntersectClipRectangle.
 *
 * @return Integer (lComplexity) indicating the complexity of the new DC
 *         region.
 * @retval RGN_ERROR   Error.
 * @retval RGN_NULL    Null region.
 * @retval RGN_RECT    Rectangular region.
 * @retval RGN_COMPLEX Complex region (more than 1 rectangle).
 *
 * @par EDM2 Reference
 * GreIntersectClipRectangle
 * (https://www.edm2.com/index.php/GreIntersectClipRectangle):
 * "When no clip region exists, GreIntersectClipRectangle must create one."
 *
 * @par Support
 * | Simulated | Hooked | Chained |
 * |-----------|--------|---------|
 * |    Yes    |  Can   |   Can   |
 *
 * @par Possible Errors
 * When an error is detected, the handling routine must call WinSetErrorInfo
 * to post the condition. Error codes for conditions that the handling
 * routine is expected to check include:
 * - PMERR_COORDINATE_OVERFLOW
 * - PMERR_DEV_FUNC_NOT_INSTALLED
 * - PMERR_HDC_BUSY
 * - PMERR_INSUFFICIENT_MEMORY
 *
 * Refer to the "Error Explanations" section in the Presentation Manager
 * Programming Reference for further explanation.
 */
LONG __cdecl IntersectClipRectangle(HDC hdc, PRECTL prclRect,
                                    PVOID pInstance, ULONG lFunction)
{
    Fs_Dc *pDc = g_greDcs.Find(hdc);
    (void)pInstance; (void)lFunction;
    if (!pDc || !prclRect) return RGN_ERROR;
    return pDc->IntersectClipRectangle(*prclRect);
}

/*!
 * @brief Dispatch for GreExcludeClipRectangle — exclude a rectangle from
 *        the clip region.
 *
 * @param [in] hdc        Device context handle.
 * @param [in] prclRect   Pointer to a RECTL structure defining the
 *                        rectangle.
 * @param [in] pInstance  Pointer to instance data.
 * @param [in] lFunction  High-order WORD=flags; low-order
 *                        WORD=NGreExcludeClipRectangle.
 *
 * @return Integer (lComplexity) indicating the complexity of the new DC
 *         region.
 * @retval RGN_ERROR   Error.
 * @retval RGN_NULL    Null region.
 * @retval RGN_RECT    Rectangular region.
 * @retval RGN_COMPLEX Complex region (more than 1 rectangle).
 *
 * @par EDM2 Reference
 * GreExcludeClipRectangle
 * (https://www.edm2.com/index.php/GreExcludeClipRectangle):
 * "GreExcludeClipRectangle creates a clip region when none exists."
 *
 * @par Support
 * | Simulated | Hooked | Chained |
 * |-----------|--------|---------|
 * |    Yes    |  Can   |   Can   |
 *
 * @par Possible Errors
 * When an error is detected, the handling routine must call WinSetErrorInfo
 * to post the condition. Error codes for conditions that the handling
 * routine is expected to check include:
 * - PMERR_COORDINATE_OVERFLOW
 * - PMERR_DEV_FUNC_NOT_INSTALLED
 * - PMERR_HDC_BUSY
 * - PMERR_INSUFFICIENT_MEMORY
 *
 * Refer to the "Error Explanations" section in the Presentation Manager
 * Programming Reference for further explanation.
 */
LONG __cdecl ExcludeClipRectangle(HDC hdc, PRECTL prclRect,
                                  PVOID pInstance, ULONG lFunction)
{
    Fs_Dc *pDc = g_greDcs.Find(hdc);
    (void)pInstance; (void)lFunction;
    if (!pDc || !prclRect) return RGN_ERROR;
    return pDc->ExcludeClipRectangle(*prclRect);
}

/*!
 * @brief Dispatch for GreSetXformRect — intersect the DC region with a
 *        device rectangle.
 *
 * @param [in] hdc        Device context handle.
 * @param [in] prclRect   Pointer to a RECTL structure defining the
 *                        rectangle.
 * @param [in] pInstance  Pointer to instance data.
 * @param [in] lFunction  High-order WORD=flags; low-order
 *                        WORD=NGreSetXformRect.
 *
 * @return ULONG result.
 *
 * @par EDM2 Reference
 * GreSetXformRect (https://www.edm2.com/index.php/GreSetXformRect):
 * "GreSetXformRect intersects the DC region with a rectangle."
 *
 * @par Support
 * | Simulated | Hooked | Chained |
 * |-----------|--------|---------|
 * |    Yes    |  Can   |   Can   |
 *
 * @par Possible Errors
 * When an error is detected, the handling routine must call WinSetErrorInfo
 * to post the condition. Error codes for conditions that the handling
 * routine is expected to check include:
 * - PMERR_DEV_FUNC_NOT_INSTALLED
 * - PMERR_HDC_BUSY
 * - PMERR_INSUFFICIENT_MEMORY
 * - PMERR_INV_COORDINATE
 *
 * Refer to the "Error Explanations" section in the Presentation Manager
 * Programming Reference for further explanation.
 */
ULONG __cdecl SetXformRect(HDC hdc, PRECTL prclRect, PVOID pInstance,
                           ULONG lFunction)
{
    Fs_Dc *pDc = g_greDcs.Find(hdc);
    (void)pInstance; (void)lFunction;
    if (!pDc || !prclRect) return (ULONG)RGN_ERROR;
    return (ULONG)pDc->SetXformRect(*prclRect);
}

/*!
 * @brief Dispatch for GreSaveRegion — save the clip region state.
 *
 * @param [in] hdc        Device context handle.
 * @param [in] lMode      Save level. 1 = initialize; N >= 2 = push.
 * @param [in] pInstance  Pointer to instance data.
 * @param [in] lFunction  High-order WORD=flags; low-order
 *                        WORD=NGreSaveRegion.
 *
 * @return BOOLEAN success indicator.
 * @retval TRUE   Successful.
 * @retval FALSE  Error.
 *
 * @par EDM2 Reference
 * GreSaveRegion (https://www.edm2.com/index.php/GreSaveRegion):
 * "GreSaveRegion is called during SaveDC and OpenDC to allow the
 * simulations to save their local data structures."
 *
 * @par Support
 * | Simulated | Hooked | Chained |
 * |-----------|--------|---------|
 * |    Yes    |  Can   |   Can   |
 *
 * @par Possible Errors
 * When an error is detected, the handling routine must call WinSetErrorInfo
 * to post the condition. Error codes for conditions that the handling
 * routine is expected to check include:
 * - PMERR_HDC_BUSY
 * - PMERR_INSUFFICIENT_MEMORY
 * - PMERR_INV_COORDINATE
 * - PMERR_INV_HDC
 * - PMERR_INV_HRGN
 * - PMERR_INV_RECT
 *
 * Refer to the "Error Explanations" section in the Presentation Manager
 * Programming Reference for further explanation.
 */
BOOL __cdecl SaveRegion(HDC hdc, LONG lMode, PVOID pInstance,
                        ULONG lFunction)
{
    Fs_Dc *pDc = g_greDcs.Find(hdc);
    (void)pInstance; (void)lFunction;
    if (!pDc) return FALSE;
    if (lMode < 0) return FALSE;
    if (lMode == 1) return pDc->InitRegionState();
    return pDc->SaveRegionState();
}

/*!
 * @brief Dispatch for GreRestoreRegion — restore the clip region state.
 *
 * @param [in] hdc        Device context handle.
 * @param [in] lMode      Restore level. -1/0/1 = reset; N >= 2 = restore
 *                        level N.
 * @param [in] pInstance  Pointer to instance data.
 * @param [in] lFunction  High-order WORD=flags; low-order
 *                        WORD=NGreRestoreRegion.
 *
 * @return BOOLEAN success indicator.
 * @retval TRUE   Successful.
 * @retval FALSE  Error.
 *
 * @par EDM2 Reference
 * GreRestoreRegion (https://www.edm2.com/index.php/GreRestoreRegion):
 * "When this DC is closed, GreRestoreRegion is called with a count of 0
 * to free its local data."
 *
 * @par Support
 * | Simulated | Hooked | Chained |
 * |-----------|--------|---------|
 * |    Yes    |  Can   |   Can   |
 *
 * @par Possible Errors
 * When an error is detected, the handling routine must call WinSetErrorInfo
 * to post the condition. Error codes for conditions that the handling
 * routine is expected to check include:
 * - PMERR_DEV_FUNC_NOT_INSTALLED
 * - PMERR_HDC_BUSY
 * - PMERR_INSUFFICIENT_MEMORY
 * - PMERR_INV_COORDINATE
 *
 * Refer to the "Error Explanations" section in the Presentation Manager
 * Programming Reference for further explanation.
 */
BOOL __cdecl RestoreRegion(HDC hdc, LONG lMode, PVOID pInstance,
                           ULONG lFunction)
{
    Fs_Dc *pDc = g_greDcs.Find(hdc);
    (void)pInstance; (void)lFunction;
    if (!pDc) return FALSE;
    return pDc->RestoreRegionState(lMode);
}

/*!
 * @brief Dispatch for GreClipPathCurves — clip a path against the DC
 *        region.
 *
 * @param [in] hdc        Device context handle.
 * @param [in] pPath      Pointer to a PATH structure.
 * @param [in] pPipeline  Pointer to a PIPELINEINFO structure.
 * @param [in] pInstance  Pointer to instance data.
 * @param [in] lFunction  High-order WORD=flags; low-order
 *                        WORD=NGreClipPathCurves.
 *
 * @return BOOLEAN success indicator.
 * @retval TRUE   Successful.
 * @retval FALSE  Error.
 *
 * @par EDM2 Reference
 * GreClipPathCurves (https://www.edm2.com/index.php/GreClipPathCurves):
 * "GreClipPathCurves clips a path against the DC region."
 *
 * @par Support
 * | Simulated | Hooked | Chained |
 * |-----------|--------|---------|
 * |    Yes    |  Can   |   Can   |
 *
 * @par Possible Errors
 * When an error is detected, the handling routine must call WinSetErrorInfo
 * to post the condition. Error codes for conditions that the handling
 * routine is expected to check include:
 * - PMERR_BASE_ERROR
 * - PMERR_INV_IN_AREA
 * - PMERR_PATH_LIMIT_EXCEEDED
 * - PMERR_INV_IN_PATH
 * - PMERR_PATH_UNKNOWN
 * - PMERR_HDC_BUSY
 * - PMERR_DEV_FUNC_NOT_INSTALLED
 * - PMERR_COORDINATE_OVERFLOW
 * - PMERR_BITMAP_NOT_SELECTED
 * - PMERR_INSUFFICIENT_MEMORY
 *
 * Refer to the "Error Explanations" section in the Presentation Manager
 * Programming Reference for further explanation.
 *
 * @warning The current GRE implementation does not process the path —
 *          it merely confirms that the DC exists and returns TRUE.
 */
BOOL __cdecl ClipPathCurves(HDC hdc, PPATH pPath,
                            PPIPELINEINFO pPipeline, PVOID pInstance,
                            ULONG lFunction)
{
    Fs_Dc *pDc = g_greDcs.Find(hdc);
    (void)pPath; (void)pPipeline; (void)pInstance; (void)lFunction;
    return pDc ? TRUE : FALSE;
}

/*!
 * @brief Dispatch for GreSelectPathRegion — merge a path-derived region
 *        into the clip region.
 *
 * @param [in] hdc        Device context handle.
 * @param [in] hrgn       Region handle.
 * @param [in] pInstance  Pointer to instance data.
 * @param [in] lFunction  High-order WORD=flags; low-order
 *                        WORD=NGreSelectPathRegion.
 *
 * @return BOOLEAN success indicator.
 * @retval TRUE   Successful.
 * @retval FALSE  Error.
 *
 * @par EDM2 Reference
 * GreSelectPathRegion
 * (https://www.edm2.com/index.php/GreSelectPathRegion):
 * "GreSelectPathRegion merges a path-derived region into the clip region."
 *
 * @par Support
 * | Simulated | Hooked | Chained |
 * |-----------|--------|---------|
 * |    Yes    |  Can   |   Can   |
 *
 * @par Possible Errors
 * When an error is detected, the handling routine must call WinSetErrorInfo
 * to post the condition. Error codes for conditions that the handling
 * routine is expected to check include:
 * - PMERR_DEV_FUNC_NOT_INSTALLED
 * - PMERR_HDC_BUSY
 * - PMERR_HRGN_BUSY
 * - PMERR_INSUFFICIENT_MEMORY
 * - PMERR_INV_COORDINATE
 *
 * Refer to the "Error Explanations" section in the Presentation Manager
 * Programming Reference for further explanation.
 */
BOOL __cdecl SelectPathRegion(HDC hdc, HRGN hrgn, PVOID pInstance,
                              ULONG lFunction)
{
    Fs_Dc *pDc = g_greDcs.Find(hdc);
    (void)pInstance; (void)lFunction;
    if (!pDc) return FALSE;
    return pDc->SelectPathRegion(Fs_Region::FromHandle(hrgn));
}

/*!
 * @brief Dispatch for GreRegionSelectBitmap — notify that a new bitmap
 *        was selected into the DC.
 *
 * @param [in] hdc        Device context handle.
 * @param [in] hbm        Bitmap handle.
 * @param [in] pInstance  Pointer to instance data.
 * @param [in] lFunction  High-order WORD=flags; low-order
 *                        WORD=NGreRegionSelectBitmap.
 *
 * @return BOOLEAN success indicator.
 * @retval TRUE   Successful.
 * @retval FALSE  Error.
 *
 * @par EDM2 Reference
 * GreRegionSelectBitmap
 * (https://www.edm2.com/index.php/GreRegionSelectBitmap):
 * "GreRegionSelectBitmap removes the old visible region and informs the
 * presentation driver that the DC region must be recalculated."
 *
 * @par Support
 * | Simulated | Hooked | Chained |
 * |-----------|--------|---------|
 * |    Yes    |  Can   |   Can   |
 *
 * @par Possible Errors
 * When an error is detected, the handling routine must call WinSetErrorInfo
 * to post the condition. Error codes for conditions that the handling
 * routine is expected to check include:
 * - PMERR_DEV_FUNC_NOT_INSTALLED
 * - PMERR_HDC_BUSY
 * - PMERR_INSUFFICIENT_MEMORY
 * - PMERR_INV_COORDINATE
 *
 * Refer to the "Error Explanations" section in the Presentation Manager
 * Programming Reference for further explanation.
 */
BOOL __cdecl RegionSelectBitmap(HDC hdc, HBITMAP hbm, PVOID pInstance,
                                ULONG lFunction)
{
    Fs_Dc *pDc = g_greDcs.Find(hdc);
    (void)hbm; (void)pInstance; (void)lFunction;
    if (!pDc) return FALSE;
    return pDc->RegionSelectBitmap();
}

/*!
 * @brief Dispatch for GreCopyClipRegion — copy the DC region into a
 *        destination region.
 *
 * @param [in] hdc        Device context handle.
 * @param [in] hrgn       Destination region handle.
 * @param [in] prclBounds Optional bounding rectangle (may be NULL).
 * @param [in] flOptions  COPYCRGN_* selector.
 * @param [in] pInstance  Pointer to instance data.
 * @param [in] lFunction  High-order WORD=flags; low-order
 *                        WORD=NGreCopyClipRegion.
 *
 * @return Integer (lComplexity) indicating the complexity of the DC
 *         region.
 * @retval RGN_ERROR   Error.
 * @retval RGN_NULL    Null region.
 * @retval RGN_RECT    Rectangular region.
 * @retval RGN_COMPLEX Complex region (more than 1 rectangle).
 *
 * @par EDM2 Reference
 * GreCopyClipRegion (https://www.edm2.com/index.php/GreCopyClipRegion):
 * "GreCopyClipRegion copies a region into the destination region."
 *
 * @par Support
 * | Simulated | Hooked | Chained |
 * |-----------|--------|---------|
 * |    Yes    |  Can   |   Can   |
 *
 * @par Possible Errors
 * When an error is detected, the handling routine must call WinSetErrorInfo
 * to post the condition. Error codes for conditions that the handling
 * routine is expected to check include:
 * - PMERR_DEV_FUNC_NOT_INSTALLED
 * - PMERR_HDC_BUSY
 * - PMERR_HRGN_BUSY
 * - PMERR_INSUFFICIENT_MEMORY
 * - PMERR_INV_COORDINATE
 * - PMERR_INV_HDC
 * - PMERR_INV_HRGN
 * - PMERR_REGION_IS_CLIP_REGION
 *
 * Refer to the "Error Explanations" section in the Presentation Manager
 * Programming Reference for further explanation.
 */
LONG __cdecl CopyClipRegion(HDC hdc, HRGN hrgn, PRECTL prclBounds,
                            ULONG flOptions, PVOID pInstance,
                            ULONG lFunction)
{
    Fs_Dc *pDc = g_greDcs.Find(hdc);
    Fs_Region *pDst = Fs_Region::FromHandle(hrgn);
    (void)prclBounds; (void)pInstance; (void)lFunction;
    if (!pDc || !pDst) return RGN_ERROR;
    return pDc->CopyClipRegion(*pDst, flOptions);
}

/*!
 * @brief Dispatch for GreSetupDC — install the visible region and DC
 *        origin.
 *
 * @param [in] hdc         Device context handle.
 * @param [in] hrgnVis     Visible region handle.
 * @param [in] xOrg        DC origin X.
 * @param [in] yOrg        DC origin Y.
 * @param [in] prclBounds  Visible bounds rectangle (may be NULL).
 * @param [in] flFlags     SETUPDC_* flags.
 * @param [in] pInstance   Pointer to instance data.
 * @param [in] lFunction   High-order WORD=flags; low-order
 *                         WORD=NGreSetupDC.
 *
 * @return BOOLEAN success indicator.
 * @retval TRUE   Successful.
 * @retval FALSE  Error.
 *
 * @par EDM2 Reference
 * GreSetupDC (https://www.edm2.com/index.php/GreSetupDC):
 * "SETUPDC_VISRGN: When this bit is set, the old visible region is
 * replaced with the new one. The presentation driver must copy the data."
 * "SETUPDC_ORIGIN: ... The graphics engine adjusts the origin in the
 * graphics engine and then calls GreSetupDC."
 * "SETUPDC_CLEANDC: ... the simulation marks the visible regions as valid
 * and calls GreNotifyClipChange in the presentation driver."
 *
 * @par Support
 * | Simulated | Hooked | Chained |
 * |-----------|--------|---------|
 * |    Yes    |  Can   |   Can   |
 *
 * @par Possible Errors
 * When an error is detected, the handling routine must call WinSetErrorInfo
 * to post the condition. Error codes for conditions that the handling
 * routine is expected to check include:
 * - PMERR_BASE_ERROR
 * - PMERR_PATH_LIMIT_EXCEEDED
 * - PMERR_HDC_BUSY
 * - PMERR_DEV_FUNC_NOT_INSTALLED
 * - PMERR_COORDINATE_OVERFLOW
 * - PMERR_INV_LENGTH_OR_COUNT
 * - PMERR_INV_HDC
 * - PMERR_INV_COORD_SPACE
 *
 * Refer to the "Error Explanations" section in the Presentation Manager
 * Programming Reference for further explanation.
 */
BOOL __cdecl SetupDC(HDC hdc, HRGN hrgnVis, LONG xOrg, LONG yOrg,
                     PRECTL prclBounds, ULONG flFlags, PVOID pInstance,
                     ULONG lFunction)
{
    Fs_Dc *pDc = g_greDcs.Find(hdc);
    BOOL   ok;
    (void)pInstance; (void)lFunction;
    if (!pDc) return FALSE;

    ok = pDc->SetupDC(Fs_Region::FromHandle(hrgnVis), xOrg, yOrg,
                      prclBounds, flFlags);

    if (flFlags & SETUPDC_ORIGIN) {
        POINTL ptl;
        ptl.x = xOrg;
        ptl.y = yOrg;
        if (!GreDeviceSetDCOrigin(hdc, &ptl)) ok = FALSE;
    }

    if (flFlags & SETUPDC_VISRGN) {
        RECTL rcl;
        if (prclBounds) {
            rcl.xLeft   = prclBounds->xLeft   + xOrg;
            rcl.yBottom = prclBounds->yBottom + yOrg;
            rcl.xRight  = prclBounds->xRight  + xOrg;
            rcl.yTop    = prclBounds->yTop    + yOrg;
        } else {
            rcl.xLeft   = 0;
            rcl.yBottom = 0;
            rcl.xRight  = 0;
            rcl.yTop    = 0;
        }
        if (!GreNotifyClipChange(hdc, &rcl, 1, 0)) ok = FALSE;
    }

    return ok;
}
