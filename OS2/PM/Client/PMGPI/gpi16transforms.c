/*!
   @file

   @ingroup pm

   @brief Presentation Manager 16-bit Graphics Programming Interface

   (c) osFree Project 2002-2008, <http://www.osFree.org>
   for licence see licence.txt in root directory, or project website

   @author Yuri Prokushev (yuri.prokushev@gmail.com)

*/

#ifndef GPI16TRANSFORMS_INCLUDED
#define GPI16TRANSFORMS_INCLUDED

/*!
 * @brief 16-bit forwarder for GpiConvert.
 *
 * Converts an array of points from one coordinate space to another.
 *
 * @param [in]     a  Presentation-space handle (HPS).
 * @param [in]     b  Source coordinate space (LONG). Valid values include
 *                    SPACE_WORLD, SPACE_PAGE, SPACE_DEVICE.
 * @param [in]     c  Target coordinate space (LONG). Valid values include
 *                    SPACE_WORLD, SPACE_PAGE, SPACE_DEVICE.
 * @param [in]     d  Count of points (LONG). The number of points to be converted.
 * @param [in,out] e  Array of points (PPOINTL). The points to be converted.
 *                    On return, the points are in the target coordinate space.
 * @return Success indicator.
 * @retval TRUE   Successful completion.
 * @retval FALSE  Error occurred.
 */
EXTERN BOOL APIENTRY16 GPICONVERT(HPS a, LONG b, LONG c, LONG d, PPOINTL e)
{
#ifdef BIT32
	return GpiConvert(a, b, c, d, e);
#else
	return unimplemented(__FUNCTION__);
#endif
}

/*!
 * @brief 16-bit forwarder for GpiCallSegmentMatrix.
 *
 * Returns or sets the segment transform matrix for the specified segment.
 *
 * @param [in]     a  Presentation-space handle (HPS).
 * @param [in]     b  Segment identifier (LONG). The identifier of the segment.
 * @param [in]     c  Mode (LONG). Specifies whether the matrix is to be returned
 *                    or set, and whether it is the segment transform matrix or
 *                    the segment viewing transform matrix.
 * @param [in,out] d  Matrix (PMATRIXLF). Buffer to receive the matrix or
 *                    containing the matrix to be set.
 * @param [in]     e  Options (LONG). Reserved or control flags.
 * @return Success indicator.
 * @retval TRUE   Successful completion.
 * @retval FALSE  Error occurred.
 */
EXTERN LONG APIENTRY16 GPICALLSEGMENTMATRIX(HPS a, LONG b, LONG c, PMATRIXLF d, LONG e)
{
#ifdef BIT32
	return GpiCallSegmentMatrix(a, b, c, d, e);
#else
	return unimplemented(__FUNCTION__);
#endif
}

/*!
 * @brief 16-bit forwarder for GpiQueryDefaultViewMatrix.
 *
 * Returns the default viewing transform matrix.
 *
 * @param [in]  a  Presentation-space handle (HPS).
 * @param [in]  b  Options (LONG). Specifies the type of default viewing
 *                 matrix to be returned.
 * @param [out] c  Matrix (PMATRIXLF). Buffer to receive the default viewing
 *                 transform matrix.
 * @return Success indicator.
 * @retval TRUE   Successful completion.
 * @retval FALSE  Error occurred.
 */
EXTERN BOOL APIENTRY16 GPIQUERYDEFAULTVIEWMATRIX(HPS a, LONG b, PMATRIXLF c)
{
#ifdef BIT32
	return GpiQueryDefaultViewMatrix(a, b, c);
#else
	return unimplemented(__FUNCTION__);
#endif
}

/*!
 * @brief 16-bit forwarder for GpiQueryGraphicsField.
 *
 * Returns the current graphics field. The graphics field is the
 * rectangular area in world coordinates that defines the extent of
 * the drawing surface.
 *
 * @param [in]  a  Presentation-space handle (HPS).
 * @param [out] b  Graphics field (PRECTL). Buffer to receive the
 *                 current graphics field in world coordinates.
 * @return Success indicator.
 * @retval TRUE   Successful completion.
 * @retval FALSE  Error occurred.
 */
