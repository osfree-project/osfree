/*!
 * @file goca_thunk_protos.h
 * @brief Plain prototypes of the Gre* calls the parser makes.
 *
 * Included by goca_thunk_shim.h only when the authentic pmddim.h is in
 * effect (its Gre32EntryN thunk macros are detected); with the stub
 * headers of the hostless build the stub has already declared the same
 * functions and the file is skipped.  The signatures are copied
 * verbatim from stub/pmddi.h, which derives them from the argument
 * casts of the corresponding Gre* macros of pmddim.h.  If the authentic
 * pmddim.h also declares plain functions in some mode, identical
 * redeclaration is legal; a mismatch would surface as a compile error.
 */
#ifndef GOCA_THUNK_PROTOS_H
#define GOCA_THUNK_PROTOS_H

#ifdef __cplusplus
extern "C" {
#endif

LONG  APIENTRY GreGetAttributes(HDC hdc, ULONG lPrim, ULONG flMask, PBUNDLE pbun);
BOOL  APIENTRY GreSetAttributes(HDC hdc, ULONG lPrim, ULONG flDefs, ULONG flAttrs, PBUNDLE pbun);
BOOL  APIENTRY GreGetDefaultAttributes(HDC hdc, ULONG lPrim, ULONG flMask, PBUNDLE pbun);
BOOL  APIENTRY GreSetDefaultAttributes(HDC hdc, ULONG lPrim, ULONG flMask, PBUNDLE pbun);
BOOL  APIENTRY GreInitializeAttributes(HDC hdc, ULONG flOptions);
BOOL  APIENTRY GreSetGlobalAttribute(HDC hdc, ULONG lAttrType, LONG lAttribute,
BOOL  APIENTRY GreGetCurrentPosition(HDC hdc, PPOINTL pptl);
BOOL  APIENTRY GreSetCurrentPosition(HDC hdc, PPOINTL pptl);
BOOL  APIENTRY GreGetArcParameters(HDC hdc, PARCPARAMS parcp);
BOOL  APIENTRY GreSetArcParameters(HDC hdc, PARCPARAMS parcp);
BOOL  APIENTRY GreGetDefaultArcParameters(HDC hdc, PARCPARAMS parcp);
BOOL  APIENTRY GreSetDefaultArcParameters(HDC hdc, PARCPARAMS parcp);
INT   APIENTRY GrePolyLine(HDC hdc, PPOINTL pptl, LONG lCount);
INT   APIENTRY GrePolyMarker(HDC hdc, PPOINTL pptl, LONG lCount);
INT   APIENTRY GrePolySpline(HDC hdc, PPOINTL pptl, LONG lCount);
INT   APIENTRY GrePolyFillet(HDC hdc, PPOINTL pptl, LONG lCount);
INT   APIENTRY GrePolyFilletSharp(HDC hdc, PPOINTL pptl, LONG lCount, FIXED *pfxSharpness);
INT   APIENTRY GreEscape(HDC hdc, LONG lEscape, LONG lInCount, PBYTE pInBuf,
LONG  APIENTRY GrePartialArc(HDC hdc, PPOINTL pptlCenter, FIXED fxMult,
INT   APIENTRY GreFullArcBoundary(HDC hdc, FIXED fxMult);
INT   APIENTRY GreBoxBoth(HDC hdc, PBOXPARAMS pbox_parms);
LONG  APIENTRY GreBoxBoundary(HDC hdc, PBOXPARAMS pbox_parms);
INT   APIENTRY GreBoxInterior(HDC hdc, PBOXPARAMS pbox_parms);
INT   APIENTRY GreCharString(HDC hdc, LONG lCount, PCH pchString);
INT   APIENTRY GreCharStringPos(HDC hdc, PPOINTL pptlStart, PRECTL prclClip,
LONG  APIENTRY GreDrawBits(HDC hdc, PBYTE pbBuffer, PBITMAPINFO pbmi,
INT   APIENTRY GreBeginArea(HDC hdc, ULONG flFlags);
INT   APIENTRY GreEndArea(HDC hdc, ULONG flFlags);
BOOL  APIENTRY GreBeginPath(HDC hdc, LONG lIdPath);
BOOL  APIENTRY GreEndPath(HDC hdc, ULONG flOptions);
BOOL  APIENTRY GreCloseFigure(HDC hdc);
BOOL  APIENTRY GreFillPath(HDC hdc, ULONG idPath, ULONG flOptions);
BOOL  APIENTRY GreOutlinePath(HDC hdc, ULONG idPath, ULONG flOptions);
BOOL  APIENTRY GreModifyPath(HDC hdc, ULONG idPath, ULONG flOptions);

#ifdef __cplusplus
}
#endif

#endif /* GOCA_THUNK_PROTOS_H */
