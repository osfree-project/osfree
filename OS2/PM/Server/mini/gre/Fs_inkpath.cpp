/*!
 * @file Fs_inkpath.cpp
 * @brief Ink path DC state implementation.
 */

#include "gre.hpp"
#include "Fs_inkpath.hpp"

/*!
 * @brief Dispatch for GreBeginInkPath — begin an ink path.
 *
 * @param [in] a          Device context handle.
 * @param [in] b          Argument 1 (long).
 * @param [in] c          Argument 2 (ulong).
 * @param [in] pInstance  Pointer to instance data.
 * @param [in] lFunction  High-order WORD=flags; low-order
 *                        WORD=NGreBeginInkPath (0x4259).
 *
 * @return BOOLEAN success indicator.
 * @retval TRUE   Successful.
 * @retval FALSE  Error.
 *
 * @note EDM2 page not found. Arguments b and c are undocumented.
 */
ULONG __cdecl BeginInkPath(ULONG a, ULONG b, ULONG c, ULONG pInstance,
                           ULONG lFunction)
{
    int ctx = F_DbgCtxEnterf(F_DBG_SEC_GRE, F_DBG_LVL_VERBOSE,
                             "[GRE] BeginInkPath(fn=0x%lx)",
                             (unsigned long)lFunction);
    (void)a; (void)b; (void)c; (void)pInstance;
    F_DbgCtxExitf(ctx, "GPI_ERROR (stub)");
    return (ULONG)GPI_ERROR;
}

/*!
 * @brief Dispatch for GreEndInkPath — end an ink path.
 *
 * @param [in] a          Device context handle.
 * @param [in] b          Argument 1 (ulong).
 * @param [in] pInstance  Pointer to instance data.
 * @param [in] lFunction  High-order WORD=flags; low-order
 *                        WORD=NGreEndInkPath (0x425A).
 *
 * @return BOOLEAN success indicator.
 * @retval TRUE   Successful.
 * @retval FALSE  Error.
 *
 * @note EDM2 page not found; error list not verified and therefore
 *       left undocumented.
 */
ULONG __cdecl EndInkPath(ULONG a, ULONG b, ULONG pInstance, ULONG lFunction)
{
    int ctx = F_DbgCtxEnterf(F_DBG_SEC_GRE, F_DBG_LVL_VERBOSE,
                             "[GRE] EndInkPath(fn=0x%lx)",
                             (unsigned long)lFunction);
    (void)a; (void)b; (void)pInstance;
    F_DbgCtxExitf(ctx, "GPI_ERROR (stub)");
    return (ULONG)GPI_ERROR;
}

/*!
 * @brief Dispatch for GreStrokeInkPath — stroke an ink path.
 *
 * @param [in] a          Device context handle.
 * @param [in] b          Argument 1 (long).
 * @param [in] c          Argument 2 (long).
 * @param [in] d          Pointer to POINTL array.
 * @param [in] e          Argument 3 (ulong).
 * @param [in] pInstance  Pointer to instance data.
 * @param [in] lFunction  High-order WORD=flags; low-order
 *                        WORD=NGreStrokeInkPath (0x425B).
 *
 * @return BOOLEAN success indicator.
 * @retval TRUE   Successful.
 * @retval FALSE  Error.
 *
 * @note EDM2 page not found; error list not verified and therefore
 *       left undocumented.
 */
ULONG __cdecl StrokeInkPath(ULONG a, ULONG b, ULONG c, ULONG d, ULONG e,
                            ULONG pInstance, ULONG lFunction)
{
    int ctx = F_DbgCtxEnterf(F_DBG_SEC_GRE, F_DBG_LVL_VERBOSE,
                             "[GRE] StrokeInkPath(fn=0x%lx)",
                             (unsigned long)lFunction);
    (void)a; (void)b; (void)c; (void)d; (void)e; (void)pInstance;
    F_DbgCtxExitf(ctx, "GPI_ERROR (stub)");
    return (ULONG)GPI_ERROR;
}
