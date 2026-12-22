/*!
   @file

   @ingroup pm

   @brief Presentation Manager 16-bit Graphics Programming Interface

   (c) osFree Project 2002-2008, <http://www.osFree.org>
   for licence see licence.txt in root directory, or project website

   @author Yuri Prokushev (yuri.prokushev@gmail.com)

*/

#ifndef GPI16PRIMITIVES_INCLUDED
#define GPI16PRIMITIVES_INCLUDED

/*!
 * @brief 16-bit forwarder for GpiBeginArea.
 *
 * Starts the construction of an area. The area is constructed by
 * combining the boundaries of the subsequent drawing primitives
 * until the area is ended by GpiEndArea.
 *
 * @param [in] a  Presentation-space handle (HPS).
 * @param [in] b  Area options (ULONG). Valid values include AREA_ALTERNATE
 *                and AREA_WINDING.
 * @return Success indicator.
 * @retval TRUE   Successful completion.
 * @retval FALSE  Error occurred.
 */
EXTERN BOOL APIENTRY16 GPIBEGINAREA(HPS a, ULONG b)
{
#ifdef BIT32
	return GpiBeginArea(a, b);
#else
	return unimplemented(__FUNCTION__);
#endif
}

/*!
 * @brief 16-bit forwarder for GpiBox.
 *
 * Draws a box whose sides are parallel to the x and y axes. The box is
 * defined by the current position and a specified point.
 *
 * @param [in] a  Presentation-space handle (HPS).
 * @param [in] b  Draw control (LONG). Valid values: DRO_OUTLINE,
 *                DRO_FILL, DRO_OUTLINEFILL, DRO_BORDER.
 * @param [in] c  Point (PPOINTL). Opposite corner of the box.
 * @param [in] d  Rounding dimension (LONG).
 * @param [in] e  Corner dimension (LONG).
 * @return Correlation/error indicator.
 * @retval GPI_OK    Successful.
 * @retval GPI_HITS  Correlate hit(s).
 * @retval GPI_ERROR Error.
 */
EXTERN LONG APIENTRY16 GPIBOX(HPS a, LONG b, PPOINTL c, LONG d, LONG e)
{
#ifdef BIT32
	return GpiBox(a, b, c, d, e);
#else
	return unimplemented(__FUNCTION__);
#endif
}

/*!
 * @brief 16-bit forwarder for GpiCharString.
 *
 * Draws a character string starting at the current position.
 *
 * @param [in] a  Presentation-space handle (HPS).
 * @param [in] b  Number of characters (LONG). The maximum number is 512.
 * @param [in] c  Characters to be drawn (PCH).
 * @return Correlation/error indicator.
 * @retval GPI_OK    Successful.
 * @retval GPI_HITS  Correlate hit(s).
 * @retval GPI_ERROR Error.
 */
EXTERN LONG APIENTRY16 GPICHARSTRING(HPS a, LONG b, PCH c)
{
#ifdef BIT32
	return GpiCharString(a, b, c);
#else
	return unimplemented(__FUNCTION__);
#endif
}

/*!
 * @brief 16-bit forwarder for GpiCharStringAt.
 *
 * Draws a character string starting at the specified position.
 *
 * @param [in] a  Presentation-space handle (HPS).
 * @param [in] b  Starting position (PPOINTL). The position in world
 *                coordinates at which the string is to be drawn.
 * @param [in] c  Number of characters (LONG). The maximum number is 512.
 * @param [in] d  Characters to be drawn (PCH).
 * @return Correlation/error indicator.
 * @retval GPI_OK    Successful.
 * @retval GPI_HITS  Correlate hit(s).
 * @retval GPI_ERROR Error.
 */
EXTERN LONG APIENTRY16 GPICHARSTRINGAT(HPS a, PPOINTL b, LONG c, PCH d)
{
#ifdef BIT32
	return GpiCharStringAt(a, b, c, d);
#else
	return unimplemented(__FUNCTION__);
#endif
}

/*!
 * @brief 16-bit forwarder for GpiEndArea.
 *
 * Ends the construction of an area started by GpiBeginArea. The area
 * is filled using the current area attributes and mix.
 *
 * @param [in] hps  Presentation-space handle (HPS).
 * @return Correlation/error indicator.
 * @retval GPI_OK    Successful.
 * @retval GPI_HITS  Correlate hit(s).
 * @retval GPI_ERROR Error.
 */
EXTERN LONG APIENTRY16 GPIENDAREA(HPS hps)
{
#ifdef BIT32
	return GpiEndArea(hps);
#else
	return unimplemented(__FUNCTION__);
#endif
}

/*!
 * @brief 16-bit forwarder for GpiLine.
 *
 * Draws a straight line from the current position to the specified point,
 * using the current line attributes and mix. The current position is
 * updated to the end point of the line.
 *
 * @param [in] a  Presentation-space handle (HPS).
 * @param [in] b  End point of the line (PPOINTL). The position in world
 *                coordinates to which the line is to be drawn.
 * @return Correlation/error indicator.
 * @retval GPI_OK    Successful.
 * @retval GPI_HITS  Correlate hit(s).
 * @retval GPI_ERROR Error.
 */
EXTERN LONG APIENTRY16 GPILINE(HPS a, PPOINTL b)
{
#ifdef BIT32
	return GpiLine(a, b);
#else
	return unimplemented(__FUNCTION__);
#endif
}

/*!
 * @brief 16-bit forwarder for GpiMove.
 *
 * Moves the current position to the specified point.
 *
 * @param [in] a  Presentation-space handle (HPS).
 * @param [in] b  New current position (PPOINTL). The position in world
 *                coordinates to which the current position is to be moved.
 * @return Success indicator.
 * @retval TRUE   Successful completion.
 * @retval FALSE  Error occurred.
 */
EXTERN BOOL APIENTRY16 GPIMOVE(HPS a, PPOINTL b)
{
#ifdef BIT32
	return GpiMove(a, b);
#else
	return unimplemented(__FUNCTION__);
#endif
}

/*!
 * @brief 16-bit forwarder for GpiPolyLine.
 *
 * Draws a series of straight lines starting at the current position
 * and connecting the points specified.
 *
 * @param [in] a  Presentation-space handle (HPS).
 * @param [in] b  Number of points (LONG). Must not be negative. Zero is
 *                valid but causes no output.
 * @param [in] c  Array of points (PPOINTL).
 * @return Correlation/error indicator.
 * @retval GPI_OK    Successful.
 * @retval GPI_HITS  Correlate hit(s).
 * @retval GPI_ERROR Error.
 */
EXTERN LONG APIENTRY16 GPIPOLYLINE(HPS a, LONG b, PPOINTL c)
{
#ifdef BIT32
	return GpiPolyLine(a, b, c);
#else
	return unimplemented(__FUNCTION__);
#endif
}

//COLORREF WINAPI GetTextColor(HDC);
/*!
 * @brief 16-bit forwarder for GpiQueryColor.
 *
 * Returns the current line color.
 *
 * @param [in] hps  Presentation-space handle (HPS).
 * @return Current line color.
 * @retval >=0          Color index.
 * @retval CLR_DEFAULT  Default color.
 * @retval GPI_ERROR    Error occurred.
 */
EXTERN LONG APIENTRY16 GPIQUERYCOLOR(HPS hps)
{
#ifdef BIT32
	return GpiQueryColor(hps);
#else
	return unimplemented(__FUNCTION__);
#endif
}

/*!
 * @brief 16-bit forwarder for GpiQueryPattern.
 *
 * Returns the current area pattern index.
 *
 * @param [in] hps  Presentation-space handle (HPS).
 * @return Current area pattern index.
 * @retval >=0          Pattern index.
 * @retval PATSYM_ERROR Error occurred.
 */
