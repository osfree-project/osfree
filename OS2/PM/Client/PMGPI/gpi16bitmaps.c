/*!
   @file

   @ingroup pm

   @brief Presentation Manager 16-bit Graphics Programming Interface

   (c) osFree Project 2002-2008, <http://www.osFree.org>
   for licence see licence.txt in root directory, or project website

   @author Yuri Prokushev (yuri.prokushev@gmail.com)

*/

#ifndef GPI16BITMAPS_INCLUDED
#define GPI16BITMAPS_INCLUDED

#ifdef BIT32
#include <stdlib.h>
#include <string.h>

/*!
   @brief Allocate a zero-filled block using OS/2 CPI.

   Same semantics as AllocMemZero in ps.c but local to this translation
   unit (pmgpi16.c does not include ps.c).
*/
static PVOID BmpAllocMemZero(ULONG cb)
{
    PVOID p = NULL;

    if (DosAllocMem(&p, cb, PAG_COMMIT | PAG_READ | PAG_WRITE) != 0)
        return NULL;
    memset(p, 0, cb);
    return p;
}

/* ================================================================
 * 16-bit -> 32-bit bitmap structure conversion.
 *
 * Values per IBM OS/2 Toolkit:
 *   ulCompression   = BCA_UNCOMP       (0)  - v1 has no compression
 *   usUnits         = BRU_METRIC       (0)  - unspecified, metric
 *   usRecording     = BRA_BOTTOMUP     (0)  - v1 is bottom-up by def.
 *   usRendering     = BRH_NOTHALFTONED (0)  - no halftoning info
 *   ulColorEncoding = BCE_RGB          (0)  - v1 palette is RGB
 * Color table: RGB -> RGB2, fcOptions = 0 (reserved, unused).
 * cbFix is set to sizeof(BITMAPINFOHEADER2) = 64 (fixed part of v2).
 * Color table in the source v1 structure begins at offset p16->cbFix.
 * ================================================================ */

/* Number of palette entries described by a v1/v2 header.
   Returns 0 for direct-color formats (>8bpp) or invalid counts. */
static ULONG BmpColorCount(USHORT cPlanes, USHORT cBitCount)
{
    ULONG n = (ULONG)cPlanes * cBitCount;

    if (n == 0 || n > 8)
        return 0;
    return 1UL << n;
}

static PBITMAPINFOHEADER2 BmpHdr16To32(PBITMAPINFOHEADER p16)
{
    PBITMAPINFOHEADER2 p32;

    if (p16 == NULL) return NULL;
    if (p16->cbFix < sizeof(BITMAPINFOHEADER)) return NULL;

    p32 = (PBITMAPINFOHEADER2)BmpAllocMemZero(sizeof(BITMAPINFOHEADER2));
    if (p32 == NULL) return NULL;

    p32->cbFix           = sizeof(BITMAPINFOHEADER2);   /* 64 */
    p32->cx              = (ULONG)p16->cx;
    p32->cy              = (ULONG)p16->cy;
    p32->cPlanes         = p16->cPlanes;
    p32->cBitCount       = p16->cBitCount;
    p32->ulCompression   = BCA_UNCOMP;
    p32->cbImage         = 0;
    p32->cxResolution    = 0;
    p32->cyResolution    = 0;
    p32->cclrUsed        = 0;
    p32->cclrImportant   = 0;
    p32->usUnits         = BRU_METRIC;
    p32->usReserved      = 0;
    p32->usRecording     = BRA_BOTTOMUP;
    p32->usRendering     = BRH_NOTHALFTONED;
    p32->cSize1          = 0;
    p32->cSize2          = 0;
    p32->ulColorEncoding = BCE_RGB;
    p32->ulIdentifier    = 0;
    return p32;
}

