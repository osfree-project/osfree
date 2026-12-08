/*!
 * @file goca_test_mock.h
 * @brief Recording mock of the Gre* layer for the GOCA parser tests.
 *
 * Included by test_goca_orders.cpp after goca_parser.hpp when
 * GOCA_TEST_USE_MOCK is defined.  Every Gre* function the parser calls is
 * recorded in order (kind, arguments, point arrays, strings) and applied to
 * a small model of the DC:
 *   - the current position (initially (MOCK_INIT_X, MOCK_INIT_Y)),
 *   - the five attribute bundles, each attribute carrying a "drawing
 *     default" bit that GreGetAttributes reports,
 *   - the arc parameters and the area state,
 *   - DosAllocMem / DosFreeMem for the GCHSTE adx array.
 *
 * The model follows the PM Reference where the parser tests need it:
 * GpiPolyLine, GpiPolyMarker, GpiPolySpline and GpiPolyFillet draw from the
 * current position and leave it at the last point of the array; GpiBox
 * leaves the current position unchanged; GpiCharString moves the current
 * position to the end of the string (the mock advances it by one unit per
 * character).
 *
 * Fields of a bundle that were not selected by the attribute mask are
 * filled with the poison value, so a test that reads a field the parser
 * did not ask for sees MOCK_POISON instead of stale data.
 */
#ifndef GOCA_TEST_MOCK_H
#define GOCA_TEST_MOCK_H

#include <stdlib.h>
#include <string.h>
#include <math.h>             /* cos / sin of GrePartialArc end positions */



/* The parser's Gre* calls are the Gre32EntryN thunk macros of the real
   pmddim.h, and they stay active in this TU on purpose.  The mock
   implements the production entry points themselves: Gre32Entry2..10 are
   defined at the bottom with the exact APIENTRY signatures pmddim.h
   declares and dispatch on the last macro argument - the NGre* call
   ordinal - to the recording handlers.  No stub headers, no shadowing and
   no #undef are involved anywhere; with the authentic OS/2 headers the
   same TU without GOCA_TEST_USE_MOCK links the calls to the real PMGRE
   dispatch instead.

   Attribute-type selectors of IBM PMGPI.H used only by the mock's own
   bundle bookkeeping (the SetGlobalAttribute path).  Some pmgpi.h
   versions do not define them; the parser itself never passes them. */
#ifndef ATYPE_COLOR
#define ATYPE_COLOR               1
#define ATYPE_BACK_COLOR          2
#define ATYPE_MIX_MODE            3
#define ATYPE_BACK_MIX_MODE       4
#endif
#ifndef INAT_DEFAULTATTRIBUTES
#define INAT_DEFAULTATTRIBUTES    0x00000001L
#define INAT_CURRENTATTRIBUTES    0x00000002L
#endif
/* GATTR_* of the IBM DDK header pmgiddi.h (pmgpi.h does not carry them). */
#ifndef GATTR_DEFAULT
#define GATTR_DEFAULT             0x00000001L
#endif
/* Bundle-attribute masks, values per PMGPI.H.  #ifndef'd because some
   pmgpi.h versions hide them behind INCL_GPI. */
#ifndef LBB_COLOR
#define LBB_COLOR         0x0001
#define LBB_BACK_COLOR    0x0002
#define LBB_MIX_MODE      0x0004
#define LBB_BACK_MIX_MODE 0x0008
#endif
#ifndef CBB_COLOR
#define CBB_COLOR         0x0001
#define CBB_BACK_COLOR    0x0002
#define CBB_MIX_MODE      0x0004
#define CBB_BACK_MIX_MODE 0x0008
#endif
#ifndef MBB_COLOR
#define MBB_COLOR         0x0001
#define MBB_BACK_COLOR    0x0002
#define MBB_MIX_MODE      0x0004
#define MBB_BACK_MIX_MODE 0x0008
#endif
#ifndef ABB_COLOR
#define ABB_COLOR         0x0001
#define ABB_BACK_COLOR    0x0002
#define ABB_MIX_MODE      0x0004
#define ABB_BACK_MIX_MODE 0x0008
#endif
#ifndef IBB_COLOR
#define IBB_COLOR         0x0001
#define IBB_BACK_COLOR    0x0002
#define IBB_MIX_MODE      0x0004
#define IBB_BACK_MIX_MODE 0x0008
#endif

#define MOCK_INIT_X        101
#define MOCK_INIT_Y        202

#define MOCK_MAX_CALLS     96     /* calls remembered for one stream   */
#define MOCK_MAX_POINTS    768    /* points remembered for one stream */
#define MOCK_MAX_TEXT      300    /* string / adx entries per call     */
#define MOCK_NO_INDEX      (-1L)

#define MOCK_POISON_BYTE   0xA5
#define MOCK_POISON        ((LONG)0xA5A5A5A5L)

/* ---- kinds of recorded calls ------------------------------------------ */
typedef enum {
    MK_NONE = 0,
    MK_GETATTR,        /* GreGetAttributes         */
    MK_SETATTR,        /* GreSetAttributes         */
    MK_GETDEFATTR,     /* GreGetDefaultAttributes  */
    MK_SETDEFATTR,     /* GreSetDefaultAttributes  */
    MK_INITATTR,       /* GreInitializeAttributes  */
    MK_GLOBALATTR,     /* GreSetGlobalAttribute    */
    MK_GETCURPOS,      /* GreGetCurrentPosition    */
    MK_SETCURPOS,      /* GreSetCurrentPosition    */
    MK_GETARC,         /* GreGetArcParameters      */
    MK_SETARC,         /* GreSetArcParameters      */
    MK_GETDEFARC,      /* GreGetDefaultArcParameters */
    MK_SETDEFARC,      /* GreSetDefaultArcParameters */
    MK_POLYLINE,       /* GrePolyLine              */
    MK_POLYMARKER,     /* GrePolyMarker            */
    MK_SPLINE,         /* GrePolySpline            */
    MK_FILLET,         /* GrePolyFillet            */
    MK_CHARSTRING,     /* GreCharString            */
    MK_CHARSTRPOS,     /* GreCharStringPos         */
    MK_BOXBOTH,        /* GreBoxBoth               */
    MK_BOXBOUND,       /* GreBoxBoundary           */
    MK_BOXINT,         /* GreBoxInterior           */
    MK_PARC,           /* GrePartialArc            */
    MK_FULLARC,        /* GreFullArcBoundary       */
    MK_BEGINAREA,      /* GreBeginArea             */
    MK_ENDAREA,        /* GreEndArea               */
    MK_DRAWBITS,       /* GreDrawBits              */
    MK_BEGINPATH,      /* GreBeginPath             */
    MK_ENDPATH,        /* GreEndPath               */
    MK_FILLPATH,       /* GreFillPath              */
    MK_OUTLINEPATH,    /* GreOutlinePath           */
    MK_MODIFYPATH,     /* GreModifyPath            */
    MK_CLOSEFIG,       /* GreCloseFigure           */
    MK_FILLETS,        /* GrePolyFilletSharp       */
    MK_ESCAPE          /* GreEscape                */
} MOCKKIND;

/* ---- one recorded call ------------------------------------------------ */
typedef struct _MOCKCALL {
    MOCKKIND  kind;
    LONG      lPrim;    /* PRIM_* for the bundle calls                  */
    ULONG     fl;       /* flMask (Get) / flDefs (Set) / BA_* / CHS_*   */
    ULONG     fl2;      /* flAttrs for GreSetAttributes                 */
    LONG      lCount;   /* count argument, -1 when absent               */
    LONG      lValue;   /* GreSetGlobalAttribute: lAttribute            */
    LONG      iFirst;   /* first point of the array in g_mock.aptl       */
    POINTL    ptl;      /* position / start point / centre / box corner */
    SIZEL     sizl;     /* box size                                     */
    FIXED     fx[3];    /* multiplier, start angle, sweep angle         */
    RECTL     rcl;      /* clip rectangle                               */
    BOOL      fClip;    /* clip rectangle pointer was not NULL          */
    BOOL      fAdx;     /* adx array pointer was not NULL               */
    PVOID     pvBits;   /* GreDrawBits: image buffer pointer            */
    LONG      lFormat;  /* GreDrawBits: bitmap format argument          */
    LONG      lRop;     /* GreDrawBits: raster operation                */
    CHAR      ach[MOCK_MAX_TEXT];   /* string bytes                   */
    LONG      alX[MOCK_MAX_TEXT];   /* copy of the adx array           */
    union {
        LINEBUNDLE   lb;
        CHARBUNDLE   cb;
        MARKERBUNDLE mb;
        AREABUNDLE   ab;
        IMAGEBUNDLE  ib;
        ARCPARAMS    ap;
    } u;
} MOCKCALL;

