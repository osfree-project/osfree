/*!
 * @file Fs_region.cpp
 * @brief Region DC state implementation.
 */

#include "gre.hpp"
#include "Fs_region.hpp"
#include <string.h>

/*!
 * @brief Construct an empty region.
 * @return Nothing (constructor).
 * @retval (void)  No return value.
 */
Fs_Region::Fs_Region()
    : m_pRects(NULL), m_ulCount(0), m_ulAlloc(0), m_bClipSelected(FALSE) {}

/*!
 * @brief Construct a region containing one rectangle.
 * @param [in] r  Rectangle (stored as-given).
 * @return Nothing (constructor).
 * @retval (void)  No return value.
 */
Fs_Region::Fs_Region(const RECTL &r)
    : m_pRects(NULL), m_ulCount(0), m_ulAlloc(0), m_bClipSelected(FALSE)
{ AddRect(r); }

/*!
 * @brief Construct a region as a deep copy of another region.
 * @param [in] other  Source region.
 * @return Nothing (constructor).
 * @retval (void)  No return value.
 *
 * @note The copy is independent: its own DosAllocMem buffer, its own
 *       rectangle array.  The clip-selected flag is NOT copied — the
 *       copy starts with m_bClipSelected == FALSE, matching Clone().
 */
Fs_Region::Fs_Region(const Fs_Region &other)
    : m_pRects(NULL), m_ulCount(0), m_ulAlloc(0), m_bClipSelected(FALSE)
{
    AddRegion(other);
}

/*!
 * @brief Destroy the region and release its storage.
 * @return Nothing (destructor).
 * @retval (void)  No return value.
 */
Fs_Region::~Fs_Region()
{
    if (m_pRects) { DosFreeMem((PVOID)m_pRects); m_pRects = NULL; }
    m_ulCount = m_ulAlloc = 0;
}

/*!
 * @brief Grow the rectangle buffer.
 * @param [in] cNeeded  Minimum required capacity.
 * @return Success indicator.
 * @retval TRUE   Buffer grown.
 * @retval FALSE  DosAllocMem failure.
 * @note Uses DosAllocMem + memcpy + DosFreeMem to emulate realloc,
 *       because DosAllocMem blocks have no OS/2-side realloc.
 */
BOOL Fs_Region::Ensure(ULONG cNeeded)
{
    if (cNeeded <= m_ulAlloc) return TRUE;
    ULONG cNew = m_ulAlloc ? m_ulAlloc : 4;
    while (cNew < cNeeded) cNew *= 2;
    PVOID pv = NULL;
    if (DosAllocMem(&pv, cNew * sizeof(RECTL),
                    PAG_READ | PAG_WRITE | PAG_COMMIT) != 0) return FALSE;
    if (m_pRects && m_ulCount)
        memcpy(pv, m_pRects, m_ulCount * sizeof(RECTL));
    if (m_pRects) DosFreeMem((PVOID)m_pRects);
    m_pRects = (RECTL *)pv;
    m_ulAlloc = cNew;
    return TRUE;
}

/*!
 * @brief Convert HRGN to Fs_Region pointer.
 * @param [in] hrgn  Handle.
 * @return Object pointer.
 * @retval NULL     hrgn was 0.
 * @retval non-NULL Valid object pointer.
 */
Fs_Region *Fs_Region::FromHandle(HRGN hrgn)
{ return (Fs_Region *)(ULONG)hrgn; }

/*!
 * @brief Convert this object to HRGN.
 * @return HRGN handle.
 * @retval non-NULL  Always.
 */
HRGN Fs_Region::ToHandle() const
{ return (HRGN)(ULONG)this; }

/*!
 * @brief Allocate a new region from a rectangle array.
 * @param [in] cRect    Number of rectangles.
 * @param [in] paRects  Rectangle array.
 * @return HRGN handle.
 * @retval HRGN_ERROR  Allocation failure or NULL paRects with cRect>0.
 * @retval non-NULL    Valid handle.
 *
 * @par EDM2 Reference
 * GreCreateRectRegion — see header.
 */
HRGN Fs_Region::CreateFromRects(ULONG cRect, const RECTL *paRects)
{
    Fs_Region *p = new Fs_Region();
    if (!p) return HRGN_ERROR;
    if (!p->SetFromRects(cRect, paRects)) { delete p; return HRGN_ERROR; }
    return p->ToHandle();
}

/*!
 * @brief Append one rectangle.
 * @param [in] r  Rectangle.
 * @note Silently ignored on allocation failure.
 */
void Fs_Region::AddRect(const RECTL &r)
{ if (!Ensure(m_ulCount + 1)) return; m_pRects[m_ulCount++] = r; }

/*!
 * @brief Append all rectangles of another region.
 * @param [in] other  Source region.
 */
void Fs_Region::AddRegion(const Fs_Region &other)
{ for (ULONG i = 0; i < other.m_ulCount; i++) AddRect(other.m_pRects[i]); }

/*!
 * @brief Replace content with a copy of another region.
 * @param [in] other  Source region.
 */
void Fs_Region::CopyFrom(const Fs_Region &other)
{ if (this == &other) return; Clear(); AddRegion(other); }

/*!
 * @brief Remove all rectangles.
 */
void Fs_Region::Clear() { m_ulCount = 0; }

/*!
 * @brief Replace content with a normalized rectangle array.
 * @param [in] cRect    Number of rectangles.
 * @param [in] paRects  Source array.
 * @return Success indicator.
 * @retval TRUE   Content replaced.
 * @retval FALSE  NULL paRects with cRect>0, or allocation failure.
 *
 * @par EDM2 Reference
 * GreSetRectRegion — see header.
 */
BOOL Fs_Region::SetFromRects(ULONG cRect, const RECTL *paRects)
{
    Clear();
    if (cRect == 0) return TRUE;
    if (!paRects || !Ensure(cRect)) return FALSE;
    for (ULONG i = 0; i < cRect; i++) {
        RECTL r = paRects[i];
        NormalizeRect(r);
        m_pRects[m_ulCount++] = r;
    }
    return TRUE;
}

/*!
 * @brief Half-open point-in-rectangle test.
 * @param [in] pt  Point.
 * @param [in] r   Rectangle.
 * @return Indicator.
 * @retval TRUE   Inside (left/bottom inclusive, right/top exclusive).
 * @retval FALSE  Outside.
 */
BOOL Fs_Region::PointInRect(const POINTL &pt, const RECTL &r)
{ return (pt.x >= r.xLeft && pt.x < r.xRight &&
          pt.y >= r.yBottom && pt.y < r.yTop) ? TRUE : FALSE; }

/*!
 * @brief Normalize a rectangle.
 * @param [in,out] r  Rectangle.
 */
