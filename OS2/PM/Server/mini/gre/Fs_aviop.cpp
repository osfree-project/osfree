/*!
 * @file Fs_aviop.cpp
 * @brief AVIOP (advanced video I/O) dispatchers.
 *
 * GreCharRect, GreCharStr, GreScrollRect, GreUpdateCursor are
 * stateless: each call carries its own VioPresentationSpace and
 * grid reference, and no per-DC state is required by EDM2.
 */

#include "gre.hpp"
#include "Fs_aviop.hpp"

/*!
 * @brief Dispatch for GreCharRect — output characters in a grid
 *        rectangle.
 *
 * @param [in] hdc        Device context handle.
 * @param [in] pPs        Pointer to a VioPresentationSpace describing
 *                        the logical video buffer to be used as the
 *                        source of character cells.
 * @param [in] pRect      Pointer to a grid rectangle reference that
 *                        identifies the rectangle to be output.
 * @param [in] pInstance  Pointer to instance data.
 * @param [in] lFunction  High-order WORD=flags; low-order
 *                        WORD=NGreCharRect.
 *
 * @return ULONG result.
 * @retval GPI_ERROR Error.
 *
 * @par EDM2 Reference
 * GreCharRect (INCL_AVIOP, NGre 0x0000403B):
 * "GreCharRect outputs characters in a rectangle.  The characters
 * are taken from the logical video buffer described by the
 * presentation space and written into the device context at the
 * cells selected by the grid rectangle reference."
 *
 * @par Support
 * | Simulated | Hooked | Chained |
 * |-----------|--------|---------|
 * |    No     |   Can  |   Can   |
 *
 * @par Possible Errors
 * When an error is detected, the handling routine must call
 * WinSetErrorInfo to post the condition.  Error codes for conditions
 * that the handling routine is expected to check include:
 * - PMERR_DEV_FUNC_NOT_INSTALLED
 * - PMERR_INV_HDC
 */
ULONG __cdecl CharRect(HDC hdc, VioPresentationSpace *pPs,
                       LPGridRectRef pRect, PVOID pInstance,
                       ULONG lFunction)
{
    int ctx = F_DbgCtxEnterf(F_DBG_SEC_GRE, F_DBG_LVL_VERBOSE,
                             "[GRE] CharRect(fn=0x%lx)",
                             (unsigned long)lFunction);
    (void)hdc; (void)pPs; (void)pRect; (void)pInstance;
    F_DbgCtxExitf(ctx, "GPI_ERROR (stub)");
    return (ULONG)GPI_ERROR;
}

/*!
 * @brief Dispatch for GreCharStr — output a string of character cells
 *        from a logical video buffer.
 *
 * @param [in] hdc        Device context handle.
 * @param [in] pPs        Pointer to a VioPresentationSpace describing
 *                        the logical video buffer to be used as the
 *                        source of character cells.
 * @param [in] pStr       Pointer to a grid string reference that
 *                        identifies the string to be output.
 * @param [in] pInstance  Pointer to instance data.
 * @param [in] lFunction  High-order WORD=flags; low-order
 *                        WORD=NGreCharStr.
 *
 * @return ULONG result.
 * @retval GPI_ERROR Error.
 *
 * @par EDM2 Reference
 * GreCharStr (INCL_AVIOP, NGre 0x0000403C):
 * "GreCharStr outputs a string of character cells from the logical
 * video buffer to the device context."
 *
 * @par Support
 * | Simulated | Hooked | Chained |
 * |-----------|--------|---------|
 * |    No     |   Can  |   Can   |
 *
 * @par Possible Errors
 * When an error is detected, the handling routine must call
 * WinSetErrorInfo to post the condition.  Error codes for conditions
 * that the handling routine is expected to check include:
 * - PMERR_DEV_FUNC_NOT_INSTALLED
 * - PMERR_INV_HDC
 */
ULONG __cdecl CharStr(HDC hdc, VioPresentationSpace *pPs,
                      LPGridStringRef pStr, PVOID pInstance,
                      ULONG lFunction)
{
    int ctx = F_DbgCtxEnterf(F_DBG_SEC_GRE, F_DBG_LVL_VERBOSE,
                             "[GRE] CharStr(fn=0x%lx)",
                             (unsigned long)lFunction);
    (void)hdc; (void)pPs; (void)pStr; (void)pInstance;
    F_DbgCtxExitf(ctx, "GPI_ERROR (stub)");
    return (ULONG)GPI_ERROR;
}

