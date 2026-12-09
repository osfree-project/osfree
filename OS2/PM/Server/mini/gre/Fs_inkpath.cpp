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
GRE_STUB_5 (BeginInkPath)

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
GRE_STUB_4 (EndInkPath)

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
GRE_STUB_7 (StrokeInkPath)