/* ---- model of the DC -------------------------------------------------- */
typedef struct _MOCKSTATE {
    /* current attribute bundles and the bits that are at drawing default */
    LINEBUNDLE   lb;   ULONG flLineDefs;
    CHARBUNDLE   cb;   ULONG flCharDefs;
    MARKERBUNDLE mb;   ULONG flMarkerDefs;
    AREABUNDLE   ab;   ULONG flAreaDefs;
    IMAGEBUNDLE  ib;   ULONG flImageDefs;
    /* default attribute bundles (GreGetDefaultAttributes) */
    LINEBUNDLE   lbDef;
    CHARBUNDLE   cbDef;
    MARKERBUNDLE mbDef;
    AREABUNDLE   abDef;
    IMAGEBUNDLE  ibDef;
    /* standard defaults snapshot; GreInitializeAttributes with
       INAT_DEFAULTATTRIBUTES restores this copy (PDRREF) */
    LINEBUNDLE   lbStd;
    CHARBUNDLE   cbStd;
    MARKERBUNDLE mbStd;
    AREABUNDLE   abStd;
    IMAGEBUNDLE  ibStd;
    BOOL         fDefAttrOk;     /* result of GreGetDefaultAttributes */
    POINTL       ptlCur;
    ARCPARAMS    ap;
    ARCPARAMS    apDef;     /* default arc parameters (GreGetDefaultArcParameters) */
    ARCPARAMS    apStd;     /* standard arc parameters snapshot for INAT-like reset */
    BOOL         fInArea;
    ULONG        flArea;
    ERRORID      errPending;     /* error the next WinGetLastError returns  */
    /* call log */
    ULONG        cCalls;
    ULONG        cDropped;       /* calls beyond MOCK_MAX_CALLS */
    MOCKCALL     aCall[MOCK_MAX_CALLS];
    ULONG        cPts;
    POINTL       aptl[MOCK_MAX_POINTS];
    /* DosAllocMem statistics */
    ULONG        cAlloc, cFree, cAllocFail;
    BOOL         fAllocFail;     /* DosAllocMem fails while set          */
} MOCKSTATE;

static MOCKSTATE g_mock;

/* ---- names ------------------------------------------------------------ */
static const char *MockKindName(MOCKKIND kind)
{
    switch (kind) {
    case MK_GETATTR:     return "GreGetAttributes";
    case MK_SETATTR:     return "GreSetAttributes";
    case MK_GETDEFATTR:  return "GreGetDefaultAttributes";
    case MK_SETDEFATTR:  return "GreSetDefaultAttributes";
    case MK_INITATTR:    return "GreInitializeAttributes";
    case MK_GLOBALATTR:  return "GreSetGlobalAttribute";
    case MK_GETCURPOS:   return "GreGetCurrentPosition";
    case MK_SETCURPOS:   return "GreSetCurrentPosition";
    case MK_GETARC:      return "GreGetArcParameters";
    case MK_SETARC:      return "GreSetArcParameters";
    case MK_GETDEFARC:   return "GreGetDefaultArcParameters";
    case MK_SETDEFARC:   return "GreSetDefaultArcParameters";
    case MK_POLYLINE:    return "GrePolyLine";
    case MK_POLYMARKER:  return "GrePolyMarker";
    case MK_SPLINE:      return "GrePolySpline";
    case MK_FILLET:      return "GrePolyFillet";
    case MK_CHARSTRING:  return "GreCharString";
    case MK_CHARSTRPOS:  return "GreCharStringPos";
    case MK_BOXBOTH:     return "GreBoxBoth";
    case MK_BOXBOUND:    return "GreBoxBoundary";
    case MK_BOXINT:      return "GreBoxInterior";
    case MK_PARC:        return "GrePartialArc";
    case MK_FULLARC:     return "GreFullArcBoundary";
    case MK_BEGINAREA:   return "GreBeginArea";
    case MK_ENDAREA:     return "GreEndArea";
    case MK_BEGINPATH:   return "GreBeginPath";
    case MK_ENDPATH:     return "GreEndPath";
    case MK_FILLPATH:    return "GreFillPath";
    case MK_OUTLINEPATH: return "GreOutlinePath";
    case MK_MODIFYPATH:  return "GreModifyPath";
    case MK_CLOSEFIG:    return "GreCloseFigure";
    case MK_FILLETS:     return "GrePolyFilletSharp";
    case MK_ESCAPE:      return "GreEscape";
    case MK_DRAWBITS:    return "GreDrawBits";
    default:             return "?";
    }
}

/* ---- bundle helpers --------------------------------------------------- */
static ULONG BundleFullMask(LONG lPrim)
{
    switch (lPrim) {
    case PRIM_LINE:   return LBB_COLOR | LBB_BACK_COLOR | LBB_WIDTH |
                            LBB_GEOM_WIDTH | LBB_TYPE | LBB_END | LBB_JOIN |
                            LBB_MIX_MODE | LBB_BACK_MIX_MODE;
    case PRIM_CHAR:   return CBB_COLOR | CBB_BACK_COLOR | CBB_MIX_MODE |
                            CBB_BACK_MIX_MODE | CBB_SET | CBB_MODE |
                            CBB_DIRECTION | CBB_BOX | CBB_ANGLE | CBB_SHEAR;
    case PRIM_MARKER: return MBB_COLOR | MBB_BACK_COLOR | MBB_MIX_MODE |
                            MBB_BACK_MIX_MODE | MBB_SET | MBB_SYMBOL | MBB_BOX;
    case PRIM_AREA:   return ABB_COLOR | ABB_BACK_COLOR | ABB_MIX_MODE |
                            ABB_BACK_MIX_MODE | ABB_SET | ABB_SYMBOL | ABB_REF_POINT;
    case PRIM_IMAGE:  return IBB_COLOR | IBB_BACK_COLOR | IBB_MIX_MODE |
                            IBB_BACK_MIX_MODE;
    default:          return 0;
    }
}

static size_t BundleSize(LONG lPrim)
{
    switch (lPrim) {
    case PRIM_LINE:   return sizeof(LINEBUNDLE);
    case PRIM_CHAR:   return sizeof(CHARBUNDLE);
    case PRIM_MARKER: return sizeof(MARKERBUNDLE);
    case PRIM_AREA:   return sizeof(AREABUNDLE);
    case PRIM_IMAGE:  return sizeof(IMAGEBUNDLE);
    default:          return 0;
    }
}

static ULONG *BundleDefs(LONG lPrim)
{
    switch (lPrim) {
    case PRIM_LINE:   return &g_mock.flLineDefs;
    case PRIM_CHAR:   return &g_mock.flCharDefs;
    case PRIM_MARKER: return &g_mock.flMarkerDefs;
    case PRIM_AREA:   return &g_mock.flAreaDefs;
    default:          return &g_mock.flImageDefs;
    }
}

static const void *BundleCur(LONG lPrim)
{
    switch (lPrim) {
    case PRIM_LINE:   return &g_mock.lb;
    case PRIM_CHAR:   return &g_mock.cb;
    case PRIM_MARKER: return &g_mock.mb;
    case PRIM_AREA:   return &g_mock.ab;
    default:          return &g_mock.ib;
    }
}

/* Default attribute bundles: what GreGetDefaultAttributes hands out.  The
   values themselves are set in MockReset; GreSetDefaultAttributes may
   overwrite them, and GreInitializeAttributes(INAT_DEFAULTATTRIBUTES)
   restores the standard values from the g_mock.*Std snapshots. */
static const void *BundleDefault(LONG lPrim)
{
    switch (lPrim) {
    case PRIM_LINE:   return &g_mock.lbDef;
    case PRIM_CHAR:   return &g_mock.cbDef;
    case PRIM_MARKER: return &g_mock.mbDef;
    case PRIM_AREA:   return &g_mock.abDef;
    default:          return &g_mock.ibDef;
    }
}

