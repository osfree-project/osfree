/*!
   @file

   @ingroup pm

   @brief Presentation Manager 16-bit Graphics Programming Interface

   (c) osFree Project 2002-2008, <http://www.osFree.org>
   for licence see licence.txt in root directory, or project website

   @author Yuri Prokushev (yuri.prokushev@gmail.com)

*/

#ifndef GPI16LCIDS_INCLUDED
#define GPI16LCIDS_INCLUDED

/*!
 * @brief 16-bit forwarder for GpiCreateLogFont.
 *
 * Provides a logical definition of a font that the application requires to use.
 *
 * @param [in] a  Presentation-space handle (HPS).
 * @param [in] b  Logical font name (PSTR8). An 8-character name that can be used
 *                to describe the logical font.
 * @param [in] c  Local identifier (LONG). The local identifier that the application
 *                uses to refer to this font. It must be in the range 1 through 254.
 * @param [in] d  Attributes of font (PFATTRS). The required attributes of the font.
 * @return Match indicator.
 * @retval FONT_MATCH   Font requirements matched successfully.
 * @retval FONT_DEFAULT Font requirements not matched; a default font is used.
 * @retval GPI_ERROR    Error occurred.
 */
EXTERN LONG APIENTRY16 GPICREATELOGFONT(HPS a, PSTR8 b, LONG c, PFATTRS d)
{
#ifdef BIT32
	return GpiCreateLogFont(a, b, c, d);
#else
	return unimplemented(__FUNCTION__);
#endif
}

/*!
 * @brief 16-bit forwarder for GpiDeleteSetId.
 *
 * Deletes a logical font or bit-map tag. If the object is a logical font, it is
 * deleted and is no longer available for use. If the object is a bit map, it is
 * no longer tagged with the local identifier.
 *
 * @param [in] a  Presentation-space handle (HPS).
 * @param [in] b  Local identifier (LONG). The local identifier (Lcid) for the
 *                object. If LCID_ALL is specified, all logical fonts are deleted,
 *                and all bit-map tagging is removed.
 * @return Success indicator.
 * @retval TRUE   Successful completion.
 * @retval FALSE  Error occurred.
 */
EXTERN BOOL APIENTRY16 GPIDELETESETID(HPS a, LONG b)
{
#ifdef BIT32
	return GpiDeleteSetId(a, b);
#else
	return unimplemented(__FUNCTION__);
#endif
}

/*!
 * @brief 16-bit forwarder for GpiLoadFonts.
 *
 * Loads one or more fonts from the specified resource file. All of the fonts in
 * the file become available for any presentation space (GPI or VIO) created by
 * the same process.
 *
 * @param [in] a  Anchor-block handle (HAB).
 * @param [in] b  Filename (PSZ). Fully-qualified name of the font resource.
 *                The file-name extension is ".FON".
 * @return Success indicator.
 * @retval TRUE   Successful completion.
 * @retval FALSE  Error occurred.
 */
EXTERN BOOL APIENTRY16 GPILOADFONTS(HAB a, PSZ b)
{
#ifdef BIT32
	return GpiLoadFonts(a, b);
#else
	return unimplemented(__FUNCTION__);
#endif
}

/*!
 * @brief 16-bit forwarder for GpiQueryCp.
 *
 * Returns the currently selected graphics code page.
 *
 * @param [in] a  Presentation-space handle (HPS).
 * @return Code page.
 * @retval GPI_ERROR  Error occurred.
 * @retval Other      The code page identity currently set for the presentation space.
 */
EXTERN USHORT APIENTRY16 GPIQUERYCP(HPS a)
{
#ifdef BIT32
	return GpiQueryCp(a);
#else
	return unimplemented(__FUNCTION__);
#endif
}

/*!
 * @brief 16-bit forwarder for GpiQueryFontFileDescriptions.
 *
 * Determines whether a given file is a font resource file, and if so,
 * returns the family and face names of the fonts that it contains.
 *
 * @param [in]     a  Anchor-block handle (HAB).
 * @param [in]     b  Fully qualified filename (PSZ). The name of the font
 *                    resource. The filename extension is ".FON".
 * @param [in,out] c  Maximum number of family and facename pairs to be
 *                    returned (PLONG). The number of pairs of descriptions
 *                    actually returned is updated in this variable.
 * @param [out]    d  Array of font file descriptors (PFFDESCS). An array of
 *                    2*Count consecutive 32-byte fields, in which the family
 *                    and face names of each font are returned alternately.
 * @return Count of fonts not returned / error indicator.
 * @retval >=0          Number of fonts for which details were not returned.
 * @retval GPI_ALTERROR Error occurred.
 */
EXTERN LONG APIENTRY16 GPIQUERYFONTFILEDESCRIPTIONS(HAB a, PSZ b, PLONG c, PFFDESCS d)
{
#ifdef BIT32
	return GpiQueryFontFileDescriptions(a, b, c, d);
#else
	return unimplemented(__FUNCTION__);
#endif
}

