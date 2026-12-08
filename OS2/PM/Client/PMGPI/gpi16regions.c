/*!
   @file

   @ingroup pm

   @brief Presentation Manager 16-bit Graphics Programming Interface

   (c) osFree Project 2002-2008, <http://www.osFree.org>
   for licence see licence.txt in root directory, or project website

   @author Yuri Prokushev (yuri.prokushev@gmail.com)

*/

#ifndef GPI16REGIONS_INCLUDED
#define GPI16REGIONS_INCLUDED

/*!
 * @brief 16-bit forwarder for GpiCombineRegion.
 *
 * Combines two regions to form a third region.
 *
 * @param [in] a  Presentation-space handle (HPS).
 * @param [in] b  Destination region handle (HRGN). The handle of the region
 *                that is to receive the result of the combination.
 * @param [in] c  Source region 1 handle (HRGN).
 * @param [in] d  Source region 2 handle (HRGN).
 * @param [in] e  Combine mode (LONG). Specifies how the two source regions
 *                are to be combined (e.g., CRGN_AND, CRGN_OR, CRGN_SUBTRACT,
 *                CRGN_DIFF, CRGN_XOR).
 * @return Region complexity or error indicator.
 * @retval RGN_ERROR   Error occurred.
 * @retval RGN_NULL    Empty region.
 * @retval RGN_SIMPLE  Simple region (a single rectangle).
 * @retval RGN_COMPLEX Complex region (more than one rectangle).
 */
EXTERN LONG APIENTRY16 GPICOMBINEREGION(HPS a, HRGN b, HRGN c, HRGN d, LONG e)
{
#ifdef BIT32
	return GpiCombineRegion(a, b, c, d, e);
#else
	return unimplemented(__FUNCTION__);
#endif
}

/*!
 * @brief 16-bit forwarder for GpiCreateRegion.
 *
 * Creates a region from an array of rectangles.
 *
 * @param [in] a  Presentation-space handle (HPS).
 * @param [in] b  Count of rectangles (LONG). The number of rectangles in
 *                the array. If zero, an empty region is created.
 * @param [in] c  Array of rectangles (PRECTL). The rectangles defining the
 *                region in world coordinates.
 * @return Region handle or error indicator.
 * @retval NULLHANDLE  Error occurred.
 * @retval Other       Valid region handle (HRGN).
 */
EXTERN HRGN APIENTRY16 GPICREATEREGION(HPS a, LONG b, PRECTL c)
{
#ifdef BIT32
	return GpiCreateRegion(a, b, c);
#else
	return unimplemented(__FUNCTION__);
#endif
}

/*!
 * @brief 16-bit forwarder for GpiDestroyRegion.
 *
 * Destroys a region and invalidates its handle.
 *
 * @param [in] a  Presentation-space handle (HPS).
 * @param [in] b  Region handle (HRGN). The handle of the region to be
 *                destroyed.
 * @return Success indicator.
 * @retval TRUE   Successful completion.
 * @retval FALSE  Error occurred.
 */
EXTERN BOOL APIENTRY16 GPIDESTROYREGION(HPS a, HRGN b)
{
#ifdef BIT32
	return GpiDestroyRegion(a, b);
#else
	return unimplemented(__FUNCTION__);
#endif
}

/*!
 * @brief 16-bit forwarder for GpiEqualRegion.
 *
 * Compares two regions to determine whether they are identical.
 *
 * @param [in] a  Presentation-space handle (HPS).
 * @param [in] b  First region handle (HRGN).
 * @param [in] c  Second region handle (HRGN).
 * @return Equality indicator or error.
 * @retval TRUE        Regions are identical.
 * @retval FALSE       Regions are not identical.
 * @retval GPI_ERROR   Error occurred.
 */
EXTERN LONG APIENTRY16 GPIEQUALREGION(HPS a, HRGN b, HRGN c)
{
#ifdef BIT32
	return GpiEqualRegion(a, b, c);
#else
	return unimplemented(__FUNCTION__);
#endif
}