EXTERN BOOL APIENTRY16 GPIQUERYGRAPHICSFIELD(HPS a, PRECTL b)
{
#ifdef BIT32
	return GpiQueryGraphicsField(a, b);
#else
	return unimplemented(__FUNCTION__);
#endif
}

/*!
 * @brief 16-bit forwarder for GpiQueryModelTransformMatrix.
 *
 * Returns the current model transform matrix. The model transform
 * matrix defines the mapping from world coordinates to model
 * coordinates.
 *
 * @param [in]  a  Presentation-space handle (HPS).
 * @param [in]  b  Options (LONG). Reserved or control flags.
 * @param [out] c  Matrix (PMATRIXLF). Buffer to receive the current
 *                 model transform matrix.
 * @return Success indicator.
 * @retval TRUE   Successful completion.
 * @retval FALSE  Error occurred.
 */
EXTERN BOOL APIENTRY16 GPIQUERYMODELTRANSFORMMATRIX(HPS a, LONG b, PMATRIXLF c)
{
#ifdef BIT32
	return GpiQueryModelTransformMatrix(a, b, c);
#else
	return unimplemented(__FUNCTION__);
#endif
}

/*!
 * @brief 16-bit forwarder for GpiQueryPageViewport.
 *
 * Returns the current page viewport. The page viewport is the
 * rectangular area in page coordinates that defines the visible
 * portion of the page.
 *
 * @param [in]  a  Presentation-space handle (HPS).
 * @param [out] b  Page viewport (PRECTL). Buffer to receive the
 *                 current page viewport in page coordinates.
 * @return Success indicator.
 * @retval TRUE   Successful completion.
 * @retval FALSE  Error occurred.
 */
EXTERN BOOL APIENTRY16 GPIQUERYPAGEVIEWPORT(HPS a, PRECTL b)
{
#ifdef BIT32
	return GpiQueryPageViewport(a, b);
#else
	return unimplemented(__FUNCTION__);
#endif
}

/*!
 * @brief 16-bit forwarder for GpiQuerySegmentTransformMatrix.
 *
 * Returns the segment transform matrix for the specified segment.
 *
 * @param [in]  a  Presentation-space handle (HPS).
 * @param [in]  b  Segment identifier (LONG). The identifier of the segment
 *                 whose transform matrix is to be queried.
 * @param [in]  c  Options (LONG). Reserved or control flags.
 * @param [out] d  Matrix (PMATRIXLF). Buffer to receive the segment
 *                 transform matrix.
 * @return Success indicator.
 * @retval TRUE   Successful completion.
 * @retval FALSE  Error occurred.
 */
EXTERN BOOL APIENTRY16 GPIQUERYSEGMENTTRANSFORMMATRIX(HPS a, LONG b, LONG c, PMATRIXLF d)
{
#ifdef BIT32
	return GpiQuerySegmentTransformMatrix(a, b, c, d);
#else
	return unimplemented(__FUNCTION__);
#endif
}

/*!
 * @brief 16-bit forwarder for GpiQueryViewingTransformMatrix.
 *
 * Returns the current viewing transform matrix. The viewing transform
 * matrix defines the mapping from model coordinates to device coordinates.
 *
 * @param [in]  a  Presentation-space handle (HPS).
 * @param [in]  b  Options (LONG). Reserved or control flags.
 * @param [out] c  Matrix (PMATRIXLF). Buffer to receive the current
 *                 viewing transform matrix.
 * @return Success indicator.
 * @retval TRUE   Successful completion.
 * @retval FALSE  Error occurred.
 */
EXTERN BOOL APIENTRY16 GPIQUERYVIEWINGTRANSFORMMATRIX(HPS a, LONG b, PMATRIXLF c)
{
#ifdef BIT32
	return GpiQueryViewingTransformMatrix(a, b, c);
#else
	return unimplemented(__FUNCTION__);
#endif
}