void Fs_Region::NormalizeRect(RECTL &r)
{
    LONG t;
    if (r.xLeft > r.xRight) { t = r.xLeft; r.xLeft = r.xRight; r.xRight = t; }
    if (r.yBottom > r.yTop) { t = r.yBottom; r.yBottom = r.yTop; r.yTop = t; }
}

/*!
 * @brief Intersect two rectangles.
 * @param [in]  a    First rectangle.
 * @param [in]  b    Second rectangle.
 * @param [out] out  Intersection.
 * @return Indicator.
 * @retval TRUE   Non-empty intersection.
 * @retval FALSE  Empty intersection.
 */
BOOL Fs_Region::IntersectTwo(const RECTL &a, const RECTL &b, RECTL &out)
{
    out.xLeft   = (a.xLeft   > b.xLeft)   ? a.xLeft   : b.xLeft;
    out.yBottom = (a.yBottom > b.yBottom) ? a.yBottom : b.yBottom;
    out.xRight  = (a.xRight  < b.xRight)  ? a.xRight  : b.xRight;
    out.yTop    = (a.yTop    < b.yTop)    ? a.yTop    : b.yTop;
    return (out.xLeft < out.xRight && out.yBottom < out.yTop) ? TRUE : FALSE;
}

/*!
 * @brief Intersect this region with a rectangle.
 * @param [in] r  Rectangle.
 */
void Fs_Region::IntersectRect(const RECTL &r)
{
    ULONG out = 0;
    for (ULONG i = 0; i < m_ulCount; i++) {
        RECTL rcl;
        if (IntersectTwo(m_pRects[i], r, rcl)) m_pRects[out++] = rcl;
    }
    m_ulCount = out;
}

/*!
 * @brief Intersect this region with another region.
 * @param [in] other  Source region.
 */
void Fs_Region::IntersectRegion(const Fs_Region &other)
{
    Fs_Region result;
    for (ULONG i = 0; i < m_ulCount; i++)
        for (ULONG j = 0; j < other.m_ulCount; j++) {
            RECTL r;
            if (IntersectTwo(m_pRects[i], other.m_pRects[j], r)) result.AddRect(r);
        }
    CopyFrom(result);
}

/*!
 * @brief Subtract a rectangle from this region.
 * @param [in] r  Rectangle.
 * @note Partial overlaps are split into up to four disjoint rectangles.
 */
void Fs_Region::SubtractRect(const RECTL &r)
{
    if (m_ulCount == 0) return;
    ULONG cMax = m_ulCount * 4 + 1;
    PVOID pv = NULL;
    if (DosAllocMem(&pv, cMax * sizeof(RECTL),
                    PAG_READ | PAG_WRITE | PAG_COMMIT) != 0) return;
    RECTL *pNew = (RECTL *)pv;
    ULONG out = 0;
    for (ULONG i = 0; i < m_ulCount; i++) {
        const RECTL &orig = m_pRects[i];
        RECTL inter;
        if (!IntersectTwo(orig, r, inter)) { pNew[out++] = orig; continue; }
        if (orig.yTop > r.yTop) {
            pNew[out].xLeft=orig.xLeft; pNew[out].yBottom=r.yTop;
            pNew[out].xRight=orig.xRight; pNew[out].yTop=orig.yTop; out++;
        }
        if (orig.yBottom < r.yBottom) {
            pNew[out].xLeft=orig.xLeft; pNew[out].yBottom=orig.yBottom;
            pNew[out].xRight=orig.xRight; pNew[out].yTop=r.yBottom; out++;
        }
        LONG yb = (orig.yBottom > r.yBottom) ? orig.yBottom : r.yBottom;
        LONG yt = (orig.yTop    < r.yTop)    ? orig.yTop    : r.yTop;
        if (yb < yt) {
            if (orig.xLeft < r.xLeft) {
                pNew[out].xLeft=orig.xLeft; pNew[out].yBottom=yb;
                pNew[out].xRight=r.xLeft; pNew[out].yTop=yt; out++;
            }
            if (orig.xRight > r.xRight) {
                pNew[out].xLeft=r.xRight; pNew[out].yBottom=yb;
                pNew[out].xRight=orig.xRight; pNew[out].yTop=yt; out++;
            }
        }
    }
    DosFreeMem((PVOID)m_pRects);
    m_pRects = pNew; m_ulCount = out; m_ulAlloc = cMax;
}

/*!
 * @brief Subtract another region from this region.
 * @param [in] other  Source region.
 */
void Fs_Region::SubtractRegion(const Fs_Region &other)
{ for (ULONG i = 0; i < other.Count(); i++) SubtractRect(other.Data()[i]); }

/*!
 * @brief Offset every rectangle.
 * @param [in] dx  X delta.
 * @param [in] dy  Y delta.
 *
 * @par EDM2 Reference
 * GreOffsetRegion — see header.
 */
void Fs_Region::Offset(LONG dx, LONG dy)
{
    for (ULONG i = 0; i < m_ulCount; i++) {
        m_pRects[i].xLeft   += dx; m_pRects[i].xRight  += dx;
        m_pRects[i].yBottom += dy; m_pRects[i].yTop    += dy;
    }
}

/*!
 * @brief Point-in-region test.
 * @param [in] pt  Point.
 * @return Indicator.
 * @retval TRUE   Inside.
 * @retval FALSE  Outside.
 *
 * @par EDM2 Reference
 * GrePtInRegion — see header.
 */
BOOL Fs_Region::Contains(const POINTL &pt) const
{
    for (ULONG i = 0; i < m_ulCount; i++)
        if (PointInRect(pt, m_pRects[i])) return TRUE;
    return FALSE;
}

/*!
 * @brief Rectangle-overlap test.
 * @param [in] r  Rectangle.
 * @return Indicator.
 * @retval TRUE   Overlap.
 * @retval FALSE  No overlap.
 */
BOOL Fs_Region::Intersects(const RECTL &r) const
{
    for (ULONG i = 0; i < m_ulCount; i++) {
        RECTL t;
        if (IntersectTwo(m_pRects[i], r, t)) return TRUE;
    }
    return FALSE;
}

/*!
 * @brief Compute bounding rectangle and complexity.
 * @param [out] bounds  Bounding rectangle.
 * @return Complexity code.
 * @retval RGN_NULL     Region is empty.
 * @retval RGN_RECT     Exactly one rectangle.
 * @retval RGN_COMPLEX  Two or more rectangles.
 *
 * @par EDM2 Reference
 * GreGetRegionBox — see header.
 */