/*!
 * @brief Dispatch for GreScrollRect — scroll a rectangle of character
 *        cells in a logical video buffer.
 *
 * @param [in] hdc        Device context handle.
 * @param [in] pPs        Pointer to a VioPresentationSpace describing
 *                        the logical video buffer to be scrolled.
 * @param [in] pRect      Pointer to a scroll rectangle reference that
 *                        selects the source and destination cells and
 *                        the scroll direction.
 * @param [in] pInstance  Pointer to instance data.
 * @param [in] lFunction  High-order WORD=flags; low-order
 *                        WORD=NGreScrollRect.
 *
 * @return ULONG result.
 * @retval GPI_ERROR Error.
 *
 * @par EDM2 Reference
 * GreScrollRect (INCL_AVIOP, NGre 0x0000403D):
 * "GreScrollRect scrolls a rectangle of character cells in the
 * logical video buffer described by the presentation space."
 *
 * @par Support
 * | Simulated | Hooked | Chained |
 * |-----------|--------|---------|
 * |    No     |   Can  |   Can   |
 *
 * @par Possible Errors
 * When an error is detected, the handling routine must call
 * WinSetErrorInfo to post the condition.  Error codes for conditions
 * that the handling routine is expected to check include:
 * - CE_INVALID_PRESENTATION_SPACE
 * - PMERR_DEV_FUNC_NOT_INSTALLED
 * - PMERR_INV_HDC
 */
ULONG __cdecl ScrollRect(HDC hdc, VioPresentationSpace *pPs,
                         LPScrollRectRef pRect, PVOID pInstance,
                         ULONG lFunction)
{
    int ctx = F_DbgCtxEnterf(F_DBG_SEC_GRE, F_DBG_LVL_VERBOSE,
                             "[GRE] ScrollRect(fn=0x%lx)",
                             (unsigned long)lFunction);
    (void)hdc; (void)pPs; (void)pRect; (void)pInstance;
    F_DbgCtxExitf(ctx, "GPI_ERROR (stub)");
    return (ULONG)GPI_ERROR;
}

/*!
 * @brief Dispatch for GreUpdateCursor — refresh the displayed cursor
 *        image.
 *
 * @param [in] hdc        Device context handle.
 * @param [in] pPs        Pointer to a VioPresentationSpace describing
 *                        the logical video buffer whose cursor position
 *                        is to be reflected.
 * @param [in] pInstance  Pointer to instance data.
 * @param [in] lFunction  High-order WORD=flags; low-order
 *                        WORD=NGreUpdateCursor.
 *
 * @return ULONG result.
 * @retval GPI_ERROR Error.
 *
 * @par EDM2 Reference
 * GreUpdateCursor (INCL_AVIOP, NGre 0x0000403E):
 * "GreUpdateCursor refreshes the cursor image displayed on the
 * device."
 *
 * @par Support
 * | Simulated | Hooked | Chained |
 * |-----------|--------|---------|
 * |    No     |   Can  |   Can   |
 *
 * @par Possible Errors
 * When an error is detected, the handling routine must call
 * WinSetErrorInfo to post the condition.  Error codes for conditions
 * that the handling routine is expected to check include:
 * - PMERR_DEV_FUNC_NOT_INSTALLED
 * - PMERR_INV_HDC
 */
ULONG __cdecl UpdateCursor(HDC hdc, VioPresentationSpace *pPs,
                           PVOID pInstance, ULONG lFunction)
{
    int ctx = F_DbgCtxEnterf(F_DBG_SEC_GRE, F_DBG_LVL_VERBOSE,
                             "[GRE] UpdateCursor(fn=0x%lx)",
                             (unsigned long)lFunction);
    (void)hdc; (void)pPs; (void)pInstance;
    F_DbgCtxExitf(ctx, "GPI_ERROR (stub)");
    return (ULONG)GPI_ERROR;
}