static PBITMAPINFO2 BmpInfo16To32(PBITMAPINFO p16)
{
    PBITMAPINFO2 p32;
    RGB         *p16_colors;
    ULONG        cAlloc, cCopy, i;

    if (p16 == NULL) return NULL;
    if (p16->cbFix < sizeof(BITMAPINFOHEADER)) return NULL;

    cAlloc = BmpColorCount(p16->cPlanes, p16->cBitCount);

    /* Reserve full 256-entry palette: GpiQueryBitmapBits may fill in
       cPlanes / cBitCount / palette even when caller left cBitCount = 0
       (a documented "query info" invocation). In that case the driver
       may write up to 256 entries, so allocate that much even though
       the input has no palette to copy. */
    if (p16->cBitCount == 0)
        cAlloc = 256;

    /* Number of palette entries actually present in the input palette.
       For cBitCount == 0 the input has no palette (BmpColorCount
       returns 0). */
    cCopy = BmpColorCount(p16->cPlanes, p16->cBitCount);

    p32 = (PBITMAPINFO2)BmpAllocMemZero(
              sizeof(BITMAPINFOHEADER2) + cAlloc * sizeof(RGB2));
    if (p32 == NULL) return NULL;

    p32->cbFix           = sizeof(BITMAPINFOHEADER2);   /* 64 */
    p32->cx              = (ULONG)p16->cx;
    p32->cy              = (ULONG)p16->cy;
    p32->cPlanes         = p16->cPlanes;
    p32->cBitCount       = p16->cBitCount;
    p32->ulCompression   = BCA_UNCOMP;
    p32->cbImage         = 0;
    p32->cxResolution    = 0;
    p32->cyResolution    = 0;
    p32->cclrUsed        = 0;
    p32->cclrImportant   = 0;
    p32->usUnits         = BRU_METRIC;
    p32->usReserved      = 0;
    p32->usRecording     = BRA_BOTTOMUP;
    p32->usRendering     = BRH_NOTHALFTONED;
    p32->cSize1          = 0;
    p32->cSize2          = 0;
    p32->ulColorEncoding = BCE_RGB;
    p32->ulIdentifier    = 0;

    /* Color table begins at offset cbFix from start of v1 structure. */
    p16_colors = (RGB *)((PBYTE)p16 + p16->cbFix);
    for (i = 0; i < cCopy; i++) {
        p32->argbColor[i].bBlue     = p16_colors[i].bBlue;
        p32->argbColor[i].bGreen    = p16_colors[i].bGreen;
        p32->argbColor[i].bRed      = p16_colors[i].bRed;
        p32->argbColor[i].fcOptions = 0;
    }
    return p32;
}

/* Copy back fields that a v2 call may have modified (GpiQueryBitmapBits).
   Palette is written to the v1 color table at offset p16->cbFix. */
static void BmpInfo16UpdateFrom32(PBITMAPINFO p16, PBITMAPINFO2 p32)
{
    ULONG cColors, i;
    RGB  *p16_colors;

    if (p16 == NULL || p32 == NULL) return;
    if (p16->cbFix < sizeof(BITMAPINFOHEADER)) return;

    p16->cPlanes   = p32->cPlanes;
    p16->cBitCount = p32->cBitCount;

    cColors = BmpColorCount(p32->cPlanes, p32->cBitCount);
    if (cColors == 0) return;

    p16_colors = (RGB *)((PBYTE)p16 + p16->cbFix);
    for (i = 0; i < cColors; i++) {
        p16_colors[i].bBlue  = p32->argbColor[i].bBlue;
        p16_colors[i].bGreen = p32->argbColor[i].bGreen;
        p16_colors[i].bRed   = p32->argbColor[i].bRed;
    }
}
#endif /* BIT32 */


/*!
 * @brief 16-bit forwarder for GpiBitBlt.
 *
 * Copies a rectangle of bit-map image data from a bit map selected into a
 * device context associated with the source presentation space, to a bit map
 * selected into a device context associated with the target presentation space.
 *
 * @param [in] a  Target presentation-space handle (HPS).
 * @param [in] b  Source presentation-space handle (HPS).
 * @param [in] c  Point count (LONG).
 * @param [in] d  Array of points (PPOINTL).
 * @param [in] e  Mixing function required (LONG).
 * @param [in] f  Options (ULONG).
 * @return Correlation/error indicator.
 * @retval GPI_OK    Successful.
 * @retval GPI_HITS  Correlate hit(s).
 * @retval GPI_ERROR Error.
 */
EXTERN LONG APIENTRY16 GPIBITBLT(HPS a, HPS b, LONG c, PPOINTL d, LONG e, ULONG f)
{
#ifdef BIT32
	return GpiBitBlt(a, b, c, d, e, f);
#else
	return unimplemented(__FUNCTION__);
#endif
}

/*!
 * @brief 16-bit forwarder for GpiDeleteBitmap.
 *
 * Deletes a bit map.
 *
 * @param [in] a  Handle of bit map to be deleted (HBITMAP).
 * @return Success indicator.
 * @retval TRUE   Successful completion.
 * @retval FALSE  Error occurred.
 */
EXTERN BOOL APIENTRY16 GPIDELETEBITMAP(HBITMAP a)
{
#ifdef BIT32
	return GpiDeleteBitmap(a);
#else
	return unimplemented(__FUNCTION__);
#endif
}

