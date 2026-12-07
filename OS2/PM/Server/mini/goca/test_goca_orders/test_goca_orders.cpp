/*!
 * @file test_goca_orders.cpp
 * @brief Tests of the GOCA drawing-order parser (goca_parser.cpp).
 *
 * Coverage: the union of the drawing orders of the three dialect specs -
 * all 124 entries of pmord.h (120 OCODE_* order codes and 4 OCODEQ_*
 * qualifiers) plus the orders that only AFPC-0008-03 or GDDM SC33-0868
 * define - in every GOCA dialect the order belongs to and in every
 * coordinate format of that dialect:
 *
 *   PM     GpiPutData drawing orders: DFORK_PCLONG (4 bytes, little-endian,
 *          the default), DFORK_PCSHORT (2 bytes, little-endian),
 *          DFORK_S370SHORT (2 bytes, big-endian)
 *   AFP    GOCA for AFP (AFPC-0008-03): 2 bytes, big-endian
 *   GDDM   GDF drawing orders: 2 bytes, big-endian, and the one-byte form
 *          selected by the picture prolog
 *
 * Three layers of tests:
 *   1. Generic, for each pmord.h entry: a well-formed order is accepted and
 *      the whole stream is consumed; the same order cut at several byte
 *      counts raises EC-0008 and names the offset and the code of the order.
 *   2. Effect of every order the parser handles: return code, attribute and
 *      current-position state and the Gre* calls issued (the calls are
 *      recorded by goca_test_mock.h (the mock implements the real
 *      Gre32Entry2..10 entry points of pmddim.h and dispatches on the
 *      NGre* ordinals; only authentic headers are used)
 *   3. Exception conditions: wrong length, reserved bits and bytes, area
 *      and stack rules, unallocated codes.
 *
 * Streams are encoded at run time in the format of the current profile, as
 * test_goca_stack.c does with its LE32 / BE16 macros.
 *
 * Every check asserts a requirement of the dialect specifications - AFPC
 * 0008-03 (AFP GOCA Reference), GDDM SC33-0868 (Table 20 and the GDF order
 * descriptions of chapter 10) and the PM Programming Reference chapter 27
 * as encoded in pmord.h.  A failing check is a defect of the parser against
 * the specification; the suite never encodes a deviation as an expected
 * result.  A defect tag (pszDefect) only names the group of the defect for
 * the defect report; it never changes pass/fail.
 *
 * Output (the format of test_pmpipe.cpp):
 *   GOCA_TEST: starting
 *   GOCA_TEST: [PASS] <check> / <profile>            (hidden by GOCA_TEST_QUIET=1)
 *   GOCA_TEST: [FAIL] <check> / <profile> [(defect: <tag>)]
 *   GOCA_TEST: RESULT PASS (passed/total) | GOCA_TEST: RESULT FAIL (passed/total)
 *
 * Entry point for the project's test driver (the same contract as
 * RunStackTests in test_goca_stack.c):
 *   int RunGocaOrderTests(HDC hdc);    returns the number of failed checks
 * main() exists only for the standalone mock build and calls
 * RunGocaOrderTests(0); the mock ignores the DC handle.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>
#define INCL_PM
#define INCL_GPIERRORS
#include <F_platform.h>

/* glibc's <endian.h> (included by <stdlib.h>) defines BYTE_ORDER as a
   constant; pmord.h needs the macro BYTE_ORDER(oc) and defines it.  Drop the
   system definition first, so that pmord.h does not redefine it.  The value
   is not needed again below, so a plain #undef is enough; #pragma push_macro
   is a GNU extension that Open Watcom does not support. */
#ifdef BYTE_ORDER
#undef BYTE_ORDER
#endif

#include "goca_parser.hpp"

#ifdef GOCA_TEST_USE_MOCK
/* goca_test_mock.h implements the production entry points Gre32Entry2..10
   with the exact APIENTRY signatures pmddim.h declares and dispatches the
   NGre* call ordinal of every thunk-macro expansion to its recording
   handlers.  The thunk macros of the real pmddim.h stay active in this
   TU: no stub headers, no include-path shadowing and no #undef anywhere.
   Without GOCA_TEST_USE_MOCK the same macros send the calls to the real
   PMGRE dispatch, exactly as in the server build. */
#include "goca_test_mock.h"
#endif

/* The parser body is compiled into this translation unit.  Its Gre* calls
   land in the local Gre32EntryN dispatchers of goca_test_mock.h.  The TU
   is built only with -dGOCA_TEST_USE_MOCK (the checks read the mock's
   call log); the production goca_parser.obj is compiled separately by the
   server makefile with the same authentic headers. */
#include "goca_parser.cpp"

/* ======================================================================== */
/*  Dialects and coordinate formats                                         */
/* ======================================================================== */

#define DIA_PM     0x0001UL     /* PM GPI drawing orders (all of pmord.h)   */
#define DIA_AFP    0x0002UL     /* GOCA for AFP                              */
#define DIA_GDDM   0x0004UL     /* GDDM GDF drawing orders                   */
#define DIA_ALL    (DIA_PM | DIA_AFP | DIA_GDDM)

typedef struct _PROFILE {
    const char       *pszName;
    GOCA_COORD_SIZE   size;      /* width of one geometric parameter          */
    GOCA_COORD_ENDIAN endian;    /* byte order of geometric parameters        */
    ULONG             fDialect;
} PROFILE;

/* bits of CASE.fProfiles */
#define PROF_LONGLE    0x0001UL   /* PM, DFORK_PCLONG                          */
#define PROF_SHORTLE   0x0002UL   /* PM, DFORK_PCSHORT                         */
#define PROF_SHORTBE   0x0004UL   /* PM, DFORK_S370SHORT                       */
#define PROF_AFP       0x0008UL   /* AFP                                        */
#define PROF_GDDMHW    0x0010UL   /* GDDM, halfword coordinates                 */
#define PROF_GDDMBYTE  0x0020UL   /* GDDM, one-byte coordinates                 */
#define PROF_PM        (PROF_LONGLE | PROF_SHORTLE | PROF_SHORTBE)
#define PROF_GDDM      (PROF_GDDMHW | PROF_GDDMBYTE)
#define PROF_SHORTALL  (PROF_SHORTLE | PROF_SHORTBE | PROF_AFP | PROF_GDDMHW)
#define PROF_ALL       (PROF_LONGLE | PROF_SHORTLE | PROF_SHORTBE | \
                        PROF_AFP | PROF_GDDMHW | PROF_GDDMBYTE)

static PROFILE g_aProfile[] = {
    { "PM-LONG-LE",    GOCA_COORD_LONG,  GOCA_ENDIAN_LE, DIA_PM   },
    { "PM-SHORT-LE",   GOCA_COORD_SHORT, GOCA_ENDIAN_LE, DIA_PM   },
    { "PM-SHORT-BE",   GOCA_COORD_SHORT, GOCA_ENDIAN_BE, DIA_PM   },
    { "AFP-SHORT-BE",  GOCA_COORD_SHORT, GOCA_ENDIAN_BE, DIA_AFP  },
    { "GDDM-HALFWORD", GOCA_COORD_SHORT, GOCA_ENDIAN_BE, DIA_GDDM },
    { "GDDM-BYTE",     GOCA_COORD_BYTE,  GOCA_ENDIAN_BE, DIA_GDDM },
};
#define PROFILE_COUNT  ((int)(sizeof(g_aProfile) / sizeof(g_aProfile[0])))

/* ======================================================================== */
/*  Test counters, check()                                                  */
/* ======================================================================== */

int   g_gocaFail    = 0;      /* failed checks = defects against the specs    */
int   g_gocaTotal   = 0;      /* checks that count                           */
static int   g_quiet    = 0;      /* GOCA_TEST_QUIET=1: hide PASS lines      */
static const char *g_pszDefect = NULL; /* defect group of the current case */
static const char *g_pszCase    = "";
static const char *g_pszProfile = "";
static HDC   g_hdc  = 0;

/* Bounded formatting for every message of the test.  Open Watcom documents
   the bounded formatter as _vbprintf (stdio.h); the C99 vsnprintf is used
   elsewhere.  The test messages are short and fully controlled, so either
   call stays inside the caller's buffer. */
static void FmtB(char *pszDst, ULONG cbDst, const char *fmt, va_list ap)
{
#if defined(__WATCOMC__)
    _vbprintf(pszDst, cbDst - 1, fmt, ap);
    pszDst[cbDst - 1] = '\0';
#else
    vsnprintf(pszDst, cbDst, fmt, ap);
#endif
}

static void FmtS(char *pszDst, ULONG cbDst, const char *fmt, ...)
{
    va_list ap;

    va_start(ap, fmt);
    FmtB(pszDst, cbDst, fmt, ap);
    va_end(ap);
}

#if defined(__GNUC__) && !defined(__WATCOMC__)
static const char *Fmt(const char *fmt, ...) __attribute__((format(printf, 1, 2)));
#endif
static const char *Fmt(const char *fmt, ...)
{
    static char ab[4][256];
    static int  i = 0;
    char       *p = ab[i];
    va_list     ap;

    i = (i + 1) & 3;
    va_start(ap, fmt);
    FmtB(p, sizeof(ab[0]), fmt, ap);
    va_end(ap);
    return p;
}

static void check(int ok, const char *what)
{
    g_gocaTotal++;
    if (ok) {
        if (!g_quiet)
            printf("GOCA_TEST: [PASS] %s: %s / %s\n",
                   g_pszCase, what, g_pszProfile);
    } else {
        g_gocaFail++;
        if (g_pszDefect)
            printf("GOCA_TEST: [FAIL] %s: %s / %s (defect: %s)\n",
                   g_pszCase, what, g_pszProfile, g_pszDefect);
        else
            printf("GOCA_TEST: [FAIL] %s: %s / %s\n",
                   g_pszCase, what, g_pszProfile);
    }
}

static const char *EcText(LONG rc)
{
    if (rc == GOCA_OK)        return "GOCA_OK";
    if (rc == GOCA_ERR_NOMEM) return "GOCA_ERR_NOMEM";
    return Fmt("EC-%04X", (unsigned)rc);
}

/* ======================================================================== */
/*  State of the DC after the stream                                        */
/*                                                                         */
/* In the mock build the state is read from the model directly, so that    */
/* the checks never add calls to the recorded log.  With the real Gre*     */
/* layer the same information is queried from the DC.                      */
/* ======================================================================== */

typedef union _ANYBUNDLE {
    LINEBUNDLE   lb;
    CHARBUNDLE   cb;
    MARKERBUNDLE mb;
    AREABUNDLE   ab;
    IMAGEBUNDLE  ib;
} ANYBUNDLE;

static POINTL g_ptlStart;      /* current position before the stream is parsed */

/* Value of the attribute selected by flMask inside a bundle.  fY selects the
   Y component of the cell size / reference point (CBB_BOX/MBB_BOX are one
   bit covering both coordinates in the authentic pmgpi.h). */
static LONG FieldValue(LONG lPrim, ULONG flMask, const void *pbun, int fY = 0)
{
    switch (lPrim) {
    case PRIM_LINE: {
        const LINEBUNDLE *b = (const LINEBUNDLE *)pbun;
        if (flMask & LBB_COLOR)         return b->lColor;
        if (flMask & LBB_WIDTH)         return b->fxWidth;
        if (flMask & LBB_TYPE)          return b->usType;
        if (flMask & LBB_END)           return b->usEnd;
        if (flMask & LBB_JOIN)          return b->usJoin;
        if (flMask & LBB_MIX_MODE)      return b->usMixMode;
        if (flMask & LBB_BACK_MIX_MODE) return b->usBackMixMode;
        break;
    }
    case PRIM_CHAR: {
        const CHARBUNDLE *b = (const CHARBUNDLE *)pbun;
        if (flMask & CBB_BOX)           return fY ? b->sizfxCell.cy
                                                  : b->sizfxCell.cx;
        if (flMask & CBB_COLOR)         return b->lColor;
        if (flMask & CBB_MIX_MODE)      return b->usMixMode;
        if (flMask & CBB_BACK_MIX_MODE) return b->usBackMixMode;
        if (flMask & CBB_SET)           return b->usSet;
        if (flMask & CBB_MODE)          return b->usPrecision;
        if (flMask & CBB_DIRECTION)     return b->usDirection;
        break;
    }
    case PRIM_MARKER: {
        const MARKERBUNDLE *b = (const MARKERBUNDLE *)pbun;
        if (flMask & MBB_BOX)           return fY ? b->sizfxCell.cy
                                                  : b->sizfxCell.cx;
        if (flMask & MBB_COLOR)         return b->lColor;
        if (flMask & MBB_MIX_MODE)      return b->usMixMode;
        if (flMask & MBB_BACK_MIX_MODE) return b->usBackMixMode;
        if (flMask & MBB_SET)           return b->usSet;
        if (flMask & MBB_SYMBOL)        return b->usSymbol;
        break;
    }
    case PRIM_AREA: {
        const AREABUNDLE *b = (const AREABUNDLE *)pbun;
        if (flMask & ABB_COLOR)         return b->lColor;
        if (flMask & ABB_MIX_MODE)      return b->usMixMode;
        if (flMask & ABB_BACK_MIX_MODE) return b->usBackMixMode;
        if (flMask & ABB_SET)           return b->usSet;
        if (flMask & ABB_SYMBOL)        return b->usSymbol;
        if (flMask & ABB_REF_POINT)     return b->ptlRefPoint.x;
        break;
    }
    default: {
        const IMAGEBUNDLE *b = (const IMAGEBUNDLE *)pbun;
        if (flMask & IBB_COLOR)         return b->lColor;
        if (flMask & IBB_MIX_MODE)      return b->usMixMode;
        if (flMask & IBB_BACK_MIX_MODE) return b->usBackMixMode;
        break;
    }
    }
    return GPI_ERROR;
}

#ifdef GOCA_TEST_USE_MOCK

static POINTL StCurPos(void)  { return g_mock.ptlCur; }
static ARCPARAMS StArc(void)  { return g_mock.ap; }

static LONG StAttr(LONG lPrim, ULONG flMask, int fY = 0)
{
    return FieldValue(lPrim, flMask, BundleCur(lPrim), fY);
}
static ULONG StDefs(LONG lPrim, ULONG flMask)
{
    return *BundleDefs(lPrim) & flMask;
}
static LONG StDefault(LONG lPrim, ULONG flMask, int fY = 0)
{
    return FieldValue(lPrim, flMask, BundleDefault(lPrim), fY);
}

#else /* real Gre* layer */

static POINTL StCurPos(void)
{
    POINTL pt;
    GreGetCurrentPosition(g_hdc, &pt);
    return pt;
}
static ARCPARAMS StArc(void)
{
    ARCPARAMS ap;
    memset(&ap, 0, sizeof(ap));
    GreGetArcParameters(g_hdc, &ap);
    return ap;
}
static LONG StAttr(LONG lPrim, ULONG flMask, int fY = 0)
{
    ANYBUNDLE u;
    memset(&u, 0, sizeof(u));
    GreGetAttributes(g_hdc, lPrim, flMask, (PBUNDLE)&u);
    return FieldValue(lPrim, flMask, &u, fY);
}
static ULONG StDefs(LONG lPrim, ULONG flMask)
{
    ANYBUNDLE u;
    LONG      l;
    memset(&u, 0, sizeof(u));
    l = GreGetAttributes(g_hdc, lPrim, flMask, (PBUNDLE)&u);
    return (l == GPI_ALTERROR) ? 0 : ((ULONG)l & flMask);
}
static LONG StDefault(LONG lPrim, ULONG flMask, int fY = 0)
{
    ANYBUNDLE u;
    memset(&u, 0, sizeof(u));
    GreGetDefaultAttributes(g_hdc, lPrim, flMask, (PBUNDLE)&u);
    return FieldValue(lPrim, flMask, &u, fY);
}

#endif /* GOCA_TEST_USE_MOCK */

/* Reference point of the area bundle: two coordinates, read separately. */
static POINTL StRefPoint(void)
{
#ifdef GOCA_TEST_USE_MOCK
    return g_mock.ab.ptlRefPoint;
#else
    AREABUNDLE ab;
    memset(&ab, 0, sizeof(ab));
    GreGetAttributes(g_hdc, PRIM_AREA, ABB_REF_POINT, (PBUNDLE)&ab);
    return ab.ptlRefPoint;
#endif
}

/* ======================================================================== */
/*  Stream builder                                                          */
/* ======================================================================== */

#define GOCA_TEST_POISON  0xA5      /* every unused stream byte              */
#define STREAM_MAX        4096

typedef struct _STREAM { BYTE ab[STREAM_MAX]; ULONG cb; } STREAM;

static void Put8(STREAM *s, LONG v)
{
    if (s->cb < STREAM_MAX) s->ab[s->cb] = (BYTE)v;
    s->cb++;
}
/* Big-endian 16/32-bit values (SWPUSHORT / SWPULONG fields) */
static void Put16(STREAM *s, LONG v)
{
    Put8(s, (v >> 8) & 0xFF);
    Put8(s, v & 0xFF);
}
static void Put32(STREAM *s, LONG v)
{
    Put16(s, (v >> 16) & 0xFFFF);
    Put16(s, v & 0xFFFF);
}
/* One geometric parameter in the format of the context */
static void PutCoord(STREAM *s, const GOCA_CTX *c, LONG v)
{
    if (s->cb + 4 > STREAM_MAX) { s->cb += 4; return; }
    s->cb += GocaPutCoord((GOCA_CTX *)c, s->ab + s->cb, v);
}
static void PutPoint(STREAM *s, const GOCA_CTX *c, LONG x, LONG y)
{
    PutCoord(s, c, x);
    PutCoord(s, c, y);
}
/* Arc multiplier: FIXED (16.16) with LONG coordinates; otherwise FIXED88,
   which the parser reads as a 16-bit value in the coordinate byte order
   shifted left by 8 */
static void PutMult(STREAM *s, const GOCA_CTX *c, LONG v)
{
    if (c->coordSize == GOCA_COORD_LONG) {
        PutCoord(s, c, v);
    } else if (c->coordEndian == GOCA_ENDIAN_LE) {
        Put8(s, (v >> 8) & 0xFF);
        Put8(s, (v >> 16) & 0xFF);
    } else {
        Put16(s, (v >> 8) & 0xFFFF);
    }
}
/* Arc angle: 32 bits in the byte order of the geometric parameters */
static void PutAng(STREAM *s, const GOCA_CTX *c, LONG v)
{
    if (c->coordEndian == GOCA_ENDIAN_LE) {
        Put8(s, v & 0xFF);
        Put8(s, (v >> 8) & 0xFF);
        Put8(s, (v >> 16) & 0xFF);
        Put8(s, (v >> 24) & 0xFF);
    } else {
        Put32(s, v);
    }
}

static ULONG BeginLong(STREAM *s, LONG code)
{
    ULONG off;
    Put8(s, code);
    off = s->cb;
    Put8(s, 0);
    return off;                  /* position of the LENGTH byte */
}
static void EndLong(STREAM *s, ULONG off)
{
    s->ab[off] = (BYTE)(s->cb - off - 1);
}
static void PutShort2(STREAM *s, LONG code, LONG operand)
{
    Put8(s, code);
    Put8(s, operand);
}
static ULONG BeginVLong(STREAM *s, LONG qual)
{
    ULONG off;
    Put8(s, OCODE_VLONG);
    Put8(s, qual);
    off = s->cb;
    Put16(s, 0);
    return off;                  /* position of the 2-byte length */
}
static void EndVLong(STREAM *s, ULONG off)
{
    ULONG n = s->cb - off - 2;
    s->ab[off]     = (BYTE)(n >> 8);
    s->ab[off + 1] = (BYTE)(n & 0xFF);
}

/* ---- operand descriptors of the generic (layer 1) tests --------------- */

typedef enum {
    F_END = 0,    /* end of the field list                                  */
    F_U8,         /* 1 byte                                                 */
    F_U16,        /* 2 bytes, big-endian (SWPUSHORT)                        */
    F_U32,        /* 4 bytes, big-endian (SWPULONG, LONG, FIXED)            */
    F_COORD,      /* geometric parameter                                    */
    F_UNIT,       /* 1.0 in the fixed-point form of a geometric parameter   */
    F_MULT,       /* arc multiplier                                         */
    F_ANG,        /* arc angle                                              */
    F_STR,        /* 1 byte of string data                                  */
    F_FILL        /* v bytes of X'00'                                       */
} FIELDTYPE;

typedef struct _FIELD { FIELDTYPE type; LONG v; } FIELD;

#define F8(v)        { F_U8,    (v) }
#define F16(v)       { F_U16,   (v) }
#define F32(v)       { F_U32,   (v) }
#define FC(v)        { F_COORD, (v) }
#define FM(v)        { F_MULT,  (v) }
#define FA(v)        { F_ANG,   (v) }
#define FUNIT        { F_UNIT,  0 }
#define FFILL(n)     { F_FILL,  (n) }
#define FEND         { F_END,   0 }

static void PutFields(STREAM *s, const GOCA_CTX *c, const FIELD *pf)
{
    LONG i;

    for (; pf->type != F_END; pf++) {
        switch (pf->type) {
        case F_U8:    Put8(s, pf->v);                                break;
        case F_U16:   Put16(s, pf->v);                               break;
        case F_U32:   Put32(s, pf->v);                               break;
        case F_COORD: PutCoord(s, c, pf->v);                         break;
        case F_UNIT:  PutCoord(s, c, c->coordSize == GOCA_COORD_LONG ? 0x00010000L :
                                  c->coordSize == GOCA_COORD_SHORT ? 0x4000 : 0x40);
                                                                       break;
        case F_MULT:  PutMult(s, c, pf->v);                          break;
        case F_ANG:   PutAng(s, c, pf->v);                           break;
        case F_STR:   Put8(s, pf->v);                                break;
        case F_FILL:  for (i = 0; i < pf->v; i++) Put8(s, 0);        break;
        default:                                                     break;
        }
    }
}

/* One order from its descriptors: 1-byte, 2-byte, long or extended format */
static void PutOrderFields(STREAM *s, const GOCA_CTX *c, UCHAR uchCode,
                           UCHAR uchQual, const FIELD *pf)
{
    ULONG off;

    if (uchCode == OCODE_VLONG) {
        off = BeginVLong(s, uchQual);
        PutFields(s, c, pf);
        EndVLong(s, off);
    } else if (BYTE_ORDER(uchCode)) {
        Put8(s, uchCode);
        PutFields(s, c, pf);
    } else if (SHORT_ORDER(uchCode)) {
        Put8(s, uchCode);
        PutFields(s, c, pf);
    } else {
        off = BeginLong(s, uchCode);
        PutFields(s, c, pf);
        EndLong(s, off);
    }
}

/* ======================================================================== */
/*  Layer 1: every order of pmord.h                                         */
/* ======================================================================== */

/*
 * Well-formed operands.  The values are small and valid in every profile;
 * the bytes are produced in the format of the running profile.
 * The encodings of the orders that exist in PM only are taken from the
 * structures of pmord.h; where pmord.h defines no structure the layout is
 * an assumption and is marked "layout assumed".
 */
static const FIELD f_none[]    = { FEND };
static const FIELD f_zero[]    = { F8(0), FEND };
static const FIELD f_one[]     = { F8(1), FEND };
static const FIELD f_c0[]      = { F8(0xC0), FEND };
static const FIELD f_gscp[]    = { FC(10), FC(20), FEND };
static const FIELD f_gsap[]    = { FC(11), FC(22), FC(33), FC(44), FEND };
static const FIELD f_pts3[]    = { FC(10), FC(20), FC(30), FC(40), FC(50), FC(60), FEND };
static const FIELD f_str3[]    = { F8('A'), F8('B'), F8('C'), FEND };
static const FIELD f_gscc[]    = { FC(10), FC(12), F8(0x80), F8(0), FEND };
static const FIELD f_gsmc[]    = { FC(10), FC(12), F8(0x80), F8(0), FEND };
static const FIELD f_secol[]   = { F16(0xFF07), FEND };
static const FIELD f_gsflw[]   = { F8(1), F8(0x80), FEND };
static const FIELD f_tag[]     = { F32(7), FEND };                  /* GSPIK: GDDM "LEN 4, TAG" */
static const FIELD f_sicol[]   = { F8(0), F8(0), F8(0), F8(7), FEND };  /* flags, colour[3]      */
static const FIELD f_gstm[]    = { F8(0), F8(0), F16(0), FEND };    /* reserved, flags, mask    */
static const FIELD f_gssb[]    = { F8(0), F8(0x3C), FC(0), FC(0), FC(0), FC(0), FEND };
static const FIELD f_gsslw[]   = { F8(0), F8(0), FC(3), FEND };
static const FIELD f_gsce[]    = { F8(0), F8(0), F32(0x00008000), FEND };
static const FIELD f_gsia[]    = { F8(1), F8(1), F8(0), F8(0), F8(0), F8(7), FEND };
static const FIELD f_gsia_img[] = { F8(1), F8(5), F8(0), F8(0), F8(0), F8(7), FEND }; /* prim=image */
static const FIELD f_gbox[]    = { F8(0x20), F8(0), FC(10), FC(20), FC(50), FC(60), FC(5), FC(5), FEND };
static const FIELD f_gcbox[]   = { F8(0x20), F8(0), FC(50), FC(60), FC(5), FC(5), FEND };
static const FIELD f_gcarc[]   = { FC(30), FC(40), FC(50), FC(60), FEND };   /* GCARC: P1, P2   */
static const FIELD f_garc[]    = { FC(10), FC(20), FC(30), FC(40), FC(50), FC(60), FEND };
static const FIELD f_gparc[]   = { FC(10), FC(20), FC(50), FC(60), FM(0x00014000), FA(0), FA(0x005A0000), FEND };
static const FIELD f_gcpadc[]  = { FC(50), FC(60), FM(0x00014000), FA(0), FA(0x005A0000), FEND };
static const FIELD f_gfarc[]   = { FC(50), FC(60), FM(0x00014000), FEND };
static const FIELD f_gcfarc[]  = { FM(0x00014000), FEND };
static const FIELD f_rel[]     = { F8(5), F8(10), FEND };
static const FIELD f_grline[]  = { FC(10), FC(20), F8(5), F8(10), FEND };    /* GRLINE: XPOS0, YPOS0, offsets */
static const FIELD f_gchst[]   = { FC(10), FC(20), F8('A'), F8('B'), F8('C'), FEND };  /* GCHST: XPOS0, YPOS0, chars */
static const FIELD f_gbimg[]   = { FC(10), FC(20), F8(0), F8(0), F16(9), F16(4), FEND };
static const FIELD f_gbimg0[]  = { FC(10), FC(20), F8(0), F8(0), F16(0), F16(0), FEND };  /* zero-size image */
static const FIELD f_gcbimg[]  = { F8(0), F8(0), F16(9), F16(4), FEND };
static const FIELD f_gimd[]    = { F8(0), F8(0), FEND };             /* continuous run, 1 data byte */
static const FIELD f_geimg[]   = { F16(0), FEND };
static const FIELD f_gbel[]    = { F32(1), FFILL(251), FEND };
static const FIELD f_gescp[]   = { F8(0x80), F8(1), F8('A'), FEND };
static const FIELD f_gbblt[]   = { F16(0), F16(1), F32(0), F32(0),
                                   FC(0), FC(0), FC(9), FC(4), FC(0), FC(0), FC(9), FC(4), FEND };
static const FIELD f_gcsflt[]  = { F16(0x0100), F16(0), F16(0x0200), F16(0), F16(0x0300), F16(0),
                                   F16(0x0400), F16(0), F32(0x00010000), FEND };
static const FIELD f_gsflt[]   = { FC(10), FC(20), F16(0x0100), F16(0), F16(0x0200), F16(0),
                                   F32(0x00010000), FEND };            /* layout assumed          */
static const FIELD f_gtchspa[] = { F8(0), F8(0), FC(0), FC(0), FC(100), FC(50), F16(1), F8('A'),
                                   FC(0), FC(0), FC(0), FEND };