/*!
 * Copy only the fields selected by flMask from one bundle to another.
 * The other fields of the destination are left untouched.
 */
static void BundleCopyFields(LONG lPrim, ULONG flMask, const void *pFrom, void *pTo)
{
    switch (lPrim) {
    case PRIM_LINE: {
        const LINEBUNDLE *s = (const LINEBUNDLE *)pFrom;
        LINEBUNDLE       *d = (LINEBUNDLE *)pTo;
        if (flMask & LBB_COLOR)         d->lColor       = s->lColor;
        if (flMask & LBB_BACK_COLOR)    d->lBackColor   = s->lBackColor;
        if (flMask & LBB_WIDTH)         d->fxWidth      = s->fxWidth;
        if (flMask & LBB_TYPE)          d->usType       = s->usType;
        if (flMask & LBB_END)           d->usEnd        = s->usEnd;
        if (flMask & LBB_JOIN)          d->usJoin       = s->usJoin;
        if (flMask & LBB_MIX_MODE)      d->usMixMode    = s->usMixMode;
        if (flMask & LBB_BACK_MIX_MODE) d->usBackMixMode = s->usBackMixMode;
        if (flMask & LBB_GEOM_WIDTH)    d->lGeomWidth   = s->lGeomWidth;
        break;
    }
    case PRIM_CHAR: {
        const CHARBUNDLE *s = (const CHARBUNDLE *)pFrom;
        CHARBUNDLE       *d = (CHARBUNDLE *)pTo;
        if (flMask & CBB_COLOR)         d->lColor       = s->lColor;
        if (flMask & CBB_BACK_COLOR)    d->lBackColor   = s->lBackColor;
        if (flMask & CBB_MIX_MODE)      d->usMixMode    = s->usMixMode;
        if (flMask & CBB_BACK_MIX_MODE) d->usBackMixMode = s->usBackMixMode;
        if (flMask & CBB_SET)           d->usSet        = s->usSet;
        if (flMask & CBB_MODE)          d->usPrecision  = s->usPrecision;
        if (flMask & CBB_DIRECTION)     d->usDirection  = s->usDirection;
        if (flMask & CBB_BOX)           d->sizfxCell    = s->sizfxCell;
        if (flMask & CBB_ANGLE)         d->ptlAngle     = s->ptlAngle;
        if (flMask & CBB_SHEAR)         d->ptlShear     = s->ptlShear;
        break;
    }
    case PRIM_MARKER: {
        const MARKERBUNDLE *s = (const MARKERBUNDLE *)pFrom;
        MARKERBUNDLE       *d = (MARKERBUNDLE *)pTo;
        if (flMask & MBB_COLOR)         d->lColor       = s->lColor;
        if (flMask & MBB_BACK_COLOR)    d->lBackColor   = s->lBackColor;
        if (flMask & MBB_MIX_MODE)      d->usMixMode    = s->usMixMode;
        if (flMask & MBB_BACK_MIX_MODE) d->usBackMixMode = s->usBackMixMode;
        if (flMask & MBB_SET)           d->usSet        = s->usSet;
        if (flMask & MBB_SYMBOL)        d->usSymbol     = s->usSymbol;
        if (flMask & MBB_BOX)           d->sizfxCell    = s->sizfxCell;
        break;
    }
    case PRIM_AREA: {
        const AREABUNDLE *s = (const AREABUNDLE *)pFrom;
        AREABUNDLE       *d = (AREABUNDLE *)pTo;
        if (flMask & ABB_COLOR)         d->lColor       = s->lColor;
        if (flMask & ABB_BACK_COLOR)    d->lBackColor   = s->lBackColor;
        if (flMask & ABB_MIX_MODE)      d->usMixMode    = s->usMixMode;
        if (flMask & ABB_BACK_MIX_MODE) d->usBackMixMode = s->usBackMixMode;
        if (flMask & ABB_SET)           d->usSet        = s->usSet;
        if (flMask & ABB_SYMBOL)        d->usSymbol     = s->usSymbol;
        if (flMask & ABB_REF_POINT)     d->ptlRefPoint  = s->ptlRefPoint;
        break;
    }
    default: {
        const IMAGEBUNDLE *s = (const IMAGEBUNDLE *)pFrom;
        IMAGEBUNDLE       *d = (IMAGEBUNDLE *)pTo;
        if (flMask & IBB_COLOR)         d->lColor       = s->lColor;
        if (flMask & IBB_BACK_COLOR)    d->lBackColor   = s->lBackColor;
        if (flMask & IBB_MIX_MODE)      d->usMixMode    = s->usMixMode;
        if (flMask & IBB_BACK_MIX_MODE) d->usBackMixMode = s->usBackMixMode;
        break;
    }
    }
}

/*!
 * GreGetAttributes semantics: the selected fields are copied, the other
 * fields of the destination are filled with the poison value.
 */
static void BundleGet(LONG lPrim, ULONG flMask, const void *pFrom, void *pTo)
{
    memset(pTo, MOCK_POISON_BYTE, BundleSize(lPrim));
    BundleCopyFields(lPrim, flMask, pFrom, pTo);
}

/*!
 * Apply GreSetAttributes semantics: each attribute named in flAttrs is set
 * to the default value when it is also named in flDefs, otherwise to the
 * value found in the bundle passed by the caller.
 */
static void BundleSet(LONG lPrim, ULONG flDefs, ULONG flAttrs, PBUNDLE pbun)
{
    void  *pCur = (void *)BundleCur(lPrim);
    UCHAR abVal[64];

    /* every bundle must fit the scratch buffer below (compile-time check) */
    {
        typedef char MOCK_BUNDLES_FIT_IN_64_BYTES[
            (sizeof(CHARBUNDLE)   <= 64 && sizeof(LINEBUNDLE)   <= 64 &&
             sizeof(MARKERBUNDLE) <= 64 && sizeof(AREABUNDLE)   <= 64 &&
             sizeof(IMAGEBUNDLE)  <= 64) ? 1 : -1];
        (void)sizeof(MOCK_BUNDLES_FIT_IN_64_BYTES);
    }

    /* fields the parser did not fill are made deterministic */
    BundleCopyFields(lPrim, ~flAttrs, pCur, pbun);

    BundleCopyFields(lPrim, flAttrs & ~flDefs, pbun, abVal);
    BundleCopyFields(lPrim, flAttrs & ~flDefs, abVal, pCur);
    BundleCopyFields(lPrim, flAttrs & flDefs, BundleDefault(lPrim), pCur);

    *BundleDefs(lPrim) = (*BundleDefs(lPrim) & ~(flAttrs & ~flDefs)) | (flAttrs & flDefs);
}

/* ---- call log --------------------------------------------------------- */
static MOCKCALL *MockRecord(MOCKKIND kind)
{
    MOCKCALL *m;

    if (g_mock.cCalls >= MOCK_MAX_CALLS) {
        g_mock.cDropped++;
        return NULL;
    }
    m = &g_mock.aCall[g_mock.cCalls++];
    memset(m, 0, sizeof(*m));
    m->kind   = kind;
    m->lCount = MOCK_NO_INDEX;
    m->iFirst = MOCK_NO_INDEX;
    return m;
}

/* Remember a point array; returns the index of its first point. */
static LONG MockRecordPoints(const POINTL *pptl, LONG lCount)
{
    LONG i, iFirst;

    if (lCount <= 0 || pptl == NULL) return MOCK_NO_INDEX;
    if (g_mock.cPts + (ULONG)lCount > MOCK_MAX_POINTS) {
        g_mock.cDropped++;
        return MOCK_NO_INDEX;
    }
    iFirst = (LONG)g_mock.cPts;
    for (i = 0; i < lCount; i++)
        g_mock.aptl[g_mock.cPts + (ULONG)i] = pptl[i];
    g_mock.cPts += (ULONG)lCount;
    return iFirst;
}