LONG Fs_Region::UpdateBounds(RECTL &bounds) const
{
    if (m_ulCount == 0) {
        bounds.xLeft = bounds.xRight = 0;
        bounds.yBottom = bounds.yTop = 0;
        return RGN_NULL;
    }
    bounds = m_pRects[0];
    for (ULONG i = 1; i < m_ulCount; i++) {
        if (m_pRects[i].xLeft   < bounds.xLeft)   bounds.xLeft   = m_pRects[i].xLeft;
        if (m_pRects[i].yBottom < bounds.yBottom) bounds.yBottom = m_pRects[i].yBottom;
        if (m_pRects[i].xRight  > bounds.xRight)  bounds.xRight  = m_pRects[i].xRight;
        if (m_pRects[i].yTop    > bounds.yTop)    bounds.yTop    = m_pRects[i].yTop;
    }
    return (m_ulCount == 1) ? RGN_RECT : RGN_COMPLEX;
}

/*!
 * @brief Enumerate the region's rectangles.
 * @param [in]     prclBound  Optional bounding filter (NULL = all).
 * @param [in,out] pControl   RGNRECT.
 * @param [out]    parclRect  Output buffer (NULL = count only).
 * @return Success indicator.
 * @retval TRUE   Enumeration completed.
 * @retval FALSE  pControl is NULL.
 *
 * @par EDM2 Reference
 * GreGetRegionRects — see header.
 *
 * @warning ulDirection always RECTDIR_LFRT_TOPBOT.
 */
BOOL Fs_Region::EnumRects(const RECTL *prclBound, PRGNRECT pControl,
                          PRECTL parclRect) const
{
    if (!pControl) return FALSE;
    ULONG ircStart = pControl->ircStart ? pControl->ircStart : 1;
    ULONG cWritten = 0;
    for (ULONG i = ircStart - 1; i < m_ulCount; i++) {
        RECTL rcl = m_pRects[i];
        if (prclBound) {
            RECTL t;
            if (!IntersectTwo(rcl, *prclBound, t)) continue;
            rcl = t;
        }
        if (!parclRect) cWritten++;
        else if (cWritten < pControl->crc) parclRect[cWritten++] = rcl;
        else break;
    }
    pControl->crcReturned = cWritten;
    pControl->ircStart   += cWritten;
    pControl->ulDirection = RECTDIR_LFRT_TOPBOT;
    return TRUE;
}

/*!
 * @brief Combine two regions into this region.
 * @param [in] s1    First source.
 * @param [in] s2    Second source.
 * @param [in] mode  CRGN_COPY / OR / AND / DIFF / XOR.
 * @return Complexity of the result.
 * @retval RGN_NULL     Result is empty.
 * @retval RGN_RECT     One rectangle.
 * @retval RGN_COMPLEX  Two or more rectangles.
 * @retval RGN_ERROR    Unknown mode.
 *
 * @par EDM2 Reference
 * GreCombineRegion — see header.
 */
LONG Fs_Region::Combine(const Fs_Region &s1, const Fs_Region &s2, ULONG mode)
{
    Fs_Region tmp;
    switch (mode) {
    case CRGN_COPY: tmp.CopyFrom(s1); break;
    case CRGN_OR:
        tmp.CopyFrom(s1);
        for (ULONG j = 0; j < s2.Count(); j++) {
            Fs_Region piece;
            piece.AddRect(s2.Data()[j]);
            piece.SubtractRegion(tmp);
            tmp.AddRegion(piece);
        }
        break;
    case CRGN_AND:
        for (ULONG i = 0; i < s1.Count(); i++)
            for (ULONG j = 0; j < s2.Count(); j++) {
                RECTL r;
                if (IntersectTwo(s1.Data()[i], s2.Data()[j], r)) tmp.AddRect(r);
            }
        break;
    case CRGN_DIFF:
        tmp.CopyFrom(s1); tmp.SubtractRegion(s2); break;
    case CRGN_XOR: {
        Fs_Region a, b;
        a.CopyFrom(s1); a.SubtractRegion(s2);
        b.CopyFrom(s2); b.SubtractRegion(s1);
        tmp.CopyFrom(a); tmp.AddRegion(b);
        break;
    }
    default: return RGN_ERROR;
    }
    CopyFrom(tmp);
    RECTL b;
    return UpdateBounds(b);
}

/*!
 * @brief Combine a region with a rectangle.
 * @param [in] s     Source region.
 * @param [in] r     Rectangle.
 * @param [in] mode  CRGN_COPY / OR / AND / DIFF / XOR.
 * @return Complexity of the result.
 * @retval RGN_NULL     Result is empty.
 * @retval RGN_RECT     One rectangle.
 * @retval RGN_COMPLEX  Two or more rectangles.
 * @retval RGN_ERROR    Unknown mode.
 *
 * @par EDM2 Reference
 * GreCombineRectRegion — see header.
 */
LONG Fs_Region::CombineRect(const Fs_Region &s, const RECTL &r, ULONG mode)
{
    Fs_Region tmp;
    switch (mode) {
    case CRGN_COPY: tmp.AddRect(r); break;
    case CRGN_OR:
        tmp.CopyFrom(s);
        { Fs_Region p; p.AddRect(r); p.SubtractRegion(tmp); tmp.AddRegion(p); }
        break;
    case CRGN_AND:
        for (ULONG i = 0; i < s.Count(); i++) {
            RECTL o;
            if (IntersectTwo(s.Data()[i], r, o)) tmp.AddRect(o);
        }
        break;
    case CRGN_DIFF:
        tmp.CopyFrom(s); tmp.SubtractRect(r); break;
    case CRGN_XOR: {
        Fs_Region a, b;
        a.CopyFrom(s); a.SubtractRect(r);
        b.AddRect(r);  b.SubtractRegion(s);
        tmp.CopyFrom(a); tmp.AddRegion(b);
        break;
    }
    default: return RGN_ERROR;
    }
    CopyFrom(tmp);
    RECTL b;
    return UpdateBounds(b);
}

/*!
 * @brief Geometric equality test.
 * @param [in] other  Comparison region.
 * @return Equality code.
 * @retval EQRGN_EQUAL     Same geometry.
 * @retval EQRGN_NOTEQUAL  Different geometry.
 *
 * @par EDM2 Reference
 * GreEqualRegion — see header.
 */
LONG Fs_Region::Equal(const Fs_Region &other) const
{
    Fs_Region d1 = *this;
    d1.SubtractRegion(other);
    if (!d1.IsEmpty()) return EQRGN_NOTEQUAL;
    Fs_Region d2 = other;
    d2.SubtractRegion(*this);
    return d2.IsEmpty() ? EQRGN_EQUAL : EQRGN_NOTEQUAL;
}