static const FIELD f_gsvw[]    = { F8(0), F8(0), FEND };              /* layout assumed          */
static const FIELD f_gstv[]    = { F8(0), FUNIT, FUNIT, FUNIT, FUNIT, FUNIT, FUNIT, FEND }; /* layout assumed */
static const FIELD f_gcomt[]   = { F8(0x12), F8(0x34), F8(0x56), FEND };
static const FIELD f_gsgch[]   = { F8(0x80), F8(0), FEND };
static const FIELD f_gcalls[]  = { F16(0), F32(7), FEND };
static const FIELD f_gbpth[]   = { F16(0), F32(1), FEND };
static const FIELD f_glbl[]    = { F32(5), FEND };                   /* layout assumed          */
static const FIELD f_gfpth[]   = { F8(0), F8(0), F32(1), FEND };
static const FIELD f_gmpth[]   = { F8(6), F8(0), F32(1), FEND };
/* GEPTH and GOPTH carry the same 6-byte layout as GFPTH (fbFlags, reserved,
   path id): the parser requires LENGTH=6 for all three path orders */
static const FIELD f_gopth[]   = { F8(0), F8(0), F32(1), FEND };
static const FIELD f_gfpth_w[] = { F8(GFPTH_WINDING), F8(0), F32(1), FEND };
/* GEPTH X'7F' is a 2-byte order (SHORT_ORDER in F_goca.h): code + 1 operand
   byte the handler ignores (GreEndPath(EA_DRAW) always) */
static const FIELD f_gepth[]   = { F8(0), FEND };
static const FIELD f_gbpth0[]  = { F16(0), F32(0), FEND };
static const FIELD f_gscpth[]  = { F8(0), F8(0), F32(1), FEND };
static const FIELD f_gbseg[]   = { F32(0x11223344), F8(0), F8(0), F16(0), F32(0x55667788), FEND };
static const FIELD f_gchstm[]  = { FC(10), FC(20), F8('A'), FEND };
static const FIELD f_chste[]   = { F8(0), F8(0), FC(0), FC(0), FC(100), FC(50), F16(1), F8('A'), FEND };
static const FIELD f_gcchste[] = { F8(0), F8(0), FC(0), FC(0), FC(100), FC(50), F16(3),
                                   F8('A'), F8('B'), F8('C'), FEND };
static const FIELD f_geescp[]  = { F8(0x80), F8(1), F8('A'), FEND };
static const FIELD f_pts4[]    = { FC(10), FC(20), FC(30), FC(40), FC(50), FC(60), FC(70), FC(80), FEND };
static const FIELD f_gear[]    = { F8(0), FEND };
static const FIELD f_three[]   = { F8(3), FEND };
static const FIELD f_gsprp[]   = { F8(0), F8(0), FC(10), FC(20), FEND };
static const FIELD f_gsca[]    = { FC(10), FC(20), FEND };
static const FIELD f_gspik[]   = { F32(7), FEND };                 /* pick identifier   */
static const FIELD f_gsslw_e[] = { F8(0x40), F8(0), FC(3), FEND };  /* invalid flags     */

/* Dialect-only orders (not in pmord.h).  The operand layouts follow the
   syntax sections of AFPC-0008-03 and of the GDDM SC33-0868 GDF order
   descriptions (chapter 10); where the scanned manual does not give the
   byte layout, it is an assumption and is marked "layout assumed". */
static const FIELD f_gsclt[]   = { F8(0x40), F8(0), F8(0x20), F8(0), FEND };      /* one dash/move pair; AFPC p. 144 */
static const FIELD f_gecp[]    = { F8(0), FEND };                                 /* RES X'00'; AFPC p. 102 */
static const FIELD f_gspcol[]  = { F8(0), F8(0x01), FFILL(4), F8(0x08), F8(0x08), F8(0x08), F8(0),
                                   FFILL(3), FEND };                              /* RGB, 8 bits/component; AFPC p. 161 */
static const FIELD f_gbcp[]    = { F8(0), F8(0), F8(0), F8(1), F8(1),
                                   FC(0), FC(9), FC(0), FC(4), FEND };            /* RES, FLAGS, PATTSET, PATTSYM, window; AFPC p. 84 */
static const FIELD f_gdpt[]    = { F8(0), F8(0), F8(1), FEND };                   /* RES, PATTSET; AFPC p. 99 */
static const FIELD f_glgd[]    = { F8(0), F8(0), F8(1), F8(1), FC(10), FC(20), FC(50), FC(60),
                                   F8(0x01), FFILL(4), F8(0x08), F8(0x08), F8(0x08), F8(0), FFILL(4),
                                   FFILL(2), F8(0), F8(0), FEND };                /* AFPC p. 112, minimum LENGTH 29 */
static const FIELD f_grgd[]    = { F8(0), F8(0), F8(1), F8(1), FC(10), FC(20), F8(1), F8(0),
                                   FC(50), FC(60), F8(1), F8(0),
                                   F8(0x01), FFILL(4), F8(0x08), F8(0x08), F8(0x08), F8(0), FFILL(4),
                                   FFILL(2), F8(0), F8(0), FEND };                /* AFPC p. 122, minimum LENGTH 33 */
static const FIELD f_gpscdm[]  = { F8(1), F8(1), FEND };                          /* process and function id; GDDM ch. 10 */
static const FIELD f_gddm2[]   = { F8(0), F8(0), FEND };                          /* GSTA/GPSTA alignment; layout assumed */
static const FIELD f_gscbs[]   = { F8(0), F8(0), FC(1), FC(1), FEND };            /* flags, RES, HSPACE, VSPACE; GDDM ch. 10 */
static const FIELD f_gsmsc[]   = { FFILL(4), FEND };                              /* SCALE, short floating-point; GDDM ch. 10 */
static const FIELD f_gisat[]   = { F8(0x02), F8(0x01), FEND };                    /* attribute Visibility, value on; GDDM ch. 10 */
static const FIELD f_gmsat[]   = { F16(1), F8(0x02), F8(0x01), FEND };            /* SEGMENT-ID, attribute, value; layout assumed */
static const FIELD f_gsspos[]  = { F16(1), FC(10), FC(20), FEND };                /* SEGMENT-ID, position; layout assumed */

typedef struct _ORDERDEF {
    const char  *pszName;     /* mnemonic of pmord.h without the OCODE_ prefix */
    UCHAR        uchCode;
    UCHAR        uchQual;     /* qualifier of the extended format, 0 otherwise */
    const FIELD *pf;          /* well-formed operands, NULL for a bare code    */
    ULONG        fDialects;   /* DIA_*: dialects the order belongs to           */
    const char  *pszDefect;   /* defect group of a failing check                */
    LONG         rcStandalone; /* expected rc when the order runs alone
                                    (GOCA_OK unless the order is stateful:
                                    GEAR without GBAR is rejected by the
                                    engine, W3)                             */
    int          fExt;        /* 1: the order is only defined by AFPC or GDDM   */
} ORDERDEF;

#define XIMP "not-implemented"

static const ORDERDEF g_aOrder[] = {
/*   name        code                 qual               fields       dialects          tag  */
    { "GNOP1",    OCODE_GNOP1,    0,   NULL,           DIA_PM | DIA_AFP,           NULL },
    { "GCOMT",    OCODE_GCOMT,    0,   f_gcomt,        DIA_ALL,           NULL },
    { "GPSCC",    OCODE_GPSCC,    0,   f_gscc,         DIA_PM | DIA_GDDM, NULL },
    { "GSGCH",    OCODE_GSGCH,    0,   f_gsgch,        DIA_ALL,           NULL },
    { "GSCBE",    OCODE_GSCBE,    0,   f_gsce,         DIA_PM,            XIMP },
    { "GCALLS",   OCODE_GCALLS,   0,   f_gcalls,       DIA_PM | DIA_GDDM, XIMP },
    { "GSPS",     OCODE_GSPS,     0,   f_one,          DIA_PM | DIA_AFP,  NULL },
    { "GPSPT",    OCODE_GPSPT,    0,   f_one,          DIA_PM | DIA_GDDM, NULL },
    { "GSCOL",    OCODE_GSCOL,    0,   f_one,          DIA_ALL,           NULL },
    { "GSMX",     OCODE_GSMX,     0,   f_one,          DIA_ALL,           NULL },
    { "GSBMX",    OCODE_GSBMX,    0,   f_one,          DIA_ALL,           NULL },
    { "GSFLW",    OCODE_GSFLW,    0,   f_gsflw,        DIA_ALL,           NULL },
    { "GSIA",     OCODE_GSIA,     0,   f_gsia,         DIA_PM,            XIMP },
    { "GSSLW",    OCODE_GSSLW,    0,   f_gsslw,        DIA_PM,            XIMP },
    { "GSCE",     OCODE_GSCE,     0,   f_gsce,         DIA_PM,            XIMP },
    { "GSLT",     OCODE_GSLT,     0,   f_one,          DIA_ALL,           NULL },
    { "GSLW",     OCODE_GSLW,     0,   f_three,        DIA_ALL,           NULL },
    { "GSLE",     OCODE_GSLE,     0,   f_one,          DIA_PM | DIA_AFP,  NULL },
    { "GSLJ",     OCODE_GSLJ,     0,   f_one,          DIA_PM | DIA_AFP,  NULL },
    { "GSCP",     OCODE_GSCP,     0,   f_gscp,         DIA_ALL,           NULL },
    { "GSAP",     OCODE_GSAP,     0,   f_gsap,         DIA_ALL,           NULL },
    { "GPSPIK",   OCODE_GPSPIK,   0,   f_tag,          DIA_PM | DIA_GDDM, XIMP },
    { "GSTM",     OCODE_GSTM,     0,   f_gstm,         DIA_PM | DIA_GDDM, XIMP },
    { "GSBCOL",   OCODE_GSBCOL,   0,   f_sicol,        DIA_PM,            XIMP },
    { "GSECOL",   OCODE_GSECOL,   0,   f_secol,        DIA_ALL,           NULL },
    { "GSVW",     OCODE_GSVW,     0,   f_gsvw,         DIA_PM | DIA_GDDM, XIMP }, /* GDDM: GSVIEW X'27' */
    { "GSPT",     OCODE_GSPT,     0,   f_one,          DIA_ALL,           NULL },
    { "GSMT",     OCODE_GSMT,     0,   f_one,          DIA_ALL,           NULL },
    { "GSTV",     OCODE_GSTV,     0,   f_gstv,         DIA_PM,            XIMP },
    { "GSSB",     OCODE_GSSB,     0,   f_gssb,         DIA_PM,            XIMP },
    { "GSCC",     OCODE_GSCC,     0,   f_gscc,         DIA_ALL,           NULL },
    { "GSCA",     OCODE_GSCA,     0,   f_gsca,         DIA_ALL,           XIMP },
    { "GSCH",     OCODE_GSCH,     0,   f_gsca,         DIA_ALL,           XIMP },
    { "GSMC",     OCODE_GSMC,     0,   f_gsmc,         DIA_ALL,           NULL },
    { "GSCS",     OCODE_GSCS,     0,   f_one,          DIA_ALL,           NULL },
    { "GSCR",     OCODE_GSCR,     0,   f_one,          DIA_ALL,           NULL },
    { "GSCD",     OCODE_GSCD,     0,   f_zero,         DIA_ALL,           NULL },
    { "GSMP",     OCODE_GSMP,     0,   f_zero,         DIA_PM | DIA_AFP,  NULL },
    { "GSMS",     OCODE_GSMS,     0,   f_one,          DIA_PM | DIA_AFP,  NULL },
    { "GEPROL",   OCODE_GEPROL,   0,   f_zero,         DIA_ALL,           NULL },
    { "GPOP",     OCODE_GPOP,     0,   f_zero,         DIA_PM | DIA_GDDM, NULL },
    { "GSPIK",    OCODE_GSPIK,    0,   f_tag,          DIA_ALL,           XIMP },
    { "GPSCBE",   OCODE_GPSCBE,   0,   f_gsce,         DIA_PM,            XIMP },
    { "GPSPS",    OCODE_GPSPS,    0,   f_one,          DIA_PM,            NULL },
    { "GEEL",     OCODE_GEEL,     0,   f_zero,         DIA_PM,            XIMP },
    { "GPSCOL",   OCODE_GPSCOL,   0,   f_one,          DIA_PM | DIA_GDDM, NULL },
    { "GPSMX",    OCODE_GPSMX,    0,   f_one,          DIA_PM | DIA_GDDM, NULL },
    { "GPSBMX",   OCODE_GPSBMX,   0,   f_one,          DIA_PM | DIA_GDDM, NULL },
    { "GPSFLW",   OCODE_GPSFLW,   0,   f_gsflw,        DIA_PM | DIA_GDDM, NULL },
    { "GPSIA",    OCODE_GPSIA,    0,   f_gsia,         DIA_PM,            XIMP },
    { "GPSSLW",   OCODE_GPSSLW,   0,   f_gsslw,        DIA_PM,            XIMP },
    { "GPSCE",    OCODE_GPSCE,    0,   f_gsce,         DIA_PM,            XIMP },
    { "GPSLT",    OCODE_GPSLT,    0,   f_one,          DIA_PM | DIA_GDDM, NULL },
    { "GPSLW",    OCODE_GPSLW,    0,   f_three,        DIA_PM | DIA_GDDM, NULL },
    { "GPSLE",    OCODE_GPSLE,    0,   f_one,          DIA_PM,            NULL },
    { "GPSLJ",    OCODE_GPSLJ,    0,   f_one,          DIA_PM,            NULL },
    { "GEAR",     OCODE_GEAR,     0,   f_gear,         DIA_ALL,           NULL, GOCA_EC_GEAR_WITHOUT_GBAR },
    { "GPSCP",    OCODE_GPSCP,    0,   f_gscp,         DIA_PM | DIA_GDDM, NULL },
    { "GPSAP",    OCODE_GPSAP,    0,   f_gsap,         DIA_PM | DIA_GDDM, NULL },
    { "GPSTM",    OCODE_GPSTM,    0,   f_gstm,         DIA_PM | DIA_GDDM, XIMP },
    { "GPSBCOL",  OCODE_GPSBCOL,  0,   f_sicol,        DIA_PM,            XIMP },
    { "GPSECOL",  OCODE_GPSECOL,  0,   f_secol,        DIA_PM | DIA_GDDM, NULL },
    { "GPSVW",    OCODE_GPSVW,    0,   f_gsvw,         DIA_PM | DIA_GDDM, XIMP }, /* GDDM: GPVIEW X'67' */
    { "GBAR",     OCODE_GBAR,     0,   f_c0,           DIA_ALL,           NULL },
    { "GPSMT",    OCODE_GPSMT,    0,   f_one,          DIA_PM | DIA_GDDM, NULL },
    { "GBSEG",    OCODE_GBSEG,    0,   f_gbseg,        DIA_ALL,           NULL },
    { "GPSCA",    OCODE_GPSCA,    0,   f_gsca,         DIA_PM | DIA_GDDM, XIMP },
    { "GPSCH",    OCODE_GPSCH,    0,   f_gsca,         DIA_PM | DIA_GDDM, XIMP },
    { "GPSMC",    OCODE_GPSMC,    0,   f_gsmc,         DIA_PM | DIA_GDDM, NULL },
    { "GPSCS",    OCODE_GPSCS,    0,   f_one,          DIA_PM | DIA_GDDM, NULL },
    { "GPSCR",    OCODE_GPSCR,    0,   f_one,          DIA_PM | DIA_GDDM, NULL },
    { "GPSCD",    OCODE_GPSCD,    0,   f_zero,         DIA_PM | DIA_GDDM, NULL },
    { "GPSMP",    OCODE_GPSMP,    0,   f_zero,         DIA_PM,            XIMP },
    { "GPSMS",    OCODE_GPSMS,    0,   f_one,          DIA_PM,            NULL },
    { "GCFIG",    OCODE_GCFIG,    0,   f_zero,         DIA_PM,            XIMP },
    { "GEPTH",    OCODE_GEPTH,    0,   f_gepth,        DIA_PM,            NULL },
    { "GCBOX",    OCODE_GCBOX,    0,   f_gcbox,        DIA_PM | DIA_AFP,  NULL },
    { "GCLINE",   OCODE_GCLINE,   0,   f_pts3,         DIA_ALL,           NULL },
    { "GCMRK",    OCODE_GCMRK,    0,   f_pts3,         DIA_ALL,           NULL },
    { "GCCHST",   OCODE_GCCHST,   0,   f_str3,         DIA_ALL,           NULL },
    { "GCFLT",    OCODE_GCFLT,    0,   f_pts3,         DIA_ALL,           NULL },
    { "GCARC",    OCODE_GCARC,    0,   f_gcarc,        DIA_PM | DIA_GDDM, XIMP },
    { "GCFARC",   OCODE_GCFARC,   0,   f_gcfarc,       DIA_ALL,           NULL },
    { "GCBIMG",   OCODE_GCBIMG,   0,   f_gcbimg,       DIA_ALL,           NULL },
    { "GIMD",     OCODE_GIMD,     0,   f_gimd,         DIA_ALL,           NULL, GOCA_EC_GIMD_WITHOUT_GBIMG },
    { "GEIMG",    OCODE_GEIMG,    0,   f_geimg,        DIA_ALL,           NULL, GOCA_EC_GEIMG_WITHOUT_GBIMG },
    { "GSPRP",    OCODE_GSPRP,    0,   f_gsprp,        DIA_PM | DIA_AFP,  NULL },
    { "GCRLINE",  OCODE_GCRLINE,  0,   f_rel,          DIA_ALL,           NULL },
    { "GCPARC",   OCODE_GCPARC,   0,   f_gcpadc,       DIA_PM | DIA_AFP,  NULL },
    { "GCSFLT",   OCODE_GCSFLT,   0,   f_gcsflt,       DIA_PM,            XIMP },
    { "GCBEZ",    OCODE_GCBEZ,    0,   f_pts3,         DIA_PM | DIA_AFP,  NULL },
    { "GSICOL",   OCODE_GSICOL,   0,   f_sicol,        DIA_PM,            XIMP },
    { "GSBICOL",  OCODE_GSBICOL,  0,   f_sicol,        DIA_PM,            XIMP },
    { "GCCHSTE",  OCODE_VLONG,    OCODEQ_GCCHSTE, f_gcchste, DIA_PM,      NULL },
    { "GCCHSTM",  OCODE_GCCHSTM,  0,   f_str3,         DIA_PM,            XIMP },
    { "GSCPTH",   OCODE_GSCPTH,   0,   f_gscpth,       DIA_PM,            XIMP },
    { "GBOX",     OCODE_GBOX,     0,   f_gbox,         DIA_PM | DIA_AFP,  NULL },
    { "GLINE",    OCODE_GLINE,    0,   f_pts3,         DIA_ALL,           NULL },
    { "GMRK",     OCODE_GMRK,     0,   f_pts3,         DIA_ALL,           NULL },
    { "GCHST",    OCODE_GCHST,    0,   f_gchst,        DIA_ALL,           NULL },
    { "GFLT",     OCODE_GFLT,     0,   f_pts3,         DIA_ALL,           NULL },
    { "GARC",     OCODE_GARC,     0,   f_garc,         DIA_PM | DIA_GDDM, XIMP },
    { "GFARC",    OCODE_GFARC,    0,   f_gfarc,        DIA_ALL,           NULL },
    { "GBPTH",    OCODE_GBPTH,    0,   f_gbpth,        DIA_PM,            NULL },
    { "GBIMG",    OCODE_GBIMG,    0,   f_gbimg,        DIA_ALL,           "gbimg-len-fixed-10" },
    { "GBEL",     OCODE_GBEL,     0,   f_gbel,         DIA_PM,            XIMP },
    { "GLABL",    OCODE_GLABL,    0,   f_glbl,         DIA_PM,            XIMP },
    { "GEESCP",   OCODE_VLONG,    OCODEQ_GEESCP, f_geescp, DIA_PM,        XIMP },
    { "GESCP",    OCODE_GESCP,    0,   f_gescp,        DIA_PM,            XIMP },
    { "GBBLT",    OCODE_GBBLT,    0,   f_gbblt,        DIA_PM,            XIMP },
    { "GFPTH",    OCODE_GFPTH,    0,   f_gfpth,        DIA_PM,            NULL },
    { "GMPTH",    OCODE_GMPTH,    0,   f_gmpth,        DIA_PM,            XIMP },
    { "GOPTH",    OCODE_GOPTH,    0,   f_gopth,        DIA_PM,            NULL },
    { "GPSPRP",   OCODE_GPSPRP,   0,   f_gsprp,        DIA_PM,            NULL },
    { "GRLINE",   OCODE_GRLINE,   0,   f_grline,       DIA_ALL,           NULL },
    { "GPARC",    OCODE_GPARC,    0,   f_gparc,        DIA_PM | DIA_AFP,  NULL },
    { "GSFLT",    OCODE_GSFLT,    0,   f_gsflt,        DIA_PM,            XIMP },
    { "GBEZ",     OCODE_GBEZ,     0,   f_pts4,         DIA_PM | DIA_AFP,  NULL }, /* AFP: GCBEZ X'E5' */
    { "GPSICOL",  OCODE_GPSICOL,  0,   f_sicol,        DIA_PM,            XIMP },
    { "GPSBICOL", OCODE_GPSBICOL, 0,   f_sicol,        DIA_PM,            XIMP },
    { "GCHSTE",   OCODE_VLONG,    OCODEQ_GCHSTE,  f_chste,  DIA_PM,       NULL },
    { "GCHSTM",   OCODE_GCHSTM,   0,   f_gchstm,       DIA_PM,            XIMP },
    { "GTCHSPA",  OCODE_VLONG,    OCODEQ_GTCHSPA, f_gtchspa, DIA_PM,      XIMP },
/* Dialect-only orders, fExt = 1: defined by AFPC-0008-03 or by GDDM
   SC33-0868 but not by pmord.h.  The parser dispatches on the pmord.h
   codes, so all of them return EC-0001 today - the defect group
   "not-implemented".  GSVIEW/GPVIEW/GSCALL (GDDM names of GSVW/GPSVW/
   GCALLS) and the AFP names GCBEZ/GCCBEZ (= pmord.h GBEZ/GCBEZ) share the
   rows above and are not listed again. */
    { "GSCLT",    0x20,           0,    f_gsclt,       DIA_AFP,           XIMP, GOCA_OK, 1 },
    { "GECP",     0x5E,           0,    f_gecp,        DIA_AFP,           XIMP, GOCA_OK, 1 },
    { "GSPCOL",   0xB2,           0,    f_gspcol,      DIA_AFP,           XIMP, GOCA_OK, 1 },
    { "GBCP",     0xDE,           0,    f_gbcp,        DIA_AFP,           XIMP, GOCA_OK, 1 },
    { "GDPT",     0xDF,           0,    f_gdpt,        DIA_AFP,           XIMP, GOCA_OK, 1 },
    { "GLGD",     OCODE_VLONG,    0xDC, f_glgd,        DIA_AFP,           XIMP, GOCA_OK, 1 },
    { "GRGD",     OCODE_VLONG,    0xDD, f_grgd,        DIA_AFP,           XIMP, GOCA_OK, 1 },
    { "GPSC",     0x02,           0,    f_gpscdm,      DIA_GDDM,          XIMP, GOCA_OK, 1 },
    { "GSTA",     0x10,           0,    f_gddm2,       DIA_GDDM,          XIMP, GOCA_OK, 1 },
    { "GSCBS",    0x36,           0,    f_gscbs,       DIA_GDDM,          XIMP, GOCA_OK, 1 },
    { "GSMSC",    0x41,           0,    f_gsmsc,       DIA_GDDM,          XIMP, GOCA_OK, 1 },
    { "GPSTA",    0x50,           0,    f_gddm2,       DIA_GDDM,          XIMP, GOCA_OK, 1 },
    { "GSSPOS",   0x53,           0,    f_gsspos,      DIA_GDDM,          XIMP, GOCA_OK, 1 },
    { "GESEG",    0x71,           0,    f_none,        DIA_GDDM,          NULL, GOCA_OK, 1 }, /* bare 71 00, no data; GDDM ch. 10; parser handles it via the F_platform.h lens define */
    { "GISAT",    0x72,           0,    f_gisat,       DIA_GDDM,          XIMP, GOCA_OK, 1 },
    { "GMSAT",    0x73,           0,    f_gmsat,       DIA_GDDM,          XIMP, GOCA_OK, 1 },
    { "GPSCBS",   0x76,           0,    f_gscbs,       DIA_GDDM,          XIMP, GOCA_OK, 1 },
    { "GESD",     OCODE_GESD,     0,   NULL,           DIA_PM,            NULL },
};
#define ORDER_COUNT ((int)(sizeof(g_aOrder) / sizeof(g_aOrder[0])))


/* ======================================================================== */
/*  Running a stream                                                        */
/* ======================================================================== */

static STREAM        g_s;
static GOCA_CTX      g_c;
static char          g_achCase[160];

static const char *CaseName(const char *psz)
{
    FmtS(g_achCase, sizeof(g_achCase), "%s", psz);
    return g_achCase;
}

/* Runs the stream that is in g_s through a fresh context of profile pp. */
static LONG RunStream(const PROFILE *pp)
{
#ifdef GOCA_TEST_USE_MOCK
    MockReset();
#endif
    GocaInit(&g_c, 0, g_hdc, g_s.ab, 0);
    GocaSetFormat(&g_c, pp->size, pp->endian);
    g_ptlStart        = StCurPos();
    g_c.pbStream      = g_s.ab;
    g_c.cbStream      = g_s.cb;
    return GocaParseStream(&g_c);
}

#ifdef GOCA_TEST_USE_MOCK
static void ChkLogSetCp(LONG x, LONG y, const char *pszWhat);
#endif

static void NewStream(const PROFILE *pp)
{
    memset(&g_s, GOCA_TEST_POISON, sizeof(g_s));
    g_s.cb = 0;
    GocaInit(&g_c, 0, g_hdc, g_s.ab, 0);
    GocaSetFormat(&g_c, pp->size, pp->endian);
}

/* ======================================================================== */
/*  Layer 1: every order of pmord.h in every dialect                        */
/* ======================================================================== */

/* For one order: a well-formed encoding is accepted and consumed, and the
   same order cut short anywhere behind a leading GNOP1 is EC-0008 with the
   position left at the failing order.  Orders the parser does not implement
   return EC-0001 and fail as the defect group "not-implemented". */
static void TestOrderGeneric(const PROFILE *pp, const ORDERDEF *po)
{
    static const ULONG akCut[] = { 1, 0, 2 };          /* 0 = full length - 1 */
    const FIELD *pf = po->pf ? po->pf : f_none;
    LONG   rc;
    ULONG  full, k, i;

    NewStream(pp);
    PutOrderFields(&g_s, &g_c, po->uchCode, po->uchQual, pf);
    full = g_s.cb;
    g_pszCase = po->pszName;
    g_pszProfile = pp->pszName;
    rc = RunStream(pp);
    g_pszDefect = po->pszDefect;
    check(rc == po->rcStandalone,
          Fmt("well-formed order accepted (returns %s)", EcText(rc)));
    if (po->rcStandalone == GOCA_OK)
        check(g_c.uPos == full,
              Fmt("whole order consumed: position %u of %u bytes", g_c.uPos, full));
    else
        /* a stateful order rejected by the engine: the position stays at
           the failing order, exactly like for any drawing process check */
        check(g_c.uPos == g_c.uErrOffset,
              Fmt("position stays at the failing order (%u, error at %u)",
                  g_c.uPos, g_c.uErrOffset));
    g_pszDefect = NULL;

    for (i = 0; i < 3; i++) {
        k = (akCut[i] == 0) ? full - 1 : akCut[i];
        if (full <= 1 || k == 0 || k >= full) continue;
        NewStream(pp);
        Put8(&g_s, OCODE_GNOP1);
        PutOrderFields(&g_s, &g_c, po->uchCode, po->uchQual, pf);
        g_s.cb = 1 + k;
        rc = RunStream(pp);
        g_pszCase = CaseName(po->pszName);
        check(rc == GOCA_EC_TRUNCATED_ORDER,
              Fmt("cut to %u of %u bytes: returns %s (expected EC-0008)", k, full, EcText(rc)));
        check(g_c.lError == GOCA_EC_TRUNCATED_ORDER, Fmt("cut to %u bytes: lError is %s", k, EcText(g_c.lError)));
        check(g_c.uErrOffset == 1, Fmt("cut to %u bytes: error offset %u (expected 1, after GNOP1)", k, g_c.uErrOffset));
        check(g_c.uErrOrder == po->uchCode,
              Fmt("cut to %u bytes: error order 0x%02X (expected 0x%02X)", k, g_c.uErrOrder, (unsigned)po->uchCode));
        check(g_c.uPos == 1, Fmt("cut to %u bytes: position stays at the failing order (%u)", k, g_c.uPos));
    }
}