EXTERN LONG APIENTRY16 GPIQUERYPATTERN(HPS hps)
{
#ifdef BIT32
	return GpiQueryPattern(hps);
#else
	return unimplemented(__FUNCTION__);
#endif
}

//COLORREF WINAPI SetTextColor(HDC, COLORREF);
/*!
 * @brief 16-bit forwarder for GpiSetColor.
 *
 * Sets the current line color.
 *
 * @param [in] a  Presentation-space handle (HPS).
 * @param [in] b  Color index (LONG).
 * @return Success indicator.
 * @retval TRUE   Successful completion.
 * @retval FALSE  Error occurred.
 */
EXTERN BOOL APIENTRY16 GPISETCOLOR(HPS a, LONG b)
{
#ifdef BIT32
	return GpiSetColor(a, b);
#else
	return unimplemented(__FUNCTION__);
#endif
}

/*!
 * @brief 16-bit forwarder for GpiSetPattern.
 *
 * Sets the current area pattern.
 *
 * @param [in] a  Presentation-space handle (HPS).
 * @param [in] b  Pattern index (LONG). Valid values include PATSYM_SOLID,
 *                PATSYM_BLANK, PATSYM_DENSE1 through PATSYM_DENSE8,
 *                PATSYM_VERT, PATSYM_HORIZ, etc.
 * @return Success indicator.
 * @retval TRUE   Successful completion.
 * @retval FALSE  Error occurred.
 */
EXTERN BOOL APIENTRY16 GPISETPATTERN(HPS a, LONG b)
{
#ifdef BIT32
	return GpiSetPattern(a, b);
#else
	return unimplemented(__FUNCTION__);
#endif
}

/*!
 * @brief 16-bit forwarder for GpiCharStringPos.
 *
 * Draws a character string starting at the current position, with the
 * character increments specified. The characters are drawn within the
 * specified bounding rectangle.
 *
 * @param [in] a  Presentation-space handle (HPS).
 * @param [in] b  Bounding rectangle (PRECTL). The rectangle within which
 *                the string is to be drawn.
 * @param [in] c  Options (ULONG). Controls the direction and other
 *                attributes of the string (e.g., STR8_DIRECTION).
 * @param [in] d  Number of characters (LONG). The maximum number is 512.
 * @param [in] e  Characters to be drawn (PCH).
 * @param [in] f  Array of character increments (PLONG). Specifies the
 *                distance in pels from the start of one character to the
 *                start of the next.
 * @return Correlation/error indicator.
 * @retval GPI_OK    Successful.
 * @retval GPI_HITS  Correlate hit(s).
 * @retval GPI_ERROR Error.
 */
EXTERN LONG APIENTRY16 GPICHARSTRINGPOS(HPS a, PRECTL b, ULONG c, LONG d, PCH e, PLONG f)
{
#ifdef BIT32
	return GpiCharStringPos(a, b, c, d, e, f);
#else
	return unimplemented(__FUNCTION__);
#endif
}

/*!
 * @brief 16-bit forwarder for GpiCharStringPosAt.
 *
 * Draws a character string starting at the specified position, with the
 * character increments specified. The characters are drawn within the
 * specified bounding rectangle.
 *
 * @param [in] a  Presentation-space handle (HPS).
 * @param [in] b  Starting position (PPOINTL). The position in world
 *                coordinates at which the string is to be drawn.
 * @param [in] c  Bounding rectangle (PRECTL). The rectangle within which
 *                the string is to be drawn.
 * @param [in] d  Options (ULONG). Controls the direction and other
 *                attributes of the string.
 * @param [in] e  Number of characters (LONG). The maximum number is 512.
 * @param [in] f  Characters to be drawn (PCH).
 * @param [in] g  Array of character increments (PLONG). Specifies the
 *                distance in pels from the start of one character to the
 *                start of the next.
 * @return Correlation/error indicator.
 * @retval GPI_OK    Successful.
 * @retval GPI_HITS  Correlate hit(s).
 * @retval GPI_ERROR Error.
 */
EXTERN LONG APIENTRY16 GPICHARSTRINGPOSAT(HPS a, PPOINTL b, PRECTL c, ULONG d, LONG e, PCH f, PLONG g)
{
#ifdef BIT32
	return GpiCharStringPosAt(a, b, c, d, e, f, g);
#else
	return unimplemented(__FUNCTION__);
#endif
}

/*!
 * @brief 16-bit forwarder for GpiComment.
 *
 * Inserts a comment in the current retained segment. Comments are
 * ignored by the drawing functions, but can be used by the application
 * to store data in a segment. Note: The 16-bit prototype in this file
 * is missing the data length parameter (lCount) present in the standard
 * 32-bit API.
 *
 * @param [in] a  Presentation-space handle (HPS).
 * @param [in] b  Comment type (LONG). Identifies the type of comment.
 * @param [in] c  Comment data (PBYTE). The data to be inserted as a comment.
 * @return Success indicator.
 * @retval TRUE   Successful completion.
 * @retval FALSE  Error occurred.
 */
EXTERN BOOL APIENTRY16 GPICOMMENT(HPS a, LONG b, PBYTE c)
{
#ifdef BIT32
	return GpiComment(a, b, c);
#else
	return unimplemented(__FUNCTION__);
#endif
}

/*!
 * @brief 16-bit forwarder for GpiFullArc.
 *
 * Draws a full arc (circle or ellipse) with its center at the current
 * position.
 *
 * @param [in] a  Presentation-space handle (HPS).
 * @param [in] b  Direction (LONG). The direction in which the arc is to
 *                be drawn. Valid values: ARC_DIR_NOCURVE,
 *                ARC_DIR_COUNTERCLOCKWISE, ARC_DIR_CLOCKWISE.
 * @param [in] c  Radius (FIXED). The x-radius of the arc in presentation
 *                page coordinates.
 * @return Correlation/error indicator.
 * @retval GPI_OK    Successful.
 * @retval GPI_HITS  Correlate hit(s).
 * @retval GPI_ERROR Error.
 */
EXTERN LONG APIENTRY16 GPIFULLARC(HPS a, LONG b, FIXED c)
{
#ifdef BIT32
	return GpiFullArc(a, b, c);
#else
	return unimplemented(__FUNCTION__);
#endif
}

/*!
 * @brief 16-bit forwarder for GpiImage.
 *
 * Draws an image at the current position.
 *
 * @param [in] a  Presentation-space handle (HPS).
 * @param [in] b  Image type (LONG). Valid values: IMAGE_BITMAP,
 *                IMAGE_METAFILE.
 * @param [in] c  Image size (PSIZEL). The width and height of the image.
 * @param [in] d  Number of bytes in the image data (LONG).
 * @param [in] e  Image data buffer (PBYTE).
 * @return Correlation/error indicator.
 * @retval GPI_OK    Successful.
 * @retval GPI_HITS  Correlate hit(s).
 * @retval GPI_ERROR Error.
 */
EXTERN LONG APIENTRY16 GPIIMAGE(HPS a, LONG b, PSIZEL c, LONG d, PBYTE e)
{
#ifdef BIT32
	return GpiImage(a, b, c, d, e);
#else
	return unimplemented(__FUNCTION__);
#endif
}

/*!
 * @brief 16-bit forwarder for GpiMarker.
 *
 * Draws a marker symbol at the specified position.
 *
 * @param [in] a  Presentation-space handle (HPS).
 * @param [in] b  Position (PPOINTL). The position in world coordinates
 *                at which the marker is to be drawn.
 * @return Correlation/error indicator.
 * @retval GPI_OK    Successful.
 * @retval GPI_HITS  Correlate hit(s).
 * @retval GPI_ERROR Error.
 */