/*!
 * @brief 16-bit forwarder for GpiExcludeClipRectangle.
 *
 * Subtracts the specified rectangle from the current clipping region.
 *
 * @param [in] a  Presentation-space handle (HPS).
 * @param [in] b  Rectangle (PRECTL). The rectangle to be excluded from
 *                the clipping region, in world coordinates.
 * @return Region complexity or error indicator.
 * @retval CRGN_ERROR   Error occurred.
 * @retval CRGN_NULL    Empty clipping region.
 * @retval CRGN_SIMPLE  Simple clipping region (a single rectangle).
 * @retval CRGN_COMPLEX Complex clipping region (more than one rectangle).
 */
EXTERN LONG APIENTRY16 GPIEXCLUDECLIPRECTANGLE(HPS a, PRECTL b)
{
#ifdef BIT32
	return GpiExcludeClipRectangle(a, b);
#else
	return unimplemented(__FUNCTION__);
#endif
}

/*!
 * @brief 16-bit forwarder for GpiIntersectClipRectangle.
 *
 * Intersects the current clipping region with the specified rectangle.
 *
 * @param [in] a  Presentation-space handle (HPS).
 * @param [in] b  Rectangle (PRECTL). The rectangle to be intersected with
 *                the current clipping region, in world coordinates.
 * @return Region complexity or error indicator.
 * @retval CRGN_ERROR   Error occurred.
 * @retval CRGN_NULL    Empty clipping region.
 * @retval CRGN_SIMPLE  Simple clipping region (a single rectangle).
 * @retval CRGN_COMPLEX Complex clipping region (more than one rectangle).
 */
EXTERN LONG APIENTRY16 GPIINTERSECTCLIPRECTANGLE(HPS a, PRECTL b)
{
#ifdef BIT32
	return GpiIntersectClipRectangle(a, b);
#else
	return unimplemented(__FUNCTION__);
#endif
}

/*!
 * @brief 16-bit forwarder for GpiOffsetClipRegion.
 *
 * Moves the current clipping region by the specified offset.
 *
 * @param [in] a  Presentation-space handle (HPS).
 * @param [in] b  Offset (PPOINTL). The x and y offsets by which the
 *                clipping region is to be moved, in world coordinates.
 * @return Region complexity or error indicator.
 * @retval CRGN_ERROR   Error occurred.
 * @retval CRGN_NULL    Empty clipping region.
 * @retval CRGN_SIMPLE  Simple clipping region (a single rectangle).
 * @retval CRGN_COMPLEX Complex clipping region (more than one rectangle).
 */
EXTERN LONG APIENTRY16 GPIOFFSETCLIPREGION(HPS a, PPOINTL b)
{
#ifdef BIT32
	return GpiOffsetClipRegion(a, b);
#else
	return unimplemented(__FUNCTION__);
#endif
}

/*!
 * @brief 16-bit forwarder for GpiOffsetRegion.
 *
 * Moves the specified region by the specified offset.
 *
 * @param [in] a  Presentation-space handle (HPS).
 * @param [in] b  Region handle (HRGN). The handle of the region to be
 *                moved.
 * @param [in] c  Offset (PPOINTL). The x and y offsets by which the
 *                region is to be moved, in world coordinates.
 * @return Success indicator.
 * @retval TRUE   Successful completion.
 * @retval FALSE  Error occurred.
 */
EXTERN BOOL APIENTRY16 GPIOFFSETREGION(HPS a, HRGN b, PPOINTL c)
{
#ifdef BIT32
	return GpiOffsetRegion(a, b ,c);
#else
	return unimplemented(__FUNCTION__);
#endif
}

//BOOL    WINAPI Polygon(HDC, const POINT FAR*, int);
/*!
 * @brief 16-bit forwarder for GpiPaintRegion.
 *
 * Fills the interior of the specified region using the current area
 * attributes.
 *
 * @param [in] a  Presentation-space handle (HPS).
 * @param [in] b  Region handle (HRGN). The handle of the region to be
 *                painted.
 * @return Correlation/error indicator.
 * @retval GPI_OK    Successful.
 * @retval GPI_HITS  Correlate hit(s).
 * @retval GPI_ERROR Error.
 */
