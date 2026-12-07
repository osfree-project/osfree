/*!
   @file

   @ingroup pm

   @brief Presentation Manager 16-bit Graphics Programming Interface

   (c) osFree Project 2002-2008, <http://www.osFree.org>
   for licence see licence.txt in root directory, or project website

   @author Yuri Prokushev (yuri.prokushev@gmail.com)

*/

#ifndef GPI16CORRELATION_INCLUDED
#define GPI16CORRELATION_INCLUDED

/*!
 * @brief 16-bit forwarder for GpiCorrelateChain.
 *
 * Performs a correlate operation on the retained segment chain, and returns
 * data for each tagged primitive that intersects the current aperture.
 *
 * @param [in]  a  Presentation-space handle (HPS).
 * @param [in]  b  Segment type (LONG). PICKSEL_VISIBLE or PICKSEL_ALL.
 * @param [in]  c  Pick position (PPOINTL). Center of the aperture in
 *                 presentation page units.
 * @param [in]  d  Maximum hits (LONG). Maximum number of hits that may be
 *                 returned in the SegTag parameter.
 * @param [in]  e  Number of pairs (LONG). Number of segment/tag pairs to be
 *                 returned by each hit (MaxDepth).
 * @param [out] f  Segment identifiers and tags (PLONG). Array consisting of
 *                 segment identifiers and primitive tags in alternate elements.
 * @return Number of hits, or error indicator.
 * @retval >=0             Number of hits that occurred.
 * @retval GPI_ALTERROR    Error occurred.
 */
EXTERN LONG APIENTRY16 GPICORRELATECHAIN(HPS a, LONG b, PPOINTL c, LONG d, LONG e, PLONG f)
{
#ifdef BIT32
	return GpiCorrelateChain(a, b, c, d, e, f);
#else
	return unimplemented(__FUNCTION__);
#endif
}


/*!
 * @brief 16-bit forwarder for GpiCorrelateFrom.
 *
 * Performs a correlate operation on a section of the retained segment chain.
 *
 * @param [in]  a  Presentation-space handle (HPS).
 * @param [in]  b  First segment (LONG). Identifier of the first segment to be
 *                 correlated. Must be greater than 0.
 * @param [in]  c  Last segment (LONG). Identifier of the last segment to be
 *                 correlated. Must be greater than 0.
 * @param [in]  d  Segment type (LONG). PICKSEL_VISIBLE or PICKSEL_ALL.
 * @param [in]  e  Pick position (PPOINTL). Center of the aperture in
 *                 presentation page units.
 * @param [in]  f  Maximum hits (LONG). Maximum number of hits that can be
 *                 returned in the SegTag parameter.
 * @param [in]  g  Number of pairs (LONG). Number of segment/tag pairs to be
 *                 returned by each hit (MaxDepth).
 * @param [out] h  Segment identifiers and tags (PLONG). Array of segment and
 *                 tag identifiers in alternate elements.
 * @return Number of hits, or error indicator.
 * @retval >=0             Number of hits that occurred.
 * @retval GPI_ALTERROR    Error occurred.
 */
EXTERN LONG APIENTRY16 GPICORRELATEFROM(HPS a, LONG b, LONG c, LONG d, PPOINTL e, LONG f, LONG g, PLONG h)
{
#ifdef BIT32
	return GpiCorrelateFrom(a, b, c, d, e, f, g, h);
#else
	return unimplemented(__FUNCTION__);
#endif
}

/*!
 * @brief 16-bit forwarder for GpiCorrelateSegment.
 *
 * Performs a correlate operation on the specified segment.
 *
 * @param [in]  a  Presentation-space handle (HPS).
 * @param [in]  b  Segment identifier (LONG). Identifier of the segment to be
 *                 correlated; it must be greater than 0.
 * @param [in]  c  Segment type (LONG). PICKSEL_VISIBLE or PICKSEL_ALL.
 * @param [in]  d  Pick position (PPOINTL). Position of the center of the pick
 *                 aperture in presentation page space.
 * @param [in]  e  Maximum hits (LONG). Maximum number of hits that may be
 *                 returned in the SegTag parameter.
 * @param [in]  f  Number of pairs (LONG). Number of segment and tag pairs to
 *                 be returned for each hit (MaxDepth).
 * @param [out] g  Segment identifiers and tags (PLONG). Array consisting of
 *                 segment identifiers and primitive tags in alternate elements.
 * @return Number of hits, or error indicator.
 * @retval >=0             Number of hits that occurred.
 * @retval GPI_ALTERROR    Error occurred.
 */
EXTERN LONG APIENTRY16 GPICORRELATESEGMENT(HPS a, LONG b, LONG c, PPOINTL d, LONG e, LONG f, PLONG g)
{
#ifdef BIT32
	return GpiCorrelateSegment(a, b, c, d, e, f, g);
#else
	return unimplemented(__FUNCTION__);
#endif
}

/*!
 * @brief Reset the boundary data to null.
 *
 * @param [in] hps  Presentation-space handle.
 * @return Success indicator.
 * @retval TRUE   Successful completion.
 * @retval FALSE  Error occurred.
 */
EXTERN BOOL APIENTRY16 GPIRESETBOUNDARYDATA(HPS a)
{
#ifdef BIT32
	return GpiResetBoundaryData(a);
#else
	return unimplemented(__FUNCTION__);
#endif
}

