/*!
 * @file Fs_gpi.hpp
 * @brief Server-side GPI drawing helpers for standard window controls.
 */
#ifndef FS_GPI_HPP
#define FS_GPI_HPP

/*!
 * @brief Set the foreground line and area bundle colour on a DC.
 * @param [in] hdc     Device context.
 * @param [in] lColor  Colour in 0x00BBGGRR or a negative SYSCLR_* index.
 */
void SrvSetColor(HDC hdc, LONG lColor);

/*!
 * @brief Fill the whole window rectangle with lColor.
 * @param [in] hdc     Device context.
 * @param [in] cx      Width in pels.
 * @param [in] cy      Height in pels.
 * @param [in] lColor  Colour in 0x00BBGGRR or a negative SYSCLR_* index.
 */
void SrvFillWindow(HDC hdc, LONG cx, LONG cy, LONG lColor);

/*!
 * @brief Outline the whole window rectangle with lColor.
 * @param [in] hdc     Device context.
 * @param [in] cx      Width in pels.
 * @param [in] cy      Height in pels.
 * @param [in] lColor  Colour in 0x00BBGGRR or a negative SYSCLR_* index.
 */
void SrvFrameWindow(HDC hdc, LONG cx, LONG cy, LONG lColor);

/*!
 * @brief Draw one straight line, colour already set by the caller.
 * @param [in] hdc  Device context.
 * @param [in] x0   Start X.
 * @param [in] y0   Start Y.
 * @param [in] x1   End X.
 * @param [in] y1   End Y.
 */
void SrvDrawLine(HDC hdc, LONG x0, LONG y0, LONG x1, LONG y1);

#endif /* FS_GPI_HPP */
