/*!
   @file

   @ingroup pm

   @brief Presentation Manager 16-bit Graphics Programming Interface

   (c) osFree Project 2002-2008, <http://www.osFree.org>
   for licence see licence.txt in root directory, or project website

   @author Yuri Prokushev (yuri.prokushev@gmail.com)

*/

#ifndef GPI16DEFAULTS_INCLUDED
#define GPI16DEFAULTS_INCLUDED

/*!
 * @brief 16-bit forwarder for GpiQueryDefArcParams.
 *
 * Returns the default values of the arc parameters, as set by the
 * GpiSetDefArcParams call.
 *
 * @param [in]  a  Presentation-space handle (HPS).
 * @param [out] b  Default arc parameters (PARCPARAMS).
 * @return Success indicator.
 * @retval TRUE   Successful completion.
 * @retval FALSE  Error occurred.
 */
EXTERN BOOL APIENTRY16 GPIQUERYDEFARCPARAMS(HPS a, PARCPARAMS b)
{
#ifdef BIT32
	return GpiQueryDefArcParams(a, b);
#else
	return unimplemented(__FUNCTION__);
#endif
}

/*!
 * @brief 16-bit forwarder for GpiQueryDefAttrs.
 *
 * Returns default attribute values for the specified primitive type.
 *
 * @param [in]  a  Presentation-space handle (HPS).
 * @param [in]  b  Primitive type (LONG). The type of primitive for which
 *                 default attribute values are to be queried (PRIM_LINE,
 *                 PRIM_CHAR, PRIM_MARKER, PRIM_AREA, or PRIM_IMAGE).
 * @param [in]  c  Attributes mask (ULONG). Each flag that is set indicates
 *                 that the default value of the corresponding attribute is
 *                 to be returned in the Attrs buffer.
 * @param [out] d  Attributes (PBUNDLE). A buffer in which is returned the
 *                 default value of each attribute for which the AttrMask
 *                 flag is set.
 * @return Success indicator.
 * @retval TRUE   Successful completion.
 * @retval FALSE  Error occurred.
 */
EXTERN BOOL APIENTRY16 GPIQUERYDEFATTRS(HPS a, LONG b, ULONG c, PBUNDLE d)
{
#ifdef BIT32
	return GpiQueryDefAttrs(a, b, c, d);
#else
	return unimplemented(__FUNCTION__);
#endif
}

/*!
 * @brief 16-bit forwarder for GpiQueryDefTag.
 *
 * Returns the default value of the tag identifier, as set by the
 * GpiSetDefTag call.
 *
 * @param [in]  a  Presentation-space handle (HPS).
 * @param [out] b  Default tag identifier (PLONG).
 * @return Success indicator.
 * @retval TRUE   Successful completion.
 * @retval FALSE  Error occurred.
 */
EXTERN BOOL APIENTRY16 GPIQUERYDEFTAG(HPS a, PLONG b)
{
#ifdef BIT32
	return GpiQueryDefTag(a, b);
#else
	return unimplemented(__FUNCTION__);
#endif
}

/*!
 * @brief 16-bit forwarder for GpiQueryDefTag.
 *
 * Returns the default value of the tag identifier, as set by the
 * GpiSetDefTag call.
 *
 * @param [in]  a  Presentation-space handle (HPS).
 * @param [out] b  Default tag identifier (PLONG).
 * @return Success indicator.
 * @retval TRUE   Successful completion.
 * @retval FALSE  Error occurred.
 */
EXTERN BOOL APIENTRY16 GPIQUERYDEFVIEWINGLIMITS(HPS a, PRECTL b)
{
#ifdef BIT32
	return GpiQueryDefViewingLimits(a, b);
#else
	return unimplemented(__FUNCTION__);
#endif
}

/*!
 * @brief 16-bit forwarder for GpiSetDefArcParams.
 *
 * Specifies the default values of the arc parameters used by
 * GpiFullArc, GpiPartialArc, and GpiPointArc.
 *
 * @param [in] a  Presentation-space handle (HPS).
 * @param [in] b  Default arc parameters (PARCPARAMS). This structure
 *                has four elements: p, q, r, and s.
 * @return Success indicator.
 * @retval TRUE   Successful completion.
 * @retval FALSE  Error occurred.
 */
EXTERN BOOL APIENTRY16 GPISETDEFARCPARAMS(HPS a, PARCPARAMS b)
{
#ifdef BIT32
	return GpiSetDefArcParams(a, b);
#else
	return unimplemented(__FUNCTION__);
#endif
}

/*!
 * @brief 16-bit forwarder for GpiSetDefAttrs.
 *
 * Sets the default values of attributes for the specified primitive type.
 *
 * @param [in] a  Presentation-space handle (HPS).
 * @param [in] b  Primitive type (LONG). Valid values: PRIM_LINE, PRIM_CHAR,
 *                PRIM_MARKER, PRIM_AREA, or PRIM_IMAGE.
 * @param [in] c  Attributes mask (ULONG). Each flag that is set indicates
 *                that the Attrs buffer contains data for the corresponding
 *                attribute.
 * @param [in] d  Default attribute values (PBUNDLE). A structure containing
 *                default attribute values for each attribute for which the
 *                AttrMask flag is set.
 * @return Success indicator.
 * @retval TRUE   Successful completion.
 * @retval FALSE  Error occurred.
 */
EXTERN BOOL APIENTRY16 GPISETDEFATTRS(HPS a, LONG b, ULONG c, PBUNDLE d)
{
#ifdef BIT32
	return GpiSetDefAttrs(a, b, c, d);
#else
	return unimplemented(__FUNCTION__);
#endif
}

/*!
 * @brief 16-bit forwarder for GpiSetDefTag.
 *
 * Specifies the default value of the primitive tag. The primitive tag
 * is reset to its default value when the presentation space is
 * associated with a device context, when GpiResetPS is issued, or
 * when drawing of a chained segment begins or ends.
 *
 * @param [in] a  Presentation-space handle (HPS).
 * @param [in] b  Default tag identifier (LONG).
 * @return Success indicator.
 * @retval TRUE   Successful completion.
 * @retval FALSE  Error occurred.
 */
EXTERN BOOL APIENTRY16 GPISETDEFTAG(HPS a, LONG b)
{
#ifdef BIT32
	return GpiSetDefTag(a, b);
#else
	return unimplemented(__FUNCTION__);
#endif
}

/*!
 * @brief 16-bit forwarder for GpiSetDefViewingLimits.
 *
 * Specifies the default value of the viewing limits. The viewing
 * limits are reset to their default value when the presentation
 * space is associated with a device context, when GpiResetPS is
 * issued, or when drawing of a chained segment begins or ends.
 *
 * @param [in] a  Presentation-space handle (HPS).
 * @param [in] b  Default viewing limits (PRECTL).
 * @return Success indicator.
 * @retval TRUE   Successful completion.
 * @retval FALSE  Error occurred.
 */
EXTERN BOOL APIENTRY16 GPISETDEFVIEWINGLIMITS(HPS a, PRECTL b)
{
#ifdef BIT32
	return GpiSetDefViewingLimits(a, b);
#else
	return unimplemented(__FUNCTION__);
#endif
}

#endif