/* ======================================================================== */
/*  Layer 2: semantic cases (one stream, one expected result)               */
/* ======================================================================== */

typedef struct _CASE CASE;
typedef void (*BUILDER)(STREAM *s, const GOCA_CTX *c, const CASE *pc);
typedef void (*CHECKER)(const GOCA_CTX *c, LONG rc, const CASE *pc);

/* One semantic case: a stream, the expected result and the expected state
   of the DC afterwards.  lParams is split by convention:
     builder      [0]..[4]    how the stream is built (see each builder)
     checker      [5]..[9]    what is expected (see each checker)
     error case   [10],[11]   expected error offset and order code
                              (-1 = not checked)                         */
struct _CASE {
    const char *pszName;          /* order the case belongs to, "STREAM" = any dialect */
    const char *pszWhat;
    BUILDER     pfnBuild;
    CHECKER     pfnCheck;
    ULONG       fProfiles;        /* PROF_* bits, ANYP = every profile */
    LONG        lParams[12];
    const void *pArg;
    const void *pArg2;
    const char *pszDefect;        /* defect group of a failing case, NULL = none */
};

#define ANYP  0UL
#define NOORD (-1L)
#define DEFV  (-1L)               /* checker: the drawing default is expected */
#define LP(b0,b1,b2,b3,b4, c0,c1,c2,c3,c4, e0,e1) { b0,b1,b2,b3,b4, c0,c1,c2,c3,c4, e0,e1 }
#define Z5    0,0,0,0,0

/* ---- builders ----------------------------------------------------------- */

typedef struct _ORDERSPEC { UCHAR uchCode; UCHAR uchQual; const FIELD *pf; } ORDERSPEC;
#define OS(code, pfields)   { code, 0, pfields }
#define OS_END              { 0, 0, NULL }

/* [0] order code, [1] qualifier, [2] zero bytes added inside the declared
   length, [3] bytes cut from the declared length, [4] GNOP1 orders in
   front; pArg = field list of the operands */
static void BldF(STREAM *s, const GOCA_CTX *c, const CASE *pc)
{
    UCHAR        uchCode = (UCHAR)pc->lParams[0];
    UCHAR        uchQual = (UCHAR)pc->lParams[1];
    const FIELD *pf      = (const FIELD *)pc->pArg;
    ULONG        off, i;
    LONG         n;

    for (n = 0; n < pc->lParams[4]; n++) Put8(s, OCODE_GNOP1);
    if (uchCode == OCODE_VLONG) {
        off = BeginVLong(s, uchQual);
        PutFields(s, c, pf);
        for (i = 0; i < (ULONG)pc->lParams[2]; i++) Put8(s, 0);
        EndVLong(s, off);
        s->ab[off + 1] = (BYTE)(s->ab[off + 1] - pc->lParams[3]);
    } else if (SHORT_ORDER(uchCode)) {
        Put8(s, uchCode);
        PutFields(s, c, pf);
        for (i = 0; i < (ULONG)pc->lParams[2]; i++) Put8(s, 0);
    } else if (!BYTE_ORDER(uchCode)) {
        off = BeginLong(s, uchCode);
        PutFields(s, c, pf);
        for (i = 0; i < (ULONG)pc->lParams[2]; i++) Put8(s, 0);
        EndLong(s, off);
        s->ab[off] = (BYTE)(s->ab[off] - pc->lParams[3]);
    } else {
        Put8(s, uchCode);
    }
}

/* pArg = list of orders, each in the format of the running profile */
static void BldSeq(STREAM *s, const GOCA_CTX *c, const CASE *pc)
{
    const ORDERSPEC *p = (const ORDERSPEC *)pc->pArg;

    while (p->pf != NULL) {
        PutOrderFields(s, c, p->uchCode, p->uchQual, p->pf);
        p++;
    }
}

/* push / set / GPOP: [0] push order, [1] set order, [2] = 1 leaves out the
   GPOP; pArg = operands of the push, pArg2 = operands of the set */
static void BldPP(STREAM *s, const GOCA_CTX *c, const CASE *pc)
{
    PutOrderFields(s, c, (UCHAR)pc->lParams[0], 0, (const FIELD *)pc->pArg);
    PutOrderFields(s, c, (UCHAR)pc->lParams[1], 0, (const FIELD *)pc->pArg2);
    if (pc->lParams[2] == 0) PutOrderFields(s, c, OCODE_GPOP, 0, f_zero);
}

/* one point as a long order: [0] code, [1] x, [2] y, [3] cut, [4] GNOP1 in front */
static void BldPoint(STREAM *s, const GOCA_CTX *c, const CASE *pc)
{
    FIELD af[3];
    ULONG off;
    LONG  n;

    for (n = 0; n < pc->lParams[4]; n++) Put8(s, OCODE_GNOP1);
    af[0].type = F_COORD; af[0].v = pc->lParams[1];
    af[1].type = F_COORD; af[1].v = pc->lParams[2];
    af[2].type = F_END;
    off = BeginLong(s, pc->lParams[0]);
    PutFields(s, c, af);
    EndLong(s, off);
    s->ab[off] = (BYTE)(s->ab[off] - pc->lParams[3]);
}

/* fractional part of a cell size: 16-bit value in the byte order of the
   geometric parameters, one byte (high part) in the 1-byte format */
static void PutFrac(STREAM *s, const GOCA_CTX *c, LONG v)
{
    if (c->coordSize == GOCA_COORD_BYTE) {
        Put8(s, (v >> 8) & 0xFF);
    } else if (c->coordEndian == GOCA_ENDIAN_LE) {
        Put8(s, v & 0xFF);
        Put8(s, (v >> 8) & 0xFF);
    } else {
        Put16(s, v & 0xFFFF);
    }
}

/* GSCC / GSMC: [0] code, [1] width, [2] height, [3] fractions follow,
   [4] FLAGS (-1 = no flags/reserved pair), [8] reserved byte, [9] pad bytes */
static void BldCell(STREAM *s, const GOCA_CTX *c, const CASE *pc)
{
    FIELD af[3];
    ULONG off, i;

    af[0].type = F_COORD; af[0].v = pc->lParams[1];
    af[1].type = F_COORD; af[1].v = pc->lParams[2];
    af[2].type = F_END;
    off = BeginLong(s, pc->lParams[0]);
    PutFields(s, c, af);
    if (pc->lParams[3]) {
        PutFrac(s, c, 0x8000);
        PutFrac(s, c, 0x4000);
    }
    if (pc->lParams[4] >= 0) {
        Put8(s, pc->lParams[4]);
        Put8(s, pc->lParams[8]);
    }
    for (i = 0; i < (ULONG)pc->lParams[9]; i++) Put8(s, 0);
    EndLong(s, off);
}

/* GSPRP: [0] code, [1] x, [2] y, [3] FLAGS, [4] reserved byte,
   [8] pad bytes, [9] cut bytes */
static void BldRefPt(STREAM *s, const GOCA_CTX *c, const CASE *pc)
{
    ULONG off, i;

    off = BeginLong(s, pc->lParams[0]);
    Put8(s, pc->lParams[3]);
    Put8(s, pc->lParams[4]);
    PutCoord(s, c, pc->lParams[1]);
    PutCoord(s, c, pc->lParams[2]);
    for (i = 0; i < (ULONG)pc->lParams[8]; i++) Put8(s, 0);
    EndLong(s, off);
    s->ab[off] = (BYTE)(s->ab[off] - pc->lParams[9]);
}

/* GCHST / GCCHST: [0] code, [1] x, [2] y (given-position form only),
   [3] characters ('A', 'B', ...), [4] cut bytes */
static void BldStr(STREAM *s, const GOCA_CTX *c, const CASE *pc)
{
    ULONG off, i;

    off = BeginLong(s, pc->lParams[0]);
    if ((UCHAR)pc->lParams[0] != OCODE_GCCHST) {
        PutCoord(s, c, pc->lParams[1]);
        PutCoord(s, c, pc->lParams[2]);
    }
    for (i = 0; i < (ULONG)pc->lParams[3]; i++) Put8(s, 'A' + (LONG)i);
    EndLong(s, off);
    s->ab[off] = (BYTE)(s->ab[off] - pc->lParams[4]);
}

/* GRLINE / GCRLINE: [0] code, [1] x, [2] y (GRLINE start point),
   [3] one-byte offsets, [4] GNOP1 in front; pArg = dx, dy values */
static void BldRel(STREAM *s, const GOCA_CTX *c, const CASE *pc)
{
    const LONG *al = (const LONG *)pc->pArg;
    ULONG       off, i;
    LONG        n;

    for (n = 0; n < pc->lParams[4]; n++) Put8(s, OCODE_GNOP1);
    off = BeginLong(s, pc->lParams[0]);
    if ((UCHAR)pc->lParams[0] == OCODE_GRLINE) {
        PutCoord(s, c, pc->lParams[1]);
        PutCoord(s, c, pc->lParams[2]);
    }
    for (i = 0; i < 2 * (ULONG)pc->lParams[3]; i++) Put8(s, al[i]);   /* [3] offsets of dx, dy */
    EndLong(s, off);
}

/* stack: [0] GPSCP(10,20) orders, [1] GPOP orders, [4] GNOP1 in front */
static void BldStack(STREAM *s, const GOCA_CTX *c, const CASE *pc)
{
    static const FIELD af[] = { FC(10), FC(20), FEND };
    ULONG i;
    LONG  n;

    for (n = 0; n < pc->lParams[4]; n++) Put8(s, OCODE_GNOP1);
    for (i = 0; i < (ULONG)pc->lParams[0]; i++) PutOrderFields(s, c, OCODE_GPSCP, 0, af);
    for (i = 0; i < (ULONG)pc->lParams[1]; i++) PutOrderFields(s, c, OCODE_GPOP, 0, f_zero);
}

/* GCHSTE / GCCHSTE: [0] FLAGS, [1] characters ('A', 'B', ...), [2] adx flag
   + 10 * extra characters announced in the count + 100 * "DosAllocMem fails",
   [3] qualifier, [4] reserved byte | zero bytes inside LENGTH << 8 |
   bytes cut from LENGTH << 16.
   The box of the order is (0,0)-(100,50). */
static void BldCHSTE(STREAM *s, const GOCA_CTX *c, const CASE *pc)
{
    static FIELD af[8 + 512];
    ULONG off, i;
    LONG  cch   = pc->lParams[1];
    int   fAdx  = (pc->lParams[2] % 10) != 0;
    int   n     = 0;

    af[n].type = F_U8;    af[n++].v = pc->lParams[0];                 /* FLAGS         */
    af[n].type = F_U8;    af[n++].v = pc->lParams[4] & 0xFF;          /* reserved byte */
    af[n].type = F_COORD; af[n++].v = 100;
    af[n].type = F_COORD; af[n++].v = 50;
    af[n].type = F_COORD; af[n++].v = 0;
    af[n].type = F_COORD; af[n++].v = 0;
    af[n].type = F_U16;   af[n++].v = cch + (pc->lParams[2] / 10) % 10;   /* COUNT     */
    for (i = 0; i < (ULONG)cch; i++) {
        af[n].type = F_STR;
        af[n++].v = 'A' + (LONG)i;
    }
    if (fAdx)
        for (i = 0; i < (ULONG)cch; i++) {
            af[n].type = F_COORD;
            af[n++].v = 100 + (LONG)i;
        }
    af[n].type = F_END;

    off = BeginVLong(s, pc->lParams[3]);
    PutFields(s, c, af);
    for (i = 0; i < (ULONG)((pc->lParams[4] >> 8) & 0xFF); i++) Put8(s, 0);
    EndVLong(s, off);
    s->ab[off + 1] = (BYTE)(s->ab[off + 1] - ((pc->lParams[4] >> 16) & 0xFF));
#ifdef GOCA_TEST_USE_MOCK
    g_mock.fAllocFail = (BOOL)((pc->lParams[2] / 100) != 0);
#endif
}

/* ---- checks of the parser result --------------------------------------- */

static void CheckCurPos(LONG x, LONG y, const char *pszWhat)
{
    POINTL pt = StCurPos();

    check(pt.x == x && pt.y == y,
          Fmt("%s is (%d, %d), expected (%d, %d)", pszWhat, pt.x, pt.y, x, y));
}

static void CheckCpUnchanged(const char *pszWhat)
{
    CheckCurPos(g_ptlStart.x, g_ptlStart.y, pszWhat);
}

/* accepted: rc and lError are OK and the whole stream was consumed */
static void CheckOk(const GOCA_CTX *c, LONG rc)
{
    check(rc == GOCA_OK, Fmt("accepted (returns %s)", EcText(rc)));
    check(c->lError == GOCA_OK, Fmt("lError is %s (expected GOCA_OK)", EcText(c->lError)));
    check(c->uPos == c->cbStream,
          Fmt("whole stream consumed: position %u of %u bytes", c->uPos, c->cbStream));
}

/* rejected with rcExpected; [10] error offset and [11] order code of the
   case (-1 = not checked) */
static void CheckEc(const GOCA_CTX *c, LONG rc, LONG rcExpected, const CASE *pc)
{
    check(rc == rcExpected, Fmt("returns %s (expected %s)", EcText(rc), EcText(rcExpected)));
    check(c->lError == rcExpected,
          Fmt("lError is %s (expected %s)", EcText(c->lError), EcText(rcExpected)));
    if (pc->lParams[10] >= 0)
        check(c->uErrOffset == (ULONG)pc->lParams[10],
              Fmt("error offset %u (expected %d)", c->uErrOffset, pc->lParams[10]));
    if (pc->lParams[11] != NOORD)
        check(c->uErrOrder == (UCHAR)pc->lParams[11],
              Fmt("error order 0x%02X (expected 0x%02X)", c->uErrOrder, (unsigned)pc->lParams[11]));
    check(c->uPos == c->uErrOffset,
          Fmt("position stays at the failing order (%u, error at %u)", c->uPos, c->uErrOffset));
}

#ifdef GOCA_TEST_USE_MOCK

static void ChkCount(MOCKKIND kind, ULONG n, const char *pszWhat)
{
    ULONG got = MockCount(kind);

    check(got == n, Fmt("%s: %s called %u time(s), expected %u",
                        pszWhat, MockKindName(kind), got, n));
}

/* number of drawing calls (everything from GrePolyLine on) */
static ULONG DrawCalls(void)
{
    ULONG i, n = 0;

    for (i = 0; i < g_mock.cCalls; i++)
        if (g_mock.aCall[i].kind >= MK_POLYLINE) n++;
    return n;
}

static void ChkNoDraw(void)
{
    check(DrawCalls() == 0, Fmt("no drawing call (got %u)", DrawCalls()));
}

static void ChkLogNoSetCp(void)
{
    ChkCount(MK_SETCURPOS, 0, "no GreSetCurrentPosition");
}

static void ChkLogSetCp(LONG x, LONG y, const char *pszWhat)
{
    const MOCKCALL *m = MockOnly(MK_SETCURPOS);

    check(m != NULL, Fmt("%s: exactly one GreSetCurrentPosition", pszWhat));
    if (m)
        check(m->ptl.x == x && m->ptl.y == y,
              Fmt("%s: position (%d, %d), expected (%d, %d)",
                  pszWhat, m->ptl.x, m->ptl.y, x, y));
}

/* GreSetAttributes calls on lPrim: n of them, each selecting exactly
   flMask and passing lValue (NOORD = not checked), with the default bit
   set exactly when fDefault is set */
static void ChkLogSetAttr(LONG lPrim, ULONG flMask, LONG lValue, int fDefault,
                          ULONG n, const char *pszWhat)
{
    ULONG i, got = 0;

    for (i = 0; i < g_mock.cCalls; i++) {
        const MOCKCALL *m = &g_mock.aCall[i];

        if (m->kind != MK_SETATTR || m->lPrim != lPrim) continue;
        got++;
        check(m->fl2 == flMask,
              Fmt("%s: GreSetAttributes call %u on primitive %d selects 0x%X (expected 0x%X)",
                  pszWhat, got - 1, m->lPrim, m->fl2, flMask));
        /* value and default bit: the last of the calls (the one of GPOP in
           the push / set / GPOP form) */
        if (got == n) {
            check(((m->fl & flMask) != 0) == (fDefault != 0),
                  Fmt("%s: default bit %s (0x%X)", pszWhat, fDefault ? "set" : "clear", m->fl));
            if (lValue != NOORD)
                check(FieldValue(lPrim, flMask, &m->u) == lValue,
                      Fmt("%s: value passed to GreSetAttributes is %d (expected %d)",
                          pszWhat, FieldValue(lPrim, flMask, &m->u), lValue));
        }
    }
    check(got == n, Fmt("%s: GreSetAttributes called %u time(s) on primitive %d (expected %u)",
                        pszWhat, got, lPrim, n));
}

/* the only call of kind got exactly the points aptl[0..n-1]; n = 0: no
   call with points */
static void ChkLogPoly(MOCKKIND kind, const POINTL *aptl, LONG n, const char *pszWhat)
{
    const MOCKCALL *m = MockOnly(kind);
    LONG  i;
    int   fSame = 1;

    if (n <= 0) {
        check(m == NULL || m->lCount == 0,
              Fmt("%s: no %s call with points (count %d)",
                  pszWhat, MockKindName(kind), m ? m->lCount : -1));
        return;
    }
    check(m != NULL, Fmt("%s: exactly one %s call", pszWhat, MockKindName(kind)));
    if (!m) return;
    for (i = 0; i < n && i < m->lCount; i++) {
        const POINTL *p = MockPoint(m, i);

        if (!p || p->x != aptl[i].x || p->y != aptl[i].y) fSame = 0;
    }
    check(m->lCount == n,
          Fmt("%s: %s gets %d points (expected %d)", pszWhat, MockKindName(kind), m->lCount, n));
    check(fSame, Fmt("%s: the points are passed as encoded", pszWhat));
}

#endif /* GOCA_TEST_USE_MOCK */

/* rejected before anything reached the DC */
static void ChkRejected(const GOCA_CTX *c, LONG rc, LONG rcExpected, const CASE *pc)
{
    CheckEc(c, rc, rcExpected, pc);
    CheckCpUnchanged("current position unchanged");
#ifdef GOCA_TEST_USE_MOCK
    ChkNoDraw();
    ChkLogNoSetCp();
#endif
}

/* ---- checkers ----------------------------------------------------------- */

/* accepted and completely ignored */
static void ChkNoop(const GOCA_CTX *c, LONG rc, const CASE *pc)
{
    (void)pc;
    CheckOk(c, rc);
    CheckCpUnchanged("current position unchanged");
#ifdef GOCA_TEST_USE_MOCK
    check(g_mock.cCalls == 0, Fmt("no Gre call at all (got %u)", g_mock.cCalls));
#endif
}

/* [5] rc, [10] offset, [11] order: rejected before anything reached the DC */
static void ChkEc(const GOCA_CTX *c, LONG rc, const CASE *pc)
{
    ChkRejected(c, rc, pc->lParams[5], pc);
}

/* the attribute selected by flMask is lExpect, or the drawing default when
   lExpect is DEFV; n GreSetAttributes calls on the primitive are expected */
static void ChkAttrValue(LONG lPrim, ULONG flMask, LONG lExpect, ULONG nSet, const char *pszWhat)
{
    int fDefault = (lExpect < 0);

    if (fDefault) {
        check(StAttr(lPrim, flMask) == StDefault(lPrim, flMask),
              Fmt("%s is the drawing default: %d (default %d)",
                  pszWhat, StAttr(lPrim, flMask), StDefault(lPrim, flMask)));
        check((StDefs(lPrim, flMask) & flMask) == flMask,
              Fmt("%s: default bit set (0x%X)", pszWhat, StDefs(lPrim, flMask)));
    } else {
        check(StAttr(lPrim, flMask) == lExpect,
              Fmt("%s is %d (expected %d)", pszWhat, StAttr(lPrim, flMask), lExpect));
        check((StDefs(lPrim, flMask) & flMask) == 0,
              Fmt("%s: default bit clear (0x%X)", pszWhat, StDefs(lPrim, flMask)));
    }
#ifdef GOCA_TEST_USE_MOCK
    ChkLogSetAttr(lPrim, flMask, fDefault ? NOORD : lExpect, fDefault, nSet, pszWhat);
#else
    (void)nSet;
#endif
}

/* the primitive and the attribute a two-byte attribute order sets */
static void ShortTarget(UCHAR uchCode, LONG *plPrim, ULONG *pflMask)
{
    switch (uchCode) {
    case OCODE_GSLT:  case OCODE_GPSLT:  *plPrim = PRIM_LINE;   *pflMask = LBB_TYPE;      break;
    case OCODE_GSLW:  case OCODE_GPSLW:  *plPrim = PRIM_LINE;   *pflMask = LBB_WIDTH;     break;
    case OCODE_GSLE:  case OCODE_GPSLE:  *plPrim = PRIM_LINE;   *pflMask = LBB_END;       break;
    case OCODE_GSLJ:  case OCODE_GPSLJ:  *plPrim = PRIM_LINE;   *pflMask = LBB_JOIN;      break;
    case OCODE_GSMT:  case OCODE_GPSMT:  *plPrim = PRIM_MARKER; *pflMask = MBB_SYMBOL;    break;
    case OCODE_GSMS:  case OCODE_GPSMS:  *plPrim = PRIM_MARKER; *pflMask = MBB_SET;       break;
    case OCODE_GSPS:  case OCODE_GPSPS:  *plPrim = PRIM_AREA;   *pflMask = ABB_SET;       break;
    case OCODE_GSPT:  case OCODE_GPSPT:  *plPrim = PRIM_AREA;   *pflMask = ABB_SYMBOL;    break;
    case OCODE_GSCS:  case OCODE_GPSCS:  *plPrim = PRIM_CHAR;   *pflMask = CBB_SET;       break;
    case OCODE_GSCR:  case OCODE_GPSCR:  *plPrim = PRIM_CHAR;   *pflMask = CBB_MODE;      break;
    case OCODE_GSCD:  case OCODE_GPSCD:  *plPrim = PRIM_CHAR;   *pflMask = CBB_DIRECTION; break;
    case OCODE_GSCA:  case OCODE_GPSCA:  *plPrim = PRIM_CHAR;   *pflMask = CBB_ANGLE;     break;
    case OCODE_GSCH:  case OCODE_GPSCH:  *plPrim = PRIM_CHAR;   *pflMask = CBB_SHEAR;     break;
    case OCODE_GSSLW: case OCODE_GPSSLW: *plPrim = PRIM_LINE;   *pflMask = LBB_GEOM_WIDTH; break;
    case OCODE_GSICOL:  case OCODE_GPSICOL:  *plPrim = PRIM_IMAGE; *pflMask = IBB_COLOR;      break;
    case OCODE_GSCE:   case OCODE_GPSCE:   *plPrim = PRIM_CHAR; *pflMask = CBB_EXTRA;       break;
    case OCODE_GSCBE:  case OCODE_GPSCBE:  *plPrim = PRIM_CHAR; *pflMask = CBB_BREAK_EXTRA; break;
    case OCODE_GSBICOL: case OCODE_GPSBICOL: *plPrim = PRIM_IMAGE; *pflMask = IBB_BACK_COLOR; break;
    default:                             *plPrim = 0;           *pflMask = 0;             break;
    }
}

static ULONG PrimMask(LONG lPrim, int iWhich)
{
    static const ULONG aColour[] = { LBB_COLOR, CBB_COLOR, MBB_COLOR, ABB_COLOR, IBB_COLOR };
    static const ULONG aMix[]    = { LBB_MIX_MODE, CBB_MIX_MODE, MBB_MIX_MODE,
                                     ABB_MIX_MODE, IBB_MIX_MODE };
    static const ULONG aBack[]   = { LBB_BACK_MIX_MODE, CBB_BACK_MIX_MODE, MBB_BACK_MIX_MODE,
                                     ABB_BACK_MIX_MODE, IBB_BACK_MIX_MODE };

    if (lPrim < PRIM_LINE || lPrim > PRIM_IMAGE) return 0;
    return (iWhich == 0) ? aColour[lPrim - PRIM_LINE] :
           (iWhich == 1) ? aMix[lPrim - PRIM_LINE] : aBack[lPrim - PRIM_LINE];
}

/* a two-byte attribute order: [0] code, [5] value or DEFV, [6] rc */
static void ChkAttr1(const GOCA_CTX *c, LONG rc, const CASE *pc)
{
    LONG  lPrim;
    ULONG flMask;

    if (pc->lParams[6] != GOCA_OK) { ChkRejected(c, rc, pc->lParams[6], pc); return; }
    CheckOk(c, rc);
    ShortTarget((UCHAR)pc->lParams[0], &lPrim, &flMask);
    ChkAttrValue(lPrim, flMask, pc->lParams[5], 1, "attribute");
    CheckCpUnchanged("current position unchanged");
#ifdef GOCA_TEST_USE_MOCK
    ChkNoDraw();
#endif
}

/* push / set / GPOP: [0] push order, [5] value restored by GPOP, [6] rc */
static void ChkAttrPP(const GOCA_CTX *c, LONG rc, const CASE *pc)
{
    LONG  lPrim;
    ULONG flMask;

    if (pc->lParams[6] != GOCA_OK) { ChkRejected(c, rc, pc->lParams[6], pc); return; }
    CheckOk(c, rc);
    check(c->uStackDepth == 0, Fmt("stack empty after GPOP (depth %u)", c->uStackDepth));
    ShortTarget((UCHAR)pc->lParams[0], &lPrim, &flMask);
    ChkAttrValue(lPrim, flMask, pc->lParams[5], 3, "attribute restored by GPOP");
#ifdef GOCA_TEST_USE_MOCK
    ChkCount(MK_GETATTR, 1, "GreGetAttributes for the push");
    ChkNoDraw();
#endif
}

/* colour / mix shorthand order: [0] order, or [0] push and [1] set order in
   the push/set/pop form; [5] value or DEFV, [6] rc, [7] = 1: the image
   bundle must be set as well */
static void ChkColor4(const GOCA_CTX *c, LONG rc, const CASE *pc)
{
    UCHAR uchSet   = (UCHAR)(pc->lParams[1] ? pc->lParams[1] : pc->lParams[0]);
    int   iWhich   = 0;
    int   fPP      = (pc->pfnBuild == BldPP);
    ULONG nSet     = fPP ? 3 : 1;     /* set, push (sets too), set, GPOP: 3 per primitive */
    LONG  lPrim;

    if (pc->lParams[6] != GOCA_OK) { ChkRejected(c, rc, pc->lParams[6], pc); return; }
    CheckOk(c, rc);
    switch (uchSet) {
    case OCODE_GSMX:   case OCODE_GPSMX:   iWhich = 1; break;
    case OCODE_GSBMX:  case OCODE_GPSBMX:  iWhich = 2; break;
    default:                               iWhich = 0; break;
    }
    /* AFPC p. 132: GSBMX sets four background mix attributes (character,
       image, marker, pattern); the line primitive has no background mix.
       The image bundle is covered by the optional branch below. */
    for (lPrim = (iWhich == 2) ? PRIM_CHAR : PRIM_LINE; lPrim <= PRIM_AREA; lPrim++)
        ChkAttrValue(lPrim, PrimMask(lPrim, iWhich), pc->lParams[5], nSet, "attribute");
    if (pc->lParams[7])
        ChkAttrValue(PRIM_IMAGE, PrimMask(PRIM_IMAGE, iWhich), pc->lParams[5], nSet,
                     "image attribute");
    CheckCpUnchanged("current position unchanged");
#ifdef GOCA_TEST_USE_MOCK
    if (fPP) ChkCount(MK_GETATTR, (iWhich == 2) ? 4 : 5, "GreGetAttributes for the push");
    ChkNoDraw();
#endif
}