/*!
 * @brief Rectangle containment test.
 * @param [in] r  Rectangle.
 * @return Containment code.
 * @retval RRGN_INSIDE   Fully inside the region.
 * @retval RRGN_PARTIAL  Partially inside.
 * @retval RRGN_OUTSIDE  Fully outside.
 *
 * @par EDM2 Reference
 * GreRectInRegion — see header.
 */
LONG Fs_Region::RectIn(const RECTL &r) const
{
    RECTL nr = r;
    NormalizeRect(nr);
    if (!Intersects(nr)) return RRGN_OUTSIDE;
    Fs_Region p;
    p.AddRect(nr);
    p.SubtractRegion(*this);
    return p.IsEmpty() ? RRGN_INSIDE : RRGN_PARTIAL;
}

/*!
 * @brief Deep-copy the region.
 * @return Newly-allocated region.
 * @retval NULL     Allocation failure.
 * @retval non-NULL Valid copy (not clip-selected).
 */
Fs_Region *Fs_Region::Clone() const
{
    Fs_Region *p = new Fs_Region();
    if (!p) return NULL;
    p->CopyFrom(*this);
    p->m_bClipSelected = FALSE;
    return p;
}


/*!
 * @brief Dispatch for GreGetRegionBox — get the bounding box of a region.
 *
 * @param [in]  hdc        Device context handle.
 * @param [in]  hrgn       Region handle.
 * @param [out] prclRect   Pointer to a RECTL structure that receives the
 *                         dimensions of the tightest rectangle around the
 *                         region indicated by hrgn. The rectangle is always
 *                         returned in device coordinates.
 * @param [in]  pInstance  Pointer to instance data.
 * @param [in]  lFunction  High-order WORD=flags; low-order
 *                         WORD=NGreGetRegionBox.
 *
 * @return Integer (lComplexity) indicating the complexity of the region.
 * @retval RGN_ERROR   Error.
 * @retval RGN_NULL    Null region.
 * @retval RGN_RECT    Rectangular region.
 * @retval RGN_COMPLEX Complex region (more than 1 rectangle).
 *
 * @par EDM2 Reference
 * GreGetRegionBox (https://www.edm2.com/index.php/GreGetRegionBox):
 * "GreGetRegionBox loads the buffer pointed to by prclRect with the
 * dimensions of the tightest rectangle around the region indicated by hrgn.
 * Note that the rectangle is always returned in device coordinates."
 * "GreGetRegionBox raises an error when hrgn is the handle of the
 * currently selected clip region."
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
 * - PMERR_HRGN_BUSY
 * - PMERR_INV_HRGN
 * - PMERR_REGION_IS_CLIP_REGION
 *
 * Refer to the "Error Explanations" section in the Presentation Manager
 * Programming Reference for further explanation.
 *
 * @par Remarks
 * "When the region is empty, the rectangle is returned with the right
 * boundary equal to the left, and the top boundary equal to the bottom."
 * "GreGetRegionBox must return an error when the region indicated by hrgn
 * is selected into the DC as a clip region."
 *
 */
LONG __cdecl GetRegionBox(HDC hdc, HRGN hrgn,
                                         PRECTL prclRect, PVOID pInstance,
                                         ULONG lFunction)
{
    Fs_Region *pRgn = Fs_Region::FromHandle((HRGN)hrgn);
    (void)hdc; (void)pInstance; (void)lFunction;
    if (!pRgn || !prclRect) return RGN_ERROR;
    if (pRgn->IsClipSelected()) return RGN_ERROR;
    return (ULONG)pRgn->UpdateBounds(*prclRect);
}

/*!
 * @brief Dispatch for GreGetRegionRects — enumerate rectangles in a region.
 *
 * @param [in]  hdc            Device context handle.
 * @param [in]  hrgn           Region handle.
 * @param [in]  prclBoundRect  Pointer to a RECTL structure specifying a
 *                             bounding rectangle. Only rectangles
 *                             intersecting this bounding rectangle are
 *                             returned. If this pointer is NULL, all
 *                             rectangles in the region are enumerated.
 *                             If this pointer is not NULL, only rectangles
 *                             that intersect the bounding rectangle are
 *                             returned. Each of these rectangles is the
 *                             intersection of the bounding rectangle with
 *                             a rectangle in the region.
 * @param [in,out] pControl    Pointer to a RGNRECT structure controlling
 *                             the enumeration.
 * @param [out] parclRect      Pointer to an array of RECTL structures
 *                             that receive the rectangles defining the
 *                             region. All rectangle coordinates are
 *                             inclusive at the bottom-left corner, and
 *                             exclusive at the top-right corner. The
 *                             coordinates of the bounding box and the
 *                             rectangles returned will be in device
 *                             coordinates.
 * @param [in]  pInstance      Pointer to instance data.
 * @param [in]  lFunction      High-order WORD=flags; low-order
 *                             WORD=NGreGetRegionRects.
 *
 * @return BOOLEAN success indicator.
 * @retval TRUE   Successful.
 * @retval FALSE  Error.
 *
 * @par EDM2 Reference
 * GreGetRegionRects (https://www.edm2.com/index.php/GreGetRegionRects):
 * "GreGetRegionRects fills the array pointed to by parclRect with a list
 * of (X,Y) coordinate pairs specifying the rectangles that together define
 * the region associated with hrgn."
 * "GreGetRegionRects raises an error when hrgn is the handle of a
 * currently selected clip region."
 * "This function can be used to determine if the banding rectangle is
 * inside, outside, or crossing the device's clip rectangle."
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
 * - PMERR_HRGN_BUSY
 * - PMERR_INV_COORDINATE
 * - PMERR_INV_HRGN
 * - PMERR_INV_RECT
 * - PMERR_INV_REGION_CONTROL
 * - PMERR_REGION_IS_CLIP_REGION
 *
 * Refer to the "Error Explanations" section in the Presentation Manager
 * Programming Reference for further explanation.
 *
 */
BOOL __cdecl GetRegionRects(HDC hdc, HRGN hrgn,
                                          PRECTL prclBoundRect, PRGNRECT pControl,
                                          PRECTL parclRect, PVOID pInstance,
                                          ULONG lFunction)
{
    Fs_Region *pRgn = Fs_Region::FromHandle(hrgn);
    (void)hdc; (void)pInstance; (void)lFunction;
    if (!pRgn) return FALSE;
    if (pRgn->IsClipSelected()) return FALSE;
    return pRgn->EnumRects((const RECTL *)prclBoundRect,
                                   pControl, parclRect);
}


