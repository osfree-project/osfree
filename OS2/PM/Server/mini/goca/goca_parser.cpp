/*!
 * @file goca_parser.cpp
 * @brief GOCA drawing-order stream parser, dispatched through PMGRE.
 *
 * All calls go through <pmddim.h> macros (Gre*).  Attribute masks and
 * bundle field names come from <pmgpi.h>.  Order codes and structures
 * come from <pmord.h>.
 */


#include <string.h>
#include <stdio.h>
#include <stdarg.h>

#define INCL_PM
#define INCL_GPIERRORS
#define INCL_WINERRORS
#define INCL_DDIDEFS
#define INCL_BASE
#include "F_platform.h"

#include "goca_parser.hpp"

ERRORID APIENTRY WinGetLastError(HAB hab)
{
    ERRORID errid;
    return errid;
}

/*!
* @def LINE_ATTRIBUTES
* @brief Full line-bundle attribute mask for GreGetAttributes / GreSetAttributes.
* Covers every attribute bit of LINEBUNDLE as defined in <pmgpi.h>, so a
* segment call saves and restores the complete bundle, including the
* background colour and the geometric line width.
*/
#define LINE_ATTRIBUTES   (LBB_COLOR | LBB_BACK_COLOR | \
                           LBB_MIX_MODE | LBB_BACK_MIX_MODE | \
                           LBB_WIDTH | LBB_GEOM_WIDTH | \
                           LBB_TYPE | LBB_END | LBB_JOIN)
/*!
* @def CHAR_ATTRIBUTES
* @brief Full character-bundle attribute mask for GreGetAttributes / GreSetAttributes.
* Covers every attribute bit of CHARBUNDLE as defined in <pmgpi.h>, so a
* segment call saves and restores the complete bundle, including the
* background colour, the text alignment and the character extra and
* break-extra increments.
*/
#define CHAR_ATTRIBUTES   (CBB_COLOR | CBB_BACK_COLOR | \
                           CBB_MIX_MODE | CBB_BACK_MIX_MODE | \
                           CBB_SET | CBB_MODE | CBB_BOX | \
                           CBB_ANGLE | CBB_SHEAR | CBB_DIRECTION | \
                           CBB_TEXT_ALIGN | CBB_EXTRA | CBB_BREAK_EXTRA)
/*!
* @def MARKER_ATTRIBUTES
* @brief Full marker-bundle attribute mask for GreGetAttributes / GreSetAttributes.
* Covers every attribute bit of MARKERBUNDLE as defined in <pmgpi.h>, so a
* segment call saves and restores the complete bundle, including the
* background colour and the marker cell.
*/
#define MARKER_ATTRIBUTES (MBB_COLOR | MBB_BACK_COLOR | \
                           MBB_MIX_MODE | MBB_BACK_MIX_MODE | \
                           MBB_SET | MBB_SYMBOL | MBB_BOX)
/*!
* @def AREA_ATTRIBUTES
* @brief Full area-bundle attribute mask for GreGetAttributes / GreSetAttributes.
* Covers every attribute bit of AREABUNDLE as defined in <pmgpi.h>, so a
* segment call saves and restores the complete bundle, including the
* background colour and the pattern reference point.
*/
#define AREA_ATTRIBUTES   (ABB_COLOR | ABB_BACK_COLOR | \
                           ABB_MIX_MODE | ABB_BACK_MIX_MODE | \
                           ABB_SET | ABB_SYMBOL | ABB_REF_POINT)
/*!
* @def IMAGE_ATTRIBUTES
* @brief Full image-bundle attribute mask for GreGetAttributes / GreSetAttributes.
* Covers every attribute bit of IMAGEBUNDLE as defined in <pmgpi.h>, so a
* segment call saves and restores the complete bundle, including the
* background colour.
*/
#define IMAGE_ATTRIBUTES  (IBB_COLOR | IBB_BACK_COLOR | \
                           IBB_MIX_MODE | IBB_BACK_MIX_MODE)

/* ======================================================================== */
/*  Debug trace                                                             */
/* ======================================================================== */

/*!
 * @brief Conditional trace routed to F_DbgPrint.
 *
 * @param [in] c    Parser context (unused in the current version).
 * @param [in] fmt  printf-style format string.
 * @param [in] ...  Arguments for the format string.
 */
static void GocaTrace(const char *fmt, ...)
{
    va_list args;
    char    buf[1024];

    va_start(args, fmt);
    vsnprintf(buf, sizeof(buf), fmt, args);
    va_end(args);

    {
        size_t n = strlen(buf);
        if (n > 0 && buf[n - 1] == '\n') buf[n - 1] = 0;
    }

    F_DbgPrint(F_DBG_SEC_GOCA_PARSE, F_DBG_LVL_VERBOSE, "%s", buf);
}

/*!
 * @def GocaCallEnter
 * @brief Open a debug context for a Do* handler.
 * @param [in] fmt  printf-style format for the arguments.
 * @param [in] ...  Arguments for the format string.
 */