/* GSAP / GPSAP: [5]..[8] P, Q, R, S; [9] rc */
static void ChkArcParams(const GOCA_CTX *c, LONG rc, const CASE *pc)
{
    ARCPARAMS ap;
    int       fPP = (pc->pfnBuild == BldPP);

    if (pc->lParams[9] != GOCA_OK) { ChkRejected(c, rc, pc->lParams[9], pc); return; }
    CheckOk(c, rc);
    ap = StArc();
    check(ap.lP == pc->lParams[5] && ap.lQ == pc->lParams[6] &&
          ap.lR == pc->lParams[7] && ap.lS == pc->lParams[8],
          Fmt("arc parameters are (%d, %d, %d, %d), expected (%d, %d, %d, %d)",
              ap.lP, ap.lQ, ap.lR, ap.lS,
              pc->lParams[5], pc->lParams[6], pc->lParams[7], pc->lParams[8]));
#ifdef GOCA_TEST_USE_MOCK
    ChkCount(MK_SETARC, fPP ? 3 : 1, "GreSetArcParameters");
    if (fPP) ChkCount(MK_GETARC, 1, "GreGetArcParameters for the push");
    ChkNoDraw();
#else
    (void)fPP;
#endif
}

/* GSCC / GSMC: [0] code, or [0] push and [1] set order in the push/set/pop
   form; [5] width and [6] height as FIXED (-2 = the drawing default), [7] rc */
static void ChkCell(const GOCA_CTX *c, LONG rc, const CASE *pc)
{
    UCHAR uchCode   = (UCHAR)pc->lParams[0];
    UCHAR uchSet    = (UCHAR)(pc->lParams[1] ? pc->lParams[1] : pc->lParams[0]);
    int   fMarker   = (uchCode == OCODE_GSMC || uchCode == OCODE_GPSMC);
    int   fPP       = (pc->pfnBuild == BldPP);
    int   fDefault  = (pc->lParams[5] == -2);
    LONG  lPrim     = fMarker ? PRIM_MARKER : PRIM_CHAR;
    ULONG flCell    = fMarker ? MBB_BOX : CBB_BOX;   /* один бит на обе координаты (pmgpi.h) */
    const char *psz = fMarker ? "marker cell" : "character cell";

    if (pc->lParams[7] != GOCA_OK) { ChkRejected(c, rc, pc->lParams[7], pc); return; }
    CheckOk(c, rc);
    (void)uchSet;
    if (fDefault)
        check(StAttr(lPrim, flCell) == StDefault(lPrim, flCell) &&
              StAttr(lPrim, flCell, 1) == StDefault(lPrim, flCell, 1),
              Fmt("%s is the drawing default: (%d, %d), default (%d, %d)",
                  psz, StAttr(lPrim, flCell), StAttr(lPrim, flCell, 1),
                  StDefault(lPrim, flCell), StDefault(lPrim, flCell, 1)));
    else
        check(StAttr(lPrim, flCell) == pc->lParams[5] &&
              StAttr(lPrim, flCell, 1) == pc->lParams[6],
              Fmt("%s is (%d, %d), expected (%d, %d)",
                  psz, StAttr(lPrim, flCell), StAttr(lPrim, flCell, 1),
                  pc->lParams[5], pc->lParams[6]));
    CheckCpUnchanged("current position unchanged");
#ifdef GOCA_TEST_USE_MOCK
    ChkCount(MK_SETATTR, fPP ? 3 : 1, "GreSetAttributes for the cell");
    ChkCount(MK_GETATTR, fPP ? 1 : 0, "GreGetAttributes");
    /* C18 / the A-B architecture: the drawing default goes through
       flDefsMask, GreGetDefaultAttributes is not called any more */
    ChkCount(MK_GETDEFATTR, 0, "GreGetDefaultAttributes");
    ChkNoDraw();
#endif
}

/* GSPRP: [0] code, or [0] push and [1] set order; [5],[6] reference point, [7] rc */
static void ChkRefPt(const GOCA_CTX *c, LONG rc, const CASE *pc)
{
    POINTL pt;
    int    fPP = (pc->pfnBuild == BldPP);

    if (pc->lParams[7] != GOCA_OK) { ChkRejected(c, rc, pc->lParams[7], pc); return; }
    CheckOk(c, rc);
    pt = StRefPoint();
    check(pt.x == pc->lParams[5] && pt.y == pc->lParams[6],
          Fmt("pattern reference point is (%d, %d), expected (%d, %d)",
              pt.x, pt.y, pc->lParams[5], pc->lParams[6]));
    CheckCpUnchanged("current position unchanged");
#ifdef GOCA_TEST_USE_MOCK
    ChkCount(MK_SETATTR, fPP ? 3 : 1, "GreSetAttributes for the reference point");
    ChkLogNoSetCp();
    ChkNoDraw();
#else
    (void)fPP;
#endif
}

/* GSFLW: [5] line width as FIXED or DEFV, [6] rc */
static void ChkWidth(const GOCA_CTX *c, LONG rc, const CASE *pc)
{
    int fPP = (pc->pfnBuild == BldPP);

    if (pc->lParams[6] != GOCA_OK) { ChkRejected(c, rc, pc->lParams[6], pc); return; }
    CheckOk(c, rc);
    ChkAttrValue(PRIM_LINE, LBB_WIDTH, pc->lParams[5], fPP ? 3 : 1, "line width");
    CheckCpUnchanged("current position unchanged");
#ifdef GOCA_TEST_USE_MOCK
    if (fPP) ChkCount(MK_GETATTR, 1, "GreGetAttributes for the push");
    ChkNoDraw();
#endif
}

/* current position: [5],[6] position afterwards, [7] rc, [8] GreSetCurrentPosition
   calls in the log: 0 = none, 1 = exactly one to [5],[6], -1 = not checked */
static void ChkCp(const GOCA_CTX *c, LONG rc, const CASE *pc)
{
    if (pc->lParams[7] != GOCA_OK) { ChkRejected(c, rc, pc->lParams[7], pc); return; }
    CheckOk(c, rc);
    CheckCurPos(pc->lParams[5], pc->lParams[6], "current position");
#ifdef GOCA_TEST_USE_MOCK
    if (pc->lParams[8] == 0) {
        ChkLogNoSetCp();
    } else if (pc->lParams[8] == 1) {
        ChkLogSetCp(pc->lParams[5], pc->lParams[6], "one GreSetCurrentPosition");
    }
    ChkNoDraw();
#endif
}

/* line / marker / Bezier / fillet: [5] kind (0 line, 1 marker, 2 spline,
   3 fillet), [6] points of the call (pArg), [7] = 1: the call itself is not
   checked, [8] GreSetCurrentPosition before it: 0 = none, 1 = one to the
   start point (10,20), 2 = not checked; [9] current position afterwards:
   0 = last point of the call, 1 = unchanged, 2 = the start point (10,20) */
static void ChkPoly(const GOCA_CTX *c, LONG rc, const CASE *pc)
{
#ifdef GOCA_TEST_USE_MOCK
    static const MOCKKIND aKind[] = { MK_POLYLINE, MK_POLYMARKER, MK_SPLINE, MK_FILLET };
#endif
    const POINTL *aptl  = (const POINTL *)pc->pArg2;
    LONG          n     = pc->lParams[6];

    CheckOk(c, rc);
#ifdef GOCA_TEST_USE_MOCK
    if (pc->lParams[8] == 1)       ChkLogSetCp(10, 20, "start point");
    else if (pc->lParams[8] == 0)  ChkLogNoSetCp();
    if (pc->lParams[7] != 1) ChkLogPoly(aKind[pc->lParams[5]], aptl, n, "curve");
#else
    (void)aptl;
#endif
    if (pc->lParams[9] == 0 && n > 0)
        CheckCurPos(aptl[n - 1].x, aptl[n - 1].y, "current position at the last point");
    else if (pc->lParams[9] == 1)
        CheckCpUnchanged("current position unchanged");
    else if (pc->lParams[9] == 2)
        CheckCurPos(10, 20, "current position at the start point");
}

/* image streams (GBIMG/GCBIMG/GIMD/GEIMG): [5] rc, [6] mode: 1 = exactly
   one GreDrawBits with the image origin [7],[8] and size [9],[10] (AFPC
   p.88: the origin is the top-left corner and rows advance in the negative
   Yg direction, so the target rect passed to GreDrawBits spans (X, Y-H+1)
   to (X+W, Y+1) in the bottom-up PM bitmap and the source is the full
   bitmap), 0 = no GreDrawBits (rejected streams and zero-size images);
   [11] 1 = the current position ends at the image origin */
static void ChkImg(const GOCA_CTX *c, LONG rc, const CASE *pc)
{
    if (pc->lParams[5] != GOCA_OK) { ChkRejected(c, rc, pc->lParams[5], pc); return; }
    CheckOk(c, rc);
#ifdef GOCA_TEST_USE_MOCK
    if (pc->lParams[6] == 1) {
        const MOCKCALL *m = MockOnly(MK_DRAWBITS);
        LONG x = pc->lParams[7], y = pc->lParams[8];
        LONG w = pc->lParams[9], h = pc->lParams[10];

        check(m != NULL, Fmt("exactly one GreDrawBits (got %u)", MockCount(MK_DRAWBITS)));
        if (m) {
            const POINTL *a0 = MockPoint(m, 0), *a1 = MockPoint(m, 1);
            const POINTL *a2 = MockPoint(m, 2), *a3 = MockPoint(m, 3);

            check(m->lCount == 4, Fmt("GreDrawBits gets %d points (expected 4)", m->lCount));
            check(m->lFormat == 4, Fmt("GreDrawBits format %d (expected 4)", m->lFormat));
            check(m->pvBits != NULL, "GreDrawBits buffer is not NULL");
            if (pc->lParams[4] >= 0)
                check(m->lRop == pc->lParams[4],
                      Fmt("GreDrawBits ROP 0x%04X (expected 0x%04X)", m->lRop, pc->lParams[4]));
            if (a0 && a1 && a2 && a3) {
                check(a0->x == x && a0->y == y - h + 1,
                      Fmt("target bottom-left (%d, %d), expected (%d, %d)",
                          a0->x, a0->y, x, y - h + 1));
                check(a1->x == x + w && a1->y == y + 1,
                      Fmt("target top-right (%d, %d), expected (%d, %d)",
                          a1->x, a1->y, x + w, y + 1));
                check(a2->x == 0 && a2->y == 0, "source bottom-left is (0, 0)");
                check(a3->x == w && a3->y == h,
                      Fmt("source top-right (%d, %d), expected (%d, %d)",
                          a3->x, a3->y, w, h));
            }
        }
        if (pc->lParams[11] == 1)
            CheckCurPos(x, y, "current position at the image origin");
    } else {
        ChkNoDraw();
    }
#else
    (void)pc;
#endif
}

/* GCHST / GCCHST: [0] code, [1],[2] start point (given-position form),
   [3] characters, [5],[6] current position afterwards, [7] how it is
   checked (0 = [5],[6], 1 = unchanged, 2 = [5],[6]), [8] characters in
   the GreCharStringPos call (0 = no characters are drawn, -1 = the call
   log is not checked), [9] rc.
   The parser draws through GreCharStringPos (EDM2), so the call log is
   checked there: CHS_START_XY exactly for the given-position form, the
   string drawn at the given point or at the current position.  The
   current position afterwards follows AFPC-0008-03 p.92 and is the same
   in every dialect: GCHST changes it to (XPOS,YPOS), GCCHST leaves it
   unchanged (row mode [7] = 1). */
static void ChkStr(const GOCA_CTX *c, LONG rc, const CASE *pc)
{
    int fGiven = ((UCHAR)pc->lParams[0] == OCODE_GCHST);

    if (pc->lParams[9] != GOCA_OK) { ChkRejected(c, rc, pc->lParams[9], pc); return; }
    CheckOk(c, rc);
#ifdef GOCA_TEST_USE_MOCK
    if (pc->lParams[8] > 0) {
        const MOCKCALL *m = MockOnly(MK_CHARSTRPOS);

        check(m != NULL, "exactly one GreCharStringPos");
        if (m) {
            check(m->lCount == pc->lParams[8],
                  Fmt("GreCharStringPos gets %d characters (expected %d)",
                      m->lCount, pc->lParams[8]));
            check(m->ach[0] == 'A' && m->ach[1] == 'B' && m->ach[2] == 'C',
                  "string bytes are passed unchanged");
            check(((m->fl & CHS_START_XY) != 0) == fGiven,
                  Fmt("CHS_START_XY in the options 0x%X", (unsigned)m->fl));
            if (fGiven)
                check(m->ptl.x == pc->lParams[1] && m->ptl.y == pc->lParams[2],
                      Fmt("string drawn at (%d, %d), expected (%d, %d)",
                          m->ptl.x, m->ptl.y, pc->lParams[1], pc->lParams[2]));
            else
                check(m->ptl.x == MOCK_INIT_X && m->ptl.y == MOCK_INIT_Y,
                      "string drawn at the current position");
        }
    } else if (pc->lParams[8] == 0) {
        const MOCKCALL *m = MockOnly(MK_CHARSTRPOS);

        check(m == NULL || m->lCount == 0, "no characters are drawn");
    }
#endif
    if (pc->lParams[7] == 1)
        CheckCpUnchanged("current position unchanged");
    else
        CheckCurPos(pc->lParams[5], pc->lParams[6], "current position");
}

/* GBOX / GCBOX: [5] Gre call (0 none, 1 boundary, 2 interior, 3 both),
   [6] HAXIS, [7] VAXIS, [8] current position (0 = first corner (10,20),
   1 = unchanged), [9] rc.  The diagonal corner of the encoded box is
   (50,60) in both forms; the first corner is (10,20) in the given form
   and the current position in the other. */
static void ChkBox(const GOCA_CTX *c, LONG rc, const CASE *pc)
{
#ifdef GOCA_TEST_USE_MOCK
    static const MOCKKIND aBox[] = { MK_NONE, MK_BOXBOUND, MK_BOXINT, MK_BOXBOTH };
    static const MOCKKIND aAll[] = { MK_BOXBOUND, MK_BOXINT, MK_BOXBOTH };
    ULONG i;
#endif

    if (pc->lParams[9] != GOCA_OK) { ChkRejected(c, rc, pc->lParams[9], pc); return; }
    CheckOk(c, rc);
    if (pc->lParams[8] == 0)
        CheckCurPos(10, 20, "current position at the first corner");
    else
        CheckCpUnchanged("current position unchanged");
#ifdef GOCA_TEST_USE_MOCK
    for (i = 0; i < 3; i++)
        ChkCount(aAll[i], pc->lParams[5] == (LONG)(i + 1) ? 1 : 0, "box");
    if (pc->lParams[5]) {
        const MOCKCALL *m = MockOnly(aBox[pc->lParams[5]]);

        check(m != NULL, Fmt("one %s call", MockKindName(aBox[pc->lParams[5]])));
        if (m)
            check(m->ptl.x == 50 && m->ptl.y == 60 &&
                  m->sizl.cx == pc->lParams[6] && m->sizl.cy == pc->lParams[7],
                  Fmt("box drawn to the corner (%d, %d) with corner axes (%d, %d), "
                      "expected (50, 60) and (%d, %d)",
                      m->ptl.x, m->ptl.y, m->sizl.cx, m->sizl.cy,
                      pc->lParams[6], pc->lParams[7]));
    }
#endif
}

/* GPARC / GCPARC: [5] given-position form, [6] multiplier, [7] start angle,
   [8] sweep angle, [9] rc; the centre is (50,60), the given start point (10,20) */
static void ChkParc(const GOCA_CTX *c, LONG rc, const CASE *pc)
{
    if (pc->lParams[9] != GOCA_OK) { ChkRejected(c, rc, pc->lParams[9], pc); return; }
    CheckOk(c, rc);
#ifdef GOCA_TEST_USE_MOCK
    {
        const MOCKCALL *m = MockOnly(MK_PARC);

        check(m != NULL, "exactly one GrePartialArc");
        if (m)
            check(m->ptl.x == 50 && m->ptl.y == 60 &&
                  m->fx[0] == pc->lParams[6] && m->fx[1] == pc->lParams[7] &&
                  m->fx[2] == pc->lParams[8],
                  Fmt("GrePartialArc: centre (%d, %d), multiplier 0x%08X, start 0x%08X, "
                      "sweep 0x%08X (expected (50, 60), 0x%08X, 0x%08X, 0x%08X)",
                      m->ptl.x, m->ptl.y, (unsigned)m->fx[0], (unsigned)m->fx[1],
                      (unsigned)m->fx[2], (unsigned)pc->lParams[6],
                      (unsigned)pc->lParams[7], (unsigned)pc->lParams[8]));
    }
    if (pc->lParams[5]) ChkLogSetCp(10, 20, "start point");
    else                ChkLogNoSetCp();
#endif
    /* AFPC GOCA Reference p.119: "The current position is moved to the
       endpoint of the arc."  Quarter arc: multiplier 1.25, start 0deg,
       sweep 90deg on the standard default arc parameters P=Q=1, R=S=0
       (AFPC p.124) ends at centre + 1.25*(cos 90deg, sin 90deg) =
       (50, 60 + 1.25), rounded to (50, 61). */
    CheckCurPos(50, 61, "current position at the arc end");
}

/* GFARC / GCFARC: [5] given-position form, [6] multiplier, [7] rc; the
   given centre is (50,60) */
static void ChkFarc(const GOCA_CTX *c, LONG rc, const CASE *pc)
{
    if (pc->lParams[7] != GOCA_OK) { ChkRejected(c, rc, pc->lParams[7], pc); return; }
    CheckOk(c, rc);
#ifdef GOCA_TEST_USE_MOCK
    {
        const MOCKCALL *m = MockOnly(MK_FULLARC);

        check(m != NULL, "exactly one GreFullArcBoundary");
        if (m)
            check(m->fx[0] == pc->lParams[6],
                  Fmt("multiplier 0x%08X (expected 0x%08X)",
                      (unsigned)m->fx[0], (unsigned)pc->lParams[6]));
    }
    if (pc->lParams[5]) ChkLogSetCp(50, 60, "centre");
    else                ChkLogNoSetCp();
#endif
    if (pc->lParams[5]) CheckCurPos(50, 60, "current position at the centre");
    else                CheckCpUnchanged("current position unchanged");
}

/* area sequence: [5] rc, [6] GreBeginArea calls, [7] GreEndArea calls,
   [8] flags of the first GreBeginArea (-1 = not checked), [10] offset,
   [11] order */
static void ChkArea(const GOCA_CTX *c, LONG rc, const CASE *pc)
{
    if (pc->lParams[5] == GOCA_OK) {
        CheckOk(c, rc);
    } else {
        CheckEc(c, rc, pc->lParams[5], pc);
    }
#ifdef GOCA_TEST_USE_MOCK
    ChkCount(MK_BEGINAREA, (ULONG)pc->lParams[6], "GreBeginArea");
    ChkCount(MK_ENDAREA, (ULONG)pc->lParams[7], "GreEndArea");
    if (pc->lParams[8] >= 0 && MockCount(MK_BEGINAREA) > 0)
        check(MockFind(MK_BEGINAREA, 0)->fl == (ULONG)pc->lParams[8],
              Fmt("GreBeginArea flags 0x%X (expected 0x%X)",
                  MockFind(MK_BEGINAREA, 0)->fl, (ULONG)pc->lParams[8]));
#endif
}

/* any sequence: [5] rc, [10] offset, [11] order */
static void ChkSeq(const GOCA_CTX *c, LONG rc, const CASE *pc)
{
    if (pc->lParams[5] == GOCA_OK)
        CheckOk(c, rc);
    else
        CheckEc(c, rc, pc->lParams[5], pc);
}

/* FULL GOCA path orders: the expected Gre mapping (pmord.h docblocks, EDM2:
   GpiBeginPath -> GreBeginPath, GpiEndPath -> GreEndPath, GpiFillPath ->
   GreFillPath, GpiModifyPath -> GreModifyPath, GpiOutlinePath ->
   GreOutlinePath).  The parser returns EC-0001 today, so the rows fail as
   "not-implemented" until the handlers land.  [0] mock kind, [5] path id,
   [6] options. */
static void ChkPath(const GOCA_CTX *c, LONG rc, const CASE *pc)
{
    CheckOk(c, rc);
    CheckCpUnchanged("current position unchanged");
#ifdef GOCA_TEST_USE_MOCK
    const MOCKCALL *m = MockOnly((MOCKKIND)pc->lParams[0]);

    check(m != NULL, Fmt("one %s call", MockKindName((MOCKKIND)pc->lParams[0])));
    if (!m) return;
    if (pc->lParams[0] == MK_BEGINPATH)
        check((ULONG)m->fl == (ULONG)pc->lParams[5] && m->lCount == pc->lParams[5],
              Fmt("GreBeginPath path id %d (expected %d)", m->fl, pc->lParams[5]));
    else if (pc->lParams[0] == MK_ENDPATH)
        check((ULONG)m->fl == (ULONG)pc->lParams[6],
              Fmt("GreEndPath options 0x%X (expected 0x%X)", m->fl, pc->lParams[6]));
    else
        check(m->lCount == pc->lParams[5] && (ULONG)m->fl == (ULONG)pc->lParams[6],
              Fmt("path id/options %d/0x%X (expected %d/0x%X)",
                  m->lCount, m->fl, pc->lParams[5], pc->lParams[6]));
#else
    (void)pc;
#endif
}

/* stack: [4] GNOP1 in front, [5] rc, [6] depth afterwards.  EC-0005 is
   reported at the 65th push, which starts after 64 GPSCP orders of
   (2 + 2 * coordinate size) bytes. */
static void ChkStack(const GOCA_CTX *c, LONG rc, const CASE *pc)
{
    if (pc->lParams[5] == GOCA_OK) {
        CheckOk(c, rc);
    } else {
        CheckEc(c, rc, pc->lParams[5], pc);
        if (pc->lParams[5] == GOCA_EC_STACK_OVERFLOW) {
            check(c->uErrOffset == (ULONG)(pc->lParams[4] + 64 * (2 + 2 * (LONG)c->coordSize)),
                  Fmt("EC-0005 is reported at the 65th push: offset %u", c->uErrOffset));
            check(c->uErrOrder == OCODE_GPSCP, Fmt("EC-0005 is reported for GPSCP (0x%02X)", c->uErrOrder));
        }
    }
    check(c->uStackDepth == (ULONG)pc->lParams[6],
          Fmt("stack depth %u (expected %d)", c->uStackDepth, pc->lParams[6]));
}

/* GCHSTE / GCCHSTE: [1] characters, [3] qualifier, [5] GreCharStringPos
   calls, [6] clip rectangle passed, [7] GreBoxBoundary call, [8] GreSetCurrent-
   Position calls, [9] rc */
static void ChkCHSTE(const GOCA_CTX *c, LONG rc, const CASE *pc)
{
#ifdef GOCA_TEST_USE_MOCK
    const MOCKCALL *m;
#endif
    int fGiven = (pc->lParams[3] == OCODEQ_GCHSTE);

    if (pc->lParams[9] != GOCA_OK) { ChkRejected(c, rc, pc->lParams[9], pc); return; }
    CheckOk(c, rc);
#ifdef GOCA_TEST_USE_MOCK
    ChkCount(MK_CHARSTRPOS, (ULONG)pc->lParams[5], "GreCharStringPos");
    ChkCount(MK_BOXBOUND, (ULONG)pc->lParams[7], "GreBoxBoundary");
    ChkCount(MK_BOXBOTH, 0, "no GreBoxBoth");
    ChkCount(MK_BOXINT, 0, "no GreBoxInterior");
    ChkCount(MK_SETCURPOS, (ULONG)pc->lParams[8], "GreSetCurrentPosition");
    ChkCount(MK_CHARSTRING, 0, "no GreCharString");
    if (pc->lParams[5] > 0 && (m = MockOnly(MK_CHARSTRPOS)) != NULL) {
        check(m->lCount == pc->lParams[1],
              Fmt("GreCharStringPos gets %d characters (expected %d)", m->lCount, pc->lParams[1]));
        check((m->fl & CHS_START_XY) != 0, "CHS_START_XY is passed");
        check(((m->fl & CHS_CLIP) != 0) == (pc->lParams[6] == 1), "CHS_CLIP as encoded in FLAGS");
        check(m->ptl.x == (fGiven ? 100 : MOCK_INIT_X) && m->ptl.y == (fGiven ? 50 : MOCK_INIT_Y),
              Fmt("string starts at (%d, %d), expected (%d, %d)",
                  m->ptl.x, m->ptl.y, fGiven ? 100 : MOCK_INIT_X, fGiven ? 50 : MOCK_INIT_Y));
        check(m->ach[0] == 'A', "first character is passed");
        check(m->fAdx == ((pc->lParams[2] % 10) != 0),
              (pc->lParams[2] % 10) ? "adx array is passed" : "no adx array (none encoded)");
        if (pc->lParams[6] == 1)
            check(m->fClip && m->rcl.xLeft == 0 && m->rcl.yBottom == 0 &&
                  m->rcl.xRight == 100 && m->rcl.yTop == 50,
                  Fmt("clip rectangle (%d, %d)-(%d, %d)",
                      m->rcl.xLeft, m->rcl.yBottom, m->rcl.xRight, m->rcl.yTop));
    }
    if (pc->lParams[7] && (m = MockOnly(MK_BOXBOUND)) != NULL)
        check(m->ptl.x == 0 && m->ptl.y == 0 && m->sizl.cx == 100 && m->sizl.cy == 50,
              Fmt("box (%d, %d) %d x %d", m->ptl.x, m->ptl.y, m->sizl.cx, m->sizl.cy));
    /* the mock advances the current position by the string; the parser
       restores it itself when CHS_LEAVEPOS is requested */
    if (pc->lParams[5] > 0) {
        if (pc->lParams[0] & GCCHSTE_LEAVEPOS)
            CheckCurPos(MOCK_INIT_X, MOCK_INIT_Y, "current position after CHS_LEAVEPOS");
        else if (fGiven)
            CheckCurPos(100 + pc->lParams[1], 50, "current position after the string");
        else
            CheckCurPos(MOCK_INIT_X + pc->lParams[1], MOCK_INIT_Y, "current position after the string");
    }
#else
    (void)fGiven;
#endif
}


/* ======================================================================== */
/*  Layer 2: data of the semantic cases                                     */
/* ======================================================================== */

/* The streams are built from a few fixed points: P0 (10,20) is the start
   point of the given-position forms, (50,60) the last point of every curve
   and the second corner of every box; the current position before a stream
   is (101,202), see MOCK_INIT_X / MOCK_INIT_Y. */
#define CPX 101
#define CPY 202

static const POINTL pt_p0     = { 10, 20 };
static const POINTL pt_big    = { 70000, 3 };
static const POINTL pt_relend = { 121, 232 };    /* (101,202) + (5,10) + (15,20) */

/* points a drawing call is expected to receive */
static const POINTL aptl_p0[]    = { { 10, 20 } };
static const POINTL aptl_p12[]   = { { 30, 40 }, { 50, 60 } };
static const POINTL aptl_p012[]  = { { 10, 20 }, { 30, 40 }, { 50, 60 } };
static const POINTL aptl_p0123[] = { { 10, 20 }, { 30, 40 }, { 50, 60 }, { 70, 80 } };
static const POINTL aptl_cp123[] = { { CPX, CPY }, { 30, 40 }, { 50, 60 }, { 70, 80 } };
static const POINTL aptl_cp012[] = { { CPX, CPY }, { 10, 20 }, { 30, 40 }, { 50, 60 } };
static const POINTL aptl_rl2[]   = { { 10, 20 }, { 15, 30 }, { 30, 50 } };
static const POINTL aptl_crl2[]  = { { CPX, CPY }, { 106, 212 }, { 121, 232 } };
static const POINTL aptl_big[]   = { { 70005, 13 } };

