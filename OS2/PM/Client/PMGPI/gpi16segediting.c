/*!
   @file

   @ingroup pm

   @brief Presentation Manager 16-bit Graphics Programming Interface

   (c) osFree Project 2002-2008, <http://www.osFree.org>
   for licence see licence.txt in root directory, or project website

   @author Yuri Prokushev (yuri.prokushev@gmail.com)

*/

#ifndef GPI16SEGEDITING_INCLUDED
#define GPI16SEGEDITING_INCLUDED

/*!
 * @brief 16-bit forwarder for GpiSetEditMode.
 *
 * Sets the editing mode for a retained segment. This determines whether
 * subsequent drawing primitives are added to the segment or replace
 * existing elements. Note: The 16-bit prototype in this file incorrectly
 * takes 3 parameters and forwards to GpiBeginElement instead of
 * GpiSetEditMode.
 *
 * @param [in] a  Presentation-space handle (HPS).
 * @param [in] b  Edit mode (LONG). Valid values include SGNG_ADD,
 *                SGNG_REPLACE, SGNG_DELETE, etc.
 * @return Success indicator.
 * @retval TRUE   Successful completion.
 * @retval FALSE  Error occurred.
 */
EXTERN BOOL APIENTRY16 GPISETEDITMODE(HPS a, LONG b, PSZ c)
{
#ifdef BIT32
	return GpiBeginElement(a, b, c);
#else
	return unimplemented(__FUNCTION__);
#endif
}

/*!
 * @brief 16-bit forwarder for GpiQueryEditMode.
 *
 * Returns the current editing mode of a retained segment, as set by
 * the GpiSetEditMode call.
 *
 * @param [in] hps  Presentation-space handle (HPS).
 * @return Current editing mode or error indicator.
 * @retval >=0           Valid edit mode (e.g., SGNG_ADD, SGNG_REPLACE,
 *                       SGNG_DELETE).
 * @retval GPI_ALTERROR  Error occurred.
 */
EXTERN LONG APIENTRY16 GPIQUERYEDITMODE(HPS hps)
{
#ifdef BIT32
	return GpiQueryEditMode(hps);
#else
	return unimplemented(__FUNCTION__);
#endif
}

/*!
 * @brief 16-bit forwarder for GpiSetElementPointer.
 *
 * Sets the element pointer to the specified index within the current
 * retained segment. Subsequent drawing primitives will be inserted
 * at this position.
 *
 * @param [in] a  Presentation-space handle (HPS).
 * @param [in] b  Element index (LONG). The index of the element at
 *                which the pointer is to be set.
 * @return Success indicator.
 * @retval TRUE   Successful completion.
 * @retval FALSE  Error occurred.
 */
EXTERN BOOL APIENTRY16 GPISETELEMENTPOINTER(HPS a, LONG b)
{
#ifdef BIT32
	return GpiSetElementPointer(a, b);
#else
	return unimplemented(__FUNCTION__);
#endif
}

/*!
 * @brief 16-bit forwarder for GpiQueryElementPointer.
 *
 * Returns the index of the current element pointer within the current
 * retained segment.
 *
 * @param [in] hps  Presentation-space handle (HPS).
 * @return Current element pointer index or error indicator.
 * @retval >=0           Valid element index.
 * @retval GPI_ALTERROR  Error occurred.
 */
EXTERN LONG APIENTRY16 GPIQUERYELEMENTPOINTER(HPS hps)
{
#ifdef BIT32
	return GpiQueryElementPointer(hps);
#else
	return unimplemented(__FUNCTION__);
#endif
}

/*!
 * @brief 16-bit forwarder for GpiOffsetElementPointer.
 *
 * Moves the element pointer by the specified offset relative to its
 * current position within the current retained segment.
 *
 * @param [in] a  Presentation-space handle (HPS).
 * @param [in] b  Offset (LONG). The number of elements by which the
 *                pointer is to be moved. A positive value moves the
 *                pointer towards the end of the segment, a negative
 *                value towards the beginning.
 * @return Success indicator.
 * @retval TRUE   Successful completion.
 * @retval FALSE  Error occurred.
 */
