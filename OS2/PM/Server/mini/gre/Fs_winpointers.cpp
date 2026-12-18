/*!
 * @file Fs_winpointers.cpp
 * @brief Pointer / cursor DC state implementation.
 */

#include "gre.hpp"
#include "Fs_winpointers.hpp"

/*!
 * @brief Dispatch for GreDeviceSetPointer.
 *
 * @param [in] a          Argument 1.  No verifiable EDM2 source found.
 * @param [in] b          Argument 2.  No verifiable EDM2 source found.
 * @param [in] pInstance  Pointer to instance data.
 * @param [in] lFunction  High-order WORD=flags; low-order
 *                        WORD=NGreDeviceSetPointer.
 *
 * @return LONG result.
 * @retval GPI_ERROR Error.
 *
 * @note Not found any information yet and not found any driver used it?
 */
LONG __cdecl DeviceSetPointer(HDC a, PHWSETPTRIN b, PVOID pInstance,
                              ULONG lFunction)
{
    int ctx = F_DbgCtxEnterf(F_DBG_SEC_GRE, F_DBG_LVL_VERBOSE,
                             "[GRE] DeviceSetPointer(fn=0x%lx)",
                             (unsigned long)lFunction);
    (void)a; (void)b; (void)pInstance;
    F_DbgCtxExitf(ctx, "GPI_ERROR (stub)");
    return (LONG)GPI_ERROR;
}

/*!
 * @brief Dispatch for GreSetColorCursor — set the bitmaps that define a color cursor.
 *
 * @param [in] hdc           Device context handle.
 * @param [in] pPointerInfo  Pointer to a pointer information structure.
 * @param [in] pInstance     Pointer to instance data.
 * @param [in] lFunction     High-order WORD=flags; low-order
 *                           WORD=NGreSetColorCursor.
 *
 * @return BOOLEAN success indicator.
 * @retval TRUE   Successful.
 * @retval FALSE  Error.
 *
 * @par EDM2 Reference
 * GreSetColorCursor (https://www.edm2.com/index.php/GreSetColorCursor):
 * "GreSetColorCursor sets the bit maps that define a color cursor or pointer."
 *
 *
 * @par Support
 * | Simulated | Hooked  | Chained |
 * |-----------|---------|---------|
 * | Yes(oth)  |Must(dsp)|   Can   |
 *
 * @par Possible Errors
 * When an error is detected, the handling routine must call WinSetErrorInfo
 * to post the condition. Error codes for conditions that the handling
 * routine is expected to check include:
 * - PMERR_DEV_FUNC_NOT_INSTALLED
 * - PMERR_INV_COORDINATE
 * - PMERR_INV_CURSOR_BITMAP
 * - PMERR_INV_HDC
 *
 * Refer to the "Error Explanations" section in the Presentation Manager
 * Programming Reference for further explanation.
 *
 * @par Remarks
 * "The handling routine in the presentation driver updates its copy of the
 * pointer definition to that identified by pPointerInfo."
 *
 */
BOOL __cdecl SetColorCursor(HDC hdc, PPOINTERINFO pPointerInfo,
                            PVOID pInstance, ULONG lFunction)
{
    int ctx = F_DbgCtxEnterf(F_DBG_SEC_GRE, F_DBG_LVL_VERBOSE,
                             "[GRE] SetColorCursor(fn=0x%lx)",
                             (unsigned long)lFunction);
    (void)hdc; (void)pPointerInfo; (void)pInstance;
    F_DbgCtxExitf(ctx, "GPI_ERROR (stub)");
    return (BOOL)GPI_ERROR;
}