/* the engine contract: GrePolyLine / GrePolySpline / GrePolyFillet start at
   the current position, the array holds the following points only; markers
   are drawn at every point of the array (PM Reference) */
static const POINTL aptl_p123[]  = { { 30, 40 }, { 50, 60 }, { 70, 80 } };
static const POINTL aptl_rl2e[]  = { { 15, 30 }, { 30, 50 } };
static const POINTL aptl_crl2e[] = { { 106, 212 }, { 121, 232 } };

/* one-byte offsets of the relative lines: (5,10) and (15,20) */
static const LONG al_rel1[] = { 5, 10 };
static const LONG al_rel2[] = { 5, 10, 15, 20 };

#define ANG_90  (90L * 65536)       /* 0x005A0000 */
#define ANG_M90 (-90L * 65536)

/* ---- operand lists ------------------------------------------------------ */

static const FIELD f_z2[]      = { F8(0), F8(0), FEND };
static const FIELD f_a0[]      = { F8(0xA0), FEND };
static const FIELD f_e0[]      = { F8(0xE0), FEND };
static const FIELD f_80[]      = { F8(0x80), FEND };
static const FIELD f_two[]     = { F8(2), FEND };
static const FIELD f_five[]    = { F8(5), FEND };
static const FIELD f_seven[]   = { F8(7), FEND };
static const FIELD f_eight[]   = { F8(8), FEND };
static const FIELD f_f13[]     = { F8(0x13), FEND };
static const FIELD f_ff[]      = { F8(0xFF), FEND };
static const FIELD f_gpop1[]   = { F8(1), FEND };
static const FIELD f_pt1[]     = { FC(10), FC(20), FEND };
static const FIELD f_pt2[]     = { FC(30), FC(40), FC(50), FC(60), FEND };
static const FIELD f_gscp_neg[]  = { FC(-2), FC(-3), FEND };
static const FIELD f_gscp_big[]  = { FC(70000), FC(3), FEND };
static const FIELD f_gscp2[]     = { FC(30), FC(40), FEND };
static const FIELD f_gsap2[]     = { FC(1), FC(2), FC(3), FC(4), FEND };
static const FIELD f_secol7[]    = { F16(0x0007), FEND };
static const FIELD f_secol0[]    = { F16(0x0000), FEND };
static const FIELD f_secol8[]    = { F16(0x0008), FEND };
static const FIELD f_secolB[]    = { F16(0xFF08), FEND };
static const FIELD f_secolX[]    = { F16(0x1234), FEND };
static const FIELD f_secolD[]    = { F16(0xFF00), FEND };
static const FIELD f_secol3[]    = { F16(7), F8(0), FEND };          /* LENGTH 3 */
static const FIELD f_gsflw0[]    = { F8(0), F8(0), FEND };
static const FIELD f_gsflw2[]    = { F8(2), F8(0), FEND };
static const FIELD f_gsflw3[]    = { F8(1), F8(0x80), F8(0), FEND }; /* LENGTH 3 */
static const FIELD f_gsprp2[]    = { F8(0), F8(0), FC(30), FC(40), FEND };
static const FIELD f_gscc3[]     = { FC(7), FC(9), F8(0x80), F8(0), FEND };

/* GBOX / GCBOX: FLAGS, RES, corner(s), HAXIS, VAXIS */
#define FBOX_CORNERS  FC(10), FC(20), FC(50), FC(60)
#define FBOX_AXES     FC(5), FC(5)
static const FIELD f_gbox_b[]   = { F8(0x20), F8(0), FBOX_CORNERS, FBOX_AXES, FEND };
static const FIELD f_gbox_i[]   = { F8(0x40), F8(0), FBOX_CORNERS, FBOX_AXES, FEND };
static const FIELD f_gbox_bi[]  = { F8(0x60), F8(0), FBOX_CORNERS, FBOX_AXES, FEND };
static const FIELD f_gbox_n[]   = { F8(0x00), F8(0), FBOX_CORNERS, FBOX_AXES, FEND };
static const FIELD f_gbox_pad[] = { F8(0x20), F8(0xFF), FBOX_CORNERS, FBOX_AXES, FEND };
static const FIELD f_gbox_no[]  = { F8(0x20), F8(0), FBOX_CORNERS, FEND };
static const FIELD f_gbox_h[]   = { F8(0x20), F8(0), FBOX_CORNERS, FC(5), FEND };
static const FIELD f_gcbox_n[]  = { F8(0x00), F8(0), FC(50), FC(60), FBOX_AXES, FEND };
static const FIELD f_gcbox_no[] = { F8(0x20), F8(0), FC(50), FC(60), FEND };

/* arcs: the centre is (50,60), the multiplier 1.25 */
#define FMULT FM(0x00014000)
static const FIELD f_parc[]     = { FC(10), FC(20), FC(50), FC(60), FMULT, FA(0), FA(ANG_90), FEND };
static const FIELD f_parc_ns[]  = { FC(10), FC(20), FC(50), FC(60), FMULT, FA(ANG_M90), FA(ANG_90), FEND };
static const FIELD f_parc_nw[]  = { FC(10), FC(20), FC(50), FC(60), FMULT, FA(0), FA(ANG_M90), FEND };
static const FIELD f_cparc[]    = { FC(50), FC(60), FMULT, FA(0), FA(ANG_90), FEND };
static const FIELD f_cparc_ns[] = { FC(50), FC(60), FMULT, FA(ANG_M90), FA(ANG_90), FEND };
static const FIELD f_cparc_nw[] = { FC(50), FC(60), FMULT, FA(0), FA(ANG_M90), FEND };

/* images: 9 x 4 pels, one bit per pel, two data bytes per row */
static const FIELD f_gbimg1[]  = { FC(10), FC(20), F8(1), F8(0), F16(9), F16(4), FEND };  /* FORMAT 1 */
static const FIELD f_gimd2[]   = { F8(0xFF), F8(0x80), FEND };                            /* one row   */
static const FIELD f_gimd3[]   = { F8(0xFF), F8(0x80), F8(0), FEND };                      /* 3 bytes   */

/* ---- sequences ---------------------------------------------------------- */

#define OSQ(code, qual, pfields)  { code, qual, pfields }

static const ORDERSPEC s_nop3[]    = { OS(OCODE_GNOP1, f_none), OS(OCODE_GNOP1, f_none),
                                       OS(OCODE_GNOP1, f_none), OS_END };
static const ORDERSPEC s_empty[]   = { OS_END };
static const ORDERSPEC s_ppscp[]   = { OS(OCODE_GPSCP, f_gscp), OS(OCODE_GSCP, f_gscp2),
                                       OS(OCODE_GPOP, f_zero), OS_END };
static const ORDERSPEC s_mixed[]   = { OS(OCODE_GNOP1, f_none), OS(OCODE_GCOMT, f_gcomt),
                                       OS(OCODE_GSCP, f_gscp), OS(OCODE_GPOP, f_zero),
                                       OS(OCODE_GESD, f_none), OS_END };
static const ORDERSPEC s_unalloc[] = { OS(OCODE_GNOP1, f_none), OS(0x06, f_none),
                                       OS(OCODE_GNOP1, f_none), OS_END };
static const ORDERSPEC s_vl00[]    = { OSQ(OCODE_VLONG, 0x00, f_none), OS_END };

static const ORDERSPEC s_area[]     = { OS(OCODE_GBAR, f_c0), OS(OCODE_GEAR, f_gear), OS_END };
static const ORDERSPEC s_area0[]    = { OS(OCODE_GBAR, f_c0), OS(OCODE_GEAR, f_none), OS_END };
static const ORDERSPEC s_area_w[]   = { OS(OCODE_GBAR, f_a0), OS(OCODE_GEAR, f_gear), OS_END };
static const ORDERSPEC s_area_80[]  = { OS(OCODE_GBAR, f_80), OS(OCODE_GEAR, f_gear), OS_END };
static const ORDERSPEC s_area_00[]  = { OS(OCODE_GBAR, f_zero), OS(OCODE_GEAR, f_gear), OS_END };
static const ORDERSPEC s_area_e0[]  = { OS(OCODE_GBAR, f_e0), OS(OCODE_GEAR, f_gear), OS_END };
static const ORDERSPEC s_area_z2[]  = { OS(OCODE_GBAR, f_c0), OS(OCODE_GEAR, f_z2), OS_END };
static const ORDERSPEC s_area_line[]= { OS(OCODE_GBAR, f_c0), OS(OCODE_GCLINE, f_pts3),
                                        OS(OCODE_GEAR, f_gear), OS_END };
static const ORDERSPEC s_gear[]     = { OS(OCODE_GEAR, f_gear), OS_END };
static const ORDERSPEC s_nested[]   = { OS(OCODE_GBAR, f_c0), OS(OCODE_GBAR, f_c0),
                                        OS(OCODE_GEAR, f_gear), OS_END };
static const ORDERSPEC s_area_mark[] = { OS(OCODE_GBAR, f_c0), OS(OCODE_GCMRK, f_pts3), OS_END };
static const ORDERSPEC s_area_open[]= { OS(OCODE_GBAR, f_c0), OS(OCODE_GCLINE, f_pts3), OS_END };
static const ORDERSPEC s_area_gddm[]= { OS(OCODE_GBAR, f_80), OS(OCODE_GCLINE, f_pts3),
                                        OS(OCODE_GBAR, f_zero), OS_END };

static const ORDERSPEC s_img_full[] = { OS(OCODE_GBIMG, f_gbimg), OS(OCODE_GIMD, f_gimd2),
                                         OS(OCODE_GIMD, f_gimd2), OS(OCODE_GIMD, f_gimd2),
                                         OS(OCODE_GIMD, f_gimd2), OS(OCODE_GEIMG, f_geimg), OS_END };
static const ORDERSPEC s_img_imd[]  = { OS(OCODE_GIMD, f_gimd2), OS_END };
static const ORDERSPEC s_img_eimg[] = { OS(OCODE_GEIMG, f_geimg), OS_END };
static const ORDERSPEC s_img_fmt[]  = { OS(OCODE_GBIMG, f_gbimg1), OS(OCODE_GIMD, f_gimd2),
                                        OS(OCODE_GIMD, f_gimd2), OS(OCODE_GIMD, f_gimd2),
                                        OS(OCODE_GIMD, f_gimd2), OS(OCODE_GEIMG, f_geimg), OS_END };
static const ORDERSPEC s_img_rows[] = { OS(OCODE_GBIMG, f_gbimg), OS(OCODE_GIMD, f_gimd2),
                                        OS(OCODE_GIMD, f_gimd2), OS(OCODE_GIMD, f_gimd2),
                                        OS(OCODE_GEIMG, f_geimg), OS_END };
static const ORDERSPEC s_img_bytes[]= { OS(OCODE_GBIMG, f_gbimg), OS(OCODE_GIMD, f_gimd2),
                                        OS(OCODE_GIMD, f_gimd3), OS(OCODE_GIMD, f_gimd2),
                                        OS(OCODE_GIMD, f_gimd2), OS(OCODE_GEIMG, f_geimg), OS_END };
static const ORDERSPEC s_img_open[] = { OS(OCODE_GBIMG, f_gbimg), OS_END };
static const ORDERSPEC s_img_zero[] = { OS(OCODE_GBIMG, f_gbimg0), OS(OCODE_GEIMG, f_geimg), OS_END };

#define XIMP_SEQ "not-implemented"

/* coordinates wider than one byte */
#define PROF_NOTBYTE (PROF_ALL & ~PROF_GDDMBYTE)

/* ---- row macros of the case table -------------------------------------- */

/* the general form: builder, checker, the 12 parameters, two pointers */
#define ROW(prof, name, what, build, check, b0,b1,b2,b3,b4, c0,c1,c2,c3,c4, e0,e1, parg, parg2, tag) \
    { name, what, build, check, prof, { b0,b1,b2,b3,b4, c0,c1,c2,c3,c4, e0,e1 }, parg, parg2, tag }

/* one order built from its operand list: [2] pad bytes inside LENGTH, [3] cut */
#define EROW(prof, name, code, qual, what, parg, pad, cut, rc, off, order, tag) \
    ROW(prof, name, what, BldF, ChkEc, code,qual,pad,cut,0, rc,0,0,0,0, off,order, parg, NULL, tag)
#define SEQROW(prof, name, what, seq, rc, off, order, tag) \
    ROW(prof, name, what, BldSeq, ChkSeq, 0,0,0,0,0, rc,0,0,0,0, off,order, seq, NULL, tag)
/* image stream: [4] expected ROP (-1 = not checked; the parser builds
   fg | back<<8 from the image bundle, the mock defaults are 1 and 1),
   [5] rc, [6] mode: 1 = exactly one GreDrawBits with image origin [7],[8]
   and size [9],[10] and [11] = 1 when the current position ends at the
   image origin (AFPC-0008-03 p.88 "Current position is set to the image
   origin"); 0 = no GreDrawBits and [10] = expected uErrOffset (-1 = not
   checked), [11] = the expected erroring order code (NOORD = not checked)
   as in SEQROW */
#define IMGROW(prof, name, what, seq, rc, mode, ox, oy, w, h, rop, last, tag) \
    ROW(prof, name, what, BldSeq, ChkImg, 0,0,0,0,rop, rc,mode,ox,oy,w, h,last, seq, NULL, tag)
#define ATTRROW(prof, name, code, what, parg, value, tag) \
    ROW(prof, name, what, BldF, ChkAttr1, code,0,0,0,0, value,GOCA_OK,0,0,0, 0,0, parg, NULL, tag)
#define EATTRROW(prof, name, code, what, parg, pad, cut, rc, off, order, tag) \
    ROW(prof, name, what, BldF, ChkAttr1, code,0,pad,cut,0, 0,rc,0,0,0, off,order, parg, NULL, tag)
/* push / set / GPOP */
#define PPROW(prof, name, push, set, what, check, ppush, pset, c0,c1,c2,c3,c4, e0,e1, tag) \
    ROW(prof, name, what, BldPP, check, push,set,0,0,0, c0,c1,c2,c3,c4, e0,e1, ppush, pset, tag)
/* one point order: [1] x, [2] y, [3] cut, [4] GNOP1 in front */
#define PTROW(prof, name, code, x, y, cut, nop, check, c0,c1,c2,c3,c4, e0,e1, tag) \
    ROW(prof, name, "current position", BldPoint, check, code,x,y,cut,nop, c0,c1,c2,c3,c4, e0,e1, NULL, NULL, tag)
/* line / marker / spline / fillet: [5] kind (0 line, 1 marker, 2 spline, 3 fillet) */
#define POLYROW(prof, name, code, what, parg, pad, kind, npts, aptl, setcp, cpmode, tag) \
    ROW(prof, name, what, BldF, ChkPoly, code,0,pad,0,0, kind,npts,0,setcp,cpmode, 0,0, parg, aptl, tag)
/* relative line: [1] x, [2] y start point (GRLINE), [3] offsets of parg */
#define RELROW(prof, name, code, x, y, noffs, al, npts, aptl, setcp, cpmode, tag) \
    ROW(prof, name, "relative line", BldRel, ChkPoly, code,x,y,noffs,0, 0,npts,0,setcp,cpmode, 0,0, al, aptl, tag)
/* character string: [1] x, [2] y origin, [3] characters, [4] cut */
#define STRROW(prof, name, code, x, y, cch, cut, cx, cy, mode, incall, tag) \
    ROW(prof, name, "character string", BldStr, ChkStr, code,x,y,cch,cut, cx,cy,mode,incall,GOCA_OK, 0,code, NULL, NULL, tag)
/* box */
#define BOXROW(prof, name, code, what, parg, pad, cut, call, hax, vax, cpmode, tag) \
    ROW(prof, name, what, BldF, ChkBox, code,0,pad,cut,0, call,hax,vax,cpmode,GOCA_OK, 0,code, parg, NULL, tag)
/* arcs */
#define PARCROW(prof, name, code, what, parg, pad, given, mult, start, sweep, rc, tag) \
    ROW(prof, name, what, BldF, ChkParc, code,0,pad,0,0, given,mult,start,sweep,rc, 0,code, parg, NULL, tag)
#define FARCROW(prof, name, code, what, parg, pad, given, mult, rc, tag) \
    ROW(prof, name, what, BldF, ChkFarc, code,0,pad,0,0, given,mult,rc,0,0, 0,code, parg, NULL, tag)
/* cell size: [8] reserved byte, [9] pad bytes of the builder */
#define CELLROW(prof, name, code, what, cx, cy, frac, flags, res, pad, rc, ex, ey, tag) \
    ROW(prof, name, what, BldCell, ChkCell, code,cx,cy,frac,flags, ex,ey,rc,res,pad, 0,code, NULL, NULL, tag)
/* pattern reference point: [8] pad bytes, [9] cut bytes of the builder */
#define REFROW(prof, name, code, x, y, flags, res, pad, cut, rc, ex, ey, tag) \
    ROW(prof, name, "pattern reference point", BldRefPt, ChkRefPt, code,x,y,flags,res, ex,ey,rc,pad,cut, 0,code, NULL, NULL, tag)
/* stack */
#define STKROW(prof, name, what, pushes, pops, nop, check, c0,c1,c2,c3,c4, e0,e1, tag) \
    ROW(prof, name, what, BldStack, check, pushes,pops,0,0,nop, c0,c1,c2,c3,c4, e0,e1, NULL, NULL, tag)
/* area sequence */
#define AREAROW(prof, name, what, seq, rc, begin, end, flags, off, order, tag) \
    ROW(prof, name, what, BldSeq, ChkArea, 0,0,0,0,0, rc,begin,end,flags,0, off,order, seq, NULL, tag)
/* extended character string; the box of the order is (0,0)-(100,50) */
#define CHPACK(res, pad, cut)   ((res) | ((pad) << 8) | ((cut) << 16))
#define CHROW(name, what, flags, cch, adx, qual, pack, calls, clip, box, setcp, rc, off, order, tag) \
    ROW(PROF_PM, name, what, BldCHSTE, ChkCHSTE, flags,cch,adx,qual,pack, calls,clip,box,setcp,rc, off,order, NULL, NULL, tag)


/* ======================================================================== */
/*  Layer 2 + 3: the semantic cases                                         */
/* ======================================================================== */

/* ---- data of the table -------------------------------------------------- */

static const ORDERSPEC s_nop1[]    = { OS(OCODE_GNOP1, f_none), OS_END };
static const ORDERSPEC s_gesd[]    = { OS(OCODE_GESD, f_none), OS_END };
static const ORDERSPEC s_comt[]    = { OS(OCODE_GCOMT, f_gcomt), OS_END };
static const ORDERSPEC s_comt0[]   = { OS(OCODE_GCOMT, f_none), OS_END };
static const ORDERSPEC s_gsgch[]   = { OS(OCODE_GSGCH, f_gsgch), OS_END };
static const ORDERSPEC s_gsmp[]    = { OS(OCODE_GSMP, f_zero), OS_END };
static const ORDERSPEC s_gbseg[]   = { OS(OCODE_GBSEG, f_gbseg), OS_END };
static const ORDERSPEC s_geprol[]  = { OS(OCODE_GEPROL, f_zero), OS_END };
static const ORDERSPEC s_gpop0[]   = { OS(OCODE_GPOP, f_zero), OS_END };
static const ORDERSPEC s_code06[]  = { OS(0x06, f_none), OS_END };
static const ORDERSPEC s_set_pop[] = { OS(OCODE_GSLT, f_three), OS(OCODE_GPOP, f_zero), OS_END };
static const ORDERSPEC s_gpscp[]   = { OS(OCODE_GPSCP, f_gscp), OS_END };
static const ORDERSPEC s_img_cfull[] = { OS(OCODE_GCBIMG, f_gcbimg), OS(OCODE_GIMD, f_gimd2),
                                         OS(OCODE_GIMD, f_gimd2), OS(OCODE_GIMD, f_gimd2),
                                         OS(OCODE_GIMD, f_gimd2), OS(OCODE_GEIMG, f_geimg), OS_END };
/* FULL GOCA path orders (pmord.h, PM dialect): well-formed operands */
static const ORDERSPEC s_gbpth[]  = { OS(OCODE_GBPTH, f_gbpth), OS_END };
static const ORDERSPEC s_gbpth0[] = { OS(OCODE_GBPTH, f_gbpth0), OS_END };
static const ORDERSPEC s_gepth[]  = { OS(OCODE_GEPTH, f_gepth), OS_END };
static const ORDERSPEC s_gfpth[]  = { OS(OCODE_GFPTH, f_gfpth), OS_END };
static const ORDERSPEC s_gfpth_w[] = { OS(OCODE_GFPTH, f_gfpth_w), OS_END };
static const ORDERSPEC s_gmpth[]  = { OS(OCODE_GMPTH, f_gmpth), OS_END };
static const ORDERSPEC s_gopth[]  = { OS(OCODE_GOPTH, f_gopth), OS_END };

static const POINTL aptl_cp[]  = { { CPX, CPY } };
static const POINTL aptl_p2[]  = { { 50, 60 } };
static const POINTL aptl_p02[] = { { 10, 20 }, { 50, 60 } };
static const FIELD  f_pt02[]   = { FC(10), FC(20), FC(50), FC(60), FEND };   /* two points, start at P0 */

/* ---- more row macros ---------------------------------------------------- */

/* Builds the stream of the ORDERDEF entry with the name of the case - the
   well-formed operands of the order, encoded in the format of the profile. */
static void BldOrder(STREAM *s, const GOCA_CTX *c, const CASE *pc)
{
    int i;

    for (i = 0; i < ORDER_COUNT; i++)
        if (strcmp(g_aOrder[i].pszName, pc->pszName) == 0) {
            PutOrderFields(s, c, g_aOrder[i].uchCode, g_aOrder[i].uchQual,
                           g_aOrder[i].pf ? g_aOrder[i].pf : f_none);
            return;
        }
}

/* GSIA: the primitive and the mask come from the order operands:
   [5] primitive, [6] mask */
static void ChkSIA(const GOCA_CTX *c, LONG rc, const CASE *pc)
{
    CheckOk(c, rc);
#ifdef GOCA_TEST_USE_MOCK
    ChkLogSetAttr((LONG)pc->lParams[5], (ULONG)pc->lParams[6], NOORD, 0, 1, "individual attribute");
#endif
    CheckCpUnchanged("current position unchanged");
#ifdef GOCA_TEST_USE_MOCK
    ChkNoDraw();
#endif
}

/* GPSIA: push and set one individual attribute: [5] primitive, [6] mask;
   the stream carries no GPOP, so the expected setattr writes are the push
   save and the set (n = 2) */
static void ChkSIAPP(const GOCA_CTX *c, LONG rc, const CASE *pc)
{
    CheckOk(c, rc);
#ifdef GOCA_TEST_USE_MOCK
    ChkCount(MK_GETATTR, 1, "GreGetAttributes for the push");
    ChkLogSetAttr((LONG)pc->lParams[5], (ULONG)pc->lParams[6], NOORD, 0, 2, "individual attribute after push");
#endif
}

/* arc by three points: exactly one partial-arc call; the centre and the
   angles are the handler's derivation, the row pins the DDI choice */
static void ChkArcOnce(const GOCA_CTX *c, LONG rc, const CASE *pc)
{
    (void)pc;
    CheckOk(c, rc);
    (void)c;
#ifdef GOCA_TEST_USE_MOCK
    ChkCount(MK_PARC, 1, "GrePartialArc for the three-point arc");
    ChkCount(MK_FULLARC, 0, "no full arc");
#endif
}

/* escape: one GreEscape with the order ident: [5] ident */
static void ChkEscape(const GOCA_CTX *c, LONG rc, const CASE *pc)
{
    ULONG i;
    int   n = 0;
    LONG  lId = -1;

    CheckOk(c, rc);
    (void)c;
#ifdef GOCA_TEST_USE_MOCK
    for (i = 0; i < g_mock.cCalls; i++)
        if (g_mock.aCall[i].kind == MK_ESCAPE) { n++; lId = g_mock.aCall[i].lValue; }
    check(n == 1, Fmt("GreEscape called %d time(s), expected 1", n));
    if (n == 1)
        check(lId == pc->lParams[5],
              Fmt("escape ident %d (expected %d)", lId, pc->lParams[5]));
#endif
}

/* sharp fillet: exactly one GrePolyFilletSharp */
static void ChkFillets(const GOCA_CTX *c, LONG rc, const CASE *pc)
{
    (void)pc;
    CheckOk(c, rc);
    (void)c;
#ifdef GOCA_TEST_USE_MOCK
    ChkCount(MK_FILLETS, 1, "GrePolyFilletSharp");
#endif
}

/* character string move at the CP: exactly one GreCharString */
static void ChkCharStr1(const GOCA_CTX *c, LONG rc, const CASE *pc)
{
    (void)pc;
    CheckOk(c, rc);
    (void)c;
#ifdef GOCA_TEST_USE_MOCK
    ChkCount(MK_CHARSTRING, 1, "GreCharString");
#endif
}

/* character string move at a given position: exactly one GreCharStringPos */
static void ChkCharStrPos1(const GOCA_CTX *c, LONG rc, const CASE *pc)
{
    (void)pc;
    CheckOk(c, rc);
    (void)c;
#ifdef GOCA_TEST_USE_MOCK
    ChkCount(MK_CHARSTRPOS, 1, "GreCharStringPos");
#endif
}

/* The order code is allocated by the dialect specification, so the parser
   must accept the well-formed order and consume it; EC-0001 (unallocated)
   is never correct for an allocated code.  This is the semantic case of
   every order whose handler is not written yet; it is upgraded to a real
   semantic case when the handler lands. */
static void ChkAllocated(const GOCA_CTX *c, LONG rc, const CASE *pc)
{
    (void)pc;
    CheckOk(c, rc);
}

#define NOOPROW(prof, name, what, seq, tag) \
    ROW(prof, name, what, BldSeq, ChkNoop, 0,0,0,0,0, GOCA_OK,0,0,0,0, 0,NOORD, seq, NULL, tag)
/* accepted attribute order: exactly one GreSetAttributes selecting the
   ShortTarget of the order code; the value itself is not compared here
   (angle and shear are POINTL bundle fields, the stroke width rides the
   bundle as well) */
static void ChkAttrSet(const GOCA_CTX *c, LONG rc, const CASE *pc)
{
    LONG  lPrim;
    ULONG flMask;

    CheckOk(c, rc);
    ShortTarget((UCHAR)pc->lParams[0], &lPrim, &flMask);
#ifdef GOCA_TEST_USE_MOCK
    ChkLogSetAttr(lPrim, flMask, NOORD, 0, 1, "attribute");
#endif
    CheckCpUnchanged("current position unchanged");
#ifdef GOCA_TEST_USE_MOCK
    ChkNoDraw();
#endif
}

/* push / set / GPOP without a value comparison (POINTL bundle fields) */
static void ChkAttrPPNV(const GOCA_CTX *c, LONG rc, const CASE *pc)
{
    LONG  lPrim;
    ULONG flMask;

    CheckOk(c, rc);
    check(c->uStackDepth == 0, Fmt("stack empty after GPOP (depth %u)", c->uStackDepth));
    ShortTarget((UCHAR)pc->lParams[0], &lPrim, &flMask);
#ifdef GOCA_TEST_USE_MOCK
    ChkLogSetAttr(lPrim, flMask, NOORD, 1, 3, "attribute restored by GPOP");
    ChkCount(MK_GETATTR, 1, "GreGetAttributes for the push");
    ChkNoDraw();
#endif
}

/* figure close: no operands, exactly one GreCloseFigure */
static void ChkFig(const GOCA_CTX *c, LONG rc, const CASE *pc)
{
    (void)pc;
    CheckOk(c, rc);
    CheckCpUnchanged("current position unchanged");
#ifdef GOCA_TEST_USE_MOCK
    ChkCount(MK_CLOSEFIG, 1, "GreCloseFigure");
#endif
}