/*!
 * @brief 16-bit forwarder for GpiQueryViewingLimits.
 *
 * Returns the current viewing limits. The viewing limits define the
 * rectangular volume in model coordinates that is visible.
 *
 * @param [in]  a  Presentation-space handle (HPS).
 * @param [out] b  Viewing limits (PRECTL). Buffer to receive the
 *                 current viewing limits in model coordinates.
 * @return Success indicator.
 * @retval TRUE   Successful completion.
 * @retval FALSE  Error occurred.
 */
EXTERN BOOL APIENTRY16 GPIQUERYVIEWINGLIMITS(HPS a, PRECTL b)
{
#ifdef BIT32
	return GpiQueryViewingLimits(a, b);
#else
	return unimplemented(__FUNCTION__);
#endif
}

/*!
 * @brief 16-bit forwarder for GpiRotate.
 *
 * Rotates the current coordinate system or a specified matrix by the
 * specified angle around a specified point.
 *
 * @param [in]  a  Presentation-space handle (HPS).
 * @param [out] b  Matrix (PMATRIXLF). Buffer to receive the resulting
 *                 transformation matrix. If NULL, the current coordinate
 *                 system is modified.
 * @param [in]  c  Options (LONG). Specifies whether the rotation is applied
 *                 to the current coordinate system or just returned in the
 *                 matrix (e.g., TRANSFORM_REPLACE, TRANSFORM_ADD).
 * @param [in]  d  Angle (FIXED). The angle of rotation in degrees.
 * @param [in]  e  Center of rotation (PPOINTL). The point around which
 *                 the rotation is performed, in presentation page coordinates.
 * @return Success indicator.
 * @retval TRUE   Successful completion.
 * @retval FALSE  Error occurred.
 */
EXTERN BOOL APIENTRY16 GPIROTATE(HPS a, PMATRIXLF b, LONG c, FIXED d, PPOINTL e)
{
#ifdef BIT32
	return GpiRotate(a, b, c, d, e);
#else
	return unimplemented(__FUNCTION__);
#endif
}

/*!
 * @brief 16-bit forwarder for GpiScale.
 *
 * Scales the current coordinate system or a specified matrix by the
 * specified x and y factors relative to a specified point.
 *
 * @param [in]  a  Presentation-space handle (HPS).
 * @param [out] b  Matrix (PMATRIXLF). Buffer to receive the resulting
 *                 transformation matrix. If NULL, the current coordinate
 *                 system is modified.
 * @param [in]  c  Options (LONG). Specifies whether the scaling is applied
 *                 to the current coordinate system or just returned in the
 *                 matrix (e.g., TRANSFORM_REPLACE, TRANSFORM_ADD).
 * @param [in]  d  Scale factors (PFIXED). Array of two FIXED values
 *                 representing the x and y scale factors.
 * @param [in]  e  Center of scaling (PPOINTL). The point relative to which
 *                 the scaling is performed, in presentation page coordinates.
 * @return Success indicator.
 * @retval TRUE   Successful completion.
 * @retval FALSE  Error occurred.
 */
EXTERN BOOL APIENTRY16 GPISCALE(HPS a, PMATRIXLF b, LONG c, PFIXED d, PPOINTL e)
{
#ifdef BIT32
	return GpiScale(a, b, c, d, e);
#else
	return unimplemented(__FUNCTION__);
#endif
}

/*!
 * @brief 16-bit forwarder for GpiSetDefaultViewMatrix.
 *
 * Sets the default viewing transform matrix for the presentation space.
 *
 * @param [in] a  Presentation-space handle (HPS).
 * @param [in] b  Options (LONG). Reserved or control flags.
 * @param [in] c  Matrix (PMATRIXLF). The default viewing transform matrix
 *                to be set.
 * @param [in] d  Control parameter (LONG). Specifies how the matrix is to
 *                be applied.
 * @return Success indicator.
 * @retval TRUE   Successful completion.
 * @retval FALSE  Error occurred.
 */