#define GocaCallEnter(fmt, ...) \
    int _goca_ctx = F_DbgCtxEnterf(F_DBG_SEC_GOCA_PARSE, F_DBG_LVL_VERBOSE, \
                                   "[GOCA] IN : %s(" fmt ")", \
                                   __FUNCTION__, ##__VA_ARGS__)

/*!
 * @def GocaCallResult
 * @brief Close the debug context opened by GocaCallEnter.
 * @param [in] fmt  printf-style format for the result.
 * @param [in] ...  Arguments for the format string.
 */
#define GocaCallResult(fmt, ...) \
    F_DbgCtxExitf(_goca_ctx, fmt, ##__VA_ARGS__)


/*!
 * @def GOCA_RETURN_ERROR
 * @brief Logs an error code string and returns the error code.
 *
 * Consolidates the error reporting and returning logic into a single 
 * statement. It stringifies the provided error code macro or enum name 
 * and passes it to GocaCallResult(), then returns the actual error code.
 *
 * @param[in] ec The error code identifier (e.g., GOCA_EC_INVALID_LENGTH).
 *
 * @return The evaluated error code.
 */
#define GOCA_RETURN_ERROR(ec) \
    do { \
        GocaCallResult(#ec); \
        return (ec); \
    } while (0)

/* ======================================================================== */
/*  Small helpers                                                           */
/* ======================================================================== */

/*!
 * @brief Retrieve the error code posted by the last failed Gre* call.
 * A Gre* action function signals failure by returning FALSE and posting
 * the condition through WinSetErrorInfo. The code is read back with
 * WinGetLastError and extracted from the ERRORID by ERRORIDERROR.
 * Parser exception codes are numerically equal to the PMERR_* values,
 * so the result is used directly as a GOCA return code without mapping.
 * PMERR_BASE_ERROR is substituted when the engine reported failure but
 * left no code pending.
 * @param [in] c  GOCA context (hab).
 * @return The posted error code, never GOCA_OK.
 */
static LONG GocaGreError(GPS *c)
{
    ERRORID errid;
    USHORT  usErr;

    errid = WinGetLastError(c->hab);
    usErr = ERRORIDERROR(errid);

    GocaTrace("[GOCA]   GRE failure: PMERR=%04X severity=%u\n",
              (unsigned)usErr, (unsigned)ERRORIDSEV(errid));

    if (usErr == PMERR_OK) {
        usErr = PMERR_BASE_ERROR;
    }
    return (LONG)usErr;
}

/*!
 * @brief GOCA point -> POINTL.
 *
 * Reads two consecutive geometric parameters (x, y) using the
 * context's coordSize and coordEndian.
 *
 * @param [in] c  GOCA context (coordSize, coordEndian).
 * @param [in] p  Pointer to the first byte of the packed point.
 * @return The converted point.
 */
static POINTL PtsToPtl(GPS *c, const BYTE *p)
{
    POINTL pt;
    pt.x = GocaGetCoord(c, p);
    pt.y = GocaGetCoord(c, p + c->coordSize);
    return pt;
}

/*!
 * @def GOCA_MAX_POINTS
 *
 * @def GOCA_MAX_POINTS
 * @brief Maximum point count of a single long-format order.
 * LENGTH is one byte (at most 255). For GOCA_COORD_BYTE the point size
 * is 2 bytes, giving 127 points plus the prepended current position
 * (128 total). For GOCA_COORD_SHORT (4 bytes per point) the maximum is
 * 63 points (64 total). For GOCA_COORD_LONG (8 bytes per point) the
 * maximum is 31 points (32 total).
 */
#define GOCA_MAX_POINTS  (255u / 2u + 1u)

/*!
 * @brief Fill POINTL[] from packed coordinates.
 *
 * Reads nPts consecutive points, each two geometric parameters wide,
 * using the context's coordSize and coordEndian.
 *
 * @param [in]  c      GOCA context (coordSize, coordEndian).
 * @param [in]  pData  Pointer to the first packed point.
 * @param [in]  nPts   Number of points to convert.
 * @param [out] pptl   Destination array of at least nPts elements.
 */
static void FillPtlArray(GPS *c, const BYTE *pData, ULONG nPts, PPOINTL pptl)
{
    ULONG ptSize, i;

    ptSize = c->coordSize << 1;  /* x + y = 2 * coordSize */
    for (i = 0; i < nPts; i++) {
        const BYTE *pPt = pData + i * ptSize;
        pptl[i].x = GocaGetCoord(c, pPt);
        pptl[i].y = GocaGetCoord(c, pPt + c->coordSize);
    }
}

/* ======================================================================== */
/*  Attribute stack                                                         */
/* ======================================================================== */

/*!
 * @brief Reserve the next attribute-stack entry.
 * The entry is zeroed so that unused masks and union members are
 * deterministic.
 * @param [in] c  GOCA context.
 * @return Pointer to the reserved entry, or NULL when the stack is full.
 * @retval NULL  Stack depth limit reached (GOCA_STACK_DEPTH).
 */
static GOCA_STACK_ENTRY *GocaStackPush(GPS *c)
{
    GOCA_STACK_ENTRY *e;

    if (c->uStackDepth >= GOCA_STACK_DEPTH) {
        return NULL;
    }
    e = &c->aStack[c->uStackDepth++];
    memset(e, 0, sizeof(*e));
    return e;
}

/*!
@brief Save primitive attributes before a Push-and-Set order changes them.
Only the primitive types with a non-zero mask are read from the DC.
A shorthand order passes the same attribute mask for every primitive
type it affects, so one Pop restores all of them.
@param [in] c         GOCA context.
@param [in] usLine    LBB_* mask, 0 to skip the line bundle.
@param [in] usChar    CBB_* mask, 0 to skip the character bundle.
@param [in] usMarker  MBB_* mask, 0 to skip the marker bundle.
@param [in] usArea    ABB_* mask, 0 to skip the area bundle.
@param [in] usImage   IBB_* mask, 0 to skip the image bundle.
@return GOCA_OK, or GOCA_EC_STACK_OVERFLOW when the stack is full.
@retval GOCA_OK                 Attributes saved.
@retval GOCA_EC_STACK_OVERFLOW  Stack depth limit reached.
*/
static LONG GocaPushAttr(GPS *c, USHORT usLine, USHORT usChar,
                         USHORT usMarker, USHORT usArea, USHORT usImage)
{
    GOCA_STACK_ENTRY *e;
    LONG lDefs;

    GocaCallEnter("L=%04X C=%04X M=%04X A=%04X I=%04X depth=%u",
                  (unsigned)usLine, (unsigned)usChar, (unsigned)usMarker,
                  (unsigned)usArea, (unsigned)usImage,
                  (unsigned)c->uStackDepth);

    e = GocaStackPush(c);
    if (!e) {
        GOCA_RETURN_ERROR(GOCA_EC_STACK_OVERFLOW);
    }

    e->uchKind  = GOCA_STACK_ATTR;
    e->usLine   = usLine;
    e->usChar   = usChar;
    e->usMarker = usMarker;
    e->usArea   = usArea;
    e->usImage  = usImage;

    if (usLine) {
        lDefs = GreGetAttributes(c->hdc, PRIM_LINE, (ULONG)usLine,
                                 (PBUNDLE)&e->u.bundles.lb);
        e->usLineDefs = (lDefs == GPI_ALTERROR) ? 0 : (USHORT)(lDefs & usLine);
    }
    if (usChar) {
        lDefs = GreGetAttributes(c->hdc, PRIM_CHAR, (ULONG)usChar,
                                 (PBUNDLE)&e->u.bundles.cb);
        e->usCharDefs = (lDefs == GPI_ALTERROR) ? 0 : (USHORT)(lDefs & usChar);
    }
    if (usMarker) {
        lDefs = GreGetAttributes(c->hdc, PRIM_MARKER, (ULONG)usMarker,
                                 (PBUNDLE)&e->u.bundles.mb);
        e->usMarkerDefs = (lDefs == GPI_ALTERROR) ? 0 : (USHORT)(lDefs & usMarker);
    }
    if (usArea) {
        lDefs = GreGetAttributes(c->hdc, PRIM_AREA, (ULONG)usArea,
                                 (PBUNDLE)&e->u.bundles.ab);
        e->usAreaDefs = (lDefs == GPI_ALTERROR) ? 0 : (USHORT)(lDefs & usArea);
    }
    if (usImage) {
        lDefs = GreGetAttributes(c->hdc, PRIM_IMAGE, (ULONG)usImage,
                                 (PBUNDLE)&e->u.bundles.ib);
        e->usImageDefs = (lDefs == GPI_ALTERROR) ? 0 : (USHORT)(lDefs & usImage);
    }

    GocaCallResult("GOCA_OK (depth=%u)", (unsigned)c->uStackDepth);
    return GOCA_OK;
}

/*!
@brief Save the current position before a Push-and-Set order changes it.
@param [in] c  GOCA context.
@return GOCA_OK, or GOCA_EC_STACK_OVERFLOW when the stack is full.
@retval GOCA_OK                 Position saved.
@retval GOCA_EC_STACK_OVERFLOW  Stack depth limit reached.
*/
static LONG GocaPushCurPos(GPS *c)
{
    GOCA_STACK_ENTRY *e;

    GocaCallEnter("depth=%u", (unsigned)c->uStackDepth);

    e = GocaStackPush(c);
    if (!e) {
        GOCA_RETURN_ERROR(GOCA_EC_STACK_OVERFLOW);
    }

    e->uchKind = GOCA_STACK_CURPOS;
    GreGetCurrentPosition(c->hdc, &e->u.ptlCurPos);

    GocaCallResult("GOCA_OK (pos=(%ld,%ld) depth=%u)",
                  (long)e->u.ptlCurPos.x, (long)e->u.ptlCurPos.y,
                  (unsigned)c->uStackDepth);
    return GOCA_OK;
}

/*!
@brief Save the arc parameters before a Push-and-Set order changes them.
Arc parameters are a drawing process control, not a primitive bundle
attribute, but they share the attribute stack.
@param [in] c  GOCA context.
@return GOCA_OK, or GOCA_EC_STACK_OVERFLOW when the stack is full.
@retval GOCA_OK                 Parameters saved.
@retval GOCA_EC_STACK_OVERFLOW  Stack depth limit reached.
*/
static LONG GocaPushArcParams(GPS *c)
{
    GOCA_STACK_ENTRY *e;

    GocaCallEnter("depth=%u", (unsigned)c->uStackDepth);

    e = GocaStackPush(c);
    if (!e) {
        GOCA_RETURN_ERROR(GOCA_EC_STACK_OVERFLOW);
    }

    e->uchKind = GOCA_STACK_ARCPARAMS;
    GreGetArcParameters(c->hdc, &e->u.ap);

    GocaCallResult("GOCA_OK (P=%ld Q=%ld R=%ld S=%ld depth=%u)",
                  (long)e->u.ap.lP, (long)e->u.ap.lQ,
                  (long)e->u.ap.lR, (long)e->u.ap.lS,
                  (unsigned)c->uStackDepth);
    return GOCA_OK;
}

/*!
* @brief Restore one attribute-stack entry (GPOP, X'3F').
* The most recently pushed entry is unstacked and applied to the DC.
* Only the parts recorded by the matching Push are restored. One GPOP
* order restores one entry; a count is expressed by repeating the order.
* A GOCA_STACK_VIEWWINDOW entry restores the viewing limits through
* GreSetViewingLimits.
* @param [in] c  GOCA context.
* @return GOCA_OK, or the error code posted by GreSetViewingLimits.
* @retval GOCA_OK  Entry restored, or the stack was empty.
*/
static LONG GocaPop(GPS *c)
{
    GOCA_STACK_ENTRY *e;
    LONG rc = GOCA_OK;

    GocaCallEnter("depth=%u", (unsigned)c->uStackDepth);

    if (c->uStackDepth == 0) {
        GocaCallResult("GOCA_OK (stack empty)");
        return GOCA_OK;
    }

    e = &c->aStack[--c->uStackDepth];

    switch (e->uchKind) {
    case GOCA_STACK_PICKID:
        c->lPickId = e->u.lPickId;
        break;
    case GOCA_STACK_ATTR:
        if (e->usLine) {
            GreSetAttributes(c->hdc, PRIM_LINE,
                             (ULONG)e->usLineDefs, (ULONG)e->usLine,
                             (PBUNDLE)&e->u.bundles.lb);
        }
        if (e->usChar) {
            GreSetAttributes(c->hdc, PRIM_CHAR,
                             (ULONG)e->usCharDefs, (ULONG)e->usChar,
                             (PBUNDLE)&e->u.bundles.cb);
        }
        if (e->usMarker) {
            GreSetAttributes(c->hdc, PRIM_MARKER,
                             (ULONG)e->usMarkerDefs, (ULONG)e->usMarker,
                             (PBUNDLE)&e->u.bundles.mb);
        }
        if (e->usArea) {
            GreSetAttributes(c->hdc, PRIM_AREA,
                             (ULONG)e->usAreaDefs, (ULONG)e->usArea,
                             (PBUNDLE)&e->u.bundles.ab);
        }
        if (e->usImage) {
            GreSetAttributes(c->hdc, PRIM_IMAGE,
                             (ULONG)e->usImageDefs, (ULONG)e->usImage,
                             (PBUNDLE)&e->u.bundles.ib);
        }
        break;
    case GOCA_STACK_CURPOS:
        GreSetCurrentPosition(c->hdc, &e->u.ptlCurPos);
        break;
    case GOCA_STACK_ARCPARAMS:
        GreSetArcParameters(c->hdc, &e->u.ap);
        break;
    case GOCA_STACK_VIEWWINDOW:
        if (!GreSetViewingLimits(c->hdc, &e->u.rclViewWindow)) {
            rc = GocaGreError(c);
        }
        break;
    case GOCA_STACK_MODELXFORM: {
        XFORM xf;
        xf.fxM11 = e->u.xformModel.fxM11;
        xf.fxM12 = e->u.xformModel.fxM12;
        xf.fxM21 = e->u.xformModel.fxM21;
        xf.fxM22 = e->u.xformModel.fxM22;
        xf.lM41  = e->u.xformModel.lM41;
        xf.lM42  = e->u.xformModel.lM42;
        if (!GreSetModelXform(c->hdc, &xf, SX_OVERWRITE)) {
            rc = GocaGreError(c);
        }
        break;
        }
    }

    GocaCallResult("rc=%ld (kind=%u depth=%u)",
                   (long)rc, (unsigned)e->uchKind, (unsigned)c->uStackDepth);
    return rc;
}

/* ======================================================================== */
/*  Long-order handlers                                                     */
/* ======================================================================== */

/*!
 * @brief GSCP (0x21) Set Current Position. Data: x,y.
 *
 * @param [in] c   GOCA context.
 * @param [in] p   Pointer to the order (code, length, operands).
 * @return GOCA_OK or an exception code.
 * @retval GOCA_OK                Order processed.
 * @retval GOCA_EC_INVALID_LENGTH Declared length not equal to two
 *                                geometric parameters.
 */
static LONG DoGSCP(GPS *c, const BYTE *p)
{
    POINTL pt;

    GocaCallEnter("p=%p", p);

    if (p[1] != 2u * (ULONG)c->coordSize) {
        GOCA_RETURN_ERROR(GOCA_EC_INVALID_LENGTH);
    }
    pt = PtsToPtl(c, p + 2);
    GocaTrace("[GOCA]   GSCP: pos=(%ld,%ld)\n",
              (long)pt.x, (long)pt.y);
    GreSetCurrentPosition(c->hdc, &pt);

    GocaCallResult("GOCA_OK (pos=(%ld,%ld))", (long)pt.x, (long)pt.y);
    return GOCA_OK;
}

/*!
 * @brief GLINE (0xC1) / GCLINE (0x81).
 *
 * GCLINE operands are pointSize * count; the current position is
 * prepended. GLINE operands are a start point followed by further
 * points. Current position ends at the last point.
 *
 * @param [in] c    GOCA context.
 * @param [in] p    Pointer to the order.
 * @param [in] bGiven TRUE for given position.
 * @return GOCA_OK or an exception code.
 * @retval GOCA_OK                Order processed.
 * @retval GOCA_EC_INVALID_LENGTH Operand length inconsistent with point size.
 */
static LONG DoLine(GPS *c, const BYTE *p, BOOL bGiven)
{
    ULONG  len, nPts;
    POINTL aptl[GOCA_MAX_POINTS];
    ULONG  pointSize = 2u * (ULONG)c->coordSize;

    GocaCallEnter("p=%p, bGiven=%d", p, (int)bGiven);

    len = p[1];
    if (len % pointSize) {
        GOCA_RETURN_ERROR(GOCA_EC_INVALID_LENGTH);
    }

    nPts = len / pointSize;
    FillPtlArray(c, p + 2, nPts, aptl);
    if (bGiven) {
        if (nPts == 0) {
            GOCA_RETURN_ERROR(GOCA_EC_INVALID_LENGTH);
        }
        GreSetCurrentPosition(c->hdc, &aptl[0]);
        nPts--;
    }
    GrePolyLine(c->hdc, &aptl[bGiven], (LONG)(nPts));

    GocaCallResult("GOCA_OK");
    return GOCA_OK;
}

/*!
 * @brief GMRK (0xC2) / GCMRK (0x82).
 *
 * Draws one marker at every position of the order. For GMRK the first
 * position is taken from the operands and becomes the current position
 * before drawing; at least one point is required. For GCMRK a marker is
 * drawn at the current position first, then at every operand point; a
 * zero-length order draws a single marker at the current position.
 * The current position ends at the centre of the last marker.
 *
 * @note GrePolyMarker cPoints is the total number of markers to be
 *       drawn; the first one is placed at the current position and the
 *       remaining cPoints-1 are taken from the point array.
 *
 * @param [in] c    GOCA context.
 * @param [in] p    Pointer to the order.
 * @param [in] bGiven TRUE for given position.
 * @return GOCA_OK or an exception code.
 * @retval GOCA_OK                Order processed.
 * @retval GOCA_EC_INVALID_LENGTH Operand length inconsistent with point size,
 *                                or GMRK without points.
 */
static LONG DoMark(GPS *c, const BYTE *p, BOOL bGiven)
{
    ULONG  len, nPts;
    POINTL aptl[GOCA_MAX_POINTS];
    ULONG  pointSize = 2u * (ULONG)c->coordSize;

    GocaCallEnter("p=%p, bGiven=%d", p, (int)bGiven);

    len = p[1];
    if (len % pointSize) {
        GOCA_RETURN_ERROR(GOCA_EC_INVALID_LENGTH);
    }

    nPts = len / pointSize;
    FillPtlArray(c, p + 2, nPts, aptl);
    if (bGiven) {
        if (nPts == 0) {
            GOCA_RETURN_ERROR(GOCA_EC_INVALID_LENGTH);
        }
        GreSetCurrentPosition(c->hdc, &aptl[0]);
        nPts--;
    }
    GrePolyMarker(c->hdc, &aptl[bGiven], (LONG)(nPts+1));

    GocaCallResult("GOCA_OK");
    return GOCA_OK;
}

/*!
 * @brief GRLINE (0xE1) / GCRLINE (0xA1) relative line with SBIN offsets.
 *
 * GCRLINE operands are 2 * count signed byte offsets from the current
 * position. A GCRLINE with zero offsets is a No-Op; the current position
 * is unchanged. GRLINE operands are a start point followed by 2 * count
 * offsets. A GRLINE with only a start point is a Move Type order that
 * sets the current position without drawing. In both non-degenerate
 * cases the current position ends at the final computed endpoint.
 *
 * @param [in] c      GOCA context.
 * @param [in] p      Pointer to the order.
 * @param [in] bGiven TRUE for GRLINE (given position).
 * @return GOCA_OK or an exception code.
 * @retval GOCA_OK                Order processed (No-Op and Move included).
 * @retval GOCA_EC_INVALID_LENGTH Operand length inconsistent with offsets.
 *
 * @see AFP GOCA Reference, "Relative Line (GRLINE, GCRLINE) Orders", p. 127.
 */
static LONG DoRelativeLine(GPS *c, const BYTE *p, BOOL bGiven)
{
    ULONG  len, nPts, i;
    POINTL aptl[GOCA_MAX_POINTS];
    LONG  x, y;
    ULONG  pointSize = 2u * (ULONG)c->coordSize;

    GocaCallEnter("p=%p, bGiven=%d", p, (int)bGiven);

    len = p[1];

    if (bGiven) {
        /* GRLINE: pointSize-byte start point, then 2 * count. */
        if (len < pointSize) {
            GOCA_RETURN_ERROR(GOCA_EC_INVALID_LENGTH);
        }
        FillPtlArray(c, p + 2, 1, aptl);
        GreSetCurrentPosition(c->hdc, &aptl[0]);
        len = len - pointSize;
    }

    /* GCRLINE: length is 2 * count.
       AFPC p. 128: a GCRLINE with zero offsets is a No-Op. */
    if (len & 1) {
        GOCA_RETURN_ERROR(GOCA_EC_INVALID_LENGTH);
    }

    GreGetCurrentPosition(c->hdc, &aptl[0]);
    x=aptl[0].x;
    y=aptl[0].y;

    nPts   = len / 2;

    for (i = 0; i < nPts; i++) {
        CHAR dx = (CHAR)p[2 + bGiven * pointSize + i * 2];
        CHAR dy = (CHAR)p[2 + bGiven * pointSize + i * 2 + 1];
        x = (LONG)(x + dx);
        y = (LONG)(y + dy);
        aptl[i].x = x;
        aptl[i].y = y;
    }

    GocaTrace("[GOCA]   %s: %u pts, end=(%ld,%ld)\n",
              bGiven ? "GRLINE" : "GCRLINE", (unsigned)nPts,
              (long)(nPts > 0 ? aptl[nPts - 1].x : 0),
              (long)(nPts > 0 ? aptl[nPts - 1].y : 0));

    GrePolyLine(c->hdc, aptl, (LONG)nPts);

    GocaCallResult("GOCA_OK (%u pts)", (unsigned)nPts);
    return GOCA_OK;
}

/*!
 * @brief GCHST (0xC3) / GCCHST (0x83).
 *
 * GCHST draws the string starting at the given position and sets the
 * current position to that position (even when the string is empty).
 * GCCHST draws the string starting at the current position; the current
 * position is unchanged. An empty GCCHST is a No-Op.
 *
 * @param [in] c      GOCA context.
 * @param [in] p      Pointer to the order.
 * @param [in] bGiven TRUE for GCHST (string at given position).
 * @return GOCA_OK or an exception code.
 * @retval GOCA_OK                Order processed (empty string included).
 * @retval GOCA_EC_INVALID_LENGTH Operand shorter than one point.
 *
 * @see AFP GOCA Reference, "Character String (GCHST, GCCHST) Orders", p. 92.
 * @see EDM2, "GreCharStringPos".
 */
static LONG DoCharString(GPS *c, const BYTE *p, BOOL bGiven)
{
    ULONG       len, cch;
    POINTL      ptStart ={0, 0};
    const BYTE *pStr;
    ULONG       pointSize = 2u * (ULONG)c->coordSize;
    ULONG       fl;

    GocaCallEnter("p=%p, bGiven=%d", p, (int)bGiven);

    len = p[1];

    fl = CHS_LEAVEPOS;

    if (bGiven) {
        /* GCHST: pointSize-byte point, then string. */
        if (len < pointSize) {
            GOCA_RETURN_ERROR(GOCA_EC_INVALID_LENGTH);
        }
        ptStart = PtsToPtl(c, p + 2);
        fl |= CHS_START_XY;
        pStr    = p + 2 + pointSize;
        cch     = len - pointSize;
        /* AFPC p. 93: CP is set to (XPOS,YPOS) even when cch==0. */
        GreSetCurrentPosition(c->hdc, &ptStart);
    } else {
        /* GCCHST: no explicit point, string at current pos. */
        pStr    = p + 2;
        cch     = len;
    }

    GocaTrace("[GOCA]   %s: %u chars\n",
              bGiven ? "GCHST" : "GCCHST", (unsigned)cch);


    GreCharStringPos(c->hdc, &ptStart, (PRECTL)NULL, fl, (LONG)cch,
                     (PCH)pStr, (PLONG)NULL, (PCSP_INFO)NULL);

    GocaCallResult("GOCA_OK");
    return GOCA_OK;
}

/*!
 * @brief GCHSTM (0xF1) / GCCHSTM (0xB1) Character String Move.
 *
 * Layout per os2tk45 pmgpi and pmord.h:
 *   GCHSTM:  (len, P0, CP)
 *   GCCHSTM: (len, CP)
 * P0 is a GPOINT, two geometric parameters wide, read with coordSize
 * and coordEndian, and is present only in GCHSTM. CP is a GSTR, the
 * code points of the string, one byte per point in the current
 * character set encoding. LEN is pointSize + cch for GCHSTM and cch
 * for GCCHSTM; the pmord.h limits GCHSTM_SMC 251 and GCHSTM_LMC 247
 * correspond to pointSize 4 and 8.
 *
 * Unlike GCHST and GCCHST, which leave the current position at the
 * start of the string or unchanged, the Move forms advance the current
 * position to the end of the string. This is expressed by omitting
 * CHS_LEAVEPOS from the GreCharStringPos flags: GCCHSTE_MOVEPOS is
 * B'0' and GCCHSTE_LEAVEPOS is 0x10, so the absence of the bit selects
 * the advancing behaviour. GCHSTM additionally passes CHS_START_XY so
 * that the string is placed at P0.
 *
 * @param [in] c      GOCA context.
 * @param [in] p      Pointer to the order.
 * @param [in] bGiven TRUE for GCHSTM (string at given position).
 * @return GOCA_OK or an exception code.
 * @retval GOCA_OK                Order processed.
 * @retval GOCA_EC_INVALID_LENGTH GCHSTM operand shorter than one point.
 * @see os2tk45 pmgpi, "Character String Move at Given Position (GCHSTM) Order".
 * @see EDM2, "GreCharStringPos".
 */
static LONG DoCharStringMove(GPS *c, const BYTE *p, BOOL bGiven)
{
    ULONG       len, cch;
    POINTL      ptStart = {0, 0};
    const BYTE *pStr;
    ULONG       pointSize = 2u * (ULONG)c->coordSize;
    ULONG       fl;

    GocaCallEnter("p=%p, bGiven=%d", p, (int)bGiven);

    len = p[1];

    /* MOVEPOS: CHS_LEAVEPOS is not set, so the current position
       advances to the end of the string. */
    fl = 0;

    if (bGiven) {
        /* GCHSTM: pointSize-byte point, then the code points. */
        if (len < pointSize) {
            GOCA_RETURN_ERROR(GOCA_EC_INVALID_LENGTH);
        }
        ptStart = PtsToPtl(c, p + 2);
        fl |= CHS_START_XY;
        pStr = p + 2 + pointSize;
        cch  = len - pointSize;
    } else {
        /* GCCHSTM: no explicit point, string at the current position. */
        pStr = p + 2;
        cch  = len;
    }

    GocaTrace("[GOCA]   %s: %u chars at (%ld,%ld) movepos\n",
              bGiven ? "GCHSTM" : "GCCHSTM", (unsigned)cch,
              (long)ptStart.x, (long)ptStart.y);

    GreCharStringPos(c->hdc, &ptStart, (PRECTL)NULL, fl, (LONG)cch,
                     (PCH)pStr, (PLONG)NULL, (PCSP_INFO)NULL);

    GocaCallResult("GOCA_OK");
    return GOCA_OK;
}

/*!
 * @brief GBOX (0xC0) / GCBOX (0x80).
 *
 * GBOX specifies both corners; GCBOX specifies the diagonally opposite
 * corner, the first corner being the current position. Optional
 * HAXIS/VAXIS follow the corners; VAXIS may be omitted, in which case
 * it is taken equal to HAXIS. The flags select boundary and interior
 * drawing.
 *
 * In AFP GOCA the 2-byte field at offsets 2-3 is reserved with the only
 * valid value X'2000'; its high byte (X'20') coincides with
 * GCBOX_BOUNDARY, so an AFP box always strokes the boundary and is never
 * filled. GCBOX_FILL is a full GOCA.
 *
 * @param [in] c      GOCA context.
 * @param [in] p      Pointer to the order.
 * @param [in] bGiven TRUE for GBOX (both corners given).
 * @return GOCA_OK or an exception code.
 * @retval GOCA_OK                Order processed.
 * @retval GOCA_EC_INVALID_LENGTH Operand length outside the valid set.
 */
static LONG DoBox(GPS *c, const BYTE *p, BOOL bGiven)
{
    ULONG     len, off, rem;
    UCHAR     fbFlags;
    BOOL      bBoundary, bFill;
    LONG      hAxis = 0, vAxis = 0;
    BOXPARAMS bp;
    POINTL    ptFirst;
    ULONG     pointSize = 2u * (ULONG)c->coordSize;

    GocaCallEnter("p=%p, bGiven=%d", p, (int)bGiven);

    len = p[1];

    /* Exact length set: FLAGS+RES, the corners, then zero, one or two
       axis parameters. GBOX carries two corners, GCBOX one. */
    off = 2u + (bGiven ? 2u : 1u) * pointSize;
    if (len < off) {
        GOCA_RETURN_ERROR(GOCA_EC_INVALID_LENGTH);
    }
    rem = len - off;
    if (rem != 0 && rem != (ULONG)c->coordSize &&
        rem != 2u * (ULONG)c->coordSize) {
        GOCA_RETURN_ERROR(GOCA_EC_INVALID_LENGTH);
    }

    fbFlags = p[2];
    off = 4;

    if (bGiven) {
        /* GBOX: first corner from the stream. */
        ptFirst = PtsToPtl(c, p + off);
        GreSetCurrentPosition(c->hdc, &ptFirst);
        off += pointSize;
        GocaTrace("[GOCA]   (%ld,%ld)\n", (long)ptFirst.x, (long)ptFirst.y);
    }

    /* Diagonally opposite corner. */
    bp.ptl.x = GocaGetCoord(c, p + off);
    bp.ptl.y = GocaGetCoord(c, p + off + c->coordSize);
    off += pointSize;

    /* Optional HAXIS / VAXIS; omitted VAXIS means VAXIS = HAXIS. */
    if (rem >= (ULONG)c->coordSize) {
        hAxis = GocaGetCoord(c, p + off);
        if (rem >= 2u * (ULONG)c->coordSize) {
            vAxis = GocaGetCoord(c, p + off + c->coordSize);
        } else {
            vAxis = hAxis;
        }
    }
    bp.sizl.cx = hAxis;
    bp.sizl.cy = vAxis;

    bFill     = (fbFlags & GCBOX_FILL)     != 0;
    bBoundary = (fbFlags & GCBOX_BOUNDARY) != 0;

    GocaTrace("[GOCA]   %s: (%ld,%ld) fill=%d bound=%d ax=(%ld,%ld)\n",
              bGiven ? "GBOX" : "GCBOX",
              (long)bp.ptl.x, (long)bp.ptl.y,
              bFill, bBoundary, (long)hAxis, (long)vAxis);

    if      (bBoundary && bFill) GreBoxBoth    (c->hdc, &bp);
    else if (bBoundary)          GreBoxBoundary(c->hdc, &bp);
    else if (bFill)              GreBoxInterior(c->hdc, &bp);

    GocaCallResult("GOCA_OK");
    return GOCA_OK;
}

/*!
 * @brief GPARC (0xE3) / GCPARC (0xA3).
 *
 * Layout (GCPARC): centre x,y, multiplier (FIXED88 or FIXED),
 *          start angle 32-bit, sweep angle 32-bit.
 *
 * GPARC additionally has a start point at the front.
 * Per pmord.h:
 *   SHORT variant: ORDERS_GCPARC  - FIXED88 multiplier (2 bytes)
 *   LONG  variant: ORDERL_GCPARC  - FIXED   multiplier (4 bytes)
 *   Angles are always LONG (4 bytes) in both variants.
 *   Multiplier and angles follow coordEndian.
 *
 * @param [in] c      GOCA context.
 * @param [in] p      Pointer to the order.
 * @param [in] bGiven TRUE for GPARC (start point at given position).
 * @return GOCA_OK or an exception code.
 * @retval GOCA_OK                Order processed.
 * @retval GOCA_EC_INVALID_LENGTH Operand length incorrect.
 * @retval GOCA_EC_PARC_NEGATIVE_START  Negative START angle.
 * @retval GOCA_EC_PARC_NEGATIVE_SWEEP  Negative SWEEP angle.
 */
static LONG DoPartialArc(GPS *c, const BYTE *p, BOOL bGiven)
{
    ULONG       len, off, multSize, expectedLen;
    const BYTE *q;
    POINTL      ptCenter;
    FIXED       fxMult, fxStart, fxSweep;
    LONG        rawStart, rawSweep;
    ULONG       pointSize = 2u * (ULONG)c->coordSize;

    GocaCallEnter("p=%p, bGiven=%d", p, (int)bGiven);

    len = p[1];
    q   = p + 2;
    off = 0;
    multSize = (c->coordSize == GOCA_COORD_LONG) ? 4u : 2u;

    /* Exact length check */
    expectedLen = (bGiven ? 2u * pointSize : pointSize) + multSize + 8u;
    if (len != expectedLen) {
        GOCA_RETURN_ERROR(GOCA_EC_INVALID_LENGTH);
    }

    if (bGiven) {
        /* GPARC: read start point, set current position to draw line from it */
        POINTL ptStart;
        ptStart = PtsToPtl(c, q);
        off += pointSize;
        GreSetCurrentPosition(c->hdc, &ptStart);
    }

    ptCenter = PtsToPtl(c, q + off);
    off += pointSize;

    fxMult = GocaGetMult(c, q + off);
    off += multSize;

    /* Angles: always 32-bit signed, coordEndian */
    if (c->coordEndian == GOCA_ENDIAN_LE) {
        rawStart = (LONG)(((ULONG)q[off+3] << 24) | ((ULONG)q[off+2] << 16) |
                          ((ULONG)q[off+1] << 8)  |  (ULONG)q[off]);
        rawSweep = (LONG)(((ULONG)q[off+7] << 24) | ((ULONG)q[off+6] << 16) |
                          ((ULONG)q[off+5] << 8)  |  (ULONG)q[off+4]);
    } else {
        rawStart = (LONG)GocaGetU32(q + off);
        rawSweep = (LONG)GocaGetU32(q + off + 4);
    }

    /* AFPC p. 120: negative angles are drawing process checks */
    if (rawStart < 0) {
        GOCA_RETURN_ERROR(GOCA_EC_PARC_NEGATIVE_START);
    }
    if (rawSweep < 0) {
        GOCA_RETURN_ERROR(GOCA_EC_PARC_NEGATIVE_SWEEP);
    }

    fxStart = (FIXED)rawStart;
    fxSweep = (FIXED)rawSweep;

    GocaTrace("[GOCA]   %s: c=(%ld,%ld) mult=%08lX start=%08lX sweep=%08lX\n",
              bGiven ? "GPARC" : "GCPARC",
              (long)ptCenter.x, (long)ptCenter.y,
              (unsigned long)(ULONG)fxMult,
              (unsigned long)fxStart, (unsigned long)fxSweep);

    GrePartialArc(c->hdc, &ptCenter, fxMult, fxStart, fxSweep);

    GocaCallResult("GOCA_OK");
    return GOCA_OK;
}

/*!
 * @brief GFARC (0xC7) / GCFARC (0x87).
 * Data layout:
 * GCFARC: multiplier (FIXED88 or FIXED depending on coordSize)
 * GFARC:  centre x,y, then multiplier
 *
 * Multiplier size is 2 bytes for BYTE/SHORT, 4 bytes for LONG.
 * Full Arc is a line primitive; only the boundary is stroked.
 *
 * @param [in] c      GOCA context.
 * @param [in] p      Pointer to the order.
 * @param [in] bGiven TRUE for GFARC (centre at given position).
 * @return GOCA_OK or an exception code.
 * @retval GOCA_OK                Order processed.
 * @retval GOCA_EC_INVALID_LENGTH Operand length incorrect.
 */
static LONG DoFullArc(GPS *c, const BYTE *p, BOOL bGiven)
{
    ULONG       len, off;
    const BYTE *q;
    FIXED       fxMult;
    ULONG       pointSize = 2u * (ULONG)c->coordSize;
    ULONG       multSize  = (c->coordSize == GOCA_COORD_LONG) ? 4u : 2u;

    GocaCallEnter("p=%p, bGiven=%d", p, (int)bGiven);

    len = p[1];
    q   = p + 2;
    off = 0;

    if (bGiven) {
        POINTL ptCenter;
        if (len != pointSize + multSize) {
            GOCA_RETURN_ERROR(GOCA_EC_INVALID_LENGTH);
        }
        ptCenter = PtsToPtl(c, q);
        off += pointSize;
        GreSetCurrentPosition(c->hdc, &ptCenter);
        GocaTrace("[GOCA]   GFARC: center=(%ld,%ld)", (long)ptCenter.x, (long)ptCenter.y);
    } else {
        if (len != multSize) {
            GOCA_RETURN_ERROR(GOCA_EC_INVALID_LENGTH);
        }
        GocaTrace("[GOCA]   GCFARC: center=current");
    }

    fxMult = GocaGetMult(c, q + off);
    GocaTrace(" mult=%08lX\n", (unsigned long)(ULONG)fxMult);

    /* Full Arc is a line primitive (curved line), stroke boundary only */
    GreFullArcBoundary(c->hdc, fxMult);

    GocaCallResult("GOCA_OK");
    return GOCA_OK;
}

/*!
 * @brief GBEZ (0xE5) / GCBEZ (0xA5).
 *
 * Cubic Bezier curves. GBEZ operands are a start point followed by
 * 3 * m points; the start point becomes the current position, and a
 * GBEZ carrying only that point is a Move Type order. GCBEZ operands
 * are 3 * m points, the start point being the current position; a
 * GCBEZ with no operand points is a No-Op. Each curve consumes three
 * operand points (two control points and an end point), so the total
 * point count including the start is 3m+1. The current position ends
 * at the end point of the last curve.
 *
 * GrePolySpline takes the start point from the current position, so
 * the array holds only the control and end points and cPoints is 3m.
 *
 * @param [in] c      GOCA context.
 * @param [in] p      Pointer to the order.
 * @param [in] bGiven TRUE for GBEZ (start point given).
 * @return GOCA_OK or an exception code.
 * @retval GOCA_OK                Order processed (No-Op and Move included).
 * @retval GOCA_EC_INVALID_LENGTH Operand length not a whole number of
 *                                points, or not a multiple of three
 *                                points per curve, or GBEZ without a
 *                                start point.
 *
 * @see AFP GOCA Reference, "Cubic Bezier Curve (GCBEZ, GCCBEZ) Orders", p. 96.
 * @see EDM2, "GrePolySpline".
 */
static LONG DoBezier(GPS *c, const BYTE *p, BOOL bGiven)
{
    ULONG  len, nPts;
    POINTL aptl[GOCA_MAX_POINTS];
    ULONG  pointSize = 2u * (ULONG)c->coordSize;

    GocaCallEnter("p=%p, bGiven=%d", p, (int)bGiven);

    len = p[1];

    if (bGiven) {
        /* GBEZ: pointSize-byte start point, then 3 * m points. */
        if (len < pointSize) {
            GOCA_RETURN_ERROR(GOCA_EC_INVALID_LENGTH);
        }
        FillPtlArray(c, p + 2, 1, aptl);
        GreSetCurrentPosition(c->hdc, &aptl[0]);
        len = len - pointSize;
    }

    /* AFPC p. 98: the point count including the start point must be
       3m+1, so the operand point count must be a multiple of three.
       A zero count is a No-Op (GCBEZ) or a Move (GBEZ). */
    if (len % pointSize) {
        GOCA_RETURN_ERROR(GOCA_EC_INVALID_LENGTH);
    }
    nPts = len / pointSize;
    if (nPts % 3u) {
        GOCA_RETURN_ERROR(GOCA_EC_INVALID_LENGTH);
    }

    FillPtlArray(c, p + 2 + (bGiven ? pointSize : 0u), nPts, aptl);

    GocaTrace("[GOCA]   %s: %u pts, end=(%ld,%ld)\n",
              bGiven ? "GBEZ" : "GCBEZ", (unsigned)nPts,
              (long)(nPts > 0 ? aptl[nPts - 1].x : 0),
              (long)(nPts > 0 ? aptl[nPts - 1].y : 0));

    GrePolySpline(c->hdc, aptl, (LONG)nPts);

    GocaCallResult("GOCA_OK (%u pts)", (unsigned)nPts);
    return GOCA_OK;
}

/*!
 * @brief GFLT (0xC5) / GCFLT (0x85).
 *
 * Fillet: a curve tangential to a series of connected straight lines.
 * GFLT operands are a start point followed by the line end points; the
 * start point becomes the current position, and a GFLT carrying only
 * that point is a Move Type order. GCFLT operands are the line end
 * points, the start point being the current position; a GCFLT with no
 * operand points is a No-Op. A single end point yields a straight line.
 * The current position ends at the last point of the series.
 *
 * GrePolyFillet takes the first line start from the current position,
 * so the array holds only the line end points.
 *
 * @param [in] c      GOCA context.
 * @param [in] p      Pointer to the order.
 * @param [in] bGiven TRUE for GFLT (start point given).
 * @return GOCA_OK or an exception code.
 * @retval GOCA_OK                Order processed (No-Op and Move included).
 * @retval GOCA_EC_INVALID_LENGTH Operand length not a whole number of
 *                                points, or GFLT without a start point.
 *
 * @see AFP GOCA Reference, "Fillet (GFLT, GCFLT) Orders", p. 105.
 * @see EDM2, "GrePolyFillet".
 */
static LONG DoFillet(GPS *c, const BYTE *p, BOOL bGiven)
{
    ULONG  len, nPts;
    POINTL aptl[GOCA_MAX_POINTS];
    ULONG  pointSize = 2u * (ULONG)c->coordSize;

    GocaCallEnter("p=%p, bGiven=%d", p, (int)bGiven);

    len = p[1];

    if (bGiven) {
        /* GFLT: pointSize-byte start point, then the line end points. */
        if (len < pointSize) {
            GOCA_RETURN_ERROR(GOCA_EC_INVALID_LENGTH);
        }
        FillPtlArray(c, p + 2, 1, aptl);
        GreSetCurrentPosition(c->hdc, &aptl[0]);
        len = len - pointSize;
    }

    /* AFPC p. 106: a GFLT with only an initial position moves the current
       position; a GCFLT with only the current position is a No-Op. */
    if (len % pointSize) {
        GOCA_RETURN_ERROR(GOCA_EC_INVALID_LENGTH);
    }
    nPts = len / pointSize;

    FillPtlArray(c, p + 2 + (bGiven ? pointSize : 0u), nPts, aptl);

    GocaTrace("[GOCA]   %s: %u pts, end=(%ld,%ld)\n",
              bGiven ? "GFLT" : "GCFLT", (unsigned)nPts,
              (long)(nPts > 0 ? aptl[nPts - 1].x : 0),
              (long)(nPts > 0 ? aptl[nPts - 1].y : 0));

    GrePolyFillet(c->hdc, aptl, (LONG)nPts);

    GocaCallResult("GOCA_OK (%u pts)", (unsigned)nPts);
    return GOCA_OK;
}

/*!
 * @brief GARC (0xC6) / GCARC (0x86) Arc through three points.
 *
 * Layout per os2tk45 pmgpi and pmord.h (ORDERS_GARC / ORDERL_GARC,
 * ORDERS_GCARC / ORDERL_GCARC):
 *   GARC:  (len, P0, P1, P2)
 *   GCARC: (len, P1, P2)
 * P0 is the start point and is present only in GARC; P1 is the
 * intermediate point; P2 is the end point. Each point is a GPOINT,
 * two geometric parameters wide, read with coordSize and coordEndian.
 * LEN is exactly 3 * pointSize for GARC and 2 * pointSize for GCARC:
 * the order carries a single arc and does not repeat.
 *
 * GreArc takes the start point from the current position and the array
 * holds only the intermediate and end points, so GARC sets the current
 * position to P0 before the call. On completion the current position is
 * the end point. When the intermediate point coincides with the start
 * or the end point the engine draws a straight line from the start to
 * the end point.
 *
 * GreArc returns GPI_OK, GPI_HITS on a correlation hit, or GPI_ERROR;
 * only GPI_ERROR is a failure. Inside an area or a path the engine posts
 * PMERR_INV_NESTED_FIGURES when the arc continues a figure closed by
 * GreBox* or GreFullArc*.
 *
 * @param [in] c      GOCA context.
 * @param [in] p      Pointer to the order.
 * @param [in] bGiven TRUE for GARC (start point given).
 * @return GOCA_OK or an exception code.
 * @retval GOCA_OK                Order processed.
 * @retval GOCA_EC_INVALID_LENGTH Operand length not equal to the point count.
 * @see os2tk45 pmgpi, "Arc at a Given Position (GARC) Order".
 * @see EDM2, "GreArc".
 */
static LONG DoArc(GPS *c, const BYTE *p, BOOL bGiven)
{
    ULONG  len, off;
    POINTL aptl[2];
    LONG   lRc;
    ULONG  pointSize = 2u * (ULONG)c->coordSize;

    GocaCallEnter("p=%p, bGiven=%d", p, (int)bGiven);

    len = p[1];
    if (len != (bGiven ? 3u : 2u) * pointSize) {
        GOCA_RETURN_ERROR(GOCA_EC_INVALID_LENGTH);
    }

    off = 2;
    if (bGiven) {
        /* GARC: P0 from the stream becomes the arc start point */
        POINTL ptStart = PtsToPtl(c, p + off);
        off += pointSize;
        GreSetCurrentPosition(c->hdc, &ptStart);
    }

    /* P1 (intermediate) and P2 (end) */
    FillPtlArray(c, p + off, 2u, aptl);

    GocaTrace("[GOCA]   %s: mid=(%ld,%ld) end=(%ld,%ld)\n",
              bGiven ? "GARC" : "GCARC",
              (long)aptl[0].x, (long)aptl[0].y,
              (long)aptl[1].x, (long)aptl[1].y);

    lRc = GreArc(c->hdc, aptl);
    if (lRc == GPI_ERROR) {
        GOCA_RETURN_ERROR(GocaGreError(c));
    }

    GocaCallResult("GOCA_OK (gre_rc=%ld)", (long)lRc);
    return GOCA_OK;
}

/*!
 * @brief GSFLT (0xE4) / GCSFLT (0xA4) Sharp Fillet.
 *
 * Layout per os2tk45 pmgpi and pmord.h (ORDERS_GCSFLT / ORDERL_GCSFLT):
 *   GSFLT:  (len, P0, P1, P2, ... PN-1, PN, S1, S2, ... SN/2)
 *   GCSFLT: (len, P1, P2, ... PN-1, PN, S1, S2, ... SN/2)
 * P0 is the start point of the first curve and is present only in GSFLT.
 * The remaining points come in pairs: a control point followed by an
 * end point, one pair per fillet. The sharpness values follow all the
 * points, one per fillet, so their count is half the operand point count.
 *
 * Points are GPOINT, two geometric parameters wide, read with coordSize
 * and coordEndian. Sharpness is GROF: a FIXED quantity, four bytes wide
 * in both the SHORT and the LONG variant, following coordEndian; the
 * high-order word holds the integer part and the low-order word the
 * fractional part, so 0x00010000 is a sharpness of one.
 *
 * One fillet occupies 2 * pointSize + 4 bytes of operand, so the operand
 * length after the optional start point must be a whole multiple of that
 * value. LEN is pointSize + nCurves * (2 * pointSize + 4) for GSFLT and
 * nCurves * (2 * pointSize + 4) for GCSFLT.
 *
 * GrePolyFilletSharp takes the start of the first fillet from the current
 * position, so GSFLT sets the current position to P0 before the call.
 * cPoints is the number of coordinate pairs, not the number of fillets,
 * and the sharpness array carries one element per fillet. The end point
 * of each fillet becomes the start of the next; on completion the current
 * position is the end point of the last fillet. A zero cPoints returns
 * success, which covers the GCSFLT No-Op and the GSFLT Move Type form.
 *
 * @param [in] c      GOCA context.
 * @param [in] p      Pointer to the order.
 * @param [in] bGiven TRUE for GSFLT (start point given).
 * @return GOCA_OK or an exception code.
 * @retval GOCA_OK                Order processed (No-Op and Move included).
 * @retval GOCA_EC_INVALID_LENGTH Operand length not a whole number of fillets,
 *                                or GSFLT without a start point.
 * @see os2tk45 pmgpi, "Sharp Fillet at Given Position (GSFLT) Order".
 * @see EDM2, "GrePolyFilletSharp".
 */
static LONG DoSharpFillet(GPS *c, const BYTE *p, BOOL bGiven)
{
    ULONG      len, rem, off, nCurves, nPts, i, curveSize;
    POINTL     aptl[GOCA_MAX_POINTS];
    FIXED      afxSharp[GOCA_MAX_POINTS / 2];
    const BYTE *pSharp;
    LONG       lRc;
    ULONG      pointSize = 2u * (ULONG)c->coordSize;

    GocaCallEnter("p=%p, bGiven=%d", p, (int)bGiven);

    len = p[1];
    off = 2;
    rem = len;

    if (bGiven) {
        /* GSFLT: pointSize-byte start point, then the fillet operands. */
        if (len < pointSize) {
            GOCA_RETURN_ERROR(GOCA_EC_INVALID_LENGTH);
        }
        {
            POINTL ptStart = PtsToPtl(c, p + off);
            GreSetCurrentPosition(c->hdc, &ptStart);
        }
        off += pointSize;
        rem -= pointSize;
    }

    /* Each fillet costs two points plus one 4-byte sharpness value */
    curveSize = 2u * pointSize + 4u;
    if (rem % curveSize) {
        GOCA_RETURN_ERROR(GOCA_EC_INVALID_LENGTH);
    }
    nCurves = rem / curveSize;
    nPts    = 2u * nCurves;

    /* All points precede all sharpness values */
    FillPtlArray(c, p + off, nPts, aptl);
    pSharp = p + off + nPts * pointSize;

    for (i = 0; i < nCurves; i++) {
        const BYTE *q = pSharp + i * 4u;
        if (c->coordEndian == GOCA_ENDIAN_LE) {
            afxSharp[i] = (FIXED)(((ULONG)q[3] << 24) | ((ULONG)q[2] << 16) |
                                  ((ULONG)q[1] <<  8) |  (ULONG)q[0]);
        } else {
            afxSharp[i] = (FIXED)GocaGetU32(q);
        }
    }

    GocaTrace("[GOCA]   %s: %u fillets, end=(%ld,%ld)\n",
              bGiven ? "GSFLT" : "GCSFLT", (unsigned)nCurves,
              (long)(nPts > 0 ? aptl[nPts - 1].x : 0),
              (long)(nPts > 0 ? aptl[nPts - 1].y : 0));

    lRc = GrePolyFilletSharp(c->hdc, aptl, (LONG)nPts, afxSharp);
    if (lRc == GPI_ERROR) {
        GOCA_RETURN_ERROR(GocaGreError(c));
    }

    GocaCallResult("GOCA_OK (%u fillets, gre_rc=%ld)",
                   (unsigned)nCurves, (long)lRc);
    return GOCA_OK;
}

/*!
 * @brief GSAP (0x22) / GPSAP (0x62) - Set Arc Parameters. Data: P,Q,R,S.
 *
 * Four geometric parameters, each coordSize wide, coordEndian order.
 *
 * @param [in] c   GOCA context.
 * @param [in] p   Pointer to the order.
 * @param [in] cb  Bytes available from p to the end of the stream.
 * @return GOCA_OK or an exception code.
 * @retval GOCA_OK                Order processed.
 * @retval GOCA_EC_INVALID_LENGTH Operand length not equal to four
 *                                geometric parameters.
 */
static LONG DoSetArcParams(GPS *c, const BYTE *p, ULONG cb)
{
    ARCPARAMS ap;
    ULONG     paramSize = (ULONG)c->coordSize;

    GocaCallEnter("p=%p, cb=%u", p, (unsigned)cb);

    if (p[1] != 4u * paramSize) {
        GOCA_RETURN_ERROR(GOCA_EC_INVALID_LENGTH);
    }

    /* P,Q,R,S: geometric parameters, coordSize + coordEndian */
    ap.lP = GocaGetCoord(c, p + 2);
    ap.lQ = GocaGetCoord(c, p + 2 + paramSize);
    ap.lR = GocaGetCoord(c, p + 2 + 2u * paramSize);
    ap.lS = GocaGetCoord(c, p + 2 + 3u * paramSize);

    GocaTrace("[GOCA]   GSAP: P=%ld Q=%ld R=%ld S=%ld\n",
              (long)ap.lP, (long)ap.lQ, (long)ap.lR, (long)ap.lS);
    GreSetArcParameters(c->hdc, &ap);

    GocaCallResult("GOCA_OK");
    return GOCA_OK;
}

/*!
 * @brief GSCC (0x33) / GPSCC (0x03) Set Character Cell.
 *
 * Layout per 64F0277 Vol.2: (len, cellx, celly, [cellxf, cellyf], [flags, res]).
 * cellx/celly: GROSOL; cellxf/cellyf: GUSHORT, optional (1 byte, 1/256,
 * in GDDM 1-byte format); flags/res optional, res required with flags.
 * Reserved flag bits and the res byte must be zero: these fields are a
 * full GOCA (pmord.h ORDERS_GSCC / ORDERL_GSCC) and are absent
 * from the AFP GOCA syntax of this order.
 * flags.setzero (0x80, GSCC_ZEROZERO):
 *   0 - a cell size of zero sets drawing default;
 *   1 - a cell size of zero sets to zero.
 * The drawing default is selected by placing CBB_BOX in both
 * flDefsMask and flAttrsMask; the bundle field is then not read by the
 * engine.
 *
 * @param [in] c   GOCA context.
 * @param [in] p   Pointer to the order.
 * @return GOCA_OK or an exception code.
 * @retval GOCA_OK                   Order processed and CBB_BOX applied.
 * @retval GOCA_EC_INVALID_LENGTH    Operand too short or trailing bytes present.
 * @retval GOCA_EC_RESERVED_NOT_ZERO Reserved flag bits or res byte non-zero.
 */
static LONG DoSetCharCell(GPS *c, const BYTE *p)
{
    LONG   cxInt, cyInt;
    USHORT cxFrac = 0, cyFrac = 0;
    UCHAR  fbFlags = 0, uchRes = 0;
    ULONG  intSize  = (ULONG)c->coordSize;
    ULONG  fracSize = (c->coordSize == GOCA_COORD_BYTE) ? 1u : 2u;
    ULONG  dataLen, rem, off;
    BOOL   bZero;
    CHARBUNDLE bun;
    ULONG  flDefs = 0UL;
    ULONG  flAttrs = CBB_BOX;

    GocaCallEnter("p=%p", p);

    dataLen = p[1];
    off = 2;
    rem = dataLen;
    if (rem < 2u * intSize) {
        GOCA_RETURN_ERROR(GOCA_EC_INVALID_LENGTH);
    }
    cxInt = GocaGetCoord(c, p + off); off += intSize; rem -= intSize;
    cyInt = GocaGetCoord(c, p + off); off += intSize; rem -= intSize;

    /* Optional cellxf/cellyf, coordEndian */
    if (rem >= 2u * fracSize) {
        if (fracSize == 1u) {
            /* GDDM 1-byte format: multiples of 1/256 -> normalize to 1/65536 */
            cxFrac = (USHORT)((USHORT)p[off] << 8); off += 1u;
            cyFrac = (USHORT)((USHORT)p[off] << 8); off += 1u;
        } else if (c->coordEndian == GOCA_ENDIAN_LE) {
            cxFrac = (USHORT)(((USHORT)p[off+1] << 8) | p[off]); off += 2u;
            cyFrac = (USHORT)(((USHORT)p[off+1] << 8) | p[off]); off += 2u;
        } else {
            cxFrac = GocaGetU16(p + off); off += 2u;
            cyFrac = GocaGetU16(p + off); off += 2u;
        }
        rem -= 2u * fracSize;
    }

    /* Optional flags + res; res must follow flags */
    if (rem >= 2u) {
        fbFlags = p[off]; off += 1u;
        uchRes  = p[off]; off += 1u;
        rem -= 2u;
        if ((fbFlags & (UCHAR)~(UCHAR)GSCC_ZEROZERO) != 0 || uchRes != 0) {
            GOCA_RETURN_ERROR(GOCA_EC_RESERVED_NOT_ZERO);
        }
    }
    if (rem != 0) {
        GOCA_RETURN_ERROR(GOCA_EC_INVALID_LENGTH);
    }

    bZero = (cxInt == 0 && cyInt == 0 && cxFrac == 0 && cyFrac == 0);
    if (bZero && !(fbFlags & GSCC_ZEROZERO)) {
        /* setzero=0: a cell size of zero sets drawing default.
         * Bit must be in both masks; the engine substitutes the value. */
        flDefs = CBB_BOX;
    } else {
        /* setzero=1: a cell size of zero sets to zero;
         * non-zero cell: value as specified. */
        bun.sizfxCell.cx = MAKEFIXED(cxInt, cxFrac);
        bun.sizfxCell.cy = MAKEFIXED(cyInt, cyFrac);
    }

    GocaTrace("[GOCA]   GSCC: cell=(%ld.%04X,%ld.%04X) setzero=%u flDefs=%04X\n",
              (long)cxInt, (unsigned)cxFrac, (long)cyInt, (unsigned)cyFrac,
              (unsigned)((fbFlags & GSCC_ZEROZERO) != 0),
              (unsigned)flDefs);
    GreSetAttributes(c->hdc, PRIM_CHAR, flDefs, flAttrs, (PBUNDLE)&bun);

    GocaCallResult("GOCA_OK");
    return GOCA_OK;
}

/*!
 * @brief GSMC (0x37) / GPSMC (0x77) Set Marker Cell.
 *
 * Layout per pmord.h (ORDERS_GSMC / ORDERL_GSMC) and 64F0277 Vol.2:
 *   (len, cellx, celly, [flags, res])
 * cellx/celly: GROSOL (signed, coordSize/coordEndian aware);
 * flags/res: optional pair, res required when flags present.
 * Reserved flag bits and the res byte must be zero (AFPC-0008-03 p. 152:
 * RES bits 1-15, "only valid value").
 * flags.setzero (0x80 = GSMC_ZEROZERO):
 *   0 - a cell size of zero sets drawing default;
 *   1 - a cell size of zero sets to zero.
 *
 * @param [in] c   GOCA context.
 * @param [in] p   Pointer to the order.
 * @return GOCA_OK or an exception code.
 * @retval GOCA_OK                   Order processed and MBB_BOX applied.
 * @retval GOCA_EC_INVALID_LENGTH    Operand too short or trailing bytes present.
 * @retval GOCA_EC_RESERVED_NOT_ZERO Reserved flag bits or res byte non-zero.
 */
static LONG DoSetMarkerCell(GPS *c, const BYTE *p)
{
    LONG cx, cy;
    UCHAR fbFlags = 0, uchRes = 0;
    ULONG intSize = (ULONG)c->coordSize;
    ULONG dataLen, rem, off;
    BOOL bZero;
    MARKERBUNDLE bun;
    ULONG flDefs = 0UL;
    ULONG flAttrs = MBB_BOX;

    GocaCallEnter("p=%p", p);

    dataLen = p[1];
    off = 2;
    rem = dataLen;
    if (rem < 2u * intSize) {
        GOCA_RETURN_ERROR(GOCA_EC_INVALID_LENGTH);
    }
    cx = GocaGetCoord(c, p + off); off += intSize; rem -= intSize;
    cy = GocaGetCoord(c, p + off); off += intSize; rem -= intSize;

    /* Optional flags + res; res must follow flags */
    if (rem >= 2u) {
        fbFlags = p[off]; off += 1u;
        uchRes  = p[off]; off += 1u;
        rem -= 2u;
        if ((fbFlags & (UCHAR)~(UCHAR)GSMC_ZEROZERO) != 0 || uchRes != 0) {
            GOCA_RETURN_ERROR(GOCA_EC_RESERVED_NOT_ZERO);
        }
    }
    if (rem != 0) {
        GOCA_RETURN_ERROR(GOCA_EC_INVALID_LENGTH);
    }

    /* AFPC p. 152: "if either or both of CELLWI or CELLHI are X'0000'" */
    bZero = (cx == 0 || cy == 0);
    
    if (bZero && !(fbFlags & GSMC_ZEROZERO)) {
        /* NOTDEFLT = 0: drawing default.
         * Set flDefsMask = MBB_BOX (bit in both masks).
         * The engine will substitute the actual default value. */
        flDefs = MBB_BOX;
        /* Field not read when bit is in flDefsMask */
    } else {
        /* NOTDEFLT = 1 (literal zero) OR both components non-zero.
         * For literal zero: force both components to 0 even if one was non-zero.
         * For non-zero: use the values as specified. */
        if (bZero) {
            /* Force literal zero: both components must be 0 */
            bun.sizfxCell.cx = 0;
            bun.sizfxCell.cy = 0;
        } else {
            /* Non-zero cell: use specified values */
            bun.sizfxCell.cx = MAKEFIXED(cx, 0);
            bun.sizfxCell.cy = MAKEFIXED(cy, 0);
        }
    }

    GocaTrace("[GOCA]   GSMC: cell=(%ld,%ld) setzero=%u flDefs=%04X\n",
              (long)cx, (long)cy,
              (unsigned)((fbFlags & GSMC_ZEROZERO) != 0),
              (unsigned)flDefs);
    
    GreSetAttributes(c->hdc, PRIM_MARKER, flDefs, flAttrs, (PBUNDLE)&bun);

    GocaCallResult("GOCA_OK");
    return GOCA_OK;
}

/*!
 * @brief GSPRP (0xA0) / GPSPRP (0xE0) Set Pattern Reference Point.
 *
 * Layout per pmord.h (ORDERS_GSPRP / ORDERL_GSPRP):
 *   (len, flags, res, x, y)
 * flags: GSPRP_DEFAULT (0x80) - pattern reference point is set to the
 * drawing default, x/y ignored; GSPRP_SPECIFY (0x00) - use the
 * specified point.  Reserved flag bits and res must be zero
 * (AFPC-0008-03 p. 157: RES1 bits 1-7 and RES2, "only valid value").
 * The drawing default is selected by placing ABB_REF_POINT in both
 * flDefsMask and flAttrsMask; the bundle field is then not read by the
 * engine.  A specified point is passed in world coordinates.
 *
 * @param [in] c   GOCA context.
 * @param [in] p   Pointer to the order.
 * @return GOCA_OK or an exception code.
 * @retval GOCA_OK                   Order processed and ABB_REF_POINT applied.
 * @retval GOCA_EC_INVALID_LENGTH    Operand too short for flags, res and point.
 * @retval GOCA_EC_RESERVED_NOT_ZERO Reserved flag bits or res byte non-zero.
 */
static LONG DoSetPatternRefPoint(GPS *c, const BYTE *p)
{
    POINTL pt;
    UCHAR  fbFlags, uchRes;
    ULONG  pointSize = 2u * (ULONG)c->coordSize;
    AREABUNDLE bun;
    ULONG  flDefs = 0UL;
    ULONG  flAttrs = ABB_REF_POINT;

    GocaCallEnter("p=%p", p);

    if (p[1] != 2u + pointSize) {
        GOCA_RETURN_ERROR(GOCA_EC_INVALID_LENGTH);
    }
    fbFlags = p[2];
    uchRes  = p[3];
    if ((fbFlags & (UCHAR)~(UCHAR)GSPRP_DEFAULT) != 0 || uchRes != 0) {
        GOCA_RETURN_ERROR(GOCA_EC_RESERVED_NOT_ZERO);
    }

    pt = PtsToPtl(c, p + 4);
    if (fbFlags & GSPRP_DEFAULT) {
        /* Drawing default: bit must be in both masks; x/y ignored */
        flDefs = ABB_REF_POINT;
    } else {
        bun.ptlRefPoint = pt;
    }

    GocaTrace("[GOCA]   GSPRP: ref=(%ld,%ld) default=%u flDefs=%04X\n",
              (long)pt.x, (long)pt.y,
              (unsigned)((fbFlags & GSPRP_DEFAULT) != 0),
              (unsigned)flDefs);
    GreSetAttributes(c->hdc, PRIM_AREA, flDefs, flAttrs, (PBUNDLE)&bun);

    GocaCallResult("GOCA_OK");
    return GOCA_OK;
}

/*!
 * @brief GSSLW (0x15) / GPSSLW (0x55) Set Stroke Line Width.
 *
 * Layout per pmord.h (ORDERS_GSSLW / ORDERL_GSSLW):
 *   (len, flags, res, width)
 * flags: GSSLW_DEFAULT (0x80) - stroke line width is set to the
 * drawing default, width ignored; GSSLW_SPECIFY (0x00) - use the
 * specified width.  Reserved flag bits and res must be zero.
 * The drawing default is selected by placing LBB_GEOM_WIDTH in both
 * flDefsMask and flAttrsMask; the bundle field is then not read by the
 * engine.  A specified width is passed as a geometric parameter.
 *
 * @param [in] c   GOCA context.
 * @param [in] p   Pointer to the order.
 * @return GOCA_OK or an exception code.
 * @retval GOCA_OK                   Order processed and LBB_GEOM_WIDTH applied.
 * @retval GOCA_EC_INVALID_LENGTH    Operand too short for flags, res and width.
 * @retval GOCA_EC_RESERVED_NOT_ZERO Reserved flag bits or res byte non-zero.
 *
 */
static LONG DoSetStrokeLineWidth(GPS *c, const BYTE *p)
{
    LINEBUNDLE lb;
    ULONG flDefs = 0UL;
    ULONG flAttrs = LBB_GEOM_WIDTH;
    UCHAR fbFlags, uchRes;
    LONG lWidth =0;
    ULONG len = p[1];

    GocaCallEnter("p=%p", p);

    if (len != 2u + (ULONG)c->coordSize) {
        GOCA_RETURN_ERROR(GOCA_EC_INVALID_LENGTH);
    }

    fbFlags = p[2];
    uchRes  = p[3];
    if ((fbFlags & (UCHAR)~(UCHAR)GSSLW_DEFAULT) != 0 || uchRes != 0) {
        GOCA_RETURN_ERROR(GOCA_EC_RESERVED_NOT_ZERO);
    }

    if (fbFlags & GSSLW_DEFAULT) {
        flDefs = LBB_GEOM_WIDTH;
    } else {
        lWidth = GocaGetCoord(c, p + 4);
        lb.lGeomWidth = lWidth;
    }

    GocaTrace("[GOCA]   GSSLW: width=%ld default=%u flDefs=%04X\n",
              (long)lWidth,
              (unsigned)((fbFlags & GSSLW_DEFAULT) != 0),
              (unsigned)flDefs);
    GreSetAttributes(c->hdc, PRIM_LINE, flDefs, flAttrs, (PBUNDLE)&lb);

    GocaCallResult("GOCA_OK");
    return GOCA_OK;
}

/*!
 * @brief GSCA (0x34) / GPSCA (0x74) Set Character Angle.
 *
 * Layout per AFP GOCA: (len, AX, AY)
 * AX and AY are geometric parameters (GROSOL) defining a vector
 * parallel to the character baseline. If both are zero, the
 * character angle is set to the drawing default.
 *
 * @param [in] c   GOCA context.
 * @param [in] p   Pointer to the order.
 * @return GOCA_OK or an exception code.
 * @retval GOCA_OK                   Order processed and CBB_ANGLE applied.
 * @retval GOCA_EC_INVALID_LENGTH    Operand length not equal to two geometric parameters.
 *
 * @see AFP GOCA Reference, "Set Character Angle (GSCA) Order", p. 133.
 */
static LONG DoSetCharAngle(GPS *c, const BYTE *p)
{
    CHARBUNDLE cb;
    ULONG flDefs = 0UL;
    ULONG flAttrs = CBB_ANGLE;
    LONG ax, ay;
    ULONG paramSize = (ULONG)c->coordSize;

    GocaCallEnter("p=%p", p);

    if (p[1] != 2u * paramSize) {
        GOCA_RETURN_ERROR(GOCA_EC_INVALID_LENGTH);
    }

    ax = GocaGetCoord(c, p + 2);
    ay = GocaGetCoord(c, p + 2 + paramSize);

    if (ax == 0 && ay == 0) {
        /* Drawing default: bit must be in both masks */
        flDefs = CBB_ANGLE;
        cb.ptlAngle.x = 0;
        cb.ptlAngle.y = 0;
    } else {
        cb.ptlAngle.x = ax;
        cb.ptlAngle.y = ay;
    }

    GocaTrace("[GOCA]   GSCA: angle=(%ld,%ld) default=%u flDefs=%04X\n",
              (long)cb.ptlAngle.x, (long)cb.ptlAngle.y,
              (unsigned)(flDefs != 0),
              (unsigned)flDefs);
    GreSetAttributes(c->hdc, PRIM_CHAR, flDefs, flAttrs, (PBUNDLE)&cb);

    GocaCallResult("GOCA_OK");
    return GOCA_OK;
}

/*!
 * @brief GSCH (0x35) / GPSCH (0x75) Set Character Shear.
 *
 * Sets the shear of character upright strokes relative to the baseline.
 * The shear is specified as a vector (HX, HY) from the lower-left corner
 * of the character cell. If both HX and HY are zero, the character shear
 * attribute is set to the drawing default.
 *
 * @note In AFP GOCA this order is processed as a No-Op (character shear
 * is not supported). In FULL GOCA (PM) it is fully functional.
 *
 * @param [in] c   GOCA context.
 * @param [in] p   Pointer to the order.
 * @return GOCA_OK or an exception code.
 * @retval GOCA_OK                Order processed.
 * @retval GOCA_EC_INVALID_LENGTH Operand length incorrect.
 *
 * @see AFP GOCA Reference, "Set Character Shear (GSCH) Order", page 141.
 * @see GDDM Base Application Programming Reference, "Character shear".
 */
static LONG DoSetCharShear(GPS *c, const BYTE *p)
{
    CHARBUNDLE cb;
    ULONG flDefs = 0UL;
    ULONG flAttrs = CBB_SHEAR;
    LONG hx, hy;
    ULONG paramSize = (ULONG)c->coordSize;

    GocaCallEnter("p=%p", p);

    if (p[1] != 2u * paramSize) {
        GOCA_RETURN_ERROR(GOCA_EC_INVALID_LENGTH);
    }

    hx = GocaGetCoord(c, p + 2);
    hy = GocaGetCoord(c, p + 2 + paramSize);

    if (hx == 0 && hy == 0) {
        /* Drawing default: bit must be in both masks */
        flDefs = CBB_SHEAR;
        cb.ptlShear.x = 0;
        cb.ptlShear.y = 0;
    } else {
        cb.ptlShear.x = hx;
        cb.ptlShear.y = hy;
    }

    GocaTrace("[GOCA]   GSCH: shear=(%ld,%ld) default=%u flDefs=%04X\n",
              (long)cb.ptlShear.x, (long)cb.ptlShear.y,
              (unsigned)(flDefs != 0),
              (unsigned)flDefs);
    GreSetAttributes(c->hdc, PRIM_CHAR, flDefs, flAttrs, (PBUNDLE)&cb);

    GocaCallResult("GOCA_OK");
    return GOCA_OK;
}

/*!
 * @brief GBIMG (0xD1) / GCBIMG (0x91) Begin Image.
 *
 * Starts an image definition at a given position (GBIMG) or at the
 * current position (GCBIMG). The image is defined by subsequent
 * Image Data orders (GIMD) and terminated by an End Image order (GEIMG).
 *
 * GBIMG format: (LEN, XPOS, YPOS, FORMAT, RES, WIDTH, HEIGHT)
 * GCBIMG format: (LEN, FORMAT, RES, WIDTH, HEIGHT)
 *
 * Only FORMAT=X'00' (one bit per pel) is supported in AFP GOCA.
 * Between Begin Image and End Image, only GIMD, GCOMT, GNOP1, and
 * GEIMG orders are permitted.
 *
 * @param [in] c       GOCA context.
 * @param [in] p       Pointer to the order.
 * @param [in] bGiven  TRUE for GBIMG (given position), FALSE for GCBIMG.
 * @return GOCA_OK or an exception code.
 * @retval GOCA_OK                        Order processed.
 * @retval GOCA_EC_INVALID_LENGTH         Incorrect length.
 * @retval GOCA_EC_IMAGE_FORMAT_UNSUPPORTED FORMAT not X'00'.
 * @retval GOCA_EC_RESERVED_NOT_ZERO      Reserved byte not zero.
 * @retval GOCA_ERR_NOMEM                 Cannot allocate image buffer.
 *
 * @see AFP GOCA Reference, "Begin Image (GBIMG, GCBIMG) Orders", page 87.
 * @see pmord.h, ORDER_GCBIMG structure.
 */
static LONG DoBeginImage(GPS *c, const BYTE *p, BOOL bGiven)
{
    ULONG len = p[1];
    ULONG off = 2;
    UCHAR uchFormat, uchRes;
    USHORT usWidth, usHeight;
    POINTL ptlOrigin;
    
    GocaCallEnter("p=%p, bGiven=%d", p, (int)bGiven);
    
    /* Check nested Begin Image */
    if (c->bInImage) {
        GOCA_RETURN_ERROR(GOCA_EC_GBIMG_UNCLOSED);
    }
    
    /* Read origin for GBIMG */
    if (bGiven) {
        /* GBIMG: LENGTH=10, (XPOS, YPOS, FORMAT, RES, WIDTH, HEIGHT) */
        if (len != 2u * (ULONG)c->coordSize + 6u)
            GOCA_RETURN_ERROR(GOCA_EC_INVALID_LENGTH);
        ptlOrigin = PtsToPtl(c, p + off);
        off += 2u * (ULONG)c->coordSize;
    } else {
        /* GCBIMG: LENGTH=6, (FORMAT, RES, WIDTH, HEIGHT) */
        if (len != 6) {
            GOCA_RETURN_ERROR(GOCA_EC_INVALID_LENGTH);
        }
        GreGetCurrentPosition(c->hdc, &ptlOrigin);
    }
    
    /* Read FORMAT, RES, WIDTH, HEIGHT */
    uchFormat = p[off++];
    uchRes    = p[off++];
    
    /* WIDTH and HEIGHT are SWPUSHORT (big-endian) */
    usWidth  = ((USHORT)p[off] << 8) | p[off + 1];
    off += 2;
    usHeight = ((USHORT)p[off] << 8) | p[off + 1];
    off += 2;
    
    /* Validate FORMAT */
    if (uchFormat != 0x00) {
        GOCA_RETURN_ERROR(GOCA_EC_IMAGE_FORMAT_UNSUPPORTED);
    }
    
    /* Validate RES */
    if (uchRes != 0x00) {
        GOCA_RETURN_ERROR(GOCA_EC_RESERVED_NOT_ZERO);
    }
    
    /* Calculate buffer sizes */
    c->cbImageRowBytes = (usWidth + 7u) / 8u;
    c->cbImageStride = ((usWidth + 31u) / 32u) * 4u;  /* ULONG-aligned */
    
    ULONG cbTotal = c->cbImageStride * usHeight;
    c->pbImageData = NULL;
    
    if (cbTotal > 0) {
        APIRET rcAlloc = DosAllocMem((PPVOID)&c->pbImageData, cbTotal,
                                     PAG_COMMIT | PAG_READ | PAG_WRITE);
        if (rcAlloc != 0) {
            GOCA_RETURN_ERROR(GOCA_ERR_NOMEM);
        }
        memset(c->pbImageData, 0, cbTotal);
    }
    
    /* Save state */
    c->bInImage          = TRUE;
    c->ptlImageOrigin    = ptlOrigin;
    c->usImageWidth      = usWidth;
    c->usImageHeight     = usHeight;
    c->usImageCurrentRow = 0;
    c->hbmImage          = NULL;
    
    GocaTrace("[GOCA]   %s: origin=(%ld,%ld) size=%ux%u rowBytes=%lu stride=%lu\n",
              bGiven ? "GBIMG" : "GCBIMG",
              (long)ptlOrigin.x, (long)ptlOrigin.y,
              (unsigned)usWidth, (unsigned)usHeight,
              c->cbImageRowBytes, c->cbImageStride);
    
    GocaCallResult("GOCA_OK");
    return GOCA_OK;
}

/*!
 * @brief GIMD (0x92) Image Data.
 *
 * Provides the raster data for one scan line of an image. The data is
 * copied into a bottom-up, ULONG-aligned buffer for later rendering
 * by GreDrawBits at GEIMG.
 *
 * @param [in] c   GOCA context.
 * @param [in] p   Pointer to the order.
 * @return GOCA_OK or an exception code.
 * @retval GOCA_OK                        Order processed.
 * @retval GOCA_EC_GIMD_WITHOUT_GBIMG     No preceding Begin Image.
 * @retval GOCA_EC_GIMD_BAD_BYTE_COUNT    Incorrect length for scan line.
 * @retval GOCA_EC_IMAGE_ROW_COUNT_MISMATCH Too many GIMD orders for HEIGHT.
 *
 * @see AFP GOCA Reference, "Image Data (GIMD) Order", page 109.
 */
static LONG DoImageData(GPS *c, const BYTE *p)
{
    ULONG len = p[1];
    
    GocaCallEnter("p=%p, len=%u", p, (unsigned)len);
    
    if (!c->bInImage) {
        GOCA_RETURN_ERROR(GOCA_EC_GIMD_WITHOUT_GBIMG);
    }
    
    if (len != c->cbImageRowBytes) {
        GOCA_RETURN_ERROR(GOCA_EC_GIMD_BAD_BYTE_COUNT);
    }
    
    if (c->usImageCurrentRow >= c->usImageHeight) {
        GOCA_RETURN_ERROR(GOCA_EC_IMAGE_ROW_COUNT_MISMATCH);
    }
    
    /* PM bitmaps are bottom-up. Map GOCA top-down row to PM bottom-up row. */
    ULONG pmRow = c->usImageHeight - 1 - c->usImageCurrentRow;
    PBYTE pDest = c->pbImageData + (pmRow * c->cbImageStride);
    
    /* Copy the exact GOCA row bytes; padding bytes remain zero from memset */
    memcpy(pDest, p + 2, len);
    
    c->usImageCurrentRow++;
    
    GocaCallResult("GOCA_OK (row %u/%u)", 
                   (unsigned)c->usImageCurrentRow, (unsigned)c->usImageHeight);
    return GOCA_OK;
}

/*!
 * @brief GEIMG (0x93) End Image.
 *
 * Terminates the image definition, validates the row count, and renders
 * the accumulated bitmap into the GPS using GreDrawBits. The image is
 * positioned with its top-left corner at the origin specified in GBIMG.
 *
 * @param [in] c   GOCA context.
 * @param [in] p   Pointer to the order.
 * @return GOCA_OK or an exception code.
 * @retval GOCA_OK                          Order processed and image rendered.
 * @retval GOCA_EC_GEIMG_WITHOUT_GBIMG      No preceding Begin Image.
 * @retval GOCA_EC_RESERVED_NOT_ZERO        Data bytes are not X'00'.
 * @retval GOCA_EC_IMAGE_ROW_COUNT_MISMATCH GIMD count does not match HEIGHT.
 *
 * @see AFP GOCA Reference, "End Image (GEIMG) Order", page 103.
 * @see EDM2, "GreDrawBits".
 */
static LONG DoEndImage(GPS *c, const BYTE *p)
{
    ULONG len = p[1];
    
    GocaCallEnter("p=%p, len=%u", p, (unsigned)len);
    
    if (!c->bInImage) {
        GOCA_RETURN_ERROR(GOCA_EC_GEIMG_WITHOUT_GBIMG);
    }
    
    /* Validate reserved data bytes (must be X'00') */
    for (ULONG i = 0; i < len; i++) {
        if (p[2 + i] != 0x00) {
            /* Cleanup before returning error */
            if (c->pbImageData) {
                DosFreeMem(c->pbImageData);
                c->pbImageData = NULL;
            }
            c->bInImage = FALSE;
            GOCA_RETURN_ERROR(GOCA_EC_RESERVED_NOT_ZERO);
        }
    }
    
    /* Validate row count */
    if (c->usImageCurrentRow != c->usImageHeight) {
        if (c->pbImageData) {
            DosFreeMem(c->pbImageData);
            c->pbImageData = NULL;
        }
        c->bInImage = FALSE;
        GOCA_RETURN_ERROR(GOCA_EC_IMAGE_ROW_COUNT_MISMATCH);
    }
    
    /* Render the image if it has non-zero dimensions */
    if (c->usImageWidth > 0 && c->usImageHeight > 0 && c->pbImageData) {
        BITMAPINFO2 bmi2;
        memset(&bmi2, 0, sizeof(bmi2));
        bmi2.cbFix = 16;  /* Size of BITMAPINFOHEADER2 core */
        bmi2.cx = c->usImageWidth;
        bmi2.cy = c->usImageHeight;
        bmi2.cPlanes = 1;
        bmi2.cBitCount = 1;
        
        POINTL aptl[4];
        /* Target rect in GPS: GOCA origin is top-left, Y increases upwards.
           Bottom-left = (X, Y - HEIGHT + 1), Top-right = (X + WIDTH, Y + 1) */
        aptl[0].x = c->ptlImageOrigin.x;
        aptl[0].y = c->ptlImageOrigin.y - c->usImageHeight + 1;
        aptl[1].x = c->ptlImageOrigin.x + c->usImageWidth;
        aptl[1].y = c->ptlImageOrigin.y + 1;
        
        /* Source rect in bitmap pels (bottom-left 0,0 to top-right W,H) */
        aptl[2].x = 0;
        aptl[2].y = 0;
        aptl[3].x = c->usImageWidth;
        aptl[3].y = c->usImageHeight;
        
        /* Fetch current image mix modes to construct the ROP */
        IMAGEBUNDLE ib;
        memset(&ib, 0, sizeof(ib));
        GreGetAttributes(c->hdc, PRIM_IMAGE, IBB_MIX_MODE | IBB_BACK_MIX_MODE, (PBUNDLE)&ib);
        
        /* Construct ROP: low byte = fg mix, next byte = bg mix */
        LONG lRop = (LONG)ib.usMixMode | ((LONG)ib.usBackMixMode << 8);
        
        GocaTrace("[GOCA]   GEIMG: rendering %ux%u at (%ld,%ld) rop=%04lX\n",
                  (unsigned)c->usImageWidth, (unsigned)c->usImageHeight,
                  (long)c->ptlImageOrigin.x, (long)c->ptlImageOrigin.y,
                  (unsigned long)lRop);
        
        GreDrawBits(c->hdc, c->pbImageData, (PBITMAPINFO)&bmi2, 4, aptl, lRop, BBO_TARGWORLD);
    }
    
    /* Cleanup */
    if (c->pbImageData) {
        DosFreeMem(c->pbImageData);
        c->pbImageData = NULL;
    }
    c->bInImage = FALSE;
    
    GocaCallResult("GOCA_OK");
    return GOCA_OK;
}

/*!
 * @brief GBBLT (0xD6) Bitblt.
 *
 * Layout per os2tk45 pmgpi and pmord.h (ORDERS_GBBLT / ORDERL_GBBLT):
 * (len, flags, mix, bmid, trans, target[4], source[4])
 * flags is reserved and must be zero. mix selects the raster operation;
 * the architected values are 0x00CC source, 0x00C0 source and pattern,
 * 0x00CA source where pattern 1, 0x000C source where pattern 0,
 * 0x00E2 pattern where source 1 and 0x00B8 pattern where source 0.
 * bmid identifies the source bit map. trans carries the GreBitblt
 * option flags: besides the compression field it also holds the style
 * bits, so it is passed through unchanged.
 *
 * All multi-byte fields follow coordEndian, not the big-endian order
 * used by the fixed identifier fields of other orders. Confirmed
 * against a captured pair: LONG LEN=0x2C and SHORT LEN=0x24, both with
 * MIX bytes CC 00 (0x00CC), TRANS 0x00010100 (BLTMODE_SRC_BITMAP plus
 * BBO_TARGWORLD), target (0,100)-(10,110) and source (0,0)-(10,10).
 *
 * The target rectangle is four geometric parameters, each coordSize
 * wide; the source rectangle is four 32-bit values regardless of
 * coordSize, matching RECT1S plus RECTL in pmord.h. LEN is therefore
 * 28 + 4 * coordSize.
 *
 * GreBitblt takes the target and source corners as four POINTL and
 * cPoints = 4. The source is a bit-map handle, which the stream already
 * declares through BLTMODE_SRC_BITMAP inside trans. No attribute
 * structure accompanies the order, so pBattrs is NULL and
 * BLTMODE_ATTRS_PRES is not set.
 *
 * @param [in] c  GOCA context.
 * @param [in] p  Pointer to the order.
 * @return GOCA_OK or an exception code.
 * @retval GOCA_OK                     Order processed.
 * @retval GOCA_EC_INVALID_LENGTH      Operand length not 28 + 4 * coordSize.
 * @retval GOCA_EC_RESERVED_NOT_ZERO   Reserved flags field non-zero.
 * @retval GOCA_EC_BITBLT_INVALID_MIX  Mix value outside the architected set.
 * @see os2tk45 pmgpi, "Bitblt (GBBLT) Order".
 * @see EDM2, "GreBitblt".
 */
static LONG DoBitblt(GPS *c, const BYTE *p)
{
    ULONG  len, off, i;
    USHORT fsFlags, usMix;
    ULONG  ulBmid, ulTrans;
    POINTL aptl[4];
    LONG   lRc;
    BOOL   bLE = (c->coordEndian == GOCA_ENDIAN_LE);

    GocaCallEnter("p=%p", p);

    len = p[1];
    if (len != 28u + 4u * (ULONG)c->coordSize) {
        GOCA_RETURN_ERROR(GOCA_EC_INVALID_LENGTH);
    }

    /* FLAGS, MIX, BMID, TRANS: coordEndian, not big-endian */
    if (bLE) {
        fsFlags = (USHORT)(((USHORT)p[3] << 8) | p[2]);
        usMix   = (USHORT)(((USHORT)p[5] << 8) | p[4]);
        ulBmid  = ((ULONG)p[9]  << 24) | ((ULONG)p[8]  << 16) |
                  ((ULONG)p[7]  <<  8) |  (ULONG)p[6];
        ulTrans = ((ULONG)p[13] << 24) | ((ULONG)p[12] << 16) |
                  ((ULONG)p[11] <<  8) |  (ULONG)p[10];
    } else {
        fsFlags = GocaGetU16(p + 2);
        usMix   = GocaGetU16(p + 4);
        ulBmid  = GocaGetU32(p + 6);
        ulTrans = GocaGetU32(p + 10);
    }

    if (fsFlags != 0) {
        GOCA_RETURN_ERROR(GOCA_EC_RESERVED_NOT_ZERO);
    }

    switch (usMix) {
    case 0x00CCu:   /* Source */
    case 0x00C0u:   /* Source and pattern */
    case 0x00CAu:   /* Source where pattern 1 */
    case 0x000Cu:   /* Source where pattern 0 */
    case 0x00E2u:   /* Pattern where source 1 */
    case 0x00B8u:   /* Pattern where source 0 */
        break;
    default:
        GOCA_RETURN_ERROR(GOCA_EC_BITBLT_INVALID_MIX);
    }

    /* Target rectangle: four geometric parameters, coordSize each */
    off = 14;
    aptl[0].x = GocaGetCoord(c, p + off); off += (ULONG)c->coordSize;
    aptl[0].y = GocaGetCoord(c, p + off); off += (ULONG)c->coordSize;
    aptl[1].x = GocaGetCoord(c, p + off); off += (ULONG)c->coordSize;
    aptl[1].y = GocaGetCoord(c, p + off); off += (ULONG)c->coordSize;

    /* Source rectangle: four 32-bit values, coordEndian */
    for (i = 0; i < 4u; i++) {
        const BYTE *q = p + off;
        LONG lVal;
        if (bLE) {
            lVal = (LONG)(((ULONG)q[3] << 24) | ((ULONG)q[2] << 16) |
                          ((ULONG)q[1] <<  8) |  (ULONG)q[0]);
        } else {
            lVal = (LONG)GocaGetU32(q);
        }
        off += 4u;
        switch (i) {
        case 0: aptl[2].x = lVal; break;
        case 1: aptl[2].y = lVal; break;
        case 2: aptl[3].x = lVal; break;
        default: aptl[3].y = lVal; break;
        }
    }

    GocaTrace("[GOCA]   GBBLT: bmid=%08lX mix=%04X trans=%08lX "
              "tgt=(%ld,%ld)-(%ld,%ld) src=(%ld,%ld)-(%ld,%ld)\n",
              (unsigned long)ulBmid, (unsigned)usMix, (unsigned long)ulTrans,
              (long)aptl[0].x, (long)aptl[0].y,
              (long)aptl[1].x, (long)aptl[1].y,
              (long)aptl[2].x, (long)aptl[2].y,
              (long)aptl[3].x, (long)aptl[3].y);

    lRc = GreBitblt(c->hdc, (HDC)ulBmid, 4L, aptl, (LONG)usMix,
                    ulTrans, (PBITBLTATTRS)NULL);
    if (lRc == GPI_ERROR) {
        GOCA_RETURN_ERROR(GocaGreError(c));
    }

    GocaCallResult("GOCA_OK (gre_rc=%ld)", (long)lRc);
    return GOCA_OK;
}

/*!
 * @brief GCCHSTE (0xFEB0) / GCHSTE (0xFEF0): extended character string.
 *
 * Extended-format order: (0xFE, qualifier, SWPUSHORT len, data).
 * Data per pmord.h (ORDERS_GCCHSTE / ORDERL_GCCHSTE):
 *   flags, res, rect[2] (GROSOL pairs), cchString (SWPUSHORT),
 *   string[cchString], [pad], adx[cchString] (optional, GROSOL each).
 * Flags per pmord.h: DRAWRECT 0x80, CLIP 0x40, LEAVEPOS 0x10,
 * UNDERSCORE 0x08, STRIKEOUT 0x04; bits 0x23 (DEEMPHASIZE plus the two
 * low bits) and the res byte are reserved and must be zero. The order
 * is a FULL GOCA and has no AFP GOCA counterpart.
 * The rectangle is normalized to xLeft <= xRight, yBottom <= yTop and
 * is passed to GreCharStringPos as the clip rectangle only when CLIP
 * is set; with DRAWRECT its boundary is stroked via GreBoxBoundary.
 * adx, when present (remaining length == cchString * coordSize), is
 * converted to LONG[] and passed as the per-character increment array.
 * With LEAVEPOS the current position is left at the start of the string;
 * with MOVEPOS the DC keeps the position reached at the end of the string.
 * UNDERSCORE and STRIKEOUT are mapped to CHS_UNDERSCORE and CHS_STRIKEOUT.
 *
 * @param [in] c      GOCA context (coordSize, coordEndian, cached
 *                    bundles).
 * @param [in] p      Pointer to the extended order (0xFE, qualifier,
 *                    SWPUSHORT length, operands).
 * @param [in] cb     Bytes available from p to the end of the stream
 *                    (the wire order length).
 * @param [in] bGiven TRUE for GCHSTE (string at the given rectangle
 *                    corner), FALSE for GCCHSTE (current position).
 * @return GOCA_OK or an exception code.
 * @retval GOCA_OK                   Order processed (empty string included).
 * @retval GOCA_EC_INVALID_LENGTH    Data length inconsistent with rect/string/adx.
 * @retval GOCA_EC_RESERVED_NOT_ZERO Reserved flag bits or res byte non-zero.
 * @retval GOCA_ERR_NOMEM            adx array allocation failed.
 */
static LONG DoVLongCharString(GPS *c, const BYTE *p, ULONG cb, BOOL bGiven)
{
    const BYTE *q;
    UCHAR       fbFlags, uchRes;
    USHORT      cch;
    const BYTE *pStr;
    POINTL      ptStart, ptOld;
    POINTL      ptCorner0, ptCorner1;
    RECTL       rcl;
    BOXPARAMS   bp;
    ULONG       fl, dataLen, consumed, rem, i, padSize;
    PLONG       plX = NULL;
    PRECTL      prcl;
    ULONG       pointSize = 2u * (ULONG)c->coordSize;
    ULONG       minData   = 2u + 2u * pointSize + 2u;  /* flags+res+rect+cch */

    GocaCallEnter("p=%p, cb=%u, bGiven=%d", p, (unsigned)cb, (int)bGiven);

    dataLen = GocaGetU16(p + 2);               /* SWPUSHORT, always BE */
    if (dataLen < minData) {
        GOCA_RETURN_ERROR(GOCA_EC_INVALID_LENGTH);
    }

    q       = p + 4;
    fbFlags = q[0];
    uchRes  = q[1];
    if ((fbFlags & 0x23u) != 0 || uchRes != 0) {
        GOCA_RETURN_ERROR(GOCA_EC_RESERVED_NOT_ZERO);
    }

    ptCorner0 = PtsToPtl(c, q + 2);
    ptCorner1 = PtsToPtl(c, q + 2 + pointSize);
    cch       = GocaGetU16(q + 2 + 2u * pointSize);

    consumed = minData + (ULONG)cch;
    if (dataLen < consumed) {
        GOCA_RETURN_ERROR(GOCA_EC_INVALID_LENGTH);
    }

    /* PAD byte is present if CP is an odd number of bytes */
    padSize = (cch & 1u) ? 1u : 0u;
    rem = dataLen - consumed;
    if (rem != 0 && rem != padSize + (ULONG)cch * (ULONG)c->coordSize) {
        GOCA_RETURN_ERROR(GOCA_EC_INVALID_LENGTH);
    }
    pStr = q + 2 + 2u * pointSize + 2;

    rcl.xLeft   = (ptCorner0.x < ptCorner1.x) ? ptCorner0.x : ptCorner1.x;
    rcl.yBottom = (ptCorner0.y < ptCorner1.y) ? ptCorner0.y : ptCorner1.y;
    rcl.xRight  = (ptCorner0.x > ptCorner1.x) ? ptCorner0.x : ptCorner1.x;
    rcl.yTop    = (ptCorner0.y > ptCorner1.y) ? ptCorner0.y : ptCorner1.y;

    if (cch == 0 && !(fbFlags & GCCHSTE_DRAWRECT)) {
        GocaCallResult("GOCA_OK");
        return GOCA_OK;
    }

    /* Optional adx[cch]: per-character increments, GROSOL each */
    if (rem != 0 && cch != 0) {
        const BYTE *pAdx = pStr + cch + padSize;
        if (DosAllocMem((PPVOID)&plX, (ULONG)cch * sizeof(LONG),
                        PAG_COMMIT | PAG_READ | PAG_WRITE) != 0) {
            GOCA_RETURN_ERROR(GOCA_ERR_NOMEM);
        }
        for (i = 0; i < cch; i++)
            plX[i] = GocaGetCoord(c, pAdx + i * (ULONG)c->coordSize);
    }

    GreGetCurrentPosition(c->hdc, &ptOld);
    if (bGiven) {
        ptStart = ptCorner0;
    } else {
        ptStart = ptOld;
    }

    /* Build GreCharStringPos flags from GOCA flags */
    fl = 0;
    if (bGiven) {
        fl |= CHS_START_XY;
    }
    if (fbFlags & GCCHSTE_CLIP) {
        fl |= CHS_CLIP;
    }
    if (fbFlags & GCCHSTE_LEAVEPOS) {
        fl |= CHS_LEAVEPOS;
    }
    if (fbFlags & GCCHSTE_UNDERSCORE) {
        fl |= CHS_UNDERSCORE;
    }
    if (fbFlags & GCCHSTE_STRIKEOUT) {
        fl |= CHS_STRIKEOUT;
    }
    if (plX) {
        fl |= CHS_VECTOR;
    }

    prcl = (fbFlags & GCCHSTE_CLIP) ? &rcl : (PRECTL)NULL;

    GocaTrace("[GOCA]   %s: %u chars at (%ld,%ld) flags=%02X clip=(%ld,%ld)-(%ld,%ld)\n",
              bGiven ? "GCHSTE" : "GCCHSTE", (unsigned)cch,
              (long)ptStart.x, (long)ptStart.y, (unsigned)fbFlags,
              (long)rcl.xLeft, (long)rcl.yBottom,
              (long)rcl.xRight, (long)rcl.yTop);

    if (cch != 0) {
        GreCharStringPos(c->hdc, &ptStart, prcl, fl, (LONG)cch,
                         (PCH)pStr, plX, (PCSP_INFO)NULL);
    }

    /* DRAWRECT: stroke the rectangle boundary with line attributes.
       GreBoxBoundary draws from the current position to the opposite
       corner, so set the current position to the bottom-left corner
       and pass the top-right corner as the opposite corner. */
    if (fbFlags & GCCHSTE_DRAWRECT) {
        POINTL ptlCorner = { rcl.xLeft, rcl.yBottom };
        GreSetCurrentPosition(c->hdc, &ptlCorner);
        bp.ptl.x   = rcl.xRight;
        bp.ptl.y   = rcl.yTop;
        bp.sizl.cx = 0;
        bp.sizl.cy = 0;
        GreBoxBoundary(c->hdc, &bp);

        /* LEAVEPOS: restore the position to the start of the string,
           because DRAWRECT changed the current position. */
        if (fbFlags & GCCHSTE_LEAVEPOS) {
            GreSetCurrentPosition(c->hdc, &ptStart);
        }
    }

    if (plX) DosFreeMem(plX);

    GocaCallResult("GOCA_OK");
    return GOCA_OK;
}

/*!
 * @brief Save the current pick identifier before a Push-and-Set order changes it.
 * The pick identifier is not a primitive bundle attribute but is maintained
 * in the parser context for correlation (hit testing). It shares the
 * attribute stack so that one GPOP order restores it together with the
 * other saved state.
 * @param [in] c  GOCA context.
 * @return GOCA_OK, or GOCA_EC_STACK_OVERFLOW when the stack is full.
 * @retval GOCA_OK                 Pick ID saved.
 * @retval GOCA_EC_STACK_OVERFLOW  Stack depth limit reached.
 */
static LONG GocaPushPickId(GPS *c)
{
    GOCA_STACK_ENTRY *e;
    
    GocaCallEnter("depth=%u", (unsigned)c->uStackDepth);
    
    e = GocaStackPush(c);
    if (!e) {
        GOCA_RETURN_ERROR(GOCA_EC_STACK_OVERFLOW);
    }
    
    e->uchKind = GOCA_STACK_PICKID;
    e->u.lPickId = c->lPickId;
    
    GocaCallResult("GOCA_OK (pickId=%ld depth=%u)",
                   (long)c->lPickId, (unsigned)c->uStackDepth);
    return GOCA_OK;
}

/*!
@brief Push the current model transform onto the Segment Call Stack.
Reads the six two-dimensional elements with GreGetModelXform and stores
them in a GOCA_STACK_MODELXFORM entry so that one GPOP restores them.
Called only by GPSTM (Push and Set Model Transform).
@param [in] c  GOCA context.
@return GOCA_OK or an exception code.
@retval GOCA_OK                State pushed.
@retval GOCA_EC_STACK_OVERFLOW Stack depth exceeds GOCA_STACK_DEPTH.
*/
static LONG GocaPushModelXform(GPS *c)
{
    GOCA_STACK_ENTRY *e;
    XFORM xf;

    GocaCallEnter("c=%p", c);

    e = GocaStackPush(c);
    if (!e) {
        GOCA_RETURN_ERROR(GOCA_EC_STACK_OVERFLOW);
    }

    if (!GreGetModelXform(c->hdc, &xf)) {
        c->uStackDepth--;
        GOCA_RETURN_ERROR(GocaGreError(c));
    }

    e->uchKind = GOCA_STACK_MODELXFORM;
    e->u.xformModel.fxM11 = xf.fxM11;
    e->u.xformModel.fxM12 = xf.fxM12;
    e->u.xformModel.fxM21 = xf.fxM21;
    e->u.xformModel.fxM22 = xf.fxM22;
    e->u.xformModel.lM41  = xf.lM41;
    e->u.xformModel.lM42  = xf.lM42;

    GocaCallResult("GOCA_OK");
    return GOCA_OK;
}

/*!
@brief Push the current viewing window onto the Segment Call Stack.
Saves the current viewing limits (GreGetViewingLimits) in a
GOCA_STACK_VIEWWINDOW entry so that a subsequent GPOP restores them.
Called only by GPSVW (Push and Set Viewing Window).
@param [in] c  GOCA context.
@return GOCA_OK or an exception code.
@retval GOCA_OK              State pushed.
@retval GOCA_EC_STACK_OVERFLOW Stack depth exceeds GOCA_STACK_DEPTH.
*/
static LONG GocaPushViewWindow(GPS *c)
{
    GOCA_STACK_ENTRY *e;

    GocaCallEnter("c=%p", c);

    e = GocaStackPush(c);
    if (!e) {
        GOCA_RETURN_ERROR(GOCA_EC_STACK_OVERFLOW);
    }

    e->uchKind = GOCA_STACK_VIEWWINDOW;
    GreGetViewingLimits(c->hdc, &e->u.rclViewWindow);

    GocaCallResult("GOCA_OK");
    return GOCA_OK;
}

/*!
@brief GSCE (0x17) / GPSCE (0x57) Set Character Extra.
Layout per os2tk45 pmgpi and pmord.h (ORDER_GSCE):
(len, flags, res, inc)
flags bit 0 (0x80) is DEFAULT: B'0' sets the specified increment,
B'1' sets the drawing default and INC is ignored. flags bits 1-7
(0x7F) are RES1 and the res byte is RES2; both must be zero.
pmord.h defines no flag constants for this order, so the bit and the
reserved mask are used as literals.
INC is a FIXED quantity, four bytes wide, that follows coordEndian;
it is added to the character increment of every character of a string.
The order has no SHORT/LONG variant pair in pmord.h, so the operand
length is six bytes for every geometric parameter format.
The drawing default is selected by placing CBB_EXTRA in both
flDefsMask and flAttrsMask; the bundle field is then not read by the
engine.
@param [in] c  GOCA context.
@param [in] p  Pointer to the order.
@return GOCA_OK or an exception code.
@retval GOCA_OK                    Order processed and CBB_EXTRA applied.
@retval GOCA_EC_INVALID_LENGTH     Operand length not equal to six bytes.
@retval GOCA_EC_RESERVED_NOT_ZERO  Reserved flag bits or res byte non-zero.
*/
static LONG DoSetCharExtra(GPS *c, const BYTE *p)
{
    CHARBUNDLE cb;
    FIXED      fxInc;
    UCHAR      fbFlags, uchRes;
    ULONG      flDefs  = 0UL;
    ULONG      flAttrs = CBB_EXTRA;

    GocaCallEnter("p=%p", p);

    if (p[1] != 6u) {
        GOCA_RETURN_ERROR(GOCA_EC_INVALID_LENGTH);
    }

    fbFlags = p[2];
    uchRes  = p[3];

    if ((fbFlags & 0x7Fu) != 0 || uchRes != 0) {
        GOCA_RETURN_ERROR(GOCA_EC_RESERVED_NOT_ZERO);
    }

    /* INC: FIXED, always 32-bit, coordEndian */
    if (c->coordEndian == GOCA_ENDIAN_LE) {
        fxInc = (FIXED)(((ULONG)p[7] << 24) | ((ULONG)p[6] << 16) |
                        ((ULONG)p[5] <<  8) |  (ULONG)p[4]);
    } else {
        fxInc = (FIXED)GocaGetU32(p + 4);
    }

    if (fbFlags & 0x80u) {
        /* DEFAULT = B'1': bit must be in both masks; INC ignored */
        flDefs = CBB_EXTRA;
    } else {
        cb.fxExtra = fxInc;
    }

    GocaTrace("[GOCA]   GSCE: inc=%ld.%04X default=%u flDefs=%04X\n",
              (long)FIXEDINT(fxInc), (unsigned)FIXEDFRAC(fxInc),
              (unsigned)((fbFlags & 0x80u) != 0),
              (unsigned)flDefs);

    GreSetAttributes(c->hdc, PRIM_CHAR, flDefs, flAttrs, (PBUNDLE)&cb);

    GocaCallResult("GOCA_OK");
    return GOCA_OK;
}

/*!
@brief GSCBE (0x05) / GPSCBE (0x45) Set Character Break Extra.
Layout per os2tk45 pmgpi and pmord.h (ORDER_GSCBE):
(len, flags, res, inc)
flags bit 0 (0x80) is DEFAULT: B'0' sets the specified increment,
B'1' sets the drawing default and INC is ignored. flags bits 1-7
(0x7F) are RES1 and the res byte is RES2; both must be zero.
pmord.h defines no flag constants for this order, so the bit and the
reserved mask are used as literals.
INC is a FIXED quantity, four bytes wide, that follows coordEndian.
The order has no SHORT/LONG variant pair in pmord.h, so the operand
length is six bytes for every geometric parameter format.
The drawing default is selected by placing CBB_BREAK_EXTRA in both
flDefsMask and flAttrsMask; the bundle field is then not read by the
engine.
@param [in] c  GOCA context.
@param [in] p  Pointer to the order.
@return GOCA_OK or an exception code.
@retval GOCA_OK                    Order processed and CBB_BREAK_EXTRA applied.
@retval GOCA_EC_INVALID_LENGTH     Operand length not equal to six bytes.
@retval GOCA_EC_RESERVED_NOT_ZERO  Reserved flag bits or res byte non-zero.
*/
static LONG DoSetCharBreakExtra(GPS *c, const BYTE *p)
{
    CHARBUNDLE cb;
    FIXED      fxInc;
    UCHAR      fbFlags, uchRes;
    ULONG      flDefs  = 0UL;
    ULONG      flAttrs = CBB_BREAK_EXTRA;

    GocaCallEnter("p=%p", p);

    if (p[1] != 6u) {
        GOCA_RETURN_ERROR(GOCA_EC_INVALID_LENGTH);
    }

    fbFlags = p[2];
    uchRes  = p[3];

    if ((fbFlags & 0x7Fu) != 0 || uchRes != 0) {
        GOCA_RETURN_ERROR(GOCA_EC_RESERVED_NOT_ZERO);
    }

    /* INC: FIXED, always 32-bit, coordEndian */
    if (c->coordEndian == GOCA_ENDIAN_LE) {
        fxInc = (FIXED)(((ULONG)p[7] << 24) | ((ULONG)p[6] << 16) |
                        ((ULONG)p[5] <<  8) |  (ULONG)p[4]);
    } else {
        fxInc = (FIXED)GocaGetU32(p + 4);
    }

    if (fbFlags & 0x80u) {
        /* DEFAULT = B'1': bit must be in both masks; INC ignored */
        flDefs = CBB_BREAK_EXTRA;
    } else {
        cb.fxBreakExtra = fxInc;
    }

    GocaTrace("[GOCA]   GSCBE: inc=%ld.%04X default=%u flDefs=%04X\n",
              (long)FIXEDINT(fxInc), (unsigned)FIXEDFRAC(fxInc),
              (unsigned)((fbFlags & 0x80u) != 0),
              (unsigned)flDefs);

    GreSetAttributes(c->hdc, PRIM_CHAR, flDefs, flAttrs, (PBUNDLE)&cb);

    GocaCallResult("GOCA_OK");
    return GOCA_OK;
}

/*!
 * @brief GSPIK (0x43) / GPSPIK (0x23) Set Pick Identifier.
 *
 * Sets the pick identifier for subsequent primitives. A value of
 * X'00000000' is considered "null" and primitives with null pick ID
 * do not participate in correlation (hit testing).
 *
 * In AFP GOCA some printers accept this order as a No-Op.
 * In FULL GOCA (PM GPI) it is fully functional.
 *
 * @param [in] c   GOCA context.
 * @param [in] p   Pointer to the order.
 * @return GOCA_OK or an exception code.
 * @retval GOCA_OK                Order processed.
 * @retval GOCA_EC_INVALID_LENGTH Operand length not equal to 4.
 *
 * @see GDDM Base Application Programming Reference, "Pick (tag) identifier".
 * @see AFP GOCA Reference, "Summary List of Orders", page 80.
 */
static LONG DoSetPickId(GPS *c, const BYTE *p)
{
    LONG lPickId;
    
    GocaCallEnter("p=%p", p);
    
    if (p[1] != 4) {
        GOCA_RETURN_ERROR(GOCA_EC_INVALID_LENGTH);
    }
    
    /* TAG is 4 bytes, big-endian (SWPULONG) */
    lPickId = (LONG)(((ULONG)p[2] << 24) | ((ULONG)p[3] << 16) |
                     ((ULONG)p[4] << 8)  |  (ULONG)p[5]);
    
    c->lPickId = lPickId;
    
    GocaTrace("[GOCA]   GSPIK: pickId=%ld (0x%08lX)\n",
              (long)lPickId, (unsigned long)lPickId);
    
    GocaCallResult("GOCA_OK");
    return GOCA_OK;
}

/*!
 * @brief Find a segment by SEGID.
 * @param [in] c   Parser context.
 * @param [in] id  Segment identifier.
 * @return Pointer to GOCA_SEGMENT, or NULL if not found.
 * @retval NULL  Segment with the given identifier is not registered.
 */
static GOCA_SEGMENT *GocaFindSegment(GPS *c, ULONG id)
{
    ULONG i;
    for (i = 0; i < c->cSegments; i++) {
        if (c->aSegments[i].id == id) {
            return &c->aSegments[i];
        }
    }
    return NULL;
}

/*!
 * @brief Save current DC state into a call-frame entry.
 *
 * Reads current position, arc parameters, pick ID and all attribute
 * bundles via GreGetAttributes/GreGetCurrentPosition/GreGetArcParameters,
 * and records the geometric parameter format, the attribute stack depth
 * and the image bracket state from the parser context.
 *
 * @param [in]  c      Parser context.
 * @param [out] pFrame Call-frame to fill.
 * @return GOCA_OK or an error code.
 * @retval GOCA_OK  State saved.
 */
static LONG GocaSaveCallFrame(GPS *c, GOCA_CALL_FRAME *pFrame)
{
    LONG lDefs;
    XFORM xf;

    memset(pFrame, 0, sizeof(*pFrame));

    /* Save current position */
    if (!GreGetCurrentPosition(c->hdc, &pFrame->ptlSavedPosition)) {
        return GocaGreError(c);
    }

    /* Save arc parameters */
    if (!GreGetArcParameters(c->hdc, &pFrame->apSavedArcParams)) {
        return GocaGreError(c);
    }

    /* Save model transform */
    if (!GreGetModelXform(c->hdc, &xf)) {
        return GocaGreError(c);
    }
    pFrame->xformSavedModel.fxM11 = xf.fxM11;
    pFrame->xformSavedModel.fxM12 = xf.fxM12;
    pFrame->xformSavedModel.fxM21 = xf.fxM21;
    pFrame->xformSavedModel.fxM22 = xf.fxM22;
    pFrame->xformSavedModel.lM41  = xf.lM41;
    pFrame->xformSavedModel.lM42  = xf.lM42;

    /* Save pick identifier (kept in the parser context, not in the DC) */
    pFrame->lSavedPickId = c->lPickId;

    /* Save drawing process controls and parser state */
    pFrame->coordSizeSaved   = c->coordSize;
    pFrame->coordEndianSaved = c->coordEndian;
    pFrame->uStackDepthSaved = c->uStackDepth;
    pFrame->bInImageSaved    = c->bInImage;

    /* Save attribute bundles and default-attribute masks */
    lDefs = GreGetAttributes(c->hdc, PRIM_LINE, LINE_ATTRIBUTES,
                             (PBUNDLE)&pFrame->lbSaved);
    if (lDefs == GPI_ALTERROR) return GocaGreError(c);
    pFrame->usLineDefs = (USHORT)(lDefs & LINE_ATTRIBUTES);

    lDefs = GreGetAttributes(c->hdc, PRIM_CHAR, CHAR_ATTRIBUTES,
                             (PBUNDLE)&pFrame->cbSaved);
    if (lDefs == GPI_ALTERROR) return GocaGreError(c);
    pFrame->usCharDefs = (USHORT)(lDefs & CHAR_ATTRIBUTES);

    lDefs = GreGetAttributes(c->hdc, PRIM_MARKER, MARKER_ATTRIBUTES,
                             (PBUNDLE)&pFrame->mbSaved);
    if (lDefs == GPI_ALTERROR) return GocaGreError(c);
    pFrame->usMarkerDefs = (USHORT)(lDefs & MARKER_ATTRIBUTES);

    lDefs = GreGetAttributes(c->hdc, PRIM_AREA, AREA_ATTRIBUTES,
                             (PBUNDLE)&pFrame->abSaved);
    if (lDefs == GPI_ALTERROR) return GocaGreError(c);
    pFrame->usAreaDefs = (USHORT)(lDefs & AREA_ATTRIBUTES);

    lDefs = GreGetAttributes(c->hdc, PRIM_IMAGE, IMAGE_ATTRIBUTES,
                             (PBUNDLE)&pFrame->ibSaved);
    if (lDefs == GPI_ALTERROR) return GocaGreError(c);
    pFrame->usImageDefs = (USHORT)(lDefs & IMAGE_ATTRIBUTES);

    return GOCA_OK;
}


/*!
 * @brief Restore DC state from a call-frame entry.
 *
 * Restores position, arc parameters, pick ID and all attribute bundles.
 * For attributes that were in the default state the corresponding bit
 * is passed in flDefsMask. The geometric parameter format, the attribute
 * stack depth and the image bracket state are restored from the frame.
 *
 * @param [in] c      Parser context.
 * @param [in] pFrame Call-frame with the saved state.
 * @return GOCA_OK or an error code.
 * @retval GOCA_OK  State restored.
 */
static LONG GocaRestoreCallFrame(GPS *c, const GOCA_CALL_FRAME *pFrame)
{
    XFORM xf;

    /* Restore position */
    if (!GreSetCurrentPosition(c->hdc, &pFrame->ptlSavedPosition)) {
        return GocaGreError(c);
    }

    /* Restore arc parameters */
    if (!GreSetArcParameters(c->hdc, &pFrame->apSavedArcParams)) {
        return GocaGreError(c);
    }

    /* Restore model transform */
    xf.fxM11 = pFrame->xformSavedModel.fxM11;
    xf.fxM12 = pFrame->xformSavedModel.fxM12;
    xf.fxM21 = pFrame->xformSavedModel.fxM21;
    xf.fxM22 = pFrame->xformSavedModel.fxM22;
    xf.lM41  = pFrame->xformSavedModel.lM41;
    xf.lM42  = pFrame->xformSavedModel.lM42;
    if (!GreSetModelXform(c->hdc, &xf, SX_OVERWRITE)) {
        return GocaGreError(c);
    }

    /* Restore pick identifier */
    c->lPickId = pFrame->lSavedPickId;

    /* Restore attribute bundles */
    if (!GreSetAttributes(c->hdc, PRIM_LINE,
                          (ULONG)pFrame->usLineDefs, (ULONG)LINE_ATTRIBUTES,
                          (PBUNDLE)&pFrame->lbSaved)) {
        return GocaGreError(c);
    }
    if (!GreSetAttributes(c->hdc, PRIM_CHAR,
                          (ULONG)pFrame->usCharDefs, (ULONG)CHAR_ATTRIBUTES,
                          (PBUNDLE)&pFrame->cbSaved)) {
        return GocaGreError(c);
    }
    if (!GreSetAttributes(c->hdc, PRIM_MARKER,
                          (ULONG)pFrame->usMarkerDefs, (ULONG)MARKER_ATTRIBUTES,
                          (PBUNDLE)&pFrame->mbSaved)) {
        return GocaGreError(c);
    }
    if (!GreSetAttributes(c->hdc, PRIM_AREA,
                          (ULONG)pFrame->usAreaDefs, (ULONG)AREA_ATTRIBUTES,
                          (PBUNDLE)&pFrame->abSaved)) {
        return GocaGreError(c);
    }
    if (!GreSetAttributes(c->hdc, PRIM_IMAGE,
                          (ULONG)pFrame->usImageDefs, (ULONG)IMAGE_ATTRIBUTES,
                          (PBUNDLE)&pFrame->ibSaved)) {
        return GocaGreError(c);
    }

    /* Restore drawing process controls and parser state */
    c->coordSize   = pFrame->coordSizeSaved;
    c->coordEndian = pFrame->coordEndianSaved;
    c->uStackDepth = pFrame->uStackDepthSaved;
    c->bInImage    = pFrame->bInImageSaved;

    return GOCA_OK;
}

/*!
 * @brief Handle Begin Segment (X'70').
 *
 * Parses the Begin Segment introducer and registers the segment. Two
 * operand lengths are architected: X'04' carries SEGID only, X'0C' adds
 * FLAG1, FLAG2, SEGL and P/SNAME. In the short form the segment
 * properties come from the current initial segment attributes.
 *
 * FLAG1 carries visibility, detectability, highlighting, their
 * propagation, DYNAMIC and FASTCH. FLAG2 carries CHAIN, CHPOS, PROLOG,
 * TRANSFORMABLE, APP and DATAFL. Bit numbering is MSB-first, so bit 0 is
 * 0x80. CHAIN is B'0' for a chained segment and B'1' for an unchained one.
 * NAME and SEGL are native-width fields and follow coordEndian.
 *
 * SEGL gives the length of the segment data. A zero SEGL means the data
 * ends at an explicit End Segment order, which is how GDDM delimits a
 * segment on GSPUT. The orders of a chained segment follow the
 * introducer in the stream and are processed by the main loop; the data
 * of an unchained segment is skipped by advancing the stream position.
 * A repeated NAME redefines the segment, APP=B'11' continues it.
 *
 * @param [in,out] c Parser context.
 * @param [in]     p Pointer to the order (code X'70', length, operands).
 * @return GOCA_OK or an exception code.
 * @retval GOCA_OK                 Segment registered.
 * @retval GOCA_EC_INVALID_LENGTH  LENGTH is neither X'04' nor X'0C'.
 * @retval GOCA_EC_TRUNCATED_ORDER SEGL exceeds the remaining stream.
 * @retval GOCA_EC_STACK_OVERFLOW  Segment table is full.
 */
static LONG DoBeginSegment(GPS *c, const BYTE *p)
{
    ULONG   len = p[1];
    ULONG   segId;
    ULONG   cbSegData;
    UCHAR   fbFlag1, fbFlag2;
    BOOL    bChained, bAppend;
    const BYTE *pStart;
    const BYTE *pEnd;
    ULONG   cbAvail, cbWalk, i;
    GOCA_SEGMENT *pSeg;

    GocaCallEnter("p=%p, len=%u", p, (unsigned)len);

    if (len != GBSEG_LENGTH_SHORT && len != GBSEG_LENGTH) {
        GOCA_RETURN_ERROR(GOCA_EC_INVALID_LENGTH);
    }

    if (c->coordEndian == GOCA_ENDIAN_LE) {
        segId = ((ULONG)p[5] << 24) | ((ULONG)p[4] << 16) |
                ((ULONG)p[3] << 8)  |  (ULONG)p[2];
    } else {
        segId = GocaGetU32(p + 2);
    }

    fbFlag1   = 0;
    fbFlag2   = 0;
    cbSegData = 0;
    if (len == GBSEG_LENGTH) {
        fbFlag1 = p[6];
        fbFlag2 = p[7];
        if (c->coordEndian == GOCA_ENDIAN_LE) {
            cbSegData = ((ULONG)p[9] << 8) | (ULONG)p[8];
        } else {
            cbSegData = GocaGetU16(p + 8);
        }
    }

    /* FLAG2: CHAIN bit 0 = 0x80 (B'1' = unchained) */
    bChained = (fbFlag2 & GBSEG_CHAIN) == 0;
    bAppend  = (fbFlag2 & GBSEG_APP) == GBSEG_APP_APPEND;

    pStart  = p + 2u + len;
    cbAvail = c->cbStream - (c->uPos + 2u + len);

    if (cbSegData > cbAvail) {
        GOCA_RETURN_ERROR(GOCA_EC_TRUNCATED_ORDER);
    }

    /* A zero SEGL means the data ends at an explicit End Segment order */
    if (cbSegData == 0) {
        pEnd = pStart;
        while (pEnd < c->pbStream + c->cbStream) {
            if (pEnd[0] == OCODE_GESEG) {
                break;
            }
            cbWalk = GocaOrderLength(pEnd,
                       c->cbStream - (ULONG)(pEnd - c->pbStream));
            if (cbWalk == 0) {
                break;
            }
            pEnd += cbWalk;
        }
        cbSegData = (ULONG)(pEnd - pStart);
    }

    pSeg = NULL;
    if (!bAppend) {
        for (i = 0; i < c->cSegments; i++) {
            if (c->aSegments[i].id == segId) {
                pSeg = &c->aSegments[i];
                break;
            }
        }
    }
    if (pSeg == NULL) {
        if (c->cSegments >= GOCA_MAX_SEGMENTS) {
            GOCA_RETURN_ERROR(GOCA_EC_STACK_OVERFLOW);
        }
        pSeg = &c->aSegments[c->cSegments];
        c->cSegments++;
    }

    pSeg->id             = segId;
    pSeg->pbOrders       = (PBYTE)pStart;
    pSeg->cbOrders       = cbSegData;
    pSeg->bChained       = bChained;
    pSeg->bDefined       = TRUE;
    pSeg->fbFlag1        = fbFlag1;
    pSeg->fbFlag2        = fbFlag2;
    pSeg->bVisible       = (fbFlag1 & GBSEG_INVISIBLE) == 0;
    pSeg->bPropVisible   = (fbFlag1 & GBSEG_PROPINV) != 0;
    pSeg->bDetectable    = (fbFlag1 & GBSEG_PICK) != 0;
    pSeg->bPropDetect    = (fbFlag1 & GBSEG_PROPICK) != 0;
    pSeg->bHighlight     = (fbFlag1 & GBSEG_HILITE) != 0;
    pSeg->bPropHighlight = (fbFlag1 & GBSEG_PROPHI) != 0;
    pSeg->bDynamic       = (fbFlag1 & GBSEG_DYNAMIC) != 0;
    pSeg->bFastChain     = (fbFlag1 & GBSEG_FASTCH) != 0;
    pSeg->uchChPos       = (UCHAR)((fbFlag2 & GBSEG_CHPOS) >> 5);
    pSeg->bProlog        = (fbFlag2 & GBSEG_PROLOG) != 0;
    pSeg->bTransformable = (fbFlag2 & GBSEG_TRANSFORMABLE) != 0;
    pSeg->uchApp         = (UCHAR)((fbFlag2 & GBSEG_APP) >> 1);
    pSeg->bDataFlag      = (fbFlag2 & GBSEG_DATAFL) != 0;

    /* An unchained segment is not part of the chain: step over its data
       so the main loop does not execute it. */
    if (!bChained) {
        c->uPos += cbSegData;
    }

    /* A chained segment with the PROLOG bit opens the prolog section. */
    if (bChained && pSeg->bProlog) {
        c->bInProlog = TRUE;
    }

    GocaTrace("[GOCA]   GBSEG: id=%lu flag1=%02X flag2=%02X chained=%d prolog=%d app=%u segl=%lu\n",
              (unsigned long)segId, (unsigned)fbFlag1, (unsigned)fbFlag2,
              (int)bChained, (int)pSeg->bProlog, (unsigned)pSeg->uchApp,
              (unsigned long)cbSegData);

    GocaCallResult("GOCA_OK (segId=%lu, chained=%d, cb=%lu)",
                   (unsigned long)segId, (int)bChained,
                   (unsigned long)cbSegData);
    return GOCA_OK;
}

/*!
 * @brief Handle Call Segment (X'07').
 *
 * Looks up the segment by SEGID, saves the current state, executes the
 * segment orders (recursively) and restores the state. The operand is a
 * reserved halfword followed by the segment identifier; the identifier
 * is a native-width field and follows coordEndian. An image definition
 * cannot span segments, so the called segment starts with no image
 * bracket and allocates its own raster buffer; a buffer left open on
 * return is released.
 *
 * @param [in] c Parser context.
 * @param [in] p Pointer to the order (code X'07', length X'06', operands).
 * @return GOCA_OK or an error code.
 * @retval GOCA_OK                      Segment executed and state restored.
 * @retval GOCA_EC_INVALID_LENGTH       LENGTH is not 6.
 * @retval GOCA_EC_RESERVED_NOT_ZERO    Reserved halfword is not zero.
 * @retval GOCA_EC_INVALID_SEGMENT_NAME Segment identifier is not registered.
 * @retval GOCA_EC_STACK_OVERFLOW       Call depth limit reached.
 */
static LONG DoCallSegment(GPS *c, const BYTE *p)
{
    ULONG   len = p[1];
    ULONG   segId;
    GOCA_SEGMENT *pSeg;
    LONG    rc;
    GPS segCtx;

    GocaCallEnter("p=%p, len=%u", p, (unsigned)len);

    if (len != 6) {
        GOCA_RETURN_ERROR(GOCA_EC_INVALID_LENGTH);
    }

    /* sReserved at p[2..3], idSegment at p[4..7] */
    if (p[2] != 0 || p[3] != 0) {
        GOCA_RETURN_ERROR(GOCA_EC_RESERVED_NOT_ZERO);
    }

    if (c->coordEndian == GOCA_ENDIAN_LE) {
        segId = ((ULONG)p[7] << 24) | ((ULONG)p[6] << 16) |
                ((ULONG)p[5] << 8)  |  (ULONG)p[4];
    } else {
        segId = GocaGetU32(p + 4);
    }

    /* Look up the segment */
    pSeg = GocaFindSegment(c, segId);
    if (pSeg == NULL) {
        GOCA_RETURN_ERROR(GOCA_EC_INVALID_SEGMENT_NAME);
    }

    /* Check recursion depth */
    if (c->uCallDepth >= GOCA_MAX_SEGMENT_DEPTH) {
        GOCA_RETURN_ERROR(GOCA_EC_STACK_OVERFLOW);
    }

    /* Save current state into the call stack */
    rc = GocaSaveCallFrame(c, &c->aCallStack[c->uCallDepth]);
    if (rc != GOCA_OK) {
        GOCA_RETURN_ERROR(rc);
    }
    c->uCallDepth++;

    /* Create a temporary context for the called segment */
    segCtx = *c;
    segCtx.pbStream = pSeg->pbOrders;
    segCtx.cbStream = pSeg->cbOrders;
    segCtx.uCallDepth = c->uCallDepth;
    segCtx.bInSegmentDefinition = FALSE;

    /* An image definition cannot span segments: the called segment starts
       with no image bracket and allocates its own buffer. */
    segCtx.bInImage          = FALSE;
    segCtx.pbImageData       = NULL;
    segCtx.usImageWidth      = 0;
    segCtx.usImageHeight     = 0;
    segCtx.usImageCurrentRow = 0;
    segCtx.cbImageRowBytes   = 0;
    segCtx.cbImageStride     = 0;
    segCtx.hbmImage          = NULL;

    /* Execute the segment */
    rc = GocaParseStream(&segCtx);

    /* Release an image buffer left open by the called segment */
    if (segCtx.pbImageData) {
        DosFreeMem(segCtx.pbImageData);
        segCtx.pbImageData = NULL;
    }

    if (rc != GOCA_OK) {
        c->uCallDepth--;
        GOCA_RETURN_ERROR(rc);
    }

    /* Restore state after return */
    c->uCallDepth--;
    rc = GocaRestoreCallFrame(c, &c->aCallStack[c->uCallDepth]);
    if (rc != GOCA_OK) {
        GOCA_RETURN_ERROR(rc);
    }

    GocaCallResult("GOCA_OK (segId=%lu)", (unsigned long)segId);
    return GOCA_OK;
}

/*!
 * @brief Attribute mask for a GSIA (ATYPE, PTYPE) pair.
 * Maps the GSIA attribute type (color, background color, mix,
 * background mix) and primitive type (line, char, marker,
 * pattern/area, image) to the corresponding bundle attribute
 * mask (LBB_*, CBB_*, MBB_*, ABB_*, IBB_*).
 * @param [in] uchAType  GSIA attribute type: GSIA_COLOR, GSIA_BCOLOR,
 * GSIA_MIX or GSIA_BMIX.
 * @param [in] uchPType  GSIA primitive type: GSIA_LINE, GSIA_CHAR,
 * GSIA_MARKER, GSIA_PATTERN or GSIA_IMAGE.
 * @return The single bundle attribute mask for the pair.
 * @retval 0  ATYPE or PTYPE is out of the supported range.
 */
static USHORT GocaSiaAttrMask(UCHAR uchAType, UCHAR uchPType)
{
static const USHORT aColor[6]  = {0, LBB_COLOR,      CBB_COLOR,      MBB_COLOR,      ABB_COLOR,      IBB_COLOR};
static const USHORT aBColor[6] = {0, LBB_BACK_COLOR,  CBB_BACK_COLOR,  MBB_BACK_COLOR,  ABB_BACK_COLOR,  IBB_BACK_COLOR};
static const USHORT aMix[6]    = {0, LBB_MIX_MODE,    CBB_MIX_MODE,    MBB_MIX_MODE,    ABB_MIX_MODE,    IBB_MIX_MODE};
static const USHORT aBMix[6]   = {0, LBB_BACK_MIX_MODE, CBB_BACK_MIX_MODE, MBB_BACK_MIX_MODE, ABB_BACK_MIX_MODE, IBB_BACK_MIX_MODE};
if (uchPType < GSIA_LINE || uchPType > GSIA_IMAGE) return 0;
switch (uchAType) {
case GSIA_COLOR:  return aColor[uchPType];
case GSIA_BCOLOR: return aBColor[uchPType];
case GSIA_MIX:    return aMix[uchPType];
case GSIA_BMIX:   return aBMix[uchPType];
default:          return 0;
}
}
/*!
@brief GRE primitive type for a GSIA PTYPE.
Maps the GSIA primitive type to the PRIM_* constant used by
GreSetAttributes / GreGetAttributes. GSIA_PATTERN maps to
PRIM_AREA: in GOCA the pattern attributes live in the area
bundle.
@param [in] uchPType  GSIA primitive type: GSIA_LINE, GSIA_CHAR,
GSIA_MARKER, GSIA_PATTERN or GSIA_IMAGE.
@return The PRIM_* value for the primitive type.
@retval PRIM_LINE    GSIA_LINE.
@retval PRIM_CHAR    GSIA_CHAR.
@retval PRIM_MARKER  GSIA_MARKER.
@retval PRIM_AREA    GSIA_PATTERN.
@retval PRIM_IMAGE   GSIA_IMAGE.
@retval 0            PTYPE is out of the supported range.
*/
static ULONG GocaSiaPrim(UCHAR uchPType)
{
switch (uchPType) {
case GSIA_LINE:    return PRIM_LINE;
case GSIA_CHAR:    return PRIM_CHAR;
case GSIA_MARKER:  return PRIM_MARKER;
case GSIA_PATTERN: return PRIM_AREA;
case GSIA_IMAGE:   return PRIM_IMAGE;
default:           return 0;
}
}
/*!
@brief GSIA (0x14) / GPSIA (0x54) Set Individual Attribute.
Layout per os2tk45 pmgpi and pmord.h (ORDER_GSIA):
(len, atype, ptype, flags, val)
Sets exactly one attribute (color, background color, mix, or background
mix) of exactly one primitive type (line, char, marker, pattern/area,
image). flags bit 0 (0x80) DEFAULT selects the drawing default and VAL
is ignored; bit 1 (0x40) SPEC marks VAL as a special colour value
(colours only); bits 2-7 (0x3F) are reserved and must be zero.
VAL is GINDATT: for ATYPE color/background color it is GINDEX3 (3 bytes,
big-endian, direct colour-table index or special value); for ATYPE
mix/background mix it is GUCHAR (1 byte, mix mode).
Special colour values: GSIA_BLACK 1, GSIA_WHITE 2, GSIA_ONES 4,
GSIA_ZEROES 5. 1 and 2 map to CLR_BLACK/CLR_WHITE (confirmed); 4 and 5
map to CLR_TRUE/CLR_FALSE by the -n rule, pending the same confirmation
as GSICOL.
The drawing default is selected by placing the attribute mask in both
flDefsMask and flAttrsMask; the bundle field is then not read by the
engine.
@param [in] c  GOCA context.
@param [in] p  Pointer to the order.
@return GOCA_OK or an exception code.
@retval GOCA_OK                    Order processed.
@retval GOCA_EC_INVALID_LENGTH     Operand length incorrect for ATYPE.
@retval GOCA_EC_RESERVED_NOT_ZERO  Reserved flag bits non-zero.
@retval GOCA_EC_INVALID_ATTR_VALUE ATYPE or PTYPE out of range, or
                                   unknown special value.
*/
static LONG DoSetIndividualAttribute(GPS *c, const BYTE *p)
{
    UCHAR        uchAType, uchPType, fbFlags;
    USHORT       usMask;
    ULONG        ulPrim, ulVal;
    ULONG        flDefs = 0UL;
    LONG         lColorVal = 0;
    USHORT       usMixVal = 0;
    BOOL         bDefault, bSpecial;
    LINEBUNDLE   lb;
    CHARBUNDLE   cb;
    MARKERBUNDLE mb;
    AREABUNDLE   ab;
    IMAGEBUNDLE  ib;
    PBUNDLE      pbun;

    GocaCallEnter("p=%p", p);

    uchAType = p[2];
    if (uchAType == GSIA_COLOR || uchAType == GSIA_BCOLOR) {
        if (p[1] != 6u) {
            GOCA_RETURN_ERROR(GOCA_EC_INVALID_LENGTH);
        }
    } else {
        if (p[1] != 4u) {
            GOCA_RETURN_ERROR(GOCA_EC_INVALID_LENGTH);
        }
    }

    uchPType = p[3];
    fbFlags  = p[4];

    if ((fbFlags & 0x3Fu) != 0) {
        GOCA_RETURN_ERROR(GOCA_EC_RESERVED_NOT_ZERO);
    }

    usMask = GocaSiaAttrMask(uchAType, uchPType);
    ulPrim = GocaSiaPrim(uchPType);
    if (usMask == 0 || ulPrim == 0) {
        GOCA_RETURN_ERROR(GOCA_EC_INVALID_ATTR_VALUE);
    }

    bDefault = (fbFlags & GSIA_DEFAULT) != 0;
    bSpecial = (fbFlags & GSIA_SPECIAL) != 0;

    if (uchAType == GSIA_COLOR || uchAType == GSIA_BCOLOR) {
        /* GINDEX3: 3 bytes, big-endian */
        ulVal = ((ULONG)p[5] << 16) | ((ULONG)p[6] << 8) | (ULONG)p[7];
        lColorVal = (LONG)ulVal;
        if (bSpecial) {
            switch (lColorVal) {
            case GSIA_BLACK:  lColorVal = CLR_BLACK; break;
            case GSIA_WHITE:  lColorVal = CLR_WHITE; break;
            case GSIA_ONES:   lColorVal = CLR_TRUE;  break; /* -n rule, see GSICOL */
            case GSIA_ZEROES: lColorVal = CLR_FALSE; break; /* -n rule, see GSICOL */
            default:
                GOCA_RETURN_ERROR(GOCA_EC_INVALID_ATTR_VALUE);
            }
        }
    } else {
        /* GUCHAR: 1 byte at p[5] */
        ulVal = (ULONG)p[5];
        usMixVal = (USHORT)p[5];
    }

    switch (uchPType) {
    case GSIA_LINE:
        switch (uchAType) {
        case GSIA_COLOR:  lb.lColor        = bDefault ? 0 : lColorVal; break;
        case GSIA_BCOLOR: lb.lBackColor    = bDefault ? 0 : lColorVal; break;
        case GSIA_MIX:    lb.usMixMode     = bDefault ? 0 : usMixVal;  break;
        case GSIA_BMIX:   lb.usBackMixMode = bDefault ? 0 : usMixVal;  break;
        }
        pbun = (PBUNDLE)&lb;
        break;
    case GSIA_CHAR:
        switch (uchAType) {
        case GSIA_COLOR:  cb.lColor        = bDefault ? 0 : lColorVal; break;
        case GSIA_BCOLOR: cb.lBackColor    = bDefault ? 0 : lColorVal; break;
        case GSIA_MIX:    cb.usMixMode     = bDefault ? 0 : usMixVal;  break;
        case GSIA_BMIX:   cb.usBackMixMode = bDefault ? 0 : usMixVal;  break;
        }
        pbun = (PBUNDLE)&cb;
        break;
    case GSIA_MARKER:
        switch (uchAType) {
        case GSIA_COLOR:  mb.lColor        = bDefault ? 0 : lColorVal; break;
        case GSIA_BCOLOR: mb.lBackColor    = bDefault ? 0 : lColorVal; break;
        case GSIA_MIX:    mb.usMixMode     = bDefault ? 0 : usMixVal;  break;
        case GSIA_BMIX:   mb.usBackMixMode = bDefault ? 0 : usMixVal;  break;
        }
        pbun = (PBUNDLE)&mb;
        break;
    case GSIA_PATTERN:
        switch (uchAType) {
        case GSIA_COLOR:  ab.lColor        = bDefault ? 0 : lColorVal; break;
        case GSIA_BCOLOR: ab.lBackColor    = bDefault ? 0 : lColorVal; break;
        case GSIA_MIX:    ab.usMixMode     = bDefault ? 0 : usMixVal;  break;
        case GSIA_BMIX:   ab.usBackMixMode = bDefault ? 0 : usMixVal;  break;
        }
        pbun = (PBUNDLE)&ab;
        break;
    default: /* GSIA_IMAGE */
        switch (uchAType) {
        case GSIA_COLOR:  ib.lColor        = bDefault ? 0 : lColorVal; break;
        case GSIA_BCOLOR: ib.lBackColor    = bDefault ? 0 : lColorVal; break;
        case GSIA_MIX:    ib.usMixMode     = bDefault ? 0 : usMixVal;  break;
        case GSIA_BMIX:   ib.usBackMixMode = bDefault ? 0 : usMixVal;  break;
        }
        pbun = (PBUNDLE)&ib;
        break;
    }

    if (bDefault) {
        flDefs = usMask;
    }

    GocaTrace("[GOCA]   GSIA: atype=%u ptype=%u val=%06lX default=%u special=%u mask=%04X\n",
              (unsigned)uchAType, (unsigned)uchPType, (unsigned long)ulVal,
              (unsigned)bDefault, (unsigned)bSpecial, (unsigned)usMask);

    GreSetAttributes(c->hdc, ulPrim, flDefs, usMask, pbun);

    GocaCallResult("GOCA_OK");
    return GOCA_OK;
}

/*!
@brief GSTM (0x24) / GPSTM (0x64) Set Model Transform.
Layout per os2tk45 pmgpi and pmord.h (ORDERS_GSTM / ORDERL_GSTM):
(len, res, flags, mask, mx[n])
res must be zero. flags bits 0-5 (0xFC) are reserved and must be zero;
bits 6-7 (0x03) carry CM, the matrix control: B'00' unity, B'01'
concatenate after, B'10' concatenate before, B'11' overwrite. The CM
values coincide with SX_UNITY, SX_CAT_AFTER, SX_CAT_BEFORE and
SX_OVERWRITE, so CM is passed to GreSetModelXform unchanged.
mask is a 16-bit load mask, high byte first, one bit per matrix element
in row-major order M11 (0x8000) through M44 (0x0001). mx[] holds one
GROSOL value per set bit, in that order; n is the number of set bits and
LEN is 4 + n * coordSize.
The six two-dimensional elements M11, M12, M21, M22, M41 and M42 map to
the XFORM fields of the same name; the linear part is converted to
FIXED with MAKEFIXED(v, 0) and the translation is passed as LONG. The
remaining ten elements address three-dimensional components that have
no counterpart in the two-dimensional XFORM: they are consumed from the
stream and discarded. Elements absent from mask retain their current
value, so the order modifies the current transform as stated in the
os2tk45 Remarks.
@param [in] c  GOCA context.
@param [in] p  Pointer to the order.
@return GOCA_OK or an exception code.
@retval GOCA_OK                    Order processed.
@retval GOCA_EC_INVALID_LENGTH     Operand length inconsistent with mask.
@retval GOCA_EC_RESERVED_NOT_ZERO  Reserved byte or flag bits non-zero.
@see os2tk45 pmgpi, "Set Model Transform (GSTM) Order".
@see EDM2, "GreSetModelXform" / "GreGetModelXform".
*/
static LONG DoSetModelTransform(GPS *c, const BYTE *p)
{
    UCHAR  uchRes, fbFlags;
    USHORT fsMask, usBit;
    ULONG  len, nValues, off, i;
    LONG   flOptions;
    LONG   alValue[6];
    BOOL   abPresent[6];
    XFORM  xf;

    GocaCallEnter("p=%p", p);

    len = p[1];
    if (len < 4u) {
        GOCA_RETURN_ERROR(GOCA_EC_INVALID_LENGTH);
    }

    uchRes  = p[2];
    fbFlags = p[3];
    if (uchRes != 0 || (fbFlags & 0xFCu) != 0) {
        GOCA_RETURN_ERROR(GOCA_EC_RESERVED_NOT_ZERO);
    }

    /* MASK: GBIT16, high byte first */
    fsMask = GocaGetU16(p + 4);

    nValues = 0;
    for (i = 0; i < 16u; i++) {
        if (fsMask & (USHORT)(0x8000u >> i)) {
            nValues++;
        }
    }
    if (len != 4u + nValues * (ULONG)c->coordSize) {
        GOCA_RETURN_ERROR(GOCA_EC_INVALID_LENGTH);
    }

    /* Current transform is the base for elements absent from MASK */
    if (!GreGetModelXform(c->hdc, &xf)) {
        GOCA_RETURN_ERROR(GocaGreError(c));
    }

    for (i = 0; i < 6u; i++) {
        abPresent[i] = FALSE;
        alValue[i]   = 0;
    }

    /* MX: one GROSOL per set bit, M11 first */
    off = 6;
    for (i = 0; i < 16u; i++) {
        LONG lVal;
        usBit = (USHORT)(0x8000u >> i);
        if (!(fsMask & usBit)) {
            continue;
        }
        lVal = GocaGetCoord(c, p + off);
        off += (ULONG)c->coordSize;
        switch (usBit) {
        case GSTM_M11: alValue[0] = lVal; abPresent[0] = TRUE; break;
        case GSTM_M12: alValue[1] = lVal; abPresent[1] = TRUE; break;
        case GSTM_M21: alValue[2] = lVal; abPresent[2] = TRUE; break;
        case GSTM_M22: alValue[3] = lVal; abPresent[3] = TRUE; break;
        case GSTM_M41: alValue[4] = lVal; abPresent[4] = TRUE; break;
        case GSTM_M42: alValue[5] = lVal; abPresent[5] = TRUE; break;
        default:
            /* No two-dimensional counterpart: consumed and discarded */
            break;
        }
    }

    if (abPresent[0]) xf.fxM11 = MAKEFIXED(alValue[0], 0);
    if (abPresent[1]) xf.fxM12 = MAKEFIXED(alValue[1], 0);
    if (abPresent[2]) xf.fxM21 = MAKEFIXED(alValue[2], 0);
    if (abPresent[3]) xf.fxM22 = MAKEFIXED(alValue[3], 0);
    if (abPresent[4]) xf.lM41  = alValue[4];
    if (abPresent[5]) xf.lM42  = alValue[5];

    /* CM occupies the two low bits and equals SX_* */
    flOptions = (LONG)(fbFlags & 0x03u);

    GocaTrace("[GOCA]   GSTM: mask=%04X cm=%ld n=%lu\n",
              (unsigned)fsMask, (long)flOptions, (unsigned long)nValues);

    if (!GreSetModelXform(c->hdc, &xf, flOptions)) {
        GOCA_RETURN_ERROR(GocaGreError(c));
    }

    GocaCallResult("GOCA_OK");
    return GOCA_OK;
}

/*!
@brief GSVW (0x27) / GPSVW (0x67) Set Viewing Window.
Layout per os2tk45 pmgpi:
(len, flag, mask, ww[n])
flag bit 0 (0x80) REPLACE: B'1' replaces the current viewing window
with the specified boundaries; B'0' intersects the specified
boundaries with the current window. flag bits 1-7 (0x7F) are
reserved and must be zero.
mask bits select which window boundaries are present in ww[]:
XL (0x20), XR (0x10), YB (0x08), YT (0x04). mask bits 0-1 (0xC0)
and 6-7 (0x03) are reserved and must be zero.
ww[] contains n GROSOL values in the order XL, XR, YB, YT, where n
is the number of set bits in mask. n = (LEN - 2) / coordSize.
Boundaries not specified in mask retain their current value.
The viewing window is mapped to GreSetViewingLimits (model-space
clip rectangle, EDM2).
@param [in] c  GOCA context.
@param [in] p  Pointer to the order.
@return GOCA_OK or an exception code.
@retval GOCA_OK                    Order processed.
@retval GOCA_EC_INVALID_LENGTH     Operand length inconsistent with mask.
@retval GOCA_EC_RESERVED_NOT_ZERO  Reserved flag or mask bits non-zero.
@see os2tk45 pmgpi, "Set Viewing Window (GSVW) Order".
@see EDM2, "GreSetViewingLimits".
*/
static LONG DoSetViewingWindow(GPS *c, const BYTE *p)
{
    UCHAR  fbFlag, fbMask;
    ULONG  nValues, off, len;
    RECTL  rclCur, rclNew;
    BOOL   bReplace;

    GocaCallEnter("p=%p", p);

    len    = p[1];
    fbFlag = p[2];
    fbMask = p[3];

    if ((fbFlag & 0x7Fu) != 0) {
        GOCA_RETURN_ERROR(GOCA_EC_RESERVED_NOT_ZERO);
    }
    if ((fbMask & 0xC3u) != 0) {
        GOCA_RETURN_ERROR(GOCA_EC_RESERVED_NOT_ZERO);
    }

    /* Count window values from mask bits */
    nValues = 0;
    if (fbMask & 0x20u) nValues++;
    if (fbMask & 0x10u) nValues++;
    if (fbMask & 0x08u) nValues++;
    if (fbMask & 0x04u) nValues++;

    if (len != 2u + nValues * (ULONG)c->coordSize) {
        GOCA_RETURN_ERROR(GOCA_EC_INVALID_LENGTH);
    }

    bReplace = (fbFlag & GSVW_REPLACE) != 0;

    /* Get current viewing limits as the base */
    GreGetViewingLimits(c->hdc, &rclCur);
    rclNew = rclCur;

    /* Read window values in order XL, XR, YB, YT */
    off = 4;
    if (fbMask & 0x20u) {
        LONG xl = GocaGetCoord(c, p + off);
        off += (ULONG)c->coordSize;
        if (bReplace) {
            rclNew.xLeft = xl;
        } else {
            if (xl > rclNew.xLeft) rclNew.xLeft = xl;
        }
    }
    if (fbMask & 0x10u) {
        LONG xr = GocaGetCoord(c, p + off);
        off += (ULONG)c->coordSize;
        if (bReplace) {
            rclNew.xRight = xr;
        } else {
            if (xr < rclNew.xRight) rclNew.xRight = xr;
        }
    }
    if (fbMask & 0x08u) {
        LONG yb = GocaGetCoord(c, p + off);
        off += (ULONG)c->coordSize;
        if (bReplace) {
            rclNew.yBottom = yb;
        } else {
            if (yb > rclNew.yBottom) rclNew.yBottom = yb;
        }
    }
    if (fbMask & 0x04u) {
        LONG yt = GocaGetCoord(c, p + off);
        off += (ULONG)c->coordSize;
        if (bReplace) {
            rclNew.yTop = yt;
        } else {
            if (yt < rclNew.yTop) rclNew.yTop = yt;
        }
    }

    GocaTrace("[GOCA]   GSVW: (%ld,%ld)-(%ld,%ld) mask=%02X replace=%d\n",
              (long)rclNew.xLeft, (long)rclNew.yBottom,
              (long)rclNew.xRight, (long)rclNew.yTop,
              (unsigned)fbMask, (int)bReplace);

    if (!GreSetViewingLimits(c->hdc, &rclNew)) {
        GOCA_RETURN_ERROR(GocaGreError(c));
    }

    GocaCallResult("GOCA_OK");
    return GOCA_OK;
}

/*!
 * @brief GSSB (0x32) Set Segment Boundary.
 *
 * Layout per os2tk45 pmgpi and pmord.h (ORDERS_GSSB / ORDERL_GSSB):
 * (len, res, mask, bb[n])
 *
 * res must be zero. mask is a single byte: bits 0-1 (0xC0) are RES1 and
 * bits 6-7 (0x03) are RES2, both must be zero; XL (0x20), XR (0x10),
 * YB (0x08) and YT (0x04) select which boundaries are present in bb[].
 * bb[] holds one GROSOL value per set bit in the order XL, XR, YB, YT;
 * n is the number of set bits and LEN is 2 + n * coordSize.
 *
 * The order is valid only in a root-segment prolog. A root segment spans
 * the whole device context, so its declared maximum extent is the
 * graphics field of that DC: GreSetGraphicsField applies it and
 * GreGetGraphicsField supplies the boundaries absent from mask.
 *
 * GreSetGraphicsField raises an error when xLeft exceeds xRight or
 * yBottom exceeds yTop, so the rectangle is normalised before the call.
 * Its boundaries are inclusive; by default no clipping is performed.
 *
 * @param [in] c  GOCA context.
 * @param [in] p  Pointer to the order.
 * @return GOCA_OK or an exception code.
 * @retval GOCA_OK                     Order processed.
 * @retval GOCA_EC_INVALID_LENGTH      Operand length inconsistent with mask.
 * @retval GOCA_EC_RESERVED_NOT_ZERO   Reserved byte or mask bits non-zero.
 * @retval GOCA_EC_SEGCHAR_OUTSIDE_PROLOG Order outside a root-segment prolog.
 * @see os2tk45 pmgpi, "Set Segment Boundary (GSSB) Order".
 * @see EDM2, "GreSetGraphicsField" / "GreGetGraphicsField".
 */
static LONG DoSetSegmentBoundary(GPS *c, const BYTE *p)
{
    UCHAR  uchRes, fbMask;
    ULONG  len, nValues, off;
    RECTL  rcl;

    GocaCallEnter("p=%p", p);

    /* Valid only in a root-segment prolog: a called segment has no
       boundary of its own, and outside a prolog the order is invalid. */
    if (c->uCallDepth != 0 || !c->bInProlog) {
        GOCA_RETURN_ERROR(GOCA_EC_SEGCHAR_OUTSIDE_PROLOG);
    }

    len = p[1];
    if (len < 2u) {
        GOCA_RETURN_ERROR(GOCA_EC_INVALID_LENGTH);
    }

    uchRes = p[2];
    fbMask = p[3];
    if (uchRes != 0 || (fbMask & 0xC3u) != 0) {
        GOCA_RETURN_ERROR(GOCA_EC_RESERVED_NOT_ZERO);
    }

    /* Count boundary values from mask bits */
    nValues = 0;
    if (fbMask & GSSB_XLEFT)   nValues++;
    if (fbMask & GSSB_XRIGHT)  nValues++;
    if (fbMask & GSSB_YBOTTOM) nValues++;
    if (fbMask & GSSB_YTOP)    nValues++;

    if (len != 2u + nValues * (ULONG)c->coordSize) {
        GOCA_RETURN_ERROR(GOCA_EC_INVALID_LENGTH);
    }

    /* Current graphics field is the base for boundaries absent from MASK */
    if (!GreGetGraphicsField(c->hdc, &rcl)) {
        GOCA_RETURN_ERROR(GocaGreError(c));
    }

    /* Read boundary values in order XL, XR, YB, YT */
    off = 4;
    if (fbMask & GSSB_XLEFT) {
        rcl.xLeft = GocaGetCoord(c, p + off);
        off += (ULONG)c->coordSize;
    }
    if (fbMask & GSSB_XRIGHT) {
        rcl.xRight = GocaGetCoord(c, p + off);
        off += (ULONG)c->coordSize;
    }
    if (fbMask & GSSB_YBOTTOM) {
        rcl.yBottom = GocaGetCoord(c, p + off);
        off += (ULONG)c->coordSize;
    }
    if (fbMask & GSSB_YTOP) {
        rcl.yTop = GocaGetCoord(c, p + off);
        off += (ULONG)c->coordSize;
    }

    /* GreSetGraphicsField rejects an inverted rectangle */
    if (rcl.xLeft > rcl.xRight) {
        LONG t = rcl.xLeft; rcl.xLeft = rcl.xRight; rcl.xRight = t;
    }
    if (rcl.yBottom > rcl.yTop) {
        LONG t = rcl.yBottom; rcl.yBottom = rcl.yTop; rcl.yTop = t;
    }

    GocaTrace("[GOCA]   GSSB: (%ld,%ld)-(%ld,%ld) mask=%02X\n",
              (long)rcl.xLeft, (long)rcl.yBottom,
              (long)rcl.xRight, (long)rcl.yTop, (unsigned)fbMask);

    if (!GreSetGraphicsField(c->hdc, &rcl)) {
        GOCA_RETURN_ERROR(GocaGreError(c));
    }

    GocaCallResult("GOCA_OK");
    return GOCA_OK;
}

/*!
 * @brief GSTV (0x31) Set Viewing Transform.
 *
 * Layout per os2tk45 pmgpi and pmord.h (ORDERS_GSTM / ORDERL_GSTM):
 * (len, res, flags, mask, mx[n])
 *
 * res must be zero. flags bits 0-4 (0xF8) are RES1 and bits 6-7 (0x03)
 * are RES2, both must be zero; bit 5 (0x04) carries CONTROL:
 * B'0' concatenates before the drawing default viewing transform,
 * B'1' concatenates before the current viewing transform.
 *
 * mask is a 16-bit load mask, high byte first, one bit per matrix
 * element in row-major order M11 (0x8000) through M44 (0x0001).
 * mx[] holds one value per set bit in that order; n is the number of
 * set bits and LEN is 4 + n * multiplierSize, where multiplierSize is
 * 4 for GOCA_COORD_LONG and 2 otherwise. Confirmed against a captured
 * GSTV pair: LONG LEN=0x1C with MASK=0xCC0C and M11=M22=0x00020000,
 * SHORT LEN=0x10 with the same mask and M11=M22=0x0200, both encoding
 * a uniform scale of 2.
 *
 * The values are fixed-point, not integers, and are read with
 * GocaGetMult: FIXED 16.16 for LONG, FIXED88 8.8 otherwise, in
 * coordEndian byte order. The six two-dimensional elements M11, M12,
 * M21, M22, M41 and M42 map to the XFORM fields of the same name; the
 * remaining ten address three-dimensional components with no
 * counterpart in the two-dimensional XFORM and are consumed from the
 * stream and discarded. Elements absent from mask retain their
 * current value.
 *
 * The drawing default viewing transform is identity, reset at the
 * start of every drawn segment and at the end of a root segment.
 * Concatenating before identity yields the supplied matrix itself, so
 * CONTROL B'0' maps to SX_OVERWRITE and B'1' to SX_CAT_BEFORE.
 *
 * A viewing transform order stored in a called segment would destroy
 * the transform pipeline and is ignored, so this handler returns
 * GOCA_OK without touching the DC when c->uCallDepth is non-zero.
 *
 * GSTV has no Push-and-Set form: 0x31 + 0x40 = 0x71 is GESEG.
 *
 * @param [in] c  GOCA context.
 * @param [in] p  Pointer to the order.
 * @return GOCA_OK or an exception code.
 * @retval GOCA_OK                    Order processed, or ignored inside a call.
 * @retval GOCA_EC_INVALID_LENGTH     Operand length inconsistent with mask.
 * @retval GOCA_EC_RESERVED_NOT_ZERO  Reserved byte or flag bits non-zero.
 * @see os2tk45 pmgpi, "Set Viewing Transform (GSTV) Order".
 * @see EDM2, "GreSetGlobalViewingXform" / "GreGetGlobalViewingXform".
 */
static LONG DoSetViewingTransform(GPS *c, const BYTE *p)
{
    UCHAR  uchRes, fbFlags;
    USHORT fsMask, usBit;
    ULONG  len, nValues, off, i, multSize;
    LONG   flOptions;
    FIXED  afxValue[6];
    BOOL   abPresent[6];
    XFORM  xf;

    GocaCallEnter("p=%p", p);

    /* A viewing transform order in a called segment is ignored. */
    if (c->uCallDepth != 0) {
        GocaCallResult("GOCA_OK (ignored in called segment)");
        return GOCA_OK;
    }

    len = p[1];
    if (len < 4u) {
        GOCA_RETURN_ERROR(GOCA_EC_INVALID_LENGTH);
    }

    uchRes  = p[2];
    fbFlags = p[3];
    if (uchRes != 0 || (fbFlags & 0xFBu) != 0) {
        GOCA_RETURN_ERROR(GOCA_EC_RESERVED_NOT_ZERO);
    }

    /* MASK: GBIT16, high byte first */
    fsMask = GocaGetU16(p + 4);

    nValues = 0;
    for (i = 0; i < 16u; i++) {
        if (fsMask & (USHORT)(0x8000u >> i)) {
            nValues++;
        }
    }

    multSize = (c->coordSize == GOCA_COORD_LONG) ? 4u : 2u;
    if (len != 4u + nValues * multSize) {
        GOCA_RETURN_ERROR(GOCA_EC_INVALID_LENGTH);
    }

    /* Current transform is the base for elements absent from MASK */
    if (!GreGetGlobalViewingXform(c->hdc, &xf)) {
        GOCA_RETURN_ERROR(GocaGreError(c));
    }

    for (i = 0; i < 6u; i++) {
        abPresent[i] = FALSE;
        afxValue[i]  = 0;
    }

    /* MX: one fixed-point value per set bit, M11 first */
    off = 6;
    for (i = 0; i < 16u; i++) {
        FIXED fxVal;
        usBit = (USHORT)(0x8000u >> i);
        if (!(fsMask & usBit)) {
            continue;
        }
        fxVal = GocaGetMult(c, p + off);
        off  += multSize;
        switch (usBit) {
        case GSTM_M11: afxValue[0] = fxVal; abPresent[0] = TRUE; break;
        case GSTM_M12: afxValue[1] = fxVal; abPresent[1] = TRUE; break;
        case GSTM_M21: afxValue[2] = fxVal; abPresent[2] = TRUE; break;
        case GSTM_M22: afxValue[3] = fxVal; abPresent[3] = TRUE; break;
        case GSTM_M41: afxValue[4] = fxVal; abPresent[4] = TRUE; break;
        case GSTM_M42: afxValue[5] = fxVal; abPresent[5] = TRUE; break;
        default:
            /* No two-dimensional counterpart: consumed and discarded */
            break;
        }
    }

    if (abPresent[0]) xf.fxM11 = afxValue[0];
    if (abPresent[1]) xf.fxM12 = afxValue[1];
    if (abPresent[2]) xf.fxM21 = afxValue[2];
    if (abPresent[3]) xf.fxM22 = afxValue[3];
    if (abPresent[4]) xf.lM41  = (LONG)FIXEDINT(afxValue[4]);
    if (abPresent[5]) xf.lM42  = (LONG)FIXEDINT(afxValue[5]);

    /* CONTROL B'0': before the identity drawing default = overwrite.
       CONTROL B'1': before the current viewing transform. */
    flOptions = (fbFlags & 0x04u) ? SX_CAT_BEFORE : SX_OVERWRITE;

    GocaTrace("[GOCA]   GSTV: mask=%04X control=%u flOpt=%ld n=%lu\n",
              (unsigned)fsMask, (unsigned)((fbFlags & 0x04u) != 0),
              (long)flOptions, (unsigned long)nValues);

    if (!GreSetGlobalViewingXform(c->hdc, &xf, flOptions)) {
        GOCA_RETURN_ERROR(GocaGreError(c));
    }

    GocaCallResult("GOCA_OK");
    return GOCA_OK;
}

/*!
 * @brief GESCP registered identifier GEBB_REGID (0x02), Escape Bitblt.
 *
 * Layout per pmord.h (ORDERL_GEBB, packed):
 * (flags, mix, cPoints, bmid, reserved, options, points[cPoints])
 * flags is one byte, mix two, cPoints one, bmid four, reserved four,
 * options four, then cPoints coordinate pairs of two 32-bit values
 * each. The fixed part is sixteen bytes, so the parameter block is
 * 16 + 8 * cPoints bytes and the enclosing order length is
 * 18 + 8 * cPoints. GEBB_LMP 29 is the capacity of a long-format
 * order, (255 - 2 - 16) / 8, not a permitted point count.
 *
 * All multi-byte fields follow coordEndian, as established for GBBLT
 * by a captured pair of orders. mix is passed to GreBitblt as lRop
 * and options as flOptions unchanged; the options field carries the
 * full flag set, including BLTMODE_SRC_BITMAP and BBO_TARGWORLD, not
 * only the compression field.
 *
 * cPoints is the number of coordinate pairs and is passed through
 * unchanged: two pairs address the destination rectangle only, three
 * give the source bottom-left corner for a copy between equal
 * rectangles, four give both rectangles in full. The permitted values
 * are 2, 3 and 4.
 *
 * reserved must be zero. flags is treated as reserved by analogy with
 * the FLAGS field of GBBLT, whose only architected value is zero; the
 * escape layout does not document it.
 *
 * BLTMODE_ATTRS_PRES is cleared before the call: the escape layout
 * carries no attribute block, so leaving the bit set would make the
 * engine dereference the NULL pBattrs.
 *
 * @param [in] c       GOCA context.
 * @param [in] p       Pointer to the first byte of the parameter block.
 * @param [in] cbParms Bytes in the parameter block.
 * @return GOCA_OK or an exception code.
 * @retval GOCA_OK                     Order processed.
 * @retval GOCA_EC_INVALID_LENGTH      Block shorter than the fixed part,
 *                                     cPoints outside 2..4, or length
 *                                     inconsistent with cPoints.
 * @retval GOCA_EC_RESERVED_NOT_ZERO   Reserved flags or reserved field
 *                                     non-zero.
 * @see pmord.h, ORDERL_GEBB.
 * @see EDM2, "GreBitblt".
 */
static LONG DoEscapeBitblt(GPS *c, const BYTE *p, ULONG cbParms)
{
    UCHAR  fbFlags, cPoints;
    USHORT usMix;
    ULONG  ulBmid, ulReserved, ulOptions, off, i;
    POINTL aptl[GEBB_LMP];
    LONG   lRc;
    BOOL   bLE = (c->coordEndian == GOCA_ENDIAN_LE);

    GocaCallEnter("p=%p, cbParms=%u", p, (unsigned)cbParms);

    /* The fixed part must be present before any field is read */
    if (cbParms < 16u) {
        GOCA_RETURN_ERROR(GOCA_EC_INVALID_LENGTH);
    }

    fbFlags = p[0];
    cPoints = p[3];

    if (bLE) {
        usMix      = (USHORT)(((USHORT)p[2] << 8) | p[1]);
        ulBmid     = ((ULONG)p[7]  << 24) | ((ULONG)p[6]  << 16) |
                     ((ULONG)p[5]  <<  8) |  (ULONG)p[4];
        ulReserved = ((ULONG)p[11] << 24) | ((ULONG)p[10] << 16) |
                     ((ULONG)p[9]  <<  8) |  (ULONG)p[8];
        ulOptions  = ((ULONG)p[15] << 24) | ((ULONG)p[14] << 16) |
                     ((ULONG)p[13] <<  8) |  (ULONG)p[12];
    } else {
        usMix      = GocaGetU16(p + 1);
        ulBmid     = GocaGetU32(p + 4);
        ulReserved = GocaGetU32(p + 8);
        ulOptions  = GocaGetU32(p + 12);
    }

    if (fbFlags != 0 || ulReserved != 0) {
        GOCA_RETURN_ERROR(GOCA_EC_RESERVED_NOT_ZERO);
    }

    /* GreBitblt accepts two, three or four coordinate pairs */
    if (cPoints < 2u || cPoints > 4u) {
        GOCA_RETURN_ERROR(GOCA_EC_INVALID_LENGTH);
    }
    if (cbParms != 16u + 8u * (ULONG)cPoints) {
        GOCA_RETURN_ERROR(GOCA_EC_INVALID_LENGTH);
    }

    /* Points are POINTL: two 32-bit values, coordEndian */
    off = 16;
    for (i = 0; i < (ULONG)cPoints; i++) {
        const BYTE *q = p + off;
        if (bLE) {
            aptl[i].x = (LONG)(((ULONG)q[3] << 24) | ((ULONG)q[2] << 16) |
                               ((ULONG)q[1] <<  8) |  (ULONG)q[0]);
            aptl[i].y = (LONG)(((ULONG)q[7] << 24) | ((ULONG)q[6] << 16) |
                               ((ULONG)q[5] <<  8) |  (ULONG)q[4]);
        } else {
            aptl[i].x = (LONG)GocaGetU32(q);
            aptl[i].y = (LONG)GocaGetU32(q + 4);
        }
        off += 8u;
    }

    /* No attribute block accompanies the escape */
    ulOptions &= ~(ULONG)BLTMODE_ATTRS_PRES;

    GocaTrace("[GOCA]     GEBB: bmid=%08lX mix=%04X opt=%08lX cPoints=%u\n",
              (unsigned long)ulBmid, (unsigned)usMix,
              (unsigned long)ulOptions, (unsigned)cPoints);

    lRc = GreBitblt(c->hdc, (HDC)ulBmid, (LONG)cPoints, aptl,
                    (LONG)usMix, ulOptions, (PBITBLTATTRS)NULL);
    if (lRc == GPI_ERROR) {
        GOCA_RETURN_ERROR(GocaGreError(c));
    }

    GocaCallResult("GOCA_OK (gre_rc=%ld)", (long)lRc);
    return GOCA_OK;
}

/*!
 * @brief GESCP (0xD5) / GEESCP (0xFED5) Escape.
 *
 * Layout per os2tk45 pmgpi and pmord.h (ORDER_GESCP / ORDER_GEESCP):
 *   GESCP:  (len, type, rid, parms)
 *   GEESCP: (0xFE, 0xD5, len16, type, rid, parms)
 * len counts the bytes that follow it, so the parameter block is
 * len - 2 bytes long. type GESCP_REG (0x80) marks a registered
 * identifier; every other value is unregistered. The registered
 * identifiers are GEPEL_REGID 1 (Set Pel), GEBB_REGID 2 (Bitblt),
 * GEFF_REGID 3 (Flood Fill) and GEDB_REGID 4 (Draw Bits).
 *
 * Set Pel: parms is one GPOINT, two geometric parameters wide, read
 * with coordSize and coordEndian. A captured GESCP with LEN 0x0A and
 * coordSize 4 carries the point (50,50). GreSetPel takes a single
 * POINTL, uses the current line attributes, colour and mix, and is
 * subject to the usual clipping without reporting a clipped point.
 *
 * Flood Fill: parms is ORDERL_GEFF, a flags byte followed by a
 * three-byte colour, four bytes in total. The flags byte carries
 * FF_BOUNDARY (0) to fill up to the specified colour or FF_SURFACE (1)
 * to fill while on the specified colour, so it is passed to
 * GreFloodFill as lOptions unchanged. The colour is read as GINDEX3,
 * three bytes high byte first, by the same rule as the GSIA and
 * GSICOL colour operands. The seed point is the current position and
 * is left unchanged; the area attributes define the fill.
 *
 * Bitblt and Draw Bits are not decoded: ORDERL_GEBB fixes the field
 * order but not the permitted cPoints, and ORDERL_GEDB holds pointers
 * rather than a wire layout. Both report EC-0001 until confirmed.
 *
 * An unregistered type has no architected action, so it is traced and
 * ignored. A registered type with an unknown identifier raises EC-D500.
 *
 * GreSetPel and GreFloodFill return GPI_OK, GPI_HITS on a correlation
 * hit, or GPI_ERROR; only GPI_ERROR is a failure.
 *
 * @param [in] c         GOCA context.
 * @param [in] p         Pointer to the order.
 * @param [in] bExtended TRUE for the 0xFE 0xD5 form.
 * @return GOCA_OK or an exception code.
 * @retval GOCA_OK                     Order processed or ignored.
 * @retval GOCA_EC_INVALID_LENGTH      Parameter block shorter than two
 *                                     bytes, or wrong size for the RID.
 * @retval GOCA_EC_INVALID_ATTR_VALUE  Flood fill flags out of range.
 * @retval GOCA_EC_ESCAPE_UNREG_ID     Registered type, unknown identifier.
 * @retval GOCA_EC_UNALLOCATED_ORDER   Identifier not decoded by this receiver.
 * @see os2tk45 pmgpi, "Escape (GESCP) Order".
 * @see EDM2, "GreSetPel" / "GpiFloodFill".
 */
static LONG DoEscape(GPS *c, const BYTE *p, BOOL bExtended)
{
    const BYTE *q;
    const BYTE *pbParms;
    UCHAR       uchType, uchRid;
    ULONG       len, cbParms;
    ULONG       pointSize = 2u * (ULONG)c->coordSize;

    GocaCallEnter("p=%p, bExtended=%d", p, (int)bExtended);

    if (bExtended) {
        len = GocaGetU16(p + 2);
        q   = p + 4;
    } else {
        len = p[1];
        q   = p + 2;
    }

    /* TYPE and RID are always present */
    if (len < 2u) {
        GOCA_RETURN_ERROR(GOCA_EC_INVALID_LENGTH);
    }

    uchType = q[0];
    uchRid  = q[1];
    pbParms = q + 2;
    cbParms = len - 2u;

    GocaTrace("[GOCA]   %s: type=%02X rid=%02X parms=%lu\n",
              bExtended ? "GEESCP" : "GESCP",
              (unsigned)uchType, (unsigned)uchRid,
              (unsigned long)cbParms);

    if (uchType != GESCP_REG) {
        /* Unregistered type: no architected action, ignore the order */
        GocaCallResult("GOCA_OK (unregistered type)");
        return GOCA_OK;
    }

    switch (uchRid) {
    case GEPEL_REGID: {
        POINTL ptlPel;
        LONG   lRc;

        if (cbParms != pointSize) {
            GOCA_RETURN_ERROR(GOCA_EC_INVALID_LENGTH);
        }
        ptlPel = PtsToPtl(c, pbParms);

        GocaTrace("[GOCA]     SetPel: (%ld,%ld)\n",
                  (long)ptlPel.x, (long)ptlPel.y);

        lRc = GreSetPel(c->hdc, &ptlPel);
        if (lRc == GPI_ERROR) {
            GOCA_RETURN_ERROR(GocaGreError(c));
        }
        break;
    }

    case GEFF_REGID: {
        UCHAR uchFlags;
        LONG  lColor, lOptions, lRc;

        /* ORDERL_GEFF: fsFlags (1) + auchColor[3] */
        if (cbParms != 4u) {
            GOCA_RETURN_ERROR(GOCA_EC_INVALID_LENGTH);
        }
        uchFlags = pbParms[0];
        if (uchFlags != FF_BOUNDARY && uchFlags != FF_SURFACE) {
            GOCA_RETURN_ERROR(GOCA_EC_INVALID_ATTR_VALUE);
        }
        lOptions = (LONG)uchFlags;

        /* GINDEX3: 3 bytes, big-endian */
        lColor = (LONG)(((ULONG)pbParms[1] << 16) |
                        ((ULONG)pbParms[2] <<  8) |
                         (ULONG)pbParms[3]);

        GocaTrace("[GOCA]     FloodFill: flags=%u color=%06lX\n",
                  (unsigned)uchFlags, (unsigned long)lColor);

        /* The seed point is the current position and is left unchanged */
        lRc = GreFloodFill(c->hdc, lOptions, lColor);
        if (lRc == GPI_ERROR) {
            GOCA_RETURN_ERROR(GocaGreError(c));
        }
        break;
    }

    case GEBB_REGID: {
        LONG rc = DoEscapeBitblt(c, pbParms, cbParms);
        if (rc != GOCA_OK) {
            GocaCallResult("ERR %ld", (long)rc);
            return rc;
        }
        break;
    }

    case GEDB_REGID:
        /* Wire layout not confirmed for this identifier */
        GOCA_RETURN_ERROR(GOCA_EC_UNALLOCATED_ORDER);

    default:
        GOCA_RETURN_ERROR(GOCA_EC_ESCAPE_UNREG_ID);
    }

    GocaCallResult("GOCA_OK");
    return GOCA_OK;
}

/* ======================================================================== */
/*  Initialisation                                                          */
/* ======================================================================== */

/*!
@brief Initialize the parser context for server-side use.
Sets @c hab, @c hdc, stream pointers, format from defaults.
Must be called with a valid Gre* @c hdc and a valid anchor block.
The @c hab is required for WinGetLastError when a Gre* call fails.
@param [out] c    GOCA context to initialize.
@param [in]  hab  Anchor block handle for WinGetLastError.
@param [in]  hdc  Target DC (Gre* handle); NULL for client-side use.
@param [in]  pb   Pointer to the order stream.
@param [in]  cb   Size of the order stream in bytes.
*/
void APIENTRY GocaInit(GPS *c, HAB hab, HDC hdc, PBYTE pb, ULONG cb)
{
    GocaCallEnter("hab=%p, hdc=%p, pb=%p, cb=%u", hab, hdc, pb, (unsigned)cb);
    memset(c, 0, sizeof(*c));
    c->hab      = hab;
    c->hdc      = hdc;
    c->pbStream = pb;
    c->cbStream = cb;
    /* Initialize image state */
    c->bInImage = FALSE;
    c->pbImageData = NULL;
    c->hbmImage = NULL;
    c->lPickId = 0;

    /* Default format (x86 PC, LONG). Can be overridden by GocaSetFormatFromOptions. */
    GocaSetFormat(c, GOCA_COORD_LONG, GOCA_ENDIAN_LE);

    GocaTrace("[GOCA] init: %u bytes\n", (unsigned)cb);

    GocaCallResult("void");
}

/* ======================================================================== */
/*  Main loop                                                               */
/* ======================================================================== */

/*!
 * @brief Parse the stream in @c pCtx->pbStream of @c pCtx->cbStream bytes.
 *
 * On failure c->lError, c->uErrOffset and c->uErrOrder identify the
 * offending order.
 *
 * @param [in] c  GOCA context (stream, format, cached bundles).
 * @return GOCA_OK on success, an exception code on failure.
 * @retval GOCA_OK  All orders processed.
 */
LONG GocaParseStream(GPS *c)
{
    GocaCallEnter("stream=%u", (unsigned)c->cbStream);

    c->uPos   = 0;
    c->lError = GOCA_OK;

    GocaTrace("[GOCA] ===== stream start: %u bytes =====\n",
              (unsigned)c->cbStream);

    while (c->uPos < c->cbStream) {
        const BYTE *p       = c->pbStream + c->uPos;
        ULONG       cbAvail = c->cbStream - c->uPos;
        ULONG       cbOrder = GocaOrderLength(p, cbAvail);
        UCHAR       oc;
        LONG        rc;

        if (cbOrder == 0 || cbOrder > cbAvail) {
            GocaTrace("[GOCA] @%04X truncation: cbAvail=%u\n",
                      (unsigned)c->uPos, (unsigned)cbAvail);
            c->lError     = GOCA_EC_TRUNCATED_ORDER;
            c->uErrOffset = c->uPos;
            c->uErrOrder  = p[0];
            GocaCallResult("GOCA_EC_TRUNCATED_ORDER");
            return c->lError;
        }
        oc = p[0];
        rc = GOCA_OK;

        GocaTrace("[GOCA] @%04X %-8s (len=%u)\n",
                  (unsigned)c->uPos, GocaOrderName(oc), (unsigned)cbOrder);

            switch (oc) {

            /* ============ 1/2-byte trivial ============ */
            case OCODE_GNOP1:
            case OCODE_GCOMT:
            case OCODE_GESD:
            case OCODE_GSGCH:
                break;

           case OCODE_GEPROL:
               /* End Segment Prolog (X'3E'). Closes the prolog opened by a
                  Begin Segment order with the PROLOG bit set. */
               if (p[1] != 0) { rc = GOCA_EC_RESERVED_NOT_ZERO; break; }
               if (!c->bInProlog) { rc = GOCA_EC_END_PROLOG_OUTSIDE; break; }
               c->bInProlog = FALSE;
               break;

            case OCODE_GBSEG:
                rc = DoBeginSegment(c, p);
                break;

            case OCODE_GCALLS:   /* Call Segment */
                rc = DoCallSegment(c, p);
                break;

            case OCODE_GESEG:   /* End Segment: treated as No-Op in AFP GOCA */
                if (p[1] != 0) { rc = GOCA_EC_RESERVED_NOT_ZERO; break; }
                break;

            case OCODE_GPSMP:
                /* Marker precision is obsolete, so the paired Set order is a No-Op.
                   The Push still reserves a stack entry with empty masks, so one
                   GPOP restores nothing and the stack depth stays consistent. */
                rc = GocaPushAttr(c, 0, 0, 0, 0, 0);
                break;
            case OCODE_GSMP:
                break;


            case OCODE_GPOP:
                if (p[1] != 0) { rc = GOCA_EC_RESERVED_NOT_ZERO; break; }
                rc = GocaPop(c);
                break;

            /* ============ colour (2-byte GSCOL / long GSECOL) ============ */
            case OCODE_GPSCOL:
                rc = GocaPushAttr(c, LBB_COLOR, CBB_COLOR, MBB_COLOR,
                                  ABB_COLOR, IBB_COLOR);
                if (rc != GOCA_OK) break;
                /* fall through */
            case OCODE_GSCOL: {
                COLOR clr = (COLOR)p[1];
                ULONG flDefsL = 0UL, flDefsC = 0UL, flDefsM = 0UL;
                ULONG flDefsA = 0UL, flDefsI = 0UL;
                LINEBUNDLE   lb;
                CHARBUNDLE   cb;
                MARKERBUNDLE mb;
                AREABUNDLE   ab;
                IMAGEBUNDLE  ib;
                GocaCallEnter("GSCOL color=%u", (unsigned)clr);
                if (clr == 0) {
                    /* X'00' = drawing default: bit in both masks */
                    flDefsL = LBB_COLOR;
                    flDefsC = CBB_COLOR;
                    flDefsM = MBB_COLOR;
                    flDefsA = ABB_COLOR;
                    flDefsI = IBB_COLOR;
                };
                lb.lColor = cb.lColor = mb.lColor = ab.lColor = ib.lColor = (LONG)clr;
                GreSetAttributes(c->hdc, PRIM_LINE,   flDefsL, LBB_COLOR, (PBUNDLE)&lb);
                GreSetAttributes(c->hdc, PRIM_CHAR,   flDefsC, CBB_COLOR, (PBUNDLE)&cb);
                GreSetAttributes(c->hdc, PRIM_MARKER, flDefsM, MBB_COLOR, (PBUNDLE)&mb);
                GreSetAttributes(c->hdc, PRIM_AREA,   flDefsA, ABB_COLOR, (PBUNDLE)&ab);
                GreSetAttributes(c->hdc, PRIM_IMAGE,  flDefsI, IBB_COLOR, (PBUNDLE)&ib);
                GocaCallResult("GOCA_OK");
                break;
            }

            case OCODE_GPSECOL:
                rc = GocaPushAttr(c, LBB_COLOR, CBB_COLOR, MBB_COLOR,
                                  ABB_COLOR, IBB_COLOR);
                if (rc != GOCA_OK) break;
                /* fall through */
            case OCODE_GSECOL: {
                USHORT raw;
                COLOR  clr;
                ULONG  flDefsL = 0UL, flDefsC = 0UL, flDefsM = 0UL;
                ULONG  flDefsA = 0UL, flDefsI = 0UL;
                LINEBUNDLE   lb;
                CHARBUNDLE   cb;
                MARKERBUNDLE mb;
                AREABUNDLE   ab;
                IMAGEBUNDLE  ib;
                if (p[1] != 2) { rc = GOCA_EC_INVALID_LENGTH; break; }
                raw = GocaGetU16(p + 2);
                GocaCallEnter("GSECOL color=%04X", (unsigned)raw);
                clr = (COLOR)raw;
                if (raw == SECOL_DEFAULT0 || raw == SECOL_DEFAULT1) {
                    /* X'0000' / X'FF00' = drawing default: bit in both masks */
                    flDefsL = LBB_COLOR;
                    flDefsC = CBB_COLOR;
                    flDefsM = MBB_COLOR;
                    flDefsA = ABB_COLOR;
                    flDefsI = IBB_COLOR;
                    lb.lColor = cb.lColor = mb.lColor = ab.lColor = ib.lColor = 0;
                } else {
                    lb.lColor = cb.lColor = mb.lColor = ab.lColor = ib.lColor = (LONG)clr;
                }
                GreSetAttributes(c->hdc, PRIM_LINE,   flDefsL, LBB_COLOR, (PBUNDLE)&lb);
                GreSetAttributes(c->hdc, PRIM_CHAR,   flDefsC, CBB_COLOR, (PBUNDLE)&cb);
                GreSetAttributes(c->hdc, PRIM_MARKER, flDefsM, MBB_COLOR, (PBUNDLE)&mb);
                GreSetAttributes(c->hdc, PRIM_AREA,   flDefsA, ABB_COLOR, (PBUNDLE)&ab);
                GreSetAttributes(c->hdc, PRIM_IMAGE,  flDefsI, IBB_COLOR, (PBUNDLE)&ib);
                GocaCallResult("GOCA_OK");
                break;
            }

            case OCODE_GPSBCOL:
                rc = GocaPushAttr(c, LBB_BACK_COLOR, CBB_BACK_COLOR, MBB_BACK_COLOR,
                                  ABB_BACK_COLOR, IBB_BACK_COLOR);
                if (rc != GOCA_OK) break;
                /* fall through */
            case OCODE_GSBCOL: {
                USHORT raw;
                COLOR  clr;
                ULONG  flDefsL = 0UL, flDefsC = 0UL, flDefsM = 0UL;
                ULONG  flDefsA = 0UL, flDefsI = 0UL;
                LINEBUNDLE   lb;
                CHARBUNDLE   cb;
                MARKERBUNDLE mb;
                AREABUNDLE   ab;
                IMAGEBUNDLE  ib;
                if (p[1] != 2) { rc = GOCA_EC_INVALID_LENGTH; break; }
                raw = GocaGetU16(p + 2);
                clr = (COLOR)raw;
                GocaCallEnter("GSBCOL color=%04X", (unsigned)raw);
                if (raw == SECOL_DEFAULT0 || raw == SECOL_DEFAULT1) {
                    /* X'0000' / X'FF00' = drawing default: bit in both masks */
                    flDefsL = LBB_BACK_COLOR;
                    flDefsC = CBB_BACK_COLOR;
                    flDefsM = MBB_BACK_COLOR;
                    flDefsA = ABB_BACK_COLOR;
                    flDefsI = IBB_BACK_COLOR;
                    lb.lBackColor = cb.lBackColor = mb.lBackColor =
                    ab.lBackColor = ib.lBackColor = 0;
                } else {
                    lb.lBackColor = cb.lBackColor = mb.lBackColor =
                    ab.lBackColor = ib.lBackColor = (LONG)clr;
                }
                GreSetAttributes(c->hdc, PRIM_LINE,   flDefsL, LBB_BACK_COLOR, (PBUNDLE)&lb);
                GreSetAttributes(c->hdc, PRIM_CHAR,   flDefsC, CBB_BACK_COLOR, (PBUNDLE)&cb);
                GreSetAttributes(c->hdc, PRIM_MARKER, flDefsM, MBB_BACK_COLOR, (PBUNDLE)&mb);
                GreSetAttributes(c->hdc, PRIM_AREA,   flDefsA, ABB_BACK_COLOR, (PBUNDLE)&ab);
                GreSetAttributes(c->hdc, PRIM_IMAGE,  flDefsI, IBB_BACK_COLOR, (PBUNDLE)&ib);
                GocaCallResult("GOCA_OK");
                break;
            }

            /* ============ mix ============ */
            case OCODE_GPSMX:
                rc = GocaPushAttr(c, LBB_MIX_MODE, CBB_MIX_MODE,
                                  MBB_MIX_MODE, ABB_MIX_MODE, IBB_MIX_MODE);
                if (rc != GOCA_OK) break;
                /* fall through */
            case OCODE_GSMX: {
                ULONG  flDefsL = 0UL, flDefsC = 0UL, flDefsM = 0UL;
                ULONG  flDefsA = 0UL, flDefsI = 0UL;
                LINEBUNDLE   lb;
                CHARBUNDLE   cb;
                IMAGEBUNDLE  ib;
                MARKERBUNDLE mb;
                AREABUNDLE   ab;
                GocaCallEnter("GSMX mix=%u", (unsigned)p[1]);
                /* Five foreground mix attributes: line, character, image,
                   marker, pattern (AFPC, "Set Mix"). */
                if (p[1] == 0) {
                    /* X'00' = drawing default: bit in both masks */
                    flDefsL = LBB_MIX_MODE;
                    flDefsC = CBB_MIX_MODE;
                    flDefsI = IBB_MIX_MODE;
                    flDefsM = MBB_MIX_MODE;
                    flDefsA = ABB_MIX_MODE;
                }
                lb.usMixMode = cb.usMixMode = ib.usMixMode =
                mb.usMixMode = ab.usMixMode = (USHORT)p[1];
                GreSetAttributes(c->hdc, PRIM_LINE,   flDefsL, LBB_MIX_MODE, (PBUNDLE)&lb);
                GreSetAttributes(c->hdc, PRIM_CHAR,   flDefsC, CBB_MIX_MODE, (PBUNDLE)&cb);
                GreSetAttributes(c->hdc, PRIM_IMAGE,  flDefsI, IBB_MIX_MODE, (PBUNDLE)&ib);
                GreSetAttributes(c->hdc, PRIM_MARKER, flDefsM, MBB_MIX_MODE, (PBUNDLE)&mb);
                GreSetAttributes(c->hdc, PRIM_AREA,   flDefsA, ABB_MIX_MODE, (PBUNDLE)&ab);
                GocaCallResult("GOCA_OK");
                break;
            }

            case OCODE_GPSBMX:
                rc = GocaPushAttr(c, 0, CBB_BACK_MIX_MODE,
                                  MBB_BACK_MIX_MODE, ABB_BACK_MIX_MODE,
                                  IBB_BACK_MIX_MODE);
                if (rc != GOCA_OK) break;
                /* fall through */
            case OCODE_GSBMX: {
                ULONG  flDefsC = 0UL, flDefsM = 0UL, flDefsA = 0UL, flDefsI = 0UL;
                CHARBUNDLE   cb;
                IMAGEBUNDLE  ib;
                MARKERBUNDLE mb;
                AREABUNDLE   ab;
                GocaCallEnter("GSBMX backmix=%u", (unsigned)p[1]);
                /* Four background mix attributes: character, image, marker,
                   pattern. The line primitive has no background, so the line
                   bundle is not affected (AFPC p. 132). */
                if (p[1] == 0) {
                    /* X'00' = drawing default: bit in both masks */
                    flDefsC = CBB_BACK_MIX_MODE;
                    flDefsI = IBB_BACK_MIX_MODE;
                    flDefsM = MBB_BACK_MIX_MODE;
                    flDefsA = ABB_BACK_MIX_MODE;
                }
                cb.usBackMixMode = ib.usBackMixMode =
                mb.usBackMixMode = ab.usBackMixMode = (USHORT)p[1];
                GreSetAttributes(c->hdc, PRIM_CHAR,   flDefsC, CBB_BACK_MIX_MODE, (PBUNDLE)&cb);
                GreSetAttributes(c->hdc, PRIM_IMAGE,  flDefsI, IBB_BACK_MIX_MODE, (PBUNDLE)&ib);
                GreSetAttributes(c->hdc, PRIM_MARKER, flDefsM, MBB_BACK_MIX_MODE, (PBUNDLE)&mb);
                GreSetAttributes(c->hdc, PRIM_AREA,   flDefsA, ABB_BACK_MIX_MODE, (PBUNDLE)&ab);
                GocaCallResult("GOCA_OK");
                break;
            }

            /* ============ line attributes ============ */
            case OCODE_GPSLT:
                rc = GocaPushAttr(c, LBB_TYPE, 0, 0, 0, 0);
                if (rc != GOCA_OK) break;
                /* fall through */
            case OCODE_GSLT: {
                LINEBUNDLE lb;
                ULONG flDefs = 0UL;
                ULONG flAttrs = LBB_TYPE;
                GocaCallEnter("GSLT type=%u", (unsigned)p[1]);
                if (p[1] == 0) {
                    /* X'00' = drawing default: bit must be in both masks */
                    flDefs = LBB_TYPE;
                    lb.usType = 0;
                } else {
                    lb.usType = (USHORT)p[1];
                }
                GreSetAttributes(c->hdc, PRIM_LINE, flDefs, flAttrs, (PBUNDLE)&lb);
                GocaCallResult("GOCA_OK");
                break;
            }

            case OCODE_GPSLW:
                rc = GocaPushAttr(c, LBB_WIDTH, 0, 0, 0, 0);
                if (rc != GOCA_OK) break;
                /* fall through */
            case OCODE_GSLW: {
                LINEBUNDLE lb;
                ULONG flDefs = 0UL;
                ULONG flAttrs = LBB_WIDTH;
                GocaCallEnter("GSLW width=%u", (unsigned)p[1]);
                if (p[1] == 0) {
                    /* X'00' = drawing default: bit must be in both masks */
                    flDefs = LBB_WIDTH;
                    lb.fxWidth = 0; 
                } else {
                    lb.fxWidth = MAKEFIXED(p[1], 0);
                }
                GreSetAttributes(c->hdc, PRIM_LINE, flDefs, flAttrs, (PBUNDLE)&lb);
                GocaCallResult("GOCA_OK");
                break;
            }

            case OCODE_GPSFLW:
                rc = GocaPushAttr(c, LBB_WIDTH, 0, 0, 0, 0);
                if (rc != GOCA_OK) break;
                /* fall through */
            case OCODE_GSFLW: {
                LINEBUNDLE lb;
                UCHAR ip, fp;
                ULONG flDefs = 0UL;
                ULONG flAttrs = LBB_WIDTH;
                if (p[1] != 2) { rc = GOCA_EC_INVALID_LENGTH; break; }
                ip = p[2]; fp = p[3];
                GocaCallEnter("GSFLW width=%u.%02X", (unsigned)ip, (unsigned)fp);
                if (ip == 0 && fp == 0) {
                    /* X'0000' = drawing default: bit must be in both masks */
                    flDefs = LBB_WIDTH;
                    lb.fxWidth = 0;
                } else {
                    lb.fxWidth = MAKEFIXED(ip, (ULONG)fp << 8);
                }
                GreSetAttributes(c->hdc, PRIM_LINE, flDefs, flAttrs, (PBUNDLE)&lb);
                GocaCallResult("GOCA_OK");
                break;
            }

            case OCODE_GPSLE:
                rc = GocaPushAttr(c, LBB_END, 0, 0, 0, 0);
                if (rc != GOCA_OK) break;
                /* fall through */
            case OCODE_GSLE: {
                LINEBUNDLE lb;
                ULONG flDefs = 0UL;
                ULONG flAttrs = LBB_END;
                GocaCallEnter("GSLE end=%u", (unsigned)p[1]);
                if (p[1] == 0) {
                    /* X'00' = drawing default: bit must be in both masks */
                    flDefs = LBB_END;
                    lb.usEnd = 0;
                } else {
                    lb.usEnd = (USHORT)p[1];
                }
                GreSetAttributes(c->hdc, PRIM_LINE, flDefs, flAttrs, (PBUNDLE)&lb);
                GocaCallResult("GOCA_OK");
                break;
            }

            case OCODE_GPSLJ:
                rc = GocaPushAttr(c, LBB_JOIN, 0, 0, 0, 0);
                if (rc != GOCA_OK) break;
                /* fall through */
            case OCODE_GSLJ: {
                LINEBUNDLE lb;
                ULONG flDefs = 0UL;
                ULONG flAttrs = LBB_JOIN;
                GocaCallEnter("GSLJ join=%u", (unsigned)p[1]);
                if (p[1] == 0) {
                    /* X'00' = drawing default: bit must be in both masks */
                    flDefs = LBB_JOIN;
                    lb.usJoin = 0;
                } else {
                    lb.usJoin = (USHORT)p[1];
                }
                GreSetAttributes(c->hdc, PRIM_LINE, flDefs, flAttrs, (PBUNDLE)&lb);
                GocaCallResult("GOCA_OK");
                break;
            }

            /* ============ marker attributes ============ */
            case OCODE_GPSMS:
                rc = GocaPushAttr(c, 0, 0, MBB_SET, 0, 0);
                if (rc != GOCA_OK) break;
                /* fall through */
            case OCODE_GSMS: {
                MARKERBUNDLE mb;
                ULONG flDefs = 0UL;
                ULONG flAttrs = MBB_SET;
                GocaCallEnter("GSMS set=%u", (unsigned)p[1]);
                if (p[1] == 0) {
                    /* X'00' = drawing default: bit must be in both masks */
                    flDefs = MBB_SET;
                    mb.usSet = 0;
                } else {
                    mb.usSet = (USHORT)p[1];
                }
                GreSetAttributes(c->hdc, PRIM_MARKER, flDefs, flAttrs, (PBUNDLE)&mb);
                GocaCallResult("GOCA_OK");
                break;
            }

           case OCODE_GPSMT:
                rc = GocaPushAttr(c, 0, 0, MBB_SYMBOL, 0, 0);
                if (rc != GOCA_OK) break;
                /* fall through */
           case OCODE_GSMT: {
               MARKERBUNDLE mb;
               ULONG flDefs = 0UL;
               ULONG flAttrs = MBB_SYMBOL;
               GocaCallEnter("GSMT symbol=%u", (unsigned)p[1]);
               if (p[1] == 0) {
                   /* X'00' = drawing default: bit must be in both masks */
                   flDefs = MBB_SYMBOL;
                   mb.usSymbol = 0;
               } else {
                   mb.usSymbol = (USHORT)p[1];
               }
               GreSetAttributes(c->hdc, PRIM_MARKER, flDefs, flAttrs, (PBUNDLE)&mb);
               GocaCallResult("GOCA_OK");
               break;
           }

            /* ============ area attributes ============ */
            case OCODE_GPSPS:
                rc = GocaPushAttr(c, 0, 0, 0, ABB_SET, 0);
                if (rc != GOCA_OK) break;
                /* fall through */
            case OCODE_GSPS: {
                AREABUNDLE ab;
                ULONG flDefs = 0UL;
                ULONG flAttrs = ABB_SET;
                GocaCallEnter("GSPS set=%u", (unsigned)p[1]);
                if (p[1] == 0) {
                    /* X'00' = drawing default: bit must be in both masks */
                    flDefs = ABB_SET;
                    ab.usSet = 0;
                } else {
                    ab.usSet = (USHORT)p[1];
                }
                GreSetAttributes(c->hdc, PRIM_AREA, flDefs, flAttrs, (PBUNDLE)&ab);
                GocaCallResult("GOCA_OK");
                break;
            }

           case OCODE_GPSPT:
                rc = GocaPushAttr(c, 0, 0, 0, ABB_SYMBOL, 0);
                if (rc != GOCA_OK) break;
                /* fall through */
           case OCODE_GSPT: {
               AREABUNDLE ab;
               ULONG flDefs = 0UL;
               ULONG flAttrs = ABB_SYMBOL;
               GocaCallEnter("GSPT symbol=%u", (unsigned)p[1]);
               if (p[1] == 0) {
                   /* X'00' = drawing default: bit must be in both masks */
                   flDefs = ABB_SYMBOL;
                   ab.usSymbol = 0;
               } else {
                   ab.usSymbol = (USHORT)p[1];
               }
               GreSetAttributes(c->hdc, PRIM_AREA, flDefs, flAttrs, (PBUNDLE)&ab);
               GocaCallResult("GOCA_OK");
               break;
           }

            /* ============ char attributes ============ */
            case OCODE_GPSCS:
                rc = GocaPushAttr(c, 0, CBB_SET, 0, 0, 0);
                if (rc != GOCA_OK) break;
                /* fall through */
            case OCODE_GSCS: {
                CHARBUNDLE cb;
                ULONG flDefs = 0UL;
                ULONG flAttrs = CBB_SET;
                GocaCallEnter("GSCS lcid=%u", (unsigned)p[1]);
                if (p[1] == 0) {
                    /* X'00' = drawing default: bit must be in both masks */
                    flDefs = CBB_SET;
                    cb.usSet = 0;
                } else {
                    cb.usSet = (USHORT)p[1];
                }
                GreSetAttributes(c->hdc, PRIM_CHAR, flDefs, flAttrs, (PBUNDLE)&cb);
                GocaCallResult("GOCA_OK");
                break;
            }

            case OCODE_GPSCD:
                rc = GocaPushAttr(c, 0, CBB_DIRECTION, 0, 0, 0);
                if (rc != GOCA_OK) break;
                /* fall through */
            case OCODE_GSCD: {
                CHARBUNDLE cb;
                ULONG flDefs = 0UL;
                ULONG flAttrs = CBB_DIRECTION;
                GocaCallEnter("GSCD dir=%u", (unsigned)p[1]);
                if (p[1] == 0) {
                    /* X'00' = drawing default: bit must be in both masks */
                    flDefs = CBB_DIRECTION;
                    cb.usDirection = 0;
                } else {
                    cb.usDirection = (USHORT)p[1];
                }
                GreSetAttributes(c->hdc, PRIM_CHAR, flDefs, flAttrs, (PBUNDLE)&cb);
                GocaCallResult("GOCA_OK");
                break;
            }

            case OCODE_GPSCR:
                rc = GocaPushAttr(c, 0, CBB_MODE, 0, 0, 0);
                if (rc != GOCA_OK) break;
                /* fall through */
            case OCODE_GSCR: {
                CHARBUNDLE cb;
                ULONG flDefs = 0UL;
                UCHAR uchPrec = p[1] & GSCR_PRECISION;
                GocaCallEnter("GSCR prec=%u", (unsigned)uchPrec);
                if (uchPrec == 0) {
                    /* X'00' = drawing default: bit must be in both masks */
                    flDefs = CBB_MODE;
                } else {
                    cb.usPrecision = (USHORT)uchPrec;
                }
                GreSetAttributes(c->hdc, PRIM_CHAR, flDefs, CBB_MODE, (PBUNDLE)&cb);
                GocaCallResult("GOCA_OK");
                break;
            }

            case OCODE_GPSCA:
                rc = GocaPushAttr(c, 0, CBB_ANGLE, 0, 0, 0);
                if (rc != GOCA_OK) break;
                /* fall through */
            case OCODE_GSCA:
                rc = DoSetCharAngle(c, p);
                break;

            case OCODE_GPSCH:
                rc = GocaPushAttr(c, 0, CBB_SHEAR, 0, 0, 0);
                if (rc != GOCA_OK) break;
                /* fall through */
            case OCODE_GSCH:
                rc = DoSetCharShear(c, p);
                break;

            case OCODE_GPSCE:
                rc = GocaPushAttr(c, 0, CBB_EXTRA, 0, 0, 0);
                if (rc != GOCA_OK) break;
                /* fall through */
            case OCODE_GSCE:
                rc = DoSetCharExtra(c, p);
                break;

            case OCODE_GPSCBE:
                rc = GocaPushAttr(c, 0, CBB_BREAK_EXTRA, 0, 0, 0);
                if (rc != GOCA_OK) break;
                /* fall through */
            case OCODE_GSCBE:
                rc = DoSetCharBreakExtra(c, p);
                break;

            /* ============ areas ============ */
            case OCODE_GBAR: {
                ULONG fl = 0;
		if (p[1] & GBAR_RESERVED)
                {
                    GocaCallEnter("GBAR flags=%02X", (unsigned)p[1]);
                    if ((p[1] & GBAR_BOUNDARY) == GBAR_BOUNDARY) fl |= BA_BOUNDARY; else fl |= BA_NOBOUNDARY;
                    if ((p[1] & GBAR_WINDING) == GBAR_WINDING) fl |= BA_WINDING;  else fl |= BA_ALTERNATE;
                    if (!GreBeginArea(c->hdc, fl)) {
                        rc = GocaGreError(c);
                    }
                    GocaCallResult("rc=%ld", (long)rc);
                    break;
                }
                /* fall through */
            }
            case OCODE_GEAR: {
                GocaCallEnter("GEAR");
                if (!GreEndArea(c->hdc, 0)) {
                    rc = GocaGreError(c);
                }
                GocaCallResult("rc=%ld", (long)rc);
                break;
            }

            /* ============ long: primitives ============ */
            case OCODE_GPSCP:
                rc = GocaPushCurPos(c);
                if (rc != GOCA_OK) break;
                /* fall through */
            case OCODE_GSCP:    rc = DoGSCP(c, p); break;
            
            case OCODE_GLINE:   rc = DoLine(c, p, TRUE); break;
            case OCODE_GCLINE:  rc = DoLine(c, p, FALSE); break;
            case OCODE_GMRK:    rc = DoMark(c, p, TRUE); break;
            case OCODE_GCMRK:   rc = DoMark(c, p, FALSE); break;
            case OCODE_GFARC:   rc = DoFullArc(c, p, TRUE); break;
            case OCODE_GCFARC:  rc = DoFullArc(c, p, FALSE); break;
            case OCODE_GPARC:   rc = DoPartialArc(c, p, TRUE); break;
            case OCODE_GCPARC:  rc = DoPartialArc(c, p, FALSE); break;
            case OCODE_GBOX:    rc = DoBox(c, p, TRUE); break;
            case OCODE_GCBOX:   rc = DoBox(c, p, FALSE);  break;
            case OCODE_GCHST:   rc = DoCharString(c, p, TRUE); break;
            case OCODE_GCCHST:  rc = DoCharString(c, p, FALSE);  break;
            case OCODE_GCHSTM:  rc = DoCharStringMove(c, p, TRUE); break;
            case OCODE_GCCHSTM: rc = DoCharStringMove(c, p, FALSE); break;
            case OCODE_GRLINE:  rc = DoRelativeLine(c, p, TRUE); break;
            case OCODE_GCRLINE: rc = DoRelativeLine(c, p, FALSE);  break;
            case OCODE_GBEZ:    rc = DoBezier(c, p, TRUE); break;
            case OCODE_GCBEZ:   rc = DoBezier(c, p, FALSE);  break;
            case OCODE_GFLT:    rc = DoFillet(c, p, TRUE); break;
            case OCODE_GCFLT:   rc = DoFillet(c, p, FALSE);  break;
            case OCODE_GSFLT:   rc = DoSharpFillet(c, p, TRUE); break;
            case OCODE_GCSFLT:  rc = DoSharpFillet(c, p, FALSE); break;
            case OCODE_GARC:    rc = DoArc(c, p, TRUE); break;
            case OCODE_GCARC:   rc = DoArc(c, p, FALSE); break;

            /* ============ long: attributes ============ */
            case OCODE_GPSAP:
                rc = GocaPushArcParams(c);
                if (rc != GOCA_OK) break;
                /* fall through */
            case OCODE_GSAP:    rc = DoSetArcParams(c, p, cbOrder); break;

            case OCODE_GPSCC:
                rc = GocaPushAttr(c, 0, CBB_BOX, 0, 0, 0);
                if (rc != GOCA_OK) break;
                /* fall through */
            case OCODE_GSCC:    rc = DoSetCharCell(c, p); break;

            case OCODE_GPSMC:
                rc = GocaPushAttr(c, 0, 0, MBB_BOX, 0, 0);
                if (rc != GOCA_OK) break;
                /* fall through */
            case OCODE_GSMC:    rc = DoSetMarkerCell(c, p); break;

            case OCODE_GPSPRP:
                rc = GocaPushAttr(c, 0, 0, 0, ABB_REF_POINT, 0);
                if (rc != GOCA_OK) break;
                /* fall through */
            case OCODE_GSPRP:   rc = DoSetPatternRefPoint(c, p); break;

            case OCODE_GPSSLW:
                rc = GocaPushAttr(c, LBB_GEOM_WIDTH, 0, 0, 0, 0);
                if (rc != GOCA_OK) break;
                /* fall through */
            case OCODE_GSSLW:
                rc = DoSetStrokeLineWidth(c, p);
                break;

            case OCODE_GPSVW:
                rc = GocaPushViewWindow(c);
                if (rc != GOCA_OK) break;
                /* fall through */
            case OCODE_GSVW:
                rc = DoSetViewingWindow(c, p);
                break;

            case OCODE_GPSTM:
                rc = GocaPushModelXform(c);
                if (rc != GOCA_OK) break;
                /* fall through */
            case OCODE_GSTM:
                rc = DoSetModelTransform(c, p);
                break;

            case OCODE_GSTV:
                rc = DoSetViewingTransform(c, p);
                break;

           case OCODE_GSSB:
               rc = DoSetSegmentBoundary(c, p);
               break;

            case OCODE_GPSPIK:
                rc = GocaPushPickId(c);
                if (rc != GOCA_OK) break;
                /* fall through */
            case OCODE_GSPIK:
                rc = DoSetPickId(c, p);
                break;

            case OCODE_GBIMG:
                rc = DoBeginImage(c, p, TRUE);
                break;
            
            case OCODE_GCBIMG:
                rc = DoBeginImage(c, p, FALSE);
                break;
            
            case OCODE_GIMD:
                rc = DoImageData(c, p);
                break;
            
            case OCODE_GEIMG:
                rc = DoEndImage(c, p);
                break;

            case OCODE_GCFIG: {
                GocaCallEnter("GCFIG");
                if (p[1] != 0) { rc = GOCA_EC_RESERVED_NOT_ZERO; break; }
                if (!GreCloseFigure(c->hdc)) {
                    rc = GocaGreError(c);
                }
                GocaCallResult("rc=%ld", (long)rc);
                break;
            }

            case OCODE_GBPTH: {
                LONG idPath;
                GocaCallEnter("GBPTH");
                if (p[1] != 6) {
                    rc = GOCA_EC_INVALID_LENGTH;
                    break;
                }
                /* usReserved at p[2..3], idPath at p[4..7] */
                idPath = (LONG)GocaGetU32(p + 4);
                if (idPath == 0) {
                    rc = GOCA_EC_PATH_ID_ZERO;
                    break;
                }
                /* PM GRE requires idPath == 1; pass as-is, let GRE validate */
                if (!GreBeginPath(c->hdc, idPath)) {
                    rc = GocaGreError(c);
                }
                GocaCallResult("rc=%ld", (long)rc);
                break;
            }

            case OCODE_GEPTH: {
                GocaCallEnter("GEPTH");
                if (!GreEndPath(c->hdc, EA_DRAW)) {
                    rc = GocaGreError(c);
                }
                GocaCallResult("rc=%ld", (long)rc);
                break;
            }

            case OCODE_GFPTH: {
                LONG  idPath;
                ULONG flOptions;
                LONG  lRc;
    
                GocaCallEnter("GFPTH");
    
                if (p[1] != 6) {
                    rc = GOCA_EC_INVALID_LENGTH;
                    break;
                }
    
                /* p[2] = fbFlags, p[3] = uchReserved, p[4..7] = idPath (BE) */
                if (p[3] != 0) {
                    rc = GOCA_EC_RESERVED_NOT_ZERO;
                    break;
                }
    
                idPath = (LONG)GocaGetU32(p + 4);
    
                if (p[2] & GFPTH_WINDING) {
                    flOptions = FPATH_WINDING;
                } else {
                    flOptions = FPATH_ALTERNATE;
                }
    
                lRc = GreFillPath(c->hdc, idPath, flOptions);
    
                if (lRc == GPI_ERROR) {
                    rc = GocaGreError(c);
                }

                GocaCallResult("rc=%ld id=%ld fl=%lu gre_rc=%ld", 
                               (long)rc, (long)idPath, (unsigned long)flOptions, (long)lRc);
                break;
            }

            case OCODE_GOPTH: {
                LONG  idPath;
                ULONG flOptions;
                LONG  lRc;
                GocaCallEnter("GOPTH");
                if (p[1] != 6) {
                    rc = GOCA_EC_INVALID_LENGTH;
                    break;
                }
                /* p[2] = fbFlags, p[3] = uchReserved, p[4..7] = idPath (BE) */
                if (p[3] != 0) {
                    rc = GOCA_EC_RESERVED_NOT_ZERO;
                    break;
                }
                idPath = (LONG)GocaGetU32(p + 4);
                flOptions = (ULONG)p[2]; /* fbFlags maps to flOptions (e.g. OPTH_NO_CLIPPING_REQD) */

                lRc = GreOutlinePath(c->hdc, idPath, flOptions);
                if (lRc == GPI_ERROR) {
                    rc = GocaGreError(c);
                }
                GocaCallResult("rc=%ld id=%ld fl=%lu gre_rc=%ld", 
                               (long)rc, (long)idPath, (unsigned long)flOptions, (long)lRc);
                break;
            }

            case OCODE_GMPTH: {
                LONG  idPath;
                UCHAR uchMode;
                LONG  cmdMode;
                GocaCallEnter("GMPTH");
                if (p[1] != 6) {
                    rc = GOCA_EC_INVALID_LENGTH;
                    break;
                }
                if (p[3] != 0) {
                    rc = GOCA_EC_RESERVED_NOT_ZERO;
                    break;
                }
                uchMode = p[2];
                idPath  = (LONG)GocaGetU32(p + 4);
                /* GMPTH_STROKE (0x06) -> MPATH_STROKE */
                if (uchMode == GMPTH_STROKE) {
                    cmdMode = MPATH_STROKE;
                } else {
                    rc = GOCA_EC_INVALID_ATTR_VALUE;
                    break;
                }
                if (!GreModifyPath(c->hdc, idPath, cmdMode)) {
                    rc = GocaGreError(c);
                }
                GocaCallResult("rc=%ld id=%ld mode=%02X", (long)rc, (long)idPath, (unsigned)uchMode);
                break;
            }

            case OCODE_GSCPTH: {
                LONG  idPath;
                ULONG flOptions;
                GocaCallEnter("GSCPTH");
                if (p[1] != 6) {
                    rc = GOCA_EC_INVALID_LENGTH;
                    break;
                }
                /* p[2] = fbFlags, p[3] = uchReserved, p[4..7] = idPath */
                if (p[3] != 0) {
                    rc = GOCA_EC_RESERVED_NOT_ZERO;
                    break;
                }
                idPath = (LONG)GocaGetU32(p + 4);
                /* idPath 0 selects "no clipping" and is valid for this order */
                flOptions  = (p[2] & GSCPTH_WINDING)   ? SCP_WINDING : SCP_ALTERNATE;
                flOptions |= (p[2] & GSCPTH_INTERSECT) ? SCP_AND     : SCP_RESET;
                if (!GreSelectClipPath(c->hdc, idPath, flOptions)) {
                    rc = GocaGreError(c);
                }
                GocaCallResult("rc=%ld id=%ld fl=%lu",
                               (long)rc, (long)idPath, (unsigned long)flOptions);
                break;
            }

            case OCODE_GBBLT:
                rc = DoBitblt(c, p);
                break;

           case OCODE_GESCP:
               rc = DoEscape(c, p, FALSE);
               break;

            case OCODE_GLABL: {
                LONG lLabelId;
                GocaCallEnter("GLABL");
                if (p[1] != 4) {
                    rc = GOCA_EC_INVALID_LENGTH;
                    break;
                }
                lLabelId = (LONG)GocaGetU32(p + 2);
                /* No-op */
                GocaCallResult("rc=%ld id=%ld", (long)rc, (long)lLabelId);
                break;
            }

            case OCODE_GPSIA: {
                USHORT usMask = GocaSiaAttrMask(p[2], p[3]);
                USHORT usL = 0, usC = 0, usM = 0, usA = 0, usI = 0;
                if (usMask == 0) { rc = GOCA_EC_INVALID_ATTR_VALUE; break; }
                switch (p[3]) {
                case GSIA_LINE:    usL = usMask; break;
                case GSIA_CHAR:    usC = usMask; break;
                case GSIA_MARKER:  usM = usMask; break;
                case GSIA_PATTERN: usA = usMask; break;
                case GSIA_IMAGE:   usI = usMask; break;
                }
                rc = GocaPushAttr(c, usL, usC, usM, usA, usI);
                if (rc != GOCA_OK) break;
                /* fall through */
            }
            case OCODE_GSIA:
                rc = DoSetIndividualAttribute(c, p);
                break;

            case OCODE_GBEL: {
                LONG lElementType;
                GocaCallEnter("GBEL");
                if (p[1] < 4) {
                    rc = GOCA_EC_INVALID_LENGTH;
                    break;
                }
                lElementType = (LONG)GocaGetU32(p + 2);
                /* Element type and description are ignored at the GRE level;
                   correlation is handled by the server's segment replay. */
                GocaCallResult("GOCA_OK (type=%ld, no-op)", (long)lElementType);
                break;
            }

            case OCODE_GEEL:
            {
                GocaCallEnter("GEEL");
                if (p[1] != 0) { rc = GOCA_EC_RESERVED_NOT_ZERO; break; }
                /* No-op at GRE level */
                GocaCallResult("GOCA_OK (no-op)");
                break;
            }

            /* ============ very long ============ */
            case OCODE_VLONG:
                switch (p[1]) {
                case OCODEQ_GCHSTE:
                    rc = DoVLongCharString(c, p, cbOrder, TRUE);  break;
                case OCODEQ_GCCHSTE:
                    rc = DoVLongCharString(c, p, cbOrder, FALSE); break;
                case OCODEQ_GEESCP:
                    rc = DoEscape(c, p, TRUE); break;
                       default:
                    rc=GOCA_EC_UNALLOCATED_ORDER;
                    break;
                }
                break;

            default:
                rc=GOCA_EC_UNALLOCATED_ORDER;
		break;
            }

        if (rc != GOCA_OK) {
            GocaTrace("[GOCA] @%04X -> ERR %ld (%s)\n",
                      (unsigned)c->uPos, (long)rc, GocaErrorName(rc));
            c->lError     = rc;
            c->uErrOffset = c->uPos;
            c->uErrOrder  = oc;
            GocaCallResult("ERR %ld", (long)rc);
            return rc;
        }
        c->uPos += cbOrder;
    }

    if (c->bInProlog) {
        c->lError     = GOCA_EC_INVALID_IN_PROLOG;
        c->uErrOffset = c->cbStream;
        c->uErrOrder  = OCODE_GBSEG;
        GocaCallResult("GOCA_EC_INVALID_IN_PROLOG");
        return c->lError;
    }

    GocaTrace("[GOCA] ===== stream done: %u bytes =====\n",
              (unsigned)c->uPos);
    GocaCallResult("GOCA_OK (%u bytes)", (unsigned)c->uPos);
    return GOCA_OK;
}

/* ======================================================================== */
/*  Diagnostics                                                             */
/* ======================================================================== */

/*!
 * @brief Short architectural name of a GOCA exception condition.
 *
 * Returns the exception identifier in the form EC-xxxx, where xxxx are
 * the four hexadecimal digits of the code, upper case. Unlike
 * GocaErrorName, which returns a descriptive sentence, this function
 * returns only the identifier, so it can be used in compact diagnostics
 * and in tables.
 *
 * Aliased names share one identifier and therefore one case label:
 * GOCA_EC_INVALID_DRAW_CONTROL and GOCA_EC_INVALID_DESCRIPTOR are both
 * 0x000A, so only the latter appears below.
 *
 * Codes outside the architected set have no short name: this includes
 * GOCA_OK, the implementation code GOCA_ERR_NOMEM, and any PMERR value
 * returned by GocaGreError, for all of which the function returns
 * EC-???? as specified by the header contract.
 *
 * @param [in] usEC  Exception condition code.
 * @return Static string with the identifier, or "EC-????" when the code
 *         is not an architected exception condition.
 * @retval "EC-xxxx"  Architected exception condition.
 * @retval "EC-????"  Code outside the architected set.
 * @see F_gocaerr.h, GocaEcIsDrawingCheck / GocaEcHasStandardAction.
 */
const char *GocaEcName(USHORT usEC)
{
    switch (usEC) {
    /* ---- general ---- */
    case GOCA_EC_UNALLOCATED_ORDER:          return "EC-0001";
    case GOCA_EC_RESERVED_NOT_ZERO:          return "EC-0002";
    case GOCA_EC_INVALID_LENGTH:             return "EC-0003";
    case GOCA_EC_INVALID_ATTR_VALUE:         return "EC-0004";
    case GOCA_EC_STACK_OVERFLOW:             return "EC-0005";
    case GOCA_EC_TRUNCATED_ORDER:            return "EC-0008";
    case GOCA_EC_INVALID_SEGMENT_NAME:       return "EC-0009";
    case GOCA_EC_INVALID_DESCRIPTOR:         return "EC-000A";
    case GOCA_EC_INVALID_IN_PROLOG:          return "EC-000C";
    case GOCA_EC_GPS_OVERFLOW:               return "EC-000D";
    case GOCA_EC_UNSUPPORTED_ATTR_VALUE:     return "EC-000E";
    case GOCA_EC_INVALID_VECTOR_SYMBOL:      return "EC-000F";
    case GOCA_EC_XOR_JOIN:                   return "EC-0013";
    case GOCA_EC_DYNAMIC_SEQ_CHECK:          return "EC-0046";
    case GOCA_EC_SEGCHAR_OUTSIDE_PROLOG:     return "EC-0400";
    case GOCA_EC_CHAR_ANGLE_UNSUPPORTED:     return "EC-3400";
    case GOCA_EC_END_PROLOG_OUTSIDE:         return "EC-3E00";

    /* ---- area ---- */
    case GOCA_EC_GEAR_WITHOUT_GBAR:          return "EC-6000";
    case GOCA_EC_GBAR_NESTED:                return "EC-6800";
    case GOCA_EC_GBAR_UNCLOSED:              return "EC-6801";
    case GOCA_EC_ORDER_INVALID_IN_AREA:      return "EC-6802";
    case GOCA_EC_PATTSET_UNAVAILABLE:        return "EC-6803";
    case GOCA_EC_PATTSYM_UNDEFINED:          return "EC-6804";
    case GOCA_EC_AREA_STORAGE_OVERFLOW:      return "EC-6805";
    case GOCA_EC_GBAR_IN_CUSTOM_PATTERN:     return "EC-6806";

    /* ---- image ---- */
    case GOCA_EC_GIMD_WITHOUT_GBIMG:         return "EC-9200";
    case GOCA_EC_GIMD_BAD_BYTE_COUNT:        return "EC-9201";
    case GOCA_EC_GEIMG_WITHOUT_GBIMG:        return "EC-9300";
    case GOCA_EC_IMAGE_ROW_COUNT_MISMATCH:   return "EC-9301";
    case GOCA_EC_GBIMG_UNCLOSED:             return "EC-D100";
    case GOCA_EC_ORDER_INVALID_IN_IMAGE:     return "EC-D101";
    case GOCA_EC_IMAGE_FORMAT_UNSUPPORTED:   return "EC-D102";
    case GOCA_EC_IMAGE_WIDTH_TRUNCATED:      return "EC-D103";
    case GOCA_EC_IMAGE_HEIGHT_TRUNCATED:     return "EC-D104";

    /* ---- box ---- */
    case GOCA_EC_BOX_AXIS_TOO_LARGE:         return "EC-C000";
    case GOCA_EC_BOX_AXIS_OUT_OF_RANGE:      return "EC-C001";

    /* ---- marker ---- */
    case GOCA_EC_MARKER_SET_UNAVAILABLE:     return "EC-C200";
    case GOCA_EC_MARKER_SYMBOL_UNDEFINED:    return "EC-C201";

    /* ---- character ---- */
    case GOCA_EC_FONT_UNAVAILABLE:           return "EC-C300";
    case GOCA_EC_INVALID_CODE_POINT:         return "EC-C301";
    case GOCA_EC_PRECISION_UNSUPPORTED:      return "EC-C302";
    case GOCA_EC_INVALID_UNICODE:            return "EC-C303";

    /* ---- arc ---- */
    case GOCA_EC_ARC_ENDPOINTS_IDENTICAL:    return "EC-C600";
    case GOCA_EC_ARC_ACCURACY:               return "EC-C601";
    case GOCA_EC_ARC_DEGENERATE_ELLIPSE:      return "EC-C603";
    case GOCA_EC_RELLINE_OUTSIDE_GPS:        return "EC-E100";
    case GOCA_EC_PARC_ENDS_OUTSIDE_GPS:      return "EC-E300";
    case GOCA_EC_PARC_ACCURACY:              return "EC-E301";
    case GOCA_EC_PARC_NEGATIVE_SWEEP:        return "EC-E302";
    case GOCA_EC_PARC_NEGATIVE_START:        return "EC-E303";

    /* ---- path ---- */
    case GOCA_EC_PATH_NESTED:                return "EC-D000";
    case GOCA_EC_PATH_UNCLOSED:              return "EC-D001";
    case GOCA_EC_ORDER_INVALID_IN_PATH:      return "EC-D002";
    case GOCA_EC_PATH_ID_ZERO:               return "EC-D003";
    case GOCA_EC_MODIFYPATH_OVERFLOW:        return "EC-D800";

    /* ---- element ---- */
    case GOCA_EC_ELEMENT_NESTED:             return "EC-D200";
    case GOCA_EC_ELEMENT_UNCLOSED:           return "EC-D201";
    case GOCA_EC_ORDER_INVALID_IN_ELEMENT:   return "EC-D202";

    /* ---- escape ---- */
    case GOCA_EC_ESCAPE_UNREG_ID:            return "EC-D500";

    /* ---- bitblt ---- */
    case GOCA_EC_BITBLT_SRC_PATTERN:         return "EC-D600";
    case GOCA_EC_BITBLT_SRC_RECT:            return "EC-D601";
    case GOCA_EC_BITBLT_INVALID_MIX:         return "EC-D602";
    case GOCA_EC_BITBLT_INVALID_TRANS:       return "EC-D603";
    case GOCA_EC_BITBLT_ROTATION:            return "EC-D604";
    case GOCA_EC_BITBLT_BMID_UNAVAILABLE:    return "EC-D605";

    /* ---- linear gradient ---- */
    case GOCA_EC_LGRAD_PATTSET_INVALID:      return "EC-DC00";
    case GOCA_EC_LGRAD_PATTSYM_INVALID:      return "EC-DC01";
    case GOCA_EC_LGRAD_PATTERN_EXISTS:       return "EC-DC02";
    case GOCA_EC_LGRAD_STORAGE:              return "EC-DC03";
    case GOCA_EC_LGRAD_OUTSIDE_INVALID:      return "EC-DC04";
    case GOCA_EC_LGRAD_COLORSTOP_INVALID:    return "EC-DC05";
    case GOCA_EC_LGRAD_COLORSPEC_LENGTH:     return "EC-DC06";
    case GOCA_EC_LGRAD_COLOR_RULES:          return "EC-DC07";

    /* ---- radial gradient ---- */
    case GOCA_EC_RGRAD_PATTSET_INVALID:      return "EC-DD00";
    case GOCA_EC_RGRAD_PATTSYM_INVALID:      return "EC-DD01";
    case GOCA_EC_RGRAD_PATTERN_EXISTS:       return "EC-DD02";
    case GOCA_EC_RGRAD_STORAGE:              return "EC-DD03";
    case GOCA_EC_RGRAD_OUTSIDE_INVALID:      return "EC-DD04";
    case GOCA_EC_RGRAD_COLORSTOP_INVALID:    return "EC-DD05";
    case GOCA_EC_RGRAD_COLORSPEC_LENGTH:     return "EC-DD06";
    case GOCA_EC_RGRAD_COLOR_RULES:          return "EC-DD07";

    /* ---- custom pattern ---- */
    case GOCA_EC_CP_NESTED:                  return "EC-DE00";
    case GOCA_EC_CP_UNCLOSED:                return "EC-DE01";
    case GOCA_EC_CP_PATTSET_INVALID:         return "EC-DE02";
    case GOCA_EC_CP_PATTSYM_INVALID:         return "EC-DE03";
    case GOCA_EC_CP_WINDOW_INVALID:          return "EC-DE04";
    case GOCA_EC_CP_PATTERN_EXISTS:          return "EC-DE05";
    case GOCA_EC_CP_STORAGE:                 return "EC-DE06";
    case GOCA_EC_CP_ORDER_INVALID:           return "EC-DE07";

    /* ---- delete pattern ---- */
    case GOCA_EC_GDP_NO_PATTERN:             return "EC-DF00";
    case GOCA_EC_GDP_PATTSET_INVALID:        return "EC-DF01";
    case GOCA_EC_GDP_PATTSYM_INVALID:        return "EC-DF02";

    /* ---- vector symbol ---- */
    case GOCA_EC_ESD_OUTSIDE_SYMBOL:         return "EC-FF00";

    default:                                 return "EC-????";
    }
}

/*!
 * @brief Human-readable name of a GOCA return code.
 *
 * Composes the exception identifier returned by GocaEcName with a short
 * description of the condition, in the form "EC-xxxx: text". The
 * identifier is not formatted here: GocaEcName is the single source of
 * that form, so aliased codes automatically share one identifier.
 *
 * GOCA_OK and GOCA_ERR_NOMEM are not architected exception conditions
 * and are reported by their own names without consulting GocaEcName.
 * A code with no description in the table below yields "unknown", which
 * also covers any PMERR value returned by GocaGreError.
 *
 * @param [in] lError  Return code (GOCA_OK, GOCA_EC_*, GOCA_ERR_NOMEM).
 * @return String describing the code, or "unknown" for codes outside the
 *         declared set.
 * @note The composed string lives in a single static buffer and is
 *       overwritten by the next call. Use one call per formatted output.
 * @see F_gocaerr.h, GocaEcName.
 */
const char *GocaErrorName(LONG lError)
{
    static char szBuf[128];
    const char *pszText;

    if (lError == GOCA_OK) {
        return "OK";
    }
    if (lError == GOCA_ERR_NOMEM) {
        return "GOCA_ERR_NOMEM: out of memory";
    }

    switch (lError) {
    /* ---- general ---- */
    case GOCA_EC_UNALLOCATED_ORDER:
        pszText = "Unallocated order code"; break;
    case GOCA_EC_RESERVED_NOT_ZERO:
        pszText = "reserved byte or bit not zero"; break;
    case GOCA_EC_INVALID_LENGTH:
        pszText = "incorrect order length"; break;
    case GOCA_EC_INVALID_ATTR_VALUE:
        pszText = "Attribute value not valid"; break;
    case GOCA_EC_STACK_OVERFLOW:
        pszText = "segment stack overflow"; break;
    case GOCA_EC_TRUNCATED_ORDER:
        pszText = "order is not complete"; break;
    case GOCA_EC_INVALID_SEGMENT_NAME:
        pszText = "segment name not found"; break;
    case GOCA_EC_INVALID_DESCRIPTOR:
        pszText = "invalid Graphics Data Descriptor"; break;
    case GOCA_EC_INVALID_IN_PROLOG:
        pszText = "order not valid in the prolog, or prolog not closed"; break;
    case GOCA_EC_GPS_OVERFLOW:
        pszText = "drawing outside the GPS"; break;
    case GOCA_EC_UNSUPPORTED_ATTR_VALUE:
        pszText = "attribute value not supported"; break;
    case GOCA_EC_INVALID_VECTOR_SYMBOL:
        pszText = "invalid order inside a vector symbol definition"; break;
    case GOCA_EC_XOR_JOIN:
        pszText = "Line join not representable in XOR mix"; break;
    case GOCA_EC_DYNAMIC_SEQ_CHECK:
        pszText = "dynamic segment sequence violation"; break;
    case GOCA_EC_SEGCHAR_OUTSIDE_PROLOG:
        pszText = "Segment Characteristics outside the prolog"; break;
    case GOCA_EC_CHAR_ANGLE_UNSUPPORTED:
        pszText = "character angle not supported"; break;
    case GOCA_EC_END_PROLOG_OUTSIDE:
        pszText = "End Prolog outside the segment prolog"; break;

    /* ---- area ---- */
    case GOCA_EC_GEAR_WITHOUT_GBAR:
        pszText = "End Area without Begin Area"; break;
    case GOCA_EC_GBAR_NESTED:
        pszText = "Begin Area after Begin Area without an intervening End Area"; break;
    case GOCA_EC_GBAR_UNCLOSED:
        pszText = "segment ends without End Area"; break;
    case GOCA_EC_ORDER_INVALID_IN_AREA:
        pszText = "order not valid inside an area"; break;
    case GOCA_EC_PATTSET_UNAVAILABLE:
        pszText = "pattern set unavailable"; break;
    case GOCA_EC_PATTSYM_UNDEFINED:
        pszText = "pattern symbol not defined in the set"; break;
    case GOCA_EC_AREA_STORAGE_OVERFLOW:
        pszText = "temporary storage overflow"; break;
    case GOCA_EC_GBAR_IN_CUSTOM_PATTERN:
        pszText = "Begin Area inside a custom pattern"; break;

    /* ---- image ---- */
    case GOCA_EC_GIMD_WITHOUT_GBIMG:
        pszText = "Image Data without Begin Image"; break;
    case GOCA_EC_GIMD_BAD_BYTE_COUNT:
        pszText = "incorrect byte count in Image Data"; break;
    case GOCA_EC_GEIMG_WITHOUT_GBIMG:
        pszText = "End Image without Begin Image"; break;
    case GOCA_EC_IMAGE_ROW_COUNT_MISMATCH:
        pszText = "Image Data count does not match HEIGHT"; break;
    case GOCA_EC_GBIMG_UNCLOSED:
        pszText = "Begin Image not closed by End Image"; break;
    case GOCA_EC_ORDER_INVALID_IN_IMAGE:
        pszText = "order not valid inside an image"; break;
    case GOCA_EC_IMAGE_FORMAT_UNSUPPORTED:
        pszText = "unsupported FORMAT in Begin Image"; break;
    case GOCA_EC_IMAGE_WIDTH_TRUNCATED:
        pszText = "WIDTH too large, image width truncated"; break;
    case GOCA_EC_IMAGE_HEIGHT_TRUNCATED:
        pszText = "HEIGHT too large, image height truncated"; break;

    /* ---- box ---- */
    case GOCA_EC_BOX_AXIS_TOO_LARGE:
        pszText = "HAXIS or VAXIS too large to fit the corner"; break;
    case GOCA_EC_BOX_AXIS_OUT_OF_RANGE:
        pszText = "HAXIS or VAXIS outside the range"; break;

    /* ---- marker ---- */
    case GOCA_EC_MARKER_SET_UNAVAILABLE:
        pszText = "marker set unavailable"; break;
    case GOCA_EC_MARKER_SYMBOL_UNDEFINED:
        pszText = "marker symbol not defined in the set"; break;

    /* ---- character ---- */
    case GOCA_EC_FONT_UNAVAILABLE:
        pszText = "character set font unavailable"; break;
    case GOCA_EC_INVALID_CODE_POINT:
        pszText = "code point is not a valid graphic character"; break;
    case GOCA_EC_PRECISION_UNSUPPORTED:
        pszText = "character precision not supported by the character set"; break;
    case GOCA_EC_INVALID_UNICODE:
        pszText = "code points are not valid Unicode data"; break;

    /* ---- arc and relative line ---- */
    case GOCA_EC_ARC_ENDPOINTS_IDENTICAL:
        pszText = "arc start and end points are identical"; break;
    case GOCA_EC_ARC_ACCURACY:
        pszText = "arc cannot be drawn with normal accuracy"; break;
    case GOCA_EC_ARC_DEGENERATE_ELLIPSE:
        pszText = "arc parameters define a degenerate ellipse"; break;
    case GOCA_EC_RELLINE_OUTSIDE_GPS:
        pszText = "relative line ends outside the GPS"; break;
    case GOCA_EC_PARC_ENDS_OUTSIDE_GPS:
        pszText = "partial arc ends outside the GPS"; break;
    case GOCA_EC_PARC_ACCURACY:
        pszText = "partial arc cannot be drawn with normal accuracy"; break;
    case GOCA_EC_PARC_NEGATIVE_SWEEP:
        pszText = "Negative SWEEP in Partial Arc"; break;
    case GOCA_EC_PARC_NEGATIVE_START:
        pszText = "Negative START in Partial Arc"; break;

    /* ---- path ---- */
    case GOCA_EC_PATH_NESTED:
        pszText = "Begin Path after Begin Path without an intervening End Path"; break;
    case GOCA_EC_PATH_UNCLOSED:
        pszText = "segment ends without End Path"; break;
    case GOCA_EC_ORDER_INVALID_IN_PATH:
        pszText = "order not valid inside a path"; break;
    case GOCA_EC_PATH_ID_ZERO:
        pszText = "path identifier is zero"; break;
    case GOCA_EC_MODIFYPATH_OVERFLOW:
        pszText = "Modify Path storage overflow"; break;

    /* ---- element ---- */
    case GOCA_EC_ELEMENT_NESTED:
        pszText = "Begin Element after Begin Element without an intervening End Element"; break;
    case GOCA_EC_ELEMENT_UNCLOSED:
        pszText = "segment ends without End Element"; break;
    case GOCA_EC_ORDER_INVALID_IN_ELEMENT:
        pszText = "order not valid inside an element"; break;

    /* ---- escape ---- */
    case GOCA_EC_ESCAPE_UNREG_ID:
        pszText = "escape with type X'80' and unregistered identifier"; break;

    /* ---- bitblt ---- */
    case GOCA_EC_BITBLT_SRC_PATTERN:
        pszText = "Bitblt source pattern invalid"; break;
    case GOCA_EC_BITBLT_SRC_RECT:
        pszText = "Bitblt source rectangle invalid"; break;
    case GOCA_EC_BITBLT_INVALID_MIX:
        pszText = "Bitblt mix value invalid"; break;
    case GOCA_EC_BITBLT_INVALID_TRANS:
        pszText = "Bitblt transfer mode invalid"; break;
    case GOCA_EC_BITBLT_ROTATION:
        pszText = "Bitblt rotation, bounding rectangle used"; break;
    case GOCA_EC_BITBLT_BMID_UNAVAILABLE:
        pszText = "Bitblt bit-map identifier unavailable"; break;

    /* ---- linear gradient ---- */
    case GOCA_EC_LGRAD_PATTSET_INVALID:
        pszText = "Linear Gradient pattern set invalid"; break;
    case GOCA_EC_LGRAD_PATTSYM_INVALID:
        pszText = "Linear Gradient pattern symbol invalid"; break;
    case GOCA_EC_LGRAD_PATTERN_EXISTS:
        pszText = "Linear Gradient pattern already exists"; break;
    case GOCA_EC_LGRAD_STORAGE:
        pszText = "Linear Gradient storage overflow"; break;
    case GOCA_EC_LGRAD_OUTSIDE_INVALID:
        pszText = "Linear Gradient Outside value invalid"; break;
    case GOCA_EC_LGRAD_COLORSTOP_INVALID:
        pszText = "Linear Gradient color stop offset invalid"; break;
    case GOCA_EC_LGRAD_COLORSPEC_LENGTH:
        pszText = "Linear Gradient color specification length invalid"; break;
    case GOCA_EC_LGRAD_COLOR_RULES:
        pszText = "Linear Gradient color rules violated"; break;

    /* ---- radial gradient ---- */
    case GOCA_EC_RGRAD_PATTSET_INVALID:
        pszText = "Radial Gradient pattern set invalid"; break;
    case GOCA_EC_RGRAD_PATTSYM_INVALID:
        pszText = "Radial Gradient pattern symbol invalid"; break;
    case GOCA_EC_RGRAD_PATTERN_EXISTS:
        pszText = "Radial Gradient pattern already exists"; break;
    case GOCA_EC_RGRAD_STORAGE:
        pszText = "Radial Gradient storage overflow"; break;
    case GOCA_EC_RGRAD_OUTSIDE_INVALID:
        pszText = "Radial Gradient Outside value invalid"; break;
    case GOCA_EC_RGRAD_COLORSTOP_INVALID:
        pszText = "Radial Gradient color stop offset invalid"; break;
    case GOCA_EC_RGRAD_COLORSPEC_LENGTH:
        pszText = "Radial Gradient color specification length invalid"; break;
    case GOCA_EC_RGRAD_COLOR_RULES:
        pszText = "Radial Gradient color rules violated"; break;

    /* ---- custom pattern ---- */
    case GOCA_EC_CP_NESTED:
        pszText = "Begin Custom Pattern nested"; break;
    case GOCA_EC_CP_UNCLOSED:
        pszText = "segment ends without End Custom Pattern"; break;
    case GOCA_EC_CP_PATTSET_INVALID:
        pszText = "Custom Pattern pattern set invalid"; break;
    case GOCA_EC_CP_PATTSYM_INVALID:
        pszText = "Custom Pattern pattern symbol invalid"; break;
    case GOCA_EC_CP_WINDOW_INVALID:
        pszText = "Custom Pattern window ill defined"; break;
    case GOCA_EC_CP_PATTERN_EXISTS:
        pszText = "Custom Pattern already exists"; break;
    case GOCA_EC_CP_STORAGE:
        pszText = "Custom Pattern storage overflow"; break;
    case GOCA_EC_CP_ORDER_INVALID:
        pszText = "order not valid inside a custom pattern definition"; break;

    /* ---- delete pattern ---- */
    case GOCA_EC_GDP_NO_PATTERN:
        pszText = "Delete Pattern, no pattern at the specified location"; break;
    case GOCA_EC_GDP_PATTSET_INVALID:
        pszText = "Delete Pattern pattern set invalid"; break;
    case GOCA_EC_GDP_PATTSYM_INVALID:
        pszText = "Delete Pattern pattern symbol invalid"; break;

    /* ---- vector symbol ---- */
    case GOCA_EC_ESD_OUTSIDE_SYMBOL:
        pszText = "End Symbol Definition outside a symbol definition"; break;

    default:
        return "unknown";
    }

    snprintf(szBuf, sizeof(szBuf), "%s: %s",
             GocaEcName((USHORT)lError), pszText);
    return szBuf;
}

/*!
 * @brief Human-readable name for a GOCA order code.
 *
 * @param [in] uCode  Order code (OCODE_*).
 * @return Static string with the order mnemonic; "?" for unknown codes.
 */
const char *GocaOrderName(UCHAR uCode)
{
    switch (uCode) {
        case /* X'00' */ OCODE_GNOP1:   return "GNOP1";
        case /* X'01' */ OCODE_GCOMT:   return "GCOMT";
        case /* X'04' */ OCODE_GSGCH:   return "GSGCH";
        case /* X'08' */ OCODE_GSPS:    return "GSPS";
        case /* X'0A' */ OCODE_GSCOL:   return "GSCOL";
        case /* X'0C' */ OCODE_GSMX:    return "GSMX";
        case /* X'0D' */ OCODE_GSBMX:   return "GSBMX";
        case /* X'11' */ OCODE_GSFLW:   return "GSFLW";
        case /* X'18' */ OCODE_GSLT:    return "GSLT";
        case /* X'19' */ OCODE_GSLW:    return "GSLW";
        case /* X'1A' */ OCODE_GSLE:    return "GSLE";
        case /* X'1B' */ OCODE_GSLJ:    return "GSLJ";
//        case /* X'20' */ OCODE_GSCLT:    return "GSCLT";  AFP GOCA
        case /* X'21' */ OCODE_GSCP:    return "GSCP";
        case /* X'22' */ OCODE_GSAP:    return "GSAP";
        case /* X'26' */ OCODE_GSECOL:  return "GSECOL";
        case /* X'28' */ OCODE_GSPT:    return "GSPT";
        case /* X'29' */ OCODE_GSMT:    return "GSMT";
        case /* X'33' */ OCODE_GSCC:    return "GSCC";
        case /* X'34' */ OCODE_GSCA:    return "GSCA";
        case /* X'35' */ OCODE_GSCH:    return "GSCH";
        case /* X'37' */ OCODE_GSMC:    return "GSMC";
        case /* X'38' */ OCODE_GSCS:    return "GSCS";
        case /* X'39' */ OCODE_GSCR:    return "GSCR";
        case /* X'3A' */ OCODE_GSCD:    return "GSCD";
        case /* X'3B' */ OCODE_GSMP:    return "GSMP";  // Obsolete in AFP
        case OCODE_GPSMP:    return "GPSMP";
        case /* X'3C' */ OCODE_GSMS:    return "GSMS";
        case /* X'3E' */ OCODE_GEPROL:  return "GEPROL";
//        case /* X'5E' */ OCODE_GECP:    return "GECP"; AFP COCA
        case /* X'60' */ OCODE_GEAR:    return "GEAR";
        case /* X'68' */ OCODE_GBAR:    return "GBAR";
        case /* X'80' */ OCODE_GCBOX:   return "GCBOX";
        case /* X'C0' */ OCODE_GBOX:    return "GBOX";
        case /* X'81' */ OCODE_GCLINE:  return "GCLINE";
        case /* X'C1' */ OCODE_GLINE:   return "GLINE";
        case /* X'82' */ OCODE_GCMRK:   return "GCMRK";
        case /* X'C2' */ OCODE_GMRK:    return "GMRK";
        case /* X'83' */ OCODE_GCCHST:  return "GCCHST";
        case /* X'C3' */ OCODE_GCHST:   return "GCHST";
        case /* X'85' */ OCODE_GCFLT:   return "GCFLT";
        case /* X'C5' */ OCODE_GFLT:    return "GFLT";
        case /* X'87' */ OCODE_GCFARC:  return "GCFARC";
        case /* X'C7' */ OCODE_GFARC:   return "GFARC";

        case /* X'43' */ OCODE_GSPIK:   return "GSPIK";
        case OCODE_GPSPIK:   return "GPSPIK";

        case /* X'91' */ OCODE_GCBIMG:  return "GCBIMG";
        case /* X'92' */ OCODE_GIMD:    return "GIMD";
        case /* X'93' */ OCODE_GEIMG:   return "GEIMG";
        case /* X'A0' */ OCODE_GSPRP:   return "GSPRP";
        case /* X'A1' */ OCODE_GCRLINE: return "GCRLINE";
        case /* X'A3' */ OCODE_GCPARC:  return "GCPARC";
        case /* X'A5' */ OCODE_GCBEZ:   return "GCBEZ"; //?? name differs
//        case /* X'B2' */ OCODE_GSPCOL:  return "GSPCOL"; AFP GOCA
        case /* X'D1' */ OCODE_GBIMG:   return "GBIMG";
//        case /* X'DE' */ OCODE_GBCP:   return "GBCP"; AFP GOCA
//        case /* X'DF' */ OCODE_GDPT:   return "GDPT"; AFP GOCA
        case /* X'E1' */ OCODE_GRLINE:  return "GRLINE";
        case /* X'E3' */ OCODE_GPARC:   return "GPARC";
        case /* X'E5' */ OCODE_GBEZ:   return "GBEZ"; //??? name differs

        case OCODE_GPSCE:    return "GPSCE";
        case OCODE_GESD:     return "GESD";
        case OCODE_VLONG:    return "VLONG";
        case OCODE_GBSEG:    return "GBSEG";
        case /* X'71' */ OCODE_GESEG:   return "GESEG";
        case /* X'7D' */ OCODE_GCFIG:   return "GCFIG";
        case OCODE_GBEL:     return "GBEL";
        case OCODE_GEEL:     return "GEEL";
        case OCODE_GLABL:    return "GLABL";
        case OCODE_GBPTH:    return "GBPTH";
        case OCODE_GEPTH:    return "GEPTH";
        case OCODE_GFPTH:    return "GFPTH";
        case OCODE_GOPTH:    return "GOPTH";
        case OCODE_GMPTH:    return "GMPTH";
        case OCODE_GSCPTH:   return "GSCPTH";
        case OCODE_GPOP:     return "GPOP";
        case OCODE_GPSCOL:   return "GPSCOL";
        case OCODE_GPSECOL:  return "GPSECOL";
        case OCODE_GPSMX:    return "GPSMX";
        case OCODE_GPSBMX:   return "GPSBMX";
        case OCODE_GPSLT:    return "GPSLT";
        case OCODE_GPSLW:    return "GPSLW";
        case OCODE_GPSFLW:   return "GPSFLW";
        case OCODE_GPSLE:    return "GPSLE";
        case OCODE_GPSLJ:    return "GPSLJ";
        case OCODE_GPSMS:    return "GPSMS";
        case OCODE_GPSMT:    return "GPSMT";
        case OCODE_GPSPS:    return "GPSPS";
        case OCODE_GPSPT:    return "GPSPT";
        case OCODE_GPSCS:    return "GPSCS";
        case OCODE_GPSCD:    return "GPSCD";
        case OCODE_GPSCR:    return "GPSCR";
        case OCODE_GPSCP:    return "GPSCP";
        case OCODE_GPSAP:    return "GPSAP";
        case OCODE_GPSCC:    return "GPSCC";
        case OCODE_GPSMC:    return "GPSMC";
        case OCODE_GPSPRP:   return "GPSPRP";
        case OCODE_GPSCA:    return "GPSCA";
        case OCODE_GPSCH:    return "GPSCH";
        case OCODE_GSIA:     return "GSIA";
        case OCODE_GPSIA:    return "GPSIA";
        case OCODE_GSCE:     return "GSCE";
        case OCODE_GSVW:     return "GSVW";
        case OCODE_GPSVW:    return "GPSVW";
        case OCODE_GSTM:     return "GSTM";
        case OCODE_GPSTM:    return "GPSTM";
        case OCODE_GSCBE:    return "GSCBE";
        case OCODE_GPSCBE:   return "GPSCBE";
        case OCODE_GCALLS:   return "GCALLS";
        case OCODE_GSBCOL:   return "GSBCOL";
        case OCODE_GPSBCOL:  return "GPSBCOL";
        case OCODE_GSTV:     return "GSTV";
        case OCODE_GSSB:     return "GSSB";
        case OCODE_GARC:     return "GARC";
        case OCODE_GCARC:    return "GCARC";
        case OCODE_GSFLT:    return "GSFLT";
        case OCODE_GCSFLT:   return "GCSFLT";
        case OCODE_GCHSTM:   return "GCHSTM";
        case OCODE_GCCHSTM:  return "GCCHSTM";
        case OCODE_GBBLT:    return "GBBLT";
        case OCODE_GESCP:    return "GESCP";
        default:             return "?";
    }
}

