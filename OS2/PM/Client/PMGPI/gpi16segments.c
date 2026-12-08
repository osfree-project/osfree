/*!
   @file

   @ingroup pm

   @brief Presentation Manager 16-bit Graphics Programming Interface

   (c) osFree Project 2002-2008, <http://www.osFree.org>
   for licence see licence.txt in root directory, or project website

   @author Yuri Prokushev (yuri.prokushev@gmail.com)

*/

#ifndef GPI16SEGMENTS_INCLUDED
#define GPI16SEGMENTS_INCLUDED

/*!
 * @brief 16-bit forwarder for GpiOpenSegment.
 *
 * Opens a new segment or replaces an existing one. When a segment is
 * opened, subsequent drawing primitives and attribute changes are
 * stored in the segment until it is closed.
 *
 * @param [in] a  Presentation-space handle (HPS).
 * @param [in] b  Segment identifier (LONG). The identifier of the
 *                segment to be opened.
 * @return Success indicator.
 * @retval TRUE   Successful completion.
 * @retval FALSE  Error occurred.
 */
EXTERN BOOL APIENTRY16 GPIOPENSEGMENT(HPS a, LONG b)
{
#ifdef BIT32
	return GpiOpenSegment(a, b);
#else
	return unimplemented(__FUNCTION__);
#endif
}

/*!
 * @brief 16-bit forwarder for GpiCloseSegment.
 *
 * Closes the currently open segment. All drawing primitives and
 * attribute changes issued since the segment was opened are now
 * permanently stored in the segment.
 *
 * @param [in] hps  Presentation-space handle (HPS).
 * @return Success indicator.
 * @retval TRUE   Successful completion.
 * @retval FALSE  Error occurred.
 */
EXTERN BOOL APIENTRY16 GPICLOSESEGMENT(HPS hps)
{
#ifdef BIT32
	return GpiCloseSegment(hps);
#else
	return unimplemented(__FUNCTION__);
#endif
}

/*!
 * @brief 16-bit forwarder for GpiDeleteSegment.
 *
 * Deletes the specified segment and frees the resources associated
 * with it.
 *
 * @param [in] a  Presentation-space handle (HPS).
 * @param [in] b  Segment identifier (LONG). The identifier of the
 *                segment to be deleted.
 * @return Success indicator.
 * @retval TRUE   Successful completion.
 * @retval FALSE  Error occurred.
 */
EXTERN BOOL APIENTRY16 GPIDELETESEGMENT(HPS a, LONG b)
{
#ifdef BIT32
	return GpiDeleteSegment(a, b);
#else
	return unimplemented(__FUNCTION__);
#endif
}

/*!
 * @brief 16-bit forwarder for GpiDeleteSegments.
 *
 * Deletes a range of segments. All segments with identifiers between
 * the first and last specified identifiers (inclusive) are deleted.
 *
 * @param [in] a  Presentation-space handle (HPS).
 * @param [in] b  First segment identifier (LONG).
 * @param [in] c  Last segment identifier (LONG).
 * @return Success indicator.
 * @retval TRUE   Successful completion.
 * @retval FALSE  Error occurred.
 */
EXTERN BOOL APIENTRY16 GPIDELETESEGMENTS(HPS a, LONG b, LONG c)
{
#ifdef BIT32
	return GpiDeleteSegments(a, b, c);
#else
	return unimplemented(__FUNCTION__);
#endif
}

/*!
 * @brief 16-bit forwarder for GpiQuerySegmentNames.
 *
 * Returns the identifiers of the segments that fall within a specified
 * range of segment names.
 *
 * @param [in]  a  Presentation-space handle (HPS).
 * @param [in]  b  First segment identifier (LONG). The lower bound of the
 *                 segment name range to be queried.
 * @param [in]  c  Last segment identifier (LONG). The upper bound of the
 *                 segment name range to be queried.
 * @param [in]  d  Count of elements in the array (LONG). The maximum number
 *                 of segment names to be returned.
 * @param [out] e  Array of segment names (PLONG). Buffer to receive the
 *                 identifiers of the segments found within the specified range.
 * @return Number of segments returned or error indicator.
 * @retval >=0           Number of segment names returned.
 * @retval GPI_ALTERROR  Error occurred.
 */
