#ifndef FS_REGION_HPP
#define FS_REGION_HPP

/*!
 * @class Fs_Region
 * @brief A clipping/visible region stored as an array of RECTL.
 *
 * Represents an OS/2 HRGN. Handle representation is (HRGN)(ULONG)this;
 * Fs_Region* round-trips through HRGN on 32-bit OS/2.  Storage uses
 * DosAllocMem/DosFreeMem exclusively (no C runtime heap, no STL).
 *
 * @par EDM2 Reference
 * "Region functions (INCL_GRE_REGIONS)" category — all entry points are
 * simulated by a handling routine in the graphics engine.
 */
class Fs_Region {
public:
    /*!
     * @brief Construct an empty region.
     * @return Nothing (constructor).
     * @retval (void)  No return value.
     */
    Fs_Region();

    /*!
     * @brief Construct a region containing one rectangle.
     * @param [in] r  Rectangle; coordinates stored as-given, not normalized.
     * @return Nothing (constructor).
     * @retval (void)  No return value.
     */
    explicit Fs_Region(const RECTL &r);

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
    Fs_Region(const Fs_Region &other);

    /*!
     * @brief Destroy the region and release its storage.
     * @return Nothing (destructor).
     * @retval (void)  No return value.
     */
    ~Fs_Region();

    /*!
     * @brief Convert an HRGN handle back to the object pointer.
     * @param [in] hrgn  Handle previously returned by ToHandle().
     * @return Object pointer.
     * @retval NULL     hrgn was 0.
     * @retval non-NULL Valid object pointer.
     */
    static Fs_Region *FromHandle(HRGN hrgn);

    /*!
     * @brief Convert this object to an HRGN handle.
     * @return HRGN handle.
     * @retval non-NULL  Always (this pointer cast to ULONG).
     */
    HRGN ToHandle() const;

    /*!
     * @brief Allocate a new region from a rectangle array.
     * @param [in] cRect    Number of rectangles (may be 0).
     * @param [in] paRects  Rectangle array (NULL permitted when cRect == 0).
     * @return HRGN handle.
     * @retval HRGN_ERROR  Allocation failure or NULL paRects with cRect>0.
     * @retval non-NULL    Valid handle.
     *
     * @par EDM2 Reference
     * GreCreateRectRegion (https://www.edm2.com/index.php/GreCreateRectRegion):
     * "GreCreateRectRegion creates a region by taking the OR of a series
     * of rectangles. When no rectangles are specified (that is, cRect is 0),
     * an empty region is created. If COM_TRANSFORM is not set, the function
     * expects the points to be in device coordinates."
     *
     * @par Simulation support
     * "This function is simulated by a handling routine in the graphics engine."
     */
    static HRGN CreateFromRects(ULONG cRect, const RECTL *paRects);

    /*!
     * @brief Append a rectangle.
     * @param [in] r  Rectangle; stored as-given.
     * @return Nothing.
     * @retval (void)  No return value.
     * @warning Does not normalize; caller must supply a normalized rect.
     */
    void AddRect(const RECTL &r);

    /*!
     * @brief Append all rectangles of another region.
     * @param [in] other  Source region.
     * @return Nothing.
     * @retval (void)  No return value.
     */
    void AddRegion(const Fs_Region &other);

    /*!
     * @brief Replace content with a copy of another region.
     * @param [in] other  Source region.
     * @return Nothing.
     * @retval (void)  No return value.
     * @note If this == &other, the method is a no-op.
     */
    void CopyFrom(const Fs_Region &other);

    /*!
     * @brief Remove all rectangles.
     * @return Nothing.
     * @retval (void)  No return value.
     */
    void Clear();

    /*!
     * @brief Replace content with a normalized rectangle array.
     * @param [in] cRect    Number of rectangles (0 permitted).
     * @param [in] paRects  Source array (NULL permitted only when cRect==0).
     * @return Success indicator.
     * @retval TRUE   Content replaced.
     * @retval FALSE  NULL paRects with cRect>0, or allocation failure.
     *
     * @par EDM2 Reference
     * GreSetRectRegion (https://www.edm2.com/index.php/GreSetRectRegion):
     * "GreSetRectRegion replaces the contents of a region with the specified
     * array of rectangles."
     *
     * @par Simulation support
     * "This function is simulated by a handling routine in the graphics engine."
     */
    BOOL SetFromRects(ULONG cRect, const RECTL *paRects);

    /*!
     * @brief Number of rectangles in the region.
     * @return Count.
     * @retval 0    Empty region.
     * @retval >0   Number of rectangles.
     */
    ULONG Count() const { return m_ulCount; }