#ifndef BIT32
// For BIT32 imported from pmmerge and not found 16bit version
/*!
 * @brief 16-bit stub for GpiLoadBitmap.
 *
 * Creates and loads a bit map from a resource, and returns the bit-map handle.
 * In this 16-bit implementation, the function is not forwarded to the 32-bit
 * API and unconditionally returns an unimplemented error code.
 *
 * @param [in] a  Presentation-space handle (HPS).
 * @param [in] b  Resource identity containing the bit map (HMODULE).
 * @param [in] c  ID of the bit map within the resource file (USHORT).
 * @param [in] d  Width of the bit map in pels (LONG).
 * @param [in] e  Height of the bit map in pels (LONG).
 * @return Bit-map handle.
 * @retval (unspecified)  Returns unimplemented(FUNCTION) as this is a stub.
 */
EXTERN HBITMAP APIENTRY16 GPILOADBITMAP(HPS a, HMODULE b, USHORT c, LONG d, LONG e)
{
  return unimplemented(__FUNCTION__);
}
#endif

/*!
 * @brief 16-bit forwarder for GpiSetBitmap.
 *
 * Sets a bit map as the currently selected bit map in a memory device context.
 *
 * @param [in] a  Presentation-space handle (HPS).
 * @param [in] b  Handle of the bit map to be set (HBITMAP).
 * @return Old bit-map handle.
 * @retval NULL        Correct (null handle).
 * @retval HBM_ERROR   Error.
 * @retval !NULL       Old bit-map handle.
 */
EXTERN HBITMAP APIENTRY16 GPISETBITMAP(HPS a, HBITMAP b)
{
#ifdef BIT32
	return GpiSetBitmap(a, b);
#else
	return unimplemented(__FUNCTION__);
#endif
}

/*!
 * @brief 16-bit forwarder for GpiWCBitBlt.
 *
 * Copies a rectangle of bit-map image data from a bit map to a target
 * presentation space using world coordinates for the target rectangle.
 *
 * @param [in] a  Target presentation-space handle (HPS).
 * @param [in] b  Source bit-map handle (HBITMAP).
 * @param [in] c  Point count (LONG).
 * @param [in] d  Array of points (PPOINTL).
 * @param [in] e  Mixing function required (LONG).
 * @param [in] f  Options (ULONG).
 * @return Correlation/error indicator.
 * @retval GPI_OK    Successful.
 * @retval GPI_HITS  Correlate hit(s).
 * @retval GPI_ERROR Error.
 */
EXTERN LONG APIENTRY16 GPIWCBITBLT(HPS a, HBITMAP b, LONG c, PPOINTL d, LONG e, ULONG f)
{
#ifdef BIT32
	return GpiWCBitBlt(a, b, c, d, e, f);
#else
	return unimplemented(__FUNCTION__);
#endif
}

/*!
 * @brief 16-bit forwarder for GpiCreateBitmap.
 *
 * Creates a bit map and returns the bit-map handle.
 *
 * @param [in] a  Presentation-space handle (HPS).
 * @param [in] b  Bit-map information header (PBITMAPINFOHEADER).
 * @param [in] c  Options (ULONG).
 * @param [in] d  Buffer address for initialization data (PBYTE).
 * @param [in] e  Bit-map information table (PBITMAPINFO).
 * @return Bit-map handle.
 * @retval 0      Error.
 * @retval !NULL  New bit-map handle.
 */
EXTERN HBITMAP APIENTRY16 GPICREATEBITMAP(HPS a, PBITMAPINFOHEADER b, ULONG c, PBYTE d, PBITMAPINFO e)
{
#ifdef BIT32
	PBITMAPINFOHEADER2 b2;
	PBITMAPINFO2       e2;
	HBITMAP            hbm;

	b2 = BmpHdr16To32(b);
	if (b2 == NULL) return (HBITMAP)0;

	e2 = BmpInfo16To32(e);
	if (e != NULL && e2 == NULL) {
		DosFreeMem(b2);
		return (HBITMAP)0;
	}

	hbm = GpiCreateBitmap(a, b2, c, d, e2);
	DosFreeMem(b2);
	if (e2 != NULL) DosFreeMem(e2);
	return hbm;
#else
	return unimplemented(__FUNCTION__);
#endif
}