EXTERN LONG APIENTRY16 GPIQUERYSEGMENTNAMES(HPS a, LONG b, LONG c, LONG d, PLONG e)
{
#ifdef BIT32
	return GpiQuerySegmentNames(a, b, c, d, e);
#else
	return unimplemented(__FUNCTION__);
#endif
}

/*!
 * @brief 16-bit forwarder for GpiSetInitialSegmentAttrs.
 *
 * Sets the initial segment attributes that are applied to newly opened
 * segments. Note: The 16-bit prototype in this file defines 3 parameters,
 * which may include an explicit segment identifier or reserved field
 * compared to the standard 32-bit API.
 *
 * @param [in] a  Presentation-space handle (HPS).
 * @param [in] b  Segment identifier or attribute mask (LONG).
 * @param [in] c  Segment attributes (LONG). The attribute values to be set
 *                as the initial defaults for new segments.
 * @return Success indicator.
 * @retval TRUE   Successful completion.
 * @retval FALSE  Error occurred.
 */
EXTERN BOOL APIENTRY16 GPISETINITIALSEGMENTATTRS(HPS a, LONG b, LONG c)
{
#ifdef BIT32
	return GpiSetInitialSegmentAttrs(a, b, c);
#else
	return unimplemented(__FUNCTION__);
#endif
}

/*!
 * @brief 16-bit forwarder for GpiQueryInitialSegmentAttrs.
 *
 * Returns the initial segment attributes that are applied to newly opened
 * segments, as set by the GpiSetInitialSegmentAttrs call.
 *
 * @param [in]  a  Presentation-space handle (HPS).
 * @param [out] b  Initial segment attributes (PLONG). Buffer to receive the
 *                 current initial segment attributes.
 * @return Success indicator.
 * @retval TRUE   Successful completion.
 * @retval FALSE  Error occurred.
 */
EXTERN LONG APIENTRY16 GPIQUERYINITIALSEGMENTATTRS(HPS a, LONG b)
{
#ifdef BIT32
	return GpiQueryInitialSegmentAttrs(a, b);
#else
	return unimplemented(__FUNCTION__);
#endif
}

/*!
 * @brief 16-bit forwarder for GpiSetSegmentAttrs.
 *
 * Sets the attributes for a specified segment.
 *
 * @param [in] a  Presentation-space handle (HPS).
 * @param [in] b  Segment identifier (LONG). The identifier of the segment
 *                whose attributes are to be set.
 * @param [in] c  Segment attributes (LONG). The new attribute values to be
 *                applied to the segment.
 * @param [in] d  Attribute mask (LONG). Specifies which attributes are to
 *                be modified.
 * @return Success indicator.
 * @retval TRUE   Successful completion.
 * @retval FALSE  Error occurred.
 */
EXTERN BOOL APIENTRY16 GPISETSEGMENTATTRS(HPS a, LONG b, LONG c, LONG d)
{
#ifdef BIT32
	return GpiSetSegmentAttrs(a, b, c, d);
#else
	return unimplemented(__FUNCTION__);
#endif
}

/*!
 * @brief 16-bit forwarder for GpiQuerySegmentAttrs.
 *
 * Returns the attributes of a specified segment.
 *
 * @param [in]  a  Presentation-space handle (HPS).
 * @param [in]  b  Segment identifier (LONG). The identifier of the segment
 *                 whose attributes are to be queried.
 * @param [out] c  Segment attributes (PLONG). Buffer to receive the
 *                 current attribute values of the specified segment.
 * @return Success indicator.
 * @retval TRUE   Successful completion.
 * @retval FALSE  Error occurred.
 */