/*!
 * @brief Dispatch for GreOffsetRegion — move a region by specified offsets.
 *
 * @param [in] hdc        Device context handle.
 * @param [in] hrgn       Region handle.
 * @param [in] pdpt       Pointer to a POINTL structure specifying the offset
 *                        by which the region is to be moved, in device
 *                        coordinates:
 *                        - dx: X offset
 *                        - dy: Y offset
 * @param [in] pInstance  Pointer to instance data.
 * @param [in] lFunction  High-order WORD=flags; low-order
 *                        WORD=NGreOffsetRegion.
 *
 * @return BOOLEAN success indicator.
 * @retval TRUE   Successful.
 * @retval FALSE  Error.
 *
 * @par EDM2 Reference
 * GreOffsetRegion (https://www.edm2.com/index.php/GreOffsetRegion):
 * "GreOffsetRegion moves the given region by the specified amounts (unless
 * the region is in use as a clipping region when an error is raised)."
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
 * - PMERR_HRGN_BUSY
 * - PMERR_INV_COORDINATE
 * - PMERR_INV_HRGN
 * - PMERR_REGION_IS_CLIP_REGION
 *
 * Refer to the "Error Explanations" section in the Presentation Manager
 * Programming Reference for further explanation.
 *
 */
BOOL __cdecl OffsetRegion(HDC hdc, HRGN hrgn, PPOINTL pdpt,
                                         PVOID pInstance, ULONG lFunction)
{
    Fs_Region *pRgn = Fs_Region::FromHandle(hrgn);
    PPOINTL pptl = pdpt;
    (void)hdc; (void)pInstance; (void)lFunction;
    if (!pRgn || !pptl) return FALSE;
    if (pRgn->IsClipSelected()) return FALSE;
    pRgn->Offset(pptl->x, pptl->y);
    return TRUE;
}

/*!
 * @brief Dispatch for GrePtInRegion — test if a point lies within a region.
 *
 * @param [in] hdc        Device context handle.
 * @param [in] hrgn       Region handle.
 * @param [in] pptl       Pointer to a POINTL structure giving the (x, y)
 *                        point to test, specified in device coordinates.
 * @param [in] pInstance  Pointer to instance data.
 * @param [in] lFunction  High-order WORD=flags; low-order
 *                        WORD=NGrePtInRegion.
 *
 * @return Integer (lInside) indicating whether the point is inside the region.
 * @retval PRGN_ERROR   Error.
 * @retval PRGN_INSIDE  Point is inside the region.
 * @retval PRGN_OUTSIDE Point is outside the region.
 *
 * @par EDM2 Reference
 * GrePtInRegion (https://www.edm2.com/index.php/GrePtInRegion):
 * "GrePtInRegion checks whether a point lies within a region."
 * "GrePtInRegion raises an error when hrgn is the handle of the currently
 * selected clip region. The point is always expected in device
 * coordinates."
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
 * - PMERR_HRGN_BUSY
 * - PMERR_INV_COORDINATE
 * - PMERR_INV_HRGN
 * - PMERR_INV_RECT
 * - PMERR_REGION_IS_CLIP_REGION
 *
 * Refer to the "Error Explanations" section in the Presentation Manager
 * Programming Reference for further explanation.
 *
 */
LONG __cdecl PtInRegion(HDC hdc, HRGN hrgn, PPOINTL pptl,
                                       PVOID pInstance, ULONG lFunction)
{
    Fs_Region *pRgn = Fs_Region::FromHandle(hrgn);
    (void)hdc; (void)pInstance; (void)lFunction;
    if (!pRgn || !pptl) return PRGN_ERROR;
    if (pRgn->IsClipSelected()) return PRGN_ERROR;
    return (pRgn->Contains(*pptl) ? PRGN_INSIDE : PRGN_OUTSIDE);
}

/*!
 * @brief Dispatch for GreRectInRegion — test if a rectangle lies within a region.
 *
 * @param [in] hdc        Device context handle.
 * @param [in] hrgn       Region handle.
 * @param [in] prclRect   Pointer to a RECTL structure giving the rectangle
 *                        to test, in device coordinates:
 *                        - xLeft:   minimum x-coordinate
 *                        - yBottom: minimum y-coordinate
 *                        - xRight:  maximum x-coordinate (exclusive)
 *                        - yTop:    maximum y-coordinate (exclusive)
 *                        The rectangle passed is considered "exclusive" on
 *                        the right and top sides. If the rectangle represents
 *                        the bounding box of a graphic object to be drawn,
 *                        the drawing might include the right and top sides.
 *                        In this case, the caller should "inflate" the top
 *                        and right sides by one unit in device-coordinate
 *                        space.
 * @param [in] pInstance  Pointer to instance data.
 * @param [in] lFunction  High-order WORD=flags; low-order
 *                        WORD=NGreRectInRegion.
 *
 * @return Integer (lInside) indicating whether the rectangle is inside
 *         the region.
 * @retval RRGN_ERROR   Error.
 * @retval RRGN_INSIDE  All of the rectangle is inside the region.
 * @retval RRGN_PARTIAL Part of the rectangle is inside the region.
 * @retval RRGN_OUTSIDE None of the rectangle is inside the region.
 *
 * @par EDM2 Reference
 * GreRectInRegion (https://www.edm2.com/index.php/GreRectInRegion):
 * "GreRectInRegion checks whether any part of a given rectangle lies
 * within the specified region. GreRectInRegion raises an error if hrgn
 * is the handle of the currently selected clip region."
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
 * - PMERR_HRGN_BUSY
 * - PMERR_INV_COORDINATE
 * - PMERR_INV_HRGN
 * - PMERR_INV_RECT
 * - PMERR_REGION_IS_CLIP_REGION
 *
 * Refer to the "Error Explanations" section in the Presentation Manager
 * Programming Reference for further explanation.
 *
 */
LONG __cdecl RectInRegion(HDC hdc, HRGN hrgn,
                                         PRECTL prclRect, PVOID pInstance,
                                         ULONG lFunction)
{
    Fs_Region *pRgn = Fs_Region::FromHandle(hrgn);
    (void)hdc; (void)pInstance; (void)lFunction;
    if (!pRgn || !prclRect) return RRGN_ERROR;
    if (pRgn->IsClipSelected()) return RRGN_ERROR;
    return pRgn->RectIn(*prclRect);
}

