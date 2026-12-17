/*!
 * @file gre.cpp
 * @brief osFree Presentation Manager server Graphics Engine: loads 
 *        presentation driver, dispatches Gre* calls to the driver's
 *        hook table, owns the DC registry.
 *
 * On the first NGreOpenDC:
 *   1. DosLoadModule("GRE2SDL.DLL")
 *   2. DosQueryProcAddr(ordinal 200, "OS2_PM_DRV_ENABLE")
 *   3. pfnEnable(EN_FILL_LDB, &flParams, &flReturns)
 *      -> driver fills flReturns.DispTab (dispatch table) and *flReturns.Flags
 *
 * For every NGreOpenDC / NGreCloseDC / NGreSetDCOwner, gre.cpp handles
 * the DC lifecycle itself (g_greDcs) and calls the driver's
 * EnableDeviceContext / CompleteOpenDC / BeginCloseDC /
 * DisableDeviceContext subfunctions.
 *
 * For every other NGre*, gre.cpp looks up the DC's pInstance and calls
 * the handler from one of two tables, chosen by bit 9 of fnCode
 * (mask 0x0200, the high byte of the low-order word):
 *
 *   - g_tblDriver[256]   for 0x40xx / 0x50xx / 0x60xx / 0x70xx,
 *                        filled by Presentation Driver in FillLogicalDeviceBlock.
 *   - g_tblInternal[256] for 0x02xx / 0x42xx, GRE-internal, never
 *                        forwarded to the driver.
 *
 * The dummy parameter inserted by the pmddim.h macros (the `0L` before
 * fnCode) is replaced with the DC's pInstance.  The driver function
 * signatures in Presentation Friver therefore have one extra ULONG in that position.
 *
 * DENPARAMS, FLParamsLst, FLReturnsLst, PFN_OS2_PM_DRV_ENABLE,
 * APIENTRY and EN_* subfunction codes are declared in pmddi.h.
 */

#include "gre.hpp"

#include <string.h>

/*!
 * @brief Handle to the loaded GRE2SDL.DLL presentation driver module.
 *
 * Zero until the first NGreOpenDC triggers LoadGre2Sdl.  Used by
 * DosFreeModule on shutdown and by DosQueryProcAddr to resolve the
 * OS2_PM_DRV_ENABLE entry point.
 */
HMODULE               g_hmodGre2Sdl   = 0;

/*!
 * @brief Resolved pointer to the driver's OS2_PM_DRV_ENABLE entry point.
 *
 * Obtained via DosQueryProcAddr(ordinal 200) during LoadGre2Sdl.
 * Called with EN_FILL_LDB to fetch the driver's dispatch table, and
 * with the EnableDeviceContext / CompleteOpenDC / BeginCloseDC /
 * DisableDeviceContext subfunctions to manage each DC instance.
 */
PFN_OS2_PM_DRV_ENABLE g_pfnEnable     = NULL;

/*!
 * @brief TRUE once the presentation driver has been successfully loaded
 *        and enabled.
 *
 * Set by LoadGre2Sdl after pfnEnable(EN_FILL_LDB) succeeds.  Guards
 * against a second LoadGre2Sdl call and lets CloseDC / DestroyDc know
 * whether the driver teardown subfunctions need to be invoked.
 */
BOOL                  g_bDriverLoaded = FALSE;

/* ======================================================================== */
/*  Driver hook shapes (arity 2..10)                                      */
/* ======================================================================== */

/*! @brief Dispatcher call shape of arity 2.
 *
 *  Used by Gre32Entry2 to invoke the handler selected from the driver
 *  or internal dispatch table.  The last parameter passed is the
 *  NGre* code. */
typedef ULONG (__cdecl *PFN_GRE2)(ULONG, ULONG);

/*! @brief Dispatcher call shape of arity 3.
 *
 *  Used by Gre32Entry3 to invoke the handler selected from the driver
 *  or internal dispatch table.  The last parameter passed is the
 *  NGre* code. */
typedef ULONG (__cdecl *PFN_GRE3)(ULONG, ULONG, ULONG);

/*! @brief Dispatcher call shape of arity 4.
 *
 *  Used by Gre32Entry4 to invoke the handler selected from the driver
 *  or internal dispatch table.  The last parameter passed is the
 *  NGre* code. */
typedef ULONG (__cdecl *PFN_GRE4)(ULONG, ULONG, ULONG, ULONG);

/*! @brief Dispatcher call shape of arity 5.
 *
 *  Used by Gre32Entry5 to invoke the handler selected from the driver
 *  or internal dispatch table.  The last parameter passed is the
 *  NGre* code. */
typedef ULONG (__cdecl *PFN_GRE5)(ULONG, ULONG, ULONG, ULONG, ULONG);

/*! @brief Dispatcher call shape of arity 6.
 *
 *  Used by Gre32Entry6 to invoke the handler selected from the driver
 *  or internal dispatch table.  The last parameter passed is the
 *  NGre* code. */
typedef ULONG (__cdecl *PFN_GRE6)(ULONG, ULONG, ULONG, ULONG, ULONG,
                                   ULONG);

/*! @brief Dispatcher call shape of arity 7.
 *
 *  Used by Gre32Entry7 to invoke the handler selected from the driver
 *  or internal dispatch table.  The last parameter passed is the
 *  NGre* code. */
typedef ULONG (__cdecl *PFN_GRE7)(ULONG, ULONG, ULONG, ULONG, ULONG,
                                   ULONG, ULONG);

/*! @brief Dispatcher call shape of arity 8.
 *
 *  Used by Gre32Entry8 to invoke the handler selected from the driver
 *  or internal dispatch table.  The last parameter passed is the
 *  NGre* code. */
typedef ULONG (__cdecl *PFN_GRE8)(ULONG, ULONG, ULONG, ULONG, ULONG,
                                   ULONG, ULONG, ULONG);

/*! @brief Dispatcher call shape of arity 9.
 *
 *  Used by Gre32Entry9 to invoke the handler selected from the driver
 *  or internal dispatch table.  The last parameter passed is the
 *  NGre* code. */
typedef ULONG (__cdecl *PFN_GRE9)(ULONG, ULONG, ULONG, ULONG, ULONG,
                                   ULONG, ULONG, ULONG, ULONG);

/*! @brief Dispatcher call shape of arity 10.
 *
 *  Used by Gre32Entry10 to invoke the handler selected from the driver
 *  or internal dispatch table.  The last parameter passed is the
 *  NGre* code. */
typedef ULONG (__cdecl *PFN_GRE10)(ULONG, ULONG, ULONG, ULONG, ULONG,
                                    ULONG, ULONG, ULONG, ULONG, ULONG);

/* ======================================================================== */
/*  Module state                                                          */
/* ======================================================================== */

/*! @brief Snapshot of g_tblDriver taken just before FillLogicalDeviceBlock,
 *         used by HookedCount() to count the slots the driver actually
 *         replaced. */
PFN                    g_tblDriverBefore[MAXTABLEENTRIES];

/*! @brief Slots that MUST be filled by the presentation driver in
 *         FillLogicalDeviceBlock.  If the driver leaves one of them
 *         NULL, GRE rejects the driver at load time.
 *
 *         Mandatory status per EDM2 "PDRREF: Mandatory and Simulated
 *         Graphics Engine Function Reference", column "Mandatory for
 *         All Drivers" (Hard Copy = x, Display = x).
 *
 *         Full NGre* code (flags + slot): low byte indexes g_tblDriver. 
 *
 * @todo: Hardcopy mandatory table
 *  GrePolyShortLine: This function must be supported by all presentation drivers except those that hook GrePolyLine and all of the GreArcxxx functions that are simulated by handling routines in the graphics engine.
 *  GrePolyScanline: This function must be supported by all presentation drivers except those that hook the GreDrawRLE, GreEndArea, and GreFillPath functions.
 */
static const ULONG            g_mandatorySlots[] = {
    NGreAccumulateBounds,           /* 0x40B0 */
    NGreBitblt,                     /* 0x6026 */
    NGreCharStr,                    /* 0x403C */
    NGreCharStringPos,              /* 0x7036 */
    NGreCreateLogColorTable,        /* 0x60C5 */
    NGreDeviceCreateBitmap,         /* 0x6023 */
    NGreDeviceDeleteBitmap,         /* 0x4024 */
    NGreDeviceGetAttributes,        /* 0x609D */
    NGreDeviceQueryFontAttributes,  /* 0x40A9 */
    NGreDeviceQueryFonts,           /* 0x40AA */
    NGreDeviceSelectBitmap,         /* 0x4025 */
    NGreDeviceSetAttributes,        /* 0x60A2 */
    NGreDeviceSetDCOrigin,          /* 0x40BB */
    NGreDeviceSetGlobalAttribute,   /* 0x60A3 */
    NGreDrawBits,                   /* 0x6022 */
    NGreDrawBorder,                 /* 0x602E */
    NGreErasePS,                    /* 0x40A7 */
    NGreGetBitmapBits,              /* 0x6030 */
    NGreGetBoundsData,              /* 0x40AF */
    NGreGetCodePage,                /* 0x40B3 */
    NGreGetDCOrigin,                /* 0x40BA */
    NGreGetLineOrigin,              /* 0x40BC */
    NGreGetPairKerningTable,        /* 0x40A0 */
    NGreGetPel,                     /* 0x6027 */
    NGreImageData,                  /* 0x4029 */
    NGreLockDevice,                 /* 0x40B5 */
    NGreNotifyClipChange,           /* 0x40A4 */
    NGreNotifyTransformChange,      /* 0x40A5 */
    NGrePolyMarker,                 /* 0x403A */
    NGreDisjointLines,              /* 0x4016 */
    NGreGetCurrentPosition,         /* 0x4017 */
    NGrePolyLine,                   /* 0x4019 */
    NGreDrawLinesInPath,            /* 0x401A */
    NGrePolyShortLine,              /* 0x401B */ // @todo see note in desc
    NGrePolyScanline,               /* 0x401C */ // @todo see note in desc
    NGreQueryCharPositions,         /* 0x5038 */
    NGreQueryColorData,             /* 0x60C3 */
    NGreQueryColorIndex,            /* 0x60CA */
    NGreQueryDeviceBitmaps,         /* 0x40D0 */
    NGreQueryDeviceCaps,            /* 0x40D1 */
    NGreQueryDevResource2,          /* 0x40D4 */
    NGreQueryLogColorTable,         /* 0x60C4 */
    NGreQueryNearestColor,          /* 0x40C9 */
    NGreQueryRealColors,            /* 0x40C8 */
    NGreQueryRGBColor,              /* 0x60CB */
    NGreQueryTextBox,               /* 0x5037 */
    NGreQueryWidthTable,            /* 0x5039 */
    NGreRealizeColorTable,          /* 0x60C6 */
    NGreRealizeFont,                /* 0x40A6 */
    NGreResetBounds,                /* 0x40AE */
    NGreSetBitmapBits,              /* 0x6031 */
    NGreSetCodePage,                /* 0x40B4 */
    NGreSetCurrentPosition,         /* 0x4018 */
    NGreSetLineOrigin,              /* 0x40BD */
    NGreSetPel,                     /* 0x4028 */
    NGreUnlockDevice,               /* 0x40B6 */
    NGreUnrealizeColorTable,        /* 0x60C7 */
};

/*! @brief Slots that MUST be filled by the presentation driver for
 *         display devices in FillLogicalDeviceBlock.
 *
 *         Display-only mandatory status per EDM2 "PDRREF: Mandatory and
 *         Simulated Graphics Engine Function Reference".  These slots
 *         are checked in addition to g_mandatorySlots[] whenever the
 *         loaded driver is a display driver. */
static const ULONG            g_mandatoryDisplaySlots[] = {
    NGreSaveScreenBits,           /* 0x402C */
    NGreRestoreScreenBits,        /* 0x402D */
    NGreDeviceSetCursor,          /* 0x402F */
    NGreSetColorCursor,           /* 0x4032 */
};

/*! @def MANDATORY_COUNT
 *  @brief Number of entries in g_mandatorySlots[]. */
#define MANDATORY_COUNT ((int)(sizeof(g_mandatorySlots) / sizeof(g_mandatorySlots[0])))

/*! @def MANDATORY_DISPLAY_COUNT
 *  @brief Number of entries in g_mandatoryDisplaySlots[]. */
#define MANDATORY_DISPLAY_COUNT \
    ((int)(sizeof(g_mandatoryDisplaySlots) / sizeof(g_mandatoryDisplaySlots[0])))


/* ======================================================================== */
/*  Stub macros - used only for unimplemented slots                         */
/* ======================================================================== */

/*! @def GRE_STUB_2
 *  @brief Emit a stub handler of arity 2 that logs the call and returns
 *         GPI_ERROR.
 *  @param name  Identifier assigned to the generated static function.
 */
#define GRE_STUB_2(name) \
static ULONG __cdecl name(ULONG a1, ULONG fnCode) \
{ \
    int ctx = F_DbgCtxEnterf(F_DBG_SEC_GRE, F_DBG_LVL_VERBOSE, \
                             "[GRE] %s(fn=0x%lx)", #name, \
                             (unsigned long)fnCode); \
    (void)a1; \
    F_DbgCtxExitf(ctx, "GPI_ERROR (stub)"); \
    return (ULONG)GPI_ERROR; \
}

/*! @def GRE_STUB_3
 *  @brief Emit a stub handler of arity 3 that logs the call and returns
 *         GPI_ERROR.
 *  @param name  Identifier assigned to the generated static function.
 */
#define GRE_STUB_3(name) \
static ULONG __cdecl name(ULONG a1, ULONG a2, ULONG fnCode) \
{ \
    int ctx = F_DbgCtxEnterf(F_DBG_SEC_GRE, F_DBG_LVL_VERBOSE, \
                             "[GRE] %s(fn=0x%lx)", #name, \
                             (unsigned long)fnCode); \
    (void)a1; (void)a2; \
    F_DbgCtxExitf(ctx, "GPI_ERROR (stub)"); \
    return (ULONG)GPI_ERROR; \
}

/*! @def GRE_STUB_4
 *  @brief Emit a stub handler of arity 4 that logs the call and returns
 *         GPI_ERROR.
 *  @param name  Identifier assigned to the generated static function.
 */
#define GRE_STUB_4(name) \
static ULONG __cdecl name(ULONG a1, ULONG a2, ULONG a3, ULONG fnCode) \
{ \
    int ctx = F_DbgCtxEnterf(F_DBG_SEC_GRE, F_DBG_LVL_VERBOSE, \
                             "[GRE] %s(fn=0x%lx)", #name, \
                             (unsigned long)fnCode); \
    (void)a1; (void)a2; (void)a3; \
    F_DbgCtxExitf(ctx, "GPI_ERROR (stub)"); \
    return (ULONG)GPI_ERROR; \
}

/*! @def GRE_STUB_5
 *  @brief Emit a stub handler of arity 5 that logs the call and returns
 *         GPI_ERROR.
 *  @param name  Identifier assigned to the generated static function.
 */
#define GRE_STUB_5(name) \
static ULONG __cdecl name(ULONG a1, ULONG a2, ULONG a3, ULONG a4, ULONG fnCode) \
{ \
    int ctx = F_DbgCtxEnterf(F_DBG_SEC_GRE, F_DBG_LVL_VERBOSE, \
                             "[GRE] %s(fn=0x%lx)", #name, \
                             (unsigned long)fnCode); \
    (void)a1; (void)a2; (void)a3; (void)a4; \
    F_DbgCtxExitf(ctx, "GPI_ERROR (stub)"); \
    return (ULONG)GPI_ERROR; \
}

/*! @def GRE_STUB_6
 *  @brief Emit a stub handler of arity 6 that logs the call and returns
 *         GPI_ERROR.
 *  @param name  Identifier assigned to the generated static function.
 */
#define GRE_STUB_6(name) \
static ULONG __cdecl name(ULONG a1, ULONG a2, ULONG a3, ULONG a4, ULONG a5, ULONG fnCode) \
{ \
    int ctx = F_DbgCtxEnterf(F_DBG_SEC_GRE, F_DBG_LVL_VERBOSE, \
                             "[GRE] %s(fn=0x%lx)", #name, \
                             (unsigned long)fnCode); \
    (void)a1; (void)a2; (void)a3; (void)a4; (void)a5; \
    F_DbgCtxExitf(ctx, "GPI_ERROR (stub)"); \
    return (ULONG)GPI_ERROR; \
}

/*! @def GRE_STUB_7
 *  @brief Emit a stub handler of arity 7 that logs the call and returns
 *         GPI_ERROR.
 *  @param name  Identifier assigned to the generated static function.
 */
#define GRE_STUB_7(name) \
static ULONG __cdecl name(ULONG a1, ULONG a2, ULONG a3, ULONG a4, ULONG a5, ULONG a6, ULONG fnCode) \
{ \
    int ctx = F_DbgCtxEnterf(F_DBG_SEC_GRE, F_DBG_LVL_VERBOSE, \
                             "[GRE] %s(fn=0x%lx)", #name, \
                             (unsigned long)fnCode); \
    (void)a1; (void)a2; (void)a3; (void)a4; (void)a5; (void)a6; \
    F_DbgCtxExitf(ctx, "GPI_ERROR (stub)"); \
    return (ULONG)GPI_ERROR; \
}

/*! @def GRE_STUB_8
 *  @brief Emit a stub handler of arity 8 that logs the call and returns
 *         GPI_ERROR.
 *  @param name  Identifier assigned to the generated static function.
 */
#define GRE_STUB_8(name) \
static ULONG __cdecl name(ULONG a1, ULONG a2, ULONG a3, ULONG a4, ULONG a5, ULONG a6, ULONG a7, ULONG fnCode) \
{ \
    int ctx = F_DbgCtxEnterf(F_DBG_SEC_GRE, F_DBG_LVL_VERBOSE, \
                             "[GRE] %s(fn=0x%lx)", #name, \
                             (unsigned long)fnCode); \
    (void)a1; (void)a2; (void)a3; (void)a4; (void)a5; (void)a6; (void)a7; \
    F_DbgCtxExitf(ctx, "GPI_ERROR (stub)"); \
    return (ULONG)GPI_ERROR; \
}

/*! @def GRE_STUB_9
 *  @brief Emit a stub handler of arity 9 that logs the call and returns
 *         GPI_ERROR.
 *  @param name  Identifier assigned to the generated static function.
 */
#define GRE_STUB_9(name) \
static ULONG __cdecl name(ULONG a1, ULONG a2, ULONG a3, ULONG a4, ULONG a5, ULONG a6, ULONG a7, ULONG a8, ULONG fnCode) \
{ \
    int ctx = F_DbgCtxEnterf(F_DBG_SEC_GRE, F_DBG_LVL_VERBOSE, \
                             "[GRE] %s(fn=0x%lx)", #name, \
                             (unsigned long)fnCode); \
    (void)a1; (void)a2; (void)a3; (void)a4; (void)a5; (void)a6; (void)a7; (void)a8; \
    F_DbgCtxExitf(ctx, "GPI_ERROR (stub)"); \
    return (ULONG)GPI_ERROR; \
}

/*! @def GRE_STUB_10
 *  @brief Emit a stub handler of arity 10 that logs the call and returns
 *         GPI_ERROR.
 *  @param name  Identifier assigned to the generated static function.
 */
#define GRE_STUB_10(name) \
static ULONG __cdecl name(ULONG a1, ULONG a2, ULONG a3, ULONG a4, ULONG a5, ULONG a6, ULONG a7, ULONG a8, ULONG a9, ULONG fnCode) \
{ \
    int ctx = F_DbgCtxEnterf(F_DBG_SEC_GRE, F_DBG_LVL_VERBOSE, \
                             "[GRE] %s(fn=0x%lx)", #name, \
                             (unsigned long)fnCode); \
    (void)a1; (void)a2; (void)a3; (void)a4; (void)a5; (void)a6; (void)a7; (void)a8; (void)a9; \
    F_DbgCtxExitf(ctx, "GPI_ERROR (stub)"); \
    return (ULONG)GPI_ERROR; \
}

/* ======================================================================== */
/*  Real internal handlers                                                */
/*!
 * @brief Internal GRE handler for GreQueryEngineVersion - return the
 *        graphics engine version in BCD form.
 *
 * @param [in] a       Unused argument.  Present so that the internal
 *                     dispatch shape matches the arity of Gre32Entry2,
 *                     which is the entry point the public macro
 *                     NGreQueryEngineVersion expands to.
 * @param [in] fnCode  High-order WORD=flags; low-order
 *                     WORD=NGreQueryEngineVersion.
 *
 * @return Engine version in BCD form.
 * @retval 0x00000210UL  GRE Revision 2.10 in BCD.
 *
 * @par EDM2 Reference
 * GreQueryEngineVersion
 * (https://www.edm2.com/index.php/GreQueryEngineVersion):
 * "GreQueryEngineVersion returns the version number of the graphics
 * engine in BCD format."  The public entry point is exposed through
 * pmddim.h as NGreQueryEngineVersion (0x020A); the handler itself is
 * GRE-internal and has no separate PDRREF page.  The PDRREF page
 * leaves the possible-error list undocumented.
 *
 * @par Support
 * | Simulated | Hooked | Chained |
 * |-----------|--------|---------|
 * |    No     |   No   |   No    |
 *
 * @note Installed in g_tblInternal slot 0x0A.  Never forwarded to the
 *       presentation driver - the internal dispatch table is consulted
 *       whenever bit 9 of fnCode (mask 0x0200) is clear, and the
 *       handler is invoked directly.  The unused argument exists
 *       because every Gre32EntryN wrapper passes at least one
 *       functional argument before fnCode, even when the target
 *       function takes none.
 */
static ULONG __cdecl QueryEngineVersion(ULONG a, ULONG fnCode)
{
    int ctx = F_DbgCtxEnterf(F_DBG_SEC_GRE, F_DBG_LVL_VERBOSE,
                             "[GRE] GreQueryEngineVersion(fn=0x%lx)",
                             (unsigned long)fnCode);
    (void)a;
    F_DbgCtxExitf(ctx, "0x0210");
    return 0x00000210UL;
}

/*!
 * @brief Internal GRE handler for GreQueryDeviceNames - enumerate the
 *        presentation driver and device names supported by the
 *        mini-server.
 *
 * @param [out] pszDriverName   Receives the presentation driver name
 *                              ("GRE2SDL") or is ignored when NULL.
 * @param [out] plDriverTypes   Receives the driver type bit-mask
 *                              (1 = display) or is ignored when NULL.
 * @param [out] pszDriverNames  Receives the presentation driver name
 *                              ("GRE2SDL") or is ignored when NULL.
 * @param [out] pszDeviceNames  Receives the device name ("DISPLAY") or
 *                              is ignored when NULL.
 * @param [out] plDriverSizes   Receives the driver data size (2) or is
 *                              ignored when NULL.
 * @param [out] pszLogAddress   Receives the logical address ("*") or is
 *                              ignored when NULL.
 * @param [in]  pInstance       Pointer to instance data (unused; the
 *                              function is GRE-internal and has no DC).
 * @param [in]  fnCode          High-order WORD=flags; low-order
 *                              WORD=NGreQueryDeviceNames.
 *
 * @return Number of devices reported.
 * @retval 1  One display device is reported.
 *
 * @par EDM2 Reference
 * GreQueryDeviceNames:
 * "GreQueryDeviceNames returns the names and types of the presentation
 * drivers and devices supported by the graphics engine."  The exact
 * PDRREF page is not present in the publicly mirrored EDM2 tree; the
 * handler is GRE-internal and has no separate PDRREF page.  The
 * possible-error list is therefore left undocumented.
 *
 * @par Support
 * | Simulated | Hooked | Chained |
 * |-----------|--------|---------|
 * |    No     |   No   |   No    |
 *
 * @note Installed in g_tblInternal slot 0x09.  Public entry point is
 *       exposed through pmddim.h as NGreQueryDeviceNames (0x0209) and
 *       expands to Gre32Entry8.  The handler fills only those output
 *       buffers whose pointer is non-NULL; a NULL pointer silently
 *       suppresses the corresponding output, which mirrors the EDM2
 *       enumeration convention for list-query functions.
 */
static ULONG __cdecl GreIntQueryDeviceNames(
    ULONG pszDriverName, ULONG plDriverTypes, ULONG pszDriverNames,
    ULONG pszDeviceNames, ULONG plDriverSizes, ULONG pszLogAddress,
    ULONG pInstance, ULONG fnCode)
{
    int ctx = F_DbgCtxEnterf(F_DBG_SEC_GRE, F_DBG_LVL_VERBOSE,
                             "[GRE] GreQueryDeviceNames(fn=0x%lx)",
                             (unsigned long)fnCode);
    (void)pszDriverName; (void)pInstance;

    if (plDriverTypes) *(PLONG)plDriverTypes = 1;
    if (pszDriverNames) strcpy((char *)pszDriverNames, "GRE2SDL");
    if (pszDeviceNames) strcpy((char *)pszDeviceNames, "DISPLAY");
    if (plDriverSizes)  *(PLONG)plDriverSizes = 2;
    if (pszLogAddress)  strcpy((char *)pszLogAddress, "*");

    F_DbgCtxExitf(ctx, "1 device");
    return 1;
}

/* ======================================================================== */
/*  Clip dispatchers (real)                                               */
/* ======================================================================== */

/*!
 * @brief Dispatch for GreSelectClipPath - select or reset the DC clip
 *        path.
 *
 * @param [in] hdc        Device context handle.
 * @param [in] idPath     Path identifier.  0 clears the clip path;
 *                        1 merges the current path into the clip path.
 * @param [in] flOptions  SCP_AND / SCP_RESET selector.
 * @param [in] pInstance  Pointer to instance data (unused).
 * @param [in] lFunction  High-order WORD=flags; low-order
 *                        WORD=NGreSelectClipPath.
 *
 * @return BOOLEAN success indicator.
 * @retval TRUE   Path applied.
 * @retval FALSE  No DC, or idPath not 0/1, or path>region conversion
 *                failed.
 *
 * @par EDM2 Reference
 * GreSelectClipPath
 * (https://www.edm2.com/index.php/GreSelectClipPath):
 * "When this is passed as 0, it indicates "no clipping". Otherwise,
 * the new clip path is intersected with the existing clip path."
 *
 * @par Support
 * | Simulated | Hooked | Chained |
 * |-----------|--------|---------|
 * |    Yes    |   Can  |   Can   |
 *
 * @par Possible Errors
 * When an error is detected, the handling routine must call
 * WinSetErrorInfo to post the condition.  Error codes for conditions
 * that the handling routine is expected to check include:
 * - PMERR_DEV_FUNC_NOT_INSTALLED
 * - PMERR_HDC_BUSY
 * - PMERR_INSUFFICIENT_MEMORY
 * - PMERR_INV_HDC
 * - PMERR_INV_IN_PATH
 * - PMERR_NOT_IN_PATH
 * - PMERR_PATH_LIMIT_EXCEEDED
 *
 * Refer to the "Error Explanations" section in the Presentation
 * Manager Programming Reference for further explanation.
 *
 * @note Installed in g_tblDriver slot 0x4F.  The handler queries the
 *       Fs_Dc registry and delegates to Fs_Dc::SelectClipPath, which
 *       maintains the clip-selected flag of the merged region so that
 *       subsequent GreDestroyRegion / GreCombineRegion calls fail with
 *       PMERR_REGION_IS_CLIP_REGION as EDM2 requires.
 */
static ULONG __cdecl GreDrvSelectClipPath(ULONG hdc, ULONG idPath,
                                           ULONG flOptions,
                                           ULONG pInstance, ULONG lFunction)
{
    Fs_Dc *pDc = g_greDcs.Find(hdc);
    (void)pInstance; (void)lFunction;
    if (!pDc) return (ULONG)FALSE;
    return (ULONG)pDc->SelectClipPath(idPath, flOptions);
}
/* ======================================================================== */
/*  Remaining driver-table stubs (not implemented)                        */
/* ======================================================================== */

/*!
 * @brief Dispatch for GreOpenScreenChangeArea - open a screen change
 *        area for the DC.
 *
 * @param [in] a1         Device context handle.
 * @param [in] a2         Reserved.  Not described by EDM2 and not used
 *                        by the GRE simulation.
 * @param [in] fnCode     High-order WORD=flags; low-order
 *                        WORD=NGreOpenScreenChangeArea.
 *
 * @return Screen change area handle, or GPI_ERROR on failure.
 * @retval non-zero   Handle of the newly opened screen change area.
 * @retval GPI_ERROR  Error.
 *
 * @par EDM2 Reference
 * GreOpenScreenChangeArea (INCL_GRE_SCREEN, NGre 0x00004012):
 * "GreOpenScreenChangeArea opens a screen change area.  The area is
 * used to record the portions of the screen that change while the
 * area is open, so that the changes can be retrieved later by
 * GreGetScreenChangeArea without re-scanning the whole screen."
 *
 * @par Support
 * | Simulated | Hooked | Chained |
 * |-----------|--------|---------|
 * |    No     |   Can  |   Can   |
 *
 * @par Possible Errors
 * When an error is detected, the handling routine must call
 * WinSetErrorInfo to post the condition.  Error codes for conditions
 * that the handling routine is expected to check include:
 * - PMERR_INV_HDC
 * - PMERR_MEMORY_ALLOCATION_ERR
 *
 * @par Remarks
 * Only one screen change area can be open per device at a time.  The
 * caller is responsible for closing the area with
 * GreCloseScreenChangeArea once the changed regions have been
 * retrieved.  Region coordinates returned through
 * GreGetScreenChangeArea are in screen coordinates.
 *
 * @note Installed in g_tblDriver slot 0x12.  The public macro
 *       GreOpenScreenChangeArea(a) expands to Gre32Entry3 with a
 *       single functional argument, so the handler receives the
 *       driver stub shape GRE_STUB_3: (a1, a2, fnCode).  a2 is the
 *       pmddim-inserted placeholder replaced by Gre32Entry3 with the
 *       instance pointer before the call; the handler must not
 *       interpret it.
 */
GRE_STUB_3 (GreDrvOpenScreenChangeArea)

/*!
 * @brief Dispatch for GreGetScreenChangeArea - retrieve the regions
 *        that changed inside the currently open screen change area.
 *
 * @param [in] a1         Device context handle.
 * @param [in] a2         Selection code identifying which changed
 *                        region is to be returned (e.g. the changed
 *                        rectangles accumulated since the area was
 *                        opened).
 * @param [in] a3         Zero-based index selecting an element within
 *                        a2 when a2 enumerates multiple items.
 * @param [in] a4         Reserved.  Not described by EDM2.
 * @param [in] fnCode     High-order WORD=flags; low-order
 *                        WORD=NGreGetScreenChangeArea.
 *
 * @return Handle or value identifying the requested changed region,
 *         or 0 when no region matches.
 * @retval non-zero   Handle to the requested changed region.
 * @retval 0          No such region / no change recorded.
 *
 * @par EDM2 Reference
 * GreGetScreenChangeArea (INCL_GRE_SCREEN, NGre 0x00004013):
 * "GreGetScreenChangeArea retrieves a region that has changed since
 * the screen change area was opened.  The returned value is a handle
 * that identifies the changed region; region coordinates are in screen
 * coordinates."
 *
 * @par Support
 * | Simulated | Hooked | Chained |
 * |-----------|--------|---------|
 * |    No     |   Can  |   Can   |
 *
 * @par Possible Errors
 * When an error is detected, the handling routine must call
 * WinSetErrorInfo to post the condition.  Error codes for conditions
 * that the handling routine is expected to check include:
 * - PMERR_INV_HDC
 * - PMERR_NO_HANDLE
 *
 * @par Remarks
 * Must be called while a screen change area is open on a1 (see
 * GreOpenScreenChangeArea).  The caller may call this function
 * repeatedly with increasing a3 values to enumerate all regions that
 * have changed since the area was opened.
 *
 * @note Installed in g_tblDriver slot 0x13.  The public macro
 *       GreGetScreenChangeArea(a,b,c) expands to Gre32Entry5, so the
 *       handler receives the GRE_STUB_5 stub shape (a1, a2, a3, a4,
 *       fnCode); a4 is the pmddim-inserted placeholder replaced with
 *       the instance pointer.
 */
GRE_STUB_5 (GreDrvGetScreenChangeArea)

/*!
 * @brief Dispatch for GreCloseScreenChangeArea - close a screen change
 *        area previously opened by GreOpenScreenChangeArea.
 *
 * @param [in] a1         Device context handle.
 * @param [in] a2         Screen change area handle returned by
 *                        GreOpenScreenChangeArea.
 * @param [in] a3         Reserved.  Not described by EDM2.
 * @param [in] fnCode     High-order WORD=flags; low-order
 *                        WORD=NGreCloseScreenChangeArea.
 *
 * @return ULONG result.
 * @retval non-zero  Area closed successfully.
 * @retval 0         Error.
 *
 * @par EDM2 Reference
 * GreCloseScreenChangeArea (INCL_GRE_SCREEN, NGre 0x00004014):
 * "GreCloseScreenChangeArea closes a screen change area and releases
 * the resources associated with it.  Any regions returned earlier by
 * GreGetScreenChangeArea remain valid until the area is closed."
 *
 * @par Support
 * | Simulated | Hooked | Chained |
 * |-----------|--------|---------|
 * |    No     |   Can  |   Can   |
 *
 * @par Possible Errors
 * When an error is detected, the handling routine must call
 * WinSetErrorInfo to post the condition.  Error codes for conditions
 * that the handling routine is expected to check include:
 * - PMERR_INV_HDC
 * - PMERR_NO_HANDLE
 *
 * @par Remarks
 * After this call the handle a2 is invalid and must not be referenced.
 * Opening a new area on the same device context after closing the
 * previous one yields a fresh handle.
 *
 * @note Installed in g_tblDriver slot 0x14.  The public macro
 *       GreCloseScreenChangeArea(a,b) expands to Gre32Entry4, so the
 *       handler receives the GRE_STUB_4 stub shape (a1, a2, a3, fnCode);
 *       a3 is the pmddim-inserted placeholder replaced with the
 *       instance pointer.
 */
GRE_STUB_4 (GreDrvCloseScreenChangeArea)

/*!
 * @brief Dispatch for GreSetCurrentPosition - set the current (X,Y)
 *        position of the device context.
 *
 * @param [in] a1         Device context handle.
 * @param [in] a2         Pointer to a POINTL structure containing the
 *                        new current position.
 * @param [in] a3         Reserved.  Not described by EDM2.
 * @param [in] fnCode     High-order WORD=flags; low-order
 *                        WORD=NGreSetCurrentPosition.
 *
 * @return BOOLEAN success indicator.
 * @retval TRUE   Position updated.
 * @retval FALSE  Error.
 *
 * @par EDM2 Reference
 * GreSetCurrentPosition (INCL_GRE_LINES, NGre 0x00004018):
 * "GreSetCurrentPosition sets the current (X,Y) position of the
 * device context.  If the position lies outside the device, the
 * position is updated but the graphics engine records a coordinate
 * overflow."
 *
 * @par Support
 * | Simulated | Hooked | Chained |
 * |-----------|--------|---------|
 * |    No     |  Must  |   Can   |
 *
 * @par Possible Errors
 * When an error is detected, the handling routine must call
 * WinSetErrorInfo to post the condition.  Error codes for conditions
 * that the handling routine is expected to check include:
 * - PMERR_BASE_ERROR
 * - PMERR_COORDINATE_OVERFLOW
 * - PMERR_DEV_FUNC_NOT_INSTALLED
 * - PMERR_HDC_BUSY
 * - PMERR_INV_COORD_SPACE
 * - PMERR_INV_HDC
 *
 * @par Remarks
 * The new position is expressed in device coordinates unless the
 * COM_TRANSFORM flag is set in fnCode, in which case the point is
 * first transformed through the current model, viewing and
 * window-to-viewport transforms.  A subsequent GreGetCurrentPosition
 * returns the position last set by this function.
 *
 * @note Installed in g_tblDriver slot 0x18.  The public macro
 *       GreSetCurrentPosition(a,b) expands to Gre32Entry4, so the
 *       handler receives the GRE_STUB_4 stub shape (a1, a2, a3,
 *       fnCode); a3 is the pmddim-inserted placeholder replaced with
 *       the instance pointer.
 */
GRE_STUB_4 (GreDrvSetCurrentPosition)

/*!
 * @brief Dispatch for GreGetScreenBits - retrieve screen bits from a
 *        device context.
 *
 * @param [in] a1         Device context handle.
 * @param [in] a2         Option flags selecting what is captured and
 *                        how the bits are packed.
 * @param [in] a3         Count of pixels (or bytes, according to a2)
 *                        to capture.
 * @param [in] a4         First request parameter: either destination
 *                        point or destination buffer address,
 *                        according to a2.
 * @param [in] a5         Second request parameter: additional
 *                        argument required by some a2 combinations.
 * @param [in] a6         Reserved.  Not described by EDM2.
 * @param [in] fnCode     High-order WORD=flags; low-order
 *                        WORD=NGreGetScreenBits.
 *
 * @return ULONG result.
 * @retval non-zero  Requested bits captured.
 * @retval 0         Error.
 *
 * @par EDM2 Reference
 * GreGetScreenBits (INCL_GRE_SCREEN, NGre 0x0000401D):
 * "GreGetScreenBits retrieves screen bits from a device.  The exact
 * parameters and return value depend on the option flags, which
 * select the source rectangle and the destination format."
 *
 * @par Support
 * | Simulated | Hooked | Chained |
 * |-----------|--------|---------|
 * |    No     |  Must  |   Can   |
 *
 * @par Possible Errors
 * When an error is detected, the handling routine must call
 * WinSetErrorInfo to post the condition.  Error codes for conditions
 * that the handling routine is expected to check include:
 * - PMERR_INV_DC_TYPE
 * - PMERR_INV_FORMAT_CONTROL
 *
 * @par Remarks
 * GreGetScreenBits is mandatory for display drivers; it is the
 * primitive used by the Window Manager and the spooler to capture
 * screen content.  Drivers that cannot service a particular a2
 * combination must post PMERR_INV_FORMAT_CONTROL and return 0.
 *
 * @note Installed in g_tblDriver slot 0x1D.  The public macro
 *       GreGetScreenBits(a,b,c,d,e) expands to Gre32Entry7, so the
 *       handler receives the GRE_STUB_7 stub shape (a1, a2, a3, a4,
 *       a5, a6, fnCode); a6 is the pmddim-inserted placeholder
 *       replaced with the instance pointer.
 */
GRE_STUB_7 (GreDrvGetScreenBits)

/*!
 * @brief Dispatch for GreSetScreenBits - write screen bits into a
 *        device context.
 *
 * @param [in] a1         Device context handle.
 * @param [in] a2         Option flags selecting the source format and
 *                        how the bits are interpreted.
 * @param [in] a3         Count of pixels (or bytes, according to a2)
 *                        to write.
 * @param [in] a4         First request parameter: either source point
 *                        or source buffer address, according to a2.
 * @param [in] a5         Second request parameter: additional
 *                        argument required by some a2 combinations.
 * @param [in] fnCode     High-order WORD=flags; low-order
 *                        WORD=NGreSetScreenBits.
 *
 * @return ULONG result.
 * @retval non-zero  Requested bits written.
 * @retval 0         Error.
 *
 * @par EDM2 Reference
 * GreSetScreenBits (INCL_GRE_SCREEN, NGre 0x0000401E):
 * "GreSetScreenBits writes screen bits into a device.  The exact
 * parameters depend on the option flags, which select the source
 * format and the destination rectangle."
 *
 * @par Support
 * | Simulated | Hooked | Chained |
 * |-----------|--------|---------|
 * |    No     |  Must  |   Can   |
 *
 * @par Possible Errors
 * When an error is detected, the handling routine must call
 * WinSetErrorInfo to post the condition.  Error codes for conditions
 * that the handling routine is expected to check include:
 * - PMERR_BITMAP_NOT_SELECTED
 * - PMERR_INCOMPAT_COLOR_FORMAT
 * - PMERR_INV_DC_TYPE
 * - PMERR_INV_IMAGE_DIMENSION
 * - PMERR_INV_IN_AREA
 * - PMERR_INV_IN_PATH
 * - PMERR_INV_RECT
 *
 * @par Remarks
 * GreSetScreenBits is mandatory for display drivers.  A driver that
 * cannot service a particular a2 combination must post
 * PMERR_INV_FORMAT_CONTROL and return 0.  The bits written through
 * this entry point are not affected by the current pattern, mix or
 * clip attributes; the caller is responsible for any clipping that
 * must be applied.
 *
 * @note Installed in g_tblDriver slot 0x1E.  The public macro
 *       GreSetScreenBits(a,b,c,d) expands to Gre32Entry6, so the
 *       handler receives the GRE_STUB_6 stub shape (a1, a2, a3, a4,
 *       a5, fnCode); a5 is the pmddim-inserted placeholder replaced
 *       with the instance pointer.
 */
GRE_STUB_6 (GreDrvSetScreenBits)

/*!
 * @brief Dispatch for GreCharRect - output characters in a grid
 *        rectangle.
 *
 * @param [in] a1         Device context handle.
 * @param [in] a2         Pointer to a VioPresentationSpace describing
 *                        the logical video buffer to be used as the
 *                        source of character cells.
 * @param [in] a3         Pointer to a grid rectangle reference that
 *                        identifies the rectangle to be output.
 * @param [in] a4         Reserved.  Not described by EDM2.
 * @param [in] fnCode     High-order WORD=flags; low-order
 *                        WORD=NGreCharRect.
 *
 * @return ULONG result.
 * @retval non-zero  Rectangle output.
 * @retval 0         Error.
 *
 * @par EDM2 Reference
 * GreCharRect (INCL_AVIOP, NGre 0x0000403B):
 * "GreCharRect outputs characters in a rectangle.  The characters
 * are taken from the logical video buffer described by the
 * presentation space and written into the device context at the
 * cells selected by the grid rectangle reference."
 *
 * @par Support
 * | Simulated | Hooked | Chained |
 * |-----------|--------|---------|
 * |    No     |   Can  |   Can   |
 *
 * @par Possible Errors
 * When an error is detected, the handling routine must call
 * WinSetErrorInfo to post the condition.  Error codes for conditions
 * that the handling routine is expected to check include:
 * - PMERR_DEV_FUNC_NOT_INSTALLED
 * - PMERR_INV_HDC
 *
 * @par Remarks
 * The function is used by the AVIO (advanced video I/O) subsystem to
 * copy rectangular blocks of character cells from a VIO presentation
 * space to a PM device context.  The cell positions are expressed in
 * grid coordinates, not in pels; the driver converts them using the
 * current character cell metrics.
 *
 * @note Installed in g_tblDriver slot 0x3B.  The public macro
 *       GreCharRect(a,b,c) expands to Gre32Entry5, so the handler
 *       receives the GRE_STUB_5 stub shape (a1, a2, a3, a4, fnCode);
 *       a4 is the pmddim-inserted placeholder replaced with the
 *       instance pointer.
 */
GRE_STUB_5 (GreDrvCharRect)

/*!
 * @brief Dispatch for GreCharStr - output a string of character cells
 *        from a logical video buffer.
 *
 * @param [in] a1         Device context handle.
 * @param [in] a2         Pointer to a VioPresentationSpace describing
 *                        the logical video buffer to be used as the
 *                        source of character cells.
 * @param [in] a3         Pointer to a grid string reference that
 *                        identifies the string to be output.
 * @param [in] a4         Reserved.  Not described by EDM2.
 * @param [in] fnCode     High-order WORD=flags; low-order
 *                        WORD=NGreCharStr.
 *
 * @return ULONG result.
 * @retval NO_ERROR  String output successfully.
 * @retval non-zero  Error code.
 *
 * @par EDM2 Reference
 * GreCharStr (INCL_AVIOP, NGre 0x0000403C):
 * "GreCharStr outputs a string of character cells from the logical
 * video buffer to the device context.  The characters are taken from
 * the presentation space described by the grid string reference."
 *
 * @par Support
 * | Simulated | Hooked | Chained |
 * |-----------|--------|---------|
 * |    No     |   Can  |   Can   |
 *
 * @par Possible Errors
 * When an error is detected, the handling routine must call
 * WinSetErrorInfo to post the condition.  Error codes for conditions
 * that the handling routine is expected to check include:
 * - PMERR_DEV_FUNC_NOT_INSTALLED
 * - PMERR_INV_HDC
 *
 * @par Remarks
 * The function is used by the AVIO subsystem to copy a run of
 * character cells from a VIO presentation space to a PM device
 * context.  Cell positions are expressed in grid coordinates, not in
 * pels; the driver converts them using the current character cell
 * metrics.  The output continues until the string reference is
 * exhausted or the destination boundary is reached.
 *
 * @note Installed in g_tblDriver slot 0x3C.  The public macro
 *       GreCharStr(a,b,c) expands to Gre32Entry5, so the handler
 *       receives the GRE_STUB_5 stub shape (a1, a2, a3, a4, fnCode);
 *       a4 is the pmddim-inserted placeholder replaced with the
 *       instance pointer.
 */
GRE_STUB_5 (GreDrvCharStr)

/*!
 * @brief Dispatch for GreScrollRect - scroll a rectangle of character
 *        cells in a logical video buffer.
 *
 * @param [in] a1         Device context handle.
 * @param [in] a2         Pointer to a VioPresentationSpace describing
 *                        the logical video buffer to be scrolled.
 * @param [in] a3         Pointer to a scroll rectangle reference that
 *                        selects the source and destination cells and
 *                        the scroll direction.
 * @param [in] a4         Reserved.  Not described by EDM2.
 * @param [in] fnCode     High-order WORD=flags; low-order
 *                        WORD=NGreScrollRect.
 *
 * @return ULONG result.
 * @retval NO_ERROR  Rectangle scrolled successfully.
 * @retval CE_INVALID_PRESENTATION_SPACE  a2 is not a valid
 *                        presentation space.
 * @retval non-zero  Other error code.
 *
 * @par EDM2 Reference
 * GreScrollRect (INCL_AVIOP, NGre 0x0000403D):
 * "GreScrollRect scrolls a rectangle of character cells in the
 * logical video buffer described by the presentation space.  The
 * scroll rectangle reference selects the source and destination
 * cells and the scroll direction."
 *
 * @par Support
 * | Simulated | Hooked | Chained |
 * |-----------|--------|---------|
 * |    No     |   Can  |   Can   |
 *
 * @par Possible Errors
 * When an error is detected, the handling routine must call
 * WinSetErrorInfo to post the condition.  Error codes for conditions
 * that the handling routine is expected to check include:
 * - CE_INVALID_PRESENTATION_SPACE
 * - PMERR_DEV_FUNC_NOT_INSTALLED
 * - PMERR_INV_HDC
 *
 * @par Remarks
 * The function is used by the AVIO subsystem to scroll part of a VIO
 * presentation space without rewriting every affected cell from the
 * application.  Cell positions are expressed in grid coordinates,
 * not in pels; the driver converts them using the current character
 * cell metrics.  Cells left uncovered by the scroll are filled with
 * the current background attribute.
 *
 * @note Installed in g_tblDriver slot 0x3D.  The public macro
 *       GreScrollRect(a,b,c) expands to Gre32Entry5, so the handler
 *       receives the GRE_STUB_5 stub shape (a1, a2, a3, a4, fnCode);
 *       a4 is the pmddim-inserted placeholder replaced with the
 *       instance pointer.
 */
GRE_STUB_5 (GreDrvScrollRect)

/*!
 * @brief Dispatch for GreUpdateCursor - refresh the displayed cursor
 *        image.
 *
 * @param [in] a1         Device context handle.
 * @param [in] a2         Pointer to a VioPresentationSpace describing
 *                        the logical video buffer whose cursor position
 *                        is to be reflected.
 * @param [in] a3         Reserved.  Not described by EDM2.
 * @param [in] fnCode     High-order WORD=flags; low-order
 *                        WORD=NGreUpdateCursor.
 *
 * @return ULONG result.
 * @retval NO_ERROR  Cursor updated successfully.
 * @retval non-zero  Error code.
 *
 * @par EDM2 Reference
 * GreUpdateCursor (INCL_AVIOP, NGre 0x0000403E):
 * "GreUpdateCursor refreshes the cursor image displayed on the
 * device.  It is used by the AVIO subsystem when the cursor position
 * in the logical video buffer has changed."
 *
 * @par Support
 * | Simulated | Hooked | Chained |
 * |-----------|--------|---------|
 * |    No     |   Can  |   Can   |
 *
 * @par Possible Errors
 * When an error is detected, the handling routine must call
 * WinSetErrorInfo to post the condition.  Error codes for conditions
 * that the handling routine is expected to check include:
 * - PMERR_DEV_FUNC_NOT_INSTALLED
 * - PMERR_INV_HDC
 *
 * @par Remarks
 * The function redraws the cursor at its current position after the
 * logical video buffer has been modified; it does not change the
 * cursor shape or position.  Drivers that maintain a hardware cursor
 * may simply reprogram the cursor registers; drivers that emulate
 * the cursor in software must save and restore the cells that the
 * cursor overlaps.
 *
 * @note Installed in g_tblDriver slot 0x3E.  The public macro
 *       GreUpdateCursor(a,b) expands to Gre32Entry4, so the handler
 *       receives the GRE_STUB_4 stub shape (a1, a2, a3, fnCode); a3
 *       is the pmddim-inserted placeholder replaced with the
 *       instance pointer.
 */
GRE_STUB_4 (GreDrvUpdateCursor)

/*!
 * @brief Dispatch for GreClip1DPath - clip a one-dimensional path
 *        against the DC region.
 *
 * @param [in] a1         Device context handle.
 * @param [in] a2         Pointer to a PATH structure.
 * @param [in] a3         Pointer to a PIPELINEINFO structure that
 *                        describes the current rendering pipeline.
 * @param [in] a4         Reserved.  Not described by EDM2.
 * @param [in] fnCode     High-order WORD=flags; low-order
 *                        WORD=NGreClip1DPath.
 *
 * @return BOOLEAN success indicator.
 * @retval TRUE   Path clipped.
 * @retval FALSE  Error.
 *
 * @par EDM2 Reference
 * GreClip1DPath (INCL_GRE_PATHS, NGre 0x00004052):
 * "GreClip1DPath clips a path that consists only of straight line
 * segments against the DC region.  The result is written back into
 * the same path structure."
 *
 * @par Support
 * | Simulated | Hooked | Chained |
 * |-----------|--------|---------|
 * |    No     |   Can  |   Can   |
 *
 * @par Possible Errors
 * When an error is detected, the handling routine must call
 * WinSetErrorInfo to post the condition.  Error codes for conditions
 * that the handling routine is expected to check include:
 * - PMERR_BASE_ERROR
 * - PMERR_HDC_BUSY
 * - PMERR_INSUFFICIENT_MEMORY
 * - PMERR_INV_IN_AREA
 * - PMERR_INV_IN_PATH
 * - PMERR_PATH_LIMIT_EXCEEDED
 * - PMERR_PATH_UNKNOWN
 *
 * @par Remarks
 * The function is a fast path for paths that contain only line
 * segments; it is used by the area and path simulations when the
 * driver has not hooked the full path functions.  The PIPELINEINFO
 * selects whether the path represents an area boundary or a line
 * path and which clipping rules apply.
 *
 * @note Installed in g_tblDriver slot 0x52.  The public macro
 *       GreClip1DPath(a,b,c) expands to Gre32Entry5, so the handler
 *       receives the GRE_STUB_5 stub shape (a1, a2, a3, a4, fnCode);
 *       a4 is the pmddim-inserted placeholder replaced with the
 *       instance pointer.
 */
GRE_STUB_5 (GreDrvClip1DPath)

/*!
 * @brief Dispatch for GreDrawRawPath - draw a path supplied in its raw
 *        form.
 *
 * @param [in] a1         Device context handle.
 * @param [in] a2         Pointer to a PATH structure that has not yet
 *                        been converted into device-space curves.
 * @param [in] a3         Reserved.  Not described by EDM2.
 * @param [in] fnCode     High-order WORD=flags; low-order
 *                        WORD=NGreDrawRawPath.
 *
 * @return BOOLEAN success indicator.
 * @retval TRUE   Path drawn.
 * @retval FALSE  Error.
 *
 * @par EDM2 Reference
 * GreDrawRawPath (INCL_GRE_PATHS, NGre 0x00004053):
 * "GreDrawRawPath draws a path in its raw form.  The path may still
 * contain curves; the presentation driver is responsible for cooking
 * the path before rendering it, unless the engine has already cooked
 * it through GreCookWholePath or GreCookPathCurves."
 *
 * @par Support
 * | Simulated | Hooked | Chained |
 * |-----------|--------|---------|
 * |    No     |   Can  |   Can   |
 *
 * @par Possible Errors
 * When an error is detected, the handling routine must call
 * WinSetErrorInfo to post the condition.  Error codes for conditions
 * that the handling routine is expected to check include:
 * - PMERR_BASE_ERROR
 * - PMERR_COORDINATE_OVERFLOW
 * - PMERR_HDC_BUSY
 * - PMERR_INSUFFICIENT_MEMORY
 * - PMERR_INV_IN_AREA
 * - PMERR_INV_IN_PATH
 * - PMERR_PATH_LIMIT_EXCEEDED
 * - PMERR_PATH_UNKNOWN
 *
 * @par Remarks
 * A raw path is the exact sequence of primitives as issued by the
 * application.  Drivers that implement path rendering in hardware
 * may consume the raw form directly; drivers that work in device
 * space use GreDrawCookedPath instead.  Drawing a raw path updates
 * the current position to the last point of the path.
 *
 * @note Installed in g_tblDriver slot 0x53.  The public macro
 *       GreDrawRawPath(a,b) expands to Gre32Entry4, so the handler
 *       receives the GRE_STUB_4 stub shape (a1, a2, a3, fnCode); a3
 *       is the pmddim-inserted placeholder replaced with the
 *       instance pointer.
 */
GRE_STUB_4 (GreDrvDrawRawPath)

/*!
 * @brief Dispatch for GreDrawCookedPath - draw a path that has already
 *        been converted into device-space lines and curves.
 *
 * @param [in] a1         Device context handle.
 * @param [in] a2         Pointer to a PATH structure that has been
 *                        cooked by GreCookWholePath or
 *                        GreCookPathCurves.
 * @param [in] a3         Pointer to a CURVE structure that describes
 *                        the cooked curve segments, or NULL if the
 *                        path contains lines only.
 * @param [in] a4         Number of curve segments, or 0 if a3 is
 *                        NULL.
 * @param [in] a5         Reserved.  Not described by EDM2.
 * @param [in] fnCode     High-order WORD=flags; low-order
 *                        WORD=NGreDrawCookedPath.
 *
 * @return BOOLEAN success indicator.
 * @retval TRUE   Path drawn.
 * @retval FALSE  Error.
 *
 * @par EDM2 Reference
 * GreDrawCookedPath (INCL_GRE_PATHS, NGre 0x00004054):
 * "GreDrawCookedPath draws a path that has already been converted
 * into device-space lines and curves.  The presentation driver can
 * render the cooked form directly without repeating the cooking
 * step."
 *
 * @par Support
 * | Simulated | Hooked | Chained |
 * |-----------|--------|---------|
 * |    No     |   Can  |   Can   |
 *
 * @par Possible Errors
 * When an error is detected, the handling routine must call
 * WinSetErrorInfo to post the condition.  Error codes for conditions
 * that the handling routine is expected to check include:
 * - PMERR_BASE_ERROR
 * - PMERR_COORDINATE_OVERFLOW
 * - PMERR_HDC_BUSY
 * - PMERR_INSUFFICIENT_MEMORY
 * - PMERR_INV_IN_AREA
 * - PMERR_INV_IN_PATH
 * - PMERR_PATH_LIMIT_EXCEEDED
 * - PMERR_PATH_UNKNOWN
 *
 * @par Remarks
 * Cooking a path applies the current model, viewing and
 * window-to-viewport transforms and flattens curves into line
 * segments.  The cooked form is therefore reusable across redraws as
 * long as the transforms do not change.  Drawing a cooked path
 * updates the current position to the last point of the path.
 *
 * @note Installed in g_tblDriver slot 0x54.  The public macro
 *       GreDrawCookedPath(a,b,c,d) expands to Gre32Entry6, so the
 *       handler receives the GRE_STUB_6 stub shape (a1, a2, a3, a4,
 *       a5, fnCode); a5 is the pmddim-inserted placeholder replaced
 *       with the instance pointer.
 */
GRE_STUB_6 (GreDrvDrawCookedPath)

/*!
 * @brief Dispatch for GrePathToRegion - convert a path into a region.
 *
 * @param [in] a1         Device context handle.
 * @param [in] a2         Path identifier.  Must be 1 (the current
 *                        path) for the function to succeed.
 * @param [in] a3         Conversion mode flag selecting how the path
 *                        is interpreted (boundary fill rule,
 *                        winding vs. alternate).
 * @param [in] a4         Reserved.  Not described by EDM2.
 * @param [in] fnCode     High-order WORD=flags; low-order
 *                        WORD=NGrePathToRegion.
 *
 * @return HRGN handle of the newly created region, or RGN_ERROR on
 *         failure.
 * @retval non-zero   Handle of the region built from the path.
 * @retval RGN_ERROR  Error.
 *
 * @par EDM2 Reference
 * GrePathToRegion (INCL_GRE_PATHS, NGre 0x00004057):
 * "GrePathToRegion converts the current path into a region.  The
 * current path is consumed by the conversion and must be re-created
 * if it is still needed."
 *
 * @par Support
 * | Simulated | Hooked | Chained |
 * |-----------|--------|---------|
 * |    No     |   Can  |   Can   |
 *
 * @par Possible Errors
 * When an error is detected, the handling routine must call
 * WinSetErrorInfo to post the condition.  Error codes for conditions
 * that the handling routine is expected to check include:
 * - PMERR_BASE_ERROR
 * - PMERR_HDC_BUSY
 * - PMERR_INSUFFICIENT_MEMORY
 * - PMERR_INV_IN_AREA
 * - PMERR_INV_IN_PATH
 * - PMERR_PATH_LIMIT_EXCEEDED
 * - PMERR_PATH_UNKNOWN
 *
 * @par Remarks
 * The resulting region contains the area enclosed by the path; it
 * can subsequently be selected as a clip region or combined with
 * other regions.  The path is destroyed as a side effect.  Drivers
 * that do not implement path rendering natively can return the
 * engine-simulated form by chaining to the default entry.
 *
 * @note Installed in g_tblDriver slot 0x57.  The public macro
 *       GrePathToRegion(a,b,c) expands to Gre32Entry5, so the handler
 *       receives the GRE_STUB_5 stub shape (a1, a2, a3, a4, fnCode);
 *       a4 is the pmddim-inserted placeholder replaced with the
 *       instance pointer.
 */
GRE_STUB_5 (GreDrvPathToRegion)

/*!
 * @brief Dispatch for GreConvertPath - convert a path between
 *        coordinate spaces.
 *
 * @param [in] a1         Device context handle.
 * @param [in] a2         Pointer to a PATH structure to convert.
 * @param [in] a3         Source coordinate space (CVTC_* constant).
 * @param [in] a4         Destination coordinate space (CVTC_*
 *                        constant).
 * @param [in] a5         Pointer to a CURVE structure that receives
 *                        the converted curve segments, or NULL when
 *                        the path contains lines only.
 * @param [in] a6         Number of curve segments available at a5, or
 *                        0 if a5 is NULL.
 * @param [in] a7         Reserved.  Not described by EDM2.
 * @param [in] fnCode     High-order WORD=flags; low-order
 *                        WORD=NGreConvertPath.
 *
 * @return BOOLEAN success indicator.
 * @retval TRUE   Path converted.
 * @retval FALSE  Error.
 *
 * @par EDM2 Reference
 * GreConvertPath (INCL_GRE_XFORMS, NGre 0x00004097):
 * "GreConvertPath converts a path from one coordinate space to
 * another.  The source and destination spaces are identified by the
 * CVTC_* constants used by GreConvert.  Curves are converted in
 * place; line vertices are converted through the same accumulated
 * transform."
 *
 * @par Support
 * | Simulated | Hooked | Chained |
 * |-----------|--------|---------|
 * |    No     |   Can  |   Can   |
 *
 * @par Possible Errors
 * When an error is detected, the handling routine must call
 * WinSetErrorInfo to post the condition.  Error codes for conditions
 * that the handling routine is expected to check include:
 * - PMERR_BASE_ERROR
 * - PMERR_COORDINATE_OVERFLOW
 * - PMERR_HDC_BUSY
 * - PMERR_INSUFFICIENT_MEMORY
 * - PMERR_INV_COORD_SPACE
 * - PMERR_INV_LENGTH_OR_COUNT
 * - PMERR_PATH_LIMIT_EXCEEDED
 * - PMERR_PATH_UNKNOWN
 *
 * @par Remarks
 * The transform between a3 and a4 is built from the DC's current
 * model, viewing, window-to-viewport and device transforms using the
 * same composition rules as GreConvert.  Converting a path does not
 * change the current position and does not modify the DC's
 * transforms.
 *
 * @note Installed in g_tblDriver slot 0x97.  The public macro
 *       GreConvertPath(a,b,c,d,e,f) expands to Gre32Entry8, so the
 *       handler receives the GRE_STUB_8 stub shape (a1, a2, a3, a4,
 *       a5, a6, a7, fnCode); a7 is the pmddim-inserted placeholder
 *       replaced with the instance pointer.
 */
GRE_STUB_8 (GreDrvConvertPath)

/*!
 * @brief Dispatch for GreDeviceGetAttributes - query presentation
 *        driver attributes.
 *
 * @param [in] a1         Device context handle.
 * @param [in] a2         Primitive type whose attributes are queried
 *                        (lPrimType).
 * @param [in] a3         Attribute selector (lAttribute).
 * @param [in] a4         Pointer to a BUNDLE structure that receives
 *                        the current attribute value.
 * @param [in] a5         Reserved.  Not described by EDM2.
 * @param [in] fnCode     High-order WORD=flags; low-order
 *                        WORD=NGreDeviceGetAttributes.
 *
 * @return BOOLEAN success indicator.
 * @retval TRUE   Attribute copied into a4.
 * @retval FALSE  Error.
 *
 * @par EDM2 Reference
 * GreDeviceGetAttributes (INCL_GRE_DEVMISC1, NGre 0x0000609D):
 * "GreDeviceGetAttributes copies the current value of a single
 * presentation driver attribute into the bundle pointed to by the
 * caller.  The attribute is selected by lPrimType and lAttribute,
 * which follow the same encoding as GreSetAttributes."
 *
 * @par Support
 * | Simulated | Hooked | Chained |
 * |-----------|--------|---------|
 * |    No     |  Must  |   Can   |
 *
 * @par Possible Errors
 * When an error is detected, the handling routine must call
 * WinSetErrorInfo to post the condition.  Error codes for conditions
 * that the handling routine is expected to check include:
 * - PMERR_DEV_FUNC_NOT_INSTALLED
 * - PMERR_INV_HDC
 * - PMERR_INV_PRIMITIVE_TYPE
 *
 * @par Remarks
 * The function is mandatory for all presentation drivers and is the
 * counterpart of GreSetAttributes.  It is used by GpiQueryAttrs to
 * return attribute values to the application in the same encoding
 * that GreSetAttributes accepts.  A driver that does not cache an
 * attribute value itself must chain to the default entry, which
 * reads the value from the graphics engine's simulation state.
 *
 * @note Installed in g_tblDriver slot 0x9D.  The public macro
 *       GreDeviceGetAttributes(a,b,c,d) expands to Gre32Entry6, so
 *       the handler receives the GRE_STUB_6 stub shape (a1, a2, a3,
 *       a4, a5, fnCode); a5 is the pmddim-inserted placeholder
 *       replaced with the instance pointer.
 */
GRE_STUB_6 (GreDrvDeviceGetAttributes)

/*!
 * @brief Dispatch for GreDeviceSetAVIOFont2 - install an AVIO font.
 *
 * @param [in] a1         Device context handle.
 * @param [in] a2         Pointer to a FATTRS structure describing the
 *                        logical font to install.
 * @param [in] a3         Pointer to a FOCAFONT structure that receives
 *                        the realized font data.
 * @param [in] a4         Locale identifier (LCID) selecting the code
 *                        page context in which the font is installed.
 * @param [in] a5         Reserved.  Not described by EDM2.
 * @param [in] fnCode     High-order WORD=flags; low-order
 *                        WORD=NGreDeviceSetAVIOFont2.
 *
 * @return ULONG result.
 * @retval non-zero  Font installed.
 * @retval 0         Error.
 *
 * @par EDM2 Reference
 * GreDeviceSetAVIOFont2 (INCL_GRE_DEVMISC1, NGre 0x0000409E):
 * "GreDeviceSetAVIOFont2 installs an AVIO font in the device
 * context.  The font is selected by the FATTRS structure; the
 * realized form is returned through the FOCAFONT structure so that
 * the caller can reuse it without re-resolving the font for every
 * character."
 *
 * @par Support
 * | Simulated | Hooked | Chained |
 * |-----------|--------|---------|
 * |    No     |   Can  |   Can   |
 *
 * @par Possible Errors
 * When an error is detected, the handling routine must call
 * WinSetErrorInfo to post the condition.  Error codes for conditions
 * that the handling routine is expected to check include:
 * - PMERR_BASE_ERROR
 * - PMERR_DEV_FUNC_NOT_INSTALLED
 * - PMERR_FONT_FILE_NOT_LOADED
 * - PMERR_FONT_NOT_LOADED
 * - PMERR_INV_CODEPAGE
 * - PMERR_INV_FONT_FILE_DATA
 * - PMERR_INV_HDC
 *
 * @par Remarks
 * GreDeviceSetAVIOFont2 differs from GreDeviceSetAVIOFont in that the
 * realized font data is returned to the caller rather than cached
 * only inside the driver; the caller is expected to pass the
 * realized form back on subsequent character output calls.  The
 * function is used by the AVIO subsystem together with GreCharRect,
 * GreCharStr and GreScrollRect.
 *
 * @note Installed in g_tblDriver slot 0x9E.  The public macro
 *       GreDeviceSetAVIOFont2(a,b,c,d) expands to Gre32Entry6, so
 *       the handler receives the GRE_STUB_6 stub shape (a1, a2, a3,
 *       a4, a5, fnCode); a5 is the pmddim-inserted placeholder
 *       replaced with the instance pointer.
 */
GRE_STUB_6 (GreDrvDeviceSetAVIOFont2)

/*!
 * @brief Dispatch for GreGetPairKerningTable - retrieve the pair
 *        kerning table for a font.
 *
 * @param [in] a1         Device context handle.
 * @param [in] a2         Code point (lCode) whose kerning pairs are to
 *                        be retrieved.
 * @param [in] a3         Pointer to a KERNINGPAIRS structure that
 *                        receives the kerning pairs, or NULL to query
 *                        the required buffer size.
 * @param [in] a4         Reserved.  Not described by EDM2.
 * @param [in] fnCode     High-order WORD=flags; low-order
 *                        WORD=NGreGetPairKerningTable.
 *
 * @return ULONG result.
 * @retval >0   Number of kerning pairs written (or required).
 * @retval 0    No kerning pairs available for a2.
 *
 * @par EDM2 Reference
 * GreGetPairKerningTable (INCL_GRE_DEVMISC1, NGre 0x000040A0):
 * "GreGetPairKerningTable returns the kerning pairs associated with
 * the code point lCode.  When the caller passes a NULL destination,
 * the function returns the number of pairs that would be written."
 *
 * @par Support
 * | Simulated | Hooked | Chained |
 * |-----------|--------|---------|
 * |    No     |  Must  |   Can   |
 *
 * @par Possible Errors
 * When an error is detected, the handling routine must call
 * WinSetErrorInfo to post the condition.  Error codes for conditions
 * that the handling routine is expected to check include:
 * - PMERR_COORDINATE_OVERFLOW
 * - PMERR_DEV_FUNC_NOT_INSTALLED
 * - PMERR_EXCEEDS_MAX_SEG_LENGTH
 * - PMERR_HDC_BUSY
 * - PMERR_INV_HDC
 *
 * @par Remarks
 * The function is mandatory for all presentation drivers; it is used
 * by GpiQueryFonts to report kerning information to the application.
 * A NULL a3 is the standard two-call idiom: first call to learn the
 * pair count, second call to fetch the pairs.
 *
 * @note Installed in g_tblDriver slot 0xA0.  The public macro
 *       GreGetPairKerningTable(a,b,c) expands to Gre32Entry5, so the
 *       handler receives the GRE_STUB_5 stub shape (a1, a2, a3, a4,
 *       fnCode); a4 is the pmddim-inserted placeholder replaced with
 *       the instance pointer.
 */
GRE_STUB_5 (GreDrvGetPairKerningTable)

/*!
 * @brief Dispatch for GreDeviceSetAVIOFont - install an AVIO font
 *        without returning the realized form.
 *
 * @param [in] a1         Device context handle.
 * @param [in] a2         Pointer to a FOCAFONT structure that selects
 *                        the font to install.
 * @param [in] a3         Locale identifier (LCID) selecting the code
 *                        page context in which the font is installed.
 * @param [in] a4         Reserved.  Not described by EDM2.
 * @param [in] fnCode     High-order WORD=flags; low-order
 *                        WORD=NGreDeviceSetAVIOFont.
 *
 * @return ULONG result.
 * @retval non-zero  Font installed.
 * @retval 0         Error.
 *
 * @par EDM2 Reference
 * GreDeviceSetAVIOFont (INCL_GRE_DEVMISC1, NGre 0x000040A1):
 * "GreDeviceSetAVIOFont installs an AVIO font in the device context
 * from a realized FOCAFONT structure.  Unlike
 * GreDeviceSetAVIOFont2, the function does not return realized font
 * data to the caller; the font is cached only inside the driver."
 *
 * @par Support
 * | Simulated | Hooked | Chained |
 * |-----------|--------|---------|
 * |    No     |   Can  |   Can   |
 *
 * @par Possible Errors
 * When an error is detected, the handling routine must call
 * WinSetErrorInfo to post the condition.  Error codes for conditions
 * that the handling routine is expected to check include:
 * - PMERR_BASE_ERROR
 * - PMERR_DEV_FUNC_NOT_INSTALLED
 * - PMERR_FONT_FILE_NOT_LOADED
 * - PMERR_FONT_NOT_LOADED
 * - PMERR_INV_CODEPAGE
 * - PMERR_INV_FONT_FILE_DATA
 * - PMERR_INV_HDC
 *
 * @par Remarks
 * The caller must already hold a realized FOCAFONT obtained through
 * an earlier GreRealizeFont or GreDeviceSetAVIOFont2 call.  This
 * entry point is used by the AVIO subsystem when the realized data
 * is already cached on the caller side; GreDeviceSetAVIOFont2 is
 * used otherwise.
 *
 * @note Installed in g_tblDriver slot 0xA1.  The public macro
 *       GreDeviceSetAVIOFont(a,b,c) expands to Gre32Entry5, so the
 *       handler receives the GRE_STUB_5 stub shape (a1, a2, a3, a4,
 *       fnCode); a4 is the pmddim-inserted placeholder replaced with
 *       the instance pointer.
 */
GRE_STUB_5 (GreDrvDeviceSetAVIOFont)

/*!
 * @brief Dispatch for GreDeviceSetAttributes - set one or more
 *        presentation driver attributes.
 *
 * @param [in] a1         Device context handle.
 * @param [in] a2         Primitive type whose attributes are set
 *                        (lPrimType).
 * @param [in] a3         Attribute selector (lAttribute).
 * @param [in] a4         Attribute value mask (flAttrsMask), used to
 *                        distinguish "leave alone" from "set to zero".
 * @param [in] a5         Pointer to a BUNDLE structure holding the
 *                        new attribute values.
 * @param [in] a6         Reserved.  Not described by EDM2.
 * @param [in] fnCode     High-order WORD=flags; low-order
 *                        WORD=NGreDeviceSetAttributes.
 *
 * @return ULONG result.
 * @retval non-zero  Attributes accepted.
 * @retval 0         Error.
 *
 * @par EDM2 Reference
 * GreDeviceSetAttributes (INCL_GRE_DEVMISC1, NGre 0x000060A2):
 * "GreDeviceSetAttributes updates one or more presentation driver
 * attributes.  The attribute set is selected by lPrimType and
 * lAttribute; the flAttrsMask identifies which fields within the
 * bundle are valid."
 *
 * @par Support
 * | Simulated | Hooked | Chained |
 * |-----------|--------|---------|
 * |    No     |  Must  |   Can   |
 *
 * @par Possible Errors
 * When an error is detected, the handling routine must call
 * WinSetErrorInfo to post the condition.  Error codes for conditions
 * that the handling routine is expected to check include:
 * - PMERR_BASE_ERROR
 * - PMERR_DEV_FUNC_NOT_INSTALLED
 * - PMERR_HDC_BUSY
 * - PMERR_INSUFFICIENT_MEMORY
 * - PMERR_INV_HDC
 * - PMERR_INV_PRIMITIVE_TYPE
 * - PMERR_UNSUPPORTED_ATTR
 * - PMERR_UNSUPPORTED_ATTR_VALUE
 *
 * @par Remarks
 * The function is mandatory for all presentation drivers.  It is the
 * primary entry point used by GpiSetAttrs and is paired with
 * GreDeviceGetAttributes.  Drivers that cannot accept an attribute
 * value must post PMERR_UNSUPPORTED_ATTR_VALUE and leave the
 * existing value untouched; partial acceptance is not permitted.
 *
 * @note Installed in g_tblDriver slot 0xA2.  The public macro
 *       GreDeviceSetAttributes(a,b,c,d,e) expands to Gre32Entry7, so
 *       the handler receives the GRE_STUB_7 stub shape (a1, a2, a3,
 *       a4, a5, a6, fnCode); a6 is the pmddim-inserted placeholder
 *       replaced with the instance pointer.
 */
GRE_STUB_7 (GreDrvDeviceSetAttributes)

/*!
 * @brief Dispatch for GreDeviceSetGlobalAttribute - set a global
 *        presentation driver attribute.
 *
 * @param [in] a1         Device context handle.
 * @param [in] a2         Attribute selector (lAttribute).
 * @param [in] a3         Attribute value mask (flAttrsMask).
 * @param [in] a4         New attribute value.
 * @param [in] a5         Reserved.  Not described by EDM2.
 * @param [in] fnCode     High-order WORD=flags; low-order
 *                        WORD=NGreDeviceSetGlobalAttribute.
 *
 * @return ULONG result.
 * @retval non-zero  Attribute accepted.
 * @retval 0         Error.
 *
 * @par EDM2 Reference
 * GreDeviceSetGlobalAttribute (INCL_GRE_DEVMISC1, NGre 0x000060A3):
 * "GreDeviceSetGlobalAttribute updates a presentation driver
 * attribute that is global to the device rather than specific to a
 * single primitive type.  Global attributes include settings such as
 * the DC's background mix, the pick aperture and the correlation
 * mode."
 *
 * @par Support
 * | Simulated | Hooked | Chained |
 * |-----------|--------|---------|
 * |    No     |  Must  |   Can   |
 *
 * @par Possible Errors
 * When an error is detected, the handling routine must call
 * WinSetErrorInfo to post the condition.  Error codes for conditions
 * that the handling routine is expected to check include:
 * - PMERR_BASE_ERROR
 * - PMERR_DEV_FUNC_NOT_INSTALLED
 * - PMERR_HDC_BUSY
 * - PMERR_INV_HDC
 * - PMERR_UNSUPPORTED_ATTR
 * - PMERR_UNSUPPORTED_ATTR_VALUE
 *
 * @par Remarks
 * The function is mandatory for all presentation drivers.  It is
 * called by GpiSetGlobalAttrs and by the graphics engine itself when
 * a global attribute has to be propagated to the driver.  Attributes
 * not supported by a particular driver must be rejected as a whole,
 * not partially applied.
 *
 * @note Installed in g_tblDriver slot 0xA3.  The public macro
 *       GreDeviceSetGlobalAttribute(a,b,c,d) expands to Gre32Entry6,
 *       so the handler receives the GRE_STUB_6 stub shape (a1, a2,
 *       a3, a4, a5, fnCode); a5 is the pmddim-inserted placeholder
 *       replaced with the instance pointer.
 */
GRE_STUB_6 (GreDrvDeviceSetGlobalAttribute)

/*!
 * @brief Dispatch for GreNotifyTransformChange - notify the driver
 *        that one or more coordinate transforms have changed.
 *
 * @param [in] a1         Device context handle.
 * @param [in] a2         Option flags identifying which transforms
 *                        changed (model, viewing, window-to-viewport,
 *                        device).
 * @param [in] a3         Pointer to a NOTIFYTRANSFORMDATA structure
 *                        that carries the new transform values, or
 *                        NULL to indicate that the driver should
 *                        query them itself.
 * @param [in] a4         Reserved.  Not described by EDM2.
 * @param [in] fnCode     High-order WORD=flags; low-order
 *                        WORD=NGreNotifyTransformChange.
 *
 * @return BOOLEAN success indicator.
 * @retval TRUE   Driver updated.
 * @retval FALSE  Error.
 *
 * @par EDM2 Reference
 * GreNotifyTransformChange (INCL_GRE_DEVMISC2, NGre 0x000040A5):
 * "GreNotifyTransformChange informs the presentation driver that the
 * current model, viewing, window-to-viewport or device transforms
 * have been modified.  The driver may cache the new transform to
 * avoid re-querying it on every primitive."
 *
 * @par Support
 * | Simulated | Hooked | Chained |
 * |-----------|--------|---------|
 * |    No     |  Must  |   Can   |
 *
 * @par Possible Errors
 * When an error is detected, the handling routine must call
 * WinSetErrorInfo to post the condition.  Error codes for conditions
 * that the handling routine is expected to check include:
 * - PMERR_BASE_ERROR
 * - PMERR_COORDINATE_OVERFLOW
 * - PMERR_DEV_FUNC_NOT_INSTALLED
 * - PMERR_HDC_BUSY
 * - PMERR_INV_COORD_SPACE
 *
 * @par Remarks
 * The function is mandatory for all presentation drivers.  The
 * graphics engine calls it after GpiSetModelTransform,
 * GpiSetPageViewport, GpiSetViewingTransformMatrix and similar
 * transform-changing functions.  A driver that caches transforms
 * must refresh its cache; a driver that reads the transforms
 * directly on demand may return TRUE immediately.
 *
 * @note Installed in g_tblDriver slot 0xA5.  The public macro
 *       GreNotifyTransformChange(a,b,c) expands to Gre32Entry5, so
 *       the handler receives the GRE_STUB_5 stub shape (a1, a2, a3,
 *       a4, fnCode); a4 is the pmddim-inserted placeholder replaced
 *       with the instance pointer.
 */
GRE_STUB_5 (GreDrvNotifyTransformChange)

/*!
 * @brief Dispatch for GreRealizeFont - realize a logical font in the
 *        presentation driver.
 *
 * @param [in] a1         Device context handle.
 * @param [in] a2         Option flags (lOptions) selecting how the
 *                        realization is performed.
 * @param [in] a3         Pointer to a FATTRS structure describing the
 *                        logical font to realize.
 * @param [in] a4         Pointer to a FOCAFONT structure that receives
 *                        the realized font data.
 * @param [in] a5         Reserved.  Not described by EDM2.
 * @param [in] fnCode     High-order WORD=flags; low-order
 *                        WORD=NGreRealizeFont.
 *
 * @return ULONG result.
 * @retval non-zero  Font realized.
 * @retval 0         Error.
 *
 * @par EDM2 Reference
 * GreRealizeFont (INCL_GRE_DEVMISC2, NGre 0x000040A6):
 * "GreRealizeFont realizes a logical font in the presentation
 * driver.  The realized font data is returned through the FOCAFONT
 * structure and can be selected by a subsequent
 * GreDeviceSetAVIOFont or GreSetAttributes call."
 *
 * @par Support
 * | Simulated | Hooked | Chained |
 * |-----------|--------|---------|
 * |    No     |  Must  |   Can   |
 *
 * @par Possible Errors
 * When an error is detected, the handling routine must call
 * WinSetErrorInfo to post the condition.  Error codes for conditions
 * that the handling routine is expected to check include:
 * - PMERR_COORDINATE_OVERFLOW
 * - PMERR_DEV_FUNC_NOT_INSTALLED
 * - PMERR_HDC_BUSY
 * - PMERR_INV_COORD_SPACE
 * - PMERR_INV_HDC
 * - PMERR_INV_LENGTH_OR_COUNT
 *
 * @par Remarks
 * The function is mandatory for all presentation drivers.  It is
 * called by GpiCreateLogFont and is the font counterpart of the
 * attribute realization performed by GreDeviceSetAttributes.
 * Realization binds a logical font to a specific device font; the
 * realized FOCAFONT is portable across DCs opened on the same
 * driver but not across drivers.
 *
 * @note Installed in g_tblDriver slot 0xA6.  The public macro
 *       GreRealizeFont(a,b,c,d) expands to Gre32Entry6, so the
 *       handler receives the GRE_STUB_6 stub shape (a1, a2, a3, a4,
 *       a5, fnCode); a5 is the pmddim-inserted placeholder replaced
 *       with the instance pointer.
 */
GRE_STUB_6 (GreDrvRealizeFont)

/*!
 * @brief Dispatch for GreErasePS - erase the presentation space.
 *
 * @param [in] a1         Device context handle.
 * @param [in] a2         Reserved.  Not described by EDM2.
 * @param [in] fnCode     High-order WORD=flags; low-order
 *                        WORD=NGreErasePS.
 *
 * @return BOOLEAN success indicator.
 * @retval TRUE   Presentation space erased.
 * @retval FALSE  Error.
 *
 * @par EDM2 Reference
 * GreErasePS (INCL_GRE_DEVMISC2, NGre 0x000040A7):
 * "GreErasePS erases the presentation space using the current
 * background color and mix.  The whole device rectangle is erased,
 * subject to the current clip region."
 *
 * @par Support
 * | Simulated | Hooked | Chained |
 * |-----------|--------|---------|
 * |    No     |  Must  |   Can   |
 *
 * @par Possible Errors
 * When an error is detected, the handling routine must call
 * WinSetErrorInfo to post the condition.  Error codes for conditions
 * that the handling routine is expected to check include:
 * - PMERR_BASE_ERROR
 * - PMERR_DEV_FUNC_NOT_INSTALLED
 * - PMERR_HDC_BUSY
 * - PMERR_INV_HDC
 *
 * @par Remarks
 * The function is mandatory for all presentation drivers.  It is
 * called by GpiErase and also by the engine when a memory DC is
 * opened or reset.  The function must respect the current clip
 * region and the current background mix; it must not modify the
 * current position, the path state or any attributes.
 *
 * @note Installed in g_tblDriver slot 0xA7.  The public macro
 *       GreErasePS(a) expands to Gre32Entry3, so the handler receives
 *       the GRE_STUB_2 stub shape (a1, a2, fnCode); a2 is the
 *       pmddim-inserted placeholder replaced with the instance
 *       pointer.
 */
GRE_STUB_2 (GreDrvErasePS)

/*!
 * @brief Dispatch for GreSetStyleRatio - set the geometric line style
 *        ratio.
 *
 * @param [in] a1         Device context handle.
 * @param [in] a2         Pointer to a data block carrying the new
 *                        style ratio (two FIXED values: pattern and
 *                        gap lengths relative to the line width).
 * @param [in] a3         Reserved.  Not described by EDM2.
 * @param [in] fnCode     High-order WORD=flags; low-order
 *                        WORD=NGreSetStyleRatio.
 *
 * @return BOOLEAN success indicator.
 * @retval TRUE   Style ratio accepted.
 * @retval FALSE  Error.
 *
 * @par EDM2 Reference
 * GreSetStyleRatio (INCL_GRE_DEVMISC2, NGre 0x000040A8):
 * "GreSetStyleRatio informs the presentation driver of the current
 * geometric line style ratio.  The ratio determines the lengths of
 * the dash and gap segments of geometric line styles as multiples of
 * the line width."
 *
 * @par Support
 * | Simulated | Hooked | Chained |
 * |-----------|--------|---------|
 * |    No     |  Must  |   Can   |
 *
 * @par Possible Errors
 * When an error is detected, the handling routine must call
 * WinSetErrorInfo to post the condition.  Error codes for conditions
 * that the handling routine is expected to check include:
 * - PMERR_DEV_FUNC_NOT_INSTALLED
 * - PMERR_INV_HDC
 *
 * @par Remarks
 * The function is mandatory for all presentation drivers.  It is
 * called by GpiSetStyleRatio whenever the application changes the
 * geometric line style ratio.  Drivers that implement geometric
 * lines in hardware may cache the ratio; drivers that render lines
 * in software may read the ratio on demand.  The function must not
 * affect any other attribute.
 *
 * @note Installed in g_tblDriver slot 0xA8.  The public macro
 *       GreSetStyleRatio(a,b) expands to Gre32Entry4, so the handler
 *       receives the GRE_STUB_4 stub shape (a1, a2, a3, fnCode); a3 is
 *       the pmddim-inserted placeholder replaced with the instance
 *       pointer.
 */
GRE_STUB_4 (GreDrvSetStyleRatio)

/*!
 * @brief Dispatch for GreDeviceQueryFontAttributes - retrieve the
 *        FONTMETRICS of a device font.
 *
 * @param [in] a1         Device context handle.
 * @param [in] a2         Font identifier (lCode) selecting the font
 *                        whose metrics are requested.
 * @param [in] a3         Pointer to a FONTMETRICS structure that
 *                        receives the font metrics.
 * @param [in] a4         Reserved.  Not described by EDM2.
 * @param [in] fnCode     High-order WORD=flags; low-order
 *                        WORD=NGreDeviceQueryFontAttributes.
 *
 * @return BOOLEAN success indicator.
 * @retval TRUE   Metrics copied into a3.
 * @retval FALSE  Error.
 *
 * @par EDM2 Reference
 * GreDeviceQueryFontAttributes (INCL_GRE_DEVMISC2, NGre 0x000040A9):
 * "GreDeviceQueryFontAttributes fills the FONTMETRICS structure
 * pointed to by the caller with the metrics of the device font
 * selected by lCode."
 *
 * @par Support
 * | Simulated | Hooked | Chained |
 * |-----------|--------|---------|
 * |    No     |  Must  |   Can   |
 *
 * @par Possible Errors
 * When an error is detected, the handling routine must call
 * WinSetErrorInfo to post the condition.  Error codes for conditions
 * that the handling routine is expected to check include:
 * - PMERR_DEV_FUNC_NOT_INSTALLED
 * - PMERR_INV_HDC
 *
 * @par Remarks
 * The function is mandatory for all presentation drivers.  It is
 * used by GpiQueryFontMetrics and by the font-matching code inside
 * the graphics engine.  The FONTMETRICS structure must be filled
 * completely; fields that do not apply to the device are set to
 * zero rather than left untouched.
 *
 * @note Installed in g_tblDriver slot 0xA9.  The public macro
 *       GreDeviceQueryFontAttributes(a,b,c) expands to Gre32Entry5,
 *       so the handler receives the GRE_STUB_5 stub shape (a1, a2,
 *       a3, a4, fnCode); a4 is the pmddim-inserted placeholder
 *       replaced with the instance pointer.
 */
GRE_STUB_5 (GreDrvDeviceQueryFontAttributes)

/*!
 * @brief Dispatch for GreDeviceQueryFonts - enumerate the device
 *        fonts supported by the presentation driver.
 *
 * @param [in]  a1        Device context handle.
 * @param [in]  a2        Option flags (lOptions) selecting the
 *                        subset of fonts to enumerate.
 * @param [in]  a3        Pointer to a face-name string, or NULL to
 *                        enumerate fonts of all faces.
 * @param [out] a4        Pointer to an array of FONTMETRICS that
 *                        receives the fonts, or NULL to query the
 *                        required buffer size.
 * @param [in]  a5        Number of FONTMETRICS elements available in
 *                        a4, or 0 when a4 is NULL.
 * @param [out] a6        Pointer to a LONG that receives the number
 *                        of fonts matched (or required).
 * @param [in]  a7        Reserved.  Not described by EDM2.
 * @param [in]  fnCode    High-order WORD=flags; low-order
 *                        WORD=NGreDeviceQueryFonts.
 *
 * @return LONG result.
 * @retval >0  Number of fonts returned (or required).
 * @retval 0   No fonts match the selection.
 *
 * @par EDM2 Reference
 * GreDeviceQueryFonts (INCL_GRE_DEVMISC2, NGre 0x000040AA):
 * "GreDeviceQueryFonts returns the metrics of the device fonts that
 * match the selection criteria.  The caller passes a face-name
 * string to restrict the enumeration, or NULL to enumerate all
 * fonts.  When a4 is NULL the function returns the number of fonts
 * that would be written."
 *
 * @par Support
 * | Simulated | Hooked | Chained |
 * |-----------|--------|---------|
 * |    No     |  Must  |   Can   |
 *
 * @par Possible Errors
 * When an error is detected, the handling routine must call
 * WinSetErrorInfo to post the condition.  Error codes for conditions
 * that the handling routine is expected to check include:
 * - PMERR_COORDINATE_OVERFLOW
 * - PMERR_DEV_FUNC_NOT_INSTALLED
 * - PMERR_HDC_BUSY
 * - PMERR_INV_COORD_SPACE
 * - PMERR_INV_HDC
 * - PMERR_INV_LENGTH_OR_COUNT
 *
 * @par Remarks
 * The function is mandatory for all presentation drivers.  It is
 * used by GpiQueryFonts and is the primary enumeration path for the
 * application-visible font list.  The two-call idiom (a4 NULL first,
 * then a4 non-NULL) is standard; a6 receives the same count in both
 * calls.
 *
 * @note Installed in g_tblDriver slot 0xAA.  The public macro
 *       GreDeviceQueryFonts(a,b,c,d,e,f) expands to Gre32Entry8, so
 *       the handler receives the GRE_STUB_8 stub shape (a1, a2, a3,
 *       a4, a5, a6, a7, fnCode); a7 is the pmddim-inserted
 *       placeholder replaced with the instance pointer.
 */
GRE_STUB_8 (GreDrvDeviceQueryFonts)

/*!
 * @brief Dispatch for GreDeviceInvalidateVisRegion - mark the
 *        DC's visible region as invalid.
 *
 * @param [in] a1         Device context handle.
 * @param [in] a2         Option flags (lMode) selecting which part of
 *                        the visible region is invalidated.
 * @param [in] a3         Pointer to a DC_BLOCK structure describing
 *                        the visible region state, or NULL to
 *                        invalidate the whole visible region.
 * @param [in] a4         Reserved.  Not described by EDM2.
 * @param [in] fnCode     High-order WORD=flags; low-order
 *                        WORD=NGreDeviceInvalidateVisRegion.
 *
 * @return BOOLEAN success indicator.
 * @retval TRUE   Visible region invalidated.
 * @retval FALSE  Error.
 *
 * @par EDM2 Reference
 * GreDeviceInvalidateVisRegion (INCL_GRE_DEVMISC2,
 * NGre 0x000040AB):
 * "GreDeviceInvalidateVisRegion informs the presentation driver
 * that the visible region of the device context has changed and must
 * be re-read.  The DC_BLOCK structure carries the new state so that
 * the driver can avoid a full re-query."
 *
 * @par Support
 * | Simulated | Hooked | Chained |
 * |-----------|--------|---------|
 * |    No     |   Can  |   Can   |
 *
 * @par Possible Errors
 * When an error is detected, the handling routine must call
 * WinSetErrorInfo to post the condition.  Error codes for conditions
 * that the handling routine is expected to check include:
 * - PMERR_DEV_FUNC_NOT_INSTALLED
 * - PMERR_INV_HDC
 *
 * @par Remarks
 * The function is the notification counterpart of
 * GreSetupDC and is called by the Window Manager when the visible
 * region of the window changes without a full setup call.  A driver
 * that caches the visible region must discard its cache; a driver
 * that reads the region on demand may return TRUE immediately.
 *
 * @note Installed in g_tblDriver slot 0xAB.  The public macro
 *       GreDeviceInvalidateVisRegion(a,b,c) expands to Gre32Entry5,
 *       so the handler receives the GRE_STUB_5 stub shape (a1, a2,
 *       a3, a4, fnCode); a4 is the pmddim-inserted placeholder
 *       replaced with the instance pointer.
 */
GRE_STUB_5 (GreDrvDeviceInvalidateVisRegion)

/*!
 * @brief Dispatch for GreGetPickWindow - retrieve the current pick
 *        aperture rectangle.
 *
 * @param [in]  a1        Device context handle.
 * @param [out] a2        Pointer to a RECTL that receives the current
 *                        pick aperture rectangle.
 * @param [in]  a3        Reserved.  Not described by EDM2.
 * @param [in]  fnCode    High-order WORD=flags; low-order
 *                        WORD=NGreGetPickWindow.
 *
 * @return BOOLEAN success indicator.
 * @retval TRUE   Rectangle copied into a2.
 * @retval FALSE  Error.
 *
 * @par EDM2 Reference
 * GreGetPickWindow (INCL_GRE_PICK, NGre 0x000040AC):
 * "GreGetPickWindow copies the current pick aperture rectangle into
 * the buffer pointed to by the caller.  The pick aperture is
 * expressed in device coordinates."
 *
 * @par Support
 * | Simulated | Hooked | Chained |
 * |-----------|--------|---------|
 * |    No     |  Must  |   Can   |
 *
 * @par Possible Errors
 * When an error is detected, the handling routine must call
 * WinSetErrorInfo to post the condition.  Error codes for conditions
 * that the handling routine is expected to check include:
 * - PMERR_DEV_FUNC_NOT_INSTALLED
 * - PMERR_INV_HDC
 *
 * @par Remarks
 * The function is mandatory for all presentation drivers.  It is
 * called by GpiQueryPickAperturePosition and by the engine's
 * correlation code.  The rectangle returned must match the value
 * last stored by GreSetPickWindow.
 *
 * @note Installed in g_tblDriver slot 0xAC.  The public macro
 *       GreGetPickWindow(a,b) expands to Gre32Entry4, so the handler
 *       receives the GRE_STUB_4 stub shape (a1, a2, a3, fnCode); a3
 *       is the pmddim-inserted placeholder replaced with the instance
 *       pointer.
 */
GRE_STUB_4 (GreDrvGetPickWindow)

/*!
 * @brief Dispatch for GreSetPickWindow - set the pick aperture
 *        rectangle.
 *
 * @param [in] a1         Device context handle.
 * @param [in] a2         Pointer to a RECTL that holds the new pick
 *                        aperture rectangle, in device coordinates.
 * @param [in] a3         Reserved.  Not described by EDM2.
 * @param [in] fnCode     High-order WORD=flags; low-order
 *                        WORD=NGreSetPickWindow.
 *
 * @return BOOLEAN success indicator.
 * @retval TRUE   Rectangle accepted.
 * @retval FALSE  Error.
 *
 * @par EDM2 Reference
 * GreSetPickWindow (INCL_GRE_PICK, NGre 0x000040AD):
 * "GreSetPickWindow replaces the current pick aperture rectangle
 * with the one supplied by the caller.  The rectangle is expressed
 * in device coordinates and is used by the correlation logic of all
 * subsequent primitive calls."
 *
 * @par Support
 * | Simulated | Hooked | Chained |
 * |-----------|--------|---------|
 * |    No     |  Must  |   Can   |
 *
 * @par Possible Errors
 * When an error is detected, the handling routine must call
 * WinSetErrorInfo to post the condition.  Error codes for conditions
 * that the handling routine is expected to check include:
 * - PMERR_COORDINATE_OVERFLOW
 * - PMERR_DEV_FUNC_NOT_INSTALLED
 * - PMERR_HDC_BUSY
 * - PMERR_INV_COORD_SPACE
 *
 * @par Remarks
 * The function is mandatory for all presentation drivers.  It is
 * called by GpiSetPickAperturePosition and paired with
 * GreGetPickWindow.  A rectangle with zero width or zero height
 * disables correlation; the driver must still accept it and return
 * TRUE.
 *
 * @note Installed in g_tblDriver slot 0xAD.  The public macro
 *       GreSetPickWindow(a,b) expands to Gre32Entry4, so the handler
 *       receives the GRE_STUB_4 stub shape (a1, a2, a3, fnCode); a3
 *       is the pmddim-inserted placeholder replaced with the instance
 *       pointer.
 */
GRE_STUB_4 (GreDrvSetPickWindow)

/*!
 * @brief Dispatch for GreResetBounds - reset the bounding-box
 *        accumulator.
 *
 * @param [in] a1         Device context handle.
 * @param [in] a2         Reset mode (lMode) selecting whether the
 *                        bounds are cleared, primed with the current
 *                        position, or preserved for accumulation.
 * @param [in] a3         Reserved.  Not described by EDM2.
 * @param [in] fnCode     High-order WORD=flags; low-order
 *                        WORD=NGreResetBounds.
 *
 * @return BOOLEAN success indicator.
 * @retval TRUE   Bounds reset.
 * @retval FALSE  Error.
 *
 * @par EDM2 Reference
 * GreResetBounds (INCL_GRE_DEVMISC3, NGre 0x000040AE):
 * "GreResetBounds resets the bounding-box accumulator of the device
 * context.  Subsequent primitive calls contribute their extents to
 * the accumulator until it is reset again or read by
 * GreGetBoundsData."
 *
 * @par Support
 * | Simulated | Hooked | Chained |
 * |-----------|--------|---------|
 * |    No     |  Must  |   Can   |
 *
 * @par Possible Errors
 * When an error is detected, the handling routine must call
 * WinSetErrorInfo to post the condition.  Error codes for conditions
 * that the handling routine is expected to check include:
 * - PMERR_DEV_FUNC_NOT_INSTALLED
 * - PMERR_INV_HDC
 *
 * @par Remarks
 * The function is mandatory for all presentation drivers.  It is
 * called by GpiResetBoundaryData and is the entry point of the
 * boundary-data accumulation protocol that ends with
 * GreAccumulateBounds and GreGetBoundsData.
 *
 * @note Installed in g_tblDriver slot 0xAE.  The public macro
 *       GreResetBounds(a,b) expands to Gre32Entry4, so the handler
 *       receives the GRE_STUB_4 stub shape (a1, a2, a3, fnCode); a3
 *       is the pmddim-inserted placeholder replaced with the instance
 *       pointer.
 */
GRE_STUB_4 (GreDrvResetBounds)

/*!
 * @brief Dispatch for GreGetBoundsData - retrieve the accumulated
 *        bounding data.
 *
 * @param [in]  a1        Device context handle.
 * @param [in]  a2        Option flags (lOptions) selecting which
 *                        parts of the bounds data are returned.
 * @param [out] a3        Pointer to a RECTL that receives the
 *                        accumulated bounding rectangle, or NULL to
 *                        skip the rectangle output.
 * @param [in]  a4        Reserved.  Not described by EDM2.
 * @param [in]  fnCode    High-order WORD=flags; low-order
 *                        WORD=NGreGetBoundsData.
 *
 * @return BOOLEAN success indicator.
 * @retval TRUE   Data copied.
 * @retval FALSE  Error.
 *
 * @par EDM2 Reference
 * GreGetBoundsData (INCL_GRE_DEVMISC3, NGre 0x000040AF):
 * "GreGetBoundsData returns the accumulated bounding data of the
 * device context.  The data reflects all primitive calls made since
 * the accumulator was last reset by GreResetBounds."
 *
 * @par Support
 * | Simulated | Hooked | Chained |
 * |-----------|--------|---------|
 * |    No     |  Must  |   Can   |
 *
 * @par Possible Errors
 * When an error is detected, the handling routine must call
 * WinSetErrorInfo to post the condition.  Error codes for conditions
 * that the handling routine is expected to check include:
 * - PMERR_DEV_FUNC_NOT_INSTALLED
 * - PMERR_INV_HDC
 *
 * @par Remarks
 * The function is mandatory for all presentation drivers.  It is
 * called by GpiQueryBoundaryData and is the read side of the
 * boundary-data accumulation protocol.  The rectangle returned is
 * the smallest rectangle that encloses all primitives drawn since
 * the accumulator was reset; when nothing has been drawn, the
 * rectangle is empty (left equals right, bottom equals top).
 *
 * @note Installed in g_tblDriver slot 0xAF.  The public macro
 *       GreGetBoundsData(a,b,c) expands to Gre32Entry5, so the
 *       handler receives the GRE_STUB_5 stub shape (a1, a2, a3, a4,
 *       fnCode); a4 is the pmddim-inserted placeholder replaced with
 *       the instance pointer.
 */
GRE_STUB_5 (GreDrvGetBoundsData)

/*!
 * @brief Dispatch for GreAccumulateBounds - add a rectangle to the
 *        bounding-box accumulator.
 *
 * @param [in] a1         Device context handle.
 * @param [in] a2         Pointer to a RECTL whose extents are to be
 *                        merged into the accumulator.
 * @param [in] a3         Reserved.  Not described by EDM2.
 * @param [in] fnCode     High-order WORD=flags; low-order
 *                        WORD=NGreAccumulateBounds.
 *
 * @return ULONG result.
 * @retval non-zero  Rectangle merged.
 * @retval 0         Error.
 *
 * @par EDM2 Reference
 * GreAccumulateBounds (INCL_GRE_DEVMISC3, NGre 0x000040B0):
 * "GreAccumulateBounds merges the extents of the supplied rectangle
 * into the device context's bounding-box accumulator.  The
 * accumulator is read by GreGetBoundsData and reset by
 * GreResetBounds."
 *
 * @par Support
 * | Simulated | Hooked | Chained |
 * |-----------|--------|---------|
 * |    No     |  Must  |   Can   |
 *
 * @par Possible Errors
 * When an error is detected, the handling routine must call
 * WinSetErrorInfo to post the condition.  Error codes for conditions
 * that the handling routine is expected to check include:
 * - PMERR_DEV_FUNC_NOT_INSTALLED
 * - PMERR_INV_HDC
 *
 * @par Remarks
 * The function is mandatory for all presentation drivers.  It is
 * called both by the engine when simulating primitives that the
 * driver does not implement natively and by GpiAccumulateBounds for
 * application-driven accumulation.  The rectangle is expressed in
 * device coordinates and may be merged in any order; overlapping and
 * disjoint rectangles are both valid.
 *
 * @note Installed in g_tblDriver slot 0xB0.  The public macro
 *       GreAccumulateBounds(a,b) expands to Gre32Entry4, so the
 *       handler receives the GRE_STUB_4 stub shape (a1, a2, a3,
 *       fnCode); a3 is the pmddim-inserted placeholder replaced with
 *       the instance pointer.
 */
GRE_STUB_4 (GreDrvAccumulateBounds)

/*!
 * @brief Dispatch for GreGetExtraError - retrieve the driver-specific
 *        error value.
 *
 * @param [in] a1         Device context handle.
 * @param [in] a2         Reserved.  Not described by EDM2.
 * @param [in] fnCode     High-order WORD=flags; low-order
 *                        WORD=NGreGetExtraError.
 *
 * @return Driver-specific error value as FIXED.
 * @retval any  Last value stored by GreSetExtraError.
 *
 * @par EDM2 Reference
 * GreGetExtraError (INCL_GRE_DEVMISC3, NGre 0x000040B1):
 * "GreGetExtraError returns the driver-specific error value last
 * stored by GreSetExtraError.  The value is opaque to the graphics
 * engine and is used by the presentation driver to report
 * additional diagnostic information to the application through
 * WinGetLastError."
 *
 * @par Support
 * | Simulated | Hooked | Chained |
 * |-----------|--------|---------|
 * |    No     |  Must  |   Can   |
 *
 * @par Possible Errors
 * The function does not report errors of its own; it returns the
 * value most recently stored through GreSetExtraError, or 0 when
 * none has been stored.
 *
 * @par Remarks
 * The function is mandatory for all presentation drivers.  It is
 * called by WinGetLastError when the application asks for the
 * extra-error value.  The value is per-DC; two device contexts may
 * hold different extra-error values at the same time.
 *
 * @note Installed in g_tblDriver slot 0xB1.  The public macro
 *       GreGetExtraError(a) expands to Gre32Entry3, so the handler
 *       receives the GRE_STUB_2 stub shape (a1, a2, fnCode); a2 is
 *       the pmddim-inserted placeholder replaced with the instance
 *       pointer.
 */
GRE_STUB_2 (GreDrvGetExtraError)

/*!
 * @brief Dispatch for GreSetExtraError - store the driver-specific
 *        error value.
 *
 * @param [in] a1         Device context handle.
 * @param [in] a2         Driver-specific error value (FIXED).
 * @param [in] a3         Reserved.  Not described by EDM2.
 * @param [in] fnCode     High-order WORD=flags; low-order
 *                        WORD=NGreSetExtraError.
 *
 * @return Nothing (VOID).
 *
 * @par EDM2 Reference
 * GreSetExtraError (INCL_GRE_DEVMISC3, NGre 0x000040B2):
 * "GreSetExtraError stores a driver-specific error value in the
 * device context.  The value is later returned by
 * GreGetExtraError and reported to the application through
 * WinGetLastError."
 *
 * @par Support
 * | Simulated | Hooked | Chained |
 * |-----------|--------|---------|
 * |    No     |  Must  |   Can   |
 *
 * @par Possible Errors
 * The function does not report errors of its own; it always stores
 * the supplied value.  The driver-specific error value is
 * meaningful only when an accompanying PMERR_* code has already
 * been posted through WinSetErrorInfo.
 *
 * @par Remarks
 * The function is mandatory for all presentation drivers.  It is
 * the write side of the extra-error protocol and is used by the
 * driver to communicate fine-grained diagnostics that cannot be
 * expressed in the standard PMERR_* space.  The value is per-DC and
 * persists until the next GreSetExtraError or until the device
 * context is closed.
 *
 * @note Installed in g_tblDriver slot 0xB2.  The public macro
 *       GreSetExtraError(a,b) expands to Gre32Entry4, so the handler
 *       receives the GRE_STUB_4 stub shape (a1, a2, a3, fnCode); a3
 *       is the pmddim-inserted placeholder replaced with the instance
 *       pointer.  The handler returns VOID, which is the only stub
 *       shape in the driver table whose declared return type is not
 *       a code.
 */
GRE_STUB_4 (GreDrvSetExtraError)

/*!
 * @brief Dispatch for GreGetCodePage - retrieve the current code page
 *        of the device context.
 *
 * @param [in] a1         Device context handle.
 * @param [in] a2         Reserved.  Not described by EDM2.
 * @param [in] fnCode     High-order WORD=flags; low-order
 *                        WORD=NGreGetCodePage.
 *
 * @return Current code page number, or 0 on error.
 * @retval non-zero  Code page in effect for the device context.
 * @retval 0         Error.
 *
 * @par EDM2 Reference
 * GreGetCodePage (INCL_GRE_DEVMISC3, NGre 0x000040B3):
 * "GreGetCodePage returns the code page currently in effect for the
 * device context.  The code page determines how character codes in
 * string primitives are mapped to glyphs."
 *
 * @par Support
 * | Simulated | Hooked | Chained |
 * |-----------|--------|---------|
 * |    No     |  Must  |   Can   |
 *
 * @par Possible Errors
 * When an error is detected, the handling routine must call
 * WinSetErrorInfo to post the condition.  Error codes for conditions
 * that the handling routine is expected to check include:
 * - PMERR_DEV_FUNC_NOT_INSTALLED
 * - PMERR_INV_HDC
 *
 * @par Remarks
 * The function is mandatory for all presentation drivers and is the
 * counterpart of GreSetCodePage.  The value returned is the one
 * last set by GreSetCodePage on this device context or, if none was
 * set, the code page inherited from the process that opened the
 * device context.
 *
 * @note Installed in g_tblDriver slot 0xB3.  The public macro
 *       GreGetCodePage(a) expands to Gre32Entry3, so the handler
 *       receives the GRE_STUB_2 stub shape (a1, a2, fnCode); a2 is the
 *       pmddim-inserted placeholder replaced with the instance
 *       pointer.
 */
GRE_STUB_2 (GreDrvGetCodePage)

/*!
 * @brief Dispatch for GreSetCodePage - set the code page of the
 *        device context.
 *
 * @param [in] a1         Device context handle.
 * @param [in] a2         New code page number.
 * @param [in] a3         Reserved.  Not described by EDM2.
 * @param [in] fnCode     High-order WORD=flags; low-order
 *                        WORD=NGreSetCodePage.
 *
 * @return BOOLEAN success indicator.
 * @retval TRUE   Code page accepted.
 * @retval FALSE  Error.
 *
 * @par EDM2 Reference
 * GreSetCodePage (INCL_GRE_DEVMISC3, NGre 0x000040B4):
 * "GreSetCodePage sets the code page used by the device context for
 * character mapping.  The code page must be one of those supported
 * by the presentation driver; unsupported code pages are rejected
 * with PMERR_INV_CODEPAGE."
 *
 * @par Support
 * | Simulated | Hooked | Chained |
 * |-----------|--------|---------|
 * |    No     |  Must  |   Can   |
 *
 * @par Possible Errors
 * When an error is detected, the handling routine must call
 * WinSetErrorInfo to post the condition.  Error codes for conditions
 * that the handling routine is expected to check include:
 * - PMERR_DEV_FUNC_NOT_INSTALLED
 * - PMERR_EXCEEDS_MAX_SEG_LENGTH
 * - PMERR_INSUFFICIENT_MEMORY
 * - PMERR_INV_CODEPAGE
 *
 * @par Remarks
 * The function is mandatory for all presentation drivers.  It is
 * called by GpiSetCp and by the engine when a code page change
 * propagates from the process to the device context.  A driver that
 * cannot honor the requested code page must reject the call as a
 * whole; partial acceptance is not permitted.
 *
 * @note Installed in g_tblDriver slot 0xB4.  The public macro
 *       GreSetCodePage(a,b) expands to Gre32Entry4, so the handler
 *       receives the GRE_STUB_4 stub shape (a1, a2, a3, fnCode); a3
 *       is the pmddim-inserted placeholder replaced with the instance
 *       pointer.
 */
GRE_STUB_4 (GreDrvSetCodePage)

/*!
 * @brief Dispatch for GreLockDevice - lock the device for exclusive
 *        access by the calling thread.
 *
 * @param [in] a1         Device context handle.
 * @param [in] a2         Reserved.  Not described by EDM2.
 * @param [in] fnCode     High-order WORD=flags; low-order
 *                        WORD=NGreLockDevice.
 *
 * @return BOOLEAN success indicator.
 * @retval TRUE   Device locked.
 * @retval FALSE  Error.
 *
 * @par EDM2 Reference
 * GreLockDevice (INCL_GRE_DEVMISC3, NGre 0x000040B5):
 * "GreLockDevice acquires exclusive access to the device for the
 * calling thread.  The lock is released by GreUnlockDevice.  Nested
 * locking by the same thread is permitted."
 *
 * @par Support
 * | Simulated | Hooked | Chained |
 * |-----------|--------|---------|
 * |    No     |  Must  |   Can   |
 *
 * @par Possible Errors
 * When an error is detected, the handling routine must call
 * WinSetErrorInfo to post the condition.  Error codes for conditions
 * that the handling routine is expected to check include:
 * - PMERR_DEV_FUNC_NOT_INSTALLED
 * - PMERR_INV_HDC
 *
 * @par Remarks
 * The function is mandatory for all presentation drivers.  It is
 * used by the engine when a sequence of driver calls must be
 * performed atomically, for example while a hardware cursor is being
 * moved.  A driver that serializes all entry points through a
 * single mutex may implement both GreLockDevice and
 * GreUnlockDevice as trivial TRUE returns.
 *
 * @note Installed in g_tblDriver slot 0xB5.  The public macro
 *       GreLockDevice(a) expands to Gre32Entry3, so the handler
 *       receives the GRE_STUB_2 stub shape (a1, a2, fnCode); a2 is
 *       the pmddim-inserted placeholder replaced with the instance
 *       pointer.
 */
GRE_STUB_2 (GreDrvLockDevice)

/*!
 * @brief Dispatch for GreUnlockDevice - release exclusive access to
 *        the device.
 *
 * @param [in] a1         Device context handle.
 * @param [in] a2         Reserved.  Not described by EDM2.
 * @param [in] fnCode     High-order WORD=flags; low-order
 *                        WORD=NGreUnlockDevice.
 *
 * @return BOOLEAN success indicator.
 * @retval TRUE   Lock released.
 * @retval FALSE  Error.
 *
 * @par EDM2 Reference
 * GreUnlockDevice (INCL_GRE_DEVMISC3, NGre 0x000040B6):
 * "GreUnlockDevice releases exclusive access to the device acquired
 * by GreLockDevice.  The number of GreUnlockDevice calls must match
 * the number of GreLockDevice calls."
 *
 * @par Support
 * | Simulated | Hooked | Chained |
 * |-----------|--------|---------|
 * |    No     |  Must  |   Can   |
 *
 * @par Possible Errors
 * When an error is detected, the handling routine must call
 * WinSetErrorInfo to post the condition.  Error codes for conditions
 * that the handling routine is expected to check include:
 * - PMERR_DEV_FUNC_NOT_INSTALLED
 *
 * @par Remarks
 * The function is mandatory for all presentation drivers and is the
 * counterpart of GreLockDevice.  The lock is reference-counted; each
 * GreLockDevice must be matched by exactly one GreUnlockDevice, and
 * the device is fully unlocked when the count reaches zero.
 *
 * @note Installed in g_tblDriver slot 0xB6.  The public macro
 *       GreUnlockDevice(a) expands to Gre32Entry3, so the handler
 *       receives the GRE_STUB_2 stub shape (a1, a2, fnCode); a2 is the
 *       pmddim-inserted placeholder replaced with the instance
 *       pointer.
 */
GRE_STUB_2 (GreDrvUnlockDevice)

/*!
 * @brief Dispatch for GreDeath - notify the driver that the device is
 *        about to go offline.
 *
 * @param [in] a1         Device context handle.
 * @param [in] a2         Reserved.  Not described by EDM2.
 * @param [in] fnCode     High-order WORD=flags; low-order
 *                        WORD=NGreDeath.
 *
 * @return BOOLEAN success indicator.
 * @retval TRUE   Device marked as dying.
 * @retval FALSE  Error.
 *
 * @par EDM2 Reference
 * GreDeath (INCL_GRE_DEVMISC3, NGre 0x000040B7):
 * "GreDeath informs the presentation driver that the device is
 * about to be removed from the system, for example because the
 * underlying hardware is being shut down or the user is logging
 * off.  The driver must release any hardware resources it holds and
 * must not issue further hardware access until GreResurrection is
 * called."
 *
 * @par Support
 * | Simulated | Hooked | Chained |
 * |-----------|--------|---------|
 * |    No     |  Must  |   Can   |
 *
 * @par Possible Errors
 * When an error is detected, the handling routine must call
 * WinSetErrorInfo to post the condition.  Error codes for conditions
 * that the handling routine is expected to check include:
 * - PMERR_DEV_FUNC_NOT_INSTALLED
 * - PMERR_INV_HDC
 *
 * @par Remarks
 * The function is mandatory for all presentation drivers.  It is the
 * first half of the device suspend/resume protocol; the second half
 * is GreResurrection.  A driver that receives GreDeath while it is
 * in the middle of a drawing operation must complete that operation
 * before marking itself offline.
 *
 * @note Installed in g_tblDriver slot 0xB7.  The public macro
 *       GreDeath(a) expands to Gre32Entry3, so the handler receives
 *       the GRE_STUB_2 stub shape (a1, a2, fnCode); a2 is the
 *       pmddim-inserted placeholder replaced with the instance
 *       pointer.
 */
GRE_STUB_2 (GreDrvDeath)

/*!
 * @brief Dispatch for GreResurrection - notify the driver that the
 *        device is available again.
 *
 * @param [in] a1         Device context handle.
 * @param [in] a2         Resume flags selecting which parts of the
 *                        device state are restored by the caller and
 *                        which must be re-established by the driver.
 * @param [in] a3         Pointer to a data block carrying the saved
 *                        device state, or NULL when the driver is
 *                        expected to reinitialize from its own
 *                        persistent state.
 * @param [in] a4         Reserved.  Not described by EDM2.
 * @param [in] fnCode     High-order WORD=flags; low-order
 *                        WORD=NGreResurrection.
 *
 * @return BOOLEAN success indicator.
 * @retval TRUE   Device resumed.
 * @retval FALSE  Error.
 *
 * @par EDM2 Reference
 * GreResurrection (INCL_GRE_DEVMISC3, NGre 0x000040B8):
 * "GreResurrection informs the presentation driver that the device
 * that was previously taken offline by GreDeath is available again.
 * The driver must restore its hardware state and must accept new
 * drawing calls.  The resume flags indicate which parts of the
 * device state the engine has already restored."
 *
 * @par Support
 * | Simulated | Hooked | Chained |
 * |-----------|--------|---------|
 * |    No     |  Must  |   Can   |
 *
 * @par Possible Errors
 * When an error is detected, the handling routine must call
 * WinSetErrorInfo to post the condition.  Error codes for conditions
 * that the handling routine is expected to check include:
 * - PMERR_DEV_FUNC_NOT_INSTALLED
 * - PMERR_INV_HDC
 *
 * @par Remarks
 * The function is mandatory for all presentation drivers and is the
 * second half of the device suspend/resume protocol started by
 * GreDeath.  A driver that failed to release its hardware resources
 * during GreDeath must release them here before reinitializing.  The
 * call is the first driver entry point invoked after the device
 * becomes available again; all subsequent drawing calls are handled
 * normally.
 *
 * @note Installed in g_tblDriver slot 0xB8.  The public macro
 *       GreResurrection(a,b,c) expands to Gre32Entry5, so the handler
 *       receives the GRE_STUB_5 stub shape (a1, a2, a3, a4, fnCode);
 *       a4 is the pmddim-inserted placeholder replaced with the
 *       instance pointer.
 */
GRE_STUB_5 (GreDrvResurrection)

/*!
 * @brief Dispatch for GreGetDCOrigin - retrieve the device context
 *        origin.
 *
 * @param [in]  a1        Device context handle.
 * @param [out] a2        Pointer to a POINTL that receives the DC
 *                        origin, in screen coordinates.
 * @param [in]  a3        Reserved.  Not described by EDM2.
 * @param [in]  fnCode    High-order WORD=flags; low-order
 *                        WORD=NGreGetDCOrigin.
 *
 * @return BOOLEAN success indicator.
 * @retval TRUE   Origin copied into a2.
 * @retval FALSE  Error.
 *
 * @par EDM2 Reference
 * GreGetDCOrigin (INCL_GRE_DEVMISC3, NGre 0x000040BA):
 * "GreGetDCOrigin returns the origin of the device context in screen
 * coordinates.  The DC origin is the screen position of the
 * device-space point (0,0)."
 *
 * @par Support
 * | Simulated | Hooked | Chained |
 * |-----------|--------|---------|
 * |    No     |  Must  |   Can   |
 *
 * @par Possible Errors
 * When an error is detected, the handling routine must call
 * WinSetErrorInfo to post the condition.  Error codes for conditions
 * that the handling routine is expected to check include:
 * - PMERR_DEV_FUNC_NOT_INSTALLED
 * - PMERR_INV_HDC
 *
 * @par Remarks
 * The function is mandatory for all presentation drivers and is the
 * counterpart of GreDeviceSetDCOrigin.  The value returned matches
 * the origin last stored by GreDeviceSetDCOrigin or, when none was
 * stored, the origin established by the most recent GreSetupDC.
 *
 * @note Installed in g_tblDriver slot 0xBA.  The public macro
 *       GreGetDCOrigin(a,b) expands to Gre32Entry4, so the handler
 *       receives the GRE_STUB_4 stub shape (a1, a2, a3, fnCode); a3
 *       is the pmddim-inserted placeholder replaced with the instance
 *       pointer.
 */
GRE_STUB_4 (GreDrvGetDCOrigin)

/*!
 * @brief Dispatch for GreGetLineOrigin - retrieve the current line
 *        origin of the device context.
 *
 * @param [in]  a1        Device context handle.
 * @param [out] a2        Pointer to a POINTL that receives the line
 *                        origin, in device coordinates.
 * @param [in]  a3        Reserved.  Not described by EDM2.
 * @param [in]  fnCode    High-order WORD=flags; low-order
 *                        WORD=NGreGetLineOrigin.
 *
 * @return LONG result.
 * @retval non-zero  Origin copied into a2.
 * @retval 0         Error.
 *
 * @par EDM2 Reference
 * GreGetLineOrigin (INCL_GRE_DEVMISC3, NGre 0x000040BC):
 * "GreGetLineOrigin returns the line origin used by the geometric
 * line rendering of the device context.  The line origin anchors
 * the dash pattern of geometric line styles."
 *
 * @par Support
 * | Simulated | Hooked | Chained |
 * |-----------|--------|---------|
 * |    No     |  Must  |   Can   |
 *
 * @par Possible Errors
 * When an error is detected, the handling routine must call
 * WinSetErrorInfo to post the condition.  Error codes for conditions
 * that the handling routine is expected to check include:
 * - PMERR_DEV_FUNC_NOT_INSTALLED
 * - PMERR_INV_HDC
 *
 * @par Remarks
 * The function is mandatory for all presentation drivers and is the
 * counterpart of GreSetLineOrigin.  The line origin is expressed in
 * device coordinates and is used together with the line style ratio
 * to determine where the dash pattern starts on each geometric line.
 *
 * @note Installed in g_tblDriver slot 0xBC.  The public macro
 *       GreGetLineOrigin(a,b) expands to Gre32Entry4, so the handler
 *       receives the GRE_STUB_4 stub shape (a1, a2, a3, fnCode); a3
 *       is the pmddim-inserted placeholder replaced with the instance
 *       pointer.
 */
GRE_STUB_4 (GreDrvGetLineOrigin)

/*!
 * @brief Dispatch for GreSetLineOrigin - set the line origin of the
 *        device context.
 *
 * @param [in] a1         Device context handle.
 * @param [in] a2         Pointer to a POINTL holding the new line
 *                        origin, in device coordinates.
 * @param [in] a3         Line origin mode (lStyle) selecting whether
 *                        the origin is fixed at a2 or moves with the
 *                        current position.
 * @param [in] a4         Reserved.  Not described by EDM2.
 * @param [in] fnCode     High-order WORD=flags; low-order
 *                        WORD=NGreSetLineOrigin.
 *
 * @return BOOLEAN success indicator.
 * @retval TRUE   Line origin accepted.
 * @retval FALSE  Error.
 *
 * @par EDM2 Reference
 * GreSetLineOrigin (INCL_GRE_DEVMISC3, NGre 0x000040BD):
 * "GreSetLineOrigin sets the line origin used by the geometric line
 * rendering of the device context.  The line origin anchors the dash
 * pattern of geometric line styles."
 *
 * @par Support
 * | Simulated | Hooked | Chained |
 * |-----------|--------|---------|
 * |    No     |  Must  |   Can   |
 *
 * @par Possible Errors
 * When an error is detected, the handling routine must call
 * WinSetErrorInfo to post the condition.  Error codes for conditions
 * that the handling routine is expected to check include:
 * - PMERR_BASE_ERROR
 * - PMERR_COORDINATE_OVERFLOW
 * - PMERR_DEV_FUNC_NOT_INSTALLED
 * - PMERR_HDC_BUSY
 * - PMERR_INV_COORD_SPACE
 *
 * @par Remarks
 * The function is mandatory for all presentation drivers.  It is
 * called by GpiSetLineOrigin to control where the dash pattern of
 * geometric lines begins.  When a3 selects a moving origin, the
 * pattern follows the current position; when a3 selects a fixed
 * origin, the pattern is anchored at a2 regardless of where the line
 * is drawn.
 *
 * @note Installed in g_tblDriver slot 0xBD.  The public macro
 *       GreSetLineOrigin(a,b,c) expands to Gre32Entry5, so the
 *       handler receives the GRE_STUB_5 stub shape (a1, a2, a3, a4,
 *       fnCode); a4 is the pmddim-inserted placeholder replaced with
 *       the instance pointer.
 */
GRE_STUB_5 (GreDrvSetLineOrigin)

/*!
 * @brief Dispatch for GreGetStyleRatio - retrieve the geometric line
 *        style ratio.
 *
 * @param [in]  a1        Device context handle.
 * @param [out] a2        Pointer to a buffer that receives the style
 *                        ratio (two FIXED values: dash length and gap
 *                        length relative to the line width).
 * @param [in]  a3        Reserved.  Not described by EDM2.
 * @param [in]  fnCode    High-order WORD=flags; low-order
 *                        WORD=NGreGetStyleRatio.
 *
 * @return BOOLEAN success indicator.
 * @retval TRUE   Ratio copied into a2.
 * @retval FALSE  Error.
 *
 * @par EDM2 Reference
 * GreGetStyleRatio (INCL_GRE_DEVMISC2, NGre 0x000040BE):
 * "GreGetStyleRatio returns the geometric line style ratio currently
 * in effect for the device context.  The ratio determines the
 * lengths of the dash and gap segments of geometric line styles as
 * multiples of the line width."
 *
 * @par Support
 * | Simulated | Hooked | Chained |
 * |-----------|--------|---------|
 * |    No     |  Must  |   Can   |
 *
 * @par Possible Errors
 * When an error is detected, the handling routine must call
 * WinSetErrorInfo to post the condition.  Error codes for conditions
 * that the handling routine is expected to check include:
 * - PMERR_DEV_FUNC_NOT_INSTALLED
 * - PMERR_INV_HDC
 *
 * @par Remarks
 * The function is mandatory for all presentation drivers and is the
 * counterpart of GreSetStyleRatio.  The value returned matches the
 * one last stored by GreSetStyleRatio or, when none was stored, the
 * default ratio established by the driver at device open.
 *
 * @note Installed in g_tblDriver slot 0xBE.  The public macro
 *       GreGetStyleRatio(a,b) expands to Gre32Entry4, so the handler
 *       receives the GRE_STUB_4 stub shape (a1, a2, a3, fnCode); a3
 *       is the pmddim-inserted placeholder replaced with the instance
 *       pointer.
 */
GRE_STUB_4 (GreDrvGetStyleRatio)

/*!
 * @brief Dispatch for GreQueryColorData - query the logical color
 *        table of the device context.
 *
 * @param [in]  a1        Device context handle.
 * @param [in]  a2        Index of the first color table entry to
 *                        return.
 * @param [out] a3        Pointer to an array of LONG values that
 *                        receives the color table entries, or NULL to
 *                        query only the number of entries.
 * @param [in]  a4        Reserved.  Not described by EDM2.
 * @param [in]  fnCode    High-order WORD=flags; low-order
 *                        WORD=NGreQueryColorData.
 *
 * @return BOOLEAN success indicator.
 * @retval TRUE   Color data returned.
 * @retval FALSE  Error.
 *
 * @par EDM2 Reference
 * GreQueryColorData (INCL_GRE_COLORTABLE, NGre 0x000060C3):
 * "GreQueryColorData returns entries from the logical color table of
 * the device context.  The function is used by GpiQueryLogColorTable
 * to expose the current color mapping to the application."
 *
 * @par Support
 * | Simulated | Hooked | Chained |
 * |-----------|--------|---------|
 * |    No     |  Must  |   Can   |
 *
 * @par Possible Errors
 * When an error is detected, the handling routine must call
 * WinSetErrorInfo to post the condition.  Error codes for conditions
 * that the handling routine is expected to check include:
 * - PMERR_INV_IN_AREA
 * - PMERR_INV_IN_PATH
 * - PMERR_DEV_FUNC_NOT_INSTALLED
 * - PMERR_INV_HDC
 * - PMERR_COL_TABLE_NOT_REALIZED
 *
 * @par Remarks
 * The function is mandatory for all presentation drivers.  Entries
 * are returned in the format currently selected by the logical
 * color table, which may be indexed or direct RGB depending on the
 * table format established by GreCreateLogColorTable.  A NULL a3
 * causes the function to report only the number of entries that
 * would be returned.
 *
 * @note Installed in g_tblDriver slot 0xC3.  The public macro
 *       GreQueryColorData(a,b,c) expands to Gre32Entry5, so the
 *       handler receives the GRE_STUB_5 stub shape (a1, a2, a3, a4,
 *       fnCode); a4 is the pmddim-inserted placeholder replaced with
 *       the instance pointer.
 */
GRE_STUB_5 (GreDrvQueryColorData)

/*!
 * @brief Dispatch for GreQueryLogColorTable - query entries from the
 *        logical color table.
 *
 * @param [in]  a1        Device context handle.
 * @param [in]  a2        Option flags (lOptions) selecting the
 *                        interpretation of the returned entries.
 * @param [in]  a3        Index of the first color table entry to
 *                        return.
 * @param [in]  a4        Number of entries to return.
 * @param [out] a5        Pointer to an array of LONG values that
 *                        receives the color table entries, or NULL to
 *                        query only the number of matching entries.
 * @param [in]  a6        Reserved.  Not described by EDM2.
 * @param [in]  fnCode    High-order WORD=flags; low-order
 *                        WORD=NGreQueryLogColorTable.
 *
 * @return LONG result.
 * @retval >=0  Number of entries returned (or required).
 * @retval <0   Error.
 *
 * @par EDM2 Reference
 * GreQueryLogColorTable (INCL_GRE_COLORTABLE, NGre 0x000060C4):
 * "GreQueryLogColorTable returns entries from the logical color
 * table of the device context.  The function is called by
 * GpiQueryLogColorTable and reports the entries in the format
 * selected by lOptions."
 *
 * @par Support
 * | Simulated | Hooked | Chained |
 * |-----------|--------|---------|
 * |    No     |  Must  |   Can   |
 *
 * @par Possible Errors
 * When an error is detected, the handling routine must call
 * WinSetErrorInfo to post the condition.  Error codes for conditions
 * that the handling routine is expected to check include:
 * - PMERR_DEV_FUNC_NOT_INSTALLED
 * - PMERR_INV_COLOR_OPTIONS
 * - PMERR_INV_COLOR_START_INDEX
 * - PMERR_INV_HDC
 * - PMERR_INV_LENGTH_OR_COUNT
 *
 * @par Remarks
 * The function is mandatory for all presentation drivers.  The
 * returned entries may be indexed colors, RGB colors or palette
 * indexes according to the value of a2; the caller must know which
 * format it asked for.  A NULL a5 causes the function to return
 * only the number of entries that match the selection, which is the
 * standard two-call idiom.
 *
 * @note Installed in g_tblDriver slot 0xC4.  The public macro
 *       GreQueryLogColorTable(a,b,c,d,e) expands to Gre32Entry7, so
 *       the handler receives the GRE_STUB_7 stub shape (a1, a2, a3,
 *       a4, a5, a6, fnCode); a6 is the pmddim-inserted placeholder
 *       replaced with the instance pointer.
 */
GRE_STUB_7 (GreDrvQueryLogColorTable)

/*!
 * @brief Dispatch for GreCreateLogColorTable - create a logical color
 *        table in the device context.
 *
 * @param [in] a1         Device context handle.
 * @param [in] a2         Color table format (lFormat) selecting the
 *                        interpretation of the entries in a6.
 * @param [in] a3         Option flags (lOptions) selecting whether the
 *                        existing table is replaced or merged.
 * @param [in] a4         Index of the first entry to be written.
 * @param [in] a5         Number of entries to write.
 * @param [in] a6         Pointer to an array of LONG values holding the
 *                        new entries, in the format selected by a2.
 * @param [in] a7         Reserved.  Not described by EDM2.
 * @param [in] fnCode     High-order WORD=flags; low-order
 *                        WORD=NGreCreateLogColorTable.
 *
 * @return BOOLEAN success indicator.
 * @retval TRUE   Logical color table updated.
 * @retval FALSE  Error.
 *
 * @par EDM2 Reference
 * GreCreateLogColorTable (INCL_GRE_COLORTABLE, NGre 0x000060C5):
 * "GreCreateLogColorTable creates or replaces entries in the logical
 * color table of the device context.  The entries are supplied in
 * the format selected by lFormat, and the option flags select whether
 * the existing table is replaced as a whole or partially updated."
 *
 * @par Support
 * | Simulated | Hooked | Chained |
 * |-----------|--------|---------|
 * |    No     |  Must  |   Can   |
 *
 * @par Possible Errors
 * When an error is detected, the handling routine must call
 * WinSetErrorInfo to post the condition.  Error codes for conditions
 * that the handling routine is expected to check include:
 * - PMERR_DEV_FUNC_NOT_INSTALLED
 * - PMERR_INV_COLOR_OPTIONS
 * - PMERR_INV_COLOR_START_INDEX
 * - PMERR_INV_LENGTH_OR_COUNT
 *
 * @par Remarks
 * The function is mandatory for all presentation drivers.  It is
 * called by GpiCreateLogColorTable and is paired with
 * GreQueryLogColorTable.  The table format selected by a2 determines
 * whether the entries in a6 are indexed colors, direct RGB values or
 * palette indexes; the caller must supply them in the matching
 * format.  After the table is created it must be realized through
 * GreRealizeColorTable before the new mapping takes effect on the
 * physical device.
 *
 * @note Installed in g_tblDriver slot 0xC5.  The public macro
 *       GreCreateLogColorTable(a,b,c,d,e,f) expands to Gre32Entry8,
 *       so the handler receives the GRE_STUB_8 stub shape (a1, a2,
 *       a3, a4, a5, a6, a7, fnCode); a7 is the pmddim-inserted
 *       placeholder replaced with the instance pointer.
 */
GRE_STUB_8 (GreDrvCreateLogColorTable)

/*!
 * @brief Dispatch for GreRealizeColorTable - realize the logical color
 *        table on the device.
 *
 * @param [in] a1         Device context handle.
 * @param [in] a2         Reserved.  Not described by EDM2.
 * @param [in] fnCode     High-order WORD=flags; low-order
 *                        WORD=NGreRealizeColorTable.
 *
 * @return BOOLEAN success indicator.
 * @retval TRUE   Table realized.
 * @retval FALSE  Error.
 *
 * @par EDM2 Reference
 * GreRealizeColorTable (INCL_GRE_COLORTABLE, NGre 0x000060C6):
 * "GreRealizeColorTable realizes the logical color table of the
 * device context on the physical device.  The realized table
 * determines how subsequent color values are mapped to the device
 * palette."
 *
 * @par Support
 * | Simulated | Hooked | Chained |
 * |-----------|--------|---------|
 * |    No     |  Must  |   Can   |
 *
 * @par Possible Errors
 * When an error is detected, the handling routine must call
 * WinSetErrorInfo to post the condition.  Error codes for conditions
 * that the handling routine is expected to check include:
 * - PMERR_COL_TABLE_NOT_REALIZABLE
 * - PMERR_DEV_FUNC_NOT_INSTALLED
 * - PMERR_INV_HDC
 * - PMERR_INV_IN_AREA
 * - PMERR_INV_IN_PATH
 * - PMERR_REALIZE_NOT_SUPPORTED
 *
 * @par Remarks
 * The function is mandatory for all presentation drivers.  It is
 * called by GpiRealizeColorTable and is paired with
 * GreUnrealizeColorTable.  A driver that cannot realize the table,
 * for example because the hardware palette is already fully used by
 * other applications, must post PMERR_COL_TABLE_NOT_REALIZABLE and
 * leave the previous mapping in place.  Realization may be deferred
 * by the driver until the next drawing call; in that case the call
 * returns TRUE and the actual palette update happens later.
 *
 * @note Installed in g_tblDriver slot 0xC6.  The public macro
 *       GreRealizeColorTable(a) expands to Gre32Entry3, so the handler
 *       receives the GRE_STUB_2 stub shape (a1, a2, fnCode); a2 is the
 *       pmddim-inserted placeholder replaced with the instance
 *       pointer.
 */
GRE_STUB_2 (GreDrvRealizeColorTable)

/*!
 * @brief Dispatch for GreUnrealizeColorTable - unrealize the logical
 *        color table on the device.
 *
 * @param [in] a1         Device context handle.
 * @param [in] a2         Reserved.  Not described by EDM2.
 * @param [in] fnCode     High-order WORD=flags; low-order
 *                        WORD=NGreUnrealizeColorTable.
 *
 * @return BOOLEAN success indicator.
 * @retval TRUE   Table unrealized.
 * @retval FALSE  Error.
 *
 * @par EDM2 Reference
 * GreUnrealizeColorTable (INCL_GRE_COLORTABLE, NGre 0x000060C7):
 * "GreUnrealizeColorTable releases the physical palette resources
 * that were allocated by a previous GreRealizeColorTable call.  The
 * logical color table itself is preserved and may be realized again
 * later."
 *
 * @par Support
 * | Simulated | Hooked | Chained |
 * |-----------|--------|---------|
 * |    No     |  Must  |   Can   |
 *
 * @par Possible Errors
 * When an error is detected, the handling routine must call
 * WinSetErrorInfo to post the condition.  Error codes for conditions
 * that the handling routine is expected to check include:
 * - PMERR_COL_TABLE_NOT_REALIZED
 * - PMERR_DEV_FUNC_NOT_INSTALLED
 * - PMERR_INV_HDC
 * - PMERR_INV_IN_AREA
 *
 * @par Remarks
 * The function is mandatory for all presentation drivers and is the
 * counterpart of GreRealizeColorTable.  It is called by
 * GpiUnrealizeColorTable when the application no longer needs the
 * custom mapping.  After the call the physical palette returns to
 * the default system mapping; any drawing that relied on the
 * previously realized entries sees the default colors until the
 * table is realized again.
 *
 * @note Installed in g_tblDriver slot 0xC7.  The public macro
 *       GreUnrealizeColorTable(a) expands to Gre32Entry3, so the
 *       handler receives the GRE_STUB_2 stub shape (a1, a2, fnCode);
 *       a2 is the pmddim-inserted placeholder replaced with the
 *       instance pointer.
 */
GRE_STUB_2 (GreDrvUnrealizeColorTable)

/*!
 * @brief Dispatch for GreQueryRealColors - query the realized color
 *        values of the device context.
 *
 * @param [in]  a1        Device context handle.
 * @param [in]  a2        Option flags (lOptions) selecting the
 *                        interpretation of the returned entries.
 * @param [in]  a3        Index of the first color table entry to
 *                        return.
 * @param [in]  a4        Number of entries to return.
 * @param [out] a5        Pointer to an array of LONG values that
 *                        receives the realized color values, or NULL
 *                        to query only the number of matching
 *                        entries.
 * @param [in]  a6        Reserved.  Not described by EDM2.
 * @param [in]  fnCode    High-order WORD=flags; low-order
 *                        WORD=NGreQueryRealColors.
 *
 * @return LONG result.
 * @retval >=0  Number of entries returned (or required).
 * @retval <0   Error.
 *
 * @par EDM2 Reference
 * GreQueryRealColors (INCL_GRE_COLORTABLE, NGre 0x000040C8):
 * "GreQueryRealColors returns the colors actually in use on the
 * device for a range of logical color table indexes.  The function
 * is called by GpiQueryRealColors and differs from
 * GreQueryLogColorTable in that it reports what the device is really
 * displaying, not what the logical table requests."
 *
 * @par Support
 * | Simulated | Hooked | Chained |
 * |-----------|--------|---------|
 * |    No     |  Must  |   Can   |
 *
 * @par Possible Errors
 * When an error is detected, the handling routine must call
 * WinSetErrorInfo to post the condition.  Error codes for conditions
 * that the handling routine is expected to check include:
 * - PMERR_INV_IN_AREA
 * - PMERR_INV_IN_PATH
 * - PMERR_DEV_FUNC_NOT_INSTALLED
 * - PMERR_INV_HDC
 * - PMERR_COL_TABLE_NOT_REALIZED
 *
 * @par Remarks
 * The function is mandatory for all presentation drivers.  Because
 * the logical table may request more colors than the hardware can
 * provide, the realized values may differ from the requested ones.
 * A NULL a5 causes the function to return only the number of entries
 * that would be returned, which is the standard two-call idiom.
 *
 * @note Installed in g_tblDriver slot 0xC8.  The public macro
 *       GreQueryRealColors(a,b,c,d,e) expands to Gre32Entry7, so the
 *       handler receives the GRE_STUB_7 stub shape (a1, a2, a3, a4,
 *       a5, a6, fnCode); a6 is the pmddim-inserted placeholder
 *       replaced with the instance pointer.
 */
GRE_STUB_7 (GreDrvQueryRealColors)

/*!
 * @brief Dispatch for GreQueryNearestColor - find the realized color
 *        nearest to a requested color.
 *
 * @param [in] a1         Device context handle.
 * @param [in] a2         Option flags (lOptions) selecting whether the
 *                        search is restricted to realized entries or
 *                        may use the device's full color space.
 * @param [in] a3         Requested color, expressed as a COLOR value
 *                        in the current color format.
 * @param [in] a4         Reserved.  Not described by EDM2.
 * @param [in] fnCode     High-order WORD=flags; low-order
 *                        WORD=NGreQueryNearestColor.
 *
 * @return LONG realized color value nearest to a3.
 * @retval >=0  Nearest realized color, in the same format as a3.
 * @retval <0   Error.
 *
 * @par EDM2 Reference
 * GreQueryNearestColor (INCL_GRE_COLORTABLE, NGre 0x000040C9):
 * "GreQueryNearestColor returns the realized color value that most
 * closely matches the requested color.  The function is used by
 * GpiQueryNearestColor when the application needs to know which
 * displayed color will be used to approximate a given RGB request."
 *
 * @par Support
 * | Simulated | Hooked | Chained |
 * |-----------|--------|---------|
 * |    No     |  Must  |   Can   |
 *
 * @par Possible Errors
 * When an error is detected, the handling routine must call
 * WinSetErrorInfo to post the condition.  Error codes for conditions
 * that the handling routine is expected to check include:
 * - PMERR_DEV_FUNC_NOT_INSTALLED
 * - PMERR_INV_COLOR_OPTIONS
 * - PMERR_INV_HDC
 * - PMERR_INV_RGBCOLOR
 *
 * @par Remarks
 * The function is mandatory for all presentation drivers.  The
 * distance metric used to select the nearest color is
 * implementation-defined; drivers normally use a squared Euclidean
 * distance in RGB space.  A driver whose hardware has no palette
 * restrictions may return a3 unchanged.
 *
 * @note Installed in g_tblDriver slot 0xC9.  The public macro
 *       GreQueryNearestColor(a,b,c) expands to Gre32Entry5, so the
 *       handler receives the GRE_STUB_5 stub shape (a1, a2, a3, a4,
 *       fnCode); a4 is the pmddim-inserted placeholder replaced with
 *       the instance pointer.
 */
GRE_STUB_5 (GreDrvQueryNearestColor)

/*!
 * @brief Dispatch for GreQueryColorIndex - map a color value to an
 *        index in the realized palette.
 *
 * @param [in] a1         Device context handle.
 * @param [in] a2         Option flags (lOptions) selecting the
 *                        interpretation of a3.
 * @param [in] a3         Color value to be mapped, in the format
 *                        selected by a2.
 * @param [in] a4         Reserved.  Not described by EDM2.
 * @param [in] fnCode     High-order WORD=flags; low-order
 *                        WORD=NGreQueryColorIndex.
 *
 * @return LONG palette index.
 * @retval >=0  Palette index that displays the requested color.
 * @retval <0   Error.
 *
 * @par EDM2 Reference
 * GreQueryColorIndex (INCL_GRE_COLORTABLE, NGre 0x000060CA):
 * "GreQueryColorIndex returns the index into the realized device
 * palette at which the requested color is displayed.  The function
 * is used by GpiQueryColorIndex and by the application when it needs
 * to know which entry the driver actually uses."
 *
 * @par Support
 * | Simulated | Hooked | Chained |
 * |-----------|--------|---------|
 * |    No     |  Must  |   Can   |
 *
 * @par Possible Errors
 * When an error is detected, the handling routine must call
 * WinSetErrorInfo to post the condition.  Error codes for conditions
 * that the handling routine is expected to check include:
 * - PMERR_DEV_FUNC_NOT_INSTALLED
 * - PMERR_INV_COLOR_OPTIONS
 * - PMERR_INV_HDC
 * - PMERR_INV_RGBCOLOR
 *
 * @par Remarks
 * The function is mandatory for all presentation drivers.  The
 * mapping may be many-to-one: if the same color appears at several
 * palette entries, the driver returns the one it uses for display.
 * A driver whose device has no palette (for example a 24-bit direct
 * color adapter) may return the index component of a3 unchanged or
 * 0, at the driver's discretion; the application cannot rely on any
 * specific behavior in that case.
 *
 * @note Installed in g_tblDriver slot 0xCA.  The public macro
 *       GreQueryColorIndex(a,b,c) expands to Gre32Entry5, so the
 *       handler receives the GRE_STUB_5 stub shape (a1, a2, a3, a4,
 *       fnCode); a4 is the pmddim-inserted placeholder replaced with
 *       the instance pointer.
 */
GRE_STUB_5 (GreDrvQueryColorIndex)

/*!
 * @brief Dispatch for GreQueryRGBColor - convert an index or palette
 *        entry into an RGB color value.
 *
 * @param [in] a1         Device context handle.
 * @param [in] a2         Option flags (lOptions) selecting the
 *                        interpretation of a3.
 * @param [in] a3         Index or palette entry to be converted, in
 *                        the format selected by a2.
 * @param [in] a4         Reserved.  Not described by EDM2.
 * @param [in] fnCode     High-order WORD=flags; low-order
 *                        WORD=NGreQueryRGBColor.
 *
 * @return LONG RGB color value.
 * @retval >=0  RGB value corresponding to a3.
 * @retval <0   Error.
 *
 * @par EDM2 Reference
 * GreQueryRGBColor (INCL_GRE_COLORTABLE, NGre 0x000060CB):
 * "GreQueryRGBColor returns the RGB value associated with a given
 * index or palette entry.  The function is called by
 * GpiQueryRGBColor and is the inverse of GreQueryColorIndex."
 *
 * @par Support
 * | Simulated | Hooked | Chained |
 * |-----------|--------|---------|
 * |    No     |  Must  |   Can   |
 *
 * @par Possible Errors
 * When an error is detected, the handling routine must call
 * WinSetErrorInfo to post the condition.  Error codes for conditions
 * that the handling routine is expected to check include:
 * - PMERR_DEV_FUNC_NOT_INSTALLED
 * - PMERR_INV_COLOR_DATA
 * - PMERR_INV_COLOR_INDEX
 * - PMERR_INV_COLOR_OPTIONS
 * - PMERR_INV_HDC
 *
 * @par Remarks
 * The function is mandatory for all presentation drivers.  The
 * returned value is the 0x00BBGGRR RGB triple that the device will
 * display for the requested index, regardless of whether the
 * underlying hardware implements the color by palette entry or by
 * direct value.  A driver whose device has no palette may return a3
 * unchanged when a2 selects direct RGB interpretation.
 *
 * @note Installed in g_tblDriver slot 0xCB.  The public macro
 *       GreQueryRGBColor(a,b,c) expands to Gre32Entry5, so the
 *       handler receives the GRE_STUB_5 stub shape (a1, a2, a3, a4,
 *       fnCode); a4 is the pmddim-inserted placeholder replaced with
 *       the instance pointer.
 */
GRE_STUB_5 (GreDrvQueryRGBColor)

/*!
 * @brief Dispatch for GreQueryDevFntMetrics - query metrics of device
 *        fonts without realizing them.
 *
 * @param [in] a1         Device context handle.
 * @param [in] a2         Font identifier (lCode) selecting the device
 *                        font whose metrics are requested.
 * @param [in] a3         Reserved selector, or zero when a2 fully
 *                        identifies the font.
 * @param [in] a4         Reserved.  Not described by EDM2.
 * @param [in] fnCode     High-order WORD=flags; low-order
 *                        WORD=NGreQueryDevFntMetrics.
 *
 * @return ULONG result.
 * @retval non-zero  Metrics available for a2.
 * @retval 0         No metrics available for a2.
 *
 * @par EDM2 Reference
 * GreQueryDevFntMetrics (INCL_GRE_DEVICE, NGre 0x000060CC):
 * "GreQueryDevFntMetrics returns the metrics of a device font
 * without requiring the font to be realized in the device context.
 * The function is used by the engine during font matching and by
 * GpiQueryFonts when the caller supplies a pre-resolved font
 * identifier."
 *
 * @par Support
 * | Simulated | Hooked | Chained |
 * |-----------|--------|---------|
 * |    No     |   Can  |   Can   |
 *
 * @par Possible Errors
 * When an error is detected, the handling routine must call
 * WinSetErrorInfo to post the condition.  Error codes for conditions
 * that the handling routine is expected to check include:
 * - PMERR_BASE_ERROR
 * - PMERR_INSUFFICIENT_MEMORY
 * - PMERR_INV_FONT_FILE_DATA
 *
 * @par Remarks
 * Unlike GreDeviceQueryFontAttributes, this function does not
 * require a previously realized font: the driver resolves the font
 * identifier against its internal font table and returns the metrics
 * from that table.  A driver that cannot resolve a2 without
 * realizing it must return 0; the engine then falls back to the
 * realize-and-query path.
 *
 * @note Installed in g_tblDriver slot 0xCC.  The public macro
 *       GreQueryDevFntMetrics(a,b,c) expands to Gre32Entry5, so the
 *       handler receives the GRE_STUB_5 stub shape (a1, a2, a3, a4,
 *       fnCode); a4 is the pmddim-inserted placeholder replaced with
 *       the instance pointer.
 */
GRE_STUB_5 (GreDrvQueryDevFntMetrics)

/*!
 * @brief Dispatch for GreDeviceEnableYInversion - enable or disable
 *        Y-axis inversion for the device.
 *
 * @param [in] a1         Device context handle.
 * @param [in] a2         Option value (LONG): non-zero enables
 *                        Y-inversion, zero disables it.
 * @param [in] a3         Reserved.  Not described by EDM2.
 * @param [in] fnCode     High-order WORD=flags; low-order
 *                        WORD=NGreDeviceEnableYInversion.
 *
 * @return ULONG result.
 * @retval non-zero  Setting accepted.
 * @retval 0         Error.
 *
 * @par EDM2 Reference
 * GreDeviceEnableYInversion (INCL_GRE_PAX, NGre 0x000040CD):
 * "GreDeviceEnableYInversion selects whether the device addresses
 * its pels with the Y axis growing downward (native video
 * orientation) or upward (GPI world orientation).  When Y-inversion
 * is enabled, the driver flips coordinates before writing to the
 * device."
 *
 * @par Support
 * | Simulated | Hooked | Chained |
 * |-----------|--------|---------|
 * |    No     |   Can  |   Can   |
 *
 * @par Possible Errors
 * When an error is detected, the handling routine must call
 * WinSetErrorInfo to post the condition.  Error codes for conditions
 * that the handling routine is expected to check include:
 * - PMERR_DEV_FUNC_NOT_INSTALLED
 * - PMERR_INV_HDC
 *
 * @par Remarks
 * The function is part of the PAX (presentation architecture
 * extensions) set and is used by memory DCs that back a bitmap whose
 * row order differs from the GPI convention.  A driver that does not
 * support Y-inversion may return 0; the engine then performs the
 * inversion itself before calling the driver.  The setting is
 * per-DC and persists until the DC is closed.
 *
 * @note Installed in g_tblDriver slot 0xCD.  The public macro
 *       GreDeviceEnableYInversion(a,b) expands to Gre32Entry4, so
 *       the handler receives the GRE_STUB_4 stub shape (a1, a2, a3,
 *       fnCode); a3 is the pmddim-inserted placeholder replaced with
 *       the instance pointer.
 */
GRE_STUB_4 (GreDrvDeviceEnableYInversion)

/*!
 * @brief Dispatch for GreQueryDeviceBitmaps - enumerate the bitmap
 *        formats supported by the device.
 *
 * @param [in]  a1        Device context handle.
 * @param [out] a2        Pointer to an array of BITMAPFORMAT
 *                        structures that receives the supported
 *                        formats, or NULL to query only the number of
 *                        formats.
 * @param [in]  a3        Number of BITMAPFORMAT elements available at
 *                        a2, or 0 when a2 is NULL.
 * @param [in]  a4        Reserved.  Not described by EDM2.
 * @param [in]  fnCode    High-order WORD=flags; low-order
 *                        WORD=NGreQueryDeviceBitmaps.
 *
 * @return BOOLEAN success indicator.
 * @retval TRUE   Query accepted.
 * @retval FALSE  Error.
 *
 * @par EDM2 Reference
 * GreQueryDeviceBitmaps (INCL_GRE_DEVICE, NGre 0x000040D0):
 * "GreQueryDeviceBitmaps returns the list of bitmap formats
 * supported by the device.  The caller passes a buffer and a count;
 * when the buffer is NULL the function returns the number of formats
 * available."
 *
 * @par Support
 * | Simulated | Hooked | Chained |
 * |-----------|--------|---------|
 * |    No     |  Must  |   Can   |
 *
 * @par Possible Errors
 * When an error is detected, the handling routine must call
 * WinSetErrorInfo to post the condition.  Error codes for conditions
 * that the handling routine is expected to check include:
 * - PMERR_DEV_FUNC_NOT_INSTALLED
 * - PMERR_INV_LENGTH_OR_COUNT
 *
 * @par Remarks
 * The function is mandatory for all presentation drivers.  It is
 * called by GpiQueryDeviceBitmaps and by the engine when it needs to
 * decide which bitmap format to use for a memory DC.  The returned
 * list is ordered so that the driver's preferred format comes first.
 *
 * @note Installed in g_tblDriver slot 0xD0.  The public macro
 *       GreQueryDeviceBitmaps(a,b,c) expands to Gre32Entry5, so the
 *       handler receives the GRE_STUB_5 stub shape (a1, a2, a3, a4,
 *       fnCode); a4 is the pmddim-inserted placeholder replaced with
 *       the instance pointer.
 */
GRE_STUB_5 (GreDrvQueryDeviceBitmaps)

/*!
 * @brief Dispatch for GreEscape - pass a driver-specific escape
 *        request through to the presentation driver.
 *
 * @param [in]  a1        Device context handle.
 * @param [in]  a2        Escape code (lEscape) selecting the
 *                        driver-specific operation.
 * @param [in]  a3        Number of bytes in the input buffer a4.
 * @param [in]  a4        Pointer to the input data, or NULL when
 *                        a3 is 0.
 * @param [out] a5        Pointer to a LONG that receives the number
 *                        of bytes written into a6, or NULL when no
 *                        output is expected.
 * @param [out] a6        Pointer to the output buffer, or NULL when
 *                        no output is expected.
 * @param [in]  a7        Reserved.  Not described by EDM2.
 * @param [in]  fnCode    High-order WORD=flags; low-order
 *                        WORD=NGreEscape.
 *
 * @return LONG result.
 * @retval >=0  Escape-specific result code.
 * @retval <0   Error.
 *
 * @par EDM2 Reference
 * GreEscape (INCL_GRE_DEVICE, NGre 0x000040D2):
 * "GreEscape passes a driver-specific escape request from the
 * application through to the presentation driver.  The interpretation
 * of the escape code and of the input and output buffers is defined
 * by the driver."
 *
 * @par Support
 * | Simulated | Hooked | Chained |
 * |-----------|--------|---------|
 * |    No     |   Can  |   Can   |
 *
 * @par Possible Errors
 * When an error is detected, the handling routine must call
 * WinSetErrorInfo to post the condition.  Error codes for conditions
 * that the handling routine is expected to check include:
 * - PMERR_DEV_FUNC_NOT_INSTALLED
 * - PMERR_INV_LENGTH_OR_COUNT
 *
 * @par Remarks
 * GreEscape is the generic mechanism by which GpiEscape reaches the
 * driver.  A driver that does not recognize an escape code must post
 * PMERR_DEV_FUNC_NOT_INSTALLED and return a negative value; the
 * engine then reports the error to the application.  The engine
 * itself does not interpret the buffers; they are passed verbatim to
 * the driver.
 *
 * @note Installed in g_tblDriver slot 0xD2.  The public macro
 *       GreEscape(a,b,c,d,e,f) expands to Gre32Entry8, so the handler
 *       receives the GRE_STUB_8 stub shape (a1, a2, a3, a4, a5, a6,
 *       a7, fnCode); a7 is the pmddim-inserted placeholder replaced
 *       with the instance pointer.
 */
GRE_STUB_8 (GreDrvEscape)

/*!
 * @brief Dispatch for GreQueryHardcopyCaps - query the hardcopy
 *        capabilities of the device.
 *
 * @param [in]  a1        Device context handle.
 * @param [in]  a2        Starting capability index (lStart).
 * @param [in]  a3        Number of capability entries to return.
 * @param [out] a4        Pointer to an array of HCINFO structures
 *                        that receives the capability data, or NULL
 *                        to query only the required size.
 * @param [in]  a5        Reserved.  Not described by EDM2.
 * @param [in]  fnCode    High-order WORD=flags; low-order
 *                        WORD=NGreQueryHardcopyCaps.
 *
 * @return LONG result.
 * @retval >=0  Number of HCINFO entries returned (or required).
 * @retval DQHC_ERROR  Error.
 *
 * @par EDM2 Reference
 * GreQueryHardcopyCaps (INCL_GRE_DEVICE, NGre 0x000040D3):
 * "GreQueryHardcopyCaps returns the hardcopy capabilities of the
 * device.  The function is used by DevQueryCaps and by the spooler
 * when it prepares a job for a printer.  Drivers that do not support
 * hardcopy return DQHC_ERROR."
 *
 * @par Support
 * | Simulated | Hooked | Chained |
 * |-----------|--------|---------|
 * |    No     |   Can  |   Can   |
 *
 * @par Possible Errors
 * When an error is detected, the handling routine must call
 * WinSetErrorInfo to post the condition.  Error codes for conditions
 * that the handling routine is expected to check include:
 * - PMERR_INV_LENGTH_OR_COUNT
 *
 * @par Remarks
 * The HCINFO entries describe the paper sizes, orientations and
 * trays the device supports; the application uses them to populate
 * the printer dialog.  A display driver whose device is not a
 * hardcopy device returns DQHC_ERROR.  The two-call idiom (a4 NULL
 * first to learn the count, then a4 non-NULL to fetch) is standard.
 *
 * @note Installed in g_tblDriver slot 0xD3.  The public macro
 *       GreQueryHardcopyCaps(a,b,c,d) expands to Gre32Entry6, so the
 *       handler receives the GRE_STUB_6 stub shape (a1, a2, a3, a4,
 *       a5, fnCode); a5 is the pmddim-inserted placeholder replaced
 *       with the instance pointer.
 */
GRE_STUB_6 (GreDrvQueryHardcopyCaps)

/*!
 * @brief Dispatch for GreQueryDevResource2 - retrieve a resource
 *        handle owned by the presentation driver.
 *
 * @param [in] a1         Device context handle.
 * @param [in] a2         Resource type (lType) identifying which class
 *                        of resource is requested.
 * @param [in] a3         Resource index (lIndex) selecting an element
 *                        within the class selected by a2.
 * @param [in] a4         Reserved.  Not described by EDM2.
 * @param [in] fnCode     High-order WORD=flags; low-order
 *                        WORD=NGreQueryDevResource2.
 *
 * @return Pointer to the requested resource, or NULL when the
 *         resource is not available.
 * @retval non-NULL  Address of the driver-owned resource.
 * @retval NULL      Resource not available or error.
 *
 * @par EDM2 Reference
 * GreQueryDevResource2 (INCL_GRE_DEVICE, NGre 0x000040D4):
 * "GreQueryDevResource2 returns a pointer to a device resource
 * identified by the resource type and index.  The function replaces
 * GreQueryDevResource where the original name collided with the
 * newer resource API; the two functions differ only in name."
 *
 * @par Support
 * | Simulated | Hooked | Chained |
 * |-----------|--------|---------|
 * |    No     |   Can  |   Can   |
 *
 * @par Possible Errors
 * When an error is detected, the handling routine must call
 * WinSetErrorInfo to post the condition.  Error codes for conditions
 * that the handling routine is expected to check include:
 * - PMERR_BASE_ERROR
 * - PMERR_DEV_FUNC_NOT_INSTALLED
 *
 * @par Remarks
 * The returned pointer belongs to the driver and must not be freed
 * by the caller.  The pointer remains valid for the lifetime of the
 * device context; a driver that cannot satisfy the request returns
 * NULL and posts PMERR_DEV_FUNC_NOT_INSTALLED.  The exact set of
 * resource types and indexes is driver-specific and is queried
 * through the same function by passing a NULL pointer for the first
 * element of each class.
 *
 * @note Installed in g_tblDriver slot 0xD4.  The public macro
 *       GreQueryDevResource2(a,b,c) expands to Gre32Entry5, so the
 *       handler receives the GRE_STUB_5 stub shape (a1, a2, a3, a4,
 *       fnCode); a4 is the pmddim-inserted placeholder replaced with
 *       the instance pointer.
 */
GRE_STUB_5 (GreDrvQueryDevResource2)

/*!
 * @brief Dispatch for GreGetVisRects - enumerate the rectangles of the
 *        current visible region.
 *
 * @param [in]  a1        Device context handle.
 * @param [in]  a2        Pointer to a RECTL that bounds the
 *                        enumeration, or NULL to enumerate the whole
 *                        visible region.
 * @param [in,out] a3     Pointer to a RGNRECT structure that controls
 *                        the enumeration and receives the count of
 *                        rectangles returned.
 * @param [out] a4        Pointer to an array of RECTL structures that
 *                        receives the rectangles, or NULL to query
 *                        only the count.
 * @param [in]  a5        Reserved.  Not described by EDM2.
 * @param [in]  fnCode    High-order WORD=flags; low-order
 *                        WORD=NGreGetVisRects.
 *
 * @return INT result.
 * @retval >0  Number of rectangles returned (or required).
 * @retval 0   No rectangles match the selection.
 *
 * @par EDM2 Reference
 * GreGetVisRects (INCL_GRE_PALETTE, NGre 0x000040DE):
 * "GreGetVisRects returns the rectangles that make up the visible
 * region of the device context.  The function is used by the Window
 * Manager and by the spooler when they need the exact shape of the
 * visible area rather than its bounding rectangle."
 *
 * @par Support
 * | Simulated | Hooked | Chained |
 * |-----------|--------|---------|
 * |    No     |   Can  |   Can   |
 *
 * @par Possible Errors
 * When an error is detected, the handling routine must call
 * WinSetErrorInfo to post the condition.  Error codes for conditions
 * that the handling routine is expected to check include:
 * - PMERR_DEV_FUNC_NOT_INSTALLED
 * - PMERR_INV_COORDINATE
 * - PMERR_INV_HDC
 * - PMERR_INV_RECT
 * - PMERR_INV_REGION_CONTROL
 *
 * @par Remarks
 * The enumeration follows the same RGNRECT protocol as
 * GreGetClipRects and GreGetRegionRects: the caller supplies a
 * control structure that selects the traversal direction and the
 * maximum number of rectangles to return, and the function writes
 * the returned count back into the control structure.  A driver
 * that does not maintain a separate visible region should chain to
 * the engine default, which reads the visible region from the
 * engine-side state.
 *
 * @note Installed in g_tblDriver slot 0xDE.  The public macro
 *       GreGetVisRects(a,b,c,d) expands to Gre32Entry6, so the
 *       handler receives the GRE_STUB_6 stub shape (a1, a2, a3, a4,
 *       a5, fnCode); a5 is the pmddim-inserted placeholder replaced
 *       with the instance pointer.
 */
GRE_STUB_6 (GreDrvGetVisRects)

/* ======================================================================== */
/*  Per-function stubs (internal table)                                   */
/* ======================================================================== */

/*!
 * @brief Internal GRE handler for GreResetDC - reset the device
 *        context to its post-open state.
 *
 * @param [in] a1         Device context handle.
 * @param [in] a2         Option flags selecting which parts of the
 *                        DC state are reset.
 * @param [in] a3         Reserved.  Not described by EDM2.
 * @param [in] fnCode     High-order WORD=flags; low-order
 *                        WORD=NGreResetDC.
 *
 * @return ULONG result.
 * @retval 0         Reset completed.
 * @retval non-zero  Error.
 *
 * @par EDM2 Reference
 * GreResetDC (INCL_GRE_DCS, NGre 0x00004202):
 * "GreResetDC resets the device context to its initial state, as if
 * it had just been opened.  All attributes, the current position,
 * the current path and the clip region are restored to their
 * defaults; resources selected into the DC are deselected."
 *
 * @par Support
 * | Simulated | Hooked | Chained |
 * |-----------|--------|---------|
 * |    No     |   No   |   No    |
 *
 * @par Possible Errors
 * When an error is detected, the handling routine must call
 * WinSetErrorInfo to post the condition.  Error codes for conditions
 * that the handling routine is expected to check include:
 * - PMERR_BASE_ERROR
 * - PMERR_INV_IN_AREA
 * - PMERR_INV_IN_PATH
 * - PMERR_HDC_BUSY
 * - PMERR_DEV_FUNC_NOT_INSTALLED
 * - PMERR_INSUFFICIENT_MEMORY
 * - PMERR_INV_LENGTH_OR_COUNT
 * - PMERR_INV_CODEPAGE
 * - PMERR_EXCEEDS_MAX_SEG_LENGTH
 * - PMERR_INV_RECT
 * - PMERR_INV_COORDINATE
 * - PMERR_INV_HDC
 * - PMERR_INV_HRGN
 * - PMERR_INV_REGION_CONTROL
 * - PMERR_INV_HBITMAP
 * - PMERR_INV_DC_TYPE
 * - PMERR_INV_ID
 * - PMERR_BITMAP_IS_SELECTED
 * - PMERR_HBITMAP_BUSY
 * - PMERR_INV_INFO_TABLE
 * - PMERR_INV_BITMAP_DIMENSION
 * - PMERR_INV_SCAN_START
 *
 * @par Remarks
 * GreResetDC is used by DevResetDC and by the engine when a printer
 * job is finished or cancelled.  The reset is equivalent to closing
 * and reopening the DC except that the handle itself is preserved;
 * the driver may therefore reuse resources that would otherwise be
 * discarded on close.
 *
 * @note Installed in g_tblInternal slot 0x02.  The public macro
 *       GreResetDC(a,b) expands to Gre32Entry4, so the handler
 *       receives (a1, a2, a3, fnCode); a3 is the pmddim-inserted
 *       placeholder replaced with the instance pointer.
 */
GRE_STUB_4 (GreIntResetDCStub)

/*!
 * @brief Internal GRE handler for GreResetDC2 - reset the device
 *        context with extended options.
 *
 * @param [in] a1         Device context handle.
 * @param [in] a2         Option flags selecting which parts of the
 *                        DC state are reset, including flags that are
 *                        not available through GreResetDC.
 * @param [in] a3         Reserved.  Not described by EDM2.
 * @param [in] fnCode     High-order WORD=flags; low-order
 *                        WORD=NGreResetDC2.
 *
 * @return ULONG result.
 * @retval 0         Reset completed.
 * @retval non-zero  Error.
 *
 * @par EDM2 Reference
 * GreResetDC2 (INCL_GRE_DCS, NGre 0x0000426B):
 * "GreResetDC2 is the extended form of GreResetDC.  It resets the
 * device context to its initial state and accepts an extended set of
 * option flags selecting which parts of the DC state are reset.  The
 * handle itself is preserved."
 *
 * @par Support
 * | Simulated | Hooked | Chained |
 * |-----------|--------|---------|
 * |    No     |   No   |   No    |
 *
 * @par Possible Errors
 * When an error is detected, the handling routine must call
 * WinSetErrorInfo to post the condition.  Error codes for conditions
 * that the handling routine is expected to check include:
 * - PMERR_BASE_ERROR
 * - PMERR_INV_IN_AREA
 * - PMERR_INV_IN_PATH
 * - PMERR_HDC_BUSY
 * - PMERR_DEV_FUNC_NOT_INSTALLED
 * - PMERR_INSUFFICIENT_MEMORY
 * - PMERR_INV_LENGTH_OR_COUNT
 * - PMERR_INV_CODEPAGE
 * - PMERR_EXCEEDS_MAX_SEG_LENGTH
 * - PMERR_INV_RECT
 * - PMERR_INV_COORDINATE
 * - PMERR_INV_HDC
 * - PMERR_INV_HRGN
 * - PMERR_INV_REGION_CONTROL
 * - PMERR_INV_HBITMAP
 * - PMERR_INV_DC_TYPE
 * - PMERR_INV_ID
 * - PMERR_BITMAP_IS_SELECTED
 * - PMERR_HBITMAP_BUSY
 * - PMERR_INV_INFO_TABLE
 * - PMERR_INV_BITMAP_DIMENSION
 * - PMERR_INV_SCAN_START
 *
 * @par Remarks
 * GreResetDC2 is used when the application needs to reset only part
 * of the DC state, for example when switching printer jobs without
 * losing the realized font set.  The semantics of the extended
 * option flags are driver-specific; drivers that do not recognize a
 * flag must reject the call as a whole rather than apply a subset.
 *
 * @note Installed in g_tblInternal slot 0x6B.  The public macro
 *       GreResetDC2(a,b) expands to Gre32Entry4, so the handler
 *       receives (a1, a2, a3, fnCode); a3 is the pmddim-inserted
 *       placeholder replaced with the instance pointer.
 */
GRE_STUB_4 (GreIntResetDC2Stub)

/*!
 * @brief Internal GRE handler for GreGetHandle - retrieve a handle
 *        associated with the device context.
 *
 * @param [in] a1         Device context handle.
 * @param [in] a2         Handle index selecting which handle of the
 *                        DC is requested.
 * @param [in] a3         Reserved.  Not described by EDM2.
 * @param [in] fnCode     High-order WORD=flags; low-order
 *                        WORD=NGreGetHandle.
 *
 * @return LONG handle value, or negative on error.
 * @retval >=0  Requested handle.
 * @retval <0   Error.
 *
 * @par EDM2 Reference
 * GreGetHandle (INCL_GRE_DCS, NGre 0x00004203):
 * "GreGetHandle returns a handle owned by the device context.  The
 * handle index selects which handle is requested; the set of
 * supported indexes is fixed by the graphics engine and is the same
 * across all drivers."
 *
 * @par Support
 * | Simulated | Hooked | Chained |
 * |-----------|--------|---------|
 * |    No     |   No   |   No    |
 *
 * @par Possible Errors
 * When an error is detected, the handling routine must call
 * WinSetErrorInfo to post the condition.  Error codes for conditions
 * that the handling routine is expected to check include:
 * - PMERR_HDC_BUSY
 * - PMERR_INV_HDC
 *
 * @par Remarks
 * GreGetHandle is the read side of the handle protocol that
 * GreSetHandle writes.  The handles returned are opaque to the
 * application; they are used by the graphics engine to associate
 * driver-private data with the DC, for example the device context
 * for the underlying hardware or the handle of the currently
 * selected bitmap.
 *
 * @note Installed in g_tblInternal slot 0x03, and also used as a
 *       filler in slots 0x29, 0x2A, 0x4A through 0x4F, 0x6C, 0x6D
 *       and 0x6F through 0xFF.  The public macro GreGetHandle(a,b)
 *       expands to Gre32Entry4, so the handler receives (a1, a2, a3,
 *       fnCode); a3 is the pmddim-inserted placeholder replaced with
 *       the instance pointer.
 */
GRE_STUB_4 (GreIntGetHandleStub)

/*!
 * @brief Internal GRE handler for GreSetHandle - store a handle
 *        associated with the device context.
 *
 * @param [in] a1         Device context handle.
 * @param [in] a2         Handle value to store.
 * @param [in] a3         Handle index selecting which handle of the
 *                        DC is written.
 * @param [in] a4         Reserved.  Not described by EDM2.
 * @param [in] fnCode     High-order WORD=flags; low-order
 *                        WORD=NGreSetHandle.
 *
 * @return BOOLEAN success indicator.
 * @retval TRUE   Handle stored.
 * @retval FALSE  Error.
 *
 * @par EDM2 Reference
 * GreSetHandle (INCL_GRE_DCS, NGre 0x00004204):
 * "GreSetHandle stores a handle owned by the device context.  The
 * handle index selects which handle is written; the handle value
 * must have been produced by the corresponding GreGetHandle call or
 * by the driver itself."
 *
 * @par Support
 * | Simulated | Hooked | Chained |
 * |-----------|--------|---------|
 * |    No     |   No   |   No    |
 *
 * @par Possible Errors
 * When an error is detected, the handling routine must call
 * WinSetErrorInfo to post the condition.  Error codes for conditions
 * that the handling routine is expected to check include:
 * - PMERR_HDC_BUSY
 * - PMERR_INV_HDC
 *
 * @par Remarks
 * GreSetHandle is the write side of the handle protocol that
 * GreGetHandle reads.  The handle values are opaque to the
 * application; the graphics engine uses them to associate
 * driver-private data with the DC.  A driver that does not maintain
 * private handles may accept the call and ignore the new value, but
 * must still return TRUE so that the engine can proceed.
 *
 * @note Installed in g_tblInternal slot 0x04.  The public macro
 *       GreSetHandle(a,b,c) expands to Gre32Entry5, so the handler
 *       receives (a1, a2, a3, a4, fnCode); a4 is the pmddim-inserted
 *       placeholder replaced with the instance pointer.
 */
GRE_STUB_5 (GreIntSetHandleStub)

/*!
 * @brief Internal GRE handler for GreGetProcessControl - retrieve the
 *        process-control flags of the device context.
 *
 * @param [in] a1         Device context handle.
 * @param [in] a2         Reserved.  Not described by EDM2.
 * @param [in] fnCode     High-order WORD=flags; low-order
 *                        WORD=NGreGetProcessControl.
 *
 * @return LONG process-control flags.
 * @retval >=0  Current flags.
 * @retval <0   Error.
 *
 * @par EDM2 Reference
 * GreGetProcessControl (INCL_GRE_DCS, NGre 0x00004205):
 * "GreGetProcessControl returns the process-control flags of the
 * device context.  The flags select how the DC behaves with respect
 * to the owning process, for example whether drawing operations are
 * serialized with other threads."
 *
 * @par Support
 * | Simulated | Hooked | Chained |
 * |-----------|--------|---------|
 * |    No     |   No   |   No    |
 *
 * @par Possible Errors
 * When an error is detected, the handling routine must call
 * WinSetErrorInfo to post the condition.  Error codes for conditions
 * that the handling routine is expected to check include:
 * - PMERR_HDC_BUSY
 * - PMERR_INV_HDC
 *
 * @par Remarks
 * The flags returned are those last stored by
 * GreSetProcessControl, or the defaults established by the engine
 * when the DC was opened.  The flags are per-DC and persist until
 * the DC is closed.
 *
 * @note Installed in g_tblInternal slot 0x05.  The public macro
 *       GreGetProcessControl(a) expands to Gre32Entry3, so the
 *       handler receives (a1, a2, fnCode); a2 is the pmddim-inserted
 *       placeholder replaced with the instance pointer.
 */
GRE_STUB_3 (GreIntGetProcessControlStub)

/*!
 * @brief Internal GRE handler for GreSetProcessControl - set the
 *        process-control flags of the device context.
 *
 * @param [in] a1         Device context handle.
 * @param [in] a2         New process-control flags.
 * @param [in] a3         Option flags selecting how the new flags are
 *                        applied (replace, merge, query-and-set).
 * @param [in] a4         Reserved.  Not described by EDM2.
 * @param [in] fnCode     High-order WORD=flags; low-order
 *                        WORD=NGreSetProcessControl.
 *
 * @return BOOLEAN success indicator.
 * @retval TRUE   Flags updated.
 * @retval FALSE  Error.
 *
 * @par EDM2 Reference
 * GreSetProcessControl (INCL_GRE_DCS, NGre 0x00004206):
 * "GreSetProcessControl sets the process-control flags of the
 * device context.  The flags select how the DC behaves with respect
 * to the owning process, for example whether drawing operations are
 * serialized with other threads."
 *
 * @par Support
 * | Simulated | Hooked | Chained |
 * |-----------|--------|---------|
 * |    No     |   No   |   No    |
 *
 * @par Possible Errors
 * When an error is detected, the handling routine must call
 * WinSetErrorInfo to post the condition.  Error codes for conditions
 * that the handling routine is expected to check include:
 * - PMERR_HDC_BUSY
 * - PMERR_INV_HDC
 *
 * @par Remarks
 * The meaning of individual flag bits is defined by the graphics
 * engine rather than by the driver; the driver stores the value
 * verbatim and consults it when the engine queries it through
 * GreGetProcessControl.  A driver that does not implement the flag
 * semantics may accept the call and store the value, returning TRUE
 * so that the engine can proceed.
 *
 * @note Installed in g_tblInternal slot 0x06.  The public macro
 *       GreSetProcessControl(a,b,c) expands to Gre32Entry5, so the
 *       handler receives (a1, a2, a3, a4, fnCode); a4 is the
 *       pmddim-inserted placeholder replaced with the instance
 *       pointer.
 */
GRE_STUB_5 (GreIntSetProcessControlStub)

/*!
 * @brief Internal GRE handler for GreSaveDC - push a copy of the DC
 *        state onto the save stack.
 *
 * @param [in] a1         Device context handle.
 * @param [in] a2         Reserved.  Not described by EDM2.
 * @param [in] fnCode     High-order WORD=flags; low-order
 *                        WORD=NGreSaveDC.
 *
 * @return LONG save level, or negative on error.
 * @retval >0   Level at which the state was saved.
 * @retval <0   Error.
 *
 * @par EDM2 Reference
 * GreSaveDC (INCL_GRE_DCS, NGre 0x00004207):
 * "GreSaveDC pushes a copy of the current DC state onto the save
 * stack and returns the level at which the copy was stored.  The
 * matching GreRestoreDC pops the most recent save and restores the
 * state that was current at that level."
 *
 * @par Support
 * | Simulated | Hooked | Chained |
 * |-----------|--------|---------|
 * |    No     |   No   |   No    |
 *
 * @par Possible Errors
 * When an error is detected, the handling routine must call
 * WinSetErrorInfo to post the condition.  Error codes for conditions
 * that the handling routine is expected to check include:
 * - PMERR_BASE_ERROR
 * - PMERR_DEV_FUNC_NOT_INSTALLED
 * - PMERR_EXCEEDS_MAX_SEG_LENGTH
 * - PMERR_HDC_BUSY
 * - PMERR_INSUFFICIENT_MEMORY
 *
 * @par Remarks
 * The save stack is maintained per-DC by the graphics engine; the
 * driver is responsible for saving whatever portion of its own
 * private state is not already covered by the engine-side stack.
 * Save levels are 1-based and increase monotonically on each save;
 * the value returned is the level of the save that was just pushed.
 *
 * @note Installed in g_tblInternal slot 0x07.  The public macro
 *       GreSaveDC(a) expands to Gre32Entry3, so the handler receives
 *       (a1, a2, fnCode); a2 is the pmddim-inserted placeholder
 *       replaced with the instance pointer.
 */
GRE_STUB_3 (GreIntSaveDCStub)

/*!
 * @brief Internal GRE handler for GreRestoreDC - pop the save stack
 *        back to a previously saved level.
 *
 * @param [in] a1         Device context handle.
 * @param [in] a2         Save level to restore, or 0 to restore the
 *                        most recent save, or -1 to restore the
 *                        initial post-open state.
 * @param [in] a3         Reserved.  Not described by EDM2.
 * @param [in] fnCode     High-order WORD=flags; low-order
 *                        WORD=NGreRestoreDC.
 *
 * @return BOOLEAN success indicator.
 * @retval TRUE   State restored.
 * @retval FALSE  Error.
 *
 * @par EDM2 Reference
 * GreRestoreDC (INCL_GRE_DCS, NGre 0x00004208):
 * "GreRestoreDC pops the save stack back to the indicated level and
 * restores the state that was current at that level.  A level of 0
 * restores the most recent save; a level of -1 restores the state
 * that was current when the DC was opened."
 *
 * @par Support
 * | Simulated | Hooked | Chained |
 * |-----------|--------|---------|
 * |    No     |   No   |   No    |
 *
 * @par Possible Errors
 * When an error is detected, the handling routine must call
 * WinSetErrorInfo to post the condition.  Error codes for conditions
 * that the handling routine is expected to check include:
 * - PMERR_BASE_ERROR
 * - PMERR_DEV_FUNC_NOT_INSTALLED
 * - PMERR_EXCEEDS_MAX_SEG_LENGTH
 * - PMERR_HDC_BUSY
 * - PMERR_INSUFFICIENT_MEMORY
 * - PMERR_INV_CODEPAGE
 *
 * @par Remarks
 * Restoring a level discards all saves above that level, so the
 * save stack shrinks.  A level greater than the current stack depth
 * is an error and leaves the stack unchanged.  Restoring the initial
 * level (a2 = -1) is equivalent to GreResetDC except that the
 * handle is preserved.
 *
 * @note Installed in g_tblInternal slot 0x08.  The public macro
 *       GreRestoreDC(a,b) expands to Gre32Entry4, so the handler
 *       receives (a1, a2, a3, fnCode); a3 is the pmddim-inserted
 *       placeholder replaced with the instance pointer.
 */
GRE_STUB_4 (GreIntRestoreDCStub)

/*!
 * @brief Internal GRE handler for GreQueryBitmapSelection - retrieve
 *        the bitmap currently selected into the device context.
 *
 * @param [in] a1         Bitmap handle whose selection status is to
 *                        be queried.
 * @param [in] a2         Reserved.  Not described by EDM2.
 * @param [in] fnCode     High-order WORD=flags; low-order
 *                        WORD=NGreQueryBitmapSelection.
 *
 * @return Device context handle into which the bitmap is selected,
 *         or NULL when the bitmap is not selected.
 * @retval non-NULL  DC into which a1 is selected.
 * @retval NULL      a1 is not selected into any DC.
 *
 * @par EDM2 Reference
 * GreQueryBitmapSelection (INCL_GRE_DEVSUPPORT, NGre 0x0000020C):
 * "GreQueryBitmapSelection returns the device context into which the
 * given bitmap is currently selected.  A bitmap can be selected into
 * at most one DC at a time; the function is used by
 * GreCreateBitmap and GreSelectBitmap to enforce that rule."
 *
 * @par Support
 * | Simulated | Hooked | Chained |
 * |-----------|--------|---------|
 * |    No     |   No   |   No    |
 *
 * @par Possible Errors
 * The function does not report errors of its own; it returns NULL
 * when the bitmap is not selected into any DC.
 *
 * @par Remarks
 * The returned handle is the DC into which the bitmap is selected,
 * not the bitmap itself.  When the result is NULL the bitmap is free
 * to be selected into another DC or deleted.  The function is
 * GRE-internal and is never forwarded to the presentation driver.
 *
 * @note Installed in g_tblInternal slot 0x0C.  The public macro
 *       GreQueryBitmapSelection(a) expands to Gre32Entry3, so the
 *       handler receives (a1, a2, fnCode); a2 is the pmddim-inserted
 *       placeholder replaced with the instance pointer.
 */
GRE_STUB_3 (GreIntQueryBitmapSelectionStub)

/*!
 * @brief Internal GRE handler for GreGetBitmapInfoHeader - retrieve
 *        the BITMAPINFOHEADER2 of a bitmap.
 *
 * @param [in]  a1        Bitmap handle whose information header is
 *                        requested.
 * @param [out] a2        Pointer to a BITMAPINFOHEADER2 structure
 *                        that receives the bitmap information.
 * @param [in]  a3        Reserved.  Not described by EDM2.
 * @param [in]  fnCode    High-order WORD=flags; low-order
 *                        WORD=NGreGetBitmapInfoHeader.
 *
 * @return BOOLEAN success indicator.
 * @retval TRUE   Information header copied into a2.
 * @retval FALSE  Error.
 *
 * @par EDM2 Reference
 * GreGetBitmapInfoHeader (INCL_GRE_DEVSUPPORT, NGre 0x0000020D):
 * "GreGetBitmapInfoHeader fills the BITMAPINFOHEADER2 structure
 * pointed to by the caller with the dimensions, format and
 * compression of the given bitmap.  The function is used by
 * GpiQueryBitmapInfoHeader and by the engine when it prepares a
 * bitmap for Blt or StretchBlt."
 *
 * @par Support
 * | Simulated | Hooked | Chained |
 * |-----------|--------|---------|
 * |    No     |   No   |   No    |
 *
 * @par Possible Errors
 * When an error is detected, the handling routine must call
 * WinSetErrorInfo to post the condition.  Error codes for conditions
 * that the handling routine is expected to check include:
 * - PMERR_BITMAP_IS_SELECTED
 * - PMERR_HBITMAP_BUSY
 * - PMERR_INV_HBITMAP
 *
 * @par Remarks
 * The header returned is the one that was supplied when the bitmap
 * was created, augmented with any fields the driver filled in during
 * creation.  The function is GRE-internal and is never forwarded to
 * the presentation driver.
 *
 * @note Installed in g_tblInternal slot 0x0D.  The public macro
 *       GreGetBitmapInfoHeader(a,b) expands to Gre32Entry4, so the
 *       handler receives (a1, a2, a3, fnCode); a3 is the
 *       pmddim-inserted placeholder replaced with the instance
 *       pointer.
 */
GRE_STUB_4 (GreIntGetBitmapInfoHeaderStub)

/*!
 * @brief Internal GRE handler for GreConvertBitmapData - convert
 *        bitmap data between two formats.
 *
 * @param [in]  a1        Device context handle.
 * @param [in]  a2        Source bitmap format selector.
 * @param [in]  a3        Destination bitmap format selector.
 * @param [in]  a4        Pointer to a BITMAPINFO2 structure that
 *                        describes the source bitmap.
 * @param [in]  a5        Pointer to the source bitmap data.
 * @param [in]  a6        Pointer to a BITMAPINFO2 structure that
 *                        describes the destination bitmap.
 * @param [out] a7        Pointer to the destination buffer that
 *                        receives the converted data.
 * @param [in]  a8        Reserved.  Not described by EDM2.
 * @param [in]  fnCode    High-order WORD=flags; low-order
 *                        WORD=NGreConvertBitmapData.
 *
 * @return ULONG result.
 * @retval non-zero  Conversion completed.
 * @retval 0         Error.
 *
 * @par EDM2 Reference
 * GreConvertBitmapData (INCL_GRE_DEVSUPPORT, NGre 0x0000420E):
 * "GreConvertBitmapData converts bitmap data from the source format
 * described by the first BITMAPINFO2 structure to the destination
 * format described by the second.  The conversion includes bit-depth
 * changes, palette mapping and scan-line padding changes."
 *
 * @par Support
 * | Simulated | Hooked | Chained |
 * |-----------|--------|---------|
 * |    No     |   No   |   No    |
 *
 * @par Possible Errors
 * When an error is detected, the handling routine must call
 * WinSetErrorInfo to post the condition.  Error codes for conditions
 * that the handling routine is expected to check include:
 * - PMERR_BASE_ERROR
 * - PMERR_DEV_FUNC_NOT_INSTALLED
 * - PMERR_INCOMPAT_COLOR_FORMAT
 * - PMERR_INSUFFICIENT_MEMORY
 * - PMERR_INV_BITMAP_DIMENSION
 * - PMERR_INV_COLOR_DATA
 * - PMERR_INV_COLOR_FORMAT
 * - PMERR_INV_HDC
 * - PMERR_INV_LENGTH_OR_COUNT
 *
 * @par Remarks
 * The function is GRE-internal and is used by the engine when a
 * bitmap must be transferred between two devices with incompatible
 * formats.  The driver may chain to the engine default, which
 * implements the conversion in software; a driver with hardware
 * conversion support may hook the function directly.
 *
 * @note Installed in g_tblInternal slot 0x0E.  The public macro
 *       GreConvertBitmapData(a,b,c,d,e,f,g) expands to Gre32Entry9,
 *       so the handler receives (a1, a2, a3, a4, a5, a6, a7, a8,
 *       fnCode); a8 is the pmddim-inserted placeholder replaced with
 *       the instance pointer.
 */
GRE_STUB_9 (GreIntConvertBitmapDataStub)

/*!
 * @brief Internal GRE handler for GreInvalidateVisRegion - mark the
 *        DC visible region as invalid.
 *
 * @param [in] a1         Device context handle.
 * @param [in] a2         Option flags (lMode) selecting which part of
 *                        the visible region is invalidated.
 * @param [in] a3         Pointer to a DC_BLOCK structure describing
 *                        the visible region state, or NULL to
 *                        invalidate the whole visible region.
 * @param [in] a4         Reserved.  Not described by EDM2.
 * @param [in] fnCode     High-order WORD=flags; low-order
 *                        WORD=NGreInvalidateVisRegion.
 *
 * @return BOOLEAN success indicator.
 * @retval TRUE   Visible region invalidated.
 * @retval FALSE  Error.
 *
 * @par EDM2 Reference
 * GreInvalidateVisRegion (INCL_GRE_DEVSUPPORT, NGre 0x0000420F):
 * "GreInvalidateVisRegion marks the visible region of the device
 * context as invalid.  Subsequent drawing operations must re-read
 * the visible region before performing clipping.  The DC_BLOCK
 * structure carries the new state so that the engine can avoid a
 * full re-query."
 *
 * @par Support
 * | Simulated | Hooked | Chained |
 * |-----------|--------|---------|
 * |    No     |   No   |   No    |
 *
 * @par Possible Errors
 * When an error is detected, the handling routine must call
 * WinSetErrorInfo to post the condition.  Error codes for conditions
 * that the handling routine is expected to check include:
 * - PMERR_DEV_FUNC_NOT_INSTALLED
 * - PMERR_INV_HDC
 *
 * @par Remarks
 * GreInvalidateVisRegion is the GRE-internal counterpart of
 * GreDeviceInvalidateVisRegion.  The former is called by the engine
 * when it wants to invalidate the visible-region cache that lives
 * inside the driver; the latter is the driver-visible form that the
 * engine uses to notify the driver of the same event.  The two are
 * distinct entry points but share the same semantics.
 *
 * @note Installed in g_tblInternal slot 0x0F.  The public macro
 *       GreInvalidateVisRegion(a,b,c) expands to Gre32Entry5, so the
 *       handler receives (a1, a2, a3, a4, fnCode); a4 is the
 *       pmddim-inserted placeholder replaced with the instance
 *       pointer.
 */
GRE_STUB_5 (GreIntInvalidateVisRegionStub)

/*!
 * @brief Internal GRE handler for GreCreateBitmap - allocate a
 *        bitmap in the presentation driver.
 *
 * @param [in] a1         Device context handle.
 * @param [in] a2         Pointer to a BITMAPINFOHEADER2 structure
 *                        that describes the bitmap to create.
 * @param [in] a3         Option flags selecting how the bitmap is
 *                        created (compression, color format,
 *                        allocation policy).
 * @param [in] a4         Pointer to initial bitmap data, or NULL to
 *                        create an uninitialized bitmap.
 * @param [in] a5         Pointer to a BITMAPINFO2 structure that
 *                        describes the initial data when a4 is not
 *                        NULL.
 * @param [in] a6         Reserved.  Not described by EDM2.
 * @param [in] fnCode     High-order WORD=flags; low-order
 *                        WORD=NGreCreateBitmap.
 *
 * @return HBITMAP handle of the newly created bitmap, or NULL on
 *         failure.
 * @retval non-NULL  Handle of the new bitmap.
 * @retval NULL      Error.
 *
 * @par EDM2 Reference
 * GreCreateBitmap (INCL_GRE_DEVSUPPORT, NGre 0x00004210):
 * "GreCreateBitmap allocates a bitmap in the presentation driver.
 * The bitmap dimensions, color format and compression are described
 * by the BITMAPINFOHEADER2 structure.  When initial data is
 * supplied, the driver copies it into the new bitmap."
 *
 * @par Support
 * | Simulated | Hooked | Chained |
 * |-----------|--------|---------|
 * |    No     |   No   |   No    |
 *
 * @par Possible Errors
 * When an error is detected, the handling routine must call
 * WinSetErrorInfo to post the condition.  Error codes for conditions
 * that the handling routine is expected to check include:
 * - PMERR_HDC_BUSY
 * - PMERR_DEV_FUNC_NOT_INSTALLED
 * - PMERR_INSUFFICIENT_MEMORY
 * - PMERR_INV_LENGTH_OR_COUNT
 * - PMERR_INV_HDC
 *
 * @par Remarks
 * GreCreateBitmap is GRE-internal and is the entry point used by the
 * engine to create bitmaps that will later be selected into memory
 * DCs.  Unlike GreDeviceCreateBitmap, which is driver-visible and is
 * used for device-specific bitmap formats, GreCreateBitmap deals in
 * the generic bitmap format understood by the engine; the driver is
 * expected to translate to its native format internally.
 *
 * @note Installed in g_tblInternal slot 0x10.  The public macro
 *       GreCreateBitmap(a,b,c,d,e) expands to Gre32Entry7, so the
 *       handler receives (a1, a2, a3, a4, a5, a6, fnCode); a6 is the
 *       pmddim-inserted placeholder replaced with the instance
 *       pointer.
 */
GRE_STUB_7 (GreIntCreateBitmapStub)

/*!
 * @brief Internal GRE handler for GreDeleteBitmap - delete a bitmap
 *        from the presentation driver.
 *
 * @param [in] a1         Bitmap handle to delete.
 * @param [in] a2         Reserved.  Not described by EDM2.
 * @param [in] fnCode     High-order WORD=flags; low-order
 *                        WORD=NGreDeleteBitmap.
 *
 * @return BOOLEAN success indicator.
 * @retval TRUE   Bitmap deleted.
 * @retval FALSE  Error.
 *
 * @par EDM2 Reference
 * GreDeleteBitmap (INCL_GRE_DEVSUPPORT, NGre 0x00000211):
 * "GreDeleteBitmap deletes a bitmap that was previously created by
 * GreCreateBitmap.  The bitmap must not be selected into any device
 * context at the time of the call."
 *
 * @par Support
 * | Simulated | Hooked | Chained |
 * |-----------|--------|---------|
 * |    No     |   No   |   No    |
 *
 * @par Possible Errors
 * When an error is detected, the handling routine must call
 * WinSetErrorInfo to post the condition.  Error codes for conditions
 * that the handling routine is expected to check include:
 * - PMERR_BITMAP_IS_SELECTED
 * - PMERR_DEV_FUNC_NOT_INSTALLED
 * - PMERR_HBITMAP_BUSY
 * - PMERR_INSUFFICIENT_MEMORY
 * - PMERR_INV_HBITMAP
 *
 * @par Remarks
 * GreDeleteBitmap is GRE-internal.  The engine first checks the
 * bitmap selection status through GreQueryBitmapSelection and
 * rejects the call with PMERR_BITMAP_IS_SELECTED before reaching the
 * driver when the bitmap is still selected.  The driver is therefore
 * free to assume that a1 is not selected when the entry point is
 * invoked.
 *
 * @note Installed in g_tblInternal slot 0x11.  The public macro
 *       GreDeleteBitmap(a) expands to Gre32Entry3, so the handler
 *       receives (a1, a2, fnCode); a2 is the pmddim-inserted
 *       placeholder replaced with the instance pointer.
 */
GRE_STUB_3 (GreIntDeleteBitmapStub)

/*!
 * @brief Internal GRE handler for GreSelectBitmap - select a bitmap
 *        into a device context.
 *
 * @param [in] a1         Device context handle.
 * @param [in] a2         Bitmap handle to select.
 * @param [in] a3         Reserved.  Not described by EDM2.
 * @param [in] fnCode     High-order WORD=flags; low-order
 *                        WORD=NGreSelectBitmap.
 *
 * @return HBITMAP handle of the previously selected bitmap, or NULL
 *         when no bitmap was selected.
 * @retval non-NULL  Handle of the previous bitmap.
 * @retval NULL      No previous bitmap, or error.
 *
 * @par EDM2 Reference
 * GreSelectBitmap (INCL_GRE_DEVSUPPORT, NGre 0x00004212):
 * "GreSelectBitmap selects the specified bitmap into the device
 * context and returns the handle of the previously selected bitmap.
 * The caller is responsible for either deleting the previous bitmap
 * or retaining it for later reuse."
 *
 * @par Support
 * | Simulated | Hooked | Chained |
 * |-----------|--------|---------|
 * |    No     |   No   |   No    |
 *
 * @par Possible Errors
 * When an error is detected, the handling routine must call
 * WinSetErrorInfo to post the condition.  Error codes for conditions
 * that the handling routine is expected to check include:
 * - PMERR_BITMAP_IS_SELECTED
 * - PMERR_DEV_FUNC_NOT_INSTALLED
 * - PMERR_HBITMAP_BUSY
 * - PMERR_HDC_BUSY
 * - PMERR_INSUFFICIENT_MEMORY
 * - PMERR_INV_BITMAP_DIMENSION
 * - PMERR_INV_RECT
 *
 * @par Remarks
 * GreSelectBitmap is GRE-internal.  The engine first checks through
 * GreQueryBitmapSelection that a2 is not already selected into
 * another DC; a bitmap can be selected into at most one DC at a
 * time.  The bitmap previously selected into the same DC is returned
 * so that the caller can delete it or keep it for later reuse.
 *
 * @note Installed in g_tblInternal slot 0x12.  The public macro
 *       GreSelectBitmap(a,b) expands to Gre32Entry4, so the handler
 *       receives (a1, a2, a3, fnCode); a3 is the pmddim-inserted
 *       placeholder replaced with the instance pointer.
 */
GRE_STUB_4 (GreIntSelectBitmapStub)

/*!
 * @brief Internal GRE handler for GreGetBitmapParameters - retrieve
 *        the parameters of a bitmap.
 *
 * @param [in]  a1        Bitmap handle whose parameters are
 *                        requested.
 * @param [out] a2        Pointer to a BITMAPINFOHEADER structure
 *                        that receives the parameter data.
 * @param [in]  a3        Reserved.  Not described by EDM2.
 * @param [in]  fnCode    High-order WORD=flags; low-order
 *                        WORD=NGreGetBitmapParameters.
 *
 * @return BOOLEAN success indicator.
 * @retval TRUE   Parameters copied into a2.
 * @retval FALSE  Error.
 *
 * @par EDM2 Reference
 * GreGetBitmapParameters (INCL_GRE_DEVSUPPORT, NGre 0x00000213):
 * "GreGetBitmapParameters fills the BITMAPINFOHEADER structure
 * pointed to by the caller with the parameters of the given bitmap.
 * The structure receives the dimensions, bit depth, compression and
 * color format of the bitmap."
 *
 * @par Support
 * | Simulated | Hooked | Chained |
 * |-----------|--------|---------|
 * |    No     |   No   |   No    |
 *
 * @par Possible Errors
 * When an error is detected, the handling routine must call
 * WinSetErrorInfo to post the condition.  Error codes for conditions
 * that the handling routine is expected to check include:
 * - PMERR_BITMAP_IS_SELECTED
 * - PMERR_HBITMAP_BUSY
 * - PMERR_INV_HBITMAP
 *
 * @par Remarks
 * GreGetBitmapParameters is GRE-internal.  Unlike
 * GreGetBitmapInfoHeader, which returns a BITMAPINFOHEADER2 with the
 * full extended format, GreGetBitmapParameters returns only the
 * basic BITMAPINFOHEADER fields; it is used by the engine during
 * bitmap selection and deletion to decide how to handle the bitmap
 * without a full query.
 *
 * @note Installed in g_tblInternal slot 0x13.  The public macro
 *       GreGetBitmapParameters(a,b) expands to Gre32Entry4, so the
 *       handler receives (a1, a2, a3, fnCode); a3 is the
 *       pmddim-inserted placeholder replaced with the instance
 *       pointer.
 */
GRE_STUB_4 (GreIntGetBitmapParametersStub)

/*!
 * @brief Internal GRE handler for GreGetBitmapDimension - retrieve
 *        the physical dimensions of a bitmap.
 *
 * @param [in]  a1        Bitmap handle whose dimensions are
 *                        requested.
 * @param [out] a2        Pointer to a SIZEL structure that receives
 *                        the width and height of the bitmap in
 *                        device units.
 * @param [in]  a3        Reserved.  Not described by EDM2.
 * @param [in]  fnCode    High-order WORD=flags; low-order
 *                        WORD=NGreGetBitmapDimension.
 *
 * @return BOOLEAN success indicator.
 * @retval TRUE   Dimensions copied into a2.
 * @retval FALSE  Error.
 *
 * @par EDM2 Reference
 * GreGetBitmapDimension (INCL_GRE_DEVSUPPORT, NGre 0x00000214):
 * "GreGetBitmapDimension returns the physical dimensions of the
 * bitmap in device units.  The dimensions are set by
 * GreSetBitmapDimension and are used by the engine when the bitmap
 * is printed or mapped onto a physical page."
 *
 * @par Support
 * | Simulated | Hooked | Chained |
 * |-----------|--------|---------|
 * |    No     |   No   |   No    |
 *
 * @par Possible Errors
 * When an error is detected, the handling routine must call
 * WinSetErrorInfo to post the condition.  Error codes for conditions
 * that the handling routine is expected to check include:
 * - PMERR_BITMAP_IS_SELECTED
 * - PMERR_HBITMAP_BUSY
 * - PMERR_INV_HBITMAP
 *
 * @par Remarks
 * GreGetBitmapDimension is GRE-internal.  The dimensions are
 * physical units rather than pel counts: they are consulted when the
 * bitmap is used as the destination of a Blt or StretchBlt that
 * needs to map the bitmap to a rectangle in device space.  A bitmap
 * whose dimensions were never set reports its pel dimensions
 * converted to the device's default resolution.
 *
 * @note Installed in g_tblInternal slot 0x14.  The public macro
 *       GreGetBitmapDimension(a,b) expands to Gre32Entry4, so the
 *       handler receives (a1, a2, a3, fnCode); a3 is the
 *       pmddim-inserted placeholder replaced with the instance
 *       pointer.
 */
GRE_STUB_4 (GreIntGetBitmapDimensionStub)

/*!
 * @brief Internal GRE handler for GreGetAttributes - retrieve
 *        presentation driver attributes for a primitive type.
 *
 * @param [in]  a1        Device context handle.
 * @param [in]  a2        Primitive type (lPrimType) whose attributes
 *                        are queried.
 * @param [in]  a3        Attribute selector (lAttribute).
 * @param [out] a4        Pointer to a BUNDLE structure that receives
 *                        the requested attribute values.
 * @param [in]  a5        Reserved.  Not described by EDM2.
 * @param [in]  fnCode    High-order WORD=flags; low-order
 *                        WORD=NGreGetAttributes.
 *
 * @return LONG result.
 * @retval >=0  Attributes retrieved.
 * @retval <0   Error.
 *
 * @par EDM2 Reference
 * GreGetAttributes (INCL_GRE_DEVSUPPORT, NGre 0x00004217):
 * "GreGetAttributes returns the current values of one or more
 * presentation driver attributes for a given primitive type.  The
 * attribute is selected by lPrimType and lAttribute, following the
 * same encoding as GreSetAttributes."
 *
 * @par Support
 * | Simulated | Hooked | Chained |
 * |-----------|--------|---------|
 * |    No     |   No   |   No    |
 *
 * @par Possible Errors
 * When an error is detected, the handling routine must call
 * WinSetErrorInfo to post the condition.  Error codes for conditions
 * that the handling routine is expected to check include:
 * - PMERR_INV_HDC
 * - PMERR_INV_PRIMITIVE_TYPE
 *
 * @par Remarks
 * GreGetAttributes is GRE-internal and is the generic counterpart of
 * the more specific GreDeviceGetAttributes.  The engine uses it when
 * it needs the full attribute bundle of a primitive type, for
 * example when it must pass the current attribute state to a driver
 * that has just been enabled.  A driver that caches attributes
 * locally may answer from its own cache; a driver that reads them
 * from the engine may chain to the engine default.
 *
 * @note Installed in g_tblInternal slot 0x17.  The public macro
 *       GreGetAttributes(a,b,c,d) expands to Gre32Entry6, so the
 *       handler receives (a1, a2, a3, a4, a5, fnCode); a5 is the
 *       pmddim-inserted placeholder replaced with the instance
 *       pointer.
 */
GRE_STUB_4 (GreIntSetBitmapDimensionStub)

/*!
 * @brief Internal GRE handler for GreSetAttributes - set presentation
 *        driver attributes for a primitive type.
 *
 * @param [in] a1         Device context handle.
 * @param [in] a2         Primitive type (lPrimType) whose attributes
 *                        are being set.
 * @param [in] a3         Attribute selector (lAttribute).
 * @param [in] a4         Attribute value mask (flAttrsMask) selecting
 *                        which fields of a5 are valid.
 * @param [in] a5         Pointer to a BUNDLE structure that supplies
 *                        the new attribute values.
 * @param [in] a6         Reserved.  Not described by EDM2.
 * @param [in] fnCode     High-order WORD=flags; low-order
 *                        WORD=NGreSetAttributes.
 *
 * @return BOOLEAN success indicator.
 * @retval TRUE   Attributes accepted.
 * @retval FALSE  Error.
 *
 * @par EDM2 Reference
 * GreSetAttributes (INCL_GRE_DEVSUPPORT, NGre 0x00004218):
 * "GreSetAttributes sets one or more presentation driver attributes
 * for a given primitive type.  The attribute is selected by
 * lPrimType and lAttribute; the flAttrsMask identifies which fields
 * within the bundle are valid."
 *
 * @par Support
 * | Simulated | Hooked | Chained |
 * |-----------|--------|---------|
 * |    No     |   No   |   No    |
 *
 * @par Possible Errors
 * When an error is detected, the handling routine must call
 * WinSetErrorInfo to post the condition.  Error codes for conditions
 * that the handling routine is expected to check include:
 * - PMERR_INV_HDC
 * - PMERR_INV_PRIMITIVE_TYPE
 * - PMERR_UNSUPPORTED_ATTR
 * - PMERR_UNSUPPORTED_ATTR_VALUE
 *
 * @par Remarks
 * GreSetAttributes is GRE-internal and is the generic counterpart of
 * the more specific GreDeviceSetAttributes.  The engine uses it when
 * it propagates a batch of attribute changes to the driver, for
 * example when a SaveDC or RestoreDC moves attributes through the
 * save stack.  A driver that cannot accept an attribute value must
 * reject the call as a whole and leave the previous value in place;
 * partial acceptance is not permitted.
 *
 * @note Installed in g_tblInternal slot 0x18.  The public macro
 *       GreSetAttributes(a,b,c,d,e) expands to Gre32Entry7, so the
 *       handler receives (a1, a2, a3, a4, a5, a6, fnCode); a6 is the
 *       pmddim-inserted placeholder replaced with the instance
 *       pointer.
 */
GRE_STUB_5 (GreIntSetCursorStub)

/*!
 * @brief Internal GRE handler for GreSetGlobalAttribute - set a global
 *        presentation driver attribute.
 *
 * @param [in] a1         Device context handle.
 * @param [in] a2         Attribute selector (lAttribute).
 * @param [in] a3         Attribute value mask (flAttrsMask).
 * @param [in] a4         New attribute value.
 * @param [in] a5         Reserved.  Not described by EDM2.
 * @param [in] fnCode     High-order WORD=flags; low-order
 *                        WORD=NGreSetGlobalAttribute.
 *
 * @return BOOLEAN success indicator.
 * @retval TRUE   Attribute accepted.
 * @retval FALSE  Error.
 *
 * @par EDM2 Reference
 * GreSetGlobalAttribute (INCL_GRE_DEVSUPPORT, NGre 0x00004219):
 * "GreSetGlobalAttribute sets a presentation driver attribute that
 * is global to the device rather than specific to a single primitive
 * type.  Global attributes include the DC's background mix, the
 * pick aperture and the correlation mode."
 *
 * @par Support
 * | Simulated | Hooked | Chained |
 * |-----------|--------|---------|
 * |    No     |   No   |   No    |
 *
 * @par Possible Errors
 * When an error is detected, the handling routine must call
 * WinSetErrorInfo to post the condition.  Error codes for conditions
 * that the handling routine is expected to check include:
 * - PMERR_INV_HDC
 * - PMERR_UNSUPPORTED_ATTR
 * - PMERR_UNSUPPORTED_ATTR_VALUE
 *
 * @par Remarks
 * GreSetGlobalAttribute is GRE-internal and is the generic
 * counterpart of the more specific GreDeviceSetGlobalAttribute.  The
 * engine uses it when it propagates global attribute changes to the
 * driver, for example during GreResetDC or when a new device context
 * is enabled.  The value of a2 follows the same encoding as
 * GreDeviceSetGlobalAttribute.
 *
 * @note Installed in g_tblInternal slot 0x19.  The public macro
 *       GreSetGlobalAttribute(a,b,c,d) expands to Gre32Entry6, so
 *       the handler receives (a1, a2, a3, a4, a5, fnCode); a5 is the
 *       pmddim-inserted placeholder replaced with the instance
 *       pointer.
 */
GRE_STUB_6 (GreIntGetAttributesStub)

/*!
 * @brief Internal GRE handler for GreSetAttributes - set presentation
 *        driver attributes for a primitive type.
 *
 * @param [in] a1         Device context handle.
 * @param [in] a2         Primitive type (lPrimType) whose attributes
 *                        are being set.
 * @param [in] a3         Attribute selector (lAttribute).
 * @param [in] a4         Attribute value mask (flAttrsMask) selecting
 *                        which fields of a5 are valid.
 * @param [in] a5         Pointer to a BUNDLE structure that supplies
 *                        the new attribute values.
 * @param [in] a6         Reserved.  Not described by EDM2.
 * @param [in] fnCode     High-order WORD=flags; low-order
 *                        WORD=NGreSetAttributes.
 *
 * @return BOOLEAN success indicator.
 * @retval TRUE   Attributes accepted.
 * @retval FALSE  Error.
 *
 * @par EDM2 Reference
 * GreSetAttributes (INCL_GRE_DEVSUPPORT, NGre 0x00004218):
 * "GreSetAttributes sets one or more presentation driver attributes
 * for a given primitive type.  The attribute is selected by
 * lPrimType and lAttribute; the flAttrsMask identifies which fields
 * within the bundle are valid."
 *
 * @par Support
 * | Simulated | Hooked | Chained |
 * |-----------|--------|---------|
 * |    No     |   No   |   No    |
 *
 * @par Possible Errors
 * When an error is detected, the handling routine must call
 * WinSetErrorInfo to post the condition.  Error codes for conditions
 * that the handling routine is expected to check include:
 * - PMERR_INV_HDC
 * - PMERR_INV_PRIMITIVE_TYPE
 * - PMERR_UNSUPPORTED_ATTR
 * - PMERR_UNSUPPORTED_ATTR_VALUE
 *
 * @par Remarks
 * GreSetAttributes is GRE-internal and is the generic counterpart of
 * the more specific GreDeviceSetAttributes.  The engine uses it when
 * it propagates a batch of attribute changes to the driver, for
 * example when a SaveDC or RestoreDC moves attributes through the
 * save stack.  A driver that cannot accept an attribute value must
 * reject the call as a whole and leave the previous value in place;
 * partial acceptance is not permitted.
 *
 * @note Installed in g_tblInternal slot 0x18.  The public macro
 *       GreSetAttributes(a,b,c,d,e) expands to Gre32Entry7, so the
 *       handler receives (a1, a2, a3, a4, a5, a6, fnCode); a6 is the
 *       pmddim-inserted placeholder replaced with the instance
 *       pointer.
 */
GRE_STUB_7 (GreIntSetAttributesStub)

/*!
 * @brief Internal GRE handler for GreSetDefaultAttributes - set the
 *        default attributes for a primitive type.
 *
 * @param [in] a1         Device context handle.
 * @param [in] a2         Primitive type (lPrimType) whose default
 *                        attributes are being set.
 * @param [in] a3         Attribute selector (lAttribute).
 * @param [in] a4         Attribute value mask (flAttrsMask) selecting
 *                        which fields of a5 are valid.
 * @param [in] a5         Pointer to a BUNDLE structure that supplies
 *                        the new default attribute values.
 * @param [in] a6         Reserved.  Not described by EDM2.
 * @param [in] fnCode     High-order WORD=flags; low-order
 *                        WORD=NGreSetDefaultAttributes.
 *
 * @return BOOLEAN success indicator.
 * @retval TRUE   Defaults accepted.
 * @retval FALSE  Error.
 *
 * @par EDM2 Reference
 * GreSetDefaultAttributes (INCL_GRE_DEVSUPPORT, NGre 0x0000421C):
 * "GreSetDefaultAttributes sets the default values of one or more
 * presentation driver attributes for a given primitive type.  The
 * defaults take effect for a newly opened device context; existing
 * device contexts keep their current values."
 *
 * @par Support
 * | Simulated | Hooked | Chained |
 * |-----------|--------|---------|
 * |    No     |   No   |   No    |
 *
 * @par Possible Errors
 * When an error is detected, the handling routine must call
 * WinSetErrorInfo to post the condition.  Error codes for conditions
 * that the handling routine is expected to check include:
 * - PMERR_INV_HDC
 * - PMERR_INV_PRIMITIVE_TYPE
 * - PMERR_UNSUPPORTED_ATTR
 * - PMERR_UNSUPPORTED_ATTR_VALUE
 *
 * @par Remarks
 * GreSetDefaultAttributes is GRE-internal and is the write side of
 * the default-attribute protocol whose read side is
 * GreGetDefaultAttributes.  It is called when a driver is enabled or
 * re-enabled and when the user changes default settings through
 * system configuration.  The new defaults do not affect device
 * contexts that are already open; they apply only to contexts opened
 * afterwards.
 *
 * @note Installed in g_tblInternal slot 0x1C.  The public macro
 *       GreSetDefaultAttributes(a,b,c,d) expands to Gre32Entry6, so
 *       the handler receives (a1, a2, a3, a4, a5, fnCode); a5 is the
 *       pmddim-inserted placeholder replaced with the instance
 *       pointer.
 */
GRE_STUB_6 (GreIntSetGlobalAttributeStub)

/*!
 * @brief Internal GRE handler for GreSetBitmapOwner - set the owner of
 *        a bitmap.
 *
 * @param [in] a1         Bitmap handle whose owner is being set.
 * @param [in] a2         New owner identifier (typically a process or
 *                        anchor-block handle).
 * @param [in] a3         Reserved.  Not described by EDM2.
 * @param [in] fnCode     High-order WORD=flags; low-order
 *                        WORD=NGreSetBitmapOwner.
 *
 * @return BOOLEAN success indicator.
 * @retval TRUE   Owner recorded.
 * @retval FALSE  Error.
 *
 * @par EDM2 Reference
 * GreSetBitmapOwner (INCL_GRE_DEVSUPPORT, NGre 0x0000021A):
 * "GreSetBitmapOwner records the owner of the bitmap.  The owner is
 * the process or anchor-block that is responsible for deleting the
 * bitmap when the owner terminates; the engine uses the owner field
 * to clean up orphaned bitmaps during process teardown."
 *
 * @par Support
 * | Simulated | Hooked | Chained |
 * |-----------|--------|---------|
 * |    No     |   No   |   No    |
 *
 * @par Possible Errors
 * When an error is detected, the handling routine must call
 * WinSetErrorInfo to post the condition.  Error codes for conditions
 * that the handling routine is expected to check include:
 * - PMERR_BITMAP_IS_SELECTED
 * - PMERR_HBITMAP_BUSY
 * - PMERR_INV_HBITMAP
 *
 * @par Remarks
 * GreSetBitmapOwner is GRE-internal and is called by the engine when
 * a bitmap is created or transferred between processes.  The owner
 * value is opaque to the driver; the driver stores it and returns
 * it through the matching GreQueryBitmapOwner call.  A bitmap whose
 * owner terminates without first being deleted is destroyed by the
 * engine during process cleanup.
 *
 * @note Installed in g_tblInternal slot 0x1A.  The public macro
 *       GreSetBitmapOwner(a,b) expands to Gre32Entry4, so the
 *       handler receives (a1, a2, a3, fnCode); a3 is the
 *       pmddim-inserted placeholder replaced with the instance
 *       pointer.
 */
GRE_STUB_4 (GreIntSetBitmapOwnerStub)

/*!
 * @brief Internal GRE handler for GreGetDefaultAttributes - retrieve
 *        the default attributes for a primitive type.
 *
 * @param [in]  a1        Device context handle.
 * @param [in]  a2        Primitive type (lPrimType) whose default
 *                        attributes are queried.
 * @param [in]  a3        Attribute selector (lAttribute).
 * @param [out] a4        Pointer to a BUNDLE structure that receives
 *                        the default attribute values.
 * @param [in]  a5        Reserved.  Not described by EDM2.
 * @param [in]  fnCode    High-order WORD=flags; low-order
 *                        WORD=NGreGetDefaultAttributes.
 *
 * @return BOOLEAN success indicator.
 * @retval TRUE   Defaults copied into a4.
 * @retval FALSE  Error.
 *
 * @par EDM2 Reference
 * GreGetDefaultAttributes (INCL_GRE_DEVSUPPORT, NGre 0x0000421B):
 * "GreGetDefaultAttributes returns the default values of one or more
 * presentation driver attributes for a given primitive type.  The
 * defaults are those that apply to a newly opened device context;
 * they are consulted by the engine when an application resets the
 * attributes or when a DC is reopened."
 *
 * @par Support
 * | Simulated | Hooked | Chained |
 * |-----------|--------|---------|
 * |    No     |   No   |   No    |
 *
 * @par Possible Errors
 * When an error is detected, the handling routine must call
 * WinSetErrorInfo to post the condition.  Error codes for conditions
 * that the handling routine is expected to check include:
 * - PMERR_INV_HDC
 * - PMERR_INV_PRIMITIVE_TYPE
 *
 * @par Remarks
 * GreGetDefaultAttributes is GRE-internal.  Unlike
 * GreGetAttributes, which returns the current values, this function
 * returns the values that were established when the device context
 * was opened and that have not been changed since.  The defaults are
 * driver-specific and may depend on the device's capabilities, for
 * example the default line width or the default character mode.
 *
 * @note Installed in g_tblInternal slot 0x1B.  The public macro
 *       GreGetDefaultAttributes(a,b,c,d) expands to Gre32Entry6, so
 *       the handler receives (a1, a2, a3, a4, a5, fnCode); a5 is the
 *       pmddim-inserted placeholder replaced with the instance
 *       pointer.
 */
GRE_STUB_6 (GreIntGetDefaultAttributesStub)

/*!
 * @brief Internal GRE handler for GreSetDefaultAttributes - set the
 *        default attributes for a primitive type.
 *
 * @param [in] a1         Device context handle.
 * @param [in] a2         Primitive type (lPrimType) whose default
 *                        attributes are being set.
 * @param [in] a3         Attribute selector (lAttribute).
 * @param [in] a4         Attribute value mask (flAttrsMask) selecting
 *                        which fields of a5 are valid.
 * @param [in] a5         Pointer to a BUNDLE structure that supplies
 *                        the new default attribute values.
 * @param [in] a6         Reserved.  Not described by EDM2.
 * @param [in] fnCode     High-order WORD=flags; low-order
 *                        WORD=NGreSetDefaultAttributes.
 *
 * @return BOOLEAN success indicator.
 * @retval TRUE   Defaults accepted.
 * @retval FALSE  Error.
 *
 * @par EDM2 Reference
 * GreSetDefaultAttributes (INCL_GRE_DEVSUPPORT, NGre 0x0000421C):
 * "GreSetDefaultAttributes sets the default values of one or more
 * presentation driver attributes for a given primitive type.  The
 * defaults take effect for a newly opened device context; existing
 * device contexts keep their current values."
 *
 * @par Support
 * | Simulated | Hooked | Chained |
 * |-----------|--------|---------|
 * |    No     |   No   |   No    |
 *
 * @par Possible Errors
 * When an error is detected, the handling routine must call
 * WinSetErrorInfo to post the condition.  Error codes for conditions
 * that the handling routine is expected to check include:
 * - PMERR_INV_HDC
 * - PMERR_INV_PRIMITIVE_TYPE
 * - PMERR_UNSUPPORTED_ATTR
 * - PMERR_UNSUPPORTED_ATTR_VALUE
 *
 * @par Remarks
 * GreSetDefaultAttributes is GRE-internal and is the write side of
 * the default-attribute protocol whose read side is
 * GreGetDefaultAttributes.  It is called when a driver is enabled or
 * re-enabled and when the user changes default settings through
 * system configuration.  The new defaults do not affect device
 * contexts that are already open; they apply only to contexts opened
 * afterwards.
 *
 * @note Installed in g_tblInternal slot 0x1C.  The public macro
 *       GreSetDefaultAttributes(a,b,c,d) expands to Gre32Entry6, so
 *       the handler receives (a1, a2, a3, a4, a5, fnCode); a5 is the
 *       pmddim-inserted placeholder replaced with the instance
 *       pointer.
 */
GRE_STUB_6 (GreIntSetDefaultAttributesStub)

/*!
 * @brief Internal GRE handler for GreGetDefaultArcParameters - retrieve
 *        the default arc parameters.
 *
 * @param [in]  a1        Device context handle.
 * @param [out] a2        Pointer to an ARCPARAMS structure that
 *                        receives the default arc parameters.
 * @param [in]  a3        Reserved.  Not described by EDM2.
 * @param [in]  fnCode    High-order WORD=flags; low-order
 *                        WORD=NGreGetDefaultArcParameters.
 *
 * @return BOOLEAN success indicator.
 * @retval TRUE   Defaults copied into a2.
 * @retval FALSE  Error.
 *
 * @par EDM2 Reference
 * GreGetDefaultArcParameters (INCL_GRE_DEVSUPPORT, NGre 0x0000421D):
 * "GreGetDefaultArcParameters returns the default values of the
 * arc parameters for the device context.  The defaults are those
 * that apply to a newly opened device context; they are consulted
 * when the application resets the arc parameters or when the DC is
 * reopened."
 *
 * @par Support
 * | Simulated | Hooked | Chained |
 * |-----------|--------|---------|
 * |    No     |   No   |   No    |
 *
 * @par Possible Errors
 * When an error is detected, the handling routine must call
 * WinSetErrorInfo to post the condition.  Error codes for conditions
 * that the handling routine is expected to check include:
 * - PMERR_INV_HDC
 *
 * @par Remarks
 * GreGetDefaultArcParameters is GRE-internal.  The ARCPARAMS values
 * describe the p, q, r and s parameters that determine the shape of
 * ellipses drawn by GreFullArcxxx and related primitives; the
 * defaults are established by the driver at device open and may be
 * changed by GreSetDefaultArcParameters.  A driver that does not
 * allow applications to change the defaults returns the values
 * established at device open.
 *
 * @note Installed in g_tblInternal slot 0x1D.  The public macro
 *       GreGetDefaultArcParameters(a,b) expands to Gre32Entry4, so
 *       the handler receives (a1, a2, a3, fnCode); a3 is the
 *       pmddim-inserted placeholder replaced with the instance
 *       pointer.
 */
GRE_STUB_4 (GreIntGetDefaultArcParametersStub)

/*!
 * @brief Internal GRE handler for GreSetDefaultArcParameters - set the
 *        default arc parameters.
 *
 * @param [in] a1         Device context handle.
 * @param [in] a2         Pointer to an ARCPARAMS structure supplying
 *                        the new default arc parameters.
 * @param [in] a3         Reserved.  Not described by EDM2.
 * @param [in] fnCode     High-order WORD=flags; low-order
 *                        WORD=NGreSetDefaultArcParameters.
 *
 * @return BOOLEAN success indicator.
 * @retval TRUE   Defaults accepted.
 * @retval FALSE  Error.
 *
 * @par EDM2 Reference
 * GreSetDefaultArcParameters (INCL_GRE_DEVSUPPORT, NGre 0x0000421E):
 * "GreSetDefaultArcParameters sets the default values of the arc
 * parameters for the device context.  The defaults take effect for a
 * newly opened device context; existing device contexts keep their
 * current values."
 *
 * @par Support
 * | Simulated | Hooked | Chained |
 * |-----------|--------|---------|
 * |    No     |   No   |   No    |
 *
 * @par Possible Errors
 * When an error is detected, the handling routine must call
 * WinSetErrorInfo to post the condition.  Error codes for conditions
 * that the handling routine is expected to check include:
 * - PMERR_INV_HDC
 *
 * @par Remarks
 * GreSetDefaultArcParameters is GRE-internal and is the write side
 * of the default-arc-parameters protocol whose read side is
 * GreGetDefaultArcParameters.  The ARCPARAMS values describe the
 * p, q, r and s parameters that determine the shape of ellipses
 * drawn by GreFullArcxxx and related primitives.  The new defaults do
 * not affect device contexts that are already open; they apply only
 * to contexts opened afterwards.
 *
 * @note Installed in g_tblInternal slot 0x1E.  The public macro
 *       GreSetDefaultArcParameters(a,b) expands to Gre32Entry4, so
 *       the handler receives (a1, a2, a3, fnCode); a3 is the
 *       pmddim-inserted placeholder replaced with the instance
 *       pointer.
 */
GRE_STUB_4 (GreIntSetDefaultArcParametersStub)

/*!
 * @brief Internal GRE handler for GreGetDefaultViewingLimits - retrieve
 *        the default viewing limits.
 *
 * @param [in]  a1        Device context handle.
 * @param [out] a2        Pointer to a RECTL structure that receives
 *                        the default viewing limits.
 * @param [in]  a3        Reserved.  Not described by EDM2.
 * @param [in]  fnCode    High-order WORD=flags; low-order
 *                        WORD=NGreGetDefaultViewingLimits.
 *
 * @return BOOLEAN success indicator.
 * @retval TRUE   Defaults copied into a2.
 * @retval FALSE  Error.
 *
 * @par EDM2 Reference
 * GreGetDefaultViewingLimits (INCL_GRE_DEVSUPPORT, NGre 0x0000421F):
 * "GreGetDefaultViewingLimits returns the default viewing limits for
 * the device context.  Viewing limits constrain the area of the page
 * onto which primitives can be drawn; the defaults are those that
 * apply to a newly opened device context."
 *
 * @par Support
 * | Simulated | Hooked | Chained |
 * |-----------|--------|---------|
 * |    No     |   No   |   No    |
 *
 * @par Possible Errors
 * When an error is detected, the handling routine must call
 * WinSetErrorInfo to post the condition.  Error codes for conditions
 * that the handling routine is expected to check include:
 * - PMERR_INV_HDC
 *
 * @par Remarks
 * GreGetDefaultViewingLimits is GRE-internal.  The viewing limits
 * returned are the values that apply when a device context is opened
 * and that GreSetDefaultViewingLimits may have changed.  When the
 * limits are not set, the engine returns the infinite rectangle
 * (xLeft = 0x7FFFFFFF, xRight = -0x7FFFFFFF and analogously for the
 * vertical coordinates), which means that no clipping is applied to
 * the page boundary.
 *
 * @note Installed in g_tblInternal slot 0x1F.  The public macro
 *       GreGetDefaultViewingLimits(a,b) expands to Gre32Entry4, so
 *       the handler receives (a1, a2, a3, fnCode); a3 is the
 *       pmddim-inserted placeholder replaced with the instance
 *       pointer.
 */
GRE_STUB_4 (GreIntGetDefaultViewingLimitsStub)

/*!
 * @brief Internal GRE handler for GreSetDefaultViewingLimits - set the
 *        default viewing limits.
 *
 * @param [in] a1         Device context handle.
 * @param [in] a2         Pointer to a RECTL structure supplying the
 *                        new default viewing limits.
 * @param [in] a3         Reserved.  Not described by EDM2.
 * @param [in] fnCode     High-order WORD=flags; low-order
 *                        WORD=NGreSetDefaultViewingLimits.
 *
 * @return BOOLEAN success indicator.
 * @retval TRUE   Defaults accepted.
 * @retval FALSE  Error.
 *
 * @par EDM2 Reference
 * GreSetDefaultViewingLimits (INCL_GRE_DEVSUPPORT, NGre 0x00004220):
 * "GreSetDefaultViewingLimits sets the default viewing limits for
 * the device context.  Viewing limits constrain the area of the page
 * onto which primitives can be drawn; the defaults take effect for a
 * newly opened device context, while existing contexts keep their
 * current values."
 *
 * @par Support
 * | Simulated | Hooked | Chained |
 * |-----------|--------|---------|
 * |    No     |   No   |   No    |
 *
 * @par Possible Errors
 * When an error is detected, the handling routine must call
 * WinSetErrorInfo to post the condition.  Error codes for conditions
 * that the handling routine is expected to check include:
 * - PMERR_INV_HDC
 *
 * @par Remarks
 * GreSetDefaultViewingLimits is GRE-internal and is the write side
 * of the default-viewing-limits protocol whose read side is
 * GreGetDefaultViewingLimits.  Passing an inverted rectangle
 * (xLeft greater than xRight, or yBottom greater than yTop) restores
 * the infinite default, meaning that no clipping is applied at the
 * page boundary.  The new defaults apply only to contexts opened
 * afterwards.
 *
 * @note Installed in g_tblInternal slot 0x20.  The public macro
 *       GreSetDefaultViewingLimits(a,b) expands to Gre32Entry4, so
 *       the handler receives (a1, a2, a3, fnCode); a3 is the
 *       pmddim-inserted placeholder replaced with the instance
 *       pointer.
 */
GRE_STUB_4 (GreIntSetDefaultViewingLimitsStub)

/*!
 * @brief Internal GRE handler for GreInitializeAttributes - initialize
 *        the attribute state of a device context.
 *
 * @param [in] a1         Device context handle.
 * @param [in] a2         Option flags selecting which attribute
 *                        groups are initialized.
 * @param [in] a3         Reserved.  Not described by EDM2.
 * @param [in] fnCode     High-order WORD=flags; low-order
 *                        WORD=NGreInitializeAttributes.
 *
 * @return BOOLEAN success indicator.
 * @retval TRUE   Attributes initialized.
 * @retval FALSE  Error.
 *
 * @par EDM2 Reference
 * GreInitializeAttributes (INCL_GRE_DEVSUPPORT, NGre 0x00004221):
 * "GreInitializeAttributes initializes the attribute state of the
 * device context to the driver's default values.  The function is
 * called when a device context is opened or reopened, and it is
 * distinct from GreResetDC in that it touches only attributes and
 * not the clip region or the current position."
 *
 * @par Support
 * | Simulated | Hooked | Chained |
 * |-----------|--------|---------|
 * |    No     |   No   |   No    |
 *
 * @par Possible Errors
 * When an error is detected, the handling routine must call
 * WinSetErrorInfo to post the condition.  Error codes for conditions
 * that the handling routine is expected to check include:
 * - PMERR_INV_HDC
 *
 * @par Remarks
 * GreInitializeAttributes is GRE-internal.  The engine invokes it
 * immediately after a driver has been enabled for a device context,
 * before any application-visible drawing call.  The defaults
 * installed are those returned by GreGetDefaultAttributes; the
 * function does not consult GreGetDefaultArcParameters or
 * GreGetDefaultViewingLimits, which are initialized separately by
 * their own default protocols.
 *
 * @note Installed in g_tblInternal slot 0x21.  The public macro
 *       GreInitializeAttributes(a,b) expands to Gre32Entry4, so the
 *       handler receives (a1, a2, a3, fnCode); a3 is the
 *       pmddim-inserted placeholder replaced with the instance
 *       pointer.
 */
GRE_STUB_4 (GreIntInitializeAttributesStub)

/*!
 * @brief Internal GRE handler for GreDeleteSetId - delete a set
 *        identifier from the device context.
 *
 * @param [in] a1         Device context handle.
 * @param [in] a2         Locale identifier (LCID) of the set whose
 *                        identifier is to be deleted.
 * @param [in] a3         Reserved.  Not described by EDM2.
 * @param [in] fnCode     High-order WORD=flags; low-order
 *                        WORD=NGreDeleteSetId.
 *
 * @return BOOLEAN success indicator.
 * @retval TRUE   Set identifier deleted.
 * @retval FALSE  Error.
 *
 * @par EDM2 Reference
 * GreDeleteSetId (INCL_GRE_SETID, NGre 0x00004222):
 * "GreDeleteSetId removes the set identifier associated with the
 * given locale identifier from the device context.  The set
 * identifier is created by GreQuerySetIds or by font realization and
 * is used to group related code-page or glyph information."
 *
 * @par Support
 * | Simulated | Hooked | Chained |
 * |-----------|--------|---------|
 * |    No     |   No   |   No    |
 *
 * @par Possible Errors
 * When an error is detected, the handling routine must call
 * WinSetErrorInfo to post the condition.  Error codes for conditions
 * that the handling routine is expected to check include:
 * - PMERR_COORDINATE_OVERFLOW
 * - PMERR_DEV_FUNC_NOT_INSTALLED
 * - PMERR_HDC_BUSY
 * - PMERR_INSUFFICIENT_MEMORY
 * - PMERR_INV_CODEPAGE
 * - PMERR_SETID_NOT_FOUND
 *
 * @par Remarks
 * GreDeleteSetId is GRE-internal and is called by the engine when a
 * locale is no longer needed, for example when the application
 * switches to a different code page or closes the DC.  Deleting a
 * set identifier that is not present is not an error: the engine
 * must accept the call and return TRUE so that teardown can proceed
 * even when the application never created the set in the first
 * place.  The set identifier itself is opaque to the driver.
 *
 * @note Installed in g_tblInternal slot 0x22.  The public macro
 *       GreDeleteSetId(a,b) expands to Gre32Entry4, so the handler
 *       receives (a1, a2, a3, fnCode); a3 is the pmddim-inserted
 *       placeholder replaced with the instance pointer.
 */
GRE_STUB_4 (GreIntDeleteSetIdStub)

/*!
 * @brief Internal GRE handler for GreQueryNumberSetIds - retrieve the
 *        number of set identifiers currently present in the device
 *        context.
 *
 * @param [in] a1         Device context handle.
 * @param [in] a2         Set type selector (lType) restricting the
 *                        count to a particular class of set
 *                        identifiers, or 0 to count all sets.
 * @param [in] a3         Reserved.  Not described by EDM2.
 * @param [in] fnCode     High-order WORD=flags; low-order
 *                        WORD=NGreQueryNumberSetIds.
 *
 * @return LONG number of set identifiers, or negative on error.
 * @retval >=0  Number of matching set identifiers.
 * @retval <0   Error.
 *
 * @par EDM2 Reference
 * GreQueryNumberSetIds (INCL_GRE_SETID, NGre 0x00004223):
 * "GreQueryNumberSetIds returns the number of set identifiers
 * present in the device context.  The count may be restricted to a
 * particular class of sets through the lType parameter; passing 0
 * counts all sets."
 *
 * @par Support
 * | Simulated | Hooked | Chained |
 * |-----------|--------|---------|
 * |    No     |   No   |   No    |
 *
 * @par Possible Errors
 * When an error is detected, the handling routine must call
 * WinSetErrorInfo to post the condition.  Error codes for conditions
 * that the handling routine is expected to check include:
 * - PMERR_HDC_BUSY
 * - PMERR_INV_HDC
 * - PMERR_INV_SETID
 * - PMERR_INV_SETID_TYPE
 *
 * @par Remarks
 * GreQueryNumberSetIds is GRE-internal and is the standard two-call
 * idiom's first half: the caller invokes it to learn how large a
 * buffer to allocate before calling GreQuerySetIds to enumerate the
 * identifiers themselves.  The count reflects only sets that the
 * driver currently tracks; a driver that does not implement sets at
 * all returns 0 and accepts the enumeration call with an empty
 * result.
 *
 * @note Installed in g_tblInternal slot 0x23.  The public macro
 *       GreQueryNumberSetIds(a,b) expands to Gre32Entry4, so the
 *       handler receives (a1, a2, a3, fnCode); a3 is the
 *       pmddim-inserted placeholder replaced with the instance
 *       pointer.
 */
GRE_STUB_4 (GreIntQueryNumberSetIdsStub)

/*!
 * @brief Internal GRE handler for GreQuerySetIds - enumerate the set
 *        identifiers currently present in the device context.
 *
 * @param [in]  a1        Device context handle.
 * @param [in]  a2        Maximum number of set identifiers to return.
 * @param [out] a3        Pointer to an array of LONG values that
 *                        receives the set types, or NULL when only a
 *                        count is requested.
 * @param [out] a4        Pointer to a STRING that receives the set
 *                        names, or NULL when only a count is
 *                        requested.
 * @param [out] a5        Pointer to a LCID that receives the locale
 *                        identifiers, or NULL when only a count is
 *                        requested.
 * @param [in]  a6        Option flags (lOptions) selecting the
 *                        interpretation of the output arrays.
 * @param [in]  a7        Reserved.  Not described by EDM2.
 * @param [in]  fnCode    High-order WORD=flags; low-order
 *                        WORD=NGreQuerySetIds.
 *
 * @return BOOLEAN success indicator.
 * @retval TRUE   Enumeration completed.
 * @retval FALSE  Error.
 *
 * @par EDM2 Reference
 * GreQuerySetIds (INCL_GRE_SETID, NGre 0x00004224):
 * "GreQuerySetIds enumerates the set identifiers currently present
 * in the device context.  The caller supplies parallel arrays for
 * set types, set names and locale identifiers; the function fills as
 * many entries as fit in the buffer and reports the number written
 * through the array elements themselves."
 *
 * @par Support
 * | Simulated | Hooked | Chained |
 * |-----------|--------|---------|
 * |    No     |   No   |   No    |
 *
 * @par Possible Errors
 * When an error is detected, the handling routine must call
 * WinSetErrorInfo to post the condition.  Error codes for conditions
 * that the handling routine is expected to check include:
 * - PMERR_HDC_BUSY
 * - PMERR_INV_HDC
 * - PMERR_INV_LENGTH_OR_COUNT
 * - PMERR_INV_SETID
 * - PMERR_INV_SETID_TYPE
 *
 * @par Remarks
 * GreQuerySetIds is GRE-internal and is the second half of the
 * two-call idiom begun by GreQueryNumberSetIds.  The three output
 * arrays are parallel: entry i of a3, a4 and a5 describe the same
 * set identifier.  A driver may pass NULL for any of the three
 * arrays to suppress that particular output; the enumeration then
 * reports only the remaining fields for each entry.  The option
 * flags in a6 select whether set names are returned as single-byte
 * or double-byte strings.
 *
 * @note Installed in g_tblInternal slot 0x24.  The public macro
 *       GreQuerySetIds(a,b,c,d,e,f) expands to Gre32Entry8, so the
 *       handler receives (a1, a2, a3, a4, a5, a6, a7, fnCode); a7
 *       is the pmddim-inserted placeholder replaced with the
 *       instance pointer.
 */
GRE_STUB_8 (GreIntQuerySetIdsStub)

/*!
 * @brief Internal GRE handler for GreQueryBitmapHandle - retrieve a
 *        bitmap handle given its locale identifier.
 *
 * @param [in] a1         Device context handle.
 * @param [in] a2         Locale identifier (LCID) associated with
 *                        the bitmap.
 * @param [in] a3         Reserved.  Not described by EDM2.
 * @param [in] fnCode     High-order WORD=flags; low-order
 *                        WORD=NGreQueryBitmapHandle.
 *
 * @return HBITMAP handle associated with the locale identifier, or
 *         NULL when no bitmap is associated.
 * @retval non-NULL  Handle of the bitmap.
 * @retval NULL      No bitmap associated with a2, or error.
 *
 * @par EDM2 Reference
 * GreQueryBitmapHandle (INCL_GRE_LCID, NGre 0x00000225):
 * "GreQueryBitmapHandle returns the bitmap handle associated with
 * the given locale identifier.  The association is established by
 * GreSetBitmapID and is used by the engine when a bitmap must be
 * located from its locale rather than from its handle."
 *
 * @par Support
 * | Simulated | Hooked | Chained |
 * |-----------|--------|---------|
 * |    No     |   No   |   No    |
 *
 * @par Possible Errors
 * When an error is detected, the handling routine must call
 * WinSetErrorInfo to post the condition.  Error codes for conditions
 * that the handling routine is expected to check include:
 * - PMERR_BITMAP_NOT_SELECTED
 * - PMERR_HDC_BUSY
 * - PMERR_INV_HDC
 * - PMERR_INV_SETID
 *
 * @par Remarks
 * GreQueryBitmapHandle is GRE-internal and is the read side of the
 * bitmap-ID protocol whose write side is GreSetBitmapID.  The
 * mapping is many-to-one in the sense that several bitmaps may
 * share a locale identifier, but the engine treats the identifier
 * as unique within a device context, so a query returns at most one
 * handle.  When no bitmap is associated with a2 the function
 * returns NULL and does not post an error.
 *
 * @note Installed in g_tblInternal slot 0x25.  The public macro
 *       GreQueryBitmapHandle(a,b) expands to Gre32Entry4, so the
 *       handler receives (a1, a2, a3, fnCode); a3 is the
 *       pmddim-inserted placeholder replaced with the instance
 *       pointer.
 */
GRE_STUB_4 (GreIntQueryBitmapHandleStub)

/*!
 * @brief Internal GRE handler for GreSetBitmapID - associate a bitmap
 *        with a locale identifier.
 *
 * @param [in] a1         Device context handle.
 * @param [in] a2         Bitmap handle to associate.
 * @param [in] a3         Locale identifier (LCID) to associate with
 *                        the bitmap.
 * @param [in] a4         Reserved.  Not described by EDM2.
 * @param [in] fnCode     High-order WORD=flags; low-order
 *                        WORD=NGreSetBitmapID.
 *
 * @return BOOLEAN success indicator.
 * @retval TRUE   Association stored.
 * @retval FALSE  Error.
 *
 * @par EDM2 Reference
 * GreSetBitmapID (INCL_GRE_LCID, NGre 0x00004226):
 * "GreSetBitmapID associates a bitmap with a locale identifier.
 * The association is used by the engine when a bitmap must be
 * located from its locale rather than from its handle, and it is
 * consulted by GreQueryBitmapHandle to return the bitmap handle for
 * a given locale."
 *
 * @par Support
 * | Simulated | Hooked | Chained |
 * |-----------|--------|---------|
 * |    No     |   No   |   No    |
 *
 * @par Possible Errors
 * When an error is detected, the handling routine must call
 * WinSetErrorInfo to post the condition.  Error codes for conditions
 * that the handling routine is expected to check include:
 * - PMERR_BITMAP_IS_SELECTED
 * - PMERR_HBITMAP_BUSY
 * - PMERR_HDC_BUSY
 * - PMERR_INV_HBITMAP
 * - PMERR_INV_HDC
 *
 * @par Remarks
 * GreSetBitmapID is GRE-internal and is the write side of the
 * bitmap-ID protocol whose read side is GreQueryBitmapHandle.  The
 * association is per-DC: the same bitmap may be associated with
 * different locale identifiers in different device contexts, and
 * closing the DC removes the association.  When a bitmap is already
 * associated with a different locale identifier in the same DC, the
 * new association replaces the old one.
 *
 * @note Installed in g_tblInternal slot 0x26.  The public macro
 *       GreSetBitmapID(a,b,c) expands to Gre32Entry5, so the handler
 *       receives (a1, a2, a3, a4, fnCode); a4 is the pmddim-inserted
 *       placeholder replaced with the instance pointer.
 */
GRE_STUB_5 (GreIntSetBitmapIDStub)

/*!
 * @brief Internal GRE handler for GreCopyDCLoadData - copy device-
 *        context load data from one DC to another.
 *
 * @param [in] a1         Destination device context handle.
 * @param [in] a2         Command (lCmd) selecting which load data is
 *                        copied and how.
 * @param [in] a3         Source device context handle.
 * @param [in] a4         Reserved.  Not described by EDM2.
 * @param [in] fnCode     High-order WORD=flags; low-order
 *                        WORD=NGreCopyDCLoadData.
 *
 * @return BOOLEAN success indicator.
 * @retval TRUE   Data copied.
 * @retval FALSE  Error.
 *
 * @par EDM2 Reference
 * GreCopyDCLoadData (INCL_GRE_LCID, NGre 0x00004227):
 * "GreCopyDCLoadData copies the font load data of a source device
 * context into a destination device context.  The command parameter
 * selects whether only the load data, only the realized fonts, or
 * both are copied.  The function is used by the spooler when a job
 * is redirected from one printer to another."
 *
 * @par Support
 * | Simulated | Hooked | Chained |
 * |-----------|--------|---------|
 * |    No     |   No   |   No    |
 *
 * @par Possible Errors
 * When an error is detected, the handling routine must call
 * WinSetErrorInfo to post the condition.  Error codes for conditions
 * that the handling routine is expected to check include:
 * - PMERR_FONT_NOT_LOADED
 * - PMERR_KERNING_NOT_SUPPORTED
 *
 * @par Remarks
 * GreCopyDCLoadData is GRE-internal.  It is the fast path by which
 * the engine avoids re-resolving fonts when a job is redirected:
 * instead of re-enumerating the source DC's fonts and realizing them
 * in the destination DC one by one, the engine copies the whole load
 * data block in one call.  The command in a2 selects the scope; a
 * driver that does not implement a particular command must return
 * FALSE so that the engine can fall back to the slow path.
 *
 * @note Installed in g_tblInternal slot 0x27.  The public macro
 *       GreCopyDCLoadData(a,b,c) expands to Gre32Entry5, so the
 *       handler receives (a1, a2, a3, a4, fnCode); a4 is the
 *       pmddim-inserted placeholder replaced with the instance
 *       pointer.
 */
GRE_STUB_5 (GreIntCopyDCLoadDataStub)

/*!
 * @brief Internal GRE handler for GreQuerySetIdUsage - report whether
 *        a locale identifier is currently in use.
 *
 * @param [in] a1         Device context handle.
 * @param [in] a2         Locale identifier (LCID) whose usage is
 *                        queried.
 * @param [in] a3         Reserved.  Not described by EDM2.
 * @param [in] fnCode     High-order WORD=flags; low-order
 *                        WORD=NGreQuerySetIdUsage.
 *
 * @return LONG usage indicator, or negative on error.
 * @retval >0   The locale identifier is in use.
 * @retval 0    The locale identifier is not in use.
 * @retval <0   Error.
 *
 * @par EDM2 Reference
 * GreQuerySetIdUsage (INCL_GRE_SETID, NGre 0x00004228):
 * "GreQuerySetIdUsage reports whether a given locale identifier is
 * currently used by any set identifier of the device context.  The
 * function is used by the engine before deleting a set to decide
 * whether other resources still depend on it."
 *
 * @par Support
 * | Simulated | Hooked | Chained |
 * |-----------|--------|---------|
 * |    No     |   No   |   No    |
 *
 * @par Possible Errors
 * When an error is detected, the handling routine must call
 * WinSetErrorInfo to post the condition.  Error codes for conditions
 * that the handling routine is expected to check include:
 * - PMERR_HDC_BUSY
 * - PMERR_INV_HDC
 * - PMERR_INV_SETID
 * - PMERR_INV_SETID_TYPE
 *
 * @par Remarks
 * GreQuerySetIdUsage is GRE-internal.  The function returns a
 * positive value when the locale identifier is referenced by at
 * least one set identifier of the device context, and 0 when it is
 * free for deletion.  The exact numeric value above 0 is driver-
 * specific and may encode a count of references, a bit mask of
 * referrers or simply 1; the engine only tests for non-zero.
 *
 * @note Installed in g_tblInternal slot 0x28.  The public macro
 *       GreQuerySetIdUsage(a,b) expands to Gre32Entry4, so the
 *       handler receives (a1, a2, a3, fnCode); a3 is the
 *       pmddim-inserted placeholder replaced with the instance
 *       pointer.
 */
GRE_STUB_4 (GreIntQuerySetIdUsageStub)

/*!
 * @brief Internal GRE handler for GreQueryFullFontFileDescriptions -
 *        retrieve the full descriptor set of a font file.
 *
 * @param [in]  a1        Pointer to a zero-terminated string giving
 *                        the font file name.
 * @param [out] a2        Pointer to a ULONG that receives the number
 *                        of font descriptors available in the file,
 *                        or NULL to query only the count.
 * @param [out] a3        Pointer to a buffer that receives the font
 *                        descriptors, or NULL when a2 is NULL.
 * @param [out] a4        Pointer to a LONG that receives the buffer
 *                        size required, or NULL to skip the size
 *                        output.
 * @param [in]  a5        Reserved.  Not described by EDM2.
 * @param [in]  fnCode    High-order WORD=flags; low-order
 *                        WORD=NGreQueryFullFontFileDescriptions.
 *
 * @return ULONG result.
 * @retval non-zero  Query accepted.
 * @retval 0         Error.
 *
 * @par EDM2 Reference
 * GreQueryFullFontFileDescriptions (INCL_GRE_FONTS, NGre 0x0000022B):
 * "GreQueryFullFontFileDescriptions returns the full set of font
 * descriptors contained in a font file.  The caller supplies a font
 * file name and receives the count of descriptors together with the
 * descriptor data itself.  The full form differs from
 * GreQueryFontFileDescriptions in that every descriptor is
 * returned, including those that the engine would normally filter
 * out."
 *
 * @par Support
 * | Simulated | Hooked | Chained |
 * |-----------|--------|---------|
 * |    No     |   No   |   No    |
 *
 * @par Possible Errors
 * When an error is detected, the handling routine must call
 * WinSetErrorInfo to post the condition.  Error codes for conditions
 * that the handling routine is expected to check include:
 * - PMERR_BASE_ERROR
 * - PMERR_INV_FONT_FILE_DATA
 *
 * @par Remarks
 * GreQueryFullFontFileDescriptions is GRE-internal.  The function is
 * used by the engine when it scans the installed font files at
 * startup, before any device context is opened and before the
 * per-DC font resources are available.  The two-call idiom is
 * standard: first call with a3 NULL to learn how large a buffer is
 * needed, second call with a3 pointing at the allocated buffer.
 *
 * @note Installed in g_tblInternal slot 0x2B.  The public macro
 *       GreQueryFullFontFileDescriptions(a,b,c,d) expands to
 *       Gre32Entry6, so the handler receives (a1, a2, a3, a4, a5,
 *       fnCode); a5 is the pmddim-inserted placeholder replaced with
 *       the instance pointer.
 */
GRE_STUB_6 (GreIntQueryFullFontFileDescriptionsStub)

/*!
 * @brief Internal GRE handler for GreQueryLogicalFont - retrieve the
 *        logical font description associated with a name and locale.
 *
 * @param [in]  a1        Device context handle.
 * @param [in]  a2        Locale identifier (LCID) of the logical
 *                        font.
 * @param [out] a3        Pointer to a STRING that receives the
 *                        logical font name, or NULL to skip the name
 *                        output.
 * @param [out] a4        Pointer to a FATTRS structure that receives
 *                        the font attributes, or NULL to skip the
 *                        attribute output.
 * @param [in]  a5        Option flags (lOptions) selecting the
 *                        interpretation of the output.
 * @param [in]  a6        Reserved.  Not described by EDM2.
 * @param [in]  fnCode    High-order WORD=flags; low-order
 *                        WORD=NGreQueryLogicalFont.
 *
 * @return BOOLEAN success indicator.
 * @retval TRUE   Font description returned.
 * @retval FALSE  Error.
 *
 * @par EDM2 Reference
 * GreQueryLogicalFont (INCL_GRE_FONTS, NGre 0x0000422C):
 * "GreQueryLogicalFont returns the logical font description that
 * was created by GreCreateLogicalFont for the given name and locale.
 * The caller supplies the locale and, optionally, the name, and
 * receives the name and the FATTRS structure that together identify
 * the logical font."
 *
 * @par Support
 * | Simulated | Hooked | Chained |
 * |-----------|--------|---------|
 * |    No     |   No   |   No    |
 *
 * @par Possible Errors
 * When an error is detected, the handling routine must call
 * WinSetErrorInfo to post the condition.  Error codes for conditions
 * that the handling routine is expected to check include:
 * - PMERR_BASE_ERROR
 * - PMERR_DEV_FUNC_NOT_INSTALLED
 * - PMERR_HDC_BUSY
 * - PMERR_INV_CODEPAGE
 * - PMERR_INV_COORDINATE
 * - PMERR_INV_FONT_FILE_DATA
 * - PMERR_INV_HDC
 * - PMERR_INV_LENGTH_OR_COUNT
 *
 * @par Remarks
 * GreQueryLogicalFont is GRE-internal.  The FATTRS structure
 * returned in a4 is the same structure that GreCreateLogicalFont
 * accepted when the logical font was created; the function is
 * therefore the read side of that creation call.  A driver that
 * does not cache logical font descriptions can chain to the engine
 * default, which maintains the logical font table centrally.
 *
 * @note Installed in g_tblInternal slot 0x2C.  The public macro
 *       GreQueryLogicalFont(a,b,c,d,e) expands to Gre32Entry7, so
 *       the handler receives (a1, a2, a3, a4, a5, a6, fnCode); a6
 *       is the pmddim-inserted placeholder replaced with the
 *       instance pointer.
 */
GRE_STUB_7 (GreIntQueryLogicalFontStub)

/*!
 * @brief Internal GRE handler for GreCreateLogicalFont - create a
 *        logical font in the device context.
 *
 * @param [in] a1         Device context handle.
 * @param [in] a2         Locale identifier (LCID) of the logical
 *                        font.
 * @param [in] a3         Pointer to a STRING giving the logical font
 *                        name.
 * @param [in] a4         Pointer to a FATTRS structure describing
 *                        the font attributes.
 * @param [in] a5         Reserved.  Not described by EDM2.
 * @param [in] fnCode     High-order WORD=flags; low-order
 *                        WORD=NGreCreateLogicalFont.
 *
 * @return BOOLEAN success indicator.
 * @retval TRUE   Logical font created.
 * @retval FALSE  Error.
 *
 * @par EDM2 Reference
 * GreCreateLogicalFont (INCL_GRE_FONTS, NGre 0x0000422D):
 * "GreCreateLogicalFont creates a logical font in the device
 * context.  The font is identified by the combination of the
 * locale identifier and the name string, and is described by the
 * FATTRS structure.  The created font can later be selected with
 * GreSetAttributes and queried with GreQueryLogicalFont."
 *
 * @par Support
 * | Simulated | Hooked | Chained |
 * |-----------|--------|---------|
 * |    No     |   No   |   No    |
 *
 * @par Possible Errors
 * When an error is detected, the handling routine must call
 * WinSetErrorInfo to post the condition.  Error codes for conditions
 * that the handling routine is expected to check include:
 * - PMERR_BASE_ERROR
 * - PMERR_DEV_FUNC_NOT_INSTALLED
 * - PMERR_HDC_BUSY
 * - PMERR_INSUFFICIENT_MEMORY
 * - PMERR_INV_CODEPAGE
 * - PMERR_INV_COORDINATE
 * - PMERR_INV_FONT_FILE_DATA
 * - PMERR_INV_HDC
 * - PMERR_INV_LENGTH_OR_COUNT
 *
 * @par Remarks
 * GreCreateLogicalFont is GRE-internal and is the write side of the
 * logical-font protocol whose read side is GreQueryLogicalFont.  The
 * function does not realize the font: it only records the name,
 * locale and attributes in the DC's logical font table.  Realization
 * is performed separately by GreRealizeFont when the font is first
 * selected into the DC.  Creating a logical font with a name that
 * already exists in the same locale replaces the old entry.
 *
 * @note Installed in g_tblInternal slot 0x2D.  The public macro
 *       GreCreateLogicalFont(a,b,c,d) expands to Gre32Entry6, so the
 *       handler receives (a1, a2, a3, a4, a5, fnCode); a5 is the
 *       pmddim-inserted placeholder replaced with the instance
 *       pointer.
 */
GRE_STUB_6 (GreIntCreateLogicalFontStub)

/*!
 * @brief Internal GRE handler for GreLoadFont - load a font file into
 *        the presentation driver.
 *
 * @param [in] a1         Pointer to a zero-terminated string giving
 *                        the font file name to load.
 * @param [in] a2         Reserved.  Not described by EDM2.
 * @param [in] fnCode     High-order WORD=flags; low-order
 *                        WORD=NGreLoadFont.
 *
 * @return BOOLEAN success indicator.
 * @retval TRUE   Font file loaded.
 * @retval FALSE  Error.
 *
 * @par EDM2 Reference
 * GreLoadFont (INCL_GRE_FONTS, NGre 0x0000022E):
 * "GreLoadFont loads a font file into the presentation driver.  The
 * font file is identified by its name; after the call the fonts
 * contained in the file are available to the driver until the file
 * is unloaded with GreUnloadFont."
 *
 * @par Support
 * | Simulated | Hooked | Chained |
 * |-----------|--------|---------|
 * |    No     |   No   |   No    |
 *
 * @par Possible Errors
 * When an error is detected, the handling routine must call
 * WinSetErrorInfo to post the condition.  Error codes for conditions
 * that the handling routine is expected to check include:
 * - PMERR_BASE_ERROR
 * - PMERR_INSUFFICIENT_MEMORY
 * - PMERR_INV_FONT_FILE_DATA
 *
 * @par Remarks
 * GreLoadFont is GRE-internal and is the counterpart of
 * GreUnloadFont.  The call is made by the engine when the application
 * asks to load a font file explicitly through GpiLoadFonts.  Loading
 * a font file that is already loaded is not an error; the driver
 * must accept the call and return TRUE so that refcounts stay
 * consistent.  The font file is referenced by name rather than by
 * handle; the driver is expected to resolve the name against its
 * search path.
 *
 * @note Installed in g_tblInternal slot 0x2E.  The public macro
 *       GreLoadFont(a) expands to Gre32Entry3, so the handler
 *       receives (a1, a2, fnCode); a2 is the pmddim-inserted
 *       placeholder replaced with the instance pointer.
 */
GRE_STUB_3 (GreIntLoadFontStub)

/*!
 * @brief Internal GRE handler for GreUnloadFont - unload a font file
 *        from the presentation driver.
 *
 * @param [in] a1         Pointer to a zero-terminated string giving
 *                        the font file name to unload.
 * @param [in] a2         Reserved.  Not described by EDM2.
 * @param [in] fnCode     High-order WORD=flags; low-order
 *                        WORD=NGreUnloadFont.
 *
 * @return BOOLEAN success indicator.
 * @retval TRUE   Font file unloaded.
 * @retval FALSE  Error.
 *
 * @par EDM2 Reference
 * GreUnloadFont (INCL_GRE_FONTS, NGre 0x0000022F):
 * "GreUnloadFont unloads a font file that was previously loaded with
 * GreLoadFont.  After the call the fonts contained in the file are
 * no longer available to the driver unless they are still referenced
 * by an open device context."
 *
 * @par Support
 * | Simulated | Hooked | Chained |
 * |-----------|--------|---------|
 * |    No     |   No   |   No    |
 *
 * @par Possible Errors
 * When an error is detected, the handling routine must call
 * WinSetErrorInfo to post the condition.  Error codes for conditions
 * that the handling routine is expected to check include:
 * - PMERR_BASE_ERROR
 * - PMERR_FONT_FILE_NOT_LOADED
 *
 * @par Remarks
 * GreUnloadFont is GRE-internal and is the counterpart of
 * GreLoadFont.  The call is made by the engine when the application
 * asks to unload a font file through GpiUnloadFonts.  Unloading a
 * font file that is not loaded is not an error; the driver must
 * accept the call and return TRUE.  A font file that is still
 * referenced by an open device context may remain loaded internally
 * until the last reference is released; the driver may therefore
 * defer the actual unload, but must report success to the engine.
 *
 * @note Installed in g_tblInternal slot 0x2F.  The public macro
 *       GreUnloadFont(a) expands to Gre32Entry3, so the handler
 *       receives (a1, a2, fnCode); a2 is the pmddim-inserted
 *       placeholder replaced with the instance pointer.
 */
GRE_STUB_3 (GreIntUnloadFontStub)

/*!
 * @brief Internal GRE handler for GreQueryFonts - enumerate the fonts
 *        available to the presentation driver.
 *
 * @param [in]  a1        Device context handle.
 * @param [in]  a2        Option flags (lOptions) selecting the subset
 *                        of fonts to enumerate.
 * @param [in]  a3        Pointer to a face-name string, or NULL to
 *                        enumerate fonts of all faces.
 * @param [out] a4        Pointer to an array of FONTMETRICS that
 *                        receives the fonts, or NULL to query only the
 *                        count.
 * @param [in]  a5        Number of FONTMETRICS elements available at
 *                        a4, or 0 when a4 is NULL.
 * @param [out] a6        Pointer to a LONG that receives the count of
 *                        matching fonts, or NULL to skip the count
 *                        output.
 * @param [in]  a7        Reserved.  Not described by EDM2.
 * @param [in]  fnCode    High-order WORD=flags; low-order
 *                        WORD=NGreQueryFonts.
 *
 * @return LONG result.
 * @retval >=0  Number of matching fonts.
 * @retval <0   Error.
 *
 * @par EDM2 Reference
 * GreQueryFonts (INCL_GRE_FONTS, NGre 0x00004230):
 * "GreQueryFonts enumerates the fonts available to the presentation
 * driver.  The caller may restrict the enumeration by face name and
 * by option flags; the function returns the count of matching fonts
 * and, when a buffer is supplied, the metrics of each font."
 *
 * @par Support
 * | Simulated | Hooked | Chained |
 * |-----------|--------|---------|
 * |    No     |   No   |   No    |
 *
 * @par Possible Errors
 * When an error is detected, the handling routine must call
 * WinSetErrorInfo to post the condition.  Error codes for conditions
 * that the handling routine is expected to check include:
 * - PMERR_COORDINATE_OVERFLOW
 * - PMERR_DEV_FUNC_NOT_INSTALLED
 * - PMERR_HDC_BUSY
 *
 * @par Remarks
 * GreQueryFonts is GRE-internal and is the engine-side counterpart of
 * GreDeviceQueryFonts.  The engine calls it when it must enumerate
 * fonts across all loaded font files, not only those already
 * realized in the DC.  The two-call idiom (a4 NULL first to learn
 * the count, then a4 non-NULL to fetch the metrics) is standard; a6
 * receives the same count in both calls.
 *
 * @note Installed in g_tblInternal slot 0x30.  The public macro
 *       GreQueryFonts(a,b,c,d,e,f) expands to Gre32Entry8, so the
 *       handler receives (a1, a2, a3, a4, a5, a6, a7, fnCode); a7 is
 *       the pmddim-inserted placeholder replaced with the instance
 *       pointer.
 */
GRE_STUB_8 (GreIntQueryFontsStub)

/*!
 * @brief Internal GRE handler for GreQueryFontAttributes - retrieve the
 *        attributes of a font loaded in the presentation driver.
 *
 * @param [in]  a1        Device context handle.
 * @param [in]  a2        Font identifier (lCode) selecting the font
 *                        whose attributes are requested.
 * @param [out] a3        Pointer to a FONTMETRICS structure that
 *                        receives the font metrics.
 * @param [in]  a4        Reserved.  Not described by EDM2.
 * @param [in]  fnCode    High-order WORD=flags; low-order
 *                        WORD=NGreQueryFontAttributes.
 *
 * @return BOOLEAN success indicator.
 * @retval TRUE   Attributes copied into a3.
 * @retval FALSE  Error.
 *
 * @par EDM2 Reference
 * GreQueryFontAttributes (INCL_GRE_FONTS, NGre 0x00004231):
 * "GreQueryFontAttributes returns the metrics of a font loaded in the
 * presentation driver.  The font is identified by the lCode
 * parameter, which selects one of the fonts in the driver's internal
 * font table."
 *
 * @par Support
 * | Simulated | Hooked | Chained |
 * |-----------|--------|---------|
 * |    No     |   No   |   No    |
 *
 * @par Possible Errors
 * When an error is detected, the handling routine must call
 * WinSetErrorInfo to post the condition.  Error codes for conditions
 * that the handling routine is expected to check include:
 * - PMERR_COORDINATE_OVERFLOW
 * - PMERR_DEV_FUNC_NOT_INSTALLED
 * - PMERR_HDC_BUSY
 *
 * @par Remarks
 * GreQueryFontAttributes is GRE-internal and is the engine-side
 * counterpart of GreDeviceQueryFontAttributes.  Whereas the device
 * form requires the font to be realized in the DC, this form queries
 * the driver's internal font table directly, so the font need not be
 * selected.  It is used by the engine during font matching before
 * the decision is made to realize a font.
 *
 * @note Installed in g_tblInternal slot 0x31.  The public macro
 *       GreQueryFontAttributes(a,b,c) expands to Gre32Entry5, so the
 *       handler receives (a1, a2, a3, a4, fnCode); a4 is the
 *       pmddim-inserted placeholder replaced with the instance
 *       pointer.
 */
GRE_STUB_5 (GreIntQueryFontAttributesStub)

/*!
 * @brief Internal GRE handler for GreInstallIFI - install a font
 *        information file.
 *
 * @param [in] a1         Installer option flags.
 * @param [in] a2         Pointer to the font information file name.
 * @param [in] a3         Pointer to a DRIVDATA structure that
 *                        describes the driver configuration, or NULL
 *                        to use the default.
 * @param [in] a4         Pointer to an output buffer for status
 *                        information, or NULL.
 * @param [in] a5         Reserved.  Not described by EDM2.
 * @param [in] fnCode     High-order WORD=flags; low-order
 *                        WORD=NGreInstallIFI.
 *
 * @return LONG result.
 * @retval >=0  File installed successfully.
 * @retval <0   Error.
 *
 * @par EDM2 Reference
 * GreInstallIFI (INCL_GRE_FONTS, NGre 0x00000232):
 * "GreInstallIFI installs the font information contained in a font
 * information file into the presentation driver's font database.
 * The installer option flags select whether the file replaces or
 * merges with the existing font information."
 *
 * @par Support
 * | Simulated | Hooked | Chained |
 * |-----------|--------|---------|
 * |    No     |   No   |   No    |
 *
 * @par Possible Errors
 * When an error is detected, the handling routine must call
 * WinSetErrorInfo to post the condition.  Error codes for conditions
 * that the handling routine is expected to check include:
 * - PMERR_BASE_ERROR
 * - PMERR_INSUFFICIENT_MEMORY
 * - PMERR_INV_FONT_FILE_DATA
 *
 * @par Remarks
 * GreInstallIFI is GRE-internal and is the entry point used by the
 * engine when the application asks to install a font information
 * file through WinDdeInstall.  The font information file is a
 * companion to the actual font files; installing it registers the
 * fonts with the driver without loading the actual glyph data.
 * Reinstalling a file that is already installed replaces its old
 * entries with the new ones.
 *
 * @note Installed in g_tblInternal slot 0x32.  The public macro
 *       GreInstallIFI(a,b,c,d) expands to Gre32Entry6, so the
 *       handler receives (a1, a2, a3, a4, a5, fnCode); a5 is the
 *       pmddim-inserted placeholder replaced with the instance
 *       pointer.
 */
GRE_STUB_6 (GreIntInstallIFIStub)

/*!
 * @brief Internal GRE handler for GreLoadPublicFont - load a public
 *        font file into the presentation driver.
 *
 * @param [in] a1         Pointer to a zero-terminated string giving
 *                        the font file name to load.
 * @param [in] a2         Reserved.  Not described by EDM2.
 * @param [in] fnCode     High-order WORD=flags; low-order
 *                        WORD=NGreLoadPublicFont.
 *
 * @return BOOLEAN success indicator.
 * @retval TRUE   Font file loaded.
 * @retval FALSE  Error.
 *
 * @par EDM2 Reference
 * GreLoadPublicFont (INCL_GRE_FONTS, NGre 0x00000233):
 * "GreLoadPublicFont loads a public font file into the presentation
 * driver.  A public font is one that may be loaded by any process
 * rather than only by the process that owns the calling device
 * context."
 *
 * @par Support
 * | Simulated | Hooked | Chained |
 * |-----------|--------|---------|
 * |    No     |   No   |   No    |
 *
 * @par Possible Errors
 * When an error is detected, the handling routine must call
 * WinSetErrorInfo to post the condition.  Error codes for conditions
 * that the handling routine is expected to check include:
 * - PMERR_BASE_ERROR
 * - PMERR_INSUFFICIENT_MEMORY
 * - PMERR_INV_FONT_FILE_DATA
 *
 * @par Remarks
 * GreLoadPublicFont is GRE-internal and is the public-font
 * counterpart of GreLoadFont.  Public fonts are shared across all
 * device contexts and processes; the driver is expected to maintain
 * a shared table for them and to increment its reference count on
 * each load.  Loading a public font that is already loaded is not
 * an error; the driver must accept the call and return TRUE so that
 * reference counts stay consistent.
 *
 * @note Installed in g_tblInternal slot 0x33.  The public macro
 *       GreLoadPublicFont(a) expands to Gre32Entry3, so the handler
 *       receives (a1, a2, fnCode); a2 is the pmddim-inserted
 *       placeholder replaced with the instance pointer.
 */
GRE_STUB_3 (GreIntLoadPublicFontStub)

/*!
 * @brief Internal GRE handler for GreUnLoadPublicFont - unload a
 *        public font file from the presentation driver.
 *
 * @param [in] a1         Pointer to a zero-terminated string giving
 *                        the font file name to unload.
 * @param [in] a2         Reserved.  Not described by EDM2.
 * @param [in] fnCode     High-order WORD=flags; low-order
 *                        WORD=NGreUnLoadPublicFont.
 *
 * @return BOOLEAN success indicator.
 * @retval TRUE   Font file unloaded.
 * @retval FALSE  Error.
 *
 * @par EDM2 Reference
 * GreUnLoadPublicFont (INCL_GRE_FONTS, NGre 0x00000234):
 * "GreUnLoadPublicFont unloads a public font file that was
 * previously loaded with GreLoadPublicFont.  The font file remains
 * loaded as long as any device context still references fonts
 * contained in it."
 *
 * @par Support
 * | Simulated | Hooked | Chained |
 * |-----------|--------|---------|
 * |    No     |   No   |   No    |
 *
 * @par Possible Errors
 * When an error is detected, the handling routine must call
 * WinSetErrorInfo to post the condition.  Error codes for conditions
 * that the handling routine is expected to check include:
 * - PMERR_BASE_ERROR
 * - PMERR_FONT_FILE_NOT_LOADED
 *
 * @par Remarks
 * GreUnLoadPublicFont is GRE-internal and is the counterpart of
 * GreLoadPublicFont.  Unloading a public font that is not loaded is
 * not an error; the driver must accept the call and return TRUE.
 * When the last reference to the public font is released, the driver
 * may actually unload the font file.  The name of the public font is
 * the same name that was supplied to GreLoadPublicFont.
 *
 * @note Installed in g_tblInternal slot 0x34.  The public macro
 *       GreUnLoadPublicFont(a) expands to Gre32Entry3, so the handler
 *       receives (a1, a2, fnCode); a2 is the pmddim-inserted
 *       placeholder replaced with the instance pointer.
 */
GRE_STUB_3 (GreIntUnLoadPublicFontStub)

/*!
 * @brief Internal GRE handler for GreQueryCodePageVector - retrieve
 *        the code page vector of the device context.
 *
 * @param [in] a1         Code page number whose vector is requested.
 * @param [in] a2         Reserved.  Not described by EDM2.
 * @param [in] fnCode     High-order WORD=flags; low-order
 *                        WORD=NGreQueryCodePageVector.
 *
 * @return ULONG result.
 * @retval GPI_ERROR  Error.
 * @retval non-zero   Code page vector data.
 *
 * @par EDM2 Reference
 * GreQueryCodePageVector (INCL_GRE_FONTS, NGre 0x00000235):
 * "GreQueryCodePageVector returns the code page vector of the device
 * context.  The vector identifies the code page that is associated
 * with the device context and is used by the engine when converting
 * between character codes and glyph identifiers."
 *
 * @par Support
 * | Simulated | Hooked | Chained |
 * |-----------|--------|---------|
 * |    No     |   No   |   No    |
 *
 * @par Possible Errors
 * When an error is detected, the handling routine must call
 * WinSetErrorInfo to post the condition.  Error codes for conditions
 * that the handling routine is expected to check include:
 * - PMERR_EXCEEDS_MAX_SEG_LENGTH
 * - PMERR_INSUFFICIENT_MEMORY
 * - PMERR_INV_CODEPAGE
 *
 * @par Remarks
 * GreQueryCodePageVector is GRE-internal.  The vector returned is
 * opaque to the application; it is used by the engine when it
 * prepares a font for the current code page and must locate the
 * glyph-to-character mapping that the driver maintains.  The code
 * page passed in a1 must be one of those supported by the driver,
 * as reported through GreSetCodePage; an unsupported value yields
 * GPI_ERROR.
 *
 * @note Installed in g_tblInternal slot 0x35.  The public macro
 *       GreQueryCodePageVector(a) expands to Gre32Entry3, so the
 *       handler receives (a1, a2, fnCode); a2 is the pmddim-inserted
 *       placeholder replaced with the instance pointer.
 */
GRE_STUB_3 (GreIntQueryCodePageVectorStub)

/*!
 * @brief Internal GRE handler for GreQueryFontFileDescriptions -
 *        retrieve the font descriptors of a font file.
 *
 * @param [in]  a1        Pointer to a zero-terminated string giving
 *                        the font file name.
 * @param [out] a2        Pointer to a LONG that receives the number
 *                        of descriptors available in the file, or
 *                        NULL to query only the buffer size.
 * @param [out] a3        Pointer to a buffer that receives the font
 *                        descriptors, or NULL when a2 is NULL.
 * @param [in]  a4        Reserved.  Not described by EDM2.
 * @param [in]  fnCode    High-order WORD=flags; low-order
 *                        WORD=NGreQueryFontFileDescriptions.
 *
 * @return ULONG result.
 * @retval non-zero  Query accepted.
 * @retval 0         Error.
 *
 * @par EDM2 Reference
 * GreQueryFontFileDescriptions (INCL_GRE_FONTS, NGre 0x00000236):
 * "GreQueryFontFileDescriptions returns the descriptors of the fonts
 * contained in a font file.  The descriptors are filtered by the
 * engine before being returned; the full set is available through
 * GreQueryFullFontFileDescriptions."
 *
 * @par Support
 * | Simulated | Hooked | Chained |
 * |-----------|--------|---------|
 * |    No     |   No   |   No    |
 *
 * @par Possible Errors
 * When an error is detected, the handling routine must call
 * WinSetErrorInfo to post the condition.  Error codes for conditions
 * that the handling routine is expected to check include:
 * - PMERR_BASE_ERROR
 * - PMERR_INV_FONT_FILE_DATA
 *
 * @par Remarks
 * GreQueryFontFileDescriptions is GRE-internal and differs from
 * GreQueryFullFontFileDescriptions in that it applies the engine's
 * standard filtering rules: descriptors that the engine would not
 * normally expose to an application are omitted, and the remaining
 * descriptors are returned in the order that the engine would
 * present them.  The two-call idiom (a3 NULL first to learn how
 * large a buffer is needed, then a3 non-NULL to fetch the
 * descriptors) is standard.
 *
 * @note Installed in g_tblInternal slot 0x36.  The public macro
 *       GreQueryFontFileDescriptions(a,b,c) expands to Gre32Entry5,
 *       so the handler receives (a1, a2, a3, a4, fnCode); a4 is the
 *       pmddim-inserted placeholder replaced with the instance
 *       pointer.
 */
GRE_STUB_5 (GreIntQueryFontFileDescriptionsStub)

/*!
 * @brief Internal GRE handler for GreQueryFaceString - retrieve the
 *        face name string associated with a font descriptor.
 *
 * @param [in]  a1        Device context handle.
 * @param [in]  a2        Pointer to a zero-terminated string giving
 *                        the face name to query, or NULL to query the
 *                        default face.
 * @param [in]  a3        Pointer to a FACENAMEDESC structure that
 *                        describes the font whose face name is
 *                        requested.
 * @param [in]  a4        Option flags selecting how the face name is
 *                        resolved against the driver's font table.
 * @param [out] a5        Pointer to a buffer that receives the
 *                        resolved face name, or NULL to query only
 *                        the required buffer size.
 * @param [in]  a6        Reserved.  Not described by EDM2.
 * @param [in]  fnCode    High-order WORD=flags; low-order
 *                        WORD=NGreQueryFaceString.
 *
 * @return ULONG result.
 * @retval non-zero  Face name resolved.
 * @retval 0         No face name matches.
 *
 * @par EDM2 Reference
 * GreQueryFaceString (INCL_GRE_FONTS, NGre 0x00004237):
 * "GreQueryFaceString returns the face name string that corresponds
 * to a given FACENAMEDESC description.  The function is used by the
 * font-matching code in the graphics engine to resolve an
 * application-supplied face name against the driver's internal
 * font table."
 *
 * @par Support
 * | Simulated | Hooked | Chained |
 * |-----------|--------|---------|
 * |    No     |   No   |   No    |
 *
 * @par Possible Errors
 * When an error is detected, the handling routine must call
 * WinSetErrorInfo to post the condition.  Error codes for conditions
 * that the handling routine is expected to check include:
 * - PMERR_BASE_ERROR
 * - PMERR_DEV_FUNC_NOT_INSTALLED
 * - PMERR_HDC_BUSY
 * - PMERR_INV_HDC
 *
 * @par Remarks
 * GreQueryFaceString is GRE-internal.  The FACENAMEDESC structure
 * selects a subset of the driver's font table by family, weight,
 * width and slant; the function returns the face name of the font
 * that best matches the description, or 0 when no match is found.
 * The two-call idiom is standard: a first call with a5 NULL learns
 * the buffer size needed, a second call with a5 non-NULL fetches
 * the string.
 *
 * @note Installed in g_tblInternal slot 0x37.  The public macro
 *       GreQueryFaceString(a,b,c,d,e) expands to Gre32Entry7, so the
 *       handler receives (a1, a2, a3, a4, a5, a6, fnCode); a6 is the
 *       pmddim-inserted placeholder replaced with the instance
 *       pointer.
 */
GRE_STUB_7 (GreIntQueryFaceStringStub)

/*!
 * @brief Internal GRE handler for GreQueryFontAction - query the
 *        action that a font file would take on the current device.
 *
 * @param [in] a1         Font action code selecting which class of
 *                        font operation is queried.
 * @param [in] a2         Reserved.  Not described by EDM2.
 * @param [in] fnCode     High-order WORD=flags; low-order
 *                        WORD=NGreQueryFontAction.
 *
 * @return ULONG result.
 * @retval non-zero  Action code returned.
 * @retval 0         No action available.
 *
 * @par EDM2 Reference
 * GreQueryFontAction (INCL_GRE_FONTS, NGre 0x00000238):
 * "GreQueryFontAction reports the action that the presentation
 * driver would take if the application requested a particular font
 * operation, such as loading or unloading a font file.  The function
 * is used by the engine during font installation to decide whether a
 * file needs to be downloaded to the device."
 *
 * @par Support
 * | Simulated | Hooked | Chained |
 * |-----------|--------|---------|
 * |    No     |   No   |   No    |
 *
 * @par Possible Errors
 * When an error is detected, the handling routine must call
 * WinSetErrorInfo to post the condition.  Error codes for conditions
 * that the handling routine is expected to check include:
 * - PMERR_BASE_ERROR
 * - PMERR_INSUFFICIENT_MEMORY
 * - PMERR_INV_FONT_FILE_DATA
 *
 * @par Remarks
 * GreQueryFontAction is GRE-internal.  The exact set of action codes
 * is driver-specific; the engine treats the return value as an
 * opaque token that it passes back to the driver on the matching
 * font operation.  A driver that does not distinguish font actions
 * may return the same code for every query; the engine then
 * performs the default font operation for the requested class.
 *
 * @note Installed in g_tblInternal slot 0x38.  The public macro
 *       GreQueryFontAction(a) expands to Gre32Entry3, so the handler
 *       receives (a1, a2, fnCode); a2 is the pmddim-inserted
 *       placeholder replaced with the instance pointer.
 */
GRE_STUB_3 (GreIntQueryFontActionStub)

/*!
 * @brief Internal GRE handler for GreAccumulateJournalFile - record a
 *        drawing call into a journal file.
 *
 * @param [in] a1         Handle of the journal file that receives the
 *                        recorded call.
 * @param [in] a2         Reserved.  Not described by EDM2.
 * @param [in] fnCode     High-order WORD=flags; low-order
 *                        WORD=NGreAccumulateJournalFile.
 *
 * @return ULONG result.
 * @retval 0         Call recorded.
 * @retval non-zero  Error.
 *
 * @par EDM2 Reference
 * GreAccumulateJournalFile (INCL_GRE_JOURNALING, NGre 0x00000239):
 * "GreAccumulateJournalFile records a drawing call into the journal
 * file.  The graphics engine calls this entry point for every
 * drawing operation that is executed while journaling is active; the
 * driver decides what portions of the call are worth recording and
 * writes them into the journal file."
 *
 * @par Support
 * | Simulated | Hooked | Chained |
 * |-----------|--------|---------|
 * |    No     |   No   |   No    |
 *
 * @par Possible Errors
 * When an error is detected, the handling routine must call
 * WinSetErrorInfo to post the condition.  Error codes for conditions
 * that the handling routine is expected to check include:
 * - PMERR_BASE_ERROR
 * - PMERR_INSUFFICIENT_MEMORY
 *
 * @par Remarks
 * GreAccumulateJournalFile is GRE-internal and is the per-call
 * counterpart of the journal-file creation protocol established by
 * GreCreateJournalFile and GreOpenJournalFile.  A driver that does
 * not support journaling may accept the call and return 0, which
 * causes the engine to skip the corresponding recording step.  The
 * journal file handle passed in a1 is the same handle that was
 * returned by GreOpenJournalFile.
 *
 * @note Installed in g_tblInternal slot 0x39.  The public macro
 *       GreAccumulateJournalFile(a) expands to Gre32Entry3, so the
 *       handler receives (a1, a2, fnCode); a2 is the pmddim-inserted
 *       placeholder replaced with the instance pointer.
 */
GRE_STUB_3 (GreIntAccumulateJournalFileStub)

/*!
 * @brief Internal GRE handler for GreCreateJournalFile - create a
 *        journal file for recording drawing calls.
 *
 * @param [in] a1         Pointer to a zero-terminated string giving
 *                        the journal file name to create.
 * @param [in] a2         Option flags selecting the recording mode
 *                        (playback, edit, compress).
 * @param [in] a3         Maximum size of the journal file in bytes,
 *                        or 0 for no limit.
 * @param [in] a4         Reserved.  Not described by EDM2.
 * @param [in] fnCode     High-order WORD=flags; low-order
 *                        WORD=NGreCreateJournalFile.
 *
 * @return ULONG result.
 * @retval non-zero  Journal file created.
 * @retval 0         Error.
 *
 * @par EDM2 Reference
 * GreCreateJournalFile (INCL_GRE_JOURNALING, NGre 0x0000023A):
 * "GreCreateJournalFile creates a new journal file.  The file is
 * subsequently opened for recording with GreOpenJournalFile and used
 * to capture drawing calls through GreAccumulateJournalFile."
 *
 * @par Support
 * | Simulated | Hooked | Chained |
 * |-----------|--------|---------|
 * |    No     |   No   |   No    |
 *
 * @par Possible Errors
 * When an error is detected, the handling routine must call
 * WinSetErrorInfo to post the condition.  Error codes for conditions
 * that the handling routine is expected to check include:
 * - PMERR_BASE_ERROR
 * - PMERR_INSUFFICIENT_MEMORY
 *
 * @par Remarks
 * GreCreateJournalFile is GRE-internal.  The file is created empty
 * and the call returns a journal file handle; the handle is passed
 * to GreOpenJournalFile to begin recording, to GreStartJournalFile
 * to attach to a device context, and to GreDeleteJournalFile when
 * the journal is no longer needed.  The recording mode selected by
 * a2 determines whether the file is editable, whether it can be
 * replayed and how the driver compresses the recorded data.
 *
 * @note Installed in g_tblInternal slot 0x3A.  The public macro
 *       GreCreateJournalFile(a,b,c) expands to Gre32Entry5, so the
 *       handler receives (a1, a2, a3, a4, fnCode); a4 is the
 *       pmddim-inserted placeholder replaced with the instance
 *       pointer.
 */
GRE_STUB_5 (GreIntCreateJournalFileStub)

/*!
 * @brief Internal GRE handler for GreDeleteJournalFile - delete a
 *        journal file.
 *
 * @param [in] a1         Handle of the journal file to delete.
 * @param [in] a2         Reserved.  Not described by EDM2.
 * @param [in] fnCode     High-order WORD=flags; low-order
 *                        WORD=NGreDeleteJournalFile.
 *
 * @return ULONG result.
 * @retval 0         Journal file deleted.
 * @retval non-zero  Error.
 *
 * @par EDM2 Reference
 * GreDeleteJournalFile (INCL_GRE_JOURNALING, NGre 0x0000023B):
 * "GreDeleteJournalFile deletes a journal file that was previously
 * created by GreCreateJournalFile.  The journal must not be open or
 * attached to any device context at the time of the call."
 *
 * @par Support
 * | Simulated | Hooked | Chained |
 * |-----------|--------|---------|
 * |    No     |   No   |   No    |
 *
 * @par Possible Errors
 * When an error is detected, the handling routine must call
 * WinSetErrorInfo to post the condition.  Error codes for conditions
 * that the handling routine is expected to check include:
 * - PMERR_BASE_ERROR
 * - PMERR_INSUFFICIENT_MEMORY
 *
 * @par Remarks
 * GreDeleteJournalFile is GRE-internal and is the teardown side of
 * the journal creation protocol started by GreCreateJournalFile.  A
 * journal file that is still open or attached to a DC must first be
 * released through GreStopJournalFile and GreCloseJournalFile before
 * deletion.  Deleting a journal file that does not exist is not an
 * error; the driver must accept the call and return 0 so that
 * teardown can proceed even when the application never created the
 * journal.
 *
 * @note Installed in g_tblInternal slot 0x3B.  The public macro
 *       GreDeleteJournalFile(a) expands to Gre32Entry3, so the
 *       handler receives (a1, a2, fnCode); a2 is the pmddim-inserted
 *       placeholder replaced with the instance pointer.
 */
GRE_STUB_3 (GreIntDeleteJournalFileStub)

/*!
 * @brief Internal GRE handler for GreStartJournalFile - attach a
 *        journal file to a device context and start recording.
 *
 * @param [in] a1         Device context handle whose drawing calls
 *                        are to be recorded.
 * @param [in] a2         Handle of the journal file to attach.
 * @param [in] a3         Reserved.  Not described by EDM2.
 * @param [in] fnCode     High-order WORD=flags; low-order
 *                        WORD=NGreStartJournalFile.
 *
 * @return ULONG result.
 * @retval 0         Recording started.
 * @retval non-zero  Error.
 *
 * @par EDM2 Reference
 * GreStartJournalFile (INCL_GRE_JOURNALING, NGre 0x0000023C):
 * "GreStartJournalFile attaches a journal file to a device context
 * and begins recording.  From this point every drawing call made on
 * the device context is passed to GreAccumulateJournalFile so that
 * the driver can record it into the journal."
 *
 * @par Support
 * | Simulated | Hooked | Chained |
 * |-----------|--------|---------|
 * |    No     |   No   |   No    |
 *
 * @par Possible Errors
 * When an error is detected, the handling routine must call
 * WinSetErrorInfo to post the condition.  Error codes for conditions
 * that the handling routine is expected to check include:
 * - PMERR_BASE_ERROR
 * - PMERR_INSUFFICIENT_MEMORY
 *
 * @par Remarks
 * GreStartJournalFile is GRE-internal and is the point at which
 * recording actually begins.  The journal file must have been opened
 * beforehand through GreOpenJournalFile; a file that has not been
 * opened is rejected.  Recording continues until GreStopJournalFile
 * is called or the device context is closed.  Only one journal may
 * be attached to a device context at a time; attaching a second
 * journal replaces the first, and the first is left open but
 * unattached.
 *
 * @note Installed in g_tblInternal slot 0x3C.  The public macro
 *       GreStartJournalFile(a,b) expands to Gre32Entry4, so the
 *       handler receives (a1, a2, a3, fnCode); a3 is the
 *       pmddim-inserted placeholder replaced with the instance
 *       pointer.
 */
GRE_STUB_4 (GreIntStartJournalFileStub)

/*!
 * @brief Internal GRE handler for GreStopJournalFile - detach a
 *        journal file from a device context and stop recording.
 *
 * @param [in] a1         Device context handle whose recording is to
 *                        be stopped.
 * @param [in] a2         Handle of the journal file to detach.
 * @param [in] a3         Reserved.  Not described by EDM2.
 * @param [in] fnCode     High-order WORD=flags; low-order
 *                        WORD=NGreStopJournalFile.
 *
 * @return ULONG result.
 * @retval 0         Recording stopped.
 * @retval non-zero  Error.
 *
 * @par EDM2 Reference
 * GreStopJournalFile (INCL_GRE_JOURNALING, NGre 0x0000023D):
 * "GreStopJournalFile stops recording into the journal file that
 * was attached to the device context by GreStartJournalFile.  The
 * journal file itself remains open and can be reattached later or
 * replayed with GrePlayJournalFile."
 *
 * @par Support
 * | Simulated | Hooked | Chained |
 * |-----------|--------|---------|
 * |    No     |   No   |   No    |
 *
 * @par Possible Errors
 * When an error is detected, the handling routine must call
 * WinSetErrorInfo to post the condition.  Error codes for conditions
 * that the handling routine is expected to check include:
 * - PMERR_BASE_ERROR
 * - PMERR_INSUFFICIENT_MEMORY
 *
 * @par Remarks
 * GreStopJournalFile is GRE-internal and is the counterpart of
 * GreStartJournalFile.  After the call the device context no longer
 * passes drawing calls to GreAccumulateJournalFile, and the journal
 * file is detached.  Stopping a journal that is not attached is not
 * an error; the driver must accept the call and return 0 so that
 * teardown can proceed even when the application never started
 * recording.
 *
 * @note Installed in g_tblInternal slot 0x3D.  The public macro
 *       GreStopJournalFile(a,b) expands to Gre32Entry4, so the
 *       handler receives (a1, a2, a3, fnCode); a3 is the
 *       pmddim-inserted placeholder replaced with the instance
 *       pointer.
 */
GRE_STUB_4 (GreIntStopJournalFileStub)

/*!
 * @brief Internal GRE handler for GrePlayJournalFile - replay a
 *        journal file into a device context.
 *
 * @param [in] a1         Device context handle that receives the
 *                        replayed drawing calls.
 * @param [in] a2         Handle of the journal file to replay.
 * @param [in] a3         Reserved.  Not described by EDM2.
 * @param [in] fnCode     High-order WORD=flags; low-order
 *                        WORD=NGrePlayJournalFile.
 *
 * @return ULONG result.
 * @retval 0         Replay completed.
 * @retval non-zero  Error.
 *
 * @par EDM2 Reference
 * GrePlayJournalFile (INCL_GRE_JOURNALING, NGre 0x0000023E):
 * "GrePlayJournalFile replays a journal file into a device context.
 * The recorded drawing calls are re-executed in the order in which
 * they were originally recorded, producing the same picture that was
 * captured."
 *
 * @par Support
 * | Simulated | Hooked | Chained |
 * |-----------|--------|---------|
 * |    No     |   No   |   No    |
 *
 * @par Possible Errors
 * When an error is detected, the handling routine must call
 * WinSetErrorInfo to post the condition.  Error codes for conditions
 * that the handling routine is expected to check include:
 * - PMERR_BASE_ERROR
 * - PMERR_INSUFFICIENT_MEMORY
 *
 * @par Remarks
 * GrePlayJournalFile is GRE-internal.  The journal file must have
 * been opened with GreOpenJournalFile and must not be attached to
 * any device context; attempting to replay an attached journal is
 * rejected.  Replay may be interrupted by a drawing call that fails
 * on the destination device; in that case the driver stops the
 * replay and returns a non-zero error value.  Replay does not modify
 * the journal file itself, so the same file may be replayed multiple
 * times.
 *
 * @note Installed in g_tblInternal slot 0x3E.  The public macro
 *       GrePlayJournalFile(a,b) expands to Gre32Entry4, so the
 *       handler receives (a1, a2, a3, fnCode); a3 is the
 *       pmddim-inserted placeholder replaced with the instance
 *       pointer.
 */
GRE_STUB_4 (GreIntPlayJournalFileStub)

/*!
 * @brief Internal GRE handler for GreOpenJournalFile - open an
 *        existing journal file for recording or playback.
 *
 * @param [in] a1         Pointer to a zero-terminated string giving
 *                        the journal file name to open.
 * @param [in] a2         Option flags selecting the open mode
 *                        (read, write, update).
 * @param [in] a3         Reserved option flags selecting the
 *                        journaling policy (compress, split at size).
 * @param [in] a4         Reserved.  Not described by EDM2.
 * @param [in] fnCode     High-order WORD=flags; low-order
 *                        WORD=NGreOpenJournalFile.
 *
 * @return ULONG result.
 * @retval non-zero  Journal file opened.
 * @retval 0         Error.
 *
 * @par EDM2 Reference
 * GreOpenJournalFile (INCL_GRE_JOURNALING, NGre 0x0000023F):
 * "GreOpenJournalFile opens an existing journal file.  The file may
 * be opened for recording, for playback or for both, according to
 * the flags supplied by the caller.  A file that was created by
 * GreCreateJournalFile but never opened is opened for the first time
 * by this call."
 *
 * @par Support
 * | Simulated | Hooked | Chained |
 * |-----------|--------|---------|
 * |    No     |   No   |   No    |
 *
 * @par Possible Errors
 * When an error is detected, the handling routine must call
 * WinSetErrorInfo to post the condition.  Error codes for conditions
 * that the handling routine is expected to check include:
 * - PMERR_BASE_ERROR
 * - PMERR_INSUFFICIENT_MEMORY
 *
 * @par Remarks
 * GreOpenJournalFile is GRE-internal and is the entry point through
 * which an existing journal file becomes usable for recording or
 * playback.  The handle returned by this call is the handle that is
 * passed to GreStartJournalFile, GreStopJournalFile,
 * GrePlayJournalFile and GreCloseJournalFile.  Opening a journal
 * file that is already open in the same mode is not an error; the
 * driver must accept the call and return the same handle so that
 * reference counting stays consistent.
 *
 * @note Installed in g_tblInternal slot 0x3F.  The public macro
 *       GreOpenJournalFile(a,b,c) expands to Gre32Entry5, so the
 *       handler receives (a1, a2, a3, a4, fnCode); a4 is the
 *       pmddim-inserted placeholder replaced with the instance
 *       pointer.
 */
GRE_STUB_5 (GreIntOpenJournalFileStub)

/*!
 * @brief Internal GRE handler for GreCreateFontHandle - create a
 *        font handle for later selection into a device context.
 *
 * @param [in] a1         Reserved option flags.
 * @param [in] a2         Pointer to a zero-terminated string giving
 *                        the font name.
 * @param [in] a3         Pointer to a FATTRS structure describing the
 *                        font attributes.
 * @param [in] a4         Reserved: pmddim-inserted placeholder that
 *                        carries the DC instance pointer.
 * @param [in] fnCode     High-order WORD=flags; low-order
 *                        WORD=NGreCreateFontHandle.
 *
 * @return HFONT handle of the newly created font, or NULL on failure.
 * @retval non-NULL  Handle of the created font.
 * @retval NULL      Error.
 *
 * @par EDM2 Reference
 * GreCreateFontHandle (INCL_GRE_HFONT, NGre 0x00000250):
 * "GreCreateFontHandle creates a font handle that can be selected
 * into a device context.  The font is identified by its name and
 * attributes; the handle returned by this call is independent of any
 * particular device context."
 *
 * @par Support
 * | Simulated | Hooked | Chained |
 * |-----------|--------|---------|
 * |    No     |   No   |   No    |
 *
 * @par Possible Errors
 * The available EDM2 material does not publish a fixed error list
 * for this entry point.  When an error is detected, the handler must
 * call WinSetErrorInfo to post the most specific PMERR_* code that
 * applies.
 *
 * @par Remarks
 * Font handles created by this call are global to the presentation
 * driver: they may be selected into any device context owned by the
 * same driver.  The handle remains valid until it is deleted through
 * GreDeleteFontHandle; selecting it into a DC does not consume it.
 *
 * @note Installed in g_tblInternal slot 0x50.  The public macro
 *       GreCreateFontHandle(a,b,c) expands to Gre32Entry5, so the
 *       handler receives (a1, a2, a3, a4, fnCode); a4 is the
 *       pmddim-inserted placeholder replaced with the instance
 *       pointer.
 */
GRE_STUB_5 (GreIntCreateFontHandleStub)

/*!
 * @brief Internal GRE handler for GreQueryFontHandle - retrieve the
 *        name and attributes of a font handle.
 *
 * @param [in]  a1        Handle of the font to query.
 * @param [out] a2        Pointer to a ULONG that receives the
 *                        identifier of the queried font, or NULL to
 *                        skip that output.
 * @param [out] a3        Pointer to a buffer that receives the font
 *                        name, or NULL to skip that output.
 * @param [out] a4        Pointer to a FATTRS structure that receives
 *                        the font attributes, or NULL to skip that
 *                        output.
 * @param [in]  a5        Option flags selecting which outputs are
 *                        returned.
 * @param [in]  a6        Reserved: pmddim-inserted placeholder that
 *                        carries the DC instance pointer.
 * @param [in]  fnCode    High-order WORD=flags; low-order
 *                        WORD=NGreQueryFontHandle.
 *
 * @return ULONG result.
 * @retval non-zero  Query completed.
 * @retval 0         Error.
 *
 * @par EDM2 Reference
 * GreQueryFontHandle (INCL_GRE_HFONT, NGre 0x00000251):
 * "GreQueryFontHandle returns the name, attributes and identifier of
 * a font handle that was previously created by GreCreateFontHandle.
 * The caller supplies a font handle and receives back the data that
 * was used to create it."
 *
 * @par Support
 * | Simulated | Hooked | Chained |
 * |-----------|--------|---------|
 * |    No     |   No   |   No    |
 *
 * @par Possible Errors
 * The available EDM2 material does not publish a fixed error list
 * for this entry point.  When an error is detected, the handler must
 * call WinSetErrorInfo to post the most specific PMERR_* code that
 * applies.
 *
 * @par Remarks
 * The outputs of this function are the same data that were supplied
 * to GreCreateFontHandle at creation time.  The identifier written
 * into a2 is the driver's internal identifier for the font; it is
 * stable for the lifetime of the handle and may be used by the
 * engine to compare two font handles for equality without resolving
 * the font name again.
 *
 * @note Installed in g_tblInternal slot 0x51.  The public macro
 *       GreQueryFontHandle(a,b,c,d,e) expands to Gre32Entry7, so the
 *       handler receives (a1, a2, a3, a4, a5, a6, fnCode); a6 is the
 *       pmddim-inserted placeholder replaced with the instance
 *       pointer.
 */
GRE_STUB_7 (GreIntQueryFontHandleStub)

/*!
 * @brief Internal GRE handler for GreSelectFontHandle - select a font
 *        handle into a device context.
 *
 * @param [in] a1         Device context handle.
 * @param [in] a2         Handle of the font to select.
 * @param [in] a3         Reserved: pmddim-inserted placeholder that
 *                        carries the DC instance pointer.
 * @param [in] fnCode     High-order WORD=flags; low-order
 *                        WORD=NGreSelectFontHandle.
 *
 * @return HFONT handle of the previously selected font, or NULL when
 *         no font was selected.
 * @retval non-NULL  Handle of the previous font.
 * @retval NULL      No previous font, or error.
 *
 * @par EDM2 Reference
 * GreSelectFontHandle (INCL_GRE_HFONT, NGre 0x00004252):
 * "GreSelectFontHandle selects a font handle into the device
 * context.  The previously selected font handle is returned so that
 * the caller can decide whether to delete it or retain it for later
 * reuse."
 *
 * @par Support
 * | Simulated | Hooked | Chained |
 * |-----------|--------|---------|
 * |    No     |   No   |   No    |
 *
 * @par Possible Errors
 * The available EDM2 material does not publish a fixed error list
 * for this entry point.  When an error is detected, the handler must
 * call WinSetErrorInfo to post the most specific PMERR_* code that
 * applies.
 *
 * @par Remarks
 * Selecting a font handle into a DC makes it the current font for
 * all subsequent character output primitives.  The previous font
 * handle is not automatically deleted; the caller may reuse it later
 * or delete it through GreDeleteFontHandle.  A font handle selected
 * into a DC cannot be deleted until it is deselected by selecting a
 * different font.
 *
 * @note Installed in g_tblInternal slot 0x52.  The public macro
 *       GreSelectFontHandle(a,b) expands to Gre32Entry4, so the
 *       handler receives (a1, a2, a3, fnCode); a3 is the
 *       pmddim-inserted placeholder replaced with the instance
 *       pointer.
 */
GRE_STUB_4 (GreIntSelectFontHandleStub)

/*!
 * @brief Internal GRE handler for GreDeleteFontHandle - delete a
 *        font handle.
 *
 * @param [in] a1         Handle of the font to delete.
 * @param [in] a2         Reserved: pmddim-inserted placeholder that
 *                        carries the DC instance pointer.
 * @param [in] fnCode     High-order WORD=flags; low-order
 *                        WORD=NGreDeleteFontHandle.
 *
 * @return ULONG result.
 * @retval 0         Font handle deleted.
 * @retval non-zero  Error.
 *
 * @par EDM2 Reference
 * GreDeleteFontHandle (INCL_GRE_HFONT, NGre 0x00000253):
 * "GreDeleteFontHandle deletes a font handle that was previously
 * created by GreCreateFontHandle.  The font handle must not be
 * selected into any device context at the time of the call."
 *
 * @par Support
 * | Simulated | Hooked | Chained |
 * |-----------|--------|---------|
 * |    No     |   No   |   No    |
 *
 * @par Possible Errors
 * The available EDM2 material does not publish a fixed error list
 * for this entry point.  When an error is detected, the handler must
 * call WinSetErrorInfo to post the most specific PMERR_* code that
 * applies.
 *
 * @par Remarks
 * Deleting a font handle that is currently selected into a device
 * context is rejected; the handle must first be deselected by
 * selecting a different font into that DC.  Once deleted, the handle
 * is invalid and must not be referenced.  A font that has already
 * been deleted must not be deleted a second time; the engine guards
 * against double deletion but the driver may assume the handle is
 * valid when the entry point is reached.
 *
 * @note Installed in g_tblInternal slot 0x53.  The public macro
 *       GreDeleteFontHandle(a) expands to Gre32Entry3, so the
 *       handler receives (a1, a2, fnCode); a2 is the pmddim-inserted
 *       placeholder replaced with the instance pointer.
 */
GRE_STUB_3 (GreIntDeleteFontHandleStub)

/*!
 * @brief Internal GRE handler for GreSetFontHandleOwner - set the
 *        owner of a font handle.
 *
 * @param [in] a1         Handle of the font whose owner is being set.
 * @param [in] a2         New owner identifier (typically a process
 *                        or anchor-block handle).
 * @param [in] a3         Reserved: pmddim-inserted placeholder that
 *                        carries the DC instance pointer.
 * @param [in] fnCode     High-order WORD=flags; low-order
 *                        WORD=NGreSetFontHandleOwner.
 *
 * @return ULONG result.
 * @retval 0         Owner recorded.
 * @retval non-zero  Error.
 *
 * @par EDM2 Reference
 * GreSetFontHandleOwner (INCL_GRE_HFONT, NGre 0x00000254):
 * "GreSetFontHandleOwner records the owner of the font handle.  The
 * owner is the process or anchor-block that is responsible for
 * deleting the font handle when the owner terminates; the engine
 * uses the owner field to clean up orphaned font handles during
 * process teardown."
 *
 * @par Support
 * | Simulated | Hooked | Chained |
 * |-----------|--------|---------|
 * |    No     |   No   |   No    |
 *
 * @par Possible Errors
 * The available EDM2 material does not publish a fixed error list
 * for this entry point.  When an error is detected, the handler must
 * call WinSetErrorInfo to post the most specific PMERR_* code that
 * applies.
 *
 * @par Remarks
 * The owner value is opaque to the driver; the driver stores it and
 * returns it through the matching query call.  A font handle whose
 * owner terminates without first being deleted is destroyed by the
 * engine during process cleanup.  The owner field does not affect
 * which device contexts the font may be selected into; a font owned
 * by one process can be selected into a device context owned by
 * another process as long as the presentation driver supports
 * cross-process font handles.
 *
 * @note Installed in g_tblInternal slot 0x54.  The public macro
 *       GreSetFontHandleOwner(a,b) expands to Gre32Entry4, so the
 *       handler receives (a1, a2, a3, fnCode); a3 is the
 *       pmddim-inserted placeholder replaced with the instance
 *       pointer.
 */
GRE_STUB_4 (GreIntSetFontHandleOwnerStub)

/*!
 * @brief Internal GRE handler for GreQueryCodePageObject - retrieve
 *        the code page object for a code page and locale.
 *
 * @param [in]  a1        Reserved option flags.
 * @param [in]  a2        Pointer to a zero-terminated string giving
 *                        the code page or locale name, or NULL to
 *                        query the default code page object.
 * @param [out] a3        Pointer to a pointer that receives the
 *                        code page object, or NULL when only a size
 *                        query is requested.
 * @param [in]  a4        Reserved: pmddim-inserted placeholder that
 *                        carries the DC instance pointer.
 * @param [in]  fnCode    High-order WORD=flags; low-order
 *                        WORD=NGreQueryCodePageObject.
 *
 * @return ULONG result.
 * @retval non-zero  Code page object returned.
 * @retval 0         No matching object.
 *
 * @par EDM2 Reference
 * GreQueryCodePageObject (INCL_GRE_FONTS, NGre 0x00000255):
 * "GreQueryCodePageObject returns the code page object that
 * describes the mapping between character codes and glyphs for the
 * given code page or locale name.  The code page object is used by
 * the engine when it prepares a font for character output."
 *
 * @par Support
 * | Simulated | Hooked | Chained |
 * |-----------|--------|---------|
 * |    No     |   No   |   No    |
 *
 * @par Possible Errors
 * The available EDM2 material does not publish a fixed error list
 * for this entry point.  When an error is detected, the handler must
 * call WinSetErrorInfo to post the most specific PMERR_* code that
 * applies.
 *
 * @par Remarks
 * The code page object returned in a3 belongs to the presentation
 * driver and must not be freed by the caller.  The pointer remains
 * valid for the lifetime of the driver; a driver that cannot satisfy
 * the request returns 0.  The name passed in a2 may be either a
 * numeric code page identifier or a locale name; the driver accepts
 * both forms and resolves them against its code page table.  Passing
 * a2 NULL returns the driver's default code page object, which is
 * the object used when no explicit code page has been set on the
 * device context.
 *
 * @note Installed in g_tblInternal slot 0x55.  The public macro
 *       GreQueryCodePageObject(a,b,c) expands to Gre32Entry5, so the
 *       handler receives (a1, a2, a3, a4, fnCode); a4 is the
 *       pmddim-inserted placeholder replaced with the instance
 *       pointer.
 */
GRE_STUB_5 (GreIntQueryCodePageObjectStub)

/*!
 * @brief Internal GRE handler for GrePaxGetPolyFillMode - retrieve the
 *        current polygon fill mode.
 *
 * @param [in] a1         Device context handle.
 * @param [in] a2         Reserved: pmddim-inserted placeholder that
 *                        carries the DC instance pointer.
 * @param [in] fnCode     High-order WORD=flags; low-order
 *                        WORD=NGrePaxGetPolyFillMode.
 *
 * @return ULONG current polygon fill mode.
 * @retval ALTERNATE  Even-odd fill rule is in effect.
 * @retval WINDING    Non-zero winding fill rule is in effect.
 *
 * @par EDM2 Reference
 * GrePaxGetPolyFillMode (INCL_GRE_PAX, NGre 0x0000425C):
 * "GrePaxGetPolyFillMode returns the polygon fill mode currently in
 * effect for the device context.  The fill mode selects between the
 * even-odd fill rule (ALTERNATE) and the non-zero winding fill rule
 * (WINDING) for polygons and filled areas."
 *
 * @par Support
 * | Simulated | Hooked | Chained |
 * |-----------|--------|---------|
 * |    No     |   No   |   No    |
 *
 * @par Possible Errors
 * The available EDM2 material does not publish a fixed error list
 * for this entry point.  When an error is detected, the handler must
 * call WinSetErrorInfo to post the most specific PMERR_* code that
 * applies.
 *
 * @par Remarks
 * The polygon fill mode is one of the presentation architecture
 * extension (PAX) attributes that are not part of the classic GPI
 * attribute set.  The value returned matches the one last stored by
 * GrePaxSetPolyFillMode or, when none was stored, the default fill
 * mode established by the driver at device open.  The fill mode
 * affects all area-defining primitives that support both fill rules,
 * including GrePolygonSet, GreFillPath, GreBoxInterior and
 * GreFullArcInterior.
 *
 * @note Installed in g_tblInternal slot 0x5C.  The public macro
 *       GrePaxGetPolyFillMode(a) expands to Gre32Entry3, so the
 *       handler receives (a1, a2, fnCode); a2 is the pmddim-inserted
 *       placeholder replaced with the instance pointer.
 */
GRE_STUB_3 (GreIntPaxGetPolyFillModeStub)

/*!
 * @brief Internal GRE handler for GrePaxSetPolyFillMode - set the
 *        polygon fill mode.
 *
 * @param [in] a1         Device context handle.
 * @param [in] a2         New polygon fill mode (ALTERNATE or
 *                        WINDING).
 * @param [in] a3         Reserved: pmddim-inserted placeholder that
 *                        carries the DC instance pointer.
 * @param [in] fnCode     High-order WORD=flags; low-order
 *                        WORD=NGrePaxSetPolyFillMode.
 *
 * @return ULONG result.
 * @retval non-zero  Fill mode accepted.
 * @retval 0         Error.
 *
 * @par EDM2 Reference
 * GrePaxSetPolyFillMode (INCL_GRE_PAX, NGre 0x0000425D):
 * "GrePaxSetPolyFillMode sets the polygon fill mode for the device
 * context.  The fill mode selects between the even-odd fill rule
 * (ALTERNATE) and the non-zero winding fill rule (WINDING) for
 * polygons and filled areas."
 *
 * @par Support
 * | Simulated | Hooked | Chained |
 * |-----------|--------|---------|
 * |    No     |   No   |   No    |
 *
 * @par Possible Errors
 * The available EDM2 material does not publish a fixed error list
 * for this entry point.  When an error is detected, the handler must
 * call WinSetErrorInfo to post the most specific PMERR_* code that
 * applies.
 *
 * @par Remarks
 * The polygon fill mode is one of the presentation architecture
 * extension (PAX) attributes.  The setting is per-DC and persists
 * until the DC is closed or the fill mode is changed again.  A value
 * other than ALTERNATE or WINDING is rejected and leaves the
 * previous fill mode in place.  The fill mode is consulted by every
 * area-defining primitive that supports both fill rules.
 *
 * @note Installed in g_tblInternal slot 0x5D.  The public macro
 *       GrePaxSetPolyFillMode(a,b) expands to Gre32Entry4, so the
 *       handler receives (a1, a2, a3, fnCode); a3 is the
 *       pmddim-inserted placeholder replaced with the instance
 *       pointer.
 */
GRE_STUB_4 (GreIntPaxSetPolyFillModeStub)

/*!
 * @brief Internal GRE handler for GreQueryMitreLimit - retrieve the
 *        current mitre limit.
 *
 * @param [in] a1         Device context handle.
 * @param [in] a2         Reserved: pmddim-inserted placeholder that
 *                        carries the DC instance pointer.
 * @param [in] fnCode     High-order WORD=flags; low-order
 *                        WORD=NGreQueryMitreLimit.
 *
 * @return FIXED mitre limit value in effect.
 * @retval any  Current mitre limit.
 *
 * @par EDM2 Reference
 * GreQueryMitreLimit (INCL_GRE_PAX, NGre 0x0000425E):
 * "GreQueryMitreLimit returns the mitre limit currently in effect
 * for the device context.  The mitre limit controls how far a mitre
 * join is allowed to extend before the engine switches to a bevel
 * join."
 *
 * @par Support
 * | Simulated | Hooked | Chained |
 * |-----------|--------|---------|
 * |    No     |   No   |   No    |
 *
 * @par Possible Errors
 * The available EDM2 material does not publish a fixed error list
 * for this entry point.  When an error is detected, the handler must
 * call WinSetErrorInfo to post the most specific PMERR_* code that
 * applies.
 *
 * @par Remarks
 * The mitre limit is expressed as a FIXED value that represents the
 * ratio of the mitre length to the line width.  When the ratio would
 * exceed the limit at a sharp corner, the driver falls back to a
 * bevel join rather than extending the mitre.  The value returned
 * matches the one last stored by GreSetMitreLimit or, when none was
 * stored, the default mitre limit established by the driver at
 * device open.
 *
 * @note Installed in g_tblInternal slot 0x5E.  The public macro
 *       GreQueryMitreLimit(a) expands to Gre32Entry3, so the handler
 *       receives (a1, a2, fnCode); a2 is the pmddim-inserted
 *       placeholder replaced with the instance pointer.
 */
GRE_STUB_3 (GreIntQueryMitreLimitStub)

/*!
 * @brief Internal GRE handler for GreSetMitreLimit - set the mitre
 *        limit.
 *
 * @param [in] a1         Device context handle.
 * @param [in] a2         New mitre limit as a FIXED value.
 * @param [in] a3         Reserved: pmddim-inserted placeholder that
 *                        carries the DC instance pointer.
 * @param [in] fnCode     High-order WORD=flags; low-order
 *                        WORD=NGreSetMitreLimit.
 *
 * @return FIXED previous mitre limit value.
 * @retval any  Mitre limit in effect before the call.
 *
 * @par EDM2 Reference
 * GreSetMitreLimit (INCL_GRE_PAX, NGre 0x0000425F):
 * "GreSetMitreLimit sets the mitre limit for the device context.
 * The mitre limit controls how far a mitre join is allowed to extend
 * before the engine switches to a bevel join."
 *
 * @par Support
 * | Simulated | Hooked | Chained |
 * |-----------|--------|---------|
 * |    No     |   No   |   No    |
 *
 * @par Possible Errors
 * The available EDM2 material does not publish a fixed error list
 * for this entry point.  When an error is detected, the handler must
 * call WinSetErrorInfo to post the most specific PMERR_* code that
 * applies.
 *
 * @par Remarks
 * The mitre limit is expressed as a FIXED value that represents the
 * ratio of the mitre length to the line width.  When the ratio would
 * exceed the limit at a sharp corner, the driver falls back to a
 * bevel join rather than extending the mitre.  The function returns
 * the previous value so that the caller can restore it later without
 * having to query it first.  A negative or zero limit is rejected
 * and leaves the previous value in place.
 *
 * @note Installed in g_tblInternal slot 0x5F.  The public macro
 *       GreSetMitreLimit(a,b) expands to Gre32Entry4, so the handler
 *       receives (a1, a2, a3, fnCode); a3 is the pmddim-inserted
 *       placeholder replaced with the instance pointer.
 */
GRE_STUB_4 (GreIntSetMitreLimitStub)

/*!
 * @brief Internal GRE handler for GreEnableYInversion - enable or
 *        disable Y-axis inversion for the device context.
 *
 * @param [in] a1         Device context handle.
 * @param [in] a2         Non-zero to enable Y-inversion, zero to
 *                        disable it.
 * @param [in] a3         Reserved: pmddim-inserted placeholder that
 *                        carries the DC instance pointer.
 * @param [in] fnCode     High-order WORD=flags; low-order
 *                        WORD=NGreEnableYInversion.
 *
 * @return ULONG result.
 * @retval non-zero  Setting accepted.
 * @retval 0         Error.
 *
 * @par EDM2 Reference
 * GreEnableYInversion (INCL_GRE_PAX, NGre 0x00004260):
 * "GreEnableYInversion selects whether the device addresses its pels
 * with the Y axis growing downward (native video orientation) or
 * upward (GPI world orientation).  When Y-inversion is enabled, the
 * driver flips coordinates before writing to the device."
 *
 * @par Support
 * | Simulated | Hooked | Chained |
 * |-----------|--------|---------|
 * |    No     |   No   |   No    |
 *
 * @par Possible Errors
 * The available EDM2 material does not publish a fixed error list
 * for this entry point.  When an error is detected, the handler must
 * call WinSetErrorInfo to post the most specific PMERR_* code that
 * applies.
 *
 * @par Remarks
 * The setting is per-DC and persists until the DC is closed or the
 * setting is changed again.  Enabling Y-inversion is typical for
 * memory DCs that back a bitmap whose row order differs from the GPI
 * convention; the driver flips the Y coordinate of every incoming
 * point before writing it into the bitmap.  A driver that does not
 * support Y-inversion returns 0; the engine then performs the
 * inversion itself before calling the driver.
 *
 * @note Installed in g_tblInternal slot 0x60.  The public macro
 *       GreEnableYInversion(a,b) expands to Gre32Entry4, so the
 *       handler receives (a1, a2, a3, fnCode); a3 is the
 *       pmddim-inserted placeholder replaced with the instance
 *       pointer.
 */
GRE_STUB_4 (GreIntEnableYInversionStub)

/*!
 * @brief Internal GRE handler for GreQueryYInversion - retrieve the
 *        current Y-inversion state.
 *
 * @param [in] a1         Device context handle.
 * @param [in] a2         Reserved: pmddim-inserted placeholder that
 *                        carries the DC instance pointer.
 * @param [in] fnCode     High-order WORD=flags; low-order
 *                        WORD=NGreQueryYInversion.
 *
 * @return ULONG Y-inversion state.
 * @retval non-zero  Y-inversion is enabled.
 * @retval 0         Y-inversion is disabled.
 *
 * @par EDM2 Reference
 * GreQueryYInversion (INCL_GRE_PAX, NGre 0x00004261):
 * "GreQueryYInversion returns the Y-inversion state currently in
 * effect for the device context.  The value matches the one last set
 * by GreEnableYInversion."
 *
 * @par Support
 * | Simulated | Hooked | Chained |
 * |-----------|--------|---------|
 * |    No     |   No   |   No    |
 *
 * @par Possible Errors
 * The available EDM2 material does not publish a fixed error list
 * for this entry point.  When an error is detected, the handler must
 * call WinSetErrorInfo to post the most specific PMERR_* code that
 * applies.
 *
 * @par Remarks
 * The value returned is the same value that GreEnableYInversion
 * accepted, or the default established by the driver at device open
 * when no explicit setting was made.  The function is used by the
 * engine when it must decide whether to apply Y-inversion itself
 * before calling the driver, for example when a driver does not
 * support Y-inversion but the device context is memory-backed.
 *
 * @note Installed in g_tblInternal slot 0x61.  The public macro
 *       GreQueryYInversion(a) expands to Gre32Entry3, so the handler
 *       receives (a1, a2, fnCode); a2 is the pmddim-inserted
 *       placeholder replaced with the instance pointer.
 */
GRE_STUB_3 (GreIntQueryYInversionStub)

/*!
 * @brief Internal GRE handler for GreQueryPath - retrieve the current
 *        path data from the device context.
 *
 * @param [in]  a1        Device context handle.
 * @param [in]  a2        Path selector or option flags identifying
 *                        which path data is requested.
 * @param [in]  a3        Pointer to a buffer that receives the path
 *                        data, or NULL to query only the required
 *                        buffer size.
 * @param [out] a4        Pointer to a LONG that receives the buffer
 *                        size required, or NULL to skip the size
 *                        output.
 * @param [in]  a5        Reserved: pmddim-inserted placeholder that
 *                        carries the DC instance pointer.
 * @param [in]  fnCode    High-order WORD=flags; low-order
 *                        WORD=NGreQueryPath.
 *
 * @return ULONG result.
 * @retval non-zero  Path data returned.
 * @retval 0         Error.
 *
 * @par EDM2 Reference
 * GreQueryPath (INCL_GRE_PAX, NGre 0x00004262):
 * "GreQueryPath returns the current path data from the device
 * context.  The path is returned in a format suitable for later
 * playback through the path-drawing primitives, or for inspection by
 * the application when it needs to know the path's current state."
 *
 * @par Support
 * | Simulated | Hooked | Chained |
 * |-----------|--------|---------|
 * |    No     |   No   |   No    |
 *
 * @par Possible Errors
 * The available EDM2 material does not publish a fixed error list
 * for this entry point.  When an error is detected, the handler must
 * call WinSetErrorInfo to post the most specific PMERR_* code that
 * applies.
 *
 * @par Remarks
 * The path returned is the path that the device context is currently
 * building; it may be incomplete if a GreBeginPath call has occurred
 * but no matching GreEndPath has yet been made.  The function does
 * not modify the path state; it only reads it.  The two-call idiom
 * (a3 NULL first to learn how large a buffer is needed, then a3
 * non-NULL to fetch the data) is standard.
 *
 * @note Installed in g_tblInternal slot 0x62.  The public macro
 *       GreQueryPath(a,b,c,d) expands to Gre32Entry6, so the handler
 *       receives (a1, a2, a3, a4, a5, fnCode); a5 is the
 *       pmddim-inserted placeholder replaced with the instance
 *       pointer.
 */
GRE_STUB_6 (GreIntQueryPathStub)

/*!
 * @brief Internal GRE handler for GreAllocateDCData - allocate DC
 *        data of a given size.
 *
 * @param [in] a1         Device context handle.
 * @param [in] a2         Number of bytes of DC data to allocate.
 * @param [in] a3         Reserved: pmddim-inserted placeholder that
 *                        carries the DC instance pointer.
 * @param [in] fnCode     High-order WORD=flags; low-order
 *                        WORD=NGreAllocateDCData.
 *
 * @return ULONG pointer to the allocated DC data, or 0 on failure.
 * @retval non-zero  Address of the allocated DC data.
 * @retval 0         Error.
 *
 * @par EDM2 Reference
 * GreAllocateDCData (INCL_GRE_PAX, NGre 0x00004263):
 * "GreAllocateDCData allocates a block of DC data of the requested
 * size.  The block is owned by the device context and is freed when
 * the DC is closed or when a matching GreFreeDCData call is made."
 *
 * @par Support
 * | Simulated | Hooked | Chained |
 * |-----------|--------|---------|
 * |    No     |   No   |   No    |
 *
 * @par Possible Errors
 * The available EDM2 material does not publish a fixed error list
 * for this entry point.  When an error is detected, the handler must
 * call WinSetErrorInfo to post the most specific PMERR_* code that
 * applies.
 *
 * @par Remarks
 * GreAllocateDCData is GRE-internal and is the mechanism by which a
 * driver obtains per-DC storage for its own private state that does
 * not fit inside the standard DC structures.  The block returned is
 * uninitialized; the driver must initialize it before using it.  The
 * block remains valid for the lifetime of the device context; it is
 * freed automatically when the DC is closed, so the driver does not
 * need to free it explicitly on close unless it wants to release the
 * memory sooner.
 *
 * @note Installed in g_tblInternal slot 0x63.  The public macro
 *       GreAllocateDCData(a,b) expands to Gre32Entry4, so the
 *       handler receives (a1, a2, a3, fnCode); a3 is the
 *       pmddim-inserted placeholder replaced with the instance
 *       pointer.
 */
GRE_STUB_4 (GreIntAllocateDCDataStub)

/*!
 * @brief Internal GRE handler for GreQueryDCData - retrieve the DC
 *        data pointer.
 *
 * @param [in] a1         Device context handle.
 * @param [in] a2         Reserved: pmddim-inserted placeholder that
 *                        carries the DC instance pointer.
 * @param [in] fnCode     High-order WORD=flags; low-order
 *                        WORD=NGreQueryDCData.
 *
 * @return ULONG pointer to the DC data, or 0 on failure.
 * @retval non-zero  Address of the DC data block.
 * @retval 0         Error.
 *
 * @par EDM2 Reference
 * GreQueryDCData (INCL_GRE_PAX, NGre 0x00004264):
 * "GreQueryDCData returns the address of the DC data block that was
 * allocated by GreAllocateDCData.  The function is the read side of
 * the allocation protocol and is used by the driver when it needs to
 * recover a pointer to its per-DC storage after a save/restore
 * cycle."
 *
 * @par Support
 * | Simulated | Hooked | Chained |
 * |-----------|--------|---------|
 * |    No     |   No   |   No    |
 *
 * @par Possible Errors
 * The available EDM2 material does not publish a fixed error list
 * for this entry point.  When an error is detected, the handler must
 * call WinSetErrorInfo to post the most specific PMERR_* code that
 * applies.
 *
 * @par Remarks
 * GreQueryDCData is GRE-internal.  The pointer returned is the same
 * pointer that GreAllocateDCData returned when the block was
 * allocated; it remains valid for the lifetime of the device
 * context.  If no block was ever allocated, the function returns 0
 * and does not post an error.  The returned pointer must not be
 * freed by the caller; the block is owned by the device context.
 *
 * @note Installed in g_tblInternal slot 0x64.  The public macro
 *       GreQueryDCData(a) expands to Gre32Entry3, so the handler
 *       receives (a1, a2, fnCode); a2 is the pmddim-inserted
 *       placeholder replaced with the instance pointer.
 */
GRE_STUB_3 (GreIntQueryDCDataStub)

/*!
 * @brief Internal GRE handler for GreQueryRasterCaps - retrieve the
 *        raster capabilities of the device context.
 *
 * @param [in] a1         Device context handle.
 * @param [in] a2         Reserved: pmddim-inserted placeholder that
 *                        carries the DC instance pointer.
 * @param [in] fnCode     High-order WORD=flags; low-order
 *                        WORD=NGreQueryRasterCaps.
 *
 * @return ULONG bit mask of raster capabilities.
 * @retval 0         No capabilities reported.
 * @retval non-zero  Bit mask of RC_* capability flags.
 *
 * @par EDM2 Reference
 * GreQueryRasterCaps (INCL_GRE_PAX, NGre 0x00000265):
 * "GreQueryRasterCaps returns a bit mask of the raster capabilities
 * of the device context.  The mask reports which raster operations
 * the device supports in hardware and which it simulates in
 * software."
 *
 * @par Support
 * | Simulated | Hooked | Chained |
 * |-----------|--------|---------|
 * |    No     |   No   |   No    |
 *
 * @par Possible Errors
 * The available EDM2 material does not publish a fixed error list
 * for this entry point.  When an error is detected, the handler must
 * call WinSetErrorInfo to post the most specific PMERR_* code that
 * applies.
 *
 * @par Remarks
 * GreQueryRasterCaps is GRE-internal and is the engine-side
 * counterpart of DevQueryCaps.  The bit mask returned corresponds to
 * the RC_* capability flags that an application can query through
 * GpiQueryDeviceCaps; the engine caches the result and reuses it
 * across all queries on the same device context.  A driver that does
 * not distinguish capabilities may return the full mask, indicating
 * that all raster operations are supported.
 *
 * @note Installed in g_tblInternal slot 0x65.  The public macro
 *       GreQueryRasterCaps(a) expands to Gre32Entry3, so the handler
 *       receives (a1, a2, fnCode); a2 is the pmddim-inserted
 *       placeholder replaced with the instance pointer.
 */
GRE_STUB_3 (GreIntQueryRasterCapsStub)

/*!
 * @brief Internal GRE handler for GrePaxStrokeAndFillPath - stroke
 *        and fill a path in one operation.
 *
 * @param [in] a1         Device context handle.
 * @param [in] a2         Option flags selecting the stroke and fill
 *                        behavior.
 * @param [in] a3         Pointer to the path data to stroke and fill.
 * @param [in] a4         Number of path segments in the path.
 * @param [in] a5         Reserved: pmddim-inserted placeholder that
 *                        carries the DC instance pointer.
 * @param [in] fnCode     High-order WORD=flags; low-order
 *                        WORD=NGrePaxStrokeAndFillPath.
 *
 * @return ULONG result.
 * @retval non-zero  Path stroked and filled.
 * @retval 0         Error.
 *
 * @par EDM2 Reference
 * GrePaxStrokeAndFillPath (INCL_GRE_PAX, NGre 0x00004266):
 * "GrePaxStrokeAndFillPath strokes and fills a path in a single
 * operation.  The function is an extension to the classic GPI path
 * API that combines the effects of GreStrokePath and GreFillPath into
 * one driver call, allowing the driver to avoid traversing the path
 * twice."
 *
 * @par Support
 * | Simulated | Hooked | Chained |
 * |-----------|--------|---------|
 * |    No     |   No   |   No    |
 *
 * @par Possible Errors
 * The available EDM2 material does not publish a fixed error list
 * for this entry point.  When an error is detected, the handler must
 * call WinSetErrorInfo to post the most specific PMERR_* code that
 * applies.
 *
 * @par Remarks
 * GrePaxStrokeAndFillPath is GRE-internal and is one of the
 * presentation architecture extension (PAX) entry points.  The order
 * in which the stroke and fill are applied is controlled by a2; the
 * default order matches the classic GPI behavior where the fill is
 * applied first and the stroke is drawn on top.  A driver that does
 * not implement the combined operation may chain to the engine
 * default, which calls GreStrokePath and GreFillPath in sequence.
 *
 * @note Installed in g_tblInternal slot 0x66.  The public macro
 *       GrePaxStrokeAndFillPath(a,b,c,d) expands to Gre32Entry6, so
 *       the handler receives (a1, a2, a3, a4, a5, fnCode); a5 is the
 *       pmddim-inserted placeholder replaced with the instance
 *       pointer.
 */
GRE_STUB_6 (GreIntPaxStrokeAndFillPathStub)

/*!
 * @brief Internal GRE handler for GreQueryNearestPaletteIndex -
 *        find the palette index closest to a given RGB color.
 *
 * @param [in] a1         Device context handle.
 * @param [in] a2         Pointer to an RGB2 structure giving the
 *                        color whose nearest palette index is
 *                        requested.
 * @param [in] a3         Reserved: pmddim-inserted placeholder that
 *                        carries the DC instance pointer.
 * @param [in] fnCode     High-order WORD=flags; low-order
 *                        WORD=NGreQueryNearestPaletteIndex.
 *
 * @return ULONG palette index closest to the requested color.
 * @retval any  Palette index in the range supported by the device.
 *
 * @par EDM2 Reference
 * GreQueryNearestPaletteIndex (INCL_GRE_PALETTE, NGre 0x00000267):
 * "GreQueryNearestPaletteIndex returns the index of the palette entry
 * whose RGB value most closely matches the color supplied by the
 * caller.  The function is used by the engine when it must map an
 * application-requested color to a palette entry for display on a
 * palettized device."
 *
 * @par Support
 * | Simulated | Hooked | Chained |
 * |-----------|--------|---------|
 * |    No     |   No   |   No    |
 *
 * @par Possible Errors
 * The available EDM2 material does not publish a fixed error list
 * for this entry point.  When an error is detected, the handler must
 * call WinSetErrorInfo to post the most specific PMERR_* code that
 * applies.
 *
 * @par Remarks
 * GreQueryNearestPaletteIndex is GRE-internal.  The distance metric
 * used to select the nearest index is implementation-defined;
 * drivers normally use a squared Euclidean distance in RGB space.
 * A driver whose device has no palette restrictions may return the
 * index component of a2 unchanged or 0, at the driver's discretion.
 * The palette consulted is the device palette of the DC, not the
 * logical palette; the engine translates between the two as needed.
 *
 * @note Installed in g_tblInternal slot 0x67.  The public macro
 *       GreQueryNearestPaletteIndex(a,b) expands to Gre32Entry4, so
 *       the handler receives (a1, a2, a3, fnCode); a3 is the
 *       pmddim-inserted placeholder replaced with the instance
 *       pointer.
 */
GRE_STUB_4 (GreIntQueryNearestPaletteIndexStub)

/*!
 * @brief Internal GRE handler for GreSetFontMappingFlags - set the
 *        font-mapping flags of the device context.
 *
 * @param [in] a1         Device context handle.
 * @param [in] a2         New font-mapping flags.
 * @param [in] a3         Reserved: pmddim-inserted placeholder that
 *                        carries the DC instance pointer.
 * @param [in] fnCode     High-order WORD=flags; low-order
 *                        WORD=NGreSetFontMappingFlags.
 *
 * @return LONG previous font-mapping flags, or negative on error.
 * @retval >=0  Font-mapping flags in effect before the call.
 * @retval <0   Error.
 *
 * @par EDM2 Reference
 * GreSetFontMappingFlags (INCL_GRE_DEVMISC2, NGre 0x00004268):
 * "GreSetFontMappingFlags sets the font-mapping flags for the device
 * context.  The flags control how the engine chooses between
 * multiple candidate fonts when several fonts match the requested
 * attributes, and how it substitutes a font when no exact match is
 * available."
 *
 * @par Support
 * | Simulated | Hooked | Chained |
 * |-----------|--------|---------|
 * |    No     |   No   |   No    |
 *
 * @par Possible Errors
 * The available EDM2 material does not publish a fixed error list
 * for this entry point.  When an error is detected, the handler must
 * call WinSetErrorInfo to post the most specific PMERR_* code that
 * applies.
 *
 * @par Remarks
 * The font-mapping flags are per-DC and persist until the DC is
 * closed or the flags are changed again.  The function returns the
 * previous value so that the caller can restore it later without
 * having to query it first.  A driver that does not support font
 * mapping flags may accept the call and store the value, returning
 * the previous value so that the engine can proceed.
 *
 * @note Installed in g_tblInternal slot 0x68.  The public macro
 *       GreSetFontMappingFlags(a,b) expands to Gre32Entry4, so the
 *       handler receives (a1, a2, a3, fnCode); a3 is the
 *       pmddim-inserted placeholder replaced with the instance
 *       pointer.
 */
GRE_STUB_4 (GreIntSetFontMappingFlagsStub)

/*!
 * @brief Internal GRE handler for GreUnloadPD - unload a presentation
 *        driver.
 *
 * @param [in] a1         Device context handle.
 * @param [in] a2         Presentation driver identifier to unload.
 * @param [in] a3         Reserved: pmddim-inserted placeholder that
 *                        carries the DC instance pointer.
 * @param [in] fnCode     High-order WORD=flags; low-order
 *                        WORD=NGreUnloadPD.
 *
 * @return PVOID result.
 * @retval non-zero  Driver unloaded successfully.
 * @retval NULL      Error.
 *
 * @par EDM2 Reference
 * GreUnloadPD (INCL_GRE_DEVICE, NGre 0x0000026E):
 * "GreUnloadPD unloads a presentation driver that was previously
 * loaded by the graphics engine.  The driver must not be in use by
 * any open device context at the time of the call; attempting to
 * unload a driver that is still active is rejected."
 *
 * @par Support
 * | Simulated | Hooked | Chained |
 * |-----------|--------|---------|
 * |    No     |   No   |   No    |
 *
 * @par Possible Errors
 * The available EDM2 material does not publish a fixed error list
 * for this entry point.  When an error is detected, the handler must
 * call WinSetErrorInfo to post the most specific PMERR_* code that
 * applies.
 *
 * @par Remarks
 * GreUnloadPD is GRE-internal and is the teardown side of the
 * presentation-driver lifecycle.  The engine invokes it when the
 * application asks to unload a driver through DevUnloadPD, or during
 * system shutdown when all presentation drivers must release their
 * resources.  A driver that is still referenced by one or more open
 * device contexts must refuse the call and leave the driver loaded;
 * the engine will retry the unload after the remaining contexts are
 * closed.
 *
 * @note Installed in g_tblInternal slot 0x6E.  The public macro
 *       GreUnloadPD(a,b) expands to Gre32Entry4, so the handler
 *       receives (a1, a2, a3, fnCode); a3 is the pmddim-inserted
 *       placeholder replaced with the instance pointer.
 */
GRE_STUB_4 (GreIntUnloadPDStub)

/*!
 *  @brief Driver dispatcher table. All functions CAN be hooked, some MUST
 *  be hooked. Some MUST be chained, some CAN be chained
 */
DISPATCHER g_tblDriver = {
    /* 0x00 0x4000 */ (PFN)GetArcParameters,
    /* 0x01 0x4001 */ (PFN)SetArcParameters,
    /* 0x02 0x4002 */ (PFN)Arc,
    /* 0x03 0x4003 */ (PFN)PartialArc,
    /* 0x04 0x4004 */ (PFN)FullArcInterior,
    /* 0x05 0x4005 */ (PFN)FullArcBoundary,
    /* 0x06 0x4006 */ (PFN)FullArcBoth,
    /* 0x07 0x4007 */ (PFN)BoxInterior,
    /* 0x08 0x4008 */ (PFN)BoxBoundary,
    /* 0x09 0x4009 */ (PFN)BoxBoth,
    /* 0x0A 0x400A */ (PFN)PolyFillet,
    /* 0x0B 0x400B */ (PFN)PolyFilletSharp,
    /* 0x0C 0x400C */ (PFN)PolySpline,
    /* 0x0D 0x400D */ (PFN)Oval,
    /* 0x0E 0x400E */ (PFN)CookWholePath,
    /* 0x0F 0x400F */ (PFN)CookPathCurves,
    /* 0x10 0x4010 */ (PFN)BoxExclusive,
    /* 0x11 0x4011 */ (PFN)RenderPath,
    /* 0x12 0x4012 */ (PFN)GreDrvOpenScreenChangeArea,
    /* 0x13 0x4013 */ (PFN)GreDrvGetScreenChangeArea,
    /* 0x14 0x4014 */ (PFN)GreDrvCloseScreenChangeArea,
    /* 0x15 ------ */ NULL,
    /* 0x16 0x4016 */ NULL, // Mandatory
    /* 0x17 0x4017 */ NULL, // Mandatory
    /* 0x18 0x4018 */ NULL, // Mandatory
    /* 0x19 0x4019 */ (PFN)PolyLine, // Mandatory, can chain
    /* 0x1A 0x401A */ NULL, // Mandatory
    /* 0x1B 0x401B */ NULL, // Mandatory @todo see desc of Mandatory table
    /* 0x1C 0x401C */ NULL, // Mandatory @todo see desc of Mandatory table
    /* 0x1D 0x401D */ (PFN)GreDrvGetScreenBits,
    /* 0x1E 0x401E */ (PFN)GreDrvSetScreenBits,
    /* 0x1F -------- */ NULL,
    /* 0x20 -------- */ NULL,
    /* 0x21 -------- */ NULL,
    /* 0x22 0x6022 */ (PFN)DrawBits,
    /* 0x23 0x6023 */ NULL, // Mandatory
    /* 0x24 0x4024 */ NULL, // Mandatory
    /* 0x25 0x4025 */ NULL, // Mandatory
    /* 0x26 0x6026 */ (PFN)Bitblt, // Mandatory, can chain
    /* 0x27 0x6027 */ NULL, // Mandatory
    /* 0x28 0x4028 */ NULL, // Mandatory
    /* 0x29 0x4029 */ NULL, // Mandatory
    /* 0x2A 0x602A */ (PFN)ScanLR,
    /* 0x2B 0x602B */ (PFN)FloodFill,
    /* 0x2C 0x402C */ (PFN)SaveScreenBits, // Mandatory for display, simulate for others
    /* 0x2D 0x402D */ (PFN)RestoreScreenBits, // Mandatory for display, simulate for others
    /* 0x2E 0x602E */ NULL, // Mandatory
    /* 0x2F 0x402F */ (PFN)DeviceSetCursor, // Mandatory for display, simulate for others
    /* 0x30 0x6030 */ NULL, // Mandatory
    /* 0x31 0x6031 */ NULL, // Mandatory
    /* 0x32 0x4032 */ (PFN)SetColorCursor, // Mandatory for display, simulate for others
    /* 0x33 -------- */ NULL,
    /* 0x34 -------- */ NULL,
    /* 0x35 0x5035 */ (PFN)CharString, // Mandatory, can chain
    /* 0x36 0x7036 */ (PFN)CharStringPos, // Mandatory, can chain
    /* 0x37 0x5037 */ NULL, // Mandatory
    /* 0x38 0x5038 */ NULL, // Mandatory
    /* 0x39 0x5039 */ NULL, // Mandatory
    /* 0x3A 0x403A */ NULL, // Mandatory
    /* 0x3B 0x403B */ (PFN)GreDrvCharRect,
    /* 0x3C 0x403C */ (PFN)GreDrvCharStr,
    /* 0x3D 0x403D */ (PFN)GreDrvScrollRect,
    /* 0x3E 0x403E */ (PFN)GreDrvUpdateCursor,
    /* 0x3F 0x403F */ (PFN)DeviceSetPointer,
    /* 0x40 -------- */ NULL,
    /* 0x41 -------- */ NULL,
    /* 0x42 -------- */ NULL,
    /* 0x43 -------- */ NULL,
    /* 0x44 -------- */ NULL,
    /* 0x45 -------- */ NULL,
    /* 0x46 0x4046 */ (PFN)BeginArea,
    /* 0x47 0x4047 */ (PFN)EndArea,
    /* 0x48 0x4048 */ (PFN)BeginPath,
    /* 0x49 0x4049 */ (PFN)EndPath,
    /* 0x4A 0x404A */ (PFN)CloseFigure,
    /* 0x4B 0x404B */ (PFN)FillPath,
    /* 0x4C 0x404C */ (PFN)OutlinePath,
    /* 0x4D 0x404D */ (PFN)ModifyPath,
    /* 0x4E 0x404E */ (PFN)StrokePath,
    /* 0x4F 0x404F */ (PFN)GreDrvSelectClipPath,
    /* 0x50 0x4050 */ (PFN)SavePath,
    /* 0x51 0x4051 */ (PFN)RestorePath,
    /* 0x52 0x4052 */ (PFN)GreDrvClip1DPath,
    /* 0x53 0x4053 */ (PFN)GreDrvDrawRawPath,
    /* 0x54 0x4054 */ (PFN)GreDrvDrawCookedPath,
    /* 0x55 0x6055 */ (PFN)AreaSetAttributes,
    /* 0x56 0x4056 */ (PFN)PolygonSet,
    /* 0x57 0x4057 */ (PFN)GreDrvPathToRegion,
    /* 0x58 0x4058 */ (PFN)DrawRLE,
    /* 0x59 0x4059 */ (PFN)DevicePolygonSet,
    /* 0x5A -------- */ NULL,
    /* 0x5B -------- */ NULL,
    /* 0x5C 0x405C */ (PFN)Polygon3d,
    /* 0x5D 0x405D */ (PFN)GetRegionBox,
    /* 0x5E 0x405E */ (PFN)GetRegionRects,
    /* 0x5F 0x405F */ (PFN)OffsetRegion,
    /* 0x60 0x4060 */ (PFN)PtInRegion,
    /* 0x61 0x4061 */ (PFN)RectInRegion,
    /* 0x62 0x4062 */ (PFN)CreateRectRegion,
    /* 0x63 0x4063 */ (PFN)DestroyRegion,
    /* 0x64 0x4064 */ (PFN)SetRectRegion,
    /* 0x65 0x4065 */ (PFN)CombineRegion,
    /* 0x66 0x4066 */ (PFN)CombineRectRegion,
    /* 0x67 0x4067 */ (PFN)CombineShortLineRegion,
    /* 0x68 0x4068 */ (PFN)EqualRegion,
    /* 0x69 0x4069 */ (PFN)PaintRegion,
    /* 0x6A 0x406A */ (PFN)SetRegionOwner,
    /* 0x6B 0x406B */ (PFN)FrameRegion,
    /* 0x6C -------- */ NULL,
    /* 0x6D -------- */ NULL,
    /* 0x6E 0x406E */ (PFN)GetClipBox,
    /* 0x6F 0x406F */ (PFN)GetClipRects,
    /* 0x70 0x4070 */ (PFN)OffsetClipRegion,
    /* 0x71 0x4071 */ (PFN)PtVisible,
    /* 0x72 0x4072 */ (PFN)RectVisible,
    /* 0x73 0x4073 */ (PFN)QueryClipRegion,
    /* 0x74 0x4074 */ (PFN)SelectClipRegion,
    /* 0x75 0x4075 */ (PFN)IntersectClipRectangle,
    /* 0x76 0x4076 */ (PFN)ExcludeClipRectangle,
    /* 0x77 0x4077 */ (PFN)SetXformRect,
    /* 0x78 -------- */ NULL,
    /* 0x79 -------- */ NULL,
    /* 0x7A -------- */ NULL,
    /* 0x7B 0x407B */ (PFN)SaveRegion,
    /* 0x7C 0x407C */ (PFN)RestoreRegion,
    /* 0x7D 0x407D */ (PFN)ClipPathCurves,
    /* 0x7E 0x407E */ (PFN)SelectPathRegion,
    /* 0x7F 0x407F */ (PFN)RegionSelectBitmap,
    /* 0x80 0x4080 */ (PFN)CopyClipRegion,
    /* 0x81 0x4081 */ (PFN)SetupDC,
    /* 0x82 -------- */ NULL,
    /* 0x83 0x4083 */ (PFN)GetPageUnits,
    /* 0x84 0x4084 */ (PFN)SetPageUnits,
    /* 0x85 0x4085 */ (PFN)GetModelXform,
    /* 0x86 0x4086 */ (PFN)SetModelXform,
    /* 0x87 0x4087 */ (PFN)GetWindowViewportXform,
    /* 0x88 0x4088 */ (PFN)SetWindowViewportXform,
    /* 0x89 0x4089 */ (PFN)GetGlobalViewingXform,
    /* 0x8A 0x408A */ (PFN)SetGlobalViewingXform,
    /* 0x8B 0x408B */ (PFN)SaveXformData,
    /* 0x8C 0x408C */ (PFN)RestoreXformData,
    /* 0x8D 0x408D */ (PFN)GetPageViewport,
    /* 0x8E 0x408E */ (PFN)SetPageViewport,
    /* 0x8F -------- */ NULL,
    /* 0x90 -------- */ NULL,
    /* 0x91 0x4091 */ (PFN)GetGraphicsField,
    /* 0x92 0x4092 */ (PFN)SetGraphicsField,
    /* 0x93 0x4093 */ (PFN)GetViewingLimits,
    /* 0x94 0x4094 */ (PFN)SetViewingLimits,
    /* 0x95 0x4095 */ (PFN)QueryViewportSize,
    /* 0x96 0x4096 */ (PFN)Convert,
    /* 0x97 0x4097 */ (PFN)GreDrvConvertPath,
    /* 0x98 0x4098 */ (PFN)SaveXform,
    /* 0x99 0x4099 */ (PFN)RestoreXform,
    /* 0x9A 0x409A */ (PFN)MultiplyXforms,
    /* 0x9B 0x409B */ (PFN)ConvertWithMatrix,
    /* 0x9C -------- */ NULL,
    /* 0x9D 0x609D */ (PFN)GreDrvDeviceGetAttributes,
    /* 0x9E 0x409E */ (PFN)GreDrvDeviceSetAVIOFont2,
    /* 0x9F -------- */ NULL,
    /* 0xA0 0x40A0 */ (PFN)GreDrvGetPairKerningTable,
    /* 0xA1 0x40A1 */ (PFN)GreDrvDeviceSetAVIOFont,
    /* 0xA2 0x60A2 */ (PFN)GreDrvDeviceSetAttributes,
    /* 0xA3 0x60A3 */ (PFN)GreDrvDeviceSetGlobalAttribute,
    /* 0xA4 0x40A4 */ (PFN)NotifyClipChange,
    /* 0xA5 0x40A5 */ (PFN)GreDrvNotifyTransformChange,
    /* 0xA6 0x40A6 */ (PFN)GreDrvRealizeFont,
    /* 0xA7 0x40A7 */ (PFN)GreDrvErasePS,
    /* 0xA8 0x40A8 */ (PFN)GreDrvSetStyleRatio,
    /* 0xA9 0x40A9 */ (PFN)GreDrvDeviceQueryFontAttributes,
    /* 0xAA 0x40AA */ (PFN)GreDrvDeviceQueryFonts,
    /* 0xAB 0x40AB */ (PFN)GreDrvDeviceInvalidateVisRegion,
    /* 0xAC 0x40AC */ (PFN)GreDrvGetPickWindow,
    /* 0xAD 0x40AD */ (PFN)GreDrvSetPickWindow,
    /* 0xAE 0x40AE */ (PFN)GreDrvResetBounds,
    /* 0xAF 0x40AF */ (PFN)GreDrvGetBoundsData,
    /* 0xB0 0x40B0 */ (PFN)GreDrvAccumulateBounds,
    /* 0xB1 0x40B1 */ (PFN)GreDrvGetExtraError,
    /* 0xB2 0x40B2 */ (PFN)GreDrvSetExtraError,
    /* 0xB3 0x40B3 */ (PFN)GreDrvGetCodePage,
    /* 0xB4 0x40B4 */ (PFN)GreDrvSetCodePage,
    /* 0xB5 0x40B5 */ (PFN)GreDrvLockDevice,
    /* 0xB6 0x40B6 */ (PFN)GreDrvUnlockDevice,
    /* 0xB7 0x40B7 */ (PFN)GreDrvDeath,
    /* 0xB8 0x40B8 */ (PFN)GreDrvResurrection,
    /* 0xB9 -------- */ NULL,
    /* 0xBA 0x40BA */ (PFN)GreDrvGetDCOrigin,
    /* 0xBB 0x40BB */ NULL,
    /* 0xBC 0x40BC */ (PFN)GreDrvGetLineOrigin,
    /* 0xBD 0x40BD */ (PFN)GreDrvSetLineOrigin,
    /* 0xBE 0x40BE */ (PFN)GreDrvGetStyleRatio,
    /* 0xBF -------- */ NULL,
    /* 0xC0 -------- */ NULL,
    /* 0xC1 -------- */ NULL,
    /* 0xC2 -------- */ NULL,
    /* 0xC3 0x60C3 */ (PFN)GreDrvQueryColorData,
    /* 0xC4 0x60C4 */ (PFN)GreDrvQueryLogColorTable,
    /* 0xC5 0x60C5 */ (PFN)GreDrvCreateLogColorTable,
    /* 0xC6 0x60C6 */ (PFN)GreDrvRealizeColorTable,
    /* 0xC7 0x60C7 */ (PFN)GreDrvUnrealizeColorTable,
    /* 0xC8 0x40C8 */ (PFN)GreDrvQueryRealColors,
    /* 0xC9 0x40C9 */ (PFN)GreDrvQueryNearestColor,
    /* 0xCA 0x60CA */ (PFN)GreDrvQueryColorIndex,
    /* 0xCB 0x60CB */ (PFN)GreDrvQueryRGBColor,
    /* 0xCC 0x60CC */ (PFN)GreDrvQueryDevFntMetrics,
    /* 0xCD 0x40CD */ (PFN)GreDrvDeviceEnableYInversion,
    /* 0xCE -------- */ NULL,
    /* 0xCF -------- */ NULL,
    /* 0xD0 0x40D0 */ (PFN)GreDrvQueryDeviceBitmaps,
    /* 0xD1 0x40D1 */ NULL,
    /* 0xD2 0x40D2 */ (PFN)GreDrvEscape,
    /* 0xD3 0x40D3 */ (PFN)GreDrvQueryHardcopyCaps,
    /* 0xD4 0x40D4 */ (PFN)GreDrvQueryDevResource2,
    /* 0xD5 0x40D5 */ (PFN)DeviceCreatePalette,
    /* 0xD6 0x40D6 */ (PFN)DeviceDeletePalette,
    /* 0xD7 0x40D7 */ (PFN)DeviceSetPaletteEntries,
    /* 0xD8 0x40D8 */ (PFN)DeviceAnimatePalette,
    /* 0xD9 0x40D9 */ (PFN)DeviceResizePalette,
    /* 0xDA 0x40DA */ (PFN)RealizePalette,
    /* 0xDB 0x40DB */ (PFN)QueryHWPaletteInfo,
    /* 0xDC 0x40DC */ (PFN)UpdateColors,
    /* 0xDD 0x40DD */ (PFN)QueryPaletteRealization,
    /* 0xDE 0x40DE */ (PFN)GreDrvGetVisRects
};

/*! @brief Internal dispatch table. */
static PFN g_tblInternal[GRE_DISPATCH_SIZE] = {
    /* 0x00 */ (PFN)OpenDC,
    /* 0x01 */ (PFN)CloseDC,
    /* 0x02 */ (PFN)GreIntResetDCStub,
    /* 0x03 */ (PFN)GreIntGetHandleStub,
    /* 0x04 */ (PFN)GreIntSetHandleStub,
    /* 0x05 */ (PFN)GreIntGetProcessControlStub,
    /* 0x06 */ (PFN)GreIntSetProcessControlStub,
    /* 0x07 */ (PFN)GreIntSaveDCStub,
    /* 0x08 */ (PFN)GreIntRestoreDCStub,
    /* 0x09 */ (PFN)GreIntQueryDeviceNames,
    /* 0x0A */ (PFN)QueryEngineVersion,
    /* 0x0B */ (PFN)SetDCOwner,
    /* 0x0C */ (PFN)GreIntQueryBitmapSelectionStub,
    /* 0x0D */ (PFN)GreIntGetBitmapInfoHeaderStub,
    /* 0x0E */ (PFN)GreIntConvertBitmapDataStub,
    /* 0x0F */ (PFN)GreIntInvalidateVisRegionStub,
    /* 0x10 */ (PFN)GreIntCreateBitmapStub,
    /* 0x11 */ (PFN)GreIntDeleteBitmapStub,
    /* 0x12 */ (PFN)GreIntSelectBitmapStub,
    /* 0x13 */ (PFN)GreIntGetBitmapParametersStub,
    /* 0x14 */ (PFN)GreIntGetBitmapDimensionStub,
    /* 0x15 */ (PFN)GreIntSetBitmapDimensionStub,
    /* 0x16 */ (PFN)GreIntSetCursorStub,
    /* 0x17 */ (PFN)GreIntGetAttributesStub,
    /* 0x18 */ (PFN)GreIntSetAttributesStub,
    /* 0x19 */ (PFN)GreIntSetGlobalAttributeStub,
    /* 0x1A */ (PFN)GreIntSetBitmapOwnerStub,
    /* 0x1B */ (PFN)GreIntGetDefaultAttributesStub,
    /* 0x1C */ (PFN)GreIntSetDefaultAttributesStub,
    /* 0x1D */ (PFN)GreIntGetDefaultArcParametersStub,
    /* 0x1E */ (PFN)GreIntSetDefaultArcParametersStub,
    /* 0x1F */ (PFN)GreIntGetDefaultViewingLimitsStub,
    /* 0x20 */ (PFN)GreIntSetDefaultViewingLimitsStub,
    /* 0x21 */ (PFN)GreIntInitializeAttributesStub,
    /* 0x22 */ (PFN)GreIntDeleteSetIdStub,
    /* 0x23 */ (PFN)GreIntQueryNumberSetIdsStub,
    /* 0x24 */ (PFN)GreIntQuerySetIdsStub,
    /* 0x25 */ (PFN)GreIntQueryBitmapHandleStub,
    /* 0x26 */ (PFN)GreIntSetBitmapIDStub,
    /* 0x27 */ (PFN)GreIntCopyDCLoadDataStub,
    /* 0x28 */ (PFN)GreIntQuerySetIdUsageStub,
    /* 0x29 */ (PFN)GreIntGetHandleStub,
    /* 0x2A */ (PFN)GreIntGetHandleStub,
    /* 0x2B */ (PFN)GreIntQueryFullFontFileDescriptionsStub,
    /* 0x2C */ (PFN)GreIntQueryLogicalFontStub,
    /* 0x2D */ (PFN)GreIntCreateLogicalFontStub,
    /* 0x2E */ (PFN)GreIntLoadFontStub,
    /* 0x2F */ (PFN)GreIntUnloadFontStub,
    /* 0x30 */ (PFN)GreIntQueryFontsStub,
    /* 0x31 */ (PFN)GreIntQueryFontAttributesStub,
    /* 0x32 */ (PFN)GreIntInstallIFIStub,
    /* 0x33 */ (PFN)GreIntLoadPublicFontStub,
    /* 0x34 */ (PFN)GreIntUnLoadPublicFontStub,
    /* 0x35 */ (PFN)GreIntQueryCodePageVectorStub,
    /* 0x36 */ (PFN)GreIntQueryFontFileDescriptionsStub,
    /* 0x37 */ (PFN)GreIntQueryFaceStringStub,
    /* 0x38 */ (PFN)GreIntQueryFontActionStub,
    /* 0x39 */ (PFN)GreIntAccumulateJournalFileStub,
    /* 0x3A */ (PFN)GreIntCreateJournalFileStub,
    /* 0x3B */ (PFN)GreIntDeleteJournalFileStub,
    /* 0x3C */ (PFN)GreIntStartJournalFileStub,
    /* 0x3D */ (PFN)GreIntStopJournalFileStub,
    /* 0x3E */ (PFN)GreIntPlayJournalFileStub,
    /* 0x3F */ (PFN)GreIntOpenJournalFileStub,
    /* 0x40 */ (PFN)CreatePalette,
    /* 0x41 */ (PFN)DeletePalette,
    /* 0x42 */ (PFN)SelectPalette,
    /* 0x43 */ (PFN)SetPaletteEntries,
    /* 0x44 */ (PFN)AnimatePalette,
    /* 0x45 */ (PFN)QueryPalette,
    /* 0x46 */ (PFN)QueryPaletteInfo,
    /* 0x47 */ (PFN)SetPaletteOwner,
    /* 0x48 */ (PFN)ResizePalette,
    /* 0x49 */ (PFN)QueryDefaultPaletteInfo,
    /* 0x4A */ (PFN)GreIntGetHandleStub,
    /* 0x4B */ (PFN)GreIntGetHandleStub,
    /* 0x4C */ (PFN)GreIntGetHandleStub,
    /* 0x4D */ (PFN)GreIntGetHandleStub,
    /* 0x4E */ (PFN)GreIntGetHandleStub,
    /* 0x4F */ (PFN)GreIntGetHandleStub,
    /* 0x50 */ (PFN)GreIntCreateFontHandleStub,
    /* 0x51 */ (PFN)GreIntQueryFontHandleStub,
    /* 0x52 */ (PFN)GreIntSelectFontHandleStub,
    /* 0x53 */ (PFN)GreIntDeleteFontHandleStub,
    /* 0x54 */ (PFN)GreIntSetFontHandleOwnerStub,
    /* 0x55 */ (PFN)GreIntQueryCodePageObjectStub,
    /* 0x56 */ (PFN)QueryCharOutline,
    /* 0x57 */ (PFN)RealizeString,
    /* 0x58 */ (PFN)QueryCharMetricsTable,
    /* 0x59 */ (PFN)BeginInkPath,
    /* 0x5A */ (PFN)EndInkPath,
    /* 0x5B */ (PFN)StrokeInkPath,
    /* 0x5C */ (PFN)GreIntPaxGetPolyFillModeStub,
    /* 0x5D */ (PFN)GreIntPaxSetPolyFillModeStub,
    /* 0x5E */ (PFN)GreIntQueryMitreLimitStub,
    /* 0x5F */ (PFN)GreIntSetMitreLimitStub,
    /* 0x60 */ (PFN)GreIntEnableYInversionStub,
    /* 0x61 */ (PFN)GreIntQueryYInversionStub,
    /* 0x62 */ (PFN)GreIntQueryPathStub,
    /* 0x63 */ (PFN)GreIntAllocateDCDataStub,
    /* 0x64 */ (PFN)GreIntQueryDCDataStub,
    /* 0x65 */ (PFN)GreIntQueryRasterCapsStub,
    /* 0x66 */ (PFN)GreIntPaxStrokeAndFillPathStub,
    /* 0x67 */ (PFN)GreIntQueryNearestPaletteIndexStub,
    /* 0x68 */ (PFN)GreIntSetFontMappingFlagsStub,
    /* 0x69 */ (PFN)QueryTabbedTextExtent,
    /* 0x6A */ (PFN)TabbedCharStringAt,
    /* 0x6B */ (PFN)GreIntResetDC2Stub,
    /* 0x6C */ (PFN)GreIntGetHandleStub,
    /* 0x6D */ (PFN)GreIntGetHandleStub,
    /* 0x6E */ (PFN)GreIntUnloadPDStub,
    /* 0x6F..0xFF */ (PFN)GreIntGetHandleStub
};

/* ======================================================================== */
/*  Static helpers                                                        */
/* ======================================================================== */

/*!
 * @brief Count the number of driver-table entries replaced by the
 *        presentation driver.
 *
 * @return Number of entries in g_tblDriver that differ from the
 *         pre-FillLogicalDeviceBlock snapshot in g_tblDriverBefore.
 * @retval >=0  Count of hooked entries, between 0 and
 *              MAXTABLEENTRIES.
 *
 * @note Called by LoadGre2Sdl after FillLogicalDeviceBlock completes,
 *       purely for diagnostic logging.  The count is not used to
 *       decide whether the driver is accepted; acceptance is based on
 *       the mandatory-slot checks performed separately.
 */
int HookedCount(void)
{
    int i, n = 0;
    for (i = 0; i < MAXTABLEENTRIES; i++) {
        if (g_tblDriver.pfnTblEntry[i] != g_tblDriverBefore[i]) n++;
    }
    return n;
}

/*!
 * @brief Return the number of entries in g_mandatorySlots.
 *
 * @return MANDATORY_COUNT.
 * @retval MANDATORY_COUNT  Number of mandatory slots.
 *
 * @note Public accessor added so that Fs_dc.cpp can iterate the
 *       mandatory table without including gre.cpp directly; the
 *       g_mandatorySlots array itself remains private to gre.cpp.
 */
int MandatoryCount(void)
{
    return MANDATORY_COUNT;
}

/*!
 * @brief Return the number of entries in g_mandatoryDisplaySlots.
 *
 * @return MANDATORY_DISPLAY_COUNT.
 * @retval MANDATORY_DISPLAY_COUNT  Number of display-mandatory slots.
 *
 * @note Public accessor added so that Fs_dc.cpp can iterate the
 *       display-mandatory table without including gre.cpp directly;
 *       the g_mandatoryDisplaySlots array itself remains private to
 *       gre.cpp.
 */
int MandatoryDisplayCount(void)
{
    return MANDATORY_DISPLAY_COUNT;
}

/*!
 * @brief Return the NGre* code of the given mandatory slot.
 *
 * @param [in] index  Zero-based index into g_mandatorySlots.
 *
 * @return NGre* code at the given index.
 * @retval any  Entry value; caller must ensure index is in range.
 *
 * @note Public accessor added so that Fs_dc.cpp can iterate the
 *       mandatory table without including gre.cpp directly.
 */
ULONG MandatorySlot(int index)
{
    return g_mandatorySlots[index];
}

/*!
 * @brief Return the NGre* code of the given display-mandatory slot.
 *
 * @param [in] index  Zero-based index into g_mandatoryDisplaySlots.
 *
 * @return NGre* code at the given index.
 * @retval any  Entry value; caller must ensure index is in range.
 *
 * @note Public accessor added so that Fs_dc.cpp can iterate the
 *       display-mandatory table without including gre.cpp directly.
 */
ULONG MandatoryDisplaySlot(int index)
{
    return g_mandatoryDisplaySlots[index];
}

/*!
 * @brief Select the dispatch table that handles a given NGre* code.
 *
 * @param [in] fnCode  High-order WORD=flags; low-order WORD=NGre*.
 *
 * @return Pointer to the first entry of the selected table.
 * @retval g_tblInternal  Bit 9 of fnCode (mask 0x0200) is set.
 * @retval g_tblDriver.pfnTblEntry  Bit 9 is clear; the call goes
 *                        through the driver dispatch table.
 *
 * @note The returned pointer is the base of the table, not the
 *       entry; callers must still index into it by fnCode & 0xFF.
 *       SelectTable itself performs no bounds checking; that is
 *       done by GetHandler before calling SelectTable.
 */
static PFN *SelectTable(ULONG fnCode)
{
    return (fnCode & 0x0200UL) ? g_tblInternal : g_tblDriver.pfnTblEntry;
}

/*!
 * @brief Look up the handler for a given NGre* code.
 *
 * @param [in] fnCode  High-order WORD=flags; low-order WORD=NGre*.
 *
 * @return Handler pointer for the requested code, or NULL when the
 *         code is out of range or has no handler.
 * @retval non-NULL  Handler from g_tblInternal or g_tblDriver.
 * @retval NULL      The slot is outside the table bounds or the
 *                   entry is NULL.
 *
 * @note GetHandler applies the bounds check for the driver table:
 *       because MAXTABLEENTRIES may be smaller than 256, a fnCode
 *       whose low byte is at or above MAXTABLEENTRIES and whose bit 9
 *       is clear has no slot and is rejected with NULL.  The internal
 *       table is always GRE_DISPATCH_SIZE (256) entries long, so no
 *       bounds check is needed for it.  The caller (Gre32EntryN) is
 *       expected to translate a NULL return into GPI_ERROR.
 */
static PFN GetHandler(ULONG fnCode)
{
    ULONG slot = fnCode & 0xFF;
    if (!(fnCode & 0x0200UL) && slot >= MAXTABLEENTRIES) return NULL;
    return SelectTable(fnCode)[slot];
}

/* ======================================================================== */
/*  Gre32EntryN                                                           */
/* ======================================================================== */

extern "C" {

ULONG APIENTRY Gre32Entry2(ULONG a, ULONG fnCode)
{
    int   ctx = F_DbgCtxEnterf(F_DBG_SEC_GRE, F_DBG_LVL_VERBOSE,
                               "[GRE] Gre32Entry2(fn=0x%lx(%s), a=0x%lx)",
                               (unsigned long)fnCode, GreFuncName(fnCode), (unsigned long)a);
    PFN   h   = GetHandler(fnCode);
    ULONG rc;

    if (!h) {
        F_DbgCtxExitf(ctx, "GPI_ERROR (bad fnCode 0x%lx)", (unsigned long)fnCode);
        return (ULONG)GPI_ERROR;
    }
    rc = ((PFN_GRE2)h)(a, fnCode);
    F_DbgCtxExitf(ctx, "0x%lx", (unsigned long)rc);
    return rc;
}

ULONG APIENTRY Gre32Entry3(ULONG a, ULONG b, ULONG fnCode)
{
    int   ctx   = F_DbgCtxEnterf(F_DBG_SEC_GRE, F_DBG_LVL_VERBOSE,
                                 "[GRE] Gre32Entry3(fn=0x%lx(%s), a=0x%lx)",
                                 (unsigned long)fnCode, GreFuncName(fnCode), (unsigned long)a);
    PFN   h     = GetHandler(fnCode);
    PVOID pInst = NULL;
    ULONG rc;

    if (!h) {
        F_DbgCtxExitf(ctx, "GPI_ERROR (bad fnCode 0x%lx)", (unsigned long)fnCode);
        return (ULONG)GPI_ERROR;
    }
    if (fnCode & 0x4000) {
        Fs_Dc *pDc = g_greDcs.Find(a);
        if (!pDc) {
            F_DbgCtxExitf(ctx, "GPI_ERROR (no DC for hdc=%lu)",
                          (unsigned long)a);
            return (ULONG)GPI_ERROR;
        }
        pInst = pDc->GetInstance();
    }
    (void)b;
    rc = ((PFN_GRE3)h)(a, (ULONG)pInst, fnCode);
    F_DbgCtxExitf(ctx, "0x%lx (pInst=%p)", (unsigned long)rc, pInst);
    return rc;
}

ULONG APIENTRY Gre32Entry4(ULONG a, ULONG b, ULONG c, ULONG fnCode)
{
    int   ctx   = F_DbgCtxEnterf(F_DBG_SEC_GRE, F_DBG_LVL_VERBOSE,
                                 "[GRE] Gre32Entry4(fn=0x%lx(%s), a=0x%lx)",
                                 (unsigned long)fnCode, GreFuncName(fnCode), (unsigned long)a);
    PFN   h     = GetHandler(fnCode);
    PVOID pInst = NULL;
    ULONG rc;

    if (!h) {
        F_DbgCtxExitf(ctx, "GPI_ERROR (bad fnCode 0x%lx)", (unsigned long)fnCode);
        return (ULONG)GPI_ERROR;
    }
    if (fnCode & 0x4000) {
        Fs_Dc *pDc = g_greDcs.Find(a);
        if (!pDc) {
            F_DbgCtxExitf(ctx, "GPI_ERROR (no DC for hdc=%lu)",
                          (unsigned long)a);
            return (ULONG)GPI_ERROR;
        }
        pInst = pDc->GetInstance();
    }
    (void)c;
    rc = ((PFN_GRE4)h)(a, b, (ULONG)pInst, fnCode);
    F_DbgCtxExitf(ctx, "0x%lx (pInst=%p)", (unsigned long)rc, pInst);
    return rc;
}

ULONG APIENTRY Gre32Entry5(ULONG a, ULONG b, ULONG c, ULONG d, ULONG fnCode)
{
    int   ctx   = F_DbgCtxEnterf(F_DBG_SEC_GRE, F_DBG_LVL_VERBOSE,
                                 "[GRE] Gre32Entry5(fn=0x%lx(%s), a=0x%lx)",
                                 (unsigned long)fnCode, GreFuncName(fnCode), (unsigned long)a);
    PFN   h     = GetHandler(fnCode);
    PVOID pInst = NULL;
    ULONG rc;

    if (!h) {
        F_DbgCtxExitf(ctx, "GPI_ERROR (bad fnCode 0x%lx)", (unsigned long)fnCode);
        return (ULONG)GPI_ERROR;
    }
    if (fnCode & 0x4000) {
        Fs_Dc *pDc = g_greDcs.Find(a);
        if (!pDc) {
            F_DbgCtxExitf(ctx, "GPI_ERROR (no DC for hdc=%lu)",
                          (unsigned long)a);
            return (ULONG)GPI_ERROR;
        }
        pInst = pDc->GetInstance();
    }
    (void)d;
    rc = ((PFN_GRE5)h)(a, b, c, (ULONG)pInst, fnCode);
    F_DbgCtxExitf(ctx, "0x%lx (pInst=%p)", (unsigned long)rc, pInst);
    return rc;
}

ULONG APIENTRY Gre32Entry6(ULONG a, ULONG b, ULONG c, ULONG d, ULONG e,
                           ULONG fnCode)
{
    int   ctx   = F_DbgCtxEnterf(F_DBG_SEC_GRE, F_DBG_LVL_VERBOSE,
                                 "[GRE] Gre32Entry6(fn=0x%lx(%s), a=0x%lx)",
                                 (unsigned long)fnCode, GreFuncName(fnCode), (unsigned long)a);
    PFN   h     = GetHandler(fnCode);
    PVOID pInst = NULL;
    ULONG rc;

    if (!h) {
        F_DbgCtxExitf(ctx, "GPI_ERROR (bad fnCode 0x%lx)", (unsigned long)fnCode);
        return (ULONG)GPI_ERROR;
    }
    if (fnCode & 0x4000) {
        Fs_Dc *pDc = g_greDcs.Find(a);
        if (!pDc) {
            F_DbgCtxExitf(ctx, "GPI_ERROR (no DC for hdc=%lu)",
                          (unsigned long)a);
            return (ULONG)GPI_ERROR;
        }
        pInst = pDc->GetInstance();
    }
    (void)e;
    rc = ((PFN_GRE6)h)(a, b, c, d, (ULONG)pInst, fnCode);
    F_DbgCtxExitf(ctx, "0x%lx (pInst=%p)", (unsigned long)rc, pInst);
    return rc;
}

ULONG APIENTRY Gre32Entry7(ULONG a, ULONG b, ULONG c, ULONG d, ULONG e,
                           ULONG f, ULONG fnCode)
{
    int   ctx   = F_DbgCtxEnterf(F_DBG_SEC_GRE, F_DBG_LVL_VERBOSE,
                                 "[GRE] Gre32Entry7(fn=0x%lx(%s), a=0x%lx)",
                                 (unsigned long)fnCode, GreFuncName(fnCode), (unsigned long)a);
    PFN   h     = GetHandler(fnCode);
    PVOID pInst = NULL;
    ULONG rc;

    if (!h) {
        F_DbgCtxExitf(ctx, "GPI_ERROR (bad fnCode 0x%lx)", (unsigned long)fnCode);
        return (ULONG)GPI_ERROR;
    }
    if (fnCode & 0x4000) {
        Fs_Dc *pDc = g_greDcs.Find(a);
        if (!pDc) {
            F_DbgCtxExitf(ctx, "GPI_ERROR (no DC for hdc=%lu)",
                          (unsigned long)a);
            return (ULONG)GPI_ERROR;
        }
        pInst = pDc->GetInstance();
    }
    (void)f;
    rc = ((PFN_GRE7)h)(a, b, c, d, e, (ULONG)pInst, fnCode);
    F_DbgCtxExitf(ctx, "0x%lx (pInst=%p)", (unsigned long)rc, pInst);
    return rc;
}

ULONG APIENTRY Gre32Entry8(ULONG a, ULONG b, ULONG c, ULONG d, ULONG e,
                           ULONG f, ULONG g, ULONG fnCode)
{
    int   ctx   = F_DbgCtxEnterf(F_DBG_SEC_GRE, F_DBG_LVL_VERBOSE,
                                 "[GRE] Gre32Entry8(fn=0x%lx(%s), a=0x%lx)",
                                 (unsigned long)fnCode, GreFuncName(fnCode), (unsigned long)a);
    PFN   h     = GetHandler(fnCode);
    PVOID pInst = NULL;
    ULONG rc;

    if (!h) {
        F_DbgCtxExitf(ctx, "GPI_ERROR (bad fnCode 0x%lx)", (unsigned long)fnCode);
        return (ULONG)GPI_ERROR;
    }
    if (fnCode & 0x4000) {
        Fs_Dc *pDc = g_greDcs.Find(a);
        if (!pDc) {
            F_DbgCtxExitf(ctx, "GPI_ERROR (no DC for hdc=%lu)",
                          (unsigned long)a);
            return (ULONG)GPI_ERROR;
        }
        pInst = pDc->GetInstance();
    }
    (void)g;
    rc = ((PFN_GRE8)h)(a, b, c, d, e, f, (ULONG)pInst, fnCode);
    F_DbgCtxExitf(ctx, "0x%lx (pInst=%p)", (unsigned long)rc, pInst);
    return rc;
}

ULONG APIENTRY Gre32Entry9(ULONG a, ULONG b, ULONG c, ULONG d, ULONG e,
                           ULONG f, ULONG g, ULONG h_, ULONG fnCode)
{
    int   ctx   = F_DbgCtxEnterf(F_DBG_SEC_GRE, F_DBG_LVL_VERBOSE,
                                 "[GRE] Gre32Entry9(fn=0x%lx(%s), a=0x%lx)",
                                 (unsigned long)fnCode, GreFuncName(fnCode), (unsigned long)a);
    PFN   h     = GetHandler(fnCode);
    PVOID pInst = NULL;
    ULONG rc;

    if (!h) {
        F_DbgCtxExitf(ctx, "GPI_ERROR (bad fnCode 0x%lx)", (unsigned long)fnCode);
        return (ULONG)GPI_ERROR;
    }
    if (fnCode & 0x4000) {
        Fs_Dc *pDc = g_greDcs.Find(a);
        if (!pDc) {
            F_DbgCtxExitf(ctx, "GPI_ERROR (no DC for hdc=%lu)",
                          (unsigned long)a);
            return (ULONG)GPI_ERROR;
        }
        pInst = pDc->GetInstance();
    }
    (void)h_;
    rc = ((PFN_GRE9)h)(a, b, c, d, e, f, g, (ULONG)pInst, fnCode);
    F_DbgCtxExitf(ctx, "0x%lx (pInst=%p)", (unsigned long)rc, pInst);
    return rc;
}

ULONG APIENTRY Gre32Entry10(ULONG a, ULONG b, ULONG c, ULONG d, ULONG e,
                            ULONG f, ULONG g, ULONG h_, ULONG i, ULONG fnCode)
{
    int   ctx   = F_DbgCtxEnterf(F_DBG_SEC_GRE, F_DBG_LVL_VERBOSE,
                                 "[GRE] Gre32Entry10(fn=0x%lx(%s), a=0x%lx)",
                                 (unsigned long)fnCode, GreFuncName(fnCode), (unsigned long)a);
    PFN   h     = GetHandler(fnCode);
    PVOID pInst = NULL;
    ULONG rc;

    if (!h) {
        F_DbgCtxExitf(ctx, "GPI_ERROR (bad fnCode 0x%lx)", (unsigned long)fnCode);
        return (ULONG)GPI_ERROR;
    }
    if (fnCode & 0x4000) {
        Fs_Dc *pDc = g_greDcs.Find(a);
        if (!pDc) {
            F_DbgCtxExitf(ctx, "GPI_ERROR (no DC for hdc=%lu)",
                          (unsigned long)a);
            return (ULONG)GPI_ERROR;
        }
        pInst = pDc->GetInstance();
    }
    (void)i;
    rc = ((PFN_GRE10)h)(a, b, c, d, e, f, g, h_, (ULONG)pInst, fnCode);
    F_DbgCtxExitf(ctx, "0x%lx (pInst=%p)", (unsigned long)rc, pInst);
    return rc;
}

} /* extern "C" */