    /*!
     * @brief Mutable pointer to the rectangle array.
     * @return Pointer.
     * @retval NULL     Region is empty.
     * @retval non-NULL First rectangle pointer.
     */
    RECTL *Data() { return m_pRects; }

    /*!
     * @brief Const pointer to the rectangle array.
     * @return Pointer.
     * @retval NULL     Region is empty.
     * @retval non-NULL First rectangle pointer.
     */
    const RECTL *Data() const { return m_pRects; }

    /*!
     * @brief Empty-region test.
     * @return Indicator.
     * @retval TRUE   No rectangles.
     * @retval FALSE  At least one rectangle.
     */
    BOOL IsEmpty() const { return m_ulCount == 0; }

    /*!
     * @brief Query the clip-selected flag.
     * @return Flag value.
     * @retval TRUE   Selected as a DC's clip region.
     * @retval FALSE  Not selected.
     *
     * @par EDM2 Reference
     * GreDestroyRegion raises PMERR_REGION_IS_CLIP_REGION for selected regions.
     */
    BOOL IsClipSelected() const { return m_bClipSelected; }

    /*!
     * @brief Set or clear the clip-selected flag.
     * @param [in] b  New flag value.
     * @return Nothing.
     * @retval (void)  No return value.
     */
    void SetClipSelected(BOOL b) { m_bClipSelected = b; }

    /*!
     * @brief Intersect this region with a rectangle (in place).
     * @param [in] r  Rectangle.
     * @return Nothing.
     * @retval (void)  No return value.
     */
    void IntersectRect(const RECTL &r);

    /*!
     * @brief Intersect this region with another region (in place).
     * @param [in] other  Source region.
     * @return Nothing.
     * @retval (void)  No return value.
     */
    void IntersectRegion(const Fs_Region &other);

    /*!
     * @brief Subtract a rectangle from this region (in place).
     * @param [in] r  Rectangle.
     * @return Nothing.
     * @retval (void)  No return value.
     */
    void SubtractRect(const RECTL &r);

    /*!
     * @brief Subtract another region from this region (in place).
     * @param [in] other  Source region.
     * @return Nothing.
     * @retval (void)  No return value.
     */
    void SubtractRegion(const Fs_Region &other);

    /*!
     * @brief Offset every rectangle.
     * @param [in] dx  X delta.
     * @param [in] dy  Y delta.
     * @return Nothing.
     * @retval (void)  No return value.
     *
     * @par EDM2 Reference
     * GreOffsetRegion (https://www.edm2.com/index.php/GreOffsetRegion):
     * "GreOffsetRegion moves the given region by the specified amounts
     * (unless the region is in use as a clipping region when an error is raised)."
     *
     * @par Simulation support
     * "This function is simulated by a handling routine in the graphics engine."
     */
    void Offset(LONG dx, LONG dy);

    /*!
     * @brief Point-in-region test.
     * @param [in] pt  Point.
     * @return Indicator.
     * @retval TRUE   Inside.
     * @retval FALSE  Outside.
     *
     * @par EDM2 Reference
     * GrePtInRegion (https://www.edm2.com/index.php/GrePtInRegion):
     * "GrePtInRegion checks whether a point lies within a region.
     * GrePtInRegion raises an error when hrgn is the handle of the currently
     * selected clip region."
     *
     * @par Simulation support
     * "This function is simulated by a handling routine in the graphics engine."
     */
    BOOL Contains(const POINTL &pt) const;

    /*!
     * @brief Rectangle-overlap test.
     * @param [in] r  Rectangle.
     * @return Indicator.
     * @retval TRUE   Overlap.
     * @retval FALSE  No overlap.
     */
    BOOL Intersects(const RECTL &r) const;

    /*!
     * @brief Compute bounding rectangle and complexity.
     * @param [out] bounds  Receives bounding rectangle; set to {0,0,0,0}
     *                      when region is empty.
     * @return Complexity code.
     * @retval RGN_NULL     Region is empty.
     * @retval RGN_RECT     Exactly one rectangle.
     * @retval RGN_COMPLEX  Two or more rectangles.
     *
     * @par EDM2 Reference
     * GreGetRegionBox (https://www.edm2.com/index.php/GreGetRegionBox):
     * "GreGetRegionBox loads the buffer pointed to by prclRect with the
     * dimensions of the tightest rectangle around the region indicated by
     * hrgn."
     *
     * @par Simulation support
     * "This function is simulated by a handling routine in the graphics engine."
     */
    LONG UpdateBounds(RECTL &bounds) const;