/*!
 * @brief 16-bit forwarder for GpiQueryBitmapBits.
 *
 * Transfers data from a bit map to application storage. The presentation
 * space must be currently associated with a memory device context, which
 * has a bit map currently selected.
 *
 * @param [in]     a  Presentation-space handle (HPS).
 * @param [in]     b  Starting line number (LONG). Scan-line number at which
 *                    the data transfer is to start, counting from zero as
 *                    the bottom line.
 * @param [in]     c  Number of scan lines to be returned (LONG).
 * @param [out]    d  Data area (PBYTE). Buffer into which the bit-map data
 *                    is copied.
 * @param [in,out] e  Bit-map information table (PBITMAPINFO). Must be
 *                    initialized by the application with the values of
 *                    planes and bitcount, set to the format required.
 * @return Number of scan lines actually returned, or error indicator.
 * @retval >=0       Number of scan lines actually returned.
 * @retval GPI_ERROR Error occurred.
 */
EXTERN LONG APIENTRY16 GPIQUERYBITMAPBITS(HPS a, LONG b, LONG c, PBYTE d, PBITMAPINFO e)
{
#ifdef BIT32
	PBITMAPINFO2 e2;
	LONG        rc;

	e2 = BmpInfo16To32(e);
	if (e != NULL && e2 == NULL) return GPI_ERROR;

	rc = GpiQueryBitmapBits(a, b, c, d, e2);

	if (rc < 0) {
		/* GpiQueryBitmapBits failed (GPI_ERROR): do not copy back
		   possibly stale/garbage palette data. */
		if (e2 != NULL) DosFreeMem(e2);
		return GPI_ERROR;
	}

	if (e != NULL && e2 != NULL)
		BmpInfo16UpdateFrom32(e, e2);

	if (e2 != NULL) DosFreeMem(e2);
	return rc;
#else
	return unimplemented(__FUNCTION__);
#endif
}

/*!
 * @brief 16-bit forwarder for GpiQueryBitmapDimension.
 *
 * Returns the width and height of a bit map, as specified on a previous
 * GpiSetBitmapDimension call.
 *
 * @param [in]  a  Bit-map handle (HBITMAP).
 * @param [out] b  Size of bit map (PSIZEL). The width and height of the
 *                 bit map in 0.1 millimeter units. If not set previously
 *                 by GpiSetBitmapDimension, zeros are returned.
 * @return Success indicator.
 * @retval TRUE   Successful completion.
 * @retval FALSE  Error occurred.
 */
EXTERN BOOL APIENTRY16 GPIQUERYBITMAPDIMENSION(HBITMAP a, PSIZEL b)
{
#ifdef BIT32
	return GpiQueryBitmapDimension(a, b);
#else
	return unimplemented(__FUNCTION__);
#endif
}

/*!
 * @brief 16-bit forwarder for GpiQueryBitmapHandle.
 *
 * Returns the handle of the bit map currently tagged with the specified
 * local identifier (lcid). An error is raised if a bit map is not
 * currently tagged with the specified lcid.
 *
 * @param [in] a  Presentation-space handle (HPS).
 * @param [in] b  Local identifier (LONG).
 * @return Bit-map handle.
 * @retval 0   Error occurred or no bit map is tagged with the specified lcid.
 * @retval !0  Valid bit-map handle.
 */
EXTERN HBITMAP APIENTRY16 GPIQUERYBITMAPHANDLE(HPS a, LONG b)
{
#ifdef BIT32
	return GpiQueryBitmapHandle(a, b);
#else
	return unimplemented(__FUNCTION__);
#endif
}

/*!
 * @brief 16-bit forwarder for GpiQueryBitmapParameters.
 *
 * Returns information about a bit map identified by the bit-map handle.
 *
 * @param [in]  a  Bit-map handle (HBITMAP).
 * @param [out] b  Bit-map information header (PBITMAPINFOHEADER).
 * @return Success indicator.
 * @retval TRUE   Successful completion.
 * @retval FALSE  Error occurred.
 */
EXTERN BOOL APIENTRY16 GPIQUERYBITMAPPARAMETERS(HBITMAP a, PBITMAPINFOHEADER b)
{
#ifdef BIT32
	return GpiQueryBitmapParameters(a, b);
#else
	return unimplemented(__FUNCTION__);
#endif
}

/*!
 * @brief 16-bit forwarder for GpiQueryDeviceBitmapFormats.
 *
 * Returns the formats of bit maps supported internally by the device driver.
 *
 * @param [in]  a  Presentation-space handle (HPS).
 * @param [in]  b  Number of elements (LONG).
 * @param [out] c  Data array (PLONG).
 * @return Success indicator.
 * @retval TRUE   Successful completion.
 * @retval FALSE  Error occurred.
 */
EXTERN BOOL APIENTRY16 GPIQUERYDEVICEBITMAPFORMATS(HPS a, LONG b, PLONG c)
{
#ifdef BIT32
	return GpiQueryDeviceBitmapFormats(a, b, c);
#else
	return unimplemented(__FUNCTION__);
#endif
}