EXTERN LONG APIENTRY16 GPIPAINTREGION(HPS a, HRGN b)
{
#ifdef BIT32
	return GpiPaintRegion(a, b);
#else
	return unimplemented(__FUNCTION__);
#endif
}

/*!
 * @brief 16-bit forwarder for GpiPtInRegion.
 *
 * Determines whether a specified point is inside a region.
 *
 * @param [in] a  Presentation-space handle (HPS).
 * @param [in] b  Region handle (HRGN).
 * @param [in] c  Point (PPOINTL). The point to be tested, in world
 *                coordinates.
 * @return Region relationship or error indicator.
 * @retval RGN_ERROR   Error occurred.
 * @retval RGN_NULL    Empty region.
 * @retval RGN_OUTSIDE Point is outside the region.
 * @retval RGN_INSIDE  Point is inside the region.
 */
EXTERN LONG APIENTRY16 GPIPTINREGION(HPS a, HRGN b, PPOINTL c)
{
#ifdef BIT32
	return GpiPtInRegion(a, b, c);
#else
	return unimplemented(__FUNCTION__);
#endif
}

/*!
 * @brief 16-bit forwarder for GpiQueryRegionBox.
 *
 * Returns the bounding rectangle of the specified region.
 *
 * @param [in]  a  Presentation-space handle (HPS).
 * @param [in]  b  Region handle (HRGN).
 * @param [out] c  Bounding rectangle (PRECTL). The bounding rectangle
 *                 of the region in world coordinates.
 * @return Region complexity or error indicator.
 * @retval RGN_ERROR   Error occurred.
 * @retval RGN_NULL    Empty region.
 * @retval RGN_SIMPLE  Simple region (a single rectangle).
 * @retval RGN_COMPLEX Complex region (more than one rectangle).
 */
EXTERN LONG APIENTRY16 GPIQUERYREGIONBOX(HPS a, HRGN b, PRECTL c)
{
#ifdef BIT32
	return GpiQueryRegionBox(a, b, c);
#else
	return unimplemented(__FUNCTION__);
#endif
}

/*!
 * @brief 16-bit forwarder for GpiQueryRegionRects.
 *
 * Returns the rectangles that make up the specified region, subject
 * to a specified bounding rectangle and direction.
 *
 * @param [in]     a  Presentation-space handle (HPS).
 * @param [in]     b  Region handle (HRGN).
 * @param [in]     c  Bounding rectangle (PRECTL). Only rectangles
 *                    intersecting this bounding box are returned. If NULL,
 *                    the entire region is queried.
 * @param [in,out] d  Region rectangles control (PRGNRECT). Specifies
 *                    the starting point and direction for the enumeration.
 *                    On return, updated with the state for the next call.
 * @param [out]    e  Array of rectangles (PRECTL). Buffer to receive the
 *                    rectangles making up the region.
 * @return Success indicator.
 * @retval TRUE   Successful completion.
 * @retval FALSE  Error occurred.
 */
EXTERN BOOL APIENTRY16 GPIQUERYREGIONRECTS(HPS a, HRGN b, PRECTL c, PRGNRECT d, PRECTL e)
{
#ifdef BIT32
	return GpiQueryRegionRects(a, b, c, d, e);
#else
	return unimplemented(__FUNCTION__);
#endif
}

/*!
 * @brief 16-bit forwarder for GpiRectInRegion.
 *
 * Determines whether the specified rectangle is inside the specified
 * region.
 *
 * @param [in] a  Presentation-space handle (HPS).
 * @param [in] b  Region handle (HRGN).
 * @param [in] c  Rectangle (PRECTL). The rectangle to be tested, in
 *                world coordinates.
 * @return Intersection indicator or error.
 * @retval RGN_ERROR  Error occurred.
 * @retval RGN_NULL   Rectangle does not intersect the region.
 * @retval RGN_PARTIAL Rectangle partially intersects the region.
 * @retval RGN_RECT   Rectangle is entirely within the region.
 */