EXTERN BOOL APIENTRY16 GPISETDEFAULTVIEWMATRIX(HPS a, LONG b, PMATRIXLF c, LONG d)
{
#ifdef BIT32
	return GpiSetDefaultViewMatrix(a, b, c, d);
#else
	return unimplemented(__FUNCTION__);
#endif
}

/*!
 * @brief 16-bit forwarder for GpiSetGraphicsField.
 *
 * Sets the current graphics field. The graphics field is the
 * rectangular area in world coordinates that defines the extent of
 * the drawing surface.
 *
 * @param [in] a  Presentation-space handle (HPS).
 * @param [in] b  Graphics field (PRECTL). The new graphics field in
 *                world coordinates.
 * @return Success indicator.
 * @retval TRUE   Successful completion.
 * @retval FALSE  Error occurred.
 */
EXTERN BOOL APIENTRY16 GPISETGRAPHICSFIELD(HPS a, PRECTL b)
{
#ifdef BIT32
	return GpiSetGraphicsField(a, b);
#else
	return unimplemented(__FUNCTION__);
#endif
}

/*!
 * @brief 16-bit forwarder for GpiSetModelTransformMatrix.
 *
 * Sets the current model transform matrix. The model transform
 * matrix defines the mapping from world coordinates to model
 * coordinates.
 *
 * @param [in] a  Presentation-space handle (HPS).
 * @param [in] b  Matrix (PMATRIXLF). The new model transform matrix.
 * @param [in] c  Options (LONG). Specifies how the matrix is to be
 *                applied (e.g., TRANSFORM_REPLACE, TRANSFORM_ADD).
 * @param [in] d  Control parameter (LONG). Reserved or additional control
 *                flags.
 * @return Success indicator.
 * @retval TRUE   Successful completion.
 * @retval FALSE  Error occurred.
 */
EXTERN BOOL APIENTRY16 GPISETMODELTRANSFORMMATRIX(HPS a, LONG b, PMATRIXLF c, LONG d)
{
#ifdef BIT32
	return GpiSetModelTransformMatrix(a, b, c, d);
#else
	return unimplemented(__FUNCTION__);
#endif
}

/*!
 * @brief 16-bit forwarder for GpiSetPageViewport.
 *
 * Sets the current page viewport. The page viewport is the
 * rectangular area in page coordinates that defines the visible
 * portion of the page.
 *
 * @param [in] a  Presentation-space handle (HPS).
 * @param [in] b  Page viewport (PRECTL). The new page viewport in
 *                page coordinates.
 * @return Success indicator.
 * @retval TRUE   Successful completion.
 * @retval FALSE  Error occurred.
 */
EXTERN BOOL APIENTRY16 GPISETPAGEVIEWPORT(HPS a, PRECTL b)
{
#ifdef BIT32
	return GpiSetPageViewport(a, b);
#else
	return unimplemented(__FUNCTION__);
#endif
}

/*!
 * @brief 16-bit forwarder for GpiSetSegmentTransformMatrix.
 *
 * Sets the segment transform matrix for the specified segment.
 *
 * @param [in] a  Presentation-space handle (HPS).
 * @param [in] b  Segment identifier (LONG). The identifier of the segment
 *                whose transform matrix is to be set.
 * @param [in] c  Options (LONG). Specifies how the matrix is to be applied.
 * @param [in] d  Matrix (PMATRIXLF). The new segment transform matrix.
 * @param [in] e  Control parameter (LONG). Reserved or additional control
 *                flags.
 * @return Success indicator.
 * @retval TRUE   Successful completion.
 * @retval FALSE  Error occurred.
 */
EXTERN BOOL APIENTRY16 GPISETSEGMENTTRANSFORMMATRIX(HPS a, LONG b, LONG c, PMATRIXLF d, LONG e)
{
#ifdef BIT32
	return GpiSetSegmentTransformMatrix(a, b, c, d, e);
#else
	return unimplemented(__FUNCTION__);
#endif
}