EXTERN LONG APIENTRY16 GPIMARKER(HPS a, PPOINTL b)
{
#ifdef BIT32
	return GpiMarker(a, b);
#else
	return unimplemented(__FUNCTION__);
#endif
}

/*!
 * @brief 16-bit forwarder for GpiPartialArc.
 *
 * Draws a circular or elliptical arc.
 *
 * @param [in] a  Presentation-space handle (HPS).
 * @param [in] b  Center of the arc (PPOINTL). The center point in world
 *                coordinates.
 * @param [in] c  P parameter (FIXED).
 * @param [in] d  Q parameter (FIXED).
 * @param [in] e  R parameter (FIXED).
 * @return Correlation/error indicator.
 * @retval GPI_OK    Successful.
 * @retval GPI_HITS  Correlate hit(s).
 * @retval GPI_ERROR Error.
 */
EXTERN LONG APIENTRY16 GPIPARTIALARC(HPS a, PPOINTL b, FIXED c, FIXED d, FIXED e)
{
#ifdef BIT32
	return GpiPartialArc(a, b, c, d, e);
#else
	return unimplemented(__FUNCTION__);
#endif
}

/*!
 * @brief 16-bit forwarder for GpiPointArc.
 *
 * Draws a circular or elliptical arc defined by three points.
 *
 * @param [in] a  Presentation-space handle (HPS).
 * @param [in] b  Array of points (PPOINTL). An array of three points in
 *                world coordinates that define the arc.
 * @return Correlation/error indicator.
 * @retval GPI_OK    Successful.
 * @retval GPI_HITS  Correlate hit(s).
 * @retval GPI_ERROR Error.
 */
EXTERN LONG APIENTRY16 GPIPOINTARC(HPS a, PPOINTL b)
{
#ifdef BIT32
	return GpiPointArc(a, b);
#else
	return unimplemented(__FUNCTION__);
#endif
}

/*!
 * @brief 16-bit forwarder for GpiPolyFillet.
 *
 * Draws a series of circular arcs connecting a sequence of points.
 *
 * @param [in] a  Presentation-space handle (HPS).
 * @param [in] b  Number of points (LONG). Must not be negative.
 * @param [in] c  Array of points (PPOINTL).
 * @return Correlation/error indicator.
 * @retval GPI_OK    Successful.
 * @retval GPI_HITS  Correlate hit(s).
 * @retval GPI_ERROR Error.
 */
EXTERN LONG APIENTRY16 GPIPOLYFILLET(HPS a, LONG b, PPOINTL c)
{
#ifdef BIT32
	return GpiPolyFillet(a, b, c);
#else
	return unimplemented(__FUNCTION__);
#endif
}

/*!
 * @brief 16-bit forwarder for GpiPolyFilletSharp.
 *
 * Draws a series of circular arcs connecting a sequence of points,
 * with the radii of the arcs specified for each point.
 *
 * @param [in] a  Presentation-space handle (HPS).
 * @param [in] b  Number of points (LONG). Must not be negative.
 * @param [in] c  Array of points (PPOINTL).
 * @param [in] d  Array of radii (PFIXED). The radius of the arc at each
 *                point in presentation page coordinates.
 * @return Correlation/error indicator.
 * @retval GPI_OK    Successful.
 * @retval GPI_HITS  Correlate hit(s).
 * @retval GPI_ERROR Error.
 */
EXTERN LONG APIENTRY16 GPIPOLYFILLETSHARP(HPS a, LONG b, PPOINTL c, PFIXED d)
{
#ifdef BIT32
	return GpiPolyFilletSharp(a, b, c, d);
#else
	return unimplemented(__FUNCTION__);
#endif
}

/*!
 * @brief 16-bit forwarder for GpiPolyMarker.
 *
 * Draws a marker symbol at each of the specified points.
 *
 * @param [in] a  Presentation-space handle (HPS).
 * @param [in] b  Number of points (LONG). Must not be negative.
 * @param [in] c  Array of points (PPOINTL). The positions in world
 *                coordinates at which the markers are to be drawn.
 * @return Correlation/error indicator.
 * @retval GPI_OK    Successful.
 * @retval GPI_HITS  Correlate hit(s).
 * @retval GPI_ERROR Error.
 */
EXTERN LONG APIENTRY16 GPIPOLYMARKER(HPS a, LONG b, PPOINTL c)
{
#ifdef BIT32
	return GpiPolyMarker(a, b, c);
#else
	return unimplemented(__FUNCTION__);
#endif
}

/*!
 * @brief 16-bit forwarder for GpiPolySpline.
 *
 * Draws a series of cubic splines. The splines are defined by a
 * sequence of control points.
 *
 * @param [in] a  Presentation-space handle (HPS).
 * @param [in] b  Number of points (LONG). Must not be negative.
 * @param [in] c  Array of points (PPOINTL). The control points in
 *                world coordinates.
 * @return Correlation/error indicator.
 * @retval GPI_OK    Successful.
 * @retval GPI_HITS  Correlate hit(s).
 * @retval GPI_ERROR Error.
 */
EXTERN LONG APIENTRY16 GPIPOLYSPLINE(HPS a, LONG b, PPOINTL c)
{
#ifdef BIT32
	return GpiPolySpline(a, b, c);
#else
	return unimplemented(__FUNCTION__);
#endif
}

EXTERN BOOL APIENTRY16 GPIPOP(HPS a, LONG b)
{
#ifdef BIT32
	return GpiPop(a, b);
#else
	return unimplemented(__FUNCTION__);
#endif
}

/*!
 * @brief 16-bit forwarder for GpiPtVisible.
 *
 * Determines whether a specified point is visible.
 *
 * @param [in] a  Presentation-space handle (HPS).
 * @param [in] b  Point (PPOINTL). The point to be tested, in world coordinates.
 * @return Visibility indicator.
 * @retval PVIS_VISIBLE   Point is visible.
 * @retval PVIS_INVISIBLE Point is not visible.
 * @retval PVIS_ERROR     Error occurred.
 */
EXTERN LONG APIENTRY16 GPIPTVISIBLE(HPS a, PPOINTL b)
{
#ifdef BIT32
	return GpiPtVisible(a, b);
#else
	return unimplemented(__FUNCTION__);
#endif
}

/*!
 * @brief 16-bit forwarder for GpiQueryArcParams.
 *
 * Returns the current arc parameters, as set by the GpiSetArcParams call.
 *
 * @param [in]  a  Presentation-space handle (HPS).
 * @param [out] b  Arc parameters (PARCPARAMS). Buffer in which the current
 *                 arc parameters are returned.
 * @return Success indicator.
 * @retval TRUE   Successful completion.
 * @retval FALSE  Error occurred.
 */
EXTERN BOOL APIENTRY16 GPIQUERYARCPARAMS(HPS a, PARCPARAMS b)
{
#ifdef BIT32
	return GpiQueryArcParams(a, b);
#else
	return unimplemented(__FUNCTION__);
#endif
}

/*!
 * @brief 16-bit forwarder for GpiQueryAttrMode.
 *
 * Returns the current attribute mode, as set by the GpiSetAttrMode call.
 *
 * @param [in] hps  Presentation-space handle (HPS).
 * @return Current attribute mode or error indicator.
 * @retval AM_NOPUB  Attributes are not public.
 * @retval AM_PUB    Attributes are public.
 * @retval AM_ERROR  Error occurred.
 */
EXTERN LONG APIENTRY16 GPIQUERYATTRMODE(HPS hps)
{
#ifdef BIT32
	return GpiQueryAttrMode(hps);
#else
	return unimplemented(__FUNCTION__);
#endif
}

