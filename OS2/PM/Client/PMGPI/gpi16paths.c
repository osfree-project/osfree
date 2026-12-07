/*!
   @file

   @ingroup pm

   @brief Presentation Manager 16-bit Graphics Programming Interface

   (c) osFree Project 2002-2008, <http://www.osFree.org>
   for licence see licence.txt in root directory, or project website

   @author Yuri Prokushev (yuri.prokushev@gmail.com)

*/

#ifndef GPI16PATHS_INCLUDED
#define GPI16PATHS_INCLUDED

/*!
 * @brief 16-bit forwarder for GpiBeginPath.
 *
 * Starts the construction of a path.
 *
 * @param [in] a  Presentation-space handle (HPS).
 * @param [in] b  Path identifier (LONG). The identifier for the path.
 *                Valid values are in the range 1 through 255.
 * @return Success indicator.
 * @retval TRUE   Successful completion.
 * @retval FALSE  Error occurred.
 */
EXTERN BOOL APIENTRY16 GPIBEGINPATH(HPS a, LONG b)
{
#ifdef BIT32
	return GpiBeginPath(a, b);
#else
	return unimplemented(__FUNCTION__);
#endif
}

/*!
 * @brief 16-bit forwarder for GpiCloseFigure.
 *
 * Closes the current figure in a path.
 *
 * @param [in] hps  Presentation-space handle (HPS).
 * @return Success indicator.
 * @retval TRUE   Successful completion.
 * @retval FALSE  Error occurred.
 */
EXTERN BOOL APIENTRY16 GPICLOSEFIGURE(HPS hps)
{
#ifdef BIT32
	return GpiCloseFigure(hps);
#else
	return unimplemented(__FUNCTION__);
#endif
}

/*!
 * @brief 16-bit forwarder for GpiEndPath.
 *
 * Ends the construction of a path.
 *
 * @param [in] hps  Presentation-space handle (HPS).
 * @return Success indicator.
 * @retval TRUE   Successful completion.
 * @retval FALSE  Error occurred.
 */
EXTERN BOOL APIENTRY16 GPIENDPATH(HPS hps)
{
#ifdef BIT32
	return GpiEndPath(hps);
#else
	return unimplemented(__FUNCTION__);
#endif
}

/*!
 * @brief 16-bit forwarder for GpiFillPath.
 *
 * Fills the interior of the specified path using the current area
 * attributes. The path is discarded after the fill operation unless
 * the FPATH_PRESERVE option is specified.
 *
 * @param [in] a  Presentation-space handle (HPS).
 * @param [in] b  Path identifier (LONG). The identifier of the path to
 *                be filled. Valid values are in the range 1 through 255.
 * @param [in] c  Options (LONG). Controls how the path is filled and
 *                whether it is preserved (e.g., FPATH_ALTERNATE,
 *                FPATH_WINDING, FPATH_PRESERVE).
 * @return Correlation/error indicator.
 * @retval GPI_OK    Successful.
 * @retval GPI_HITS  Correlate hit(s).
 * @retval GPI_ERROR Error.
 */
EXTERN LONG APIENTRY16 GPIFILLPATH(HPS a, LONG b, LONG c)
{
#ifdef BIT32
	return GpiFillPath(a, b, c);
#else
	return unimplemented(__FUNCTION__);
#endif
}

/*!
 * @brief 16-bit forwarder for GpiModifyPath.
 *
 * Modifies the specified path according to the given mode. This allows
 * an application to build up a complex path by combining it with the
 * current path in the presentation space.
 *
 * @param [in] a  Presentation-space handle (HPS).
 * @param [in] b  Path identifier (LONG). The identifier of the path to
 *                be modified. Valid values are in the range 1 through 255.
 * @param [in] c  Mode (LONG). Specifies how the current path is to be
 *                combined with the specified path (e.g., MPATH_REPLACE,
 *                MPATH_INCL, MPATH_EXCL).
 * @return Success indicator.
 * @retval TRUE   Successful completion.
 * @retval FALSE  Error occurred.
 */
EXTERN BOOL APIENTRY16 GPIMODIFYPATH(HPS a, LONG b, LONG c)
{
#ifdef BIT32
	return GpiModifyPath(a, b, c);
#else
	return unimplemented(__FUNCTION__);
#endif
}

/*!
 * @brief 16-bit forwarder for GpiOutlinePath.
 *
 * Converts the specified path into a series of polylines that represent
 * the outline of the path. The original path is replaced by the outline
 * path unless the OPATH_PRESERVE option is specified.
 *
 * @param [in] a  Presentation-space handle (HPS).
 * @param [in] b  Path identifier (LONG). The identifier of the path to
 *                be outlined. Valid values are in the range 1 through 255.
 * @param [in] c  Options (ULONG). Controls how the path is outlined and
 *                whether it is preserved (e.g., OPATH_DEFAULT,
 *                OPATH_PRESERVE).
 * @return Correlation/error indicator.
 * @retval GPI_OK    Successful.
 * @retval GPI_HITS  Correlate hit(s).
 * @retval GPI_ERROR Error.
 */
EXTERN LONG APIENTRY16 GPIOUTLINEPATH(HPS a, LONG b, LONG c)
{
#ifdef BIT32
	return GpiOutlinePath(a, b, c);
#else
	return unimplemented(__FUNCTION__);
#endif
}

/*!
 * @brief 16-bit forwarder for GpiSetClipPath.
 *
 * Sets the current clip path for the presentation space to the specified
 * path. The path is discarded after the clip path is set unless the
 * SCP_PRESERVE option is specified.
 *
 * @param [in] a  Presentation-space handle (HPS).
 * @param [in] b  Path identifier (LONG). The identifier of the path to be
 *                used as the clip path. Valid values are in the range
 *                1 through 255.
 * @param [in] c  Options (LONG). Controls how the path is combined with
 *                the current clip path (e.g., SCP_AND, SCP_INCL, SCP_EXCL)
 *                and whether it is preserved (SCP_PRESERVE).
 * @return Success indicator.
 * @retval TRUE   Successful completion.
 * @retval FALSE  Error occurred.
 */
EXTERN BOOL APIENTRY16 GPISETCLIPPATH(HPS a, LONG b, LONG c)
{
#ifdef BIT32
	return GpiSetClipPath(a, b, c);
#else
	return unimplemented(__FUNCTION__);
#endif
}

/*!
 * @brief 16-bit forwarder for GpiStrokePath.
 *
 * Draws the outline of the specified path using the current line attributes.
 * The path is discarded after the stroke operation unless the SPATH_PRESERVE
 * option is specified.
 *
 * @param [in] a  Presentation-space handle (HPS).
 * @param [in] b  Path identifier (LONG). The identifier of the path to be
 *                stroked. Valid values are in the range 1 through 255.
 * @param [in] c  Options (ULONG). Controls whether the path is preserved
 *                (e.g., SPATH_PRESERVE).
 * @return Correlation/error indicator.
 * @retval GPI_OK    Successful.
 * @retval GPI_HITS  Correlate hit(s).
 * @retval GPI_ERROR Error.
 */
EXTERN LONG APIENTRY16 GPISTROKEPATH(HPS a, LONG b, ULONG c)
{
#ifdef BIT32
	return GpiStrokePath(a, b, c);
#else
	return unimplemented(__FUNCTION__);
#endif
}

#endif