/* ---- reset and configuration ----------------------------------------- */
static void MockReset(void)
{
    memset(&g_mock, 0, sizeof(g_mock));
    g_mock.cCalls = 0;

    g_mock.lbDef.lColor = 1; g_mock.lbDef.usMixMode = 1; g_mock.lbDef.usBackMixMode = 1;
    g_mock.lbDef.usType = 1; g_mock.lbDef.usEnd = 1; g_mock.lbDef.usJoin = 1;
    g_mock.lbDef.fxWidth = 0x00010000L; g_mock.lbDef.lGeomWidth = 0;
    g_mock.cbDef.lColor = 1; g_mock.cbDef.usMixMode = 1; g_mock.cbDef.usBackMixMode = 1;
    g_mock.cbDef.usSet = 1;  g_mock.cbDef.usDirection = 0; g_mock.cbDef.usPrecision = 0;
    /* default character cell: 12.0 by 14.0 model units */
    g_mock.cbDef.sizfxCell.cx = 12L << 16; g_mock.cbDef.sizfxCell.cy = 14L << 16;
    g_mock.mbDef.lColor = 1; g_mock.mbDef.usMixMode = 1; g_mock.mbDef.usBackMixMode = 1;
    g_mock.mbDef.usSet = 1;  g_mock.mbDef.usSymbol = 1;
    g_mock.abDef.lColor = 1; g_mock.abDef.usMixMode = 1; g_mock.abDef.usBackMixMode = 1;
    g_mock.abDef.usSet = 1;  g_mock.abDef.usSymbol = 1;
    g_mock.ibDef.lColor = 1; g_mock.ibDef.usMixMode = 1; g_mock.ibDef.usBackMixMode = 1;
    /* standard defaults snapshot for GreInitializeAttributes
       (INAT_DEFAULTATTRIBUTES) */
    BundleCopyFields(PRIM_LINE,   BundleFullMask(PRIM_LINE),   &g_mock.lbDef, &g_mock.lbStd);
    BundleCopyFields(PRIM_CHAR,   BundleFullMask(PRIM_CHAR),   &g_mock.cbDef, &g_mock.cbStd);
    BundleCopyFields(PRIM_MARKER, BundleFullMask(PRIM_MARKER), &g_mock.mbDef, &g_mock.mbStd);
    BundleCopyFields(PRIM_AREA,   BundleFullMask(PRIM_AREA),   &g_mock.abDef, &g_mock.abStd);
    BundleCopyFields(PRIM_IMAGE,  BundleFullMask(PRIM_IMAGE),  &g_mock.ibDef, &g_mock.ibStd);

    g_mock.fDefAttrOk = TRUE;
    g_mock.ptlCur.x = MOCK_INIT_X;
    g_mock.ptlCur.y = MOCK_INIT_Y;
    /* arc parameters: current = default = the standard AFP default
       (AFPC GOCA Reference p.124: P=Q=1, R=S=0) */
    g_mock.apDef.lP = 1; g_mock.apDef.lQ = 1; g_mock.apDef.lR = 0; g_mock.apDef.lS = 0;
    g_mock.apStd = g_mock.apDef;
    g_mock.ap    = g_mock.apDef;
    g_mock.errPending = PMERR_OK;

    /* every attribute starts at its drawing default */
    BundleGet(PRIM_LINE,   BundleFullMask(PRIM_LINE),   BundleDefault(PRIM_LINE),   &g_mock.lb);
    BundleGet(PRIM_CHAR,   BundleFullMask(PRIM_CHAR),   BundleDefault(PRIM_CHAR),   &g_mock.cb);
    BundleGet(PRIM_MARKER, BundleFullMask(PRIM_MARKER), BundleDefault(PRIM_MARKER), &g_mock.mb);
    BundleGet(PRIM_AREA,   BundleFullMask(PRIM_AREA),   BundleDefault(PRIM_AREA),   &g_mock.ab);
    BundleGet(PRIM_IMAGE,  BundleFullMask(PRIM_IMAGE),  BundleDefault(PRIM_IMAGE),  &g_mock.ib);
    g_mock.flLineDefs   = BundleFullMask(PRIM_LINE);
    g_mock.flCharDefs   = BundleFullMask(PRIM_CHAR);
    g_mock.flMarkerDefs = BundleFullMask(PRIM_MARKER);
    g_mock.flAreaDefs   = BundleFullMask(PRIM_AREA);
    g_mock.flImageDefs  = BundleFullMask(PRIM_IMAGE);
}

static void MockSetCurPos(LONG x, LONG y)
{
    g_mock.ptlCur.x = x;
    g_mock.ptlCur.y = y;
}

/* ---- GreSetGlobalAttribute helpers ------------------------------------- */
/* pmgpi.h value ranges (watcom os2/pmgpi.h): FM 1, 2, 4..17 (0 = FM_DEFAULT
   is not a settable value, 3 does not exist); BM 1, 2, 4..19; colors: the
   system values -5..-1 (pmgpi.h:559-566) and the index range 0..0x00FFFFFF
   (the PDVT Rc tests reject 0x0fffffffL and 0x12345678L). */
static BOOL MockValidMix(LONG l)
{
    return l == 1 || l == 2 || (l >= 4 && l <= 17);
}

static BOOL MockValidBackMix(LONG l)
{
    return l == 1 || l == 2 || (l >= 4 && l <= 19);
}

static BOOL MockValidColor(LONG l)
{
    /* pmgpi.h:559-566: CLR_FALSE (-5) is the lowest system color */
    return (l >= -5 && l <= -1) || (l >= 0 && l <= 0x00FFFFFFL);
}

/* bundle field selected by an ATYPE_*; BACK_* do not apply to the line
   bundle (PDRREF, GreSetGlobalAttribute) */
static ULONG BundleAttrMask(LONG lPrim, LONG lAttrType)
{
    switch (lAttrType) {
    case ATYPE_COLOR:
        switch (lPrim) {
        case PRIM_LINE:   return LBB_COLOR;
        case PRIM_CHAR:   return CBB_COLOR;
        case PRIM_MARKER: return MBB_COLOR;
        case PRIM_AREA:   return ABB_COLOR;
        default:          return IBB_COLOR;
        }
    case ATYPE_BACK_COLOR:
        if (lPrim == PRIM_LINE) return 0;
        switch (lPrim) {
        case PRIM_CHAR:   return CBB_BACK_COLOR;
        case PRIM_MARKER: return MBB_BACK_COLOR;
        case PRIM_AREA:   return ABB_BACK_COLOR;
        default:          return IBB_BACK_COLOR;
        }
    case ATYPE_MIX_MODE:
        switch (lPrim) {
        case PRIM_LINE:   return LBB_MIX_MODE;
        case PRIM_CHAR:   return CBB_MIX_MODE;
        case PRIM_MARKER: return MBB_MIX_MODE;
        case PRIM_AREA:   return ABB_MIX_MODE;
        default:          return IBB_MIX_MODE;
        }
    default: /* ATYPE_BACK_MIX_MODE */
        if (lPrim == PRIM_LINE) return 0;
        switch (lPrim) {
        case PRIM_CHAR:   return CBB_BACK_MIX_MODE;
        case PRIM_MARKER: return MBB_BACK_MIX_MODE;
        case PRIM_AREA:   return ABB_BACK_MIX_MODE;
        default:          return IBB_BACK_MIX_MODE;
        }
    }
}

/* write one attribute value into a bundle buffer */
static void MockPutAttrValue(LONG lPrim, LONG lAttrType, void *pBun, LONG lValue)
{
    switch (lPrim) {
    case PRIM_LINE: {
        LINEBUNDLE *d = (LINEBUNDLE *)pBun;
        if (lAttrType == ATYPE_COLOR)   d->lColor    = lValue;
        else                            d->usMixMode = (USHORT)lValue;
        break;
    }
    case PRIM_CHAR: {
        CHARBUNDLE *d = (CHARBUNDLE *)pBun;
        if (lAttrType == ATYPE_COLOR)           d->lColor        = lValue;
        else if (lAttrType == ATYPE_BACK_COLOR) d->lBackColor    = lValue;
        else if (lAttrType == ATYPE_MIX_MODE)   d->usMixMode     = (USHORT)lValue;
        else                                    d->usBackMixMode = (USHORT)lValue;
        break;
    }
    case PRIM_MARKER: {
        MARKERBUNDLE *d = (MARKERBUNDLE *)pBun;
        if (lAttrType == ATYPE_COLOR)           d->lColor        = lValue;
        else if (lAttrType == ATYPE_BACK_COLOR) d->lBackColor    = lValue;
        else if (lAttrType == ATYPE_MIX_MODE)   d->usMixMode     = (USHORT)lValue;
        else                                    d->usBackMixMode = (USHORT)lValue;
        break;
    }
    case PRIM_AREA: {
        AREABUNDLE *d = (AREABUNDLE *)pBun;
        if (lAttrType == ATYPE_COLOR)           d->lColor        = lValue;
        else if (lAttrType == ATYPE_BACK_COLOR) d->lBackColor    = lValue;
        else if (lAttrType == ATYPE_MIX_MODE)   d->usMixMode     = (USHORT)lValue;
        else                                    d->usBackMixMode = (USHORT)lValue;
        break;
    }
    default: {
        IMAGEBUNDLE *d = (IMAGEBUNDLE *)pBun;
        if (lAttrType == ATYPE_COLOR)           d->lColor        = lValue;
        else if (lAttrType == ATYPE_BACK_COLOR) d->lBackColor    = lValue;
        else if (lAttrType == ATYPE_MIX_MODE)   d->usMixMode     = (USHORT)lValue;
        else                                    d->usBackMixMode = (USHORT)lValue;
        break;
    }
    }
}