/*!
 * @brief 16-bit forwarder for GpiQueryAttrs.
 *
 * Returns the current values of the specified attributes.
 *
 * @param [in]  a  Presentation-space handle (HPS).
 * @param [in]  b  Primitive type (LONG). The type of primitive for which
 *                 attribute values are to be queried (PRIM_LINE, PRIM_CHAR,
 *                 PRIM_MARKER, PRIM_AREA, or PRIM_IMAGE).
 * @param [in]  c  Attributes mask (ULONG). Each flag that is set indicates
 *                 that the value of the corresponding attribute is to be
 *                 returned in the Attrs buffer.
 * @param [out] d  Attributes (PBUNDLE). A buffer in which is returned the
 *                 value of each attribute for which the AttrMask flag is set.
 * @return Success indicator.
 * @retval TRUE   Successful completion.
 * @retval FALSE  Error occurred.
 */
EXTERN LONG APIENTRY16 GPIQUERYATTRS(HPS a, LONG b, ULONG c, PBUNDLE d)
{
#ifdef BIT32
	return GpiQueryAttrs(a, b, c, d);
#else
	return unimplemented(__FUNCTION__);
#endif
}

//COLORREF WINAPI GetBkColor(HDC);
/*!
 * @brief 16-bit forwarder for GpiQueryBackColor.
 *
 * Returns the current background color.
 *
 * @param [in] hps  Presentation-space handle (HPS).
 * @return Current background color.
 * @retval >=0          Color index.
 * @retval CLR_DEFAULT  Default color.
 * @retval GPI_ERROR    Error occurred.
 */
EXTERN LONG APIENTRY16 GPIQUERYBACKCOLOR(HPS hps)
{
#ifdef BIT32
	return GpiQueryBackColor(hps);
#else
	return unimplemented(__FUNCTION__);
#endif
}

/*!
 * @brief 16-bit forwarder for GpiQueryBackMix.
 *
 * Returns the current background mix.
 *
 * @param [in] hps  Presentation-space handle (HPS).
 * @return Current background mix.
 * @retval >0            Background mix mode (e.g., BM_OVERPAINT, BM_LEAVEALONE,
 *                       BM_MERGEPEN, BM_ERASE, BM_PAINTPRESERVE, etc.).
 * @retval GPI_ALTERROR  Error occurred.
 */
EXTERN LONG APIENTRY16 GPIQUERYBACKMIX(HPS hps)
{
#ifdef BIT32
	return GpiQueryBackMix(hps);
#else
	return unimplemented(__FUNCTION__);
#endif
}

/*!
 * @brief 16-bit forwarder for GpiQueryCharAngle.
 *
 * Returns the current character angle, as set by the GpiSetCharAngle call.
 *
 * @param [in]  a  Presentation-space handle (HPS).
 * @param [out] b  Character angle (PGRADIENTL). A gradient structure
 *                 containing the adjacent and opposite sides of the
 *                 right-angled triangle defining the angle.
 * @return Success indicator.
 * @retval TRUE   Successful completion.
 * @retval FALSE  Error occurred.
 */
EXTERN BOOL APIENTRY16 GPIQUERYCHARANGLE(HPS a, PGRADIENTL b)
{
#ifdef BIT32
	return GpiQueryCharAngle(a, b);
#else
	return unimplemented(__FUNCTION__);
#endif
}

/*!
 * @brief 16-bit forwarder for GpiQueryCharBox.
 *
 * Returns the current character box size, as set by the GpiSetCharBox call.
 *
 * @param [in]  a  Presentation-space handle (HPS).
 * @param [out] b  Character box (PSIZEF). A size structure containing the
 *                 width and height of the character box in presentation
 *                 page coordinates.
 * @return Success indicator.
 * @retval TRUE   Successful completion.
 * @retval FALSE  Error occurred.
 */
EXTERN BOOL APIENTRY16 GPIQUERYCHARBOX(HPS a, PSIZEF b)
{
#ifdef BIT32
	return GpiQueryCharBox(a, b);
#else
	return unimplemented(__FUNCTION__);
#endif
}

/*!
 * @brief 16-bit forwarder for GpiQueryCharDirection.
 *
 * Returns the current character direction, as set by the
 * GpiSetCharDirection call.
 *
 * @param [in] hps  Presentation-space handle (HPS).
 * @return Current character direction or error indicator.
 * @retval >0            Direction mode (e.g., CD_NORMAL, CD_LEFTRIGHT,
 *                       CD_TOPBOTTOM).
 * @retval GPI_ALTERROR  Error occurred.
 */
EXTERN LONG APIENTRY16 GPIQUERYCHARDIRECTION(HPS hps)
{
#ifdef BIT32
	return GpiQueryCharDirection(hps);
#else
	return unimplemented(__FUNCTION__);
#endif
}

/*!
 * @brief 16-bit forwarder for GpiQueryCharMode.
 *
 * Returns the current character mode, as set by the GpiSetCharMode call.
 *
 * @param [in] hps  Presentation-space handle (HPS).
 * @return Current character mode or error indicator.
 * @retval CHARMODE_VECTOR   Vector mode is active.
 * @retval CHARMODE_MATRIX   Matrix mode is active.
 * @retval GPI_ALTERROR      Error occurred.
 */
EXTERN LONG APIENTRY16 GPIQUERYCHARMODE(HPS hps)
{
#ifdef BIT32
	return GpiQueryCharMode(hps);
#else
	return unimplemented(__FUNCTION__);
#endif
}

/*!
 * @brief 16-bit forwarder for GpiQueryCharSet.
 *
 * Returns the current character set identifier, as set by the
 * GpiSetCharSet call.
 *
 * @param [in] hps  Presentation-space handle (HPS).
 * @return Current character set identifier or error indicator.
 * @retval >=0           Valid character set identifier.
 * @retval GPI_ALTERROR  Error occurred.
 */
EXTERN LONG APIENTRY16 GPIQUERYCHARSET(HPS hps)
{
#ifdef BIT32
	return GpiQueryCharSet(hps);
#else
	return unimplemented(__FUNCTION__);
#endif
}

/*!
 * @brief 16-bit forwarder for GpiQueryCharShear.
 *
 * Returns the current character shear values, as set by the
 * GpiSetCharShear call.
 *
 * @param [in]  a  Presentation-space handle (HPS).
 * @param [out] b  Character shear (PPOINTL). A point structure containing
 *                 the current shear values in presentation page coordinates.
 * @return Success indicator.
 * @retval TRUE   Successful completion.
 * @retval FALSE  Error occurred.
 */
EXTERN BOOL APIENTRY16 GPIQUERYCHARSHEAR(HPS a, PPOINTL b)
{
#ifdef BIT32
	return GpiQueryCharShear(a, b);
#else
	return unimplemented(__FUNCTION__);
#endif
}

/*!
 * @brief 16-bit forwarder for GpiQueryCharStringPos.
 *
 * Calculates the end position and the width of a string drawn at the
 * current position, without actually drawing it.
 *
 * @param [in]  a  Presentation-space handle (HPS).
 * @param [in]  b  Options (ULONG). Controls the direction and other
 *                 attributes of the string.
 * @param [in]  c  Number of characters (LONG).
 * @param [in]  d  Characters (PCH). The string to be measured.
 * @param [in]  e  Array of character increments (PLONG).
 * @param [out] f  End position (PPOINTL). The position where the next
 *                 character would be drawn.
 * @return Success indicator.
 * @retval TRUE   Successful completion.
 * @retval FALSE  Error occurred.
 */