EXTERN LONG APIENTRY16 GPIQUERYSEGMENTATTRS(HPS a, LONG b, LONG c)
{
#ifdef BIT32
	return GpiQuerySegmentAttrs(a, b, c);
#else
	return unimplemented(__FUNCTION__);
#endif
}

/*!
 * @brief 16-bit forwarder for GpiSetSegmentPriority.
 *
 * Sets the drawing priority of the specified segment. Segments with
 * higher priorities are drawn after those with lower priorities,
 * effectively appearing on top.
 *
 * @param [in] a  Presentation-space handle (HPS).
 * @param [in] b  Segment identifier (LONG). The identifier of the segment
 *                whose priority is to be set.
 * @param [in] c  Priority (LONG). The new drawing priority value.
 * @param [in] d  Control parameter (LONG). Reserved or mask for priority
 *                modification.
 * @return Success indicator.
 * @retval TRUE   Successful completion.
 * @retval FALSE  Error occurred.
 */
EXTERN BOOL APIENTRY16 GPISETSEGMENTPRIORITY(HPS a, LONG b, LONG c, LONG d)
{
#ifdef BIT32
	return GpiSetSegmentPriority(a, b, c, d);
#else
	return unimplemented(__FUNCTION__);
#endif
}

/*!
 * @brief 16-bit forwarder for GpiQuerySegmentPriority.
 *
 * Returns the drawing priority of the specified segment.
 *
 * @param [in]  a  Presentation-space handle (HPS).
 * @param [in]  b  Segment identifier (LONG). The identifier of the segment
 *                 whose priority is to be queried.
 * @param [out] c  Priority buffer (PLONG). Buffer to receive the current
 *                 drawing priority of the specified segment.
 * @return Success indicator.
 * @retval TRUE   Successful completion.
 * @retval FALSE  Error occurred.
 */
EXTERN LONG APIENTRY16 GPIQUERYSEGMENTPRIORITY(HPS a, LONG b, LONG c)
{
#ifdef BIT32
	return GpiQuerySegmentPriority(a, b, c);
#else
	return unimplemented(__FUNCTION__);
#endif
}

/*!
 * @brief 16-bit forwarder for GpiGetData.
 *
 * Retrieves the raw element data from a specified retained segment.
 * This allows an application to read the internal representation of
 * the segment's drawing commands.
 *
 * @param [in]     a  Presentation-space handle (HPS).
 * @param [in]     b  Segment identifier (LONG). The identifier of the segment
 *                    from which data is to be retrieved.
 * @param [in,out] c  Offset/Length indicator (PLONG).
 * @param [in]     d  Data start offset (LONG).
 * @param [in]     e  Data length to read (LONG).
 * @param [out]    f  Data buffer (PBYTE). Buffer to receive the retrieved
 *                    segment data.
 * @return Success indicator or number of bytes read.
 * @retval >=0           Successful completion.
 * @retval GPI_ALTERROR  Error occurred.
 */
EXTERN LONG APIENTRY16 GPIGETDATA(HPS a, LONG b, PLONG c, LONG d, LONG e, PBYTE f)
{
#ifdef BIT32
	return GpiGetData(a, b, c, d, e, f);
#else
	return unimplemented(__FUNCTION__);
#endif
}

/*!
 * @brief 16-bit forwarder for GpiPutData.
 *
 * Stores raw element data into a specified retained segment. This allows
 * an application to modify the internal representation of a segment's
 * drawing commands directly.
 *
 * @param [in] a  Presentation-space handle (HPS).
 * @param [in] b  Segment identifier (LONG). The identifier of the segment
 *                into which data is to be stored.
 * @param [in] c  Offset/Length indicator (PLONG). Pointer to a variable
 *                specifying the offset and length for the data insertion.
 * @param [in] d  Data buffer (PBYTE). Buffer containing the raw segment
 *                data to be stored.
 * @return Success indicator or number of bytes written.
 * @retval >=0           Successful completion.
 * @retval GPI_ALTERROR  Error occurred.
 */