/*!
 * @brief 16-bit forwarder for GpiQueryFonts.
 *
 * Returns a record providing details of the fonts that match the specified
 * facename.
 *
 * @param [in]     a  Presentation-space handle (HPS).
 * @param [in]     b  Enumeration options (ULONG). Controls which fonts are
 *                    enumerated (QF_PUBLIC, QF_PRIVATE).
 * @param [in]     c  Facename of fonts (PSZ). If NULL, all available fonts
 *                    are queried regardless of their face names.
 * @param [in,out] d  Count of fonts (PLONG). The number of fonts for which
 *                    the application requires the metrics. Updated to the
 *                    number of fonts actually returned.
 * @param [in]     e  Length of metrics (LONG). The length of each metrics
 *                    record to be returned.
 * @param [out]    f  Metrics of font (PFONTMETRICS). Buffer in which the
 *                    font metrics of up to ReqFonts matching fonts are
 *                    returned.
 * @return Count of fonts not returned / error indicator.
 * @retval >=0          Count of fonts not returned.
 * @retval GPI_ALTERROR Error occurred.
 */
EXTERN LONG APIENTRY16 GPIQUERYFONTS(HPS a, ULONG b, PSZ c, PLONG d, LONG e, PFONTMETRICS f)
{
#ifdef BIT32
	return GpiQueryFonts(a, b, c, d, e, f);
#else
	return unimplemented(__FUNCTION__);
#endif
}

/*!
 * @brief 16-bit forwarder for GpiQueryFontMetrics.
 *
 * Returns a record providing details of the font metrics for the logical
 * font that is currently selected.
 *
 * @param [in]  a  Presentation-space handle (HPS).
 * @param [in]  b  Length of metrics (LONG).
 * @param [out] c  Metrics of font (PFONTMETRICS). In this buffer are returned
 *                 the font metrics of the logical font, identified by the
 *                 current value of the character set attribute. No more data
 *                 than the specified length is returned.
 * @return Success indicator.
 * @retval TRUE   Successful completion.
 * @retval FALSE  Error occurred.
 */
EXTERN BOOL APIENTRY16 GPIQUERYFONTMETRICS(HPS a, LONG b, PFONTMETRICS c)
{
#ifdef BIT32
	return GpiQueryFontMetrics(a, b, c);
#else
	return unimplemented(__FUNCTION__);
#endif
}

/*!
 * @brief 16-bit forwarder for GpiQueryKerningPairs.
 *
 * Returns kerning pair information for the logical font identified by the
 * current value of the character set attribute.
 *
 * @param [in]  a  Presentation-space handle (HPS).
 * @param [in]  b  The number of elements in Data (LONG).
 * @param [out] c  Kerning pairs (PKERNINGPAIRS). An array of Count kerning
 *                 pairs in which information is returned. No more than Count
 *                 records are returned.
 * @return Number returned or error indicator.
 * @retval >0            Number of kerning pairs returned.
 * @retval GPI_ALTERROR  Error occurred.
 */
EXTERN LONG APIENTRY16 GPIQUERYKERNINGPAIRS(HPS a, LONG b, PKERNINGPAIRS c)
{
#ifdef BIT32
	return GpiQueryKerningPairs(a, b, c);
#else
	return unimplemented(__FUNCTION__);
#endif
}

/*!
 * @brief 16-bit forwarder for GpiQueryNumberSetIds.
 *
 * Returns the number of local identifiers (Lcids) currently in use,
 * referring to fonts or bit maps.
 *
 * @param [in] a  Presentation-space handle (HPS).
 * @return Number of Lcids or error indicator.
 * @retval >0            Number of Lcids in use.
 * @retval GPI_ALTERROR  Error occurred.
 */
EXTERN LONG APIENTRY16 GPIQUERYNUMBERSETIDS(HPS a)
{
#ifdef BIT32
	return GpiQueryNumberSetIds(a);
#else
	return unimplemented(__FUNCTION__);
#endif
}

/*!
 * @brief 16-bit forwarder for GpiQuerySetIds.
 *
 * Returns information about all the fonts that have been created by
 * GpiCreateLogFont, and tagged bit maps.
 *
 * @param [in]  a  Presentation-space handle (HPS).
 * @param [in]  b  The number of objects to be queried (LONG). The number of
 *                 local identifiers (Lcids) currently in use can be found
 *                 with GpiQueryNumberSetIds.
 * @param [out] c  Object types (PLONG). Elements indicate whether the
 *                 corresponding Lcids element refers to a logical font
 *                 (LCIDT_FONT) or a tagged bit map (LCIDT_BITMAP).
 * @param [out] d  Font names (PSTR8). An array of consecutive 8-byte fields
 *                 in which the 8-character names associated with the logical
 *                 fonts are returned. For bit maps, the whole field is set
 *                 to zeros.
 * @param [out] e  Local identifiers (PLONG). An array in which the local
 *                 identifier (Lcid) values are returned.
 * @return Success indicator.
 * @retval TRUE   Successful completion.
 * @retval FALSE  Error occurred.
 */