/*!
 * @brief 16-bit forwarder for GpiQueryPel.
 *
 * Returns the color of a pel at a position specified in world coordinates.
 *
 * @param [in] a  Presentation-space handle (HPS).
 * @param [in] b  Position in world coordinates (PPOINTL).
 * @return Color index of the pel.
 * @retval >=0          Color of the pel.
 * @retval CLR_NOINDEX  No valid index (color is not in logical color table).
 * @retval GPI_ERROR    Error occurred.
 */
EXTERN LONG APIENTRY16 GPIQUERYPEL(HPS a, PPOINTL b)
{
#ifdef BIT32
	return GpiQueryPel(a, b);
#else
	return unimplemented(__FUNCTION__);
#endif
}

/*!
 * @brief 16-bit forwarder for GpiSetBitmapBits.
 *
 * Transfers bit-map data from application storage to a bit map.
 *
 * @param [in] a  Presentation-space handle (HPS).
 * @param [in] b  Line number (LONG). Scan-line number at which the data
 *                transfer is to start, counting from zero as the bottom line.
 * @param [in] c  Number of scan lines to be transmitted (LONG).
 * @param [in] d  Bit-map data buffer (PBYTE). Address in application storage
 *                from which the bit-map data is to be copied.
 * @param [in] e  Bit-map information table (PBITMAPINFO).
 * @return Number of scan lines actually set, or error indicator.
 * @retval >=0       Number of scan lines actually set.
 * @retval GPI_ERROR Error occurred.
 */
EXTERN LONG APIENTRY16 GPISETBITMAPBITS(HPS a, LONG b, LONG c, PBYTE d, PBITMAPINFO e)
{
#ifdef BIT32
	PBITMAPINFO2 e2;
	LONG        rc;

	e2 = BmpInfo16To32(e);
	if (e != NULL && e2 == NULL) return GPI_ERROR;

	rc = GpiSetBitmapBits(a, b, c, d, e2);

	if (e2 != NULL) DosFreeMem(e2);
	return rc;
#else
	return unimplemented(__FUNCTION__);
#endif
}

/*!
 * @brief 16-bit forwarder for GpiSetBitmapDimension.
 *
 * Associates a width and height with a bit map, in units of 0.1 millimeter.
 *
 * @param [in] a  Bit-map handle (HBITMAP).
 * @param [in] b  Width and height of bit map (PSIZEL). The width and height,
 *                respectively, of the bit map in units of 0.1 millimeter.
 * @return Success indicator.
 * @retval TRUE   Successful completion.
 * @retval FALSE  Error occurred.
 */
EXTERN BOOL APIENTRY16 GPISETBITMAPDIMENSION(HBITMAP a, PSIZEL b)
{
#ifdef BIT32
	return GpiSetBitmapDimension(a, b);
#else
	return unimplemented(__FUNCTION__);
#endif
}

/*!
 * @brief 16-bit forwarder for GpiSetBitmapId.
 *
 * Tags a bit map with a local identifier, so that it can be used as a
 * pattern set, containing a single member.
 *
 * @param [in] a  Presentation-space handle (HPS).
 * @param [in] b  Bit-map handle (HBITMAP). The bit map must not be currently
 *                selected into a device context.
 * @param [in] c  Local identifier (LONG) with which the bit map is to be
 *                tagged. Valid values are in the range 1 through 254.
 * @return Success indicator.
 * @retval TRUE   Successful completion.
 * @retval FALSE  Error occurred.
 */
EXTERN BOOL APIENTRY16 GPISETBITMAPID(HPS a, HBITMAP b, LONG c)
{
#ifdef BIT32
	return GpiSetBitmapId(a, b, c);
#else
	return unimplemented(__FUNCTION__);
#endif
}

/*!
 * @brief 16-bit forwarder for GpiSetPel.
 *
 * Sets a pel at a position specified in world coordinates, using the
 * current line color and mix.
 *
 * @param [in] a  Presentation-space handle (HPS).
 * @param [in] b  Position in world coordinates (PPOINTL).
 * @return Correlation/error indicator.
 * @retval GPI_OK    Successful.
 * @retval GPI_HITS  Correlate hit(s).
 * @retval GPI_ERROR Error.
 */
EXTERN LONG APIENTRY16 GPISETPEL(HPS a, PPOINTL b)
{
#ifdef BIT32
	return GpiSetPel(a, b);
#else
	return unimplemented(__FUNCTION__);
#endif
}

#endif