/* ---- Gre* implementations --------------------------------------------- */
static LONG MockGreGetAttributes(HDC hdc, ULONG lPrim, ULONG flMask, PBUNDLE pbun)
{
    MOCKCALL *m = MockRecord(MK_GETATTR);
    (void)hdc;
    if (m) {
        m->lPrim = lPrim;
        m->fl    = flMask;
    }
    BundleGet(lPrim, flMask, BundleCur(lPrim), pbun);
    return (LONG)(*BundleDefs(lPrim) & flMask);
}

static BOOL MockGreSetAttributes(HDC hdc, ULONG lPrim, ULONG flDefs, ULONG flAttrs, PBUNDLE pbun)
{
    MOCKCALL *m = MockRecord(MK_SETATTR);
    (void)hdc;
    if (m) {
        m->lPrim = lPrim;
        m->fl    = flDefs;
        m->fl2   = flAttrs;
        BundleGet(lPrim, flAttrs, pbun, &m->u);
    }
    BundleSet(lPrim, flDefs, flAttrs, pbun);
    return TRUE;
}

static BOOL MockGreGetDefaultAttributes(HDC hdc, ULONG lPrim, ULONG flMask, PBUNDLE pbun)
{
    MOCKCALL *m = MockRecord(MK_GETDEFATTR);
    (void)hdc;
    if (m) {
        m->lPrim = lPrim;
        m->fl    = flMask;
    }
    if (!g_mock.fDefAttrOk) return FALSE;
    BundleGet(lPrim, flMask, BundleDefault(lPrim), pbun);
    return TRUE;
}

/* PDVT GreSetAndGetDefaultAttrsExh1: writes the masked fields of the
   defaults block; verified by a matching GreGetDefaultAttributes. */
static BOOL MockGreSetDefaultAttributes(HDC hdc, ULONG lPrim, ULONG flMask, PBUNDLE pbun)
{
    MOCKCALL *m = MockRecord(MK_SETDEFATTR);
    (void)hdc;
    if (m) { m->lPrim = lPrim; m->fl = flMask; }
    if (lPrim < PRIM_LINE || lPrim > PRIM_IMAGE || pbun == NULL) return FALSE;
    BundleCopyFields(lPrim, flMask, pbun, (void *)BundleDefault(lPrim));
    return TRUE;
}

/* PDRREF: INAT_DEFAULTATTRIBUTES resets the defaults block to the standard
   values, INAT_CURRENTATTRIBUTES resets the current attributes to the
   defaults block; when both are set, INAT_DEFAULTATTRIBUTES is processed
   first.  Unknown option bits are rejected (PDVT: PMERR_INV_RESET_OPTIONS). */
static BOOL MockGreInitializeAttributes(HDC hdc, ULONG flOptions)
{
    LONG  lPrim;
    ULONG flFull;
    MOCKCALL *m = MockRecord(MK_INITATTR);

    (void)hdc;
    if (m) m->fl = flOptions;
    if (flOptions & ~(ULONG)(INAT_DEFAULTATTRIBUTES | INAT_CURRENTATTRIBUTES))
        return FALSE;
    if (flOptions & INAT_DEFAULTATTRIBUTES) {
        BundleCopyFields(PRIM_LINE,   BundleFullMask(PRIM_LINE),   &g_mock.lbStd, &g_mock.lbDef);
        BundleCopyFields(PRIM_CHAR,   BundleFullMask(PRIM_CHAR),   &g_mock.cbStd, &g_mock.cbDef);
        BundleCopyFields(PRIM_MARKER, BundleFullMask(PRIM_MARKER), &g_mock.mbStd, &g_mock.mbDef);
        BundleCopyFields(PRIM_AREA,   BundleFullMask(PRIM_AREA),   &g_mock.abStd, &g_mock.abDef);
        BundleCopyFields(PRIM_IMAGE,  BundleFullMask(PRIM_IMAGE),  &g_mock.ibStd, &g_mock.ibDef);
    }
    if (flOptions & INAT_CURRENTATTRIBUTES) {
        for (lPrim = PRIM_LINE; lPrim <= PRIM_IMAGE; lPrim++) {
            flFull = BundleFullMask(lPrim);
            BundleCopyFields(lPrim, flFull, BundleDefault(lPrim),
                             (void *)BundleCur(lPrim));
            *BundleDefs(lPrim) = flFull;
        }
    }
    return TRUE;
}

/* PDRREF + PDVT (GreSetGlobalAttributeExh / Rc): the value is written to
   all five bundles, BACK_COLOR / BACK_MIX_MODE do not apply to the line
   bundle; GATTR_DEFAULT restores the default instead of lAttribute; unknown
   option bits, unknown types and out-of-range values are rejected. */
static BOOL MockGreSetGlobalAttribute(HDC hdc, ULONG lAttrType, LONG lAttribute,
                                    ULONG flOptions)
{
    LONG  lPrim;
    LONG  lValue = lAttribute;
    ULONG flField, flFull;
    UCHAR abTmp[64];
    MOCKCALL *m = MockRecord(MK_GLOBALATTR);

    (void)hdc;
    if (m) {
        m->lPrim  = lAttrType;
        m->fl     = flOptions;
        m->lValue = lAttribute;
    }
    switch (lAttrType) {
    case ATYPE_COLOR:
    case ATYPE_BACK_COLOR:
    case ATYPE_MIX_MODE:
    case ATYPE_BACK_MIX_MODE:
        break;
    default:
        return FALSE;
    }
    if (flOptions & ~(ULONG)GATTR_DEFAULT) return FALSE;
    if (flOptions & GATTR_DEFAULT) {
        switch (lAttrType) {
        case ATYPE_COLOR:      lValue = g_mock.lbDef.lColor;      break;
        case ATYPE_BACK_COLOR: lValue = g_mock.cbDef.lBackColor;  break;
        case ATYPE_MIX_MODE:   lValue = g_mock.lbDef.usMixMode;   break;
        default:               lValue = g_mock.cbDef.usBackMixMode; break;
        }
    } else {
        switch (lAttrType) {
        case ATYPE_COLOR:
        case ATYPE_BACK_COLOR:
            if (!MockValidColor(lValue)) return FALSE;
            break;
        case ATYPE_MIX_MODE:
            if (!MockValidMix(lValue)) return FALSE;
            break;
        default:
            if (!MockValidBackMix(lValue)) return FALSE;
            break;
        }
    }
    for (lPrim = PRIM_LINE; lPrim <= PRIM_IMAGE; lPrim++) {
        flField = BundleAttrMask(lPrim, lAttrType);
        if (flField == 0) continue;         /* BACK_* and the line bundle */
        flFull = BundleFullMask(lPrim);
        BundleCopyFields(lPrim, flFull, BundleCur(lPrim), abTmp);
        MockPutAttrValue(lPrim, lAttrType, abTmp, lValue);
        BundleSet(lPrim, (flOptions & GATTR_DEFAULT) ? flField : 0, flField, abTmp);
    }
    return TRUE;
}

static BOOL MockGreGetCurrentPosition(HDC hdc, PPOINTL pptl)
{
    MOCKCALL *m = MockRecord(MK_GETCURPOS);
    (void)hdc;
    if (m) m->ptl = g_mock.ptlCur;
    *pptl = g_mock.ptlCur;
    return TRUE;
}