EXTERN BOOL APIENTRY16 GPIOFFSETELEMENTPOINTER(HPS a, LONG b)
{
#ifdef BIT32
	return GpiOffsetElementPointer(a, b);
#else
	return unimplemented(__FUNCTION__);
#endif
}

/*!
 * @brief 16-bit forwarder for GpiDeleteElement.
 *
 * Deletes the element at the current element pointer within the current
 * retained segment. The element pointer is then moved to the next
 * element in the segment.
 *
 * @param [in] hps  Presentation-space handle (HPS).
 * @return Success indicator.
 * @retval TRUE   Successful completion.
 * @retval FALSE  Error occurred.
 */
EXTERN BOOL APIENTRY16 GPIDELETEELEMENT(HPS hps)
{
#ifdef BIT32
	return GpiDeleteElement(hps);
#else
	return unimplemented(__FUNCTION__);
#endif
}

/*!
 * @brief 16-bit forwarder for GpiDeleteElementRange.
 *
 * Deletes a range of elements within the current retained segment.
 * The range is defined by the first and last element indices.
 *
 * @param [in] a  Presentation-space handle (HPS).
 * @param [in] b  First element index (LONG). The index of the first
 *                element in the range to be deleted.
 * @param [in] c  Last element index (LONG). The index of the last
 *                element in the range to be deleted.
 * @return Success indicator.
 * @retval TRUE   Successful completion.
 * @retval FALSE  Error occurred.
 */
EXTERN BOOL APIENTRY16 GPIDELETEELEMENTRANGE(HPS a, LONG b, LONG c)
{
#ifdef BIT32
	return GpiDeleteElementRange(a, b, c);
#else
	return unimplemented(__FUNCTION__);
#endif
}

/*!
 * @brief 16-bit forwarder for GpiLabel.
 *
 * Inserts a label element into the current retained segment at the
 * current element pointer. Labels can be used to identify specific
 * positions within a segment for later editing or correlation.
 *
 * @param [in] a  Presentation-space handle (HPS).
 * @param [in] b  Label identifier (LONG). A user-defined identifier
 *                for the label.
 * @return Success indicator.
 * @retval TRUE   Successful completion.
 * @retval FALSE  Error occurred.
 */
EXTERN BOOL APIENTRY16 GPILABEL(HPS a, LONG b)
{
#ifdef BIT32
	return GpiLabel(a, b);
#else
	return unimplemented(__FUNCTION__);
#endif
}

/*!
 * @brief 16-bit forwarder for GpiSetElementPointerAtLabel.
 *
 * Sets the element pointer to the position immediately following the
 * specified label within the current retained segment.
 *
 * @param [in] a  Presentation-space handle (HPS).
 * @param [in] b  Label identifier (LONG). The identifier of the label
 *                at which the element pointer is to be set.
 * @return Success indicator.
 * @retval TRUE   Successful completion.
 * @retval FALSE  Error occurred.
 */
EXTERN BOOL APIENTRY16 GPISETELEMENTPOINTERATLABEL(HPS a, LONG b)
{
#ifdef BIT32
	return GpiSetElementPointerAtLabel(a, b);
#else
	return unimplemented(__FUNCTION__);
#endif
}

/*!
 * @brief 16-bit forwarder for GpiDeleteElementsBetweenLabels.
 *
 * Deletes all elements between two specified labels within the current
 * retained segment. The labels themselves are also deleted.
 *
 * @param [in] a  Presentation-space handle (HPS).
 * @param [in] b  First label identifier (LONG).
 * @param [in] c  Second label identifier (LONG).
 * @return Success indicator.
 * @retval TRUE   Successful completion.
 * @retval FALSE  Error occurred.
 */
EXTERN BOOL APIENTRY16 GPIDELETEELEMENTSBETWEENLABELS(HPS a, LONG b, LONG c)
{
#ifdef BIT32
	return GpiDeleteElementsBetweenLabels(a, b, c);
#else
	return unimplemented(__FUNCTION__);
#endif
}