    /*!
     * @brief Enumerate the region's rectangles.
     * @param [in]     prclBound  Optional bounding filter (NULL = all).
     * @param [in,out] pControl   RGNRECT: ircStart, crc, crcReturned, ulDirection.
     * @param [out]    parclRect  Output buffer (NULL = count only).
     * @return Success indicator.
     * @retval TRUE   Enumeration completed.
     * @retval FALSE  pControl is NULL.
     *
     * @par EDM2 Reference
     * GreGetRegionRects (https://www.edm2.com/index.php/GreGetRegionRects):
     * "GreGetRegionRects fills the array pointed to by parclRect with a list
     * of (X,Y) coordinate pairs specifying the rectangles that together define
     * the region associated with hrgn."
     *
     * @warning ulDirection is always set to RECTDIR_LFRT_TOPBOT; other
     *          orderings (RECTDIR_RTLF_*, RECTDIR_*_BOTTOP) are not implemented.
     */
    BOOL EnumRects(const RECTL *prclBound, PRGNRECT pControl,
                   PRECTL parclRect) const;

    /*!
     * @brief Combine two regions into this region.
     * @param [in] s1    First source region.
     * @param [in] s2    Second source region.
     * @param [in] mode  CRGN_COPY / OR / AND / DIFF / XOR.
     * @return Complexity of the result.
     * @retval RGN_NULL     Result is empty.
     * @retval RGN_RECT     One rectangle.
     * @retval RGN_COMPLEX  Two or more rectangles.
     * @retval RGN_ERROR    Unknown mode.
     *
     * @par EDM2 Reference
     * GreCombineRegion (https://www.edm2.com/index.php/GreCombineRegion):
     * "GreCombineRegion combines two regions to make a third. The destination
     * region can be the same as one of the source regions. An error is raised
     * when any one of the specified regions is currently selected as the clip
     * region."
     *
     * @par Simulation support
     * "This function is simulated by a handling routine in the graphics engine."
     */
    LONG Combine(const Fs_Region &s1, const Fs_Region &s2, ULONG mode);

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
     * GreCombineRectRegion (https://www.edm2.com/index.php/GreCombineRectRegion):
     * "GreCombineRectRegion combines a region with a rectangle to make a new
     * region. If COM_TRANSFORM is not set, the function expects the point to
     * be in device coordinates."
     *
     * @par Simulation support
     * "This function is simulated by a handling routine in the graphics engine."
     */
    LONG CombineRect(const Fs_Region &s, const RECTL &r, ULONG mode);

    /*!
     * @brief Geometric equality test.
     * @param [in] other  Comparison region.
     * @return Equality code.
     * @retval EQRGN_EQUAL     Same geometry.
     * @retval EQRGN_NOTEQUAL  Different geometry.
     *
     * @par EDM2 Reference
     * GreEqualRegion (https://www.edm2.com/index.php/GreEqualRegion):
     * "GreEqualRegion returns an integer (lEquality) indicating whether two
     * regions are equal."
     *
     * @par Simulation support
     * "This function is simulated by a handling routine in the graphics engine."
     */
    LONG Equal(const Fs_Region &other) const;

    /*!
     * @brief Rectangle containment test against the whole region.
     * @param [in] r  Rectangle.
     * @return Containment code.
     * @retval RRGN_INSIDE   Fully inside the region.
     * @retval RRGN_PARTIAL  Partially inside.
     * @retval RRGN_OUTSIDE  Fully outside.
     *
     * @par EDM2 Reference
     * GreRectInRegion (https://www.edm2.com/index.php/GreRectInRegion):
     * "GreRectInRegion checks whether any part of a given rectangle lies within
     * the specified region. GreRectInRegion raises an error if hrgn is the
     * handle of the currently selected clip region."
     *
     * @par Simulation support
     * "This function is simulated by a handling routine in the graphics engine."
     */
    LONG RectIn(const RECTL &r) const;

    /*!
     * @brief Deep-copy the region.
     * @return Newly-allocated region; caller owns the result.
     * @retval NULL     Allocation failure.
     * @retval non-NULL Valid copy (not clip-selected).
     */
    Fs_Region *Clone() const;

    /*!
     * @brief Half-open point-in-rectangle test.
     * @param [in] pt  Point.
     * @param [in] r   Rectangle.
     * @return Indicator.
     * @retval TRUE   Inside (left/bottom inclusive, right/top exclusive).
     * @retval FALSE  Outside.
     */
    static BOOL PointInRect(const POINTL &pt, const RECTL &r);

    /*!
     * @brief Normalize a rectangle (swap inverted coordinates).
     * @param [in,out] r  Rectangle.
     * @return Nothing.
     * @retval (void)  No return value.
     */
    static void NormalizeRect(RECTL &r);

private:
    /*!
     * @brief Non-assignable (private assignment, not implemented).
     * @param [in] other  Source (ignored).
     * @return Reference to this (never used).
     * @retval (never)  Not implemented.
     */
    Fs_Region &operator=(const Fs_Region &);

    /*!
     * @brief Grow the rectangle buffer to hold at least cNeeded entries.
     * @param [in] cNeeded  Minimum required capacity.
     * @return Success indicator.
     * @retval TRUE   Buffer grown.
     * @retval FALSE  DosAllocMem failure.
     */
    BOOL Ensure(ULONG cNeeded);

    /*!
     * @brief Intersect two rectangles.
     * @param [in]  a    First rectangle.
     * @param [in]  b    Second rectangle.
     * @param [out] out  Intersection result.
     * @return Indicator.
     * @retval TRUE   Non-empty intersection.
     * @retval FALSE  Empty intersection.
     */
    static BOOL IntersectTwo(const RECTL &a, const RECTL &b, RECTL &out);

    RECTL *m_pRects;         /*!< Rectangle storage (DosAllocMem). */
    ULONG  m_ulCount;        /*!< Number of rectangles in use. */
    ULONG  m_ulAlloc;        /*!< Allocated capacity. */
    BOOL   m_bClipSelected;  /*!< Selected as a DC clip region. */
};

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
                                         ULONG lFunction);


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
                                          ULONG lFunction);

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
                                         PVOID pInstance, ULONG lFunction);