/*!
 * @brief Dispatch for GreCreateRectRegion — create a region from rectangles.
 *
 * @param [in] hdc        Device context handle.
 * @param [in] paRegion   Pointer to an array of RECTL structures defining
 *                        the region. Each rectangle is described by a
 *                        RECTL structure. If COM_TRANSFORM is not set,
 *                        the function expects the points to be in device
 *                        coordinates.
 * @param [in] cRect      Number of rectangles in the region definition.
 *                        If this is 0, an empty region is created.
 * @param [in] pInstance  Pointer to instance data.
 * @param [in] lFunction  High-order WORD=flags; low-order
 *                        WORD=NGreCreateRectRegion.
 *
 * @return Region handle (HRGN) on success, or RGN_ERROR on failure.
 * @retval HRGN       Handle to the newly created region.
 * @retval RGN_ERROR  Error occurred during region creation.
 *
 * @par EDM2 Reference
 * GreCreateRectRegion (https://www.edm2.com/index.php/GreCreateRectRegion):
 * "GreCreateRectRegion creates a region by taking the OR of a series of
 * rectangles. When no rectangles are specified (that is, cRect is 0), an
 * empty region is created."
 * "If COM_TRANSFORM is not set, the function expects the points to be in
 * device coordinates."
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
 * - PMERR_INSUFFICIENT_MEMORY
 * - PMERR_INV_COORDINATE
 * - PMERR_INV_HRGN
 * - PMERR_INV_LENGTH_OR_COUNT
 * - PMERR_INV_RECT
 *
 * Refer to the "Error Explanations" section in the Presentation Manager
 * Programming Reference for further explanation.
 *
 */
HRGN __cdecl CreateRectRegion(HDC hdc, PRECTL paRegion,
                                              LONG cRect, PVOID pInstance,
                                              ULONG lFunction)
{
    (void)hdc; (void)pInstance; (void)lFunction;
    return Fs_Region::CreateFromRects(cRect, (const RECTL *)paRegion);
}

/*!
 * @brief Dispatch for GreDestroyRegion — delete a region.
 *
 * @param [in] hdc        Device context handle.
 * @param [in] hrgn       Region handle to destroy. When a null region is
 *                        specified, the function does not delete any region
 *                        and returns without logging an error.
 * @param [in] pInstance  Pointer to instance data.
 * @param [in] lFunction  High-order WORD=flags; low-order
 *                        WORD=NGreDestroyRegion.
 *
 * @return BOOLEAN success indicator.
 * @retval TRUE   Successful.
 * @retval FALSE  Error.
 *
 * @par EDM2 Reference
 * GreDestroyRegion (https://www.edm2.com/index.php/GreDestroyRegion):
 * "GreDestroyRegion deletes the specified region unless it has been
 * selected as a clipping region. In this case, an error is raised."
 * "When a null region is specified, GreDestroyRegion does not delete any
 * region and returns without logging an error."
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
 * - PMERR_HRGN_BUSY
 * - PMERR_INV_HRGN
 * - PMERR_REGION_IS_CLIP_REGION
 *
 * Refer to the "Error Explanations" section in the Presentation Manager
 * Programming Reference for further explanation.
 *
 */
BOOL __cdecl DestroyRegion(HDC hdc, HRGN hrgn,
                                          PVOID pInstance, ULONG lFunction)
{
    Fs_Region *pRgn = Fs_Region::FromHandle(hrgn);
    (void)hdc; (void)pInstance; (void)lFunction;
    if (!pRgn) return FALSE;
    if (pRgn->IsClipSelected()) return FALSE;
    delete pRgn;
    return TRUE;
}

/*!
 * @brief Dispatch for GreSetRectRegion — set a rectangular region.
 *
 * @param [in] hdc        Device context handle.
 * @param [in] hrgn       Region handle.
 * @param [in] paRegion   Pointer to an array of RECTL structures defining
 *                        the region.
 * @param [in] cRect      Number of rectangles in the region definition.
 * @param [in] pInstance  Pointer to instance data.
 * @param [in] lFunction  High-order WORD=flags; low-order
 *                        WORD=NGreSetRectRegion.
 *
 * @return BOOLEAN success indicator.
 * @retval TRUE   Successful.
 * @retval FALSE  Error.
 *
 * @note If the function returns FALSE, the handling routine must call
 *       WinSetErrorInfo. WinGetLastError may return one of the following
 *       errors:
 *       - PMERR_HRGN_BUSY
 *       - PMERR_INV_COORDINATE
 *       - PMERR_INV_RECT
 */
BOOL __cdecl SetRectRegion(HDC hdc, HRGN hrgn,
                                          PRECTL paRegion, LONG cRect,
                                          PVOID pInstance, ULONG lFunction)
{
    Fs_Region *pRgn = Fs_Region::FromHandle(hrgn);
    (void)hdc; (void)pInstance; (void)lFunction;
    if (!pRgn) return FALSE;
    if (pRgn->IsClipSelected()) return FALSE;
    return pRgn->SetFromRects(cRect, (const RECTL *)paRegion);
}

/*!
 * @brief Dispatch for GreCombineRegion — combine two regions into a third.
 *
 * @param [in] hdc        Device context handle.
 * @param [in] hrgnDst    Destination region handle. May be the same as one
 *                        of the source regions.
 * @param [in] hrgnSrc1   First source region handle.
 * @param [in] hrgnSrc2   Second source region handle.
 * @param [in] cmdMode    Method of combination:
 *                        - CRGN_OR:   union of hrgnSrc1 and hrgnSrc2
 *                        - CRGN_COPY: uses hrgnSrc1 only; hrgnSrc2 is ignored
 *                        - CRGN_XOR:  symmetric difference of hrgnSrc1
 *                                     and hrgnSrc2
 *                        - CRGN_AND:  intersection of hrgnSrc1 and hrgnSrc2
 *                        - CRGN_DIFF: hrgnSrc1 and not hrgnSrc2
 * @param [in] pInstance  Pointer to instance data.
 * @param [in] lFunction  High-order WORD=flags; low-order
 *                        WORD=NGreCombineRegion.
 *
 * @return Integer (lComplexity) indicating the complexity of the resulting
 *         region.
 * @retval RGN_ERROR   Error.
 * @retval RGN_NULL    Null region.
 * @retval RGN_RECT    Rectangular region.
 * @retval RGN_COMPLEX Complex region (more than 1 rectangle).
 *
 * @par EDM2 Reference
 * GreCombineRegion (https://www.edm2.com/index.php/GreCombineRegion):
 * "GreCombineRegion combines two regions to make a third. The destination
 * region can be the same as one of the source regions."
 * "An error is raised when any one of the specified regions is currently
 * selected as the clip region. All source and target regions must be of
 * the same device class."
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
 * - PMERR_HRGN_BUSY
 * - PMERR_INSUFFICIENT_MEMORY
 * - PMERR_INV_COORDINATE
 * - PMERR_INV_HRGN
 * - PMERR_INV_LENGTH_OR_COUNT
 * - PMERR_INV_RECT
 * - PMERR_REGION_IS_CLIP_REGION
 *
 * Refer to the "Error Explanations" section in the Presentation Manager
 * Programming Reference for further explanation.
 *
 */