EXTERN LONG APIENTRY16 GPIPUTDATA(HPS a, LONG b, PLONG c, PBYTE d)
{
#ifdef BIT32
	return GpiPutData(a, b, c, d);
#else
	return unimplemented(__FUNCTION__);
#endif
}

/*!
 * @brief 16-bit forwarder for GpiDrawChain.
 *
 * Plays all segments that are currently in the drawing chain into the
 * specified presentation space. The segments are drawn according to
 * their current priorities and attributes.
 *
 * @param [in] hps  Presentation-space handle (HPS).
 * @return Success indicator.
 * @retval TRUE   Successful completion.
 * @retval FALSE  Error occurred.
 */
EXTERN BOOL APIENTRY16 GPIDRAWCHAIN(HPS hps)
{
#ifdef BIT32
	return GpiDrawChain(hps);
#else
	return unimplemented(__FUNCTION__);
#endif
}

/*!
 * @brief 16-bit forwarder for GpiDrawFrom.
 *
 * Draws segments starting from a specified segment within the current
 * drawing chain. Note: The 16-bit prototype in this file defines 3
 * parameters, which may include an explicit segment identifier and
 * priority control compared to standard drawing functions.
 *
 * @param [in] a  Presentation-space handle (HPS).
 * @param [in] b  Segment identifier (LONG). The identifier of the segment
 *                from which drawing is to start.
 * @param [in] c  Control parameter (LONG). Reserved or priority control
 *                for the drawing operation.
 * @return Success indicator.
 * @retval TRUE   Successful completion.
 * @retval FALSE  Error occurred.
 */
EXTERN BOOL APIENTRY16 GPIDRAWFROM(HPS a, LONG b, LONG c)
{
#ifdef BIT32
	return GpiDrawFrom(a, b, c);
#else
	return unimplemented(__FUNCTION__);
#endif
}

/*!
 * @brief 16-bit forwarder for GpiDrawSegment.
 *
 * Draws the specified retained segment into the presentation space.
 *
 * @param [in] a  Presentation-space handle (HPS).
 * @param [in] b  Segment identifier (LONG). The identifier of the segment
 *                to be drawn.
 * @return Success indicator.
 * @retval TRUE   Successful completion.
 * @retval FALSE  Error occurred.
 */
EXTERN BOOL APIENTRY16 GPIDRAWSEGMENT(HPS a, LONG b)
{
#ifdef BIT32
	return GpiDrawSegment(a, b);
#else
	return unimplemented(__FUNCTION__);
#endif
}

/*!
 * @brief 16-bit forwarder for GpiRemoveDynamics.
 *
 * Removes dynamic segments from the presentation space. Note: The
 * 16-bit prototype in this file defines 3 parameters, which may
 * specify a range of dynamic segments or control flags to be removed.
 *
 * @param [in] a  Presentation-space handle (HPS).
 * @param [in] b  First identifier or control parameter (LONG).
 * @param [in] c  Last identifier or control parameter (LONG).
 * @return Success indicator.
 * @retval TRUE   Successful completion.
 * @retval FALSE  Error occurred.
 */
EXTERN BOOL APIENTRY16 GPIREMOVEDYNAMICS(HPS a, LONG b, LONG c)
{
#ifdef BIT32
	return GpiRemoveDynamics(a, b, c);
#else
	return unimplemented(__FUNCTION__);
#endif
}

/*!
 * @brief 16-bit forwarder for GpiDrawDynamics.
 *
 * Draws all dynamic segments currently defined in the presentation
 * space. Dynamic segments are drawn after all retained segments
 * and are typically used for interactive feedback (e.g., rubber-banding)
 * as they are not saved in metafiles.
 *
 * @param [in] hps  Presentation-space handle (HPS).
 * @return Success indicator.
 * @retval TRUE   Successful completion.
 * @retval FALSE  Error occurred.
 */
EXTERN BOOL APIENTRY16 GPIDRAWDYNAMICS(HPS hps)
{
#ifdef BIT32
	return GpiDrawDynamics(hps);
#else
	return unimplemented(__FUNCTION__);
#endif
}

#endif