/*!
 * @brief Dispatch for GrePtInRegion — test if a point lies within a region.
 *
 * @param [in] hdc        Device context handle.
 * @param [in] hrgn       Region handle.
 * @param [in] pptlPoint  Pointer to a POINTL structure giving the (x, y)
 *                        point to test, specified in device coordinates.
 * @param [in] pInstance  Pointer to instance data.
 * @param [in] lFunction  High-order WORD=flags; low-order
 *                        WORD=NGrePtInRegion.
 *
 * @return Integer (lInside) indicating whether the point is inside the region.
 * @retval RGN_ERROR    Error.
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
                                       PVOID pInstance, ULONG lFunction);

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
                                         ULONG lFunction);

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
                                              ULONG lFunction);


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
                                          PVOID pInstance, ULONG lFunction);


/**
 * @brief Set a rectangular region.
 *
 * @param[in] hdc   Device context handle.
 * @param[in] hrgn  Region handle.
 * @param[in] prcl  Pointer to a RECTL structure.
 * @param[in] lMode Mode.
 *
 * @return BOOLEAN success indicator.
 *
 * @retval TRUE  Successful.
 * @retval FALSE Error.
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
                                          PVOID pInstance, ULONG lFunction);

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
                                          ULONG lFunction);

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
                                              ULONG lFunction);



/*!
 * @brief Dispatch for GreCombineShortLineRegion — combine a SCANDATA area with a region.
 *
 * @param [in] hdc        Device context handle.
 * @param [in] hrgn       Region handle. An error is raised when this region
 *                        is currently selected as the clip region.
 * @param [in] pScanData  Pointer to a SCANDATA structure representing the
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
                                                   PVOID pInstance, ULONG lFunction);


/*!
 * @brief Dispatch for GreEqualRegion — test whether two regions are identical.
 *
 * @param [in] hdc        Device context handle identifying the device that
 *                        owns both regions.
 * @param [in] hrgnSrc1   First region handle.
 * @param [in] hrgnSrc2   Second region handle.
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
                                        PVOID pInstance, ULONG lFunction);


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
                                        PVOID pInstance, ULONG lFunction);


/**
 * @brief
 *
 * @param[in] a
 * @param[in] b
 * @param[in] c
 *
 * @return 
 *
 * @retval 
 *
 * @note Not found any information yet and not found any driver used it?
 */
ULONG __cdecl SetRegionOwner(ULONG hdc, ULONG hrgn, ULONG lOwner,
                                           ULONG pInstance, ULONG lFunction);



/**
 * @brief
 *
 * @param[in] a
 * @param[in] b
 * @param[in] c
 *
 * @return 
 *
 * @retval 
 *
 * @note Not found any information yet and not found any driver used it?
 */
ULONG __cdecl FrameRegion(ULONG hdc, ULONG hrgn,
                                        ULONG pszl, ULONG pInstance,
                                        ULONG lFunction);

#endif /* FS_REGION_HPP */