/* accepted no-op allocated order with a real operand layout */
#define NAROW(prof, name, code, what, parg) \
    ROW(prof, name, what, BldF, ChkNoop, code,0,0,0,0, 0,0,0,0,0, 0,0, parg, NULL, NULL)
/* the same, with a defect tag */
#define NAROWX(prof, name, code, what, parg, tag) \
    ROW(prof, name, what, BldF, ChkNoop, code,0,0,0,0, 0,0,0,0,0, 0,0, parg, NULL, tag)
/* accepted figure-close order */
#define FROW(prof, name, code, what, parg) \
    ROW(prof, name, what, BldF, ChkFig, code,0,0,0,0, 0,0,0,0,0, 0,0, parg, NULL, NULL)
/* GSIA: [0] = OCODE_GSIA, [5] prim, [6] mask */
#define SIAROW(prof, name, what, parg, prim, mask, tag) \
    ROW(prof, name, what, BldF, ChkSIA, OCODE_GSIA,0,0,0,0, prim,mask,GOCA_OK,0,0, 0,0, parg, NULL, tag)
/* GPSIA: [0] = OCODE_GPSIA, [5] prim, [6] mask */
#define SIAPPROW(prof, name, what, parg, prim, mask, tag) \
    ROW(prof, name, what, BldF, ChkSIAPP, OCODE_GPSIA,0,0,0,0, prim,mask,GOCA_OK,0,0, 0,0, parg, NULL, tag)
/* three-point arc: [0] = order code */
#define ARC1ROW(prof, name, code, what, parg, tag) \
    ROW(prof, name, what, BldF, ChkArcOnce, code,0,0,0,0, 0,0,GOCA_OK,0,0, 0,0, parg, NULL, tag)
/* escape: [0] code, [1] qualifier, [5] ident */
#define ESCROW(prof, name, code, qual, what, parg, ident, tag) \
    ROW(prof, name, what, BldF, ChkEscape, code,qual,0,0,0, ident,0,GOCA_OK,0,0, 0,0, parg, NULL, tag)
/* sharp fillet: [0] = order code */
#define FLT1ROW(prof, name, code, what, parg, tag) \
    ROW(prof, name, what, BldF, ChkFillets, code,0,0,0,0, 0,0,GOCA_OK,0,0, 0,0, parg, NULL, tag)
/* attribute setter without a value comparison: [0] = order code */
#define ASETROW(prof, name, code, what, parg, tag) \
    ROW(prof, name, what, BldF, ChkAttrSet, code,0,0,0,0, 0,0,0,0,0, 0,0, parg, NULL, tag)
/* allocated-code acceptance of an order without a semantic case yet */
#define XROW(name, what) \
    ROW(ANYP, name, what, BldOrder, ChkAllocated, 0,0,0,0,0, GOCA_OK,0,0,0,0, 0,NOORD, NULL, NULL, XIMP)
/* FULL GOCA path order: [0] mock kind, [5] path id, [6] options (ChkPath);
   tag XIMP only for orders the parser does not handle yet (GMPTH) */
#define PTHROW(prof, name, what, seq, kind, id, opts, tag) \
    ROW(prof, name, what, BldSeq, ChkPath, kind,0,0,0,0, id,opts,GOCA_OK,0,0, 0,NOORD, seq, NULL, tag)
#define COLROW(prof, name, code, what, parg, value, image, tag) \
    ROW(prof, name, what, BldF, ChkColor4, code,0,0,0,0, value,GOCA_OK,image,0,0, 0,0, parg, NULL, tag)
#define ARCROW(prof, name, code, what, parg, p, q, r, s, tag) \
    ROW(prof, name, what, BldF, ChkArcParams, code,0,0,0,0, p,q,r,s,GOCA_OK, 0,0, parg, NULL, tag)
#define WIDROW(prof, name, what, parg, pad, cut, value, rc, tag) \
    ROW(prof, name, what, BldF, ChkWidth, OCODE_GSFLW,0,pad,cut,0, value,rc,0,0,0, 0,0, parg, NULL, tag)

