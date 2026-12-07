/*!
   @file

   @ingroup pm

   @brief Presentation Manager 16-bit Graphics Programming Interface

   (c) osFree Project 2002-2008, <http://www.osFree.org>
   for licence see licence.txt in root directory, or project website

   @author Yuri Prokushev (yuri.prokushev@gmail.com)

*/

#ifndef GPI16CONTROL_INCLUDED
#define GPI16CONTROL_INCLUDED

/*!
 * @brief 16-bit forwarder for GpiCreatePS.
 *
 * Creates a presentation space.
 *
 * @param [in] hab        Anchor-block handle.
 * @param [in] hdc        Device-context handle.
 * @param [in] psizlSize  Presentation-page size.
 * @param [in] flOptions  Options.
 * @return Presentation-space handle.
 * @retval !0        Presentation-space handle.
 * @retval GPI_ERROR Error.
 */
EXTERN HPS APIENTRY16 GPICREATEPS(HAB hab,HDC hdc,PSIZEL psizlSize,ULONG flOptions)
{
#ifdef BIT32
	return GpiCreatePS(hab,hdc,psizlSize,flOptions);
#else
	return unimplemented(__FUNCTION__);
#endif
}

/*!
 * @brief 16-bit forwarder for GpiDestroyPS.
 *
 * Destroys the presentation space.
 *
 * @param [in] hps  Presentation-space handle.
 * @return Success indicator.
 * @retval TRUE   Successful completion.
 * @retval FALSE  Error occurred.
 */
EXTERN BOOL APIENTRY16 GPIDESTROYPS(HPS hps)
{
#ifdef BIT32
	return GpiDestroyPS(hps);
#else
	return unimplemented(__FUNCTION__);
#endif
}

/*!
 * @brief 16-bit forwarder for GpiAssociate.
 *
 * Associates or disassociates a graphics presentation space with a device context.
 *
 * @param [in] hps  Presentation-space handle.
 * @param [in] hdc  Device-context handle.
 * @return Success indicator.
 * @retval TRUE   Successful completion.
 * @retval FALSE  Error occurred.
 */
EXTERN BOOL APIENTRY16 GPIASSOCIATE(HPS hps,HDC hdc)
{
#ifdef BIT32
	return GpiAssociate(hps, hdc);
#else
	return unimplemented(__FUNCTION__);
#endif
}

#ifdef PMWIN
BOOL FAR PASCAL RestoreDC(HDC, SHORT);
#endif
#ifdef PMOS2
/*!
 * @brief 16-bit forwarder for GpiRestorePS.
 *
 * Restores the state of the presentation space to the one that exists
 * when the corresponding GpiSavePS was issued. The most recently saved
 * presentation space need not be the one that is restored; any skipped
 * entries on the stack are discarded.
 *
 * @param [in] hps  Presentation-space handle.
 * @param [in] a    Identifier of the saved presentation space to be
 *                  restored. A positive value must match an existing ID
 *                  on the stack. A negative value indicates the relative
 *                  depth (e.g., -1 restores the most recently saved one).
 * @return Success indicator.
 * @retval TRUE   Successful completion.
 * @retval FALSE  Error occurred (e.g., invalid ID or stack underflow).
 */
EXTERN BOOL APIENTRY16 GPIRESTOREPS(HPS hps, LONG a)
#endif
{
#ifdef BIT32
	return GpiRestorePS(hps, a);
#else
	return unimplemented(__FUNCTION__);
#endif
}

#ifdef PMWIN
SHORT FAR PASCAL SaveDC(HDC hdc);
#endif
#ifdef PMOS2
/*!
 * @brief 16-bit forwarder for GpiSavePS.
 *
 * Saves various features of the presentation space (including current
 * attributes, transforms, viewing limits, clip path, current position,
 * and references to selected clip regions and loaded logical fonts)
 * on a LIFO (last-in-first-out) stack.
 *
 * @param [in] hps  Presentation-space handle.
 * @return Identifier of the saved presentation space.
 * @retval >=1       Valid identifier (equal to the depth of the saved
 *                   presentation space on the stack, with 1 as the base).
 * @retval GPI_ERROR Error occurred.
 */
EXTERN LONG APIENTRY16 GPISAVEPS(HPS hps)
#endif
{
#ifdef BIT32
	return GpiSavePS(hps);
#else
	return unimplemented(__FUNCTION__);
#endif
}

/*!
 * @brief 16-bit forwarder for GpiErase.
 *
 * Clears the output display of the device context associated with the
 * specified presentation space to the reset color (CLR_BACKGROUND).
 * This operation is independent of the draw controls and is subject
 * to all clipping currently in force (clip path, viewing limits,
 * graphics field, clip region, and visible region).
 *
 * @param [in] hps  Presentation-space handle.
 * @return Success indicator.
 * @retval TRUE   Successful completion.
 * @retval FALSE  Error occurred.
 */