EXTERN BOOL APIENTRY16 GPIQUERYCHARSTRINGPOS(HPS a, ULONG b, LONG c, PCH d, PLONG e, PPOINTL f)
{
#ifdef BIT32
	return GpiQueryCharStringPos(a, b, c, d, e, f);
#else
	return unimplemented(__FUNCTION__);
#endif
}

/*!
 * @brief 16-bit forwarder for GpiQueryCharStringPosAt.
 *
 * Calculates the end position and the width of a string drawn at the
 * specified position, without actually drawing it.
 *
 * @param [in]  a  Presentation-space handle (HPS).
 * @param [in]  b  Starting position (PPOINTL).
 * @param [in]  c  Options (ULONG). Controls the direction and other
 *                 attributes of the string.
 * @param [in]  d  Number of characters (LONG).
 * @param [in]  e  Characters (PCH). The string to be measured.
 * @param [in]  f  Array of character increments (PLONG).
 * @param [out] g  End position (PPOINTL). The position where the next
 *                 character would be drawn.
 * @return Success indicator.
 * @retval TRUE   Successful completion.
 * @retval FALSE  Error occurred.
 */
EXTERN BOOL APIENTRY16 GPIQUERYCHARSTRINGPOSAT(HPS a, PPOINTL b, ULONG c, LONG d, PCH e, PLONG f, PPOINTL g)
{
#ifdef BIT32
	return GpiQueryCharStringPosAt(a, b, c, d, e, f, g);
#else
	return unimplemented(__FUNCTION__);
#endif
}

/*!
 * @brief 16-bit forwarder for GpiQueryCurrentPosition.
 *
 * Returns the current graphics position.
 *
 * @param [in]  a  Presentation-space handle (HPS).
 * @param [out] b  Current position (PPOINTL). The current position in
 *                 world coordinates.
 * @return Success indicator.
 * @retval TRUE   Successful completion.
 * @retval FALSE  Error occurred.
 */
EXTERN BOOL APIENTRY16 GPIQUERYCURRENTPOSITION(HPS a, PPOINTL b)
{
#ifdef BIT32
	return GpiQueryCurrentPosition(a, b);
#else
	return unimplemented(__FUNCTION__);
#endif
}

/*!
 * @brief 16-bit forwarder for GpiQueryDefCharBox.
 *
 * Returns the default character box size. Note: The 16-bit prototype
 * uses PSIZEL instead of the standard 32-bit PSIZEF structure.
 *
 * @param [in]  a  Presentation-space handle (HPS).
 * @param [out] b  Default character box (PSIZEL). A size structure
 *                 containing the default width and height of the
 *                 character box in presentation page coordinates.
 * @return Success indicator.
 * @retval TRUE   Successful completion.
 * @retval FALSE  Error occurred.
 */
EXTERN BOOL APIENTRY16 GPIQUERYDEFCHARBOX(HPS a, PSIZEL b)
{
#ifdef BIT32
	return GpiQueryDefCharBox(a, b);
#else
	return unimplemented(__FUNCTION__);
#endif
}

/*!
 * @brief 16-bit forwarder for GpiQueryLineEnd.
 *
 * Returns the current line end style, as set by the GpiSetLineEnd call.
 *
 * @param [in] hps  Presentation-space handle (HPS).
 * @return Current line end style or error indicator.
 * @retval >0            Line end style (e.g., LINEEND_FLAT, LINEEND_SQUARE,
 *                       LINEEND_ROUND).
 * @retval GPI_ALTERROR  Error occurred.
 */
EXTERN LONG APIENTRY16 GPIQUERYLINEEND(HPS hps)
{
#ifdef BIT32
	return GpiQueryLineEnd(hps);
#else
	return unimplemented(__FUNCTION__);
#endif
}

/*!
 * @brief 16-bit forwarder for GpiQueryLineJoin.
 *
 * Returns the current line join style, as set by the GpiSetLineJoin call.
 *
 * @param [in] hps  Presentation-space handle (HPS).
 * @return Current line join style or error indicator.
 * @retval >0            Line join style (e.g., LINEJOIN_ROUND,
 *                       LINEJOIN_BEVEL, LINEJOIN_MITER).
 * @retval GPI_ALTERROR  Error occurred.
 */
EXTERN LONG APIENTRY16 GPIQUERYLINEJOIN(HPS hps)
{
#ifdef BIT32
	return GpiQueryLineJoin(hps);
#else
	return unimplemented(__FUNCTION__);
#endif
}

/*!
 * @brief 16-bit forwarder for GpiQueryLineType.
 *
 * Returns the current line type, as set by the GpiSetLineType call.
 *
 * @param [in] hps  Presentation-space handle (HPS).
 * @return Current line type or error indicator.
 * @retval >0            Line type (e.g., LINETYPE_SOLID, LINETYPE_DASHED,
 *                       LINETYPE_DOT, LINETYPE_DASHDOT, LINETYPE_DASHDDOT,
 *                       LINETYPE_INVISIBLE).
 * @retval GPI_ALTERROR  Error occurred.
 */
EXTERN LONG APIENTRY16 GPIQUERYLINETYPE(HPS hps)
{
#ifdef BIT32
	return GpiQueryLineType(hps);
#else
	return unimplemented(__FUNCTION__);
#endif
}

/*!
 * @brief 16-bit forwarder for GpiQueryLineWidth.
 *
 * Returns the current line width, as set by the GpiSetLineWidth call.
 *
 * @param [in] hps  Presentation-space handle (HPS).
 * @return Current line width in presentation page units or error indicator.
 * @retval >=0            Line width (FIXED).
 * @retval GPI_ALTERROR   Error occurred.
 */
EXTERN FIXED APIENTRY16 GPIQUERYLINEWIDTH(HPS hps)
{
#ifdef BIT32
	return GpiQueryLineWidth(hps);
#else
	return unimplemented(__FUNCTION__);
#endif
}

/*!
 * @brief 16-bit forwarder for GpiQueryLineWidthGeom.
 *
 * Returns the current line width geometric setting, as set by the
 * GpiSetLineWidthGeom call.
 *
 * @param [in] hps  Presentation-space handle (HPS).
 * @return Current line width geometric setting or error indicator.
 * @retval >0            Line width geometric setting (e.g., LWIDTH_GEOM,
 *                       LWIDTH_NOGEOM).
 * @retval GPI_ALTERROR  Error occurred.
 */
EXTERN LONG APIENTRY16 GPIQUERYLINEWIDTHGEOM(HPS hps)
{
#ifdef BIT32
	return GpiQueryLineWidthGeom(hps);
#else
	return unimplemented(__FUNCTION__);
#endif
}

/*!
 * @brief 16-bit forwarder for GpiQueryMarker.
 *
 * Returns the current marker symbol index.
 *
 * @param [in] hps  Presentation-space handle (HPS).
 * @return Current marker symbol index or error indicator.
 * @retval >0            Marker symbol index (e.g., MARKSYM_STAR, MARKSYM_PLUS,
 *                       MARKSYM_CROSS, MARKSYM_DIAMOND, MARKSYM_X, MARKSYM_CIRCLE,
 *                       MARKSYM_SQUARE).
 * @retval GPI_ALTERROR  Error occurred.
 */
EXTERN LONG APIENTRY16 GPIQUERYMARKER(HPS hps)
{
#ifdef BIT32
	return GpiQueryMarker(hps);
#else
	return unimplemented(__FUNCTION__);
#endif
}

/*!
 * @brief 16-bit forwarder for GpiQueryMarkerBox.
 *
 * Returns the current marker box size.
 *
 * @param [in]  a  Presentation-space handle (HPS).
 * @param [out] b  Marker box (PSIZEF). A size structure containing the
 *                 width and height of the marker box in presentation
 *                 page coordinates.
 * @return Success indicator.
 * @retval TRUE   Successful completion.
 * @retval FALSE  Error occurred.
 */