/*!
 * @brief 16-bit forwarder for GpiSetViewingLimits.
 *
 * Sets the current viewing limits. The viewing limits define the
 * rectangular volume in model coordinates that is visible.
 *
 * @param [in] a  Presentation-space handle (HPS).
 * @param [in] b  Viewing limits (PRECTL). The new viewing limits in
 *                model coordinates.
 * @return Success indicator.
 * @retval TRUE   Successful completion.
 * @retval FALSE  Error occurred.
 */
EXTERN BOOL APIENTRY16 GPISETVIEWINGLIMITS(HPS a, PRECTL b)
{
#ifdef BIT32
	return GpiSetViewingLimits(a, b);
#else
	return unimplemented(__FUNCTION__);
#endif
}

/*!
 * @brief 16-bit forwarder for GpiSetViewingTransformMatrix.
 *
 * Sets the current viewing transform matrix. The viewing transform
 * matrix defines the mapping from model coordinates to device coordinates.
 *
 * @param [in] a  Presentation-space handle (HPS).
 * @param [in] b  Options (LONG). Specifies how the matrix is to be applied.
 * @param [in] c  Matrix (PMATRIXLF). The new viewing transform matrix.
 * @param [in] d  Control parameter (LONG). Reserved or additional control
 *                flags.
 * @return Success indicator.
 * @retval TRUE   Successful completion.
 * @retval FALSE  Error occurred.
 */
EXTERN BOOL APIENTRY16 GPISETVIEWINGTRANSFORMMATRIX(HPS a, LONG b, PMATRIXLF c, LONG d)
{
#ifdef BIT32
	return GpiSetViewingTransformMatrix(a, b, c, d);
#else
	return unimplemented(__FUNCTION__);
#endif
}

/*!
 * @brief 16-bit forwarder for GpiTranslate.
 *
 * Translates the current coordinate system or a specified matrix by
 * the specified x and y offsets.
 *
 * @param [in]  a  Presentation-space handle (HPS).
 * @param [out] b  Matrix (PMATRIXLF). Buffer to receive the resulting
 *                 transformation matrix. If NULL, the current coordinate
 *                 system is modified.
 * @param [in]  c  Options (LONG). Specifies whether the translation is applied
 *                 to the current coordinate system or just returned in the
 *                 matrix (e.g., TRANSFORM_REPLACE, TRANSFORM_ADD).
 * @param [in]  d  Translation offsets (PPOINTL). The x and y offsets by which
 *                 the coordinate system is to be translated.
 * @return Success indicator.
 * @retval TRUE   Successful completion.
 * @retval FALSE  Error occurred.
 */
EXTERN BOOL APIENTRY16 GPITRANSLATE(HPS a, PMATRIXLF b, LONG c, PPOINTL d)
{
#ifdef BIT32
	return GpiTranslate(a, b, c, d);
#else
	return unimplemented(__FUNCTION__);
#endif
}

#if APILEVEL > 1

/*!
 * @brief 16-bit forwarder for GpiConvertWithMatrix.
 *
 * Converts an array of points from one coordinate space to another using
 * a specified transformation matrix. Note: This function is only available
 * when APILEVEL > 1.
 *
 * @param [in]     a  Presentation-space handle (HPS).
 * @param [in]     b  Options (LONG). Specifies the conversion direction or
 *                    coordinate spaces.
 * @param [in,out] c  Array of points (PPOINTL). The points to be converted.
 *                    On return, the points are in the target coordinate space.
 * @param [in]     d  Count of points (LONG). The number of points to be converted.
 * @param [in]     e  Matrix (PMATRIXLF). The transformation matrix to be used
 *                    for the conversion.
 * @return Success indicator.
 * @retval TRUE   Successful completion.
 * @retval FALSE  Error occurred.
 */
EXTERN BOOL APIENTRY16 GPICONVERTWITHMATRIX(HPS a, LONG b, PPOINTL c, LONG d, PMATRIXLF e)
{
#ifdef BIT32
	return GpiConvertWithMatrix(a, b, c, d, e);
#else
	return unimplemented(__FUNCTION__);
#endif
}

#endif

#endif
