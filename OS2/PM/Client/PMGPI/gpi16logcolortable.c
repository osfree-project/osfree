/*!
   @file

   @ingroup pm

   @brief Presentation Manager 16-bit Graphics Programming Interface

   (c) osFree Project 2002-2008, <http://www.osFree.org>
   for licence see licence.txt in root directory, or project website

   @author Yuri Prokushev (yuri.prokushev@gmail.com)

*/

#ifndef GPI16LOGCOLORTABLE_INCLUDED
#define GPI16LOGCOLORTABLE_INCLUDED

/*!
 * @brief 16-bit forwarder for GpiCreateLogColorTable.
 *
 * Defines the entries of the logical color table.
 *
 * @param [in] a  Presentation-space handle (HPS).
 * @param [in] b  Options (ULONG). Contains fields of option bits such as
 *                LCOL_RESET, LCOL_REALIZABLE, and LCOL_PURECOLOR.
 * @param [in] c  Format of entries in the table (LONG). Valid values are
 *                LCOLF_INDRGB, LCOLF_CONSECRGB, and LCOLF_RGB.
 * @param [in] d  Starting index (LONG). Only relevant for LCOLF_CONSECRGB.
 * @param [in] e  Count of elements in Table (LONG). Must be greater than or
 *                equal to zero.
 * @param [in] f  Start of the application data area (PLONG). Contains the
 *                color table definition data.
 * @return Success indicator.
 * @retval TRUE   Successful completion.
 * @retval FALSE  Error occurred.
 */
EXTERN BOOL APIENTRY16 GPICREATELOGCOLORTABLE(HPS a, ULONG b, LONG c, LONG d, LONG e, PLONG f)
{
#ifdef BIT32
	return GpiCreateLogColorTable(a, b, c, d, e, f);
#else
	return unimplemented(__FUNCTION__);
#endif
}

/*!
 * @brief 16-bit forwarder for GpiQueryColorData.
 *
 * Returns information about the current logical color table.
 *
 * @param [in]  a  Presentation-space handle (HPS).
 * @param [in]  b  Number of elements (LONG). Number of elements supplied in
 *                 the Array parameter.
 * @param [out] c  Array (PLONG). On return, contains the format of the loaded
 *                 color table, the smallest color index, and the largest color
 *                 index.
 * @return Success indicator.
 * @retval TRUE   Successful completion.
 * @retval FALSE  Error occurred.
 */
EXTERN BOOL APIENTRY16 GPIQUERYCOLORDATA(HPS a, LONG b, PLONG c)
{
#ifdef BIT32
	return GpiQueryColorData(a, b, c);
#else
	return unimplemented(__FUNCTION__);
#endif
}

/*!
 * @brief 16-bit forwarder for GpiQueryColorIndex.
 *
 * Returns the color index of the device color that is closest to the specified
 * RGB color representation for the device connected to the presentation space.
 *
 * @param [in] a  Presentation-space handle (HPS).
 * @param [in] b  Options (ULONG). LCOLOPT_REALIZED specifies if information is
 *                required for when the logical color table is realized.
 * @param [in] c  Specifies a color in RGB terms (LONG).
 * @return Color index providing closest match to the specified color.
 * @retval >0            Color index.
 * @retval GPI_ALTERROR  Error occurred.
 */
EXTERN LONG APIENTRY16 GPIQUERYCOLORINDEX(HPS a, ULONG b, LONG c)
{
#ifdef BIT32
	return GpiQueryColorIndex(a, b, c);
#else
	return unimplemented(__FUNCTION__);
#endif
}

/*!
 * @brief 16-bit forwarder for GpiQueryLogColorTable.
 *
 * Returns the logical color table.
 *
 * @param [in]  a  Presentation-space handle (HPS).
 * @param [in]  b  Options (ULONG). Specifies options:
 *                 LCOLOPT_INDEX: If B'T', the index is to be returned for each
 *                 RGB value. Other bits reserved; must be B'0'.
 * @param [in]  c  Starting index (LONG). The starting index for which data is
 *                 to be returned.
 * @param [in]  d  Count of elements (LONG). Number of elements available in
 *                 the Array parameter.
 * @param [out] e  Array (PLONG). An array in which the information is returned.
 *                 If LCOLOPT_INDEX is B'0', it is an array of RGB values.
 *                 If LCOLOPT_INDEX is B'1', it is an array of alternating
 *                 color indices and RGB values.
 * @return Number of elements returned or error indicator.
 * @retval QLCT_RGB   Table in RGB mode, no elements returned.
 * @retval >0         Number of elements returned.
 * @retval QLCT_ERROR Error occurred.
 */
EXTERN LONG APIENTRY16 GPIQUERYLOGCOLORTABLE(HPS a, ULONG b, LONG c, LONG d, PLONG e)
{
#ifdef BIT32
	return GpiQueryLogColorTable(a, b, c, d, e);
#else
	return unimplemented(__FUNCTION__);
#endif
}