static BOOL MockGreSetCurrentPosition(HDC hdc, PPOINTL pptl)
{
    MOCKCALL *m = MockRecord(MK_SETCURPOS);
    (void)hdc;
    if (m) m->ptl = *pptl;
    g_mock.ptlCur = *pptl;
    return TRUE;
}

static BOOL MockGreGetArcParameters(HDC hdc, PARCPARAMS parcp)
{
    MOCKCALL *m = MockRecord(MK_GETARC);
    (void)hdc;
    if (m) m->u.ap = g_mock.ap;
    *parcp = g_mock.ap;
    return TRUE;
}

static BOOL MockGreSetArcParameters(HDC hdc, PARCPARAMS parcp)
{
    MOCKCALL *m = MockRecord(MK_SETARC);
    (void)hdc;
    if (m) m->u.ap = *parcp;
    g_mock.ap = *parcp;
    return TRUE;
}

/* PDVT GreArcRc shows GreSetArcParameters does not validate the arc
   parameters (lP = lQ = 0xFFFFFF is accepted; PMERR_COORDINATE_OVERFLOW
   comes at drawing time), so the mock copies blindly as well. */
static BOOL MockGreGetDefaultArcParameters(HDC hdc, PARCPARAMS parcp)
{
    MOCKCALL *m = MockRecord(MK_GETDEFARC);
    (void)hdc;
    if (m) m->u.ap = g_mock.apDef;
    if (parcp == NULL) return FALSE;
    *parcp = g_mock.apDef;
    return TRUE;
}

static BOOL MockGreSetDefaultArcParameters(HDC hdc, PARCPARAMS parcp)
{
    MOCKCALL *m = MockRecord(MK_SETDEFARC);
    (void)hdc;
    if (m) m->u.ap = *parcp;
    if (parcp == NULL) return FALSE;
    g_mock.apDef = *parcp;
    return TRUE;
}

/* PDRREF GrePolySpline / GrePolyFillet: a count of 0 is a successful no-op
   ("the handling routine does nothing and returns Successful"); a negative
   count posts PMERR_INV_LENGTH_OR_COUNT - the PDVT Rc test (GREARCR.C)
   passes 0xFFFFFFFFL and expects that error.  GrePolySpline takes groups of
   three points per cubic Bezier (PM reference); the parser only calls it
   with multiples of 3 (GCBEZ/GCCBEZ), so the check is protective.
   GrePolyFillet accepts any positive count: AFPC p.106 "when only two
   points are supplied, a straight line results", so the single end point
   the parser passes for GCFLT is a straight line, not an error. */
static BOOL MockValidCurveCount(LONG lCount, LONG lGroup)
{
    if (lCount == 0) return TRUE;
    if (lCount < 0 || lCount % lGroup != 0) {
        g_mock.errPending = PMERR_INV_LENGTH_OR_COUNT;
        return FALSE;
    }
    return TRUE;
}

/* Polyline family: the line starts at the current position, the current
   position ends at the last point of the array (PM Reference).  A count of
   0 is a successful no-op and returns GPI_OK (not 0 = GPI_ERROR). */
static LONG MockPoly(MOCKKIND kind, HDC hdc, PPOINTL pptl, LONG lCount)
{
    MOCKCALL *m = MockRecord(kind);
    (void)hdc;
    if (m) {
        m->lCount = lCount;
        m->iFirst = MockRecordPoints(pptl, lCount);
    }
    if (lCount > 0 && pptl) g_mock.ptlCur = pptl[lCount - 1];
    return lCount > 0 ? lCount : (LONG)GPI_OK;
}

static LONG MockGrePolyLine(HDC hdc, PPOINTL pptl, LONG lCount)
{
    return MockPoly(MK_POLYLINE, hdc, pptl, lCount);
}

static LONG MockGrePolyMarker(HDC hdc, PPOINTL pptl, LONG lCount)
{
    return MockPoly(MK_POLYMARKER, hdc, pptl, lCount);
}

static LONG MockGrePolySpline(HDC hdc, PPOINTL pptl, LONG lCount)
{
    if (!MockValidCurveCount(lCount, 3)) return GPI_ERROR;
    return MockPoly(MK_SPLINE, hdc, pptl, lCount);
}

static LONG MockGrePolyFillet(HDC hdc, PPOINTL pptl, LONG lCount)
{
    if (!MockValidCurveCount(lCount, 1)) return GPI_ERROR;
    return MockPoly(MK_FILLET, hdc, pptl, lCount);
}

static void MockCopyString(CHAR *ach, LONG lCount, const CHAR *pch);

static INT MockGrePolyFilletSharp(HDC hdc, PPOINTL pptl, LONG lCount, FIXED *pfxSharpness)
{
    if (!MockValidCurveCount(lCount, 1)) return GPI_ERROR;
    /* the sharpness array is not recorded: the rows pin the point set only */
    (void)pfxSharpness;
    return MockPoly(MK_FILLETS, hdc, pptl, lCount);
}

static INT MockGreEscape(HDC hdc, LONG lEscape, LONG lInCount, PBYTE pInBuf,
                       PLONG plOutCount, PBYTE pOutBuf)
{
    MOCKCALL *m = MockRecord(MK_ESCAPE);

    (void)hdc; (void)plOutCount; (void)pOutBuf;
    if (m) {
        m->lValue = lEscape;
        m->lCount = lInCount;
        MockCopyString(m->ach, lInCount, (const CHAR *)pInBuf);
    }
    return TRUE;
}

static void MockCopyString(CHAR *ach, LONG lCount, const CHAR *pch)
{
    LONG i;
    for (i = 0; i < lCount && i < MOCK_MAX_TEXT && pch; i++) ach[i] = pch[i];
}

static LONG MockGreCharString(HDC hdc, LONG lCount, PCH pchString)
{
    MOCKCALL *m = MockRecord(MK_CHARSTRING);
    (void)hdc;
    if (m) {
        m->lCount = lCount;
        m->ptl    = g_mock.ptlCur;
        MockCopyString(m->ach, lCount, pchString);
    }
    if (lCount > 0) g_mock.ptlCur.x += lCount;    /* one unit per character */
    return lCount;
}

static LONG MockGreCharStringPos(HDC hdc, PPOINTL pptlStart, PRECTL prclClip,
                               ULONG flOptions, LONG lCount, PCH pchString,
                               PLONG plAdx, PCSP_INFO pcsdInfo)
{
    MOCKCALL *m = MockRecord(MK_CHARSTRPOS);
    LONG i;
    (void)hdc; (void)pcsdInfo;
    if (m) {
        m->lCount = lCount;
        /* without CHS_START_XY the string is drawn at the current position */
        m->ptl    = (flOptions & CHS_START_XY) ? *pptlStart : g_mock.ptlCur;
        m->fl     = (ULONG)flOptions;
        m->fClip  = (prclClip != NULL);
        if (prclClip) m->rcl = *prclClip;
        m->fAdx  = (plAdx != NULL);
        MockCopyString(m->ach, lCount, pchString);
        for (i = 0; plAdx && i < lCount && i < MOCK_MAX_TEXT; i++)
            m->alX[i] = plAdx[i];
    }
    if (lCount > 0) {
        /* CHS_START_XY: the string starts at the given point */
        if (flOptions & CHS_START_XY) g_mock.ptlCur = *pptlStart;
        /* CHS_LEAVEPOS: the current position stays at the start of the string */
        if (!(flOptions & CHS_LEAVEPOS)) g_mock.ptlCur.x += lCount;   /* one unit per character */
    }
    return lCount;
}

static INT MockBox(MOCKKIND kind, HDC hdc, PBOXPARAMS pbox)
{
    MOCKCALL *m = MockRecord(kind);
    (void)hdc;
    if (m) {
        m->ptl  = pbox->ptl;
        m->sizl = pbox->sizl;
    }
    return TRUE;      /* the box leaves the current position unchanged */
}

static INT MockGreBoxBoth(HDC hdc, PBOXPARAMS pbox_parms)
{
    return MockBox(MK_BOXBOTH, hdc, pbox_parms);
}

static LONG MockGreBoxBoundary(HDC hdc, PBOXPARAMS pbox_parms)
{
    return MockBox(MK_BOXBOUND, hdc, pbox_parms);
}

