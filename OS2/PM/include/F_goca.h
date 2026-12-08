/*!
 * @file F_goca.h
 * @brief Common GOCA types and helpers shared by client and server.
 */
#ifndef F_GOCA_H
#define F_GOCA_H

#define INCL_BASE
#define INCL_GPIERRORS
#define INCL_PM
#include "F_platform.h"
#include "pmord.h"

#ifdef __cplusplus
extern "C" {
#endif

/*! @brief Size of a geometric parameters in the orders. */
typedef enum {
    GOCA_COORD_BYTE  = 1,   /*!< 8-bit geometric parameter. */
    GOCA_COORD_SHORT = 2,   /*!< 16-bit geometric parameter. */
    GOCA_COORD_LONG  = 4    /*!< 32-bit geometric parameter. */
} GOCA_COORD_SIZE;

/*! @brief Byte order of geometric parameters in the orders. */
typedef enum {
    GOCA_ENDIAN_LE,         /*!< Least-significant byte first (x86, PC).  */
    GOCA_ENDIAN_BE          /*!< Most-significant byte first (360, S370). */
} GOCA_COORD_ENDIAN;

/*! @brief Attribute stack depth (implementation-defined limit).
Exceeding the limit raises GOCA_EC_STACK_OVERFLOW.
*/
#define GOCA_STACK_DEPTH  64

/*! @brief Kind of state held by one attribute-stack entry. */
#define GOCA_STACK_ATTR       0   /*!< Primitive attributes, selected by masks. */
#define GOCA_STACK_CURPOS     1   /*!< Current position.                        */
#define GOCA_STACK_ARCPARAMS  2   /*!< Arc parameters.                          */
#define GOCA_STACK_VIEWWINDOW 3   /*!< Viewing window (clip limits).            */
#define GOCA_STACK_PICKID  4
#define GOCA_STACK_MODELXFORM 5   /*!< Model transform (six 2-D elements).      */

/*!
@brief Saved model transform: the six two-dimensional matrix elements.
Mirrors the GRE XFORM layout without pulling pmddi.h into this header,
so F_goca.h stays independent of the DDI include order.
*/
typedef struct _GOCA_XFORM6 {
    FIXED fxM11;   /*!< M11, FIXED 16.16. */
    FIXED fxM12;   /*!< M12, FIXED 16.16. */
    FIXED fxM21;   /*!< M21, FIXED 16.16. */
    FIXED fxM22;   /*!< M22, FIXED 16.16. */
    LONG  lM41;    /*!< M41, translation X. */
    LONG  lM42;    /*!< M42, translation Y. */
} GOCA_XFORM6;

/*!
 * @brief One attribute-stack entry.
 * A Push-and-Set order saves the current value of everything it is about
 * to change; one Pop restores one entry. The masks select which parts of
 * the saved bundles are applied, so a shorthand order that sets the same
 * attribute in several primitive types is saved and restored as a unit.
 * Drawing defaults are invariant during a drawing process and are not
 * saved. The masks must cover exactly the attributes the paired Set order
 * applies.
 */
typedef struct _GOCA_STACK_ENTRY {
    UCHAR  uchKind;        /*!< GOCA_STACK_* selector.              */
    USHORT usLine;         /*!< LBB_* mask to restore, 0 = skip.    */
    USHORT usChar;         /*!< CBB_* mask to restore, 0 = skip.    */
    USHORT usMarker;       /*!< MBB_* mask to restore, 0 = skip.    */
    USHORT usArea;         /*!< ABB_* mask to restore, 0 = skip.    */
    USHORT usImage;        /*!< IBB_* mask to restore, 0 = skip.    */
    USHORT usLineDefs;     /*!< LBB_* bits that were drawing default. */
    USHORT usCharDefs;     /*!< CBB_* bits that were drawing default. */
    USHORT usMarkerDefs;   /*!< MBB_* bits that were drawing default. */
    USHORT usAreaDefs;     /*!< ABB_* bits that were drawing default. */
    USHORT usImageDefs;    /*!< IBB_* bits that were drawing default. */
    union {
        struct {
            LINEBUNDLE   lb;   /*!< Saved line attributes.      */
            CHARBUNDLE   cb;   /*!< Saved character attributes. */
            MARKERBUNDLE mb;   /*!< Saved marker attributes.    */
            AREABUNDLE   ab;   /*!< Saved area attributes.      */
            IMAGEBUNDLE  ib;   /*!< Saved image attributes.     */
        } bundles;
        POINTL    ptlCurPos;   /*!< Saved current position.     */
        ARCPARAMS ap;          /*!< Saved arc parameters.       */
        LONG lPickId;
        RECTL     rclViewWindow;   /*!< Saved viewing window.       */
        GOCA_XFORM6 xformModel;    /*!< Saved model transform.      */
    } u;
} GOCA_STACK_ENTRY;


/* ----------------------------------------------------------------------- */
/*  Segment management                                                      */
/* ----------------------------------------------------------------------- */

#define GOCA_MAX_SEGMENTS       256   /* Maximum number of definable segments   */
#define GOCA_MAX_SEGMENT_DEPTH  16    /* Maximum nesting depth of segment calls */

/*!
 * @brief Description of a single segment.
 */
typedef struct _GOCA_SEGMENT {
    ULONG   id;             /*!< SEGID (segment identifier).                  */
    PBYTE   pbOrders;       /*!< Pointer to the segment data in the stream.   */
    ULONG   cbOrders;       /*!< Length of the segment data in bytes.         */
    BOOL    bChained;       /*!< TRUE if the segment is chained.              */
    BOOL    bDefined;       /*!< TRUE if the segment is fully defined.        */
    UCHAR   fbFlag1;        /*!< Segment Properties 1 as encoded.             */
    UCHAR   fbFlag2;        /*!< Segment Properties 2 as encoded.             */
    BOOL    bVisible;       /*!< INVISIBLE cleared: drawn as part of chain.   */
    BOOL    bPropVisible;   /*!< PROPINV: propagate visibility.               */
    BOOL    bDetectable;    /*!< PICK: participates in correlation.           */
    BOOL    bPropDetect;    /*!< PROPICK: propagate detectability.            */
    BOOL    bHighlight;     /*!< HILITE: highlighted.                         */
    BOOL    bPropHighlight; /*!< PROPHI: propagate highlighting.              */
    BOOL    bDynamic;       /*!< DYNAMIC: dynamic segment.                    */
    BOOL    bFastChain;     /*!< FASTCH: fast chaining.                       */
    UCHAR   uchChPos;       /*!< CHPOS: chain position, 0-3.                  */
    BOOL    bProlog;        /*!< PROLOG: a segment prolog follows.            */
    BOOL    bTransformable; /*!< TRANSFORMABLE: segment accepts a transform.  */
    UCHAR   uchApp;         /*!< APP: 0 = new, 3 = append.                    */
    BOOL    bDataFlag;      /*!< DATAFL as encoded.                           */
} GOCA_SEGMENT;

/*!
@brief Call-stack entry for a segment invocation.
On segment call the current state (position, arc parameters, pick
identifier, all primitive attribute bundles, the geometric parameter
format, the attribute stack depth and the image bracket state) is saved
so that it can be restored after return.
*/
typedef struct _GOCA_CALL_FRAME {
    ULONG       ulSegmentId;        /*!< Identifier of the called segment.     */
    POINTL      ptlSavedPosition;   /*!< Saved current position.               */
    ARCPARAMS   apSavedArcParams;   /*!< Saved arc parameters.                 */
    LONG        lSavedPickId;       /*!< Saved pick identifier.                */

    /* Saved attribute bundles */
    LINEBUNDLE  lbSaved;
    CHARBUNDLE  cbSaved;
    MARKERBUNDLE mbSaved;
    AREABUNDLE  abSaved;
    IMAGEBUNDLE ibSaved;

    /* Default-attribute masks obtained via GreGetAttributes */
    USHORT      usLineDefs;
    USHORT      usCharDefs;
    USHORT      usMarkerDefs;
    USHORT      usAreaDefs;
    USHORT      usImageDefs;

    /* Drawing process controls and parser state preserved across the call */
    GOCA_COORD_SIZE   coordSizeSaved;    /*!< Geometric parameter width.       */
    GOCA_COORD_ENDIAN coordEndianSaved;  /*!< Geometric parameter byte order.  */
    ULONG             uStackDepthSaved;  /*!< Attribute stack depth.           */
    BOOL              bInImageSaved;     /*!< Image bracket state.             */
    GOCA_XFORM6       xformSavedModel;   /*!< Model transform across the call. */
} GOCA_CALL_FRAME;

/*!
 * @brief Parser context.
 *
 * Holds the target HDC and the four GOCA foreground bundles, which are
 * kept in sync with the DC between orders so that GOCA attribute orders
 * only touch the fields they set.
 */
typedef struct _GPS {
    HAB      hab;         /*!< Anchor block handle for WinGetLastError */
    HDC      hdc;         /*!< Target DC (Gre* handle).               */
    PBYTE    pbStream;    /*!< Order stream.                          */
    ULONG    cbStream;    /*!< Stream size.                           */
    ULONG    uPos;        /*!< Current offset.                        */

    ULONG            uStackDepth;              /*!< Attribute stack depth. */
    GOCA_STACK_ENTRY aStack[GOCA_STACK_DEPTH]; /*!< Attribute stack.       */

    GOCA_COORD_SIZE   coordSize;    /*!< BYTE or SHORT or LONG.       */
    GOCA_COORD_ENDIAN coordEndian;  /*!< LE or BE.                    */

    LONG      lPickId;            /* Current pick/correlation identifier */

    /* Image state (GBIMG/GCBIMG -> GIMD -> GEIMG) */
    BOOL      bInImage;           /* TRUE between Begin Image and End Image */
    POINTL    ptlImageOrigin;     /* Top-left origin in GPS coordinates */
    USHORT    usImageWidth;       /* Width in pels */
    USHORT    usImageHeight;      /* Height in rows */
    USHORT    usImageCurrentRow;  /* Current GIMD row index */
    PBYTE     pbImageData;        /* Accumulated bottom-up padded bitmap buffer */
    ULONG     cbImageRowBytes;    /* Bytes per row in GOCA stream: (WIDTH+7)/8 */
    ULONG     cbImageStride;      /* Bytes per row in PM bitmap: ((WIDTH+31)/32)*4 */
    HBITMAP   hbmImage;           /* Temporary bitmap handle (optional) */

    GOCA_SEGMENT    aSegments[GOCA_MAX_SEGMENTS];
    ULONG           cSegments;                      /* Number of defined segments */
    GOCA_CALL_FRAME aCallStack[GOCA_MAX_SEGMENT_DEPTH];
    ULONG           uCallDepth;                     /* Current call nesting depth */
    BOOL            bInSegmentDefinition;           /* TRUE during definition     */
    ULONG           ulCurrentSegmentIndex;          /* Index of current segment   */

    LONG     lError;
    ULONG    uErrOffset;
    UCHAR    uErrOrder;
} GPS;

#include <F_gocaerr.h>

/* Parser return codes.
 * GOCA_OK and the positive GOCA_EC_* codes (F_gocaerr.h) are architectural
 * results. The negative code reports an implementation failure for which
 * the architecture defines no exception condition. */
#define GOCA_OK            0   /*!< No error.                       */
#define GOCA_ERR_NOMEM    -3   /*!< Out of memory.                  */

/*! @brief Select geometric parameters size and byte order explicitly. */
static inline void GocaSetFormat(GPS *c, GOCA_COORD_SIZE size,
                                 GOCA_COORD_ENDIAN endian)
{
    c->coordSize   = size;
    c->coordEndian = endian;
}

/*!
 * @brief Host platform byte order.
 *
 * On x86 (OS/2, Win32) this is LE; on S/370 and PowerPC-BE this is BE.
 * The wire format defaults to host order because PM GPI can write only
 * native formats (DFORM_PCSHORT/PCLONG on x86, DFORM_S370SHORT on S/370).
 * The parser can read all four; only the writer is host-limited.
 */
static inline GOCA_COORD_ENDIAN GocaHostEndian(void)
{
#if defined(__BYTE_ORDER__) && defined(__ORDER_BIG_ENDIAN__) \
    && __BYTE_ORDER__ == __ORDER_BIG_ENDIAN__
    return GOCA_ENDIAN_BE;
#elif defined(__BIG_ENDIAN__) || defined(_BIG_ENDIAN) || defined(WORDS_BIGENDIAN)
    return GOCA_ENDIAN_BE;
#else
    return GOCA_ENDIAN_LE;   /* x86 (OS/2, Win32), i386, AMD64 */
#endif
}

/*! @brief Select geometric parameters size and byte order from PS flOptions. */
static inline void GocaSetFormatFromOptions(GPS *c, ULONG flOptions)
{
    GOCA_COORD_SIZE   size   = GOCA_COORD_LONG;
    GOCA_COORD_ENDIAN endian = GocaHostEndian();

    if ((flOptions & 0x0000FF00UL) == GPIF_SHORT) {
        size = GOCA_COORD_SHORT;
    }
    GocaSetFormat(c, size, endian);
}

/*!
 * @brief Write an unsigned 16-bit value in the Big Endian byte order.
 *
 * Used wherever a fixed 2-byte field must be encoded (e.g. the colour
 * index of GSECOL) regardless of the current coordSize.
 *
 * @param [in] c   GOCA context (uses c->coordEndian).
 * @param [out] p  Destination buffer.
 * @param [in]  v  Value to write.
 * @return Number of bytes written (always 2).
 */
static inline ULONG GocaPutU16(PBYTE p, USHORT v)
{
    ((SWPUSHORT *)p)->HiByte = (UCHAR)(v >> 8);
    ((SWPUSHORT *)p)->LoByte = (UCHAR)v;
    return 2;
}

/*!
 * @brief Write an unsigned 32-bit value in the Big Endian byte order.
 * @return Number of bytes written (always 4).
 */
static inline ULONG GocaPutU32(PBYTE p, ULONG v)
{
    ((SWPULONG *)p)->HiWord.HiByte = (UCHAR)(v >> 24);
    ((SWPULONG *)p)->HiWord.LoByte = (UCHAR)(v >> 16);
    ((SWPULONG *)p)->LoWord.HiByte = (UCHAR)(v >> 8);
    ((SWPULONG *)p)->LoWord.LoByte = (UCHAR)v;
    return 4;
}
/*!
 * @brief Read an unsigned 16-bit value in Big Endian byte order.
 */
static inline USHORT GocaGetU16(const BYTE *p)
{
    return (USHORT)((((const SWPUSHORT*)p)->HiByte << 8) | ((const SWPUSHORT*)p)->LoByte);
}   

/*!
 * @brief Read an unsigned 32-bit value in the Big Endian order.
 */
static inline ULONG GocaGetU32(const BYTE *p)
{
    return ((ULONG)(((const SWPULONG *)p)->HiWord.HiByte) << 24) |
           ((ULONG)(((const SWPULONG *)p)->HiWord.LoByte) << 16) |
           ((ULONG)(((const SWPULONG *)p)->LoWord.HiByte) << 8)  |
            (ULONG)(((const SWPULONG *)p)->LoWord.LoByte);
}

/*!
 * @brief Read geometric parameters.
 */
static inline LONG GocaGetCoord(GPS *c, const BYTE *p)
{
    switch (c->coordSize) {
    case GOCA_COORD_BYTE:
        return (LONG)(CHAR)p[0];
        
    case GOCA_COORD_SHORT:
        if (c->coordEndian == GOCA_ENDIAN_LE)
            return (LONG)(SHORT)(((USHORT)p[1] << 8) | p[0]);
        else
            return (LONG)(SHORT)GocaGetU16(p);
            
    case GOCA_COORD_LONG:
        if (c->coordEndian == GOCA_ENDIAN_LE)
            return (LONG)(((ULONG)p[3] << 24) | ((ULONG)p[2] << 16) |
                          ((ULONG)p[1] << 8)  |  (ULONG)p[0]);
        else
            return (LONG)GocaGetU32(p);
            
    default:
        return 0;
    }
}

/*!
@brief Read a multiplier value from the order stream.

The multiplier format depends on the current coordSize:
- BYTE or SHORT: 2 bytes, FIXED88 (unsigned 8.8 fixed-point)
- LONG: 4 bytes, FIXED (signed 16.16 fixed-point)

The value is converted to FIXED (16.16) for use with Gre* functions.

@param [in] c  GOCA context (coordSize, coordEndian).
@param [in] p  Pointer to the first byte of the multiplier.
@return The multiplier as a FIXED (16.16) value.
*/
static inline FIXED GocaGetMult(GPS *c, const BYTE *p)
{
    if (c->coordSize == GOCA_COORD_LONG) {
        /* FIXED: 32-bit signed 16.16, coordEndian */
        ULONG rawMult32;
        if (c->coordEndian == GOCA_ENDIAN_LE)
            rawMult32 = ((ULONG)p[3] << 24) | ((ULONG)p[2] << 16) |
                        ((ULONG)p[1] << 8)  |  (ULONG)p[0];
        else
            rawMult32 = GocaGetU32(p);
        return (FIXED)rawMult32;
    } else {
        /* FIXED88: 16-bit unsigned 8.8, coordEndian */
        USHORT rawMult16;
        if (c->coordEndian == GOCA_ENDIAN_LE)
            rawMult16 = (USHORT)(((USHORT)p[1] << 8) | p[0]);
        else
            rawMult16 = GocaGetU16(p);
        /* Convert 8.8 to 16.16 by shifting left 8 bits */
        return (FIXED)((ULONG)rawMult16 << 8);
    }
}

/*!
 * @brief Write one geometric parameter in the context's current PS format.
 *
 * @param [in] c   GOCA context (uses c->coordSize / c->coordEndian).
 * @param [out] p  Destination buffer.
 * @param [in]  v  Coordinate value.
 * @return Number of bytes written (1, 2, or 4).
 */
static inline ULONG GocaPutCoord(GPS *c, PBYTE p, LONG v)
{
    switch (c->coordSize) {
    case GOCA_COORD_BYTE:
        p[0] = (BYTE)v;
        return 1;
        
    case GOCA_COORD_SHORT:
        if (c->coordEndian == GOCA_ENDIAN_LE) {
            p[0] = (BYTE)v;
            p[1] = (BYTE)(v >> 8);
        } else {
            GocaPutU16(p, (USHORT)v);
        }
        return 2;
        
    case GOCA_COORD_LONG:
        if (c->coordEndian == GOCA_ENDIAN_LE) {
            p[0] = (BYTE)v;
            p[1] = (BYTE)(v >> 8);
            p[2] = (BYTE)(v >> 16);
            p[3] = (BYTE)(v >> 24);
        } else {
            GocaPutU32(p, (ULONG)v);
        }
        return 4;
        
    default:
        return 0;
    }
}

/*!
 * @brief Wire length of the order starting at p (0 on truncation).
 *
 * Format predicates are from pmord.h:
 *   BYTE_ORDER(oc)   - 1 byte
 *   SHORT_ORDER(oc)  - 2 bytes
 *   oc == OCODE_VLONG - 4 + U16 from p+2
 *   otherwise        - long, 2 + p[1]
 */
static inline ULONG GocaOrderLength(const BYTE *p, ULONG cbAvail)
{
    UCHAR oc;
    if (cbAvail < 1) return 0;
    oc = p[0];
    if (BYTE_ORDER(oc))  return 1;
    if (oc == OCODE_VLONG) {
        if (cbAvail < 4) return 0;
        return 4u + GocaGetU16(p + 2);
    }
    if (SHORT_ORDER(oc)) return 2;
    if (cbAvail < 2) return 0;
    return 2u + (ULONG)p[1];
}

#ifdef __cplusplus
}
#endif
#endif /* F_GOCA_H */