/*!
 * @brief Return the boundary data.
 *
 * @param [in]  hps       Presentation-space handle.
 * @param [out] Boundary  Boundary data (PRECTL / RECT). A rectangle structure
 *                        in which the boundary data is returned, containing
 *                        the lowest and highest x and y values found (xmin,
 *                        ymin, xmax, ymax).
 * @return Success indicator.
 * @retval TRUE   Successful completion.
 * @retval FALSE  Error occurred.
 */
EXTERN BOOL APIENTRY16 GPIQUERYBOUNDARYDATA(HPS a, PRECTL b)
{
#ifdef BIT32
	return GpiQueryBoundaryData(a, b);
#else
	return unimplemented(__FUNCTION__);
#endif
}

/*!
 * @brief Set the pick-aperture size.
 *
 * @param [in] hps      Presentation-space handle.
 * @param [in] Options  Setting option (LONG).
 *                      PICKAP_DEFAULT: Use the default pick aperture (the
 *                      value of Size is ignored).
 *                      PICKAP_REC: Use the values specified by Size.
 * @param [in] Size     Pick aperture size (PSIZEL / SIZEROL).
 * @return Success indicator.
 * @retval TRUE   Successful completion.
 * @retval FALSE  Error occurred.
 */
EXTERN BOOL APIENTRY16 GPISETPICKAPERTURESIZE(HPS a, LONG b, PSIZEL c)
{
#ifdef BIT32
	return GpiSetPickApertureSize(a, b, c);
#else
	return unimplemented(__FUNCTION__);
#endif
}

/*!
 * @brief 16-bit forwarder for GpiQueryPickApertureSize.
 *
 * Returns the value of the pick-aperture size, as set by the
 * GpiSetPickApertureSize call.
 *
 * @param [in]  a  Presentation-space handle (HPS).
 * @param [out] b  Pick-aperture size (PSIZEL). Size of the pick aperture,
 *                 in presentation-page coordinates.
 * @return Success indicator.
 * @retval TRUE   Successful completion.
 * @retval FALSE  Error occurred.
 */
EXTERN BOOL APIENTRY16 GPIQUERYPICKAPERTURESIZE(HPS a, PSIZEL b)
{
#ifdef BIT32
	return GpiQueryPickApertureSize(a, b);
#else
	return unimplemented(__FUNCTION__);
#endif
}

/*!
 * @brief 16-bit forwarder for GpiSetPickAperturePosition.
 *
 * Sets the center of the pick aperture, in presentation page space,
 * for subsequent nonretained correlation operations.
 *
 * @param [in] a  Presentation-space handle (HPS).
 * @param [in] b  Center of the pick aperture (PPOINTL). The center is
 *                in presentation page coordinates.
 * @return Success indicator.
 * @retval TRUE   Successful completion.
 * @retval FALSE  Error occurred.
 */
EXTERN BOOL APIENTRY16 GPISETPICKAPERTUREPOSITION(HPS a, PPOINTL b)
{
#ifdef BIT32
	return GpiSetPickAperturePosition(a, b);
#else
	return unimplemented(__FUNCTION__);
#endif
}

/*!
 * @brief 16-bit forwarder for GpiQueryPickAperturePosition.
 *
 * Returns the position of the center of the pick aperture.
 *
 * @param [in]  a  Presentation-space handle (HPS).
 * @param [out] b  Pick-aperture position (PPOINTL). Position of the center
 *                 of the pick aperture, in presentation-page coordinates.
 * @return Success indicator.
 * @retval TRUE   Successful completion.
 * @retval FALSE  Error occurred.
 */
EXTERN BOOL APIENTRY16 GPIQUERYPICKAPERTUREPOSITION(HPS a, PPOINTL b)
{
#ifdef BIT32
	return GpiQueryPickAperturePosition(a, b);
#else
	return unimplemented(__FUNCTION__);
#endif
}

/*!
 * @brief 16-bit forwarder for GpiSetTag.
 *
 * Specifies a tag by which the following primitives are to be known.
 * When GpiCorrelateChain, GpiCorrelateFrom, or GpiCorrelateSegment is
 * used to locate an object, both the segment identifier and the primitive
 * tag of the object are returned to the application program.
 *
 * @param [in] a  Presentation-space handle (HPS).
 * @param [in] b  Tag identifier (LONG). If a tag of 0 is specified, the
 *                primitives have no name and are not returned by the
 *                correlate call.
 * @return Success indicator.
 * @retval TRUE   Successful completion.
 * @retval FALSE  Error occurred.
 */
EXTERN BOOL APIENTRY16 GPISETTAG(HPS a, LONG b)
{
#ifdef BIT32
	return GpiSetTag(a, b);
#else
	return unimplemented(__FUNCTION__);
#endif
}

/*!
 * @brief 16-bit forwarder for GpiQueryTag.
 *
 * Returns the current value of the tag identifier, as set by the
 * GpiSetTag call. This call is invalid when the drawing mode is set
 * to retain.
 *
 * @param [in]  a  Presentation-space handle (HPS).
 * @param [out] b  Tag identifier (PLONG).
 * @return Success indicator.
 * @retval TRUE   Successful completion.
 * @retval FALSE  Error occurred.
 */
EXTERN BOOL APIENTRY16 GPIQUERYTAG(HPS a, PLONG b)
{
#ifdef BIT32
	return GpiQueryTag(a, b);
#else
	return unimplemented(__FUNCTION__);
#endif
}

#endif