static INT MockGreBoxInterior(HDC hdc, PBOXPARAMS pbox_parms)
{
    return MockBox(MK_BOXINT, hdc, pbox_parms);
}

/* PDRREF GrePartialArc / GreFullArcBoundary: the multiplier is a FIXED 16.16
   value whose integer portion has an implementation limit of 255 and must
   not be negative (PMERR_INV_MULTIPLIER); the angles must be positive
   (PMERR_INV_ANGLE_PARM - the PDVT Rc test rejects MAKEFIXED(0xFFFFFF,0);
   the GOCA range caps the integer degrees at 32767, AFPC p.119). */
static BOOL MockValidArcArgs(FIXED fxMult, FIXED fxStart, FIXED fxSweep)
{
    if (fxMult < 0 || (fxMult >> 16) > 255) return FALSE;
    if (fxStart < 0 || (fxStart >> 16) > 32767) return FALSE;
    if (fxSweep < 0 || (fxSweep >> 16) > 32767) return FALSE;
    return TRUE;
}

/* AFPC GOCA Reference p.23: the arc parameters map the unit circle to the
   ellipse by X' = P*X + R*Y, Y' = S*X + Q*Y; p.119: the partial arc ends on
   that ellipse at the end angle (start + sweep), scaled by the multiplier.
   The mock rounds the endpoint to the nearest unit. */
static void MockArcEndpoint(const ARCPARAMS *pap, const POINTL *pptlCenter,
                            FIXED fxMult, FIXED fxStart, FIXED fxSweep,
                            POINTL *pptlEnd)
{
    double dM   = fxMult / 65536.0;                                   /* FIXED 16.16 */
    double dRad = ((fxStart + fxSweep) / 65536.0) * (3.14159265358979 / 180.0);
    double dX   = ((double)pap->lP * cos(dRad) + (double)pap->lR * sin(dRad)) * dM;
    double dY   = ((double)pap->lS * cos(dRad) + (double)pap->lQ * sin(dRad)) * dM;

    pptlEnd->x = pptlCenter->x + (LONG)(dX >= 0 ? dX + 0.5 : dX - 0.5);
    pptlEnd->y = pptlCenter->y + (LONG)(dY >= 0 ? dY + 0.5 : dY - 0.5);
}

static LONG MockGrePartialArc(HDC hdc, PPOINTL pptlCenter, FIXED fxMult,
                            FIXED fxStart, FIXED fxSweep)
{
    MOCKCALL *m = MockRecord(MK_PARC);
    (void)hdc;
    if (m) {
        m->ptl    = *pptlCenter;
        m->fx[0]  = fxMult;
        m->fx[1]  = fxStart;
        m->fx[2]  = fxSweep;
    }
    if (!MockValidArcArgs(fxMult, fxStart, fxSweep)) {
        g_mock.errPending = (fxMult < 0 || (fxMult >> 16) > 255)
                            ? PMERR_INV_MULTIPLIER : PMERR_INV_ANGLE_PARM;
        return GPI_ERROR;
    }
    /* AFPC GOCA Reference p.119: "The current position is moved to the
       endpoint of the arc."  GreFullArcxxx do not affect it (PDRREF). */
    MockArcEndpoint(&g_mock.ap, pptlCenter, fxMult, fxStart, fxSweep,
                    &g_mock.ptlCur);
    return GPI_OK;
}

static INT MockGreFullArcBoundary(HDC hdc, FIXED fxMult)
{
    MOCKCALL *m = MockRecord(MK_FULLARC);
    (void)hdc;
    if (m) m->fx[0] = fxMult;
    /* PDRREF GreFullArcBoundary: same 255 implementation limit, must not be
       negative; the full arc is centred on the current position and does
       not affect it. */
    if (fxMult < 0 || (fxMult >> 16) > 255) {
        g_mock.errPending = PMERR_INV_MULTIPLIER;
        return (INT)GPI_ERROR;
    }
    return (INT)GPI_OK;
}

static INT MockGreBeginArea(HDC hdc, ULONG flFlags)
{
    MOCKCALL *m = MockRecord(MK_BEGINAREA);
    (void)hdc;
    if (m) m->fl = flFlags;
    /* the engine rejects a nested Begin Area (PMERR_ALREADY_IN_AREA, W3) */
    if (g_mock.fInArea) {
        g_mock.errPending = PMERR_ALREADY_IN_AREA;
        return FALSE;
    }
    g_mock.fInArea = TRUE;
    g_mock.flArea  = flFlags;
    return TRUE;
}

static INT MockGreEndArea(HDC hdc, ULONG flFlags)
{
    MOCKCALL *m = MockRecord(MK_ENDAREA);
    (void)hdc;
    if (m) m->fl = flFlags;
    /* the engine rejects an End Area without a Begin Area
       (PMERR_NOT_IN_AREA, W3) */
    if (!g_mock.fInArea) {
        g_mock.errPending = PMERR_NOT_IN_AREA;
        return FALSE;
    }
    g_mock.fInArea = FALSE;
    return TRUE;
}

/* WinGetLastError reads and clears the pending error the last failed
   Gre* call posted (stub/F_platform.h declares it; the parser TU links
   against this definition). */

/* ---- paths: recorded, no state ---------------------------------------- */
static BOOL MockGreBeginPath(HDC hdc, LONG lIdPath)
{
    MOCKCALL *m = MockRecord(MK_BEGINPATH);
    (void)hdc;
    if (m) { m->fl = (ULONG)lIdPath; m->lCount = lIdPath; }
    return TRUE;
}

static BOOL MockGreEndPath(HDC hdc, ULONG flOptions)
{
    MOCKCALL *m = MockRecord(MK_ENDPATH);
    (void)hdc;
    if (m) m->fl = flOptions;
    return TRUE;
}

static BOOL MockGreCloseFigure(HDC hdc)
{
    MOCKCALL *m = MockRecord(MK_CLOSEFIG);
    (void)hdc;
    return TRUE;
}

static BOOL MockGreFillPath(HDC hdc, ULONG idPath, ULONG flOptions)
{
    MOCKCALL *m = MockRecord(MK_FILLPATH);
    (void)hdc;
    if (m) { m->fl = flOptions; m->lCount = (LONG)idPath; }
    return TRUE;
}

static BOOL MockGreOutlinePath(HDC hdc, ULONG idPath, ULONG flOptions)
{
    MOCKCALL *m = MockRecord(MK_OUTLINEPATH);
    (void)hdc;
    if (m) { m->fl = flOptions; m->lCount = (LONG)idPath; }
    return TRUE;
}

static BOOL MockGreModifyPath(HDC hdc, ULONG idPath, ULONG flOptions)
{
    MOCKCALL *m = MockRecord(MK_MODIFYPATH);
    (void)hdc;
    if (m) { m->fl = flOptions; m->lCount = (LONG)idPath; }
    return TRUE;
}

/* GreDrawBits renders the accumulated image buffer; the tests only count and
   locate the call, so the buffer is not copied and the bitmap info pointer is
   not inspected.  The four rectangle points are recorded like any point
   array; the current position is left unchanged (PM Reference). */
static LONG MockGreDrawBits(HDC hdc, PBYTE pbBuffer, PBITMAPINFO pbmi,
                          LONG lFormat, PPOINTL aptl, LONG lRop, ULONG flOps)
{
    MOCKCALL *m = MockRecord(MK_DRAWBITS);
    (void)hdc; (void)pbmi; (void)flOps;
    if (m) {
        m->pvBits  = pbBuffer;
        m->lFormat = lFormat;
        m->lRop    = lRop;
        m->lCount  = 4;
        m->iFirst  = MockRecordPoints(aptl, 4);
    }
    return 1;
}

/* ---- query helpers for the tests -------------------------------------- */
static ULONG MockCount(MOCKKIND kind)
{
    ULONG i, n = 0;
    for (i = 0; i < g_mock.cCalls; i++)
        if (g_mock.aCall[i].kind == kind) n++;
    return n;
}

/* n-th call of a kind (0-based), NULL when absent. */
static const MOCKCALL *MockFind(MOCKKIND kind, ULONG n)
{
    ULONG i;
    for (i = 0; i < g_mock.cCalls; i++)
        if (g_mock.aCall[i].kind == kind && n-- == 0)
            return &g_mock.aCall[i];
    return NULL;
}