static const CASE g_aCase[] = {

/* ---- orders without effect, and the stream ----------------------------- */
    NOOPROW(ANYP, "GNOP1",   "no-operation", s_nop1, NULL),
    NOOPROW(ANYP, "GNOP1",   "three no-operations", s_nop3, NULL),
    NOOPROW(ANYP, "GESD",    "end symbol definition", s_gesd, NULL),
    NOOPROW(ANYP, "GCOMT",   "comment", s_comt, NULL),
    NOOPROW(ANYP, "GCOMT",   "comment without data", s_comt0, NULL),
    NOOPROW(ANYP, "GSGCH",   "segment characteristics", s_gsgch, NULL),
    NOOPROW(ANYP, "GSMP",    "marker precision", s_gsmp, NULL),
    NOOPROW(ANYP, "GBSEG",   "segment marker", s_gbseg, NULL),
    NOOPROW(ANYP, "GEPROL",  "end prologue", s_geprol, NULL),
    NOOPROW(ANYP, "GPOP",    "pop from an empty stack", s_gpop0, NULL),

/* ---- FULL GOCA path orders (pmord.h, PM dialect): expected Gre mapping ----
   The parser returns EC-0001 today, so the rows carry XIMP until the
   handlers land.  GOPTH is emitted as X'D9' per pmord.h; the X'D4'
   alternative stays pending a real-OS/2 check (pmord.h warning). */
    PTHROW(PROF_PM, "GBPTH", "begin path: GreBeginPath with the path id", s_gbpth, MK_BEGINPATH, 1, 0, NULL),
    SEQROW(PROF_PM, "GBPTH", "path id 0 is rejected", s_gbpth0, GOCA_EC_PATH_ID_ZERO, 0, OCODE_GBPTH, NULL),
    PTHROW(PROF_PM, "GEPTH", "end path: GreEndPath with EA_DRAW", s_gepth, MK_ENDPATH, 1, EA_DRAW, NULL),
    PTHROW(PROF_PM, "GFPTH", "fill path alternate: GreFillPath FPATH_ALTERNATE", s_gfpth, MK_FILLPATH, 1, FPATH_ALTERNATE, NULL),
    PTHROW(PROF_PM, "GFPTH", "fill path winding: GreFillPath FPATH_WINDING", s_gfpth_w, MK_FILLPATH, 1, FPATH_WINDING, NULL),
    PTHROW(PROF_PM, "GMPTH", "modify path: GreModifyPath with the path id", s_gmpth, MK_MODIFYPATH, 1, 6, XIMP),
    PTHROW(PROF_PM, "GOPTH", "outline path: GreOutlinePath with the path id", s_gopth, MK_OUTLINEPATH, 1, 0, NULL),

/* ---- allocated-code acceptance of every order without a semantic case ----
   The dialect specs allocate these codes, so EC-0001 is a defect.  The rows
   are upgraded to real semantic cases as the handlers are written. */
    SIAROW(PROF_PM, "GSIA", "individual attribute: line color", f_gsia, PRIM_LINE, LBB_COLOR, XIMP),
    SIAROW(PROF_PM, "GSIA", "individual attribute: image color", f_gsia_img, PRIM_IMAGE, IBB_COLOR, XIMP),
    ASETROW(ANYP, "GSICOL", OCODE_GSICOL, "indexed image color", f_sicol, XIMP),
    ASETROW(PROF_PM, "GSSLW", OCODE_GSSLW, "stroke line width", f_gsslw, NULL),
    EROW(PROF_PM, "GSSLW", OCODE_GSSLW, 0, "stroke line width with invalid flags", f_gsslw_e, 0, 0, GOCA_EC_RESERVED_NOT_ZERO, 0, OCODE_GSSLW, NULL),
    ASETROW(PROF_PM, "GSCE", OCODE_GSCE, "character extra", f_gsce, XIMP),
    NAROW(ANYP, "GSPIK", OCODE_GSPIK, "pick identifier", f_gspik),
    EROW(ANYP, "GSPIK", OCODE_GSPIK, 0, "pick identifier with a wrong length", f_one, 0, 0, GOCA_EC_INVALID_LENGTH, 0, OCODE_GSPIK, NULL),
    NAROW(PROF_PM | PROF_GDDM, "GPSPIK", OCODE_GPSPIK, "push and set pick identifier", f_gspik),
    XROW("GSTM",     "model transform, allocated code (pmord.h)"),
    XROW("GPSTM",    "push and set model transform, allocated code (pmord.h)"),
    XROW("GSBCOL",   "background color, allocated code (pmord.h)"),
    XROW("GPSBCOL",  "push and set background color, allocated code (pmord.h)"),
    XROW("GSVW",     "viewing window, allocated code (pmord.h; GDDM GSVIEW X'27')"),
    XROW("GPSVW",    "push and set viewing window (pmord.h; GDDM GPVIEW X'67')"),
    XROW("GSTV",     "set viewing transform, allocated code (pmord.h)"),
    XROW("GSSB",     "set segment boundary, allocated code (pmord.h)"),
    ASETROW(ANYP, "GSCA", OCODE_GSCA, "character angle vector (10, 20)", f_gsca, NULL),
    EROW(ANYP, "GSCA", OCODE_GSCA, 0, "character angle with a truncated operand list", f_one, 0, 0, GOCA_EC_INVALID_LENGTH, 0, OCODE_GSCA, NULL),
    ASETROW(ANYP, "GSCH", OCODE_GSCH, "character shear vector (10, 20)", f_gsca, NULL),
    EROW(ANYP, "GSCH", OCODE_GSCH, 0, "character shear with a truncated operand list", f_one, 0, 0, GOCA_EC_INVALID_LENGTH, 0, OCODE_GSCH, NULL),
    XROW("GCALLS",   "call segment, allocated code (pmord.h; GDDM GSCALL X'07')"),
    ASETROW(PROF_PM, "GSCBE", OCODE_GSCBE, "character break extra", f_gsce, XIMP),
    PPROW(PROF_PM, "GPSCBE", OCODE_GPSCBE, OCODE_GSCBE,
          "character break extra pushed, set, restored by GPOP", ChkAttrPPNV,
          f_gsce, f_gsce, 0,GOCA_OK,0,0,0, 0,0, XIMP),
    NAROW(PROF_PM, "GEEL", OCODE_GEEL, "end element list", f_zero),
    EROW(PROF_PM, "GEEL", OCODE_GEEL, 0, "end element list with data", f_one, 0, 0, GOCA_EC_RESERVED_NOT_ZERO, 0, OCODE_GEEL, NULL),
    SIAPPROW(PROF_PM, "GPSIA", "individual attribute pushed and set: line color", f_gsia, PRIM_LINE, LBB_COLOR, XIMP),
    PPROW(PROF_PM, "GPSSLW", OCODE_GPSSLW, OCODE_GSSLW,
          "stroke line width pushed, set, restored by GPOP", ChkAttrPPNV,
          f_gsslw, f_gsslw, 0,GOCA_OK,0,0,0, 0,0, NULL),
    PPROW(PROF_PM, "GPSCE", OCODE_GPSCE, OCODE_GSCE,
          "character extra pushed, set, restored by GPOP", ChkAttrPPNV,
          f_gsce, f_gsce, 0,GOCA_OK,0,0,0, 0,0, XIMP),
    XROW("GPSMP",    "push and set marker precision, allocated code (pmord.h)"),
    FROW(PROF_PM, "GCFIG", OCODE_GCFIG, "figure close", f_zero),
    EROW(PROF_PM, "GCFIG", OCODE_GCFIG, 0, "figure close with data", f_one, 0, 0, GOCA_EC_RESERVED_NOT_ZERO, 0, OCODE_GCFIG, NULL),
    ARC1ROW(PROF_PM | PROF_GDDM, "GCARC", OCODE_GCARC, "arc at the current position: one arc call", f_gcarc, XIMP),
    NAROW(PROF_PM, "GBEL", OCODE_GBEL, "begin element list", f_gbel),
    EROW(PROF_PM, "GBEL", OCODE_GBEL, 0, "begin element list without an element type", f_one, 0, 0, GOCA_EC_INVALID_LENGTH, 0, OCODE_GBEL, NULL),
    NAROW(PROF_PM, "GLABL", OCODE_GLABL, "label", f_glbl),
    EROW(PROF_PM, "GLABL", OCODE_GLABL, 0, "label with a wrong length", f_one, 0, 0, GOCA_EC_INVALID_LENGTH, 0, OCODE_GLABL, NULL),
    ESCROW(PROF_PM, "GEESCP", OCODE_VLONG, OCODEQ_GEESCP, "extended escape with ident 1", f_geescp, 1, XIMP),
    ESCROW(PROF_PM, "GESCP", OCODE_GESCP, 0, "escape with ident 1", f_gescp, 1, XIMP),
    XROW("GBBLT",    "bit block transfer, allocated code (pmord.h)"),
    FLT1ROW(PROF_PM, "GSFLT", OCODE_GSFLT, "sharp fillet at a given position", f_gsflt, XIMP),
    FLT1ROW(PROF_PM, "GCSFLT", OCODE_GCSFLT, "sharp fillet at the current position", f_gcsflt, XIMP),
    PPROW(PROF_PM, "GPSICOL", OCODE_GPSICOL, OCODE_GSICOL,
          "image color pushed, set, restored by GPOP", ChkAttrPPNV,
          f_sicol, f_sicol, 0,GOCA_OK,0,0,0, 0,0, XIMP),
    ASETROW(PROF_PM, "GSBICOL", OCODE_GSBICOL, "indexed image background color", f_sicol, XIMP),
    PPROW(PROF_PM, "GPSBICOL", OCODE_GPSBICOL, OCODE_GSBICOL,
          "image background color pushed, set, restored by GPOP", ChkAttrPPNV,
          f_sicol, f_sicol, 0,GOCA_OK,0,0,0, 0,0, XIMP),
    ROW(PROF_PM, "GCCHSTM", "character string move at the CP draws one string", BldF, ChkCharStr1, OCODE_GCCHSTM,0,0,0,0, 0,0,GOCA_OK,0,0, 0,0, f_str3, NULL, XIMP),
    ROW(PROF_PM, "GCHSTM", "character string move at a given position draws one string", BldF, ChkCharStrPos1, OCODE_GCHSTM,0,0,0,0, 0,0,GOCA_OK,0,0, 0,0, f_gchstm, NULL, XIMP),
    XROW("GSCPTH",   "set clip path, allocated code (pmord.h)"),
    ROW(PROF_PM, "GTCHSPA", "tabbed character string: one GreCharStringPos with adx", BldF, ChkCharStrPos1, OCODE_VLONG, OCODEQ_GTCHSPA,0,0,0, 0,0,GOCA_OK,0,0, 0,0, f_gtchspa, NULL, XIMP),
    ARC1ROW(PROF_PM | PROF_GDDM, "GARC", OCODE_GARC, "arc at a given position: one arc call", f_garc, XIMP),
    PPROW(ANYP, "GPSCA", OCODE_GPSCA, OCODE_GSCA,
          "character angle pushed, set, restored by GPOP", ChkAttrPPNV,
          f_gsca, f_gsca, 0,GOCA_OK,0,0,0, 0,0, NULL),
    PPROW(ANYP, "GPSCH", OCODE_GPSCH, OCODE_GSCH,
          "character shear pushed, set, restored by GPOP", ChkAttrPPNV,
          f_gsca, f_gsca, 0,GOCA_OK,0,0,0, 0,0, NULL),
    XROW("GSCLT",    "custom line type, allocated code (AFPC-0008-03 p. 144)"),
    NAROWX(PROF_AFP, "GECP", 0x5E, "end custom pattern without GBCP is ignored", f_gecp, XIMP),
    XROW("GSPCOL",   "process color RGB, allocated code (AFPC p. 161)"),
    XROW("GBCP",     "begin custom pattern, allocated code (AFPC p. 84)"),
    XROW("GDPT",     "delete pattern, allocated code (AFPC p. 99)"),
    XROW("GLGD",     "linear gradient, allocated code (AFPC p. 112)"),
    XROW("GRGD",     "radial gradient, allocated code (AFPC p. 122)"),
    XROW("GPSC",     "process specific control, allocated code (GDDM Table 20 X'02')"),
    XROW("GSTA",     "text alignment, allocated code (GDDM Table 20 X'10')"),
    XROW("GSCBS",    "character box spacing, allocated code (GDDM Table 20 X'36')"),
    XROW("GSMSC",    "marker scale, allocated code (GDDM Table 20 X'41')"),
    XROW("GPSTA",    "push and set text alignment, allocated code (GDDM Table 20 X'50')"),
    XROW("GSSPOS",   "segment position, allocated code (GDDM Table 20 X'53')"),
    XROW("GESEG",    "segment end, allocated code (GDDM Table 20 X'71')"),
    XROW("GISAT",    "segment attribute, allocated code (GDDM Table 20 X'72')"),
    XROW("GMSAT",    "segment attribute modify, allocated code (GDDM Table 20 X'73')"),
    XROW("GPSCBS",   "push and set character box spacing, allocated code (GDDM Table 20 X'76')"),
    EROW(ANYP, "GESEG", 0x71, 0, "reserved operand X'01' (GDDM: no data)",
         f_one, 0, 0, GOCA_EC_RESERVED_NOT_ZERO, 0, 0x71, NULL),
    NOOPROW(ANYP, "STREAM",  "empty stream", s_empty, NULL),
    EROW(ANYP, "GEPROL/AFP", OCODE_GEPROL, 0, "end prologue in the data part of a segment",
         f_zero, 0, 0, GOCA_EC_END_PROLOG_OUTSIDE, 0, OCODE_GEPROL, "geprol-outside-prolog"),
    EROW(ANYP, "GPOP", OCODE_GPOP, 0, "reserved operand X'01'",
         f_gpop1, 0, 0, GOCA_EC_RESERVED_NOT_ZERO, 0, OCODE_GPOP, NULL),
    ROW(ANYP, "GPOP", "pop from an empty stack after a plain set order", BldSeq, ChkAttr1,
        OCODE_GSLT,0,0,0,0, 3,GOCA_OK,0,0,0, 0,0, s_set_pop, NULL, NULL),

    ROW(ANYP, "STREAM", "GNOP1, comment, GSCP and GPOP on an empty stack", BldSeq, ChkCp,
        0,0,0,0,0, 10,20,GOCA_OK,-1,0, 0,0, s_mixed, NULL, NULL),
    SEQROW(ANYP, "STREAM", "unallocated order code X'06' after GNOP1", s_unalloc,
           GOCA_EC_UNALLOCATED_ORDER, 1, 0x06, NULL),
    SEQROW(ANYP, "STREAM", "unallocated order code X'06' at the start", s_code06,
           GOCA_EC_UNALLOCATED_ORDER, 0, 0x06, NULL),
    SEQROW(ANYP, "STREAM", "extended order with the unallocated qualifier X'00'", s_vl00,
           GOCA_EC_UNALLOCATED_ORDER, 0, OCODE_VLONG, NULL),

/* ---- two-byte attribute orders ----------------------------------------- */
    ATTRROW(ANYP, "GSLT", OCODE_GSLT, "line type 3", f_three, 3, NULL),
    ATTRROW(ANYP, "GSLT", OCODE_GSLT, "line type X'00' is the drawing default", f_zero, DEFV, NULL),
    ATTRROW(ANYP, "GSLE", OCODE_GSLE, "line end 1", f_one, 1, NULL),
    ATTRROW(ANYP, "GSLE", OCODE_GSLE, "line end X'00' is the drawing default", f_zero, DEFV, NULL),
    ATTRROW(ANYP, "GSLJ", OCODE_GSLJ, "line join 1", f_one, 1, NULL),
    ATTRROW(ANYP, "GSLJ", OCODE_GSLJ, "line join X'00' is the drawing default", f_zero, DEFV, NULL),
    ATTRROW(ANYP, "GSCD", OCODE_GSCD, "character direction 1", f_one, 1, NULL),
    ATTRROW(ANYP, "GSCD", OCODE_GSCD, "character direction X'00' is the drawing default", f_zero, DEFV, NULL),
    ATTRROW(ANYP, "GSMS", OCODE_GSMS, "marker set 2", f_two, 2, NULL),
    /* AFPC p. 154: X'00' is the value "default marker set"; the parser
       treats it as the drawing default (flDefs) instead: known deviation */
    ATTRROW(ANYP, "GSMS", OCODE_GSMS, "marker set X'00' is a value", f_zero, 0, "attr-zero-value"),
    ATTRROW(ANYP, "GSMT", OCODE_GSMT, "marker symbol 5", f_five, 5, NULL),
    ATTRROW(ANYP, "GSMT", OCODE_GSMT, "marker symbol X'00' is the drawing default", f_zero, DEFV, NULL),
    ATTRROW(ANYP, "GSPS", OCODE_GSPS, "pattern set 1", f_one, 1, NULL),
    /* AFPC p. 158: X'00' is the value "default pattern set"; the parser
       treats it as the drawing default (flDefs) instead: known deviation */
    ATTRROW(ANYP, "GSPS", OCODE_GSPS, "pattern set X'00' is a value", f_zero, 0, "attr-zero-value"),
    ATTRROW(ANYP, "GSPT", OCODE_GSPT, "pattern symbol 2", f_two, 2, NULL),
    ATTRROW(ANYP, "GSPT", OCODE_GSPT, "pattern symbol X'00' is the drawing default", f_zero, DEFV, NULL),
    ATTRROW(ANYP, "GSCS", OCODE_GSCS, "character set 1", f_one, 1, NULL),
    ATTRROW(ANYP, "GSCS", OCODE_GSCS, "character set X'00' is the drawing default", f_zero, DEFV, NULL),
    ATTRROW(ANYP, "GSCR", OCODE_GSCR, "character precision 1", f_one, 1, NULL),
    ATTRROW(ANYP, "GSCR", OCODE_GSCR, "character precision X'13': only the low nibble is used", f_f13, 3, NULL),
    ATTRROW(ANYP, "GSLW", OCODE_GSLW, "line width 3", f_three, 0x00030000L, NULL),
    ATTRROW(ANYP, "GSLW", OCODE_GSLW, "line width X'FF'", f_ff, 0x00FF0000L, NULL),
    ATTRROW(ANYP, "GSLW", OCODE_GSLW, "line width X'00' is the drawing default", f_zero, DEFV, NULL),

/* ---- push, set, GPOP --------------------------------------------------- */
    PPROW(ANYP, "GPSLT", OCODE_GPSLT, OCODE_GSLT, "line type restored by GPOP", ChkAttrPP,
          f_three, f_five, DEFV,GOCA_OK,0,0,0, 0,0, NULL),
    PPROW(ANYP, "GPSLW", OCODE_GPSLW, OCODE_GSLW, "line width restored by GPOP", ChkAttrPP,
          f_three, f_five, DEFV,GOCA_OK,0,0,0, 0,0, NULL),
    PPROW(ANYP, "GPSLE", OCODE_GPSLE, OCODE_GSLE, "line end restored by GPOP", ChkAttrPP,
          f_one, f_five, DEFV,GOCA_OK,0,0,0, 0,0, NULL),
    PPROW(ANYP, "GPSLJ", OCODE_GPSLJ, OCODE_GSLJ, "line join restored by GPOP", ChkAttrPP,
          f_one, f_five, DEFV,GOCA_OK,0,0,0, 0,0, NULL),
    PPROW(ANYP, "GPSMS", OCODE_GPSMS, OCODE_GSMS, "marker set restored by GPOP", ChkAttrPP,
          f_two, f_five, DEFV,GOCA_OK,0,0,0, 0,0, NULL),
    PPROW(ANYP, "GPSMT", OCODE_GPSMT, OCODE_GSMT, "marker symbol restored by GPOP", ChkAttrPP,
          f_five, f_two, DEFV,GOCA_OK,0,0,0, 0,0, NULL),
    PPROW(ANYP, "GPSPS", OCODE_GPSPS, OCODE_GSPS, "pattern set restored by GPOP", ChkAttrPP,
          f_one, f_five, DEFV,GOCA_OK,0,0,0, 0,0, NULL),
    PPROW(ANYP, "GPSPT", OCODE_GPSPT, OCODE_GSPT, "pattern symbol restored by GPOP", ChkAttrPP,
          f_two, f_five, DEFV,GOCA_OK,0,0,0, 0,0, NULL),
    PPROW(ANYP, "GPSCS", OCODE_GPSCS, OCODE_GSCS, "character set restored by GPOP", ChkAttrPP,
          f_one, f_five, DEFV,GOCA_OK,0,0,0, 0,0, NULL),
    PPROW(ANYP, "GPSCR", OCODE_GPSCR, OCODE_GSCR, "character precision restored by GPOP", ChkAttrPP,
          f_f13, f_five, DEFV,GOCA_OK,0,0,0, 0,0, NULL),
    PPROW(ANYP, "GPSCD", OCODE_GPSCD, OCODE_GSCD, "character direction restored by GPOP", ChkAttrPP,
          f_one, f_five, DEFV,GOCA_OK,0,0,0, 0,0, NULL),

/* ---- colour and mix shorthand orders: five attributes ------------------ */
    COLROW(ANYP, "GSCOL",  OCODE_GSCOL,  "colour 7", f_seven, 7, 0, NULL),
    COLROW(ANYP, "GSCOL",  OCODE_GSCOL,  "colour 7 sets the image colour as well", f_seven, 7, 1, "shorthand-image-bundle"),
    COLROW(ANYP, "GSMX",   OCODE_GSMX,   "mix 2", f_two, 2, 0, NULL),
    COLROW(ANYP, "GSBMX",  OCODE_GSBMX,  "background mix 5", f_five, 5, 1, NULL),
    COLROW(ANYP, "GSECOL", OCODE_GSECOL, "colour X'0007' (white)", f_secol7, 7, 0, NULL),
    COLROW(ANYP, "GSECOL", OCODE_GSECOL, "colour X'FF07' (presentation-process default) mapped to 7", f_secol, 7, 0, NULL),
    COLROW(ANYP, "GSECOL", OCODE_GSECOL, "colour X'0008' (black)", f_secol8, 8, 0, NULL),
    COLROW(ANYP, "GSECOL", OCODE_GSECOL, "colour X'FF08' (colour of medium) mapped to 8", f_secolB, 8, 0, NULL),
    COLROW(ANYP, "GSECOL", OCODE_GSECOL, "colour X'1234' outside the table is passed on unchanged", f_secolX, 0x1234, 0, NULL),
    COLROW(ANYP, "GSECOL", OCODE_GSECOL, "colour 7 sets the image colour as well", f_secol7, 7, 1, "shorthand-image-bundle"),
    COLROW(ANYP, "GSCOL",  OCODE_GSCOL,  "colour X'00' is the drawing default", f_zero, DEFV, 0, "attr-zero-default"),
    COLROW(ANYP, "GSECOL", OCODE_GSECOL, "colour X'0000' is the drawing default", f_secol0, DEFV, 0, "attr-zero-default"),
    COLROW(ANYP, "GSECOL", OCODE_GSECOL, "colour X'FF00' is the drawing default", f_secolD, DEFV, 0, "attr-zero-default"),
    EROW(ANYP, "GSECOL", OCODE_GSECOL, 0, "LENGTH 1", f_one, 0, 0, GOCA_EC_INVALID_LENGTH, 0, OCODE_GSECOL, NULL),
    EROW(ANYP, "GSECOL", OCODE_GSECOL, 0, "LENGTH 3", f_secol3, 0, 0, GOCA_EC_INVALID_LENGTH, 0, OCODE_GSECOL, NULL ),
    PPROW(ANYP, "GPSCOL",  OCODE_GPSCOL,  OCODE_GSCOL,  "colour restored by GPOP", ChkColor4, f_seven, f_five, DEFV,GOCA_OK,0,0,0, 0,0, NULL),
    PPROW(ANYP, "GPSECOL", OCODE_GPSECOL, OCODE_GSECOL, "colour restored by GPOP", ChkColor4, f_secol7, f_secol8, DEFV,GOCA_OK,0,0,0, 0,0, NULL),
    PPROW(ANYP, "GPSMX",   OCODE_GPSMX,   OCODE_GSMX,   "mix restored by GPOP", ChkColor4, f_two, f_five, DEFV,GOCA_OK,0,0,0, 0,0, NULL),
    PPROW(ANYP, "GPSBMX",  OCODE_GPSBMX,  OCODE_GSBMX,  "background mix restored by GPOP", ChkColor4, f_three, f_five, DEFV,GOCA_OK,1,0,0, 0,0, NULL),

/* ---- arc parameters, line width ---------------------------------------- */
    ARCROW(ANYP, "GSAP", OCODE_GSAP, "arc parameters (11,22,33,44)", f_gsap, 11,22,33,44, NULL),
    EROW(ANYP, "GSAP", OCODE_GSAP, 0, "one byte short", f_gsap, 0, 1, GOCA_EC_INVALID_LENGTH, 0, OCODE_GSAP, NULL),
    EROW(ANYP, "GSAP", OCODE_GSAP, 0, "one byte too long", f_gsap, 1, 0, GOCA_EC_INVALID_LENGTH, 0, OCODE_GSAP, NULL ),
    /* GPOP restores what GreGetArcParameters read at the push: the drawing
       default of the arc parameters, which in AFP environments is
       P=Q=1, R=S=0 (AFPC GOCA Reference p.124). */
    PPROW(ANYP, "GPSAP", OCODE_GPSAP, OCODE_GSAP, "arc parameters restored by GPOP", ChkArcParams,
          f_gsap2, f_gsap, 1,1,0,0,GOCA_OK, 0,0, NULL),

    WIDROW(ANYP, "GSFLW", "width 1.5", f_gsflw, 0, 0, 0x00018000L, GOCA_OK, NULL),
    WIDROW(ANYP, "GSFLW", "width X'0000' is the drawing default", f_gsflw0, 0, 0, DEFV, GOCA_OK, NULL),
    EROW(ANYP, "GSFLW", OCODE_GSFLW, 0, "LENGTH 1", f_one, 0, 0, GOCA_EC_INVALID_LENGTH, 0, OCODE_GSFLW, NULL),
    EROW(ANYP, "GSFLW", OCODE_GSFLW, 0, "LENGTH 3", f_gsflw3, 0, 0, GOCA_EC_INVALID_LENGTH, 0, OCODE_GSFLW, NULL ),
    PPROW(ANYP, "GPSFLW", OCODE_GPSFLW, OCODE_GSFLW, "line width restored by GPOP", ChkWidth,
          f_gsflw, f_gsflw2, DEFV,GOCA_OK,0,0,0, 0,0, NULL),

/* ---- character cell ---------------------------------------------------- */
    CELLROW(PROF_NOTBYTE, "GSCC", OCODE_GSCC, "cell 10 x 12 with fractions", 10, 12, 1, 0x80, 0, 0,
            GOCA_OK, 0x000A8000L, 0x000C4000L, NULL),
    CELLROW(PROF_NOTBYTE, "GSCC", OCODE_GSCC, "cell 10 x 12", 10, 12, 0, 0x80, 0, 0,
            GOCA_OK, 0x000A0000L, 0x000C0000L, NULL),
    CELLROW(PROF_GDDMBYTE, "GSCC", OCODE_GSCC, "cell 10 x 12: the flags pair is taken for fractions", 10, 12, 0, 0x80, 0, 0,
            GOCA_OK, 0x000A0000L, 0x000C0000L, "gscc-byte-fractions"),
    CELLROW(ANYP, "GSCC", OCODE_GSCC, "cell 10 x 12 without the flags pair", 10, 12, 0, -1, 0, 0,
            GOCA_OK, 0x000A0000L, 0x000C0000L, NULL),
    CELLROW(ANYP, "GSCC", OCODE_GSCC, "cell 0 x 0 is the drawing default", 0, 0, 0, -1, 0, 0,
            GOCA_OK, -2, -2, NULL),
    CELLROW(PROF_NOTBYTE, "GSCC", OCODE_GSCC, "cell 0 x 0 with setzero is 0 x 0", 0, 0, 0, 0x80, 0, 0,
            GOCA_OK, 0, 0, NULL),
    CELLROW(PROF_NOTBYTE, "GSCC", OCODE_GSCC, "flag X'40' is reserved", 10, 12, 0, 0x40, 0, 0,
            GOCA_EC_RESERVED_NOT_ZERO, 0, 0, NULL),
    CELLROW(PROF_NOTBYTE, "GSCC", OCODE_GSCC, "reserved byte X'01'", 10, 12, 0, 0x80, 1, 0,
            GOCA_EC_RESERVED_NOT_ZERO, 0, 0, NULL),
    CELLROW(ANYP, "GSCC", OCODE_GSCC, "spare byte", 10, 12, 0, -1, 0, 1,
            GOCA_EC_INVALID_LENGTH, 0, 0, NULL),
    EROW(ANYP, "GSCC", OCODE_GSCC, 0, "LENGTH 1", f_one, 0, 0, GOCA_EC_INVALID_LENGTH, 0, OCODE_GSCC, NULL),
    PPROW(ANYP, "GPSCC", OCODE_GPSCC, OCODE_GSCC, "cell restored by GPOP", ChkCell,
          f_gscc3, f_gscc, -2,-2,GOCA_OK,0,0, 0,0, NULL),

/* ---- marker cell ------------------------------------------------------- */
    CELLROW(ANYP, "GSMC", OCODE_GSMC, "cell 10 x 12", 10, 12, 0, 0x80, 0, 0,
            GOCA_OK, 0x000A0000L, 0x000C0000L, NULL),
    CELLROW(ANYP, "GSMC", OCODE_GSMC, "cell 10 x 12 without the flags pair", 10, 12, 0, -1, 0, 0,
            GOCA_OK, 0x000A0000L, 0x000C0000L, NULL),
    CELLROW(ANYP, "GSMC", OCODE_GSMC, "cell 0 x 0 is the drawing default", 0, 0, 0, -1, 0, 0,
            GOCA_OK, -2, -2, NULL),
    CELLROW(ANYP, "GSMC", OCODE_GSMC, "cell 0 x 0 with setzero is 0 x 0", 0, 0, 0, 0x80, 0, 0,
            GOCA_OK, 0, 0, NULL),
    CELLROW(ANYP, "GSMC", OCODE_GSMC, "flag X'40' is reserved", 10, 12, 0, 0x40, 0, 0,
            GOCA_EC_RESERVED_NOT_ZERO, 0, 0, NULL),
    CELLROW(ANYP, "GSMC", OCODE_GSMC, "reserved byte X'01'", 10, 12, 0, 0x80, 1, 0,
            GOCA_EC_RESERVED_NOT_ZERO, 0, 0, NULL),
    CELLROW(ANYP, "GSMC", OCODE_GSMC, "spare byte", 10, 12, 0, -1, 0, 1,
            GOCA_EC_INVALID_LENGTH, 0, 0, NULL),
    EROW(ANYP, "GSMC", OCODE_GSMC, 0, "LENGTH 1", f_one, 0, 0, GOCA_EC_INVALID_LENGTH, 0, OCODE_GSMC, NULL),
    PPROW(ANYP, "GPSMC", OCODE_GPSMC, OCODE_GSMC, "cell restored by GPOP", ChkCell,
          f_gsmc, f_gsmc, -2,-2,GOCA_OK,0,0, 0,0, NULL),

/* ---- pattern reference point ------------------------------------------- */
    REFROW(ANYP, "GSPRP", OCODE_GSPRP, 10, 20, 0x00, 0, 0, 0, GOCA_OK, 10, 20, NULL),
    REFROW(ANYP, "GSPRP", OCODE_GSPRP, 10, 20, GSPRP_DEFAULT, 0, 0, 0, GOCA_OK, 0, 0, NULL),
    REFROW(ANYP, "GSPRP", OCODE_GSPRP, 10, 20, 0x40, 0, 0, 0, GOCA_EC_RESERVED_NOT_ZERO, 0, 0, NULL),
    REFROW(ANYP, "GSPRP", OCODE_GSPRP, 10, 20, 0x00, 1, 0, 0, GOCA_EC_RESERVED_NOT_ZERO, 0, 0, NULL),
    REFROW(ANYP, "GSPRP", OCODE_GSPRP, 10, 20, 0x00, 0, 0, 1, GOCA_EC_INVALID_LENGTH, 0, 0, NULL),
    REFROW(ANYP, "GSPRP", OCODE_GSPRP, 10, 20, 0x00, 0, 1, 0, GOCA_EC_INVALID_LENGTH, 0, 0, NULL ),
    PPROW(ANYP, "GPSPRP", OCODE_GPSPRP, OCODE_GSPRP, "reference point restored by GPOP", ChkRefPt,
          f_gsprp, f_gsprp2, 0,0,GOCA_OK,0,0, 0,0, NULL),

/* ---- current position -------------------------------------------------- */
    PTROW(ANYP, "GSCP", OCODE_GSCP, 10, 20, 0, 0, ChkCp, 10, 20, GOCA_OK, 1, 0, 0, 0, NULL),
    PTROW(ANYP, "GSCP", OCODE_GSCP, -2, -3, 0, 0, ChkCp, -2, -3, GOCA_OK, 1, 0, 0, 0, NULL),
    PTROW(PROF_LONGLE, "GSCP", OCODE_GSCP, 70000, 3, 0, 0, ChkCp, 70000, 3, GOCA_OK, 1, 0, 0, 0, NULL),
    PTROW(ANYP, "GSCP", OCODE_GSCP, 10, 20, 1, 1, ChkCp, 0, 0, GOCA_EC_INVALID_LENGTH, 0, 0, 1, OCODE_GSCP, NULL),
    ROW(ANYP, "GPSCP", "push, set another position, pop restores the position before the push", BldSeq, ChkCp,
        0,0,0,0,0, CPX, CPY, GOCA_OK, -1, 0, 0, 0, s_ppscp, NULL, NULL),
    ROW(ANYP, "GPSCP", "push and set", BldSeq, ChkCp,
        0,0,0,0,0, 10, 20, GOCA_OK, 1, 0, 0, 0, s_gpscp, NULL, NULL),
    PTROW(ANYP, "GPSCP", OCODE_GPSCP, 10, 20, 1, 0, ChkStack, GOCA_EC_INVALID_LENGTH, 0,0,0,0,
          0, OCODE_GPSCP, "push-before-validate"),

/* ---- lines, markers, splines, fillets ---------------------------------- */
    POLYROW(ANYP, "GLINE", OCODE_GLINE, "three points", f_pts3, 0, 0, 2, aptl_p12, 1, 0, NULL),
    POLYROW(ANYP, "GLINE", OCODE_GLINE, "start point only", f_pt1, 0, 0, 0, NULL, 1, 2, NULL),
    EROW(ANYP, "GLINE", OCODE_GLINE, 0, "no points", f_none, 0, 0, GOCA_EC_INVALID_LENGTH, 0, OCODE_GLINE, NULL),
    EROW(ANYP, "GLINE", OCODE_GLINE, 0, "length not a multiple of the point size", f_pts3, 1, 0,
         GOCA_EC_INVALID_LENGTH, 0, OCODE_GLINE, NULL),
    POLYROW(ANYP, "GCLINE", OCODE_GCLINE, "three points", f_pts3, 0, 0, 3, aptl_p012, 0, 0, NULL),
    POLYROW(ANYP, "GCLINE", OCODE_GCLINE, "no points", f_none, 0, 0, 0, NULL, 0, 1, NULL),
    EROW(ANYP, "GCLINE", OCODE_GCLINE, 0, "length not a multiple of the point size", f_pts3, 1, 0,
         GOCA_EC_INVALID_LENGTH, 0, OCODE_GCLINE, NULL),

    /* GMRK draws a marker at every operand point; the current position ends
       at the last one (AFPC p. 116).  The parser moves the CP to the first
       point instead of drawing it and passes count n+1 for n array points:
       known parser defect, tagged. */
    POLYROW(ANYP, "GMRK", OCODE_GMRK, "three points: a marker at every point", f_pts3, 0, 1, 3, aptl_p012, 0, 0, "marker-cp-first"),
    POLYROW(ANYP, "GMRK", OCODE_GMRK, "one point: one marker", f_pt1, 0, 1, 1, aptl_p0, 0, 0, "marker-cp-first"),
    EROW(ANYP, "GMRK", OCODE_GMRK, 0, "no points", f_none, 0, 0, GOCA_EC_INVALID_LENGTH, 0, OCODE_GMRK, NULL),
    EROW(ANYP, "GMRK", OCODE_GMRK, 0, "length not a multiple of the point size", f_pts3, 1, 0,
         GOCA_EC_INVALID_LENGTH, 0, OCODE_GMRK, NULL),
    /* GCMRK draws a marker at the current position first, then at every
       operand point (AFPC p. 116): the CP must be prepended to the array. */
    POLYROW(ANYP, "GCMRK", OCODE_GCMRK, "three points: a marker at the current position and one at every point", f_pts3, 0, 1, 4, aptl_cp012, 0, 0, "marker-cp-first"),
    POLYROW(ANYP, "GCMRK", OCODE_GCMRK, "no points: a marker at the current position", f_none, 0, 1, 1, aptl_cp, 0, 1, "gcmrk-no-points"),

    /* GrePolySpline starts at the current position; the array holds the
       groups of three (two control points, end point) without the CP. */
    POLYROW(ANYP, "GBEZ", OCODE_GBEZ, "four points", f_pts4, 0, 2, 3, aptl_p123, 1, 0, NULL),
    POLYROW(ANYP, "GBEZ", OCODE_GBEZ, "one point moves the current position", f_pt1, 0, 2, 0, NULL, 1, 2, NULL),
    EROW(ANYP, "GBEZ", OCODE_GBEZ, 0, "two points: 3m+1 points are required", f_pt2, 0, 0, GOCA_EC_INVALID_LENGTH, 0, OCODE_GBEZ, "gbez-point-count"),
    EROW(ANYP, "GBEZ", OCODE_GBEZ, 0, "no points", f_none, 0, 0, GOCA_EC_INVALID_LENGTH, 0, OCODE_GBEZ, NULL),
    POLYROW(ANYP, "GCBEZ", OCODE_GCBEZ, "three points", f_pts3, 0, 2, 3, aptl_p012, 0, 0, NULL),
    POLYROW(ANYP, "GCBEZ", OCODE_GCBEZ, "no points: no-operation", f_none, 0, 2, 0, NULL, 0, 1, NULL),
    EROW(ANYP, "GCBEZ", OCODE_GCBEZ, 0, "one point", f_pt1, 0, 0, GOCA_EC_INVALID_LENGTH, 0, OCODE_GCBEZ, NULL ),
    EROW(ANYP, "GCBEZ", OCODE_GCBEZ, 0, "two points: 3m+1 points are required", f_pt2, 0, 0, GOCA_EC_INVALID_LENGTH, 0, OCODE_GCBEZ, NULL ),

    /* GrePolyFillet starts at the current position; the array holds the
       following points (PM Reference).  A fillet with one operand point is
       the straight line CP - point, not a No-Op; only a zero-length GCFLT
       is a No-Op (AFPC p. 106). */
    POLYROW(ANYP, "GFLT", OCODE_GFLT, "two points: a straight line", f_pt02, 0, 3, 1, aptl_p2, 1, 0, NULL),
    POLYROW(ANYP, "GFLT", OCODE_GFLT, "three points", f_pts3, 0, 3, 2, aptl_p12, 1, 0, NULL),
    POLYROW(ANYP, "GFLT", OCODE_GFLT, "one point moves the current position", f_pt1, 0, 3, 0, NULL, 2, 2, NULL ),
    EROW(ANYP, "GFLT", OCODE_GFLT, 0, "no points", f_none, 0, 0, GOCA_EC_INVALID_LENGTH, 0, OCODE_GFLT, NULL),
    POLYROW(ANYP, "GCFLT", OCODE_GCFLT, "three points", f_pts3, 0, 3, 3, aptl_p012, 0, 0, NULL),
    POLYROW(ANYP, "GCFLT", OCODE_GCFLT, "one point: a straight line from the current position", f_pt1, 0, 3, 1, aptl_p0, 0, 0, NULL),
    POLYROW(ANYP, "GCFLT", OCODE_GCFLT, "no points: no-operation", f_none, 0, 3, 0, NULL, 0, 1, NULL),

/* ---- relative lines ---------------------------------------------------- */
/* GrePolyLine starts at the current position; the array holds the resolved
   absolute points (PM Reference).  A GRLINE with only a start point moves
   the current position (AFPC p. 128). */
    RELROW(ANYP, "GCRLINE", OCODE_GCRLINE, 0, 0, 2, al_rel2, 2, aptl_crl2e, 0, 0, NULL),
    RELROW(ANYP, "GCRLINE", OCODE_GCRLINE, 0, 0, 0, al_rel1, 0, NULL, 0, 1, NULL ),
    EROW(ANYP, "GCRLINE", OCODE_GCRLINE, 0, "one byte", f_five, 0, 0, GOCA_EC_INVALID_LENGTH, 0, OCODE_GCRLINE, NULL),
    RELROW(ANYP, "GRLINE", OCODE_GRLINE, 10, 20, 2, al_rel2, 2, aptl_rl2e, 1, 0, NULL),
    RELROW(ANYP, "GRLINE", OCODE_GRLINE, 10, 20, 0, al_rel1, 0, NULL, 1, 2, NULL ),
    RELROW(PROF_LONGLE, "GRLINE", OCODE_GRLINE, 70000, 3, 1, al_rel1, 1, aptl_big, 0, 0, "grline-16bit"),
    /* the parser calls GreSetCurrentPosition before the odd-length check:
       in the byte profile the side effect precedes the rejection */
    /* the parser calls GreSetCurrentPosition before the odd-length check:
       in the byte profile the side effect precedes the rejection */
    EROW(PROF_ALL ^ PROF_GDDMBYTE, "GRLINE", OCODE_GRLINE, 0, "odd length",
         f_rel, 1, 0, GOCA_EC_INVALID_LENGTH, 0, OCODE_GRLINE, NULL),
    EROW(PROF_GDDMBYTE, "GRLINE", OCODE_GRLINE, 0, "odd length", f_rel, 1, 0,
         GOCA_EC_INVALID_LENGTH, 0, OCODE_GRLINE, "validate-before-setcp"),

/* ---- character strings: current position per AFPC-0008-03 p.92 ----
   GCHST changes the current position to (XPOS,YPOS), GCCHST leaves it
   unchanged; the same in every dialect.  An empty GCHST only moves the
   current position, an empty GCCHST is a No-Op. */
    STRROW(ANYP, "GCHST", OCODE_GCHST, 10, 20, 3, 0, 10, 20, 2, 3, NULL ),
    STRROW(ANYP, "GCCHST", OCODE_GCCHST, 0, 0, 3, 0, CPX, CPY, 1, 3, NULL ),
    STRROW(ANYP, "GCCHST", OCODE_GCCHST, 0, 0, 0, 0, CPX, CPY, 1, 0, NULL),
    STRROW(ANYP, "GCHST", OCODE_GCHST, 10, 20, 0, 0, 10, 20, 2, -1, NULL ),
    EROW(PROF_LONGLE, "GCHST", OCODE_GCHST, 0, "shorter than a point", f_str3, 0, 1, GOCA_EC_INVALID_LENGTH, 0, OCODE_GCHST, NULL),

/* ---- boxes ------------------------------------------------------------- */
    BOXROW(ANYP, "GBOX", OCODE_GBOX, "boundary", f_gbox_b, 0, 0, 1, 5, 5, 0, NULL ),
    BOXROW(ANYP, "GBOX", OCODE_GBOX, "interior", f_gbox_i, 0, 0, 2, 5, 5, 0, NULL ),
    BOXROW(ANYP, "GBOX", OCODE_GBOX, "boundary and interior", f_gbox_bi, 0, 0, 3, 5, 5, 0, NULL ),
    BOXROW(ANYP, "GBOX", OCODE_GBOX, "no boundary and no interior: nothing is drawn", f_gbox_n, 0, 0, 0, 5, 5, 0, NULL),
    BOXROW(ANYP, "GBOX", OCODE_GBOX, "without corner axes", f_gbox_no, 0, 0, 1, 0, 0, 0, NULL),
    BOXROW(ANYP, "GBOX", OCODE_GBOX, "HAXIS only: VAXIS is taken as HAXIS", f_gbox_h, 0, 0, 1, 5, 5, 0, NULL ),
    /* AFPC-0008-03 p. 107: RES must be X'2000', but EC-0002 is retired
       (p. 197): a receiver does not report it, the box is processed
       normally with the axes from the order. */
    BOXROW(ANYP, "GBOX", OCODE_GBOX, "reserved byte X'FF' is not checked", f_gbox_pad, 0, 0, 1, 5, 5, 0, NULL),
    EROW(ANYP, "GBOX", OCODE_GBOX, 0, "shorter than two corners", f_gbox_no, 0, 1, GOCA_EC_INVALID_LENGTH, 0, OCODE_GBOX, NULL),
    EROW(ANYP, "GBOX", OCODE_GBOX, 0, "odd length", f_gbox_b, 1, 0, GOCA_EC_INVALID_LENGTH, 0, OCODE_GBOX, NULL ),
    BOXROW(ANYP, "GCBOX", OCODE_GCBOX, "boundary", f_gcbox, 0, 0, 1, 5, 5, 1, NULL ),
    BOXROW(ANYP, "GCBOX", OCODE_GCBOX, "without corner axes", f_gcbox_no, 0, 0, 1, 0, 0, 1, NULL),
    BOXROW(ANYP, "GCBOX", OCODE_GCBOX, "no boundary and no interior: nothing is drawn", f_gcbox_n, 0, 0, 0, 5, 5, 1, NULL),
    EROW(ANYP, "GCBOX", OCODE_GCBOX, 0, "shorter than one corner", f_gcbox_no, 0, 1, GOCA_EC_INVALID_LENGTH, 0, OCODE_GCBOX, NULL),

/* ---- arcs -------------------------------------------------------------- */
    PARCROW(ANYP, "GPARC", OCODE_GPARC, "quarter arc", f_parc, 0, 1, 0x00014000L, 0, ANG_90, GOCA_OK, NULL),
    PARCROW(ANYP, "GPARC", OCODE_GPARC, "negative start angle", f_parc_ns, 0, 1, 0x00014000L, ANG_M90, ANG_90,
            GOCA_EC_PARC_NEGATIVE_START, "gparc-cp-before-validate"),
    PARCROW(ANYP, "GPARC", OCODE_GPARC, "negative sweep angle", f_parc_nw, 0, 1, 0x00014000L, 0, ANG_M90,
            GOCA_EC_PARC_NEGATIVE_SWEEP, "gparc-cp-before-validate"),
    EROW(ANYP, "GPARC", OCODE_GPARC, 0, "one byte too long", f_parc, 1, 0, GOCA_EC_INVALID_LENGTH, 0, OCODE_GPARC, NULL),
    PARCROW(ANYP, "GCPARC", OCODE_GCPARC, "quarter arc", f_cparc, 0, 0, 0x00014000L, 0, ANG_90, GOCA_OK, NULL),
    PARCROW(ANYP, "GCPARC", OCODE_GCPARC, "negative start angle", f_cparc_ns, 0, 0, 0x00014000L, ANG_M90, ANG_90,
            GOCA_EC_PARC_NEGATIVE_START, NULL),
    PARCROW(ANYP, "GCPARC", OCODE_GCPARC, "negative sweep angle", f_cparc_nw, 0, 0, 0x00014000L, 0, ANG_M90,
            GOCA_EC_PARC_NEGATIVE_SWEEP, NULL),
    EROW(ANYP, "GCPARC", OCODE_GCPARC, 0, "one byte too long", f_cparc, 1, 0, GOCA_EC_INVALID_LENGTH, 0, OCODE_GCPARC, NULL),
    FARCROW(ANYP, "GFARC", OCODE_GFARC, "full arc", f_gfarc, 0, 1, 0x00014000L, GOCA_OK, NULL),
    EROW(ANYP, "GFARC", OCODE_GFARC, 0, "one byte too long", f_gfarc, 1, 0, GOCA_EC_INVALID_LENGTH, 0, OCODE_GFARC, NULL),
    FARCROW(ANYP, "GCFARC", OCODE_GCFARC, "full arc", f_gcfarc, 0, 0, 0x00014000L, GOCA_OK, NULL),
    EROW(ANYP, "GCFARC", OCODE_GCFARC, 0, "one byte too long", f_gcfarc, 1, 0, GOCA_EC_INVALID_LENGTH, 0, OCODE_GCFARC, NULL),

/* ---- areas ------------------------------------------------------------- */
    AREAROW(ANYP, "GBAR", "area with boundary, end area", s_area, GOCA_OK, 1, 1, BA_BOUNDARY, 0, NOORD, NULL),
    AREAROW(ANYP, "GBAR", "winding rule, no boundary", s_area_w, GOCA_OK, 1, 1, BA_WINDING, 0, NOORD, NULL),
    AREAROW(ANYP, "GBAR", "RES1 set, the usual AFP form", s_area_80, GOCA_OK, 1, 1, 0, 0, NOORD, NULL),
    /* AFPC p. 82, RES1: "Generators must set this value, but receivers can
       ignore this bit" - a GBAR with all flags clear still begins the area.
       The parser applies the GDDM rule (X'68' with bit 0 = 0 ends the area)
       in every dialect: known deviation vs AFPC, tagged. */
    AREAROW(PROF_PM | PROF_AFP, "GBAR", "all flags clear", s_area_00, GOCA_OK, 1, 1, 0, 0, NOORD, "gbar-gddm-fallthrough"),
    /* GDDM dialect: X'68' with bit 0 = 0 ends the area; the engine reports
       the end without a begin (PMERR_NOT_IN_AREA = GOCA_EC_GEAR_WITHOUT_GBAR) */
    AREAROW(PROF_GDDM, "GBAR", "all flags clear: GDDM ends the area", s_area_00,
            GOCA_EC_GEAR_WITHOUT_GBAR, 0, 1, 0, 0, OCODE_GBAR, NULL),
    AREAROW(ANYP, "GBAR", "boundary, winding rule and RES1", s_area_e0, GOCA_OK, 1, 1, BA_BOUNDARY | BA_WINDING, 0, NOORD, NULL),
    AREAROW(ANYP, "GEAR", "end area with LENGTH 0", s_area0, GOCA_OK, 1, 1, -1, 0, NOORD, NULL),
    AREAROW(ANYP, "GEAR", "end area with LENGTH 2", s_area_z2, GOCA_OK, 1, 1, -1, 0, NOORD, NULL),
    AREAROW(ANYP, "GCLINE", "line inside an area", s_area_line, GOCA_OK, 1, 1, -1, 0, NOORD, NULL),
    AREAROW(PROF_GDDM, "GBAR", "GDDM: X'68' X'00' ends the area", s_area_gddm, GOCA_OK, 1, 1, -1, 0, NOORD, NULL ),
    AREAROW(ANYP, "GEAR", "end area without a begin area", s_gear, GOCA_EC_GEAR_WITHOUT_GBAR, 0, 0, -1, 0, OCODE_GEAR, "gear-without-gbar"),
    /* W3: the engine rejects the nested Begin Area (PMERR_ALREADY_IN_AREA),
       the parser calls GreBeginArea for each GBAR and returns the posted
       code (W4 alias: GOCA_EC_GBAR_NESTED = PMERR_ALREADY_IN_AREA). */
    AREAROW(ANYP, "GBAR", "nested begin area", s_nested, GOCA_EC_GBAR_NESTED, 2, 0, -1, 2, OCODE_GBAR, NULL),
    AREAROW(ANYP, "GCMRK", "marker order inside an area", s_area_mark, GOCA_EC_ORDER_INVALID_IN_AREA, 1, 0, -1, 2, OCODE_GCMRK, "order-invalid-in-area"),
    AREAROW(ANYP, "GBAR", "area not closed at the end of the stream", s_area_open, GOCA_EC_GBAR_UNCLOSED, 1, 0, -1, -1, NOORD, "gbar-unclosed"),

/* ---- attribute stack --------------------------------------------------- */
    STKROW(ANYP, "GPSCP", "65 pushes overflow the stack", 65, 0, 0, ChkStack, GOCA_EC_STACK_OVERFLOW, 64, 0,0,0, -1, OCODE_GPSCP, NULL),
    STKROW(ANYP, "GPSCP", "64 pushes and 64 pops", 64, 64, 0, ChkStack, GOCA_OK, 0, 0,0,0, -1, NOORD, NULL),
    STKROW(ANYP, "GPSCP", "65 pushes after a GNOP1", 65, 0, 1, ChkStack, GOCA_EC_STACK_OVERFLOW, 64, 0,0,0, -1, OCODE_GPSCP, NULL),

/* ---- images: AFPC-0008-03 p.87-88 (origin = the top-left corner; "Current
   position is set to the image origin"), p.103 (GEIMG: data bytes X'00',
   LENGTH may be 0), p.109 (one Image Data order per row).  GBIMG carries
   two coordinates, so its LENGTH is 10 for 2-byte coordinates, 14 for
   PM-LONG and 8 for GDDM-BYTE; the parser accepts only 10, which blocks
   every GBIMG-headed stream in those profiles (defect backlog). ---------- */
    IMGROW(PROF_SHORTALL, "GBIMG",  "image at a given position: begin, four rows, end",
           s_img_full, GOCA_OK, 1, 10, 20, 9, 4, 0x0101, 1, "gbimg-cp-origin"),
    IMGROW(PROF_LONGLE | PROF_GDDMBYTE, "GBIMG",
           "image at a given position: begin, four rows, end",
           s_img_full, GOCA_OK, 1, 10, 20, 9, 4, 0x0101, 1, "gbimg-len-fixed-10"),
    IMGROW(ANYP, "GCBIMG", "image at the current position: begin, four rows, end",
           s_img_cfull, GOCA_OK, 1, 101, 202, 9, 4, 0x0101, 1, NULL),
    IMGROW(PROF_SHORTALL, "GBIMG",  "image of zero rows and columns draws nothing",
           s_img_zero, GOCA_OK, 0, 0, 0, 0, 0, 0, 0, NULL),
    IMGROW(PROF_LONGLE | PROF_GDDMBYTE, "GBIMG",
           "image of zero rows and columns draws nothing",
           s_img_zero, GOCA_OK, 0, 0, 0, 0, 0, 0, 0, "gbimg-len-fixed-10"),
    IMGROW(ANYP, "GIMD",  "image data without a begin image order", s_img_imd,
           GOCA_EC_GIMD_WITHOUT_GBIMG, 0, 0, 0, 0, 0, 0, OCODE_GIMD, NULL),
    IMGROW(ANYP, "GEIMG", "end image without a begin image order", s_img_eimg,
           GOCA_EC_GEIMG_WITHOUT_GBIMG, 0, 0, 0, 0, 0, 0, OCODE_GEIMG, NULL),
    IMGROW(PROF_SHORTALL, "GBIMG", "image format X'01' is not supported", s_img_fmt,
           GOCA_EC_IMAGE_FORMAT_UNSUPPORTED, 0, 0, 0, 0, 0, 0, OCODE_GBIMG, NULL),
    IMGROW(PROF_SHORTALL, "GIMD",  "three rows for an image of four rows", s_img_rows,
           GOCA_EC_IMAGE_ROW_COUNT_MISMATCH, 0, 0, 0, 0, 24, 0, NOORD, NULL),
    IMGROW(PROF_SHORTALL, "GIMD",  "row with three bytes for a width of nine pels", s_img_bytes,
           GOCA_EC_GIMD_BAD_BYTE_COUNT, 0, 0, 0, 0, 16, 0, OCODE_GIMD, NULL),
    IMGROW(PROF_SHORTALL, "GBIMG", "image not closed", s_img_open,
           GOCA_EC_GBIMG_UNCLOSED, 0, 0, 0, 0, -1, 0, NOORD, "gbimg-unclosed-at-eos"),

/* ---- extended character strings (PM) ----------------------------------- */
    CHROW("GCHSTE", "string of three characters", 0x00, 3, 1, OCODEQ_GCHSTE, CHPACK(0,0,0), 1, 0, 0, 0, GOCA_OK, 0, NOORD, NULL),
    CHROW("GCHSTE", "with clip rectangle", GCCHSTE_CLIP, 3, 1, OCODEQ_GCHSTE, CHPACK(0,0,0), 1, 1, 0, 0, GOCA_OK, 0, NOORD, "gchste-clip-flag"),
    CHROW("GCHSTE", "with drawn rectangle", GCCHSTE_DRAWRECT, 3, 1, OCODEQ_GCHSTE, CHPACK(0,0,0), 1, 0, 1, 0, GOCA_OK, 0, NOORD, NULL),
    CHROW("GCHSTE", "with clip rectangle and drawn rectangle", GCCHSTE_CLIP | GCCHSTE_DRAWRECT, 3, 1, OCODEQ_GCHSTE, CHPACK(0,0,0), 1, 1, 1, 0, GOCA_OK, 0, NOORD, "gchste-clip-flag"),
    CHROW("GCHSTE", "leave position", GCCHSTE_LEAVEPOS, 3, 1, OCODEQ_GCHSTE, CHPACK(0,0,0), 1, 0, 0, 1, GOCA_OK, 0, NOORD, NULL),
    CHROW("GCHSTE", "clip, drawn rectangle, leave position", GCCHSTE_CLIP | GCCHSTE_DRAWRECT | GCCHSTE_LEAVEPOS, 3, 1, OCODEQ_GCHSTE, CHPACK(0,0,0), 1, 1, 1, 1, GOCA_OK, 0, NOORD, "gchste-clip-flag"),
    CHROW("GCHSTE", "underscore", GCCHSTE_UNDERSCORE, 3, 1, OCODEQ_GCHSTE, CHPACK(0,0,0), 1, 0, 0, 0, GOCA_OK, 0, NOORD, NULL),
    CHROW("GCHSTE", "underscore and strikeout", GCCHSTE_UNDERSCORE | GCCHSTE_STRIKEOUT, 3, 1, OCODEQ_GCHSTE, CHPACK(0,0,0), 1, 0, 0, 0, GOCA_OK, 0, NOORD, NULL),
    CHROW("GCHSTE", "empty string", 0x00, 0, 0, OCODEQ_GCHSTE, CHPACK(0,0,0), 0, 0, 0, 0, GOCA_OK, 0, NOORD, NULL),
    CHROW("GCHSTE", "one character", 0x00, 1, 1, OCODEQ_GCHSTE, CHPACK(0,0,0), 1, 0, 0, 0, GOCA_OK, 0, NOORD, NULL),
    CHROW("GCHSTE", "255 characters", 0x00, 255, 1, OCODEQ_GCHSTE, CHPACK(0,0,0), 1, 0, 0, 0, GOCA_OK, 0, NOORD, NULL),
    CHROW("GCHSTE", "without adx", 0x00, 3, 0, OCODEQ_GCHSTE, CHPACK(0,0,0), 1, 0, 0, 0, GOCA_OK, 0, NOORD, NULL),
    CHROW("GCCHSTE", "string of three characters", 0x00, 3, 1, OCODEQ_GCCHSTE, CHPACK(0,0,0), 1, 0, 0, 0, GOCA_OK, 0, NOORD, NULL),
    CHROW("GCCHSTE", "with drawn rectangle", GCCHSTE_DRAWRECT, 3, 1, OCODEQ_GCCHSTE, CHPACK(0,0,0), 1, 0, 1, 0, GOCA_OK, 0, NOORD, NULL),
    CHROW("GCCHSTE", "leave position", GCCHSTE_LEAVEPOS, 3, 1, OCODEQ_GCCHSTE, CHPACK(0,0,0), 1, 0, 0, 1, GOCA_OK, 0, NOORD, NULL),
    CHROW("GCCHSTE", "empty string", 0x00, 0, 0, OCODEQ_GCCHSTE, CHPACK(0,0,0), 0, 0, 0, 0, GOCA_OK, 0, NOORD, NULL),
    CHROW("GCHSTE", "reserved flag X'20'", GCCHSTE_DEEMPHASIZE, 3, 1, OCODEQ_GCHSTE, CHPACK(0,0,0), 0,0,0,0, GOCA_EC_RESERVED_NOT_ZERO, 0, OCODE_VLONG, NULL),
    CHROW("GCHSTE", "flag X'02'", 0x02, 3, 1, OCODEQ_GCHSTE, CHPACK(0,0,0), 0,0,0,0, GOCA_EC_RESERVED_NOT_ZERO, 0, OCODE_VLONG, NULL),
    CHROW("GCHSTE", "reserved byte X'01'", 0x00, 3, 1, OCODEQ_GCHSTE, CHPACK(1,0,0), 0,0,0,0, GOCA_EC_RESERVED_NOT_ZERO, 0, OCODE_VLONG, NULL),
    CHROW("GCHSTE", "adx one byte short", 0x00, 3, 1, OCODEQ_GCHSTE, CHPACK(0,0,1), 0,0,0,0, GOCA_EC_INVALID_LENGTH, 0, OCODE_VLONG, NULL),
    CHROW("GCHSTE", "spare byte after adx", 0x00, 3, 1, OCODEQ_GCHSTE, CHPACK(0,1,0), 0,0,0,0, GOCA_EC_INVALID_LENGTH, 0, OCODE_VLONG, NULL),
    CHROW("GCHSTE", "count larger than the string", 0x00, 3, 20, OCODEQ_GCHSTE, CHPACK(0,0,0), 0,0,0,0, GOCA_EC_INVALID_LENGTH, 0, OCODE_VLONG, NULL),
    CHROW("GCHSTE", "spare byte after an empty string", 0x00, 0, 0, OCODEQ_GCHSTE, CHPACK(0,1,0), 0,0,0,0, GOCA_EC_INVALID_LENGTH, 0, OCODE_VLONG, NULL),
#ifdef GOCA_TEST_USE_MOCK
    CHROW("GCHSTE", "adx cannot be allocated", 0x00, 3, 101, OCODEQ_GCHSTE, CHPACK(0,0,0), 0,0,0,0, GOCA_ERR_NOMEM, 0, NOORD, NULL),
#endif
};
#define CASE_COUNT ((int)(sizeof(g_aCase) / sizeof(g_aCase[0])))