EXTERN BOOL APIENTRY16 GPIQUERYMARKERBOX(HPS a, PSIZEF b)
{
#ifdef BIT32
	return GpiQueryMarkerBox(a, b);
#else
	return unimplemented(__FUNCTION__);
#endif
}

/*!
 * @brief 16-bit forwarder for GpiQueryMarkerSet.
 *
 * Returns the current marker set identifier.
 *
 * @param [in] hps  Presentation-space handle (HPS).
 * @return Current marker set identifier or error indicator.
 * @retval >=0           Valid marker set identifier.
 * @retval GPI_ALTERROR  Error occurred.
 */
EXTERN LONG APIENTRY16 GPIQUERYMARKERSET(HPS hps)
{
#ifdef BIT32
	return GpiQueryMarkerSet(hps);
#else
	return unimplemented(__FUNCTION__);
#endif
}

/*!
 * @brief 16-bit forwarder for GpiQueryMix.
 *
 * Returns the current foreground mix mode, as set by the GpiSetMix call.
 *
 * @param [in] hps  Presentation-space handle (HPS).
 * @return Current foreground mix mode or error indicator.
 * @retval >0            Mix mode (e.g., FM_OVERPAINT, FM_LEAVEALONE,
 *                       FM_MERGEPEN, FM_ERASE, FM_PAINTPRESERVE, etc.).
 * @retval GPI_ALTERROR  Error occurred.
 */
EXTERN LONG APIENTRY16 GPIQUERYMIX(HPS hps)
{
#ifdef BIT32
	return GpiQueryMix(hps);
#else
	return unimplemented(__FUNCTION__);
#endif
}

/*!
 * @brief 16-bit forwarder for GpiQueryPatternRefPoint.
 *
 * Returns the current pattern reference point, as set by the
 * GpiSetPatternRefPoint call.
 *
 * @param [in]  a  Presentation-space handle (HPS).
 * @param [out] b  Pattern reference point (PPOINTL). The reference point
 *                 in presentation page coordinates.
 * @return Success indicator.
 * @retval TRUE   Successful completion.
 * @retval FALSE  Error occurred.
 */
EXTERN BOOL APIENTRY16 GPIQUERYPATTERNREFPOINT(HPS a, PPOINTL b)
{
#ifdef BIT32
	return GpiQueryPatternRefPoint(a, b);
#else
	return unimplemented(__FUNCTION__);
#endif
}

/*!
 * @brief 16-bit forwarder for GpiQueryPatternSet.
 *
 * Returns the current pattern set identifier.
 *
 * @param [in] hps  Presentation-space handle (HPS).
 * @return Current pattern set identifier or error indicator.
 * @retval >=0           Valid pattern set identifier.
 * @retval GPI_ALTERROR  Error occurred.
 */
EXTERN LONG APIENTRY16 GPIQUERYPATTERNSET(HPS hps)
{
#ifdef BIT32
	return GpiQueryPatternSet(hps);
#else
	return unimplemented(__FUNCTION__);
#endif
}

/*!
 * @brief 16-bit forwarder for GpiQueryTextBox.
 *
 * Returns the bounding box of a character string if it were drawn at
 * the specified position, without actually drawing it.
 *
 * @param [in]  a  Presentation-space handle (HPS).
 * @param [in]  b  Number of characters (LONG).
 * @param [in]  c  Characters to be measured (PCH).
 * @param [in]  d  Length of the array in elements (LONG). Must be 5.
 * @param [out] e  Array of points defining the bounding box (PPOINTL).
 *                 The first four points define the corners of the bounding
 *                 box in presentation page coordinates. The fifth point is
 *                 the position where the next character would be drawn.
 * @return Success indicator.
 * @retval TRUE   Successful completion.
 * @retval FALSE  Error occurred.
 */
EXTERN BOOL APIENTRY16 GPIQUERYTEXTBOX(HPS a, LONG b, PCH c, LONG d, PPOINTL e)
{
#ifdef BIT32
	return GpiQueryTextBox(a, b, c, d, e);
#else
	return unimplemented(__FUNCTION__);
#endif
}

/*!
 * @brief 16-bit forwarder for GpiRectVisible.
 *
 * Determines whether any part of the specified rectangle is visible
 * within the current clipping region.
 *
 * @param [in] a  Presentation-space handle (HPS).
 * @param [in] b  Rectangle (PRECTL). The rectangle to be tested, in
 *                world coordinates.
 * @return Visibility indicator.
 * @retval PVIS_VISIBLE   Part or all of the rectangle is visible.
 * @retval PVIS_INVISIBLE The rectangle is not visible.
 * @retval PVIS_ERROR     Error occurred.
 */
EXTERN LONG APIENTRY16 GPIRECTVISIBLE(HPS a, PRECTL b)
{
#ifdef BIT32
	return GpiRectVisible(a, b);
#else
	return unimplemented(__FUNCTION__);
#endif
}

/*!
 * @brief 16-bit forwarder for GpiSetArcParams.
 *
 * Sets the current arc parameters, which are used by subsequent
 * GpiPartialArc and GpiPointArc calls.
 *
 * @param [in] a  Presentation-space handle (HPS).
 * @param [in] b  Arc parameters (PARCPARAMS). This structure has four
 *                elements: p, q, r, and s.
 * @return Success indicator.
 * @retval TRUE   Successful completion.
 * @retval FALSE  Error occurred.
 */
EXTERN BOOL APIENTRY16 GPISETARCPARAMS(HPS a, PARCPARAMS b)
{
#ifdef BIT32
	return GpiSetArcParams(a, b);
#else
	return unimplemented(__FUNCTION__);
#endif
}

/*!
 * @brief 16-bit forwarder for GpiSetAttrMode.
 *
 * Sets the attribute mode, which controls whether attribute changes
 * are public (saved in segments) or private (affecting only the
 * current presentation space).
 *
 * @param [in] hps    Presentation-space handle (HPS).
 * @param [in] lMode  Attribute mode (LONG). Valid values: AM_NOPUB (attributes
 *                    are not public), AM_PUB (attributes are public).
 * @return Success indicator.
 * @retval TRUE   Successful completion.
 * @retval FALSE  Error occurred.
 */
EXTERN BOOL APIENTRY16 GPISETATTRMODE(HPS hps, LONG lMode)
{
#ifdef BIT32
	return GpiSetAttrMode(hps, lMode);
#else
	return unimplemented(__FUNCTION__);
#endif
}

/*!
 * @brief 16-bit forwarder for GpiSetAttrs.
 *
 * Sets the current values of the specified attributes.
 *
 * @param [in] a  Presentation-space handle (HPS).
 * @param [in] b  Primitive type (LONG). The type of primitive for which
 *                attribute values are to be set (PRIM_LINE, PRIM_CHAR,
 *                PRIM_MARKER, PRIM_AREA, or PRIM_IMAGE).
 * @param [in] c  Attributes mask (ULONG). Each flag that is set indicates
 *                that the Attrs buffer contains data for the corresponding
 *                attribute.
 * @param [in] d  Default attributes mask (ULONG). Each flag that is set
 *                indicates that the default value of the corresponding
 *                attribute is to be used.
 * @param [in] e  Attributes (PBUNDLE). A structure containing the attribute
 *                values to be set.
 * @return Success indicator.
 * @retval TRUE   Successful completion.
 * @retval FALSE  Error occurred.
 */
EXTERN BOOL APIENTRY16 GPISETATTRS(HPS a, LONG b, ULONG c, ULONG d, PBUNDLE e)
{
#ifdef BIT32
	return GpiSetAttrs(a, b, c, d, e);
#else
	return unimplemented(__FUNCTION__);
#endif
}