/* The only call of a kind: NULL when absent or not unique. */
static const MOCKCALL *MockOnly(MOCKKIND kind)
{
    if (MockCount(kind) != 1) return NULL;
    return MockFind(kind, 0);
}

static const POINTL *MockPoint(const MOCKCALL *m, LONG i)
{
    if (!m || m->iFirst < 0 || i >= m->lCount) return NULL;
    return &g_mock.aptl[m->iFirst + i];
}

/* ---- the production Gre32EntryN entry points --------------------------- */
/* The mock defines the entry points that pmddim.h declares (its macros
   expand every Gre* call to one of these), so the parser calls arrive
   here exactly as they would arrive in PMGRE.  The reserved 0L argument
   of the macros is the slot before the ordinal; the ordinal selects the
   case.  An unscripted ordinal returns 0. */
#ifdef __cplusplus
extern "C" {
#endif

ERRORID APIENTRY WinGetLastError(HAB hab)
{
    ERRORID errid = g_mock.errPending;
    (void)hab;
    g_mock.errPending = PMERR_OK;
    return errid;
}

ULONG APIENTRY Gre32Entry2(ULONG a1, ULONG a2)
{
    (void)a1; (void)a2; return 0;
}

ULONG APIENTRY Gre32Entry3(ULONG a1, ULONG a2, ULONG ord)
{
    (void)a2;
    switch (ord) {
    case NGreCloseFigure:          return (ULONG)MockGreCloseFigure((HDC)a1);
    default:                       return 0;
    }
}

ULONG APIENTRY Gre32Entry4(ULONG a1, ULONG a2, ULONG a3, ULONG ord)
{
    (void)a3;
    switch (ord) {
    case NGreGetCurrentPosition:   return (ULONG)MockGreGetCurrentPosition((HDC)a1, (PPOINTL)a2);
    case NGreSetCurrentPosition:   return (ULONG)MockGreSetCurrentPosition((HDC)a1, (PPOINTL)a2);
    case NGreGetArcParameters:     return (ULONG)MockGreGetArcParameters((HDC)a1, (PARCPARAMS)a2);
    case NGreSetArcParameters:     return (ULONG)MockGreSetArcParameters((HDC)a1, (PARCPARAMS)a2);
    case NGreGetDefaultArcParameters: return (ULONG)MockGreGetDefaultArcParameters((HDC)a1, (PARCPARAMS)a2);
    case NGreSetDefaultArcParameters: return (ULONG)MockGreSetDefaultArcParameters((HDC)a1, (PARCPARAMS)a2);
    case NGreBoxBoth:              return (ULONG)MockGreBoxBoth((HDC)a1, (PBOXPARAMS)a2);
    case NGreBoxBoundary:          return (ULONG)MockGreBoxBoundary((HDC)a1, (PBOXPARAMS)a2);
    case NGreBoxInterior:          return (ULONG)MockGreBoxInterior((HDC)a1, (PBOXPARAMS)a2);
    case NGreFullArcBoundary:      return (ULONG)MockGreFullArcBoundary((HDC)a1, (FIXED)a2);
    case NGreBeginArea:            return (ULONG)MockGreBeginArea((HDC)a1, a2);
    case NGreEndArea:              return (ULONG)MockGreEndArea((HDC)a1, a2);
    case NGreBeginPath:            return (ULONG)MockGreBeginPath((HDC)a1, (LONG)a2);
    case NGreEndPath:              return (ULONG)MockGreEndPath((HDC)a1, a2);
    case NGreInitializeAttributes: return (ULONG)MockGreInitializeAttributes((HDC)a1, a2);
    default:                       return 0;
    }
}

ULONG APIENTRY Gre32Entry5(ULONG a1, ULONG a2, ULONG a3, ULONG a4, ULONG ord)
{
    (void)a4;
    switch (ord) {
    case NGrePolyLine:             return (ULONG)MockGrePolyLine((HDC)a1, (PPOINTL)a2, (LONG)a3);
    case NGrePolyMarker:           return (ULONG)MockGrePolyMarker((HDC)a1, (PPOINTL)a2, (LONG)a3);
    case NGrePolySpline:           return (ULONG)MockGrePolySpline((HDC)a1, (PPOINTL)a2, (LONG)a3);
    case NGrePolyFillet:           return (ULONG)MockGrePolyFillet((HDC)a1, (PPOINTL)a2, (LONG)a3);
    case NGreCharString:           return (ULONG)MockGreCharString((HDC)a1, (LONG)a2, (PCH)a3);
    case NGreFillPath:             return (ULONG)MockGreFillPath((HDC)a1, a2, a3);
    case NGreOutlinePath:          return (ULONG)MockGreOutlinePath((HDC)a1, a2, a3);
    case NGreModifyPath:           return (ULONG)MockGreModifyPath((HDC)a1, (LONG)a2, a3);
    default:                       return 0;
    }
}

ULONG APIENTRY Gre32Entry6(ULONG a1, ULONG a2, ULONG a3, ULONG a4,
                           ULONG a5, ULONG ord)
{
    (void)a5;
    switch (ord) {
    case NGreGetAttributes:        return (ULONG)MockGreGetAttributes((HDC)a1, a2, a3, (PBUNDLE)a4);
    case NGreSetGlobalAttribute:   return (ULONG)MockGreSetGlobalAttribute((HDC)a1, a2, (LONG)a3, a4);
    case NGrePolyFilletSharp:      return (ULONG)MockGrePolyFilletSharp((HDC)a1, (PPOINTL)a2, (LONG)a3, (PFIXED)a4);
    case NGreGetDefaultAttributes: return (ULONG)MockGreGetDefaultAttributes((HDC)a1, a2, a3, (PBUNDLE)a4);
    case NGreSetDefaultAttributes: return (ULONG)MockGreSetDefaultAttributes((HDC)a1, a2, a3, (PBUNDLE)a4);
    default:                       return 0;
    }
}

ULONG APIENTRY Gre32Entry7(ULONG a1, ULONG a2, ULONG a3, ULONG a4,
                           ULONG a5, ULONG a6, ULONG ord)
{
    (void)a6;
    switch (ord) {
    case NGreSetAttributes:        return (ULONG)MockGreSetAttributes((HDC)a1, a2, a3, a4, (PBUNDLE)a5);
    case NGrePartialArc:           return (ULONG)MockGrePartialArc((HDC)a1, (PPOINTL)a2, (FIXED)a3, (FIXED)a4, (FIXED)a5);
    default:                       return 0;
    }
}

ULONG APIENTRY Gre32Entry8(ULONG a1, ULONG a2, ULONG a3, ULONG a4,
                           ULONG a5, ULONG a6, ULONG a7, ULONG ord)
{
    (void)a7;
    switch (ord) {
    case NGreEscape:               return (ULONG)MockGreEscape((HDC)a1, (LONG)a2, (LONG)a3, (PBYTE)a4, (PLONG)a5, (PBYTE)a6);
    default:                       return 0;
    }
}

ULONG APIENTRY Gre32Entry9(ULONG a1, ULONG a2, ULONG a3, ULONG a4,
                           ULONG a5, ULONG a6, ULONG a7, ULONG a8,
                           ULONG ord)
{
    (void)a8;
    switch (ord) {
    case NGreDrawBits:             return (ULONG)MockGreDrawBits((HDC)a1, (PBYTE)a2, (PBITMAPINFO)a3, (LONG)a4, (PPOINTL)a5, (LONG)a6, a7);
    default:                       return 0;
    }
}

ULONG APIENTRY Gre32Entry10(ULONG a1, ULONG a2, ULONG a3, ULONG a4,
                            ULONG a5, ULONG a6, ULONG a7, ULONG a8,
                            ULONG a9, ULONG ord)
{
    (void)a9;
    switch (ord) {
    case NGreCharStringPos:        return (ULONG)MockGreCharStringPos((HDC)a1, (PPOINTL)a2, (PRECTL)a3, a4, (LONG)a5, (PCH)a6, (PLONG)a7, (PCSP_INFO)a8);
    default:                       return 0;
    }
}

#ifdef __cplusplus
}
#endif

#endif /* GOCA_TEST_MOCK_H */
