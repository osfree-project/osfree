/*!
 * @file goca_thunk_shim.h
 * @brief Makes Gre* plain callable functions in the mock build.
 *
 * Included by test_goca_orders.cpp between goca_parser.hpp and
 * goca_test_mock.h (only when GOCA_TEST_USE_MOCK is defined).  The real
 * IBM pmddim.h defines every Gre* name as a Gre32EntryN thunk macro (for
 * example pmddim.h:4367 "#define GreGetAttributes(a,b,c,d) (LONG)
 * Gre32Entry6(...)"), which would shred both the mock definitions and the
 * parser body compiled into the same translation unit.  Included after the
 * DDI headers, the shim removes the thunk macros and declares the same
 * calls as plain functions (goca_thunk_protos.h), so the mock intercepts
 * them by definition, not by include-path shadowing.
 *
 * No include-path ordering is required.  With the stub headers of the
 * hostless build (stub/ first on the path) no Gre* macro exists and the
 * conditional block below is skipped entirely; with the authentic OS/2
 * headers of the integrated osfree build the macros are removed by the
 * #undef list.  Either way the parser body and the mock end up calling the
 * same plain functions, and the integrated build needs no stub directory
 * on the include path at all.
 */
#ifndef GOCA_THUNK_SHIM_H
#define GOCA_THUNK_SHIM_H

/* The DDI preamble of goca_parser.cpp (lines 10-12), verbatim: the
   authentic F_platform.h gates sections on these, and the parser body
   included below must see the same view of the headers it sees when
   compiled on its own. */
#define INCL_PM
#define INCL_GPIERRORS
#define INCL_DDIDEFS
#include <F_platform.h>
#include "goca_parser.hpp"    /* F_goca.h, then pmddi.h (INCL_GREALL/INCL_DDIMISC) */

#ifdef GreGetAttributes       /* authentic pmddim.h macrofied the Gre* API */
#include "goca_thunk_protos.h"
#undef GreBeginArea
#undef GreBeginPath
#undef GreBoxBoth
#undef GreBoxBoundary
#undef GreBoxInterior
#undef GreCharString
#undef GreCharStringPos
#undef GreCloseFigure
#undef GreDrawBits
#undef GreEndArea
#undef GreEndPath
#undef GreEscape
#undef GreFillPath
#undef GreFullArcBoundary
#undef GreGetArcParameters
#undef GreGetAttributes
#undef GreGetCurrentPosition
#undef GreGetDefaultArcParameters
#undef GreGetDefaultAttributes
#undef GreInitializeAttributes
#undef GreModifyPath
#undef GreOutlinePath
#undef GrePartialArc
#undef GrePolyFillet
#undef GrePolyFilletSharp
#undef GrePolyLine
#undef GrePolyMarker
#undef GrePolySpline
#undef GreSetArcParameters
#undef GreSetAttributes
#undef GreSetCurrentPosition
#undef GreSetDefaultArcParameters
#undef GreSetDefaultAttributes
#undef GreSetGlobalAttribute
#endif

#endif /* GOCA_THUNK_SHIM_H */