LONG __cdecl CombineRegion(HDC hdc, HRGN hrgnDst,
                                          HRGN hrgnSrc1, HRGN hrgnSrc2,
                                          LONG cmdMode, PVOID pInstance,
                                          ULONG lFunction)
{
    Fs_Region *pDst = Fs_Region::FromHandle(hrgnDst);
    Fs_Region *pS1  = Fs_Region::FromHandle(hrgnSrc1);
    Fs_Region *pS2  = Fs_Region::FromHandle(hrgnSrc2);
    (void)hdc; (void)pInstance; (void)lFunction;
    if (!pDst || !pS1 || !pS2) return RGN_ERROR;
    if (pDst->IsClipSelected() || pS1->IsClipSelected() || pS2->IsClipSelected())
        return RGN_ERROR;
    return pDst->Combine(*pS1, *pS2, cmdMode);
}

/*!
 * @brief Dispatch for GreCombineRectRegion — combine a region with a rectangle.
 *
 * @param [in] hdc        Device context handle.
 * @param [in] hrgnDst    Destination region handle. May be the same as the
 *                        source region.
 * @param [in] prclRect   Pointer to a RECTL structure defining the
 *                        rectangle. If COM_TRANSFORM is not set, the
 *                        function expects the rectangle to be in device
 *                        coordinates.
 * @param [in] hrgnSrc    Source region handle.
 * @param [in] cmdMode    Method of combination:
 *                        - CRGN_OR:   union of hrgnSrc and prclRect
 *                        - CRGN_COPY: uses prclRect only; the hrgnSrc
 *                                     parameter is ignored
 *                        - CRGN_XOR:  symmetric difference of hrgnSrc
 *                                     and prclRect
 *                        - CRGN_AND:  intersection of hrgnSrc and prclRect
 *                        - CRGN_DIFF: hrgnSrc and not prclRect
 * @param [in] pInstance  Pointer to instance data.
 * @param [in] lFunction  High-order WORD=flags; low-order
 *                        WORD=NGreCombineRectRegion.
 *
 * @return Integer (lComplexity) indicating the complexity of the resulting
 *         region.
 * @retval RGN_ERROR   Error.
 * @retval RGN_NULL    Null region.
 * @retval RGN_RECT    Rectangular region.
 * @retval RGN_COMPLEX Complex region (more than one rectangle).
 *
 * @par EDM2 Reference
 * GreCombineRectRegion (https://www.edm2.com/index.php/GreCombineRectRegion):
 * "GreCombineRectRegion combines a region with a rectangle to make a new
 * region."
 * "If COM_TRANSFORM is not set, the function expects the point to be in
 * device coordinates."
 * "The destination region can be the same as the source region."
 * "An error is raised if either of the regions specified is currently
 * selected as the clip region. The source and destination regions must be
 * of the same device class."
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
 * - PMERR_HRGN_BUSY
 * - PMERR_INSUFFICIENT_MEMORY
 * - PMERR_INV_COORDINATE
 * - PMERR_INV_HRGN
 * - PMERR_INV_RECT
 * - PMERR_INV_REGION_MIX_MODE
 * - PMERR_REGION_IS_CLIP_REGION
 *
 * Refer to the "Error Explanations" section in the Presentation Manager
 * Programming Reference for further explanation.
 *
 */
LONG __cdecl CombineRectRegion(HDC hdc, HRGN hrgnDst,
                                              PRECTL prclRect, HRGN hrgnSrc,
                                              LONG cmdMode, PVOID pInstance,
                                              ULONG lFunction)
{
    Fs_Region *pDst = Fs_Region::FromHandle(hrgnDst);
    Fs_Region *pSrc = Fs_Region::FromHandle(hrgnSrc);
    (void)hdc; (void)pInstance; (void)lFunction;
    if (!pDst || !pSrc || !prclRect) return RGN_ERROR;
    if (pDst->IsClipSelected() || pSrc->IsClipSelected())
        return RGN_ERROR;
    return pDst->CombineRect(*pSrc, *prclRect, cmdMode);
}

/*!
 * @brief Dispatch for GreCombineShortLineRegion — combine a SCANDATA area with a region.
 *
 * @param [in] hdc        Device context handle.
 * @param [in] hrgn       Region handle. An error is raised when this region
 *                        is currently selected as the clip region.
 * @param [in] psl        Pointer to a SCANDATA structure representing the
 *                        area between polyshortline pairs to be ORed into
 *                        the region:
 *                        - pslFirstLeft:  pointer to left end of first polyshortline
 *                        - pslLastLeft:   pointer to left end of last polyshortline
 *                        - pslFirstRight: pointer to right edge of first polyshortline
 *                        - pslLastRight:  pointer to right edge of last polyshortline
 *                        - c:             number of scan lines
 *                        - rclBound:      RECTL structure defining the bounding rectangle
 *                        - slh:           SHORTLINEHEADER structure (line style, format,
 *                                         start/stop positions, left/right edges,
 *                                         pointers to next/prev shortline)
 *                        - ax:            array of X values as device coordinates
 *                        This structure is a discrete representation of a curve
 *                        that starts at point (x0, y0) and ends at point (x1, y1).
 *                        For each of the (y1-y0+1) rows, there is exactly one X
 *                        value contained in the ax array. The final point in the
 *                        series is not drawn.
 *                        The function always expects the points in the shortlines
 *                        to be in device coordinates.
 * @param [in] pInstance  Pointer to instance data.
 * @param [in] lFunction  High-order WORD=flags; low-order
 *                        WORD=NGreCombineShortLineRegion.
 *
 * @return BOOLEAN success indicator.
 * @retval TRUE   Successful.
 * @retval FALSE  Error.
 *
 * @par EDM2 Reference
 * GreCombineShortLineRegion (https://www.edm2.com/index.php/GreCombineShortLineRegion):
 * "GreCombineShortLineRegion combines an area lying between polyshortline
 * pairs, which is represented by a SCANDATA structure, with a region."
 * "The pScanData parameter is ORed into the region."
 * "This function is used to build regions for path simulation."
 * "The function always expects the points in the shortlines to be in
 * device coordinates."
 * "An error is raised when the region specified is currently selected as
 * the clip region."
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
 * - PMERR_HRGN_BUSY
 * - PMERR_INSUFFICIENT_MEMORY
 * - PMERR_INV_HRGN
 * - PMERR_REGION_IS_CLIP_REGION
 *
 * Refer to the "Error Explanations" section in the Presentation Manager
 * Programming Reference for further explanation.
 *
 */