EXTERN BOOL APIENTRY16 GPIQUERYSETIDS(HPS a, LONG b, PLONG c, PSTR8 d, PLONG e)
{
#ifdef BIT32
	return GpiQuerySetIds(a, b, c, d, e);
#else
	return unimplemented(__FUNCTION__);
#endif
}

/*!
 * @brief 16-bit forwarder for GpiQueryWidthTable.
 *
 * Returns width table information for the logical font identified by the
 * value of the character-set attribute.
 *
 * @param [in]  a  Presentation-space handle (HPS).
 * @param [in]  b  Code point of first character (LONG). The code point of
 *                 the initial character for which width-table information
 *                 is required.
 * @param [in]  c  Count of elements in Data (LONG). The number that should
 *                 be allowed for, so as to retrieve the full width table.
 * @param [out] d  Array of width values (PLONG). An array of Count elements
 *                 in which width-table information is returned. No more
 *                 than Count elements are returned.
 * @return Success indicator.
 * @retval TRUE   Successful completion.
 * @retval FALSE  Error occurred.
 */
EXTERN BOOL APIENTRY16 GPIQUERYWIDTHTABLE(HPS a, LONG b, LONG c, PLONG d)
{
#ifdef BIT32
	return GpiQueryWidthTable(a, b, c, d);
#else
	return unimplemented(__FUNCTION__);
#endif
}

/*!
 * @brief 16-bit forwarder for GpiSetCp.
 *
 * Selects the code page id to be used for graphics characters for the
 * default font. Any code page that is defined in CONFIG.SYS or is a
 * supported EBCDIC code page can be selected.
 *
 * @param [in] a  Presentation-space handle (HPS).
 * @param [in] b  Code-page id (USHORT).
 * @return Success indicator.
 * @retval TRUE   Successful completion.
 * @retval FALSE  Error occurred.
 */
EXTERN BOOL APIENTRY16 GPISETCP(HPS a, USHORT b)
{
#ifdef BIT32
	return GpiSetCp(a, b);
#else
	return unimplemented(__FUNCTION__);
#endif
}

/*!
 * @brief 16-bit forwarder for GpiUnloadFonts.
 *
 * Unloads any font(s) previously loaded from the resource file by the
 * GpiLoadFonts call. Before issuing this call, the application must
 * issue GpiSetCharSet to a font other than one of those to be unloaded,
 * and issue GpiDeleteSetId for each local identifier that references
 * one of the fonts.
 *
 * @param [in] a  Anchor-block handle (HAB).
 * @param [in] b  Fully qualified file name of the font resource (PSZ).
 *                The file name extension is ".FON".
 * @return Success indicator.
 * @retval TRUE   Successful completion.
 * @retval FALSE  Error occurred.
 */
EXTERN BOOL APIENTRY16 GPIUNLOADFONTS(HAB a, PSZ b)
{
#ifdef BIT32
	return GpiUnloadFonts(a, b);
#else
	return unimplemented(__FUNCTION__);
#endif
}

#if APILEVEL > 1
/*!
 * @brief 16-bit forwarder for GpiLoadPublicFonts.
 *
 * Loads one or more public fonts from the specified resource file.
 * Public fonts are available to all presentation spaces created by
 * any process in the system, unlike private fonts loaded via
 * GpiLoadFonts which are restricted to the loading process.
 *
 * @param [in] a  Anchor-block handle (HAB).
 * @param [in] b  Filename (PCSZ). Fully-qualified name of the font
 *                resource file.
 * @return Success indicator.
 * @retval TRUE   Successful completion.
 * @retval FALSE  Error occurred.
 */
EXTERN BOOL APIENTRY16 GPILOADPUBLICFONTS(HAB a, PCSZ b)
{
#ifdef BIT32
	return GpiLoadPublicFonts(a, b);
#else
	return unimplemented(__FUNCTION__);
#endif
}

/*!
 * @brief 16-bit forwarder for GpiUnloadPublicFonts.
 *
 * Unloads public fonts that were previously loaded from the specified
 * resource file by the GpiLoadPublicFonts call.
 *
 * @param [in] a  Anchor-block handle (HAB).
 * @param [in] b  Filename (PCSZ). Fully-qualified name of the font
 *                resource file to be unloaded.
 * @return Success indicator.
 * @retval TRUE   Successful completion.
 * @retval FALSE  Error occurred.
 */
EXTERN BOOL APIENTRY16 GPIUNLOADPUBLICFONTS(HAB a, PCSZ b)
{
#ifdef BIT32
	return GpiUnloadPublicFonts(a, b);
#else
	return unimplemented(__FUNCTION__);
#endif
}
#endif

#endif