//COLORREF WINAPI SetBkColor(HDC, COLORREF);
/*!
 * @brief 16-bit forwarder for GpiSetBackColor.
 *
 * Sets the current background color.
 *
 * @param [in] a  Presentation-space handle (HPS).
 * @param [in] b  Background color index (LONG).
 * @return Success indicator.
 * @retval TRUE   Successful completion.
 * @retval FALSE  Error occurred.
 */
EXTERN BOOL APIENTRY16 GPISETBACKCOLOR(HPS a, LONG b)
{
#ifdef BIT32
	return GpiSetBackColor(a, b);
#else
	return unimplemented(__FUNCTION__);
#endif
}

/*!
 * @brief 16-bit forwarder for GpiSetBackMix.
 *
 * Sets the current background mix mode.
 *
 * @param [in] a  Presentation-space handle (HPS).
 * @param [in] b  Background mix mode (LONG). Valid values include
 *                BM_OVERPAINT, BM_LEAVEALONE, BM_MERGEPEN, BM_ERASE,
 *                BM_PAINTPRESERVE, etc.
 * @return Success indicator.
 * @retval TRUE   Successful completion.
 * @retval FALSE  Error occurred.
 */
EXTERN BOOL APIENTRY16 GPISETBACKMIX(HPS a, LONG b)
{
#ifdef BIT32
	return GpiSetBackMix(a, b);
#else
	return unimplemented(__FUNCTION__);
#endif
}

/*!
 * @brief 16-bit forwarder for GpiSetCharAngle.
 *
 * Sets the character angle for subsequent character string operations.
 *
 * @param [in] a  Presentation-space handle (HPS).
 * @param [in] b  Character angle (PGRADIENTL). A gradient structure
 *                containing the adjacent and opposite sides of the
 *                right-angled triangle defining the angle.
 * @return Success indicator.
 * @retval TRUE   Successful completion.
 * @retval FALSE  Error occurred.
 */
EXTERN BOOL APIENTRY16 GPISETCHARANGLE(HPS a, PGRADIENTL b)
{
#ifdef BIT32
	return GpiSetCharAngle(a, b);
#else
	return unimplemented(__FUNCTION__);
#endif
}

/*!
 * @brief 16-bit forwarder for GpiSetCharBox.
 *
 * Sets the character box size for subsequent character string operations.
 *
 * @param [in] a  Presentation-space handle (HPS).
 * @param [in] b  Character box (PSIZEF). A size structure containing the
 *                width and height of the character box in presentation
 *                page coordinates.
 * @return Success indicator.
 * @retval TRUE   Successful completion.
 * @retval FALSE  Error occurred.
 */
EXTERN BOOL APIENTRY16 GPISETCHARBOX(HPS a, PSIZEF b)
{
#ifdef BIT32
	return GpiSetCharBox(a, b);
#else
	return unimplemented(__FUNCTION__);
#endif
}

/*!
 * @brief 16-bit forwarder for GpiSetCharDirection.
 *
 * Sets the character direction for subsequent character string operations.
 *
 * @param [in] a  Presentation-space handle (HPS).
 * @param [in] b  Character direction (LONG). Valid values include
 *                CD_NORMAL, CD_LEFTRIGHT, CD_TOPBOTTOM.
 * @return Success indicator.
 * @retval TRUE   Successful completion.
 * @retval FALSE  Error occurred.
 */
EXTERN BOOL APIENTRY16 GPISETCHARDIRECTION(HPS a, LONG b)
{
#ifdef BIT32
	return GpiSetCharDirection(a, b);
#else
	return unimplemented(__FUNCTION__);
#endif
}

/*!
 * @brief 16-bit forwarder for GpiSetCharMode.
 *
 * Sets the character mode for subsequent character string operations.
 *
 * @param [in] a  Presentation-space handle (HPS).
 * @param [in] b  Character mode (LONG). Valid values: CHARMODE_VECTOR,
 *                CHARMODE_MATRIX.
 * @return Success indicator.
 * @retval TRUE   Successful completion.
 * @retval FALSE  Error occurred.
 */
EXTERN BOOL APIENTRY16 GPISETCHARMODE(HPS a, LONG b)
{
#ifdef BIT32
	return GpiSetCharMode(a, b);
#else
	return unimplemented(__FUNCTION__);
#endif
}

/*!
 * @brief 16-bit forwarder for GpiSetCharSet.
 *
 * Selects a logical font for subsequent character string operations.
 *
 * @param [in] a  Presentation-space handle (HPS).
 * @param [in] b  Character set identifier (LONG). The local identifier
 *                (Lcid) of the logical font to be selected.
 * @return Success indicator.
 * @retval TRUE   Successful completion.
 * @retval FALSE  Error occurred.
 */
EXTERN BOOL APIENTRY16 GPISETCHARSET(HPS a, LONG b)
{
#ifdef BIT32
	return GpiSetCharSet(a, b);
#else
	return unimplemented(__FUNCTION__);
#endif
}

/*!
 * @brief 16-bit forwarder for GpiSetCharShear.
 *
 * Sets the character shear values for subsequent character string operations.
 *
 * @param [in] a  Presentation-space handle (HPS).
 * @param [in] b  Character shear (PPOINTL). A point structure containing the
 *                shear values in presentation page coordinates.
 * @return Success indicator.
 * @retval TRUE   Successful completion.
 * @retval FALSE  Error occurred.
 */
EXTERN BOOL APIENTRY16 GPISETCHARSHEAR(HPS a, PPOINTL b)
{
#ifdef BIT32
	return GpiSetCharShear(a, b);
#else
	return unimplemented(__FUNCTION__);
#endif
}

/*!
 * @brief 16-bit forwarder for GpiSetCurrentPosition.
 *
 * Sets the current graphics position.
 *
 * @param [in] a  Presentation-space handle (HPS).
 * @param [in] b  New current position (PPOINTL). The position in world
 *                coordinates to which the current position is to be set.
 * @return Success indicator.
 * @retval TRUE   Successful completion.
 * @retval FALSE  Error occurred.
 */
EXTERN BOOL APIENTRY16 GPISETCURRENTPOSITION(HPS a, PPOINTL b)
{
#ifdef BIT32
	return GpiSetCurrentPosition(a, b);
#else
	return unimplemented(__FUNCTION__);
#endif
}

/*!
 * @brief 16-bit forwarder for GpiSetLineEnd.
 *
 * Sets the current line end style.
 *
 * @param [in] a  Presentation-space handle (HPS).
 * @param [in] b  Line end style (LONG). Valid values include LINEEND_FLAT,
 *                LINEEND_SQUARE, LINEEND_ROUND.
 * @return Success indicator.
 * @retval TRUE   Successful completion.
 * @retval FALSE  Error occurred.
 */
EXTERN BOOL APIENTRY16 GPISETLINEEND(HPS a, LONG b)
{
#ifdef BIT32
	return GpiSetLineEnd(a, b);
#else
	return unimplemented(__FUNCTION__);
#endif
}

/*!
 * @brief 16-bit forwarder for GpiSetLineJoin.
 *
 * Sets the current line join style.
 *
 * @param [in] a  Presentation-space handle (HPS).
 * @param [in] b  Line join style (LONG). Valid values include LINEJOIN_ROUND,
 *                LINEJOIN_BEVEL, LINEJOIN_MITER.
 * @return Success indicator.
 * @retval TRUE   Successful completion.
 * @retval FALSE  Error occurred.
 */
EXTERN BOOL APIENTRY16 GPISETLINEJOIN(HPS a, LONG b)
{
#ifdef BIT32
	return GpiSetLineJoin(a, b);
#else
	return unimplemented(__FUNCTION__);
#endif
}