BOOL __cdecl CombineShortLineRegion(HDC hdc, HRGN hrgn,
                                                   PSCANDATA psl,
                                                   PVOID pInstance, ULONG lFunction)
{
    (void)hdc; (void)hrgn; (void)psl; (void)pInstance; (void)lFunction;
    return FALSE;
}

/*!
 * @brief Dispatch for GreEqualRegion — test whether two regions are identical.
 *
 * @param [in] hdc        Device context handle identifying the device that
 *                        owns both regions.
 * @param [in] hrgn1      First region handle.
 * @param [in] hrgn2      Second region handle.
 * @param [in] pInstance  Pointer to instance data.
 * @param [in] lFunction  High-order WORD=flags; low-order
 *                        WORD=NGreEqualRegion.
 *
 * @return Integer (lEquality) indicating whether the regions are equal.
 * @retval EQRGN_EQUAL    Regions are equal.
 * @retval EQRGN_ERROR    Error.
 * @retval EQRGN_NOTEQUAL Regions are not equal.
 *
 * @par EDM2 Reference
 * GreEqualRegion (https://www.edm2.com/index.php/GreEqualRegion):
 * "GreEqualRegion checks whether two regions, owned by the device that is
 * identified by hdc, are identical."
 * "An error is raised when either region is currently selected as the
 * clip region."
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
 * - PMERR_HRGN_BUSY
 * - PMERR_INV_HRGN
 * - PMERR_REGION_IS_CLIP_REGION
 *
 * Refer to the "Error Explanations" section in the Presentation Manager
 * Programming Reference for further explanation.
 *
 */
LONG __cdecl EqualRegion(HDC hdc, HRGN hrgn1, HRGN hrgn2,
                                        PVOID pInstance, ULONG lFunction)
{
    Fs_Region *p1 = Fs_Region::FromHandle(hrgn1);
    Fs_Region *p2 = Fs_Region::FromHandle(hrgn2);
    (void)hdc; (void)pInstance; (void)lFunction;
    if (!p1 || !p2) return EQRGN_ERROR;
    if (p1->IsClipSelected() || p2->IsClipSelected())
        return EQRGN_ERROR;
    return p1->Equal(*p2);
}

/*!
 * @brief Dispatch for GrePaintRegion — paint a region using current area colors.
 *
 * @param [in] hdc        Device context handle.
 * @param [in] hrgn       Region handle to paint.
 * @param [in] pInstance  Pointer to instance data.
 * @param [in] lFunction  High-order WORD=flags; low-order
 *                        WORD=NGrePaintRegion.
 *
 * @return Integer (cHits) indicating correlation/error status.
 * @retval GPI_OK    Successful.
 * @retval GPI_HITS  Successful with correlation hit (returned by display
 *                   drivers when the correlation flag is ON, and a hit
 *                   is detected).
 * @retval GPI_ERROR Error.
 *
 * @par EDM2 Reference
 * GrePaintRegion (https://www.edm2.com/index.php/GrePaintRegion):
 * "GrePaintRegion paints the specified region by using the current area
 * foreground and background colors."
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
 * - PMERR_HDC_BUSY
 * - PMERR_HRGN_BUSY
 * - PMERR_INV_HDC
 * - PMERR_INV_HRGN
 * - PMERR_INV_IN_AREA
 * - PMERR_INV_IN_PATH
 * - PMERR_REGION_IS_CLIP_REGION
 *
 * Refer to the "Error Explanations" section in the Presentation Manager
 * Programming Reference for further explanation.
 *
 * @par Remarks
 * "Mixing is controlled only by the area foreground mix."
 * "GrePaintRegion returns an error when the region is currently selected
 * as a clip region."
 * "If the preprocessor in the graphics engine receives a GrePaintRegion
 * call for a null region, the preprocessor returns GPI_OK and does not
 * forward the call through the dispatch table to the handling routine."
 * "Presentation drivers for devices that do not support BitBlt operations
 * (for example, vector devices such as plotters) do not hook this
 * function. Such drivers hook only the function to return an error code."
 *
 */
LONG __cdecl PaintRegion(HDC hdc, HRGN hrgn,
                                        PVOID pInstance, ULONG lFunction)
{
    Fs_Dc *pDc = g_greDcs.Find(hdc);
    Fs_Region *pRgn = Fs_Region::FromHandle(hrgn);
    (void)pInstance; (void)lFunction;
    if (!pDc || !pRgn) return GPI_ERROR;
    if (pRgn->IsClipSelected()) return GPI_ERROR;
    return GPI_OK;
}

/*!
 * @brief Dispatch for GreSetRegionOwner — set the owner of a region.
 *
 * @param [in] hdc        Device context handle.
 * @param [in] hrgn       Region handle.
 * @param [in] lOwner     Owner value to associate with the region.
 * @param [in] pInstance  Pointer to instance data.
 * @param [in] lFunction  High-order WORD=flags; low-order
 *                        WORD=NGreSetRegionOwner.
 *
 * @return BOOLEAN success indicator.
 * @retval TRUE   Successful.
 * @retval FALSE  Error.
 *
 * @note Not found any information yet and not found any driver used it?
 */
ULONG __cdecl SetRegionOwner(ULONG hdc, ULONG hrgn, ULONG lOwner,
                                           ULONG pInstance, ULONG lFunction)
{
    Fs_Region *pRgn = Fs_Region::FromHandle((HRGN)hrgn);
    (void)hdc; (void)lOwner; (void)pInstance; (void)lFunction;
    if (!pRgn) return (ULONG)FALSE;
    return (ULONG)TRUE;
}

/*!
 * @brief Dispatch for GreFrameRegion — frame a region.
 *
 * @param [in] hdc        Device context handle.
 * @param [in] hrgn       Region handle.
 * @param [in] pszl       Pointer to a SIZEL structure.
 * @param [in] pInstance  Pointer to instance data.
 * @param [in] lFunction  High-order WORD=flags; low-order
 *                        WORD=NGreFrameRegion.
 *
 * @return Integer (cHits) indicating correlation/error status.
 * @retval GPI_OK    Successful.
 * @retval GPI_ERROR Error.
 *
 * @note Not found any information yet and not found any driver used it?
 */
ULONG __cdecl FrameRegion(ULONG hdc, ULONG hrgn,
                                        ULONG pszl, ULONG pInstance,
                                        ULONG lFunction)
{
    Fs_Dc *pDc = g_greDcs.Find(hdc);
    Fs_Region *pRgn = Fs_Region::FromHandle((HRGN)hrgn);
    (void)pszl; (void)pInstance; (void)lFunction;
    if (!pDc || !pRgn) return (ULONG)GPI_ERROR;
    if (pRgn->IsClipSelected()) return (ULONG)GPI_ERROR;
    return (ULONG)GPI_OK;
}