EXTERN LONG APIENTRY16 GPIRECTINREGION(HPS a, HRGN b, PRECTL c)
{
#ifdef BIT32
	return GpiRectInRegion(a, b, c);
#else
	return unimplemented(__FUNCTION__);
#endif
}

/*!
 * @brief 16-bit forwarder for GpiSetRegion.
 *
 * Sets the contents of a region from an array of rectangles, replacing
 * any previous contents.
 *
 * @param [in] a  Presentation-space handle (HPS).
 * @param [in] b  Region handle (HRGN). The handle of the region to be
 *                modified.
 * @param [in] c  Count of rectangles (LONG). The number of rectangles in
 *                the array.
 * @param [in] d  Array of rectangles (PRECTL). The rectangles defining the
 *                region in world coordinates.
 * @return Success indicator.
 * @retval TRUE   Successful completion.
 * @retval FALSE  Error occurred.
 */
EXTERN BOOL APIENTRY16 GPISETREGION(HPS a, HRGN b, LONG c, PRECTL d)
{
#ifdef BIT32
	return GpiSetRegion(a, b, c, d);
#else
	return unimplemented(__FUNCTION__);
#endif
}

//int     WINAPI SelectClipRgn(HDC, HRGN);
/*!
 * @brief 16-bit forwarder for GpiSetClipRegion.
 *
 * Sets the current clipping region to the specified region. The previous
 * clipping region is optionally returned.
 *
 * @param [in]  a  Presentation-space handle (HPS).
 * @param [in]  b  Region handle (HRGN). The handle of the region to be
 *                 used as the new clipping region.
 * @param [out] c  Previous clipping region handle (PHRGN). If not NULL,
 *                 the handle of the previous clipping region is returned
 *                 in this variable.
 * @return Region complexity or error indicator.
 * @retval CRGN_ERROR   Error occurred.
 * @retval CRGN_NULL    Empty clipping region.
 * @retval CRGN_SIMPLE  Simple clipping region (a single rectangle).
 * @retval CRGN_COMPLEX Complex clipping region (more than one rectangle).
 */
EXTERN LONG APIENTRY16 GPISETCLIPREGION(HPS a, HRGN b, PHRGN c)
{
#ifdef BIT32
	return GpiSetClipRegion(a, b, c);
#else
	return unimplemented(__FUNCTION__);
#endif
}

/*!
 * @brief 16-bit forwarder for GpiQueryClipRegion.
 *
 * Returns the handle of the current clipping region.
 *
 * @param [in] hps  Presentation-space handle (HPS).
 * @return Clipping region handle or error indicator.
 * @retval NULLHANDLE  Error occurred or no clipping region is set.
 * @retval Other       Valid region handle (HRGN).
 */
EXTERN HRGN APIENTRY16 GPIQUERYCLIPREGION(HPS hps)
{
#ifdef BIT32
	return GpiQueryClipRegion(hps);
#else
	return unimplemented(__FUNCTION__);
#endif
}

//int     WINAPI GetClipBox(HDC, RECT FAR*);
/*!
 * @brief 16-bit forwarder for GpiQueryClipBox.
 *
 * Returns the bounding rectangle of the current clipping region.
 *
 * @param [in]  a  Presentation-space handle (HPS).
 * @param [out] b  Bounding rectangle (PRECTL). The bounding rectangle
 *                 of the clipping region in world coordinates.
 * @return Region complexity or error indicator.
 * @retval CRGN_ERROR   Error occurred.
 * @retval CRGN_NULL    Empty clipping region.
 * @retval CRGN_SIMPLE  Simple clipping region (a single rectangle).
 * @retval CRGN_COMPLEX Complex clipping region (more than one rectangle).
 */
EXTERN LONG APIENTRY16 GPIQUERYCLIPBOX(HPS a, PRECTL b)
{
#ifdef BIT32
	return GpiQueryClipBox(a, b);
#else
	return unimplemented(__FUNCTION__);
#endif
}

#endif