#ifdef PMWIN
DWORD FAR PASCAL GetNearestColor(HDC hdc, DWORD a);
#endif
#ifdef PMOS2
/*!
 * @brief 16-bit forwarder for GpiQueryNearestColor.
 *
 * Returns the nearest color available to the color specified on the currently
 * associated device. Both colors are specified in RGB terms.
 *
 * @param [in] hps  Presentation-space handle (HPS).
 * @param [in] a    Options (ULONG). LCOLOPT_REALIZED: If specified, the
 *                  information is required for when the logical color table is
 *                  realized. If not specified, the information is required for
 *                  when the logical color table (if any) is not realized.
 *                  Other bits are reserved and must be zero.
 * @param [in] b    Required color (LONG). Specifies the required color in RGB
 *                  terms.
 * @return Nearest available color to the one specified.
 * @retval >0            Nearest available color in RGB terms.
 * @retval GPI_ALTERROR  Error occurred.
 */
EXTERN LONG APIENTRY16 GPIQUERYNEARESTCOLOR(HPS hps, ULONG a, LONG b)
#endif
{
#ifdef BIT32
	return GpiQueryNearestColor(hps,a,b);
#else
	return unimplemented(__FUNCTION__);
#endif
}

/*!
 * @brief 16-bit forwarder for GpiQueryRealColors.
 *
 * Returns the RGB values of the distinct colors available on the currently
 * associated device.
 *
 * @param [in]  a  Presentation-space handle (HPS).
 * @param [in]  b  Options (ULONG). LCOLOPT_REALIZED: Information required for
 *                 when the logical color table is realized. LCOLOPT_INDEX:
 *                 The index is to be returned for each RGB value.
 * @param [in]  c  Start (LONG). Ordinal number of the first color required.
 *                 To start the sequence, this parameter is set to zero.
 * @param [in]  d  Count (LONG). Maximum number of elements available in the
 *                 Colors parameter.
 * @param [out] e  Colors (PLONG). Array in which the information is returned.
 *                 Contents depend on the setting of the LCOLOPT_INDEX flag.
 * @return Number of elements returned.
 * @retval >0            Number of elements returned.
 * @retval GPI_ALTERROR  Error occurred.
 */
EXTERN LONG APIENTRY16 GPIQUERYREALCOLORS(HPS a, ULONG b, LONG c, LONG d, PLONG e)
{
#ifdef BIT32
	return GpiQueryRealColors(a, b, c, d, e);
#else
	return unimplemented(__FUNCTION__);
#endif
}

/*!
 * @brief 16-bit forwarder for GpiQueryRGBColor.
 *
 * Returns the actual RGB color that results from a particular index
 * on the currently-associated device.
 *
 * @param [in] a  Presentation-space handle (HPS).
 * @param [in] b  Options (ULONG). LCOLOPT_REALIZED: If specified, the
 *                information is required for when the logical color table
 *                is realized. If not specified, the information is required
 *                for when the logical color table is not realized.
 * @param [in] c  Color index (LONG). Can be any normally valid color index
 *                value except CLR_DEFAULT.
 * @return RGB color providing closest match to the specified color index.
 * @retval >0            RGB color providing closest match.
 * @retval GPI_ALTERROR  Error occurred.
 */
EXTERN LONG APIENTRY16 GPIQUERYRGBCOLOR(HPS a, ULONG b, LONG c)
{
#ifdef BIT32
	return GpiQueryRGBColor(a, b, c);
#else
	return unimplemented(__FUNCTION__);
#endif
}

// Only 16-bit version
/*!
 * @brief 16-bit stub for GpiRealizeColorTable.
 *
 * Realizes the logical color table. In this 16-bit implementation, the
 * function is not forwarded to the 32-bit API and unconditionally returns
 * an unimplemented error code.
 *
 * @param [in] hps  Presentation-space handle (HPS).
 * @return Success indicator.
 * @retval (unspecified)  Returns unimplemented(FUNCTION) as this is a stub.
 */
EXTERN EXTERN BOOL APIENTRY16 GPIREALIZECOLORTABLE(HPS hps)
{
	return unimplemented(__FUNCTION__);
}

// Only 16-bit version
/*!
 * @brief 16-bit stub for GpiUnrealizeColorTable.
 *
 * Unrealizes the logical color table. In this 16-bit implementation, the
 * function is not forwarded to the 32-bit API and unconditionally returns
 * an unimplemented error code.
 *
 * @param [in] hps  Presentation-space handle (HPS).
 * @return Success indicator.
 * @retval (unspecified)  Returns unimplemented(FUNCTION) as this is a stub.
 */
EXTERN BOOL APIENTRY16 GPIUNREALIZECOLORTABLE(HPS hps)
{
	return unimplemented(__FUNCTION__);
}

#endif