EXTERN BOOL APIENTRY16 GPIERASE(HPS hps)
{
#ifdef BIT32
	return GpiErase(hps);
#else
	return unimplemented(__FUNCTION__);
#endif
}

/*!
 * @brief 16-bit forwarder for GpiQueryDevice.
 *
 * Returns the handle of the currently associated device context.
 *
 * @param [in] a  Presentation-space handle (HPS).
 * @return Device-context handle.
 * @retval NULL        No device context is currently associated.
 * @retval HDC_ERROR   Error occurred.
 * @retval !NULL       Valid device-context handle.
 */
EXTERN HDC APIENTRY16 GPIQUERYDEVICE(HPS a)
{
#ifdef BIT32
	return GpiQueryDevice(a);
#else
	return unimplemented(__FUNCTION__);
#endif
}

/*!
 * @brief 16-bit forwarder for GpiResetPS.
 *
 * Resets the presentation space according to the specified options
 * (GRES_ATTRS, GRES_SEGMENTS, or GRES_ALL).
 *
 * @param [in] hps        Presentation-space handle.
 * @param [in] flOptions  Reset option flags.
 * @return Success indicator.
 * @retval TRUE   Successful completion.
 * @retval FALSE  Error occurred.
 */
EXTERN BOOL APIENTRY16 GPIRESETPS(HPS hps, ULONG flOptions)
{
#ifdef BIT32
	return GpiResetPS(hps, flOptions);
#else
	return unimplemented(__FUNCTION__);
#endif
}

/*!
 * @brief 16-bit forwarder for GpiSetPS.
 *
 * Sets the presentation space size, units, and format. Re-initializes
 * the presentation space to the state as if it had been created with
 * the specified values.
 *
 * @param [in] a  Presentation-space handle (HPS).
 * @param [in] b  Presentation-space size (PSIZEL).
 * @param [in] c  Options (PS_UNITS, PS_FORMAT, PS_NORESET, etc.).
 * @return Success indicator.
 * @retval TRUE   Successful completion.
 * @retval FALSE  Error occurred.
 */
EXTERN BOOL APIENTRY16 GPISETPS(HPS a, PSIZEL b, ULONG c)
{
#ifdef BIT32
	return GpiSetPS(a, b, c);
#else
	return unimplemented(__FUNCTION__);
#endif
}

/*!
 * @brief 16-bit forwarder for GpiQueryPS.
 *
 * Returns page parameters for the presentation space.
 *
 * @param [in]  a  Presentation-space handle (HPS).
 * @param [out] b  Presentation-page size (PSIZEL).
 * @return Presentation-space options.
 * @retval (PS_OPTIONS)  Bitmask of presentation-space options (PS_UNITS,
 *                       PS_FORMAT, PS_TYPE, PS_MODE). The PS_ASSOCIATE
 *                       field should not be relied upon as it may not match
 *                       the value specified at creation.
 */
EXTERN ULONG APIENTRY16 GPIQUERYPS(HPS a, PSIZEL b)
{
#ifdef BIT32
	return GpiQueryPS(a, b);
#else
	return unimplemented(__FUNCTION__);
#endif
}

/*!
 * @brief 16-bit forwarder for GpiErrorSegmentData.
 *
 * Returns information about the last error that occurred during a
 * segment drawing operation.
 *
 * @param [in]  a  Presentation-space handle (HPS).
 * @param [out] b  Segment in which the error occurred (PLONG).
 * @param [out] c  Context of the error (PLONG). Valid values:
 *                 GPIE_SEGMENT (retained segment),
 *                 GPIE_ELEMENT (GpiElement call),
 *                 GPIE_DATA (GpiPutData call).
 * @return Position of the error.
 * @retval >=0          Byte offset or element number, depending on context.
 * @retval GPI_ALTERROR Error occurred.
 */
EXTERN LONG APIENTRY16 GPIERRORSEGMENTDATA(HPS a, PLONG b, PLONG c)
{
#ifdef BIT32
	return unimplemented(__FUNCTION__);
#else
	return unimplemented(__FUNCTION__);
#endif
}

/*!
 * @brief 16-bit forwarder for GpiQueryDrawControl.
 *
 * Returns a drawing control value as set by GpiSetDrawControl.
 *
 * @param [in] a  Presentation-space handle (HPS).
 * @param [in] b  Control whose value is to be returned (LONG).
 *                Valid values: DCTL_ERASE, DCTL_DISPLAY, DCTL_BOUNDARY,
 *                DCTL_DYNAMIC, DCTL_CORRELATE.
 * @return Value of the control.
 * @retval DCTL_ON    Control is on.
 * @retval DCTL_OFF   Control is off.
 * @retval DCTL_ERROR Error occurred.
 */