/*!
 * @brief 16-bit forwarder for GpiSetLineType.
 *
 * Sets the current line type.
 *
 * @param [in] a  Presentation-space handle (HPS).
 * @param [in] b  Line type (LONG). Valid values include LINETYPE_SOLID,
 *                LINETYPE_DASHED, LINETYPE_DOT, LINETYPE_DASHDOT,
 *                LINETYPE_DASHDDOT, LINETYPE_INVISIBLE.
 * @return Success indicator.
 * @retval TRUE   Successful completion.
 * @retval FALSE  Error occurred.
 */
EXTERN BOOL APIENTRY16 GPISETLINETYPE(HPS a, LONG b)
{
#ifdef BIT32
	return GpiSetLineType(a, b);
#else
	return unimplemented(__FUNCTION__);
#endif
}

/*!
 * @brief 16-bit forwarder for GpiSetLineWidth.
 *
 * Sets the current line width.
 *
 * @param [in] a  Presentation-space handle (HPS).
 * @param [in] b  Line width (FIXED). The width of the line in presentation
 *                page coordinates.
 * @return Success indicator.
 * @retval TRUE   Successful completion.
 * @retval FALSE  Error occurred.
 */
EXTERN BOOL APIENTRY16 GPISETLINEWIDTH(HPS a, FIXED b)
{
#ifdef BIT32
	return GpiSetLineWidth(a, b);
#else
	return unimplemented(__FUNCTION__);
#endif
}

/*!
 * @brief 16-bit forwarder for GpiSetLineWidthGeom.
 *
 * Sets the current line width geometric setting.
 *
 * @param [in] a  Presentation-space handle (HPS).
 * @param [in] b  Line width geometric setting (LONG). Valid values include
 *                LWIDTH_GEOM and LWIDTH_NOGEOM.
 * @return Success indicator.
 * @retval TRUE   Successful completion.
 * @retval FALSE  Error occurred.
 */
EXTERN BOOL APIENTRY16 GPISETLINEWIDTHGEOM(HPS a, LONG b)
{
#ifdef BIT32
	return GpiSetLineWidthGeom(a, b);
#else
	return unimplemented(__FUNCTION__);
#endif
}

/*!
 * @brief 16-bit forwarder for GpiSetMarker.
 *
 * Sets the current marker symbol index.
 *
 * @param [in] a  Presentation-space handle (HPS).
 * @param [in] b  Marker symbol index (LONG). Valid values include MARKSYM_STAR,
 *                MARKSYM_PLUS, MARKSYM_CROSS, MARKSYM_DIAMOND, MARKSYM_X,
 *                MARKSYM_CIRCLE, MARKSYM_SQUARE.
 * @return Success indicator.
 * @retval TRUE   Successful completion.
 * @retval FALSE  Error occurred.
 */
EXTERN BOOL APIENTRY16 GPISETMARKER(HPS a, LONG b)
{
#ifdef BIT32
	return GpiSetMarker(a, b);
#else
	return unimplemented(__FUNCTION__);
#endif
}

/*!
 * @brief 16-bit forwarder for GpiSetMarkerBox.
 *
 * Sets the current marker box size.
 *
 * @param [in] a  Presentation-space handle (HPS).
 * @param [in] b  Marker box (PSIZEF). A size structure containing the
 *                width and height of the marker box in presentation
 *                page coordinates.
 * @return Success indicator.
 * @retval TRUE   Successful completion.
 * @retval FALSE  Error occurred.
 */
EXTERN BOOL APIENTRY16 GPISETMARKERBOX(HPS a, PSIZEF b)
{
#ifdef BIT32
	return GpiSetMarkerBox(a, b);
#else
	return unimplemented(__FUNCTION__);
#endif
}

/*!
 * @brief 16-bit forwarder for GpiSetMarkerSet.
 *
 * Sets the current marker set identifier.
 *
 * @param [in] a  Presentation-space handle (HPS).
 * @param [in] b  Marker set identifier (LONG). The local identifier (Lcid)
 *                of the marker set to be selected.
 * @return Success indicator.
 * @retval TRUE   Successful completion.
 * @retval FALSE  Error occurred.
 */
EXTERN BOOL APIENTRY16 GPISETMARKERSET(HPS a, LONG b)
{
#ifdef BIT32
	return GpiSetMarkerSet(a, b);
#else
	return unimplemented(__FUNCTION__);
#endif
}

/*!
 * @brief 16-bit forwarder for GpiSetMix.
 *
 * Sets the current foreground mix mode.
 *
 * @param [in] a  Presentation-space handle (HPS).
 * @param [in] b  Foreground mix mode (LONG). Valid values include
 *                FM_OVERPAINT, FM_LEAVEALONE, FM_MERGEPEN, FM_ERASE,
 *                FM_PAINTPRESERVE, etc.
 * @return Success indicator.
 * @retval TRUE   Successful completion.
 * @retval FALSE  Error occurred.
 */
EXTERN BOOL APIENTRY16 GPISETMIX(HPS a, LONG b)
{
#ifdef BIT32
	return GpiSetMix(a, b);
#else
	return unimplemented(__FUNCTION__);
#endif
}

/*!
 * @brief 16-bit forwarder for GpiSetPatternRefPoint.
 *
 * Sets the current pattern reference point.
 *
 * @param [in] a  Presentation-space handle (HPS).
 * @param [in] b  Pattern reference point (PPOINTL). The reference point
 *                in presentation page coordinates.
 * @return Success indicator.
 * @retval TRUE   Successful completion.
 * @retval FALSE  Error occurred.
 */
EXTERN BOOL APIENTRY16 GPISETPATTERNREFPOINT(HPS a, PPOINTL b)
{
#ifdef BIT32
	return GpiSetPatternRefPoint(a, b);
#else
	return unimplemented(__FUNCTION__);
#endif
}

/*!
 * @brief 16-bit forwarder for GpiSetPatternSet.
 *
 * Selects a pattern set for use in subsequent area fill operations.
 *
 * @param [in] a  Presentation-space handle (HPS).
 * @param [in] b  Pattern set identifier (LONG). The local identifier (Lcid)
 *                of the pattern set to be selected.
 * @return Success indicator.
 * @retval TRUE   Successful completion.
 * @retval FALSE  Error occurred.
 */
EXTERN BOOL APIENTRY16 GPISETPATTERNSET(HPS a, LONG b)
{
#ifdef BIT32
	return GpiSetPatternSet(a, b);
#else
	return unimplemented(__FUNCTION__);
#endif
}

#if APILEVEL > 1
/*!
 * @brief 16-bit forwarder for GpiPolyLineDisjoint.
 *
 * Draws a series of unconnected (disjoint) lines. Each pair of points
 * in the array defines a separate line. The current position is not
 * updated or used by this function.
 *
 * @param [in] hps        Presentation-space handle (HPS).
 * @param [in] lCount     Number of points (LONG). Must be an even number,
 *                        as each line requires two points.
 * @param [in] aptlPoints Array of points (PPOINTL). The coordinates of
 *                        the start and end points for each disjoint line.
 * @return Correlation/error indicator.
 * @retval GPI_OK    Successful.
 * @retval GPI_HITS  Correlate hit(s).
 * @retval GPI_ERROR Error.
 */
EXTERN LONG APIENTRY16 GPIPOLYLINEDISJOINT(HPS hps, LONG lCount, PPOINTL aptlPoints)
{
#ifdef BIT32
	return GpiPolyLineDisjoint(hps, lCount, aptlPoints);
#else
	return unimplemented(__FUNCTION__);
#endif
}
#endif

#endif
