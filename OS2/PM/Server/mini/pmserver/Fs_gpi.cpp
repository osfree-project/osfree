/*!
 * @file Fs_gpi.cpp
 * @brief Server-side GPI drawing helpers for standard window controls.
 */
#include "pmserver.hpp"
#include "Fs_gpi.hpp"

#include <string.h>

/*!
 * @brief Set the foreground line and area bundle colour on a DC.
 * @param [in] hdc     Device context.
 * @param [in] lColor  Colour in 0x00BBGGRR or a negative SYSCLR_* index.
 */
void SrvSetColor(HDC hdc, LONG lColor)
{
    LINEBUNDLE lb;
    AREABUNDLE ab;

    memset(&lb, 0, sizeof(lb));
    lb.lColor = lColor;
    GreSetAttributes(hdc, PRIM_LINE, 0L, LBB_COLOR, &lb);

    memset(&ab, 0, sizeof(ab));
    ab.lColor = lColor;
    GreSetAttributes(hdc, PRIM_AREA, 0L, ABB_COLOR, &ab);
}

/*!
 * @brief Fill the whole window rectangle with lColor.
 * @param [in] hdc     Device context.
 * @param [in] cx      Width in pels.
 * @param [in] cy      Height in pels.
 * @param [in] lColor  Colour in 0x00BBGGRR or a negative SYSCLR_* index.
 */
void SrvFillWindow(HDC hdc, LONG cx, LONG cy, LONG lColor)
{
    POINTL    ptl00;
    BOXPARAMS box;

    SrvSetColor(hdc, lColor);

    ptl00.x = 0;
    ptl00.y = 0;
    GreSetCurrentPosition(hdc, &ptl00);

    box.ptl.x   = cx;
    box.ptl.y   = cy;
    box.sizl.cx = 0;
    box.sizl.cy = 0;
    GreBoxInterior(hdc, &box);
}

/*!
 * @brief Outline the whole window rectangle with lColor.
 * @param [in] hdc     Device context.
 * @param [in] cx      Width in pels.
 * @param [in] cy      Height in pels.
 * @param [in] lColor  Colour in 0x00BBGGRR or a negative SYSCLR_* index.
 */
void SrvFrameWindow(HDC hdc, LONG cx, LONG cy, LONG lColor)
{
    POINTL    ptl00;
    BOXPARAMS box;

    SrvSetColor(hdc, lColor);

    ptl00.x = 0;
    ptl00.y = 0;
    GreSetCurrentPosition(hdc, &ptl00);

    box.ptl.x   = cx;
    box.ptl.y   = cy;
    box.sizl.cx = 0;
    box.sizl.cy = 0;
    GreBoxBoundary(hdc, &box);
}

/*!
 * @brief Draw one straight line, colour already set by the caller.
 *
 * GrePolyLine draws starting from the DC's current position, so we
 * move to (x0, y0) via GreSetCurrentPosition first and pass the single
 * endpoint (x1, y1) to GrePolyLine.
 *
 * @param [in] hdc  Device context.
 * @param [in] x0   Start X.
 * @param [in] y0   Start Y.
 * @param [in] x1   End X.
 * @param [in] y1   End Y.
 */
void SrvDrawLine(HDC hdc, LONG x0, LONG y0, LONG x1, LONG y1)
{
    POINTL pt0, pt1;

    pt0.x = x0; pt0.y = y0;
    GreSetCurrentPosition(hdc, &pt0);

    pt1.x = x1; pt1.y = y1;
    GrePolyLine(hdc, &pt1, 1);
}