EXTERN LONG APIENTRY16 GPIQUERYDRAWCONTROL(HPS a, LONG b)
{
#ifdef BIT32
	return GpiQueryDrawControl(a, b);
#else
	return unimplemented(__FUNCTION__);
#endif
}

/*!
 * @brief 16-bit forwarder for GpiSetDrawControl.
 *
 * Sets various options for subsequent GpiDrawChain, GpiDrawFrom,
 * GpiDrawSegment, and GpiDrawDynamics operations.
 *
 * @param [in] a  Presentation-space handle (HPS).
 * @param [in] b  Drawing control (LONG). Valid values include DCTL_ERASE,
 *                DCTL_DISPLAY, DCTL_BOUNDARY, DCTL_DYNAMIC, and DCTL_CORRELATE.
 * @param [in] c  Required value of the drawing control (LONG).
 *                Valid values: DCTL_OFF (set control off), DCTL_ON (set control on).
 * @return Success indicator.
 * @retval TRUE   Successful completion.
 * @retval FALSE  Error occurred.
 */
EXTERN BOOL APIENTRY16 GPISETDRAWCONTROL(HPS a, LONG b, LONG c)
{
#ifdef BIT32
	return GpiSetDrawControl(a, b, c);
#else
	return unimplemented(__FUNCTION__);
#endif
}

/*!
 * @brief 16-bit forwarder for GpiSetDrawingMode.
 *
 * Sets the drawing mode to control the handling of subsequent individual
 * drawing primitive and attribute calls.
 *
 * @param [in] a  Presentation-space handle (HPS).
 * @param [in] b  Mode to be used for subsequent drawing calls (LONG).
 *                Valid values: DM_DRAW (draw, unless in an unchained segment),
 *                DM_RETAIN (retain, if within a segment), DM_DRAWANDRETAIN
 *                (draw-and-retain, combination of above).
 * @return Success indicator.
 * @retval TRUE   Successful completion.
 * @retval FALSE  Error occurred.
 */
EXTERN BOOL APIENTRY16 GPISETDRAWINGMODE(HPS a, LONG b)
{
#ifdef BIT32
	return GpiSetDrawingMode(a, b);
#else
	return unimplemented(__FUNCTION__);
#endif
}

/*!
 * @brief 16-bit forwarder for GpiQueryDrawingMode.
 *
 * Returns the current drawing mode, as previously set by GpiSetDrawingMode.
 *
 * @param [in] a  Presentation-space handle (HPS).
 * @return Current drawing mode.
 * @retval >0        Valid drawing mode (DM_DRAW, DM_RETAIN, or DM_DRAWANDRETAIN).
 * @retval DM_ERROR  Error occurred.
 */
EXTERN LONG APIENTRY16 GPIQUERYDRAWINGMODE(HPS a)
{
#ifdef BIT32
	return GpiQueryDrawingMode(a);
#else
	return unimplemented(__FUNCTION__);
#endif
}

/*!
 * @brief 16-bit forwarder for GpiSetStopDraw.
 *
 * Sets or clears the "stop draw" condition. While this condition exists,
 * any asynchronous drawing operations (such as GpiDrawChain, GpiDrawDynamics,
 * GpiDrawFrom, GpiDrawSegment, GpiPlayMetaFile, or GpiPutData) that are
 * started or already in progress to the specified presentation space are
 * terminated with a warning.
 *
 * @param [in] a  Presentation-space handle (HPS).
 * @param [in] b  Stop draw condition (LONG).
 *                Valid values: SDW_OFF (clear the condition),
 *                SDW_ON (set the condition).
 * @return Success indicator.
 * @retval TRUE   Successful completion.
 * @retval FALSE  Error occurred.
 */
EXTERN BOOL APIENTRY16 GPISETSTOPDRAW(HPS a, LONG b)
{
#ifdef BIT32
	return GpiSetStopDraw(a, b);
#else
	return unimplemented(__FUNCTION__);
#endif
}

/*!
 * @brief 16-bit forwarder for GpiQueryStopDraw.
 *
 * Indicates whether the "stop draw" condition currently exists for the
 * specified presentation space.
 *
 * @param [in] a  Presentation-space handle (HPS).
 * @return Stop draw condition indicator.
 * @retval SDW_OFF    No "stop draw" condition currently exists.
 * @retval SDW_ON     The "stop draw" condition currently exists.
 * @retval SDW_ERROR  Error occurred.
 */
EXTERN LONG APIENTRY16 GPIQUERYSTOPDRAW(HPS a)
{
#ifdef BIT32
	return GpiQueryStopDraw(a);
#else
	return unimplemented(__FUNCTION__);
#endif
}

#endif