/*!
 * @brief 16-bit forwarder for GpiQueryElementType.
 *
 * Returns the type of the element at the current element pointer or
 * at a specified offset within the current retained segment.
 *
 * @param [in]  a  Presentation-space handle (HPS).
 * @param [out] b  Element type (PLONG). Buffer to receive the type of the element.
 * @param [in]  c  Offset (LONG). The number of elements forward from the
 *                 current element pointer.
 * @param [in]  d  Reserved (PSZ).
 * @return Success indicator.
 * @retval TRUE   Successful completion.
 * @retval FALSE  Error occurred.
 */
EXTERN LONG APIENTRY16 GPIQUERYELEMENTTYPE(HPS a, PLONG b, LONG c, PSZ d)
{
#ifdef BIT32
	return GpiQueryElementType(a, b, c, d);
#else
	return unimplemented(__FUNCTION__);
#endif
}

/*!
 * @brief 16-bit forwarder for GpiQueryElement.
 *
 * Returns the data of the element at the current element pointer or
 * at a specified offset within the current retained segment.
 *
 * @param [in]  a  Presentation-space handle (HPS).
 * @param [in]  b  Offset (LONG). The number of elements forward from the
 *                 current element pointer.
 * @param [in]  c  Length of buffer (LONG). The size of the buffer in bytes.
 * @param [out] d  Element data (PBYTE). Buffer to receive the element data.
 * @return Success indicator.
 * @retval TRUE   Successful completion.
 * @retval FALSE  Error occurred.
 */
EXTERN LONG APIENTRY16 GPIQUERYELEMENT(HPS a, LONG b, LONG c, PBYTE d)
{
#ifdef BIT32
	return GpiQueryElement(a, b, c, d);
#else
	return unimplemented(__FUNCTION__);
#endif
}

/*!
 * @brief 16-bit forwarder for GpiElement.
 *
 * Retrieves or processes segment element data. Note: The 16-bit prototype
 * in this file defines 5 parameters, which differs from standard element
 * query functions, indicating a specific internal or extended API usage.
 *
 * @param [in]  a  Presentation-space handle (HPS).
 * @param [in]  b  Element offset or identifier (LONG).
 * @param [in]  c  String or reserved buffer (PSZ).
 * @param [in]  d  Length of the data buffer (LONG).
 * @param [out] e  Element data buffer (PBYTE).
 * @return Success indicator or data length.
 * @retval >0            Successful completion.
 * @retval GPI_ALTERROR  Error occurred.
 */
EXTERN LONG APIENTRY16 GPIELEMENT(HPS a, LONG b, PSZ c, LONG d, PBYTE e)
{
#ifdef BIT32
	return GpiElement(a, b, c, d, e);
#else
	return unimplemented(__FUNCTION__);
#endif
}

/*!
 * @brief 16-bit forwarder for GpiBeginElement.
 *
 * Begins the insertion of a custom application-defined element into
 * the current retained segment. The element type and initial data
 * are specified by the application.
 *
 * @param [in] a  Presentation-space handle (HPS).
 * @param [in] b  Element type (LONG). User-defined identifier for the
 *                custom element.
 * @param [in] c  Element data (PSZ). Pointer to the initial element data.
 * @return Success indicator.
 * @retval TRUE   Successful completion.
 * @retval FALSE  Error occurred.
 */
EXTERN BOOL APIENTRY16 GPIBEGINELEMENT(HPS a, LONG b, PSZ c)
{
#ifdef BIT32
	return GpiBeginElement(a, b, c);
#else
	return unimplemented(__FUNCTION__);
#endif
}

/*!
 * @brief 16-bit forwarder for GpiEndElement.
 *
 * Ends the insertion of a custom application-defined element that was
 * previously started by a call to GpiBeginElement.
 *
 * @param [in] hps  Presentation-space handle (HPS).
 * @return Success indicator.
 * @retval TRUE   Successful completion.
 * @retval FALSE  Error occurred.
 */
EXTERN BOOL APIENTRY16 GPIENDELEMENT(HPS hps)
{
#ifdef BIT32
	return GpiEndElement(hps);
#else
	return unimplemented(__FUNCTION__);
#endif
}

#endif