/* ======================================================================== */
/*  Layer 0: the helper functions of the parser                              */
/* ======================================================================== */

static int StartsWith(const char *psz, const char *pszPrefix)
{
    return strncmp(psz, pszPrefix, strlen(pszPrefix)) == 0;
}

static void TestHelpers(void)
{
    static const BYTE abU16[]   = { 0x12, 0x34 };
    static const BYTE abU32[]   = { 0x12, 0x34, 0x56, 0x78 };
    static const BYTE abCoord[] = { 0xFF, 0xFE };
    static const BYTE abLong[]  = { 0xFF, 0xFF, 0xFF, 0xFF };
    static const BYTE abByte[]  = { 0x80 };
    static const BYTE abNop[]   = { OCODE_GNOP1 };
    static const BYTE abEsd[]   = { OCODE_GESD };
    static const BYTE abLt[]    = { OCODE_GSLT, 3 };
    static const BYTE abScp[]   = { OCODE_GSCP, 10, 0, 0, 0, 0 };
    static const BYTE abVl[]    = { OCODE_VLONG, OCODEQ_GCHSTE, 0x00, 0x0A };
    static const BYTE abM88BE[] = { 0x01, 0x40 };           /* 1.25, FIXED88, big-endian    */
    static const BYTE abM88LE[] = { 0x40, 0x01 };
    static const BYTE abM32LE[] = { 0x00, 0x40, 0x01, 0x00 };  /* 1.25, FIXED, little-endian */
    static const BYTE abM32BE[] = { 0x00, 0x01, 0x40, 0x00 };
    const USHORT usProbe = 0x0102;
    GOCA_CTX  c;
    int       fHostBE = (*(const BYTE *)&usProbe == 0x01);

    g_pszCase    = "HELPERS";
    g_pszProfile = "-";

    memset(&c, 0, sizeof(c));
    GocaInit(&c, 0, g_hdc, (PBYTE)abU16, 0);
    check(c.coordSize == GOCA_COORD_LONG, "GocaInit selects 4-byte geometric parameters");
    check(c.coordEndian == GOCA_ENDIAN_LE, "GocaInit selects little-endian parameters");

    check(GocaGetU16(abU16) == 0x1234, "GocaGetU16 reads big-endian");
    check(GocaGetU32(abU32) == 0x12345678UL, "GocaGetU32 reads big-endian");

    check(GocaOrderLength(abNop, 1) == 1, "GNOP1 is a one-byte order");
    check(GocaOrderLength(abEsd, 1) == 1, "GESD is a one-byte order");
    check(GocaOrderLength(abLt, 2) == 2, "GSLT is a two-byte order");
    check(GocaOrderLength(abScp, 6) == 12, "GSCP is a long order: 2 + LENGTH");
    check(GocaOrderLength(abScp, 1) == 0, "a long order cut before its LENGTH byte has no length");
    check(GocaOrderLength(abVl, 4) == 14, "an extended order is 4 + its two-byte length");
    check(GocaOrderLength(abVl, 3) == 0, "an extended order cut inside its length has no length");

    GocaSetFormat(&c, GOCA_COORD_BYTE, GOCA_ENDIAN_BE);
    check(GocaGetCoord(&c, abByte) == -128, "one-byte parameters are signed");
    check(GocaGetMult(&c, abM88BE) == 0x00014000L, "FIXED88 multiplier with one-byte parameters");
    GocaSetFormat(&c, GOCA_COORD_SHORT, GOCA_ENDIAN_BE);
    check(GocaGetCoord(&c, abCoord) == -2, "two-byte parameters are signed and big-endian");
    check(GocaGetMult(&c, abM88BE) == 0x00014000L, "FIXED88 multiplier, big-endian");
    GocaSetFormat(&c, GOCA_COORD_SHORT, GOCA_ENDIAN_LE);
    check(GocaGetCoord(&c, abCoord) == -257, "two-byte parameters, little-endian");
    check(GocaGetMult(&c, abM88LE) == 0x00014000L, "FIXED88 multiplier, little-endian");
    GocaSetFormat(&c, GOCA_COORD_LONG, GOCA_ENDIAN_LE);
    check(GocaGetCoord(&c, abLong) == -1, "four-byte parameters, little-endian");
    check(GocaGetMult(&c, abM32LE) == 0x00014000L, "FIXED multiplier, little-endian");
    GocaSetFormat(&c, GOCA_COORD_LONG, GOCA_ENDIAN_BE);
    check(GocaGetCoord(&c, abLong) == -1, "four-byte parameters, big-endian");
    check(GocaGetMult(&c, abM32BE) == 0x00014000L, "FIXED multiplier, big-endian");

    check((GocaHostEndian() == GOCA_ENDIAN_BE) == fHostBE,
          "GocaHostEndian returns the byte order of the running host");

    memset(&c, 0, sizeof(c));
    GocaSetFormatFromOptions(&c, 0);
    check(c.coordSize == GOCA_COORD_LONG && c.coordEndian == GocaHostEndian(),
          "GPIF_DEFAULT selects 4-byte parameters in the host byte order");
    GocaSetFormatFromOptions(&c, GPIF_SHORT);
    check(c.coordSize == GOCA_COORD_SHORT,
          Fmt("GPIF_SHORT (0x%08X) selects 2-byte parameters (size is %d)",
              (unsigned)GPIF_SHORT, (int)c.coordSize));
    memset(&c, 0, sizeof(c));
    GocaSetFormatFromOptions(&c, 0x00000400UL);
    check(c.coordSize == GOCA_COORD_LONG,
          "an option in bits 8-15 that is not a coordinate format keeps 4-byte parameters");

    check(strcmp(GocaErrorName(GOCA_OK), "OK") == 0, "GocaErrorName(GOCA_OK) is \"OK\"");
    check(strcmp(GocaErrorName(GOCA_ERR_NOMEM), "EC: out of memory") == 0, "name of GOCA_ERR_NOMEM");
    {
        static const struct { LONG lCode; const char *pszPrefix; } aName[] = {
            { GOCA_EC_UNALLOCATED_ORDER, "EC-0001" },
            { GOCA_EC_RESERVED_NOT_ZERO, "EC-0002" },
            { GOCA_EC_INVALID_LENGTH,    "EC-0003" },
            { GOCA_EC_STACK_OVERFLOW,    "EC-0005" },
            { GOCA_EC_TRUNCATED_ORDER,   "EC-0008" },
            { GOCA_EC_GBAR_NESTED,       "EC-6800" },
        };
        static const struct { LONG lCode; const char *pszPrefix; } aMissing[] = {
            { GOCA_EC_END_PROLOG_OUTSIDE,          "EC-3E00" },
            { GOCA_EC_GEAR_WITHOUT_GBAR,           "EC-6000" },
            { GOCA_EC_GBAR_UNCLOSED,               "EC-6801" },
            { GOCA_EC_ORDER_INVALID_IN_AREA,       "EC-6802" },
            { GOCA_EC_GIMD_WITHOUT_GBIMG,          "EC-9200" },
            { GOCA_EC_GIMD_BAD_BYTE_COUNT,         "EC-9201" },
            { GOCA_EC_GEIMG_WITHOUT_GBIMG,         "EC-9300" },
            { GOCA_EC_IMAGE_ROW_COUNT_MISMATCH,    "EC-9301" },
            { GOCA_EC_GBIMG_UNCLOSED,              "EC-D100" },
            { GOCA_EC_ORDER_INVALID_IN_IMAGE,      "EC-D101" },
            { GOCA_EC_IMAGE_FORMAT_UNSUPPORTED,    "EC-D102" },
            { GOCA_EC_PARC_NEGATIVE_SWEEP,         "EC-E302" },
            { GOCA_EC_PARC_NEGATIVE_START,         "EC-E303" },
            { GOCA_EC_BOX_AXIS_TOO_LARGE,          "EC-C000" },
            { GOCA_EC_BOX_AXIS_OUT_OF_RANGE,       "EC-C001" },
        };
        int k, nMissing = 0;
        LONG lMissing = 0;

        for (k = 0; k < (int)(sizeof(aName) / sizeof(aName[0])); k++)
            check(StartsWith(GocaErrorName(aName[k].lCode), aName[k].pszPrefix),
                  Fmt("name of %s", aName[k].pszPrefix));
        for (k = 0; k < (int)(sizeof(aMissing) / sizeof(aMissing[0])); k++)
            if (!StartsWith(GocaErrorName(aMissing[k].lCode), aMissing[k].pszPrefix)) {
                if (nMissing == 0) lMissing = aMissing[k].lCode;
                nMissing++;
            }
        check(nMissing == 0,
              Fmt("%d exception conditions of F_gocaerr.h have no name in GocaErrorName "
                  "(first: %s is \"%s\")", nMissing,
                  nMissing ? EcText(lMissing) : "",
                  nMissing ? GocaErrorName(lMissing) : ""));
    }

    check(strcmp(GocaOrderName(OCODE_GPOP), "GPOP") == 0, "GocaOrderName(GPOP)");
    check(strcmp(GocaOrderName(OCODE_GFLT), "GFLT") == 0, "GocaOrderName(GFLT)");
    check(strcmp(GocaOrderName(OCODE_VLONG), "VLONG") == 0, "GocaOrderName(VLONG)");
    check(strcmp(GocaOrderName(0x06), "?") == 0, "GocaOrderName of an unallocated code is \"?\"");
}

/* ======================================================================== */
/*  Running the semantic cases                                              */
/* ======================================================================== */

#ifndef MOCK_INIT_X
#define MOCK_INIT_X 101           /* current position before every stream  */
#define MOCK_INIT_Y 202
#endif

/* Dialects a case belongs to: those of the order its name refers to
   ("STREAM" = every dialect), restricted by a suffix "/PM", "/AFP" or
   "/GDDM" of the name. */
static ULONG CaseDialect(const CASE *pc)
{
    static char ach[80];
    char       *slash;
    ULONG       fl = DIA_ALL;
    int         i;

    strncpy(ach, pc->pszName, sizeof(ach) - 1);
    ach[sizeof(ach) - 1] = 0;
    slash = strchr(ach, '/');
    if (slash) *slash = 0;
    if (strcmp(ach, "STREAM") != 0) {
        fl = 0;
        for (i = 0; i < ORDER_COUNT; i++)
            if (strcmp(g_aOrder[i].pszName, ach) == 0) {
                fl = g_aOrder[i].fDialects;
                break;
            }
    }
    if (slash) {
        slash++;
        if      (strcmp(slash, "PM") == 0)   fl &= DIA_PM;
        else if (strcmp(slash, "AFP") == 0)  fl &= DIA_AFP;
        else if (strcmp(slash, "GDDM") == 0) fl &= DIA_GDDM;
    }
    return fl;
}

/* profiles a case runs in: ANYP (0) means every profile */
static ULONG CaseProfiles(const CASE *pc)
{
    return pc->fProfiles ? pc->fProfiles : (ULONG)PROF_ALL;
}

/* One case: a fresh DC in the state the mock starts in, the stream built
   by the case, parsed once, and the result compared with the expectation. */
static void RunCase(const PROFILE *pp, const CASE *pc)
{
    LONG rc;

#ifdef GOCA_TEST_USE_MOCK
    MockReset();                       /* before the builder: it may set fAllocFail */
#else
    {
        POINTL pt;
        pt.x = MOCK_INIT_X;
        pt.y = MOCK_INIT_Y;
        GreSetCurrentPosition(g_hdc, &pt);
    }
#endif
    NewStream(pp);
    pc->pfnBuild(&g_s, &g_c, pc);
    g_c.pbStream  = g_s.ab;
    g_c.cbStream  = g_s.cb;
    g_ptlStart    = StCurPos();
    g_pszCase     = CaseName(Fmt("%s: %s", pc->pszName, pc->pszWhat));
    g_pszProfile  = pp->pszName;

    rc = GocaParseStream(&g_c);
    g_pszDefect = pc->pszDefect;
    pc->pfnCheck(&g_c, rc, pc);
    g_pszDefect = NULL;
}

/* The test checks its own tables before it checks the parser. */
static void SelfCheck(void)
{
    static ULONG aflUsed[ORDER_COUNT];
    int  i, j, n, nBad;
    char ach[512];

    g_pszCase    = "SELF-CHECK";
    g_pszProfile = "-";
    memset(aflUsed, 0, sizeof(aflUsed));

    check(ORDER_COUNT == 141,
          Fmt("%d entries: 124 of pmord.h and 17 dialect-only orders of "
              "AFPC-0008-03 and GDDM SC33-0868", ORDER_COUNT));
    n = 0;
    for (i = 0; i < ORDER_COUNT; i++)
        for (j = i + 1; j < ORDER_COUNT; j++)
            if (g_aOrder[i].uchCode == g_aOrder[j].uchCode && g_aOrder[i].uchQual == g_aOrder[j].uchQual)
                n++;
    check(n == 0, "no order code is listed twice");
    n = 0;
    for (i = 0; i < ORDER_COUNT; i++) {
        check(SHORT_ORDER(g_aOrder[i].uchCode) || BYTE_ORDER(g_aOrder[i].uchCode) ||
              g_aOrder[i].uchCode == OCODE_VLONG || g_aOrder[i].pf != NULL,
              Fmt("%s has operand descriptors or needs none", g_aOrder[i].pszName));
        if (g_aOrder[i].uchCode == OCODE_VLONG) n++;
    }
    check(n == 6, Fmt("%d extended orders, one for every qualifier in use", n));

    for (i = 0; i < CASE_COUNT; i++) {
        const CASE *pc = &g_aCase[i];

        check(pc->pfnBuild != NULL && pc->pfnCheck != NULL,
              Fmt("case %d (%s) has a builder and a checker", i, pc->pszName));
        check(pc->pszWhat != NULL && pc->pszWhat[0] != 0,
              Fmt("case %d (%s) says what it checks", i, pc->pszName));
        check(CaseDialect(pc) != 0, Fmt("case %d: %s is an order of the dialect union", i, pc->pszName));
        check(pc->fProfiles == ANYP || (pc->fProfiles & ~(ULONG)PROF_ALL) == 0,
              Fmt("case %d (%s) names only known profiles", i, pc->pszName));
        for (j = 0; j < ORDER_COUNT; j++) {
            static char achOrder[80];

            strncpy(achOrder, pc->pszName, sizeof(achOrder) - 1);
            achOrder[sizeof(achOrder) - 1] = 0;
            if (strchr(achOrder, '/')) *strchr(achOrder, '/') = 0;
            if (strcmp(g_aOrder[j].pszName, achOrder) == 0) aflUsed[j] |= CaseProfiles(pc);
        }
    }

    /* every order of the union is checked in every profile its dialect has */
    nBad = 0;
    ach[0] = 0;
    for (i = 0; i < ORDER_COUNT; i++) {
        n = 0;
        for (j = 0; j < PROFILE_COUNT; j++)
            if (g_aOrder[i].fDialects & g_aProfile[j].fDialect) n |= (int)(1UL << j);
        if (((ULONG)n & aflUsed[i]) != (ULONG)n) {
            nBad++;
            if (strlen(ach) < 480) strncat(ach, Fmt(" %s", g_aOrder[i].pszName), sizeof(ach) - strlen(ach) - 1);
        }
    }
    check(nBad == 0, Fmt("every order of the union has a semantic case in each of its profiles:%s", ach));

    /* the names of GocaOrderName: the mnemonics of pmord.h; the dialect-only
       orders are not in pmord.h and are skipped */
    nBad = 0;
    ach[0] = 0;
    for (i = 0; i < ORDER_COUNT; i++) {
        if (g_aOrder[i].uchCode == OCODE_VLONG) continue;
        if (g_aOrder[i].fExt) continue;
        if (strcmp(GocaOrderName(g_aOrder[i].uchCode), g_aOrder[i].pszName) != 0) {
            nBad++;
            if (strlen(ach) < 480)
                strncat(ach, Fmt(" %s", g_aOrder[i].pszName), sizeof(ach) - strlen(ach) - 1);
        }
    }
    check(nBad == 0, Fmt("%d order codes have no name or another name in GocaOrderName:%s", nBad, ach));
}

/* ======================================================================== */
/*  Entry point                                                              */
/* ======================================================================== */

/*
 * Runs every test.  The stream is encoded at run time in the format of the
 * profile, so each order is checked for PM (long and short, little- and
 * big-endian), for AFP and for GDDM (halfword and one-byte coordinates).
 * Returns the number of failed checks (0 = pass).
 */
int RunGocaOrderTests(HDC hdc)
{
    const char *psz;
    int         p, i;

    g_hdc    = hdc;
    psz      = getenv("GOCA_TEST_QUIET");
    g_quiet  = (psz != NULL && *psz != 0 && strcmp(psz, "0") != 0);

    printf("GOCA_TEST: starting (%d orders: union of pmord.h, AFPC-0008-03 and "
           "GDDM Table 20; %d semantic cases, %d profiles)\n",
           ORDER_COUNT, CASE_COUNT, PROFILE_COUNT);

    SelfCheck();
    TestHelpers();

    for (p = 0; p < PROFILE_COUNT; p++) {
        const PROFILE *pp = &g_aProfile[p];

        printf("GOCA_TEST: --- %s ---\n", pp->pszName);
        g_pszProfile = pp->pszName;
        for (i = 0; i < ORDER_COUNT; i++)
            if (g_aOrder[i].fDialects & pp->fDialect)
                TestOrderGeneric(pp, &g_aOrder[i]);
        for (i = 0; i < CASE_COUNT; i++) {
            if ((CaseProfiles(&g_aCase[i]) & (1UL << p)) == 0) continue;
            if ((CaseDialect(&g_aCase[i]) & pp->fDialect) == 0) continue;
            RunCase(pp, &g_aCase[i]);
        }
    }

    return g_gocaFail;
}

#ifdef GOCA_TEST_USE_MOCK
int main(void)
{
    int nFail;

    nFail = RunGocaOrderTests(0);
    printf("GOCA_TEST: RESULT %s (%d/%d)\n",
           nFail ? "FAIL" : "PASS", g_gocaTotal - g_gocaFail, g_gocaTotal);
    return nFail ? 1 : 0;
}
#endif
