/*!
 * @file Fs_polygon.cpp
 * @brief Polygon and RLE primitives for one DC, plus the GrePolygonSet and
 *        GreDrawRLE dispatchers.
 *
 * All polygon drawing is decomposed into line segments and emitted into
 * the owning Fs_Path.
 */

#include "gre.hpp"
#include "Fs_polygon.hpp"
#include "Fs_path.hpp"
#include "Fs_dc.hpp"

#include <string.h>

/*!
 * @brief Construct with no owning path.
 * @return Nothing (constructor).
 * @retval (void)  No return value.
 */
Fs_Polygon::Fs_Polygon() : m_pPath(NULL), m_hdc(0) {}

/*!
 * @brief Destroy.
 * @return Nothing (destructor).
 * @retval (void)  No return value.
 */
Fs_Polygon::~Fs_Polygon() { Shutdown(); }

/*!
 * @brief Reset state.
 */
void Fs_Polygon::Init() {}

/*!
 * @brief Alias for Init.
 */
void Fs_Polygon::Shutdown() { Init(); }

/*!
 * @brief Emit a line segment into m_pPath.
 * @param [in] a  Start point.
 * @param [in] b  End point.
 * @return GPI_OK.
 * @retval GPI_OK  Always.
 */
LONG Fs_Polygon::EmitLine(const POINTL &a, const POINTL &b)
{
    if (m_pPath) m_pPath->AddLine(a, b);
    return GPI_OK;
}

/*!
 * @brief Draw an RLE shape (format iType = 0).
 * @param [in] pRLEHDR  Pointer to RLEHDR (lType, brectlBounds, pRLE).
 * @return cHits code.
 * @retval GPI_OK    Accepted.
 * @retval GPI_HITS  Correlation hit.
 * @retval GPI_ERROR pRLEHDR is NULL.
 *
 * @par EDM2 Reference
 * GreDrawRLE — see header.
 *
 * @warning RLE decoding into SCANDATA is not implemented.  The call is
 *          accepted and returns GPI_OK.  Real decoding is a gap.
 */
LONG Fs_Polygon::DrawRLE(const RLEHDR *pRLEHDR)
{
    if (!pRLEHDR) return GPI_ERROR;
    /* Format iType = 0: pRLE points to an array of POINTL.  The array
     * starts with (X, Y) where Y is the Y-coordinate and X is the number
     * of runs on the line, followed by (X_start, X_end) pairs per run.
     * Decoding into SCANDATA and calling the mandatory GrePolyScanline is
     * the documented engine path — TODO when SOFTDRAW integration lands. */
    return GPI_OK;
}

/*!
 * @brief Draw a set of closed polygons.
 * @param [in] flModel    POLYGON_INCL / POLYGON_EXCL.
 * @param [in] flOptions  POLYGON_ALTERNATE / POLYGON_WINDING,
 *                        POLYGON_BOUNDARY / POLYGON_NOBOUNDARY.
 * @param [in] paPolygon  Array of POLYGON structures.
 * @param [in] cPolygons  Number of polygons (0 returns GPI_OK).
 * @return cHits code.
 * @retval GPI_OK    Drawn.
 * @retval GPI_HITS  Correlation hit.
 * @retval GPI_ERROR NULL array with cPolygons != 0.
 *
 * @par EDM2 Reference
 * GrePolygonSet (https://www.edm2.com/index.php/GrePolygonSet):
 * "GrePolygonSet draws a set of closed polygons. This function can be
 * hooked by the presentation driver."
 * "The polygons are filled using the current AREABUNDLE structure values.
 * For the first polygon, the current position is the first point. For all
 * subsequent polygons, all points that define the polygon are given
 * explicitly. The polygons are automatically closed, if necessary, by
 * drawing a line from the last vertex to the first. Notice that polygons
 * can overlap, if needed."
 * "GrePolygonSet is not valid when the COM_AREA or COM_PATH flag is set."
 *
 * @par Simulation support
 * "This function is simulated by a handling routine in the graphics engine."
 */
LONG Fs_Polygon::PolygonSet(LONG flModel, ULONG flOptions,
                            const POLYGON *paPolygon, LONG cPolygons)
{
    (void)flModel; (void)flOptions;

    /* Per EDM2: cPolygons == 0 — no action, return Successful. */
    if (cPolygons == 0) return GPI_OK;
    if (!paPolygon) return GPI_ERROR;

    /* Per EDM2: GrePolygonSet is not valid when COM_AREA or COM_PATH is set.
     * That check is the caller's responsibility (the area/path state);
     * the engine's outer dispatcher can pass COM_* flags here if needed. */

    for (LONG i = 0; i < cPolygons; i++) {
        const POLYGON &poly = paPolygon[i];
        if (poly.ulPoints < 2) continue;

        /* Decompose polygon into line segments.  Per EDM2 the polygon is
         * automatically closed by drawing a line from the last vertex to
         * the first; the current position for the first polygon is the
         * first point, but for subsequent polygons all points are given
         * explicitly.  We emit explicit segments for every polygon. */
        for (ULONG j = 0; j + 1 < poly.ulPoints; j++)
            EmitLine(poly.aPointl[j], poly.aPointl[j + 1]);
        /* Auto-close if the last vertex differs from the first. */
        if (poly.ulPoints > 2)
            EmitLine(poly.aPointl[poly.ulPoints - 1], poly.aPointl[0]);
    }
    return GPI_OK;
}

/*!
 * @brief Dispatch for GrePolygonSet — draw a set of closed polygons.
 *
 * @param [in] hdc        Device context handle.
 * @param [in] flModel    POLYGON_INCL / POLYGON_EXCL.
 * @param [in] flOptions  POLYGON_ALTERNATE / POLYGON_WINDING,
 *                        POLYGON_BOUNDARY / POLYGON_NOBOUNDARY.
 * @param [in] paPolygon  Pointer to an array of POLYGON structures.
 * @param [in] cPolygons  Number of POLYGON structures.
 * @param [in] pInstance  Pointer to instance data.
 * @param [in] lFunction  High-order WORD=flags; low-order WORD=NGrePolygonSet.
 * @return cHits code.
 * @retval GPI_OK    Drawn.
 * @retval GPI_HITS  Correlation hit.
 * @retval GPI_ERROR Invalid DC or NULL array with cPolygons != 0.
 *
 * @par EDM2 Reference
 * GrePolygonSet (https://www.edm2.com/index.php/GrePolygonSet):
 * "GrePolygonSet draws a set of closed polygons."
 * "The polygons are filled using the current AREABUNDLE structure values.
 * For the first polygon, the current position is the first point. For all
 * subsequent polygons, all points that define the polygon are given
 * explicitly. The polygons are automatically closed, if necessary, by
 * drawing a line from the last vertex to the first. Notice that polygons
 * can overlap, if needed."
 * "GrePolygonSet is not valid when the COM_AREA or COM_PATH flag is set."
 *
 * @par Support
 * | Simulated | Hooked | Chained |
 * |-----------|--------|---------|
 * |    Yes    |  Can   |   Can   |
 *
 * @par Possible Errors
 * When an error is detected, the handling routine must call WinSetErrorInfo
 * to post the condition. Error codes for conditions that the handling
 * routine is expected to check include:
 * - PMERR_BASE_ERROR
 * - PMERR_COORDINATE_OVERFLOW
 * - PMERR_INV_IN_AREA
 * - PMERR_INV_IN_PATH
 *
 * Refer to the "Error Explanations" section in the Presentation Manager
 * Programming Reference for further explanation.
 */
LONG __cdecl PolygonSet(HDC hdc, ULONG flModel,
                                  ULONG flOptions, PPOLYGON paPolygon,
                                  ULONG cPolygons, PVOID pInstance,
                                  ULONG lFunction)
{
    Fs_Dc *pDc = g_greDcs.Find(hdc);
    (void)pInstance; (void)lFunction;
    if (!pDc) return (ULONG)GPI_ERROR;
    return (ULONG)pDc->GetPolygon().PolygonSet((LONG)flModel, flOptions,
                                               (const POLYGON *)paPolygon,
                                               (LONG)cPolygons);
}

/*!
 * @brief Dispatch for GreDrawRLE — draw a run-length-encoded shape.
 *
 * @param [in] hdc        Device context handle.
 * @param [in] pRLEHDR    Pointer to run-length-encoding data header
 *                        (RLEHDR) structure.
 * @param [in] pInstance  Pointer to instance data.
 * @param [in] lFunction  High-order WORD=flags; low-order WORD=NGreDrawRLE.
 *
 * @return Integer (cHits) indicating correlation/error status.
 * @retval GPI_OK    Successful.
 * @retval GPI_HITS  Successful with correlation hit (returned by display
 *                   drivers when the correlation flag is ON, and a hit
 *                   is detected).
 * @retval GPI_ERROR Error.
 *
 * @par EDM2 Reference
 * GreDrawRLE (https://www.edm2.com/index.php/GreDrawRLE):
 * "GreDrawRLE draws a run-length-encoded shape. If the call is passed
 * back to the graphics engine, it calls the GrePolyScanline entry point."
 *
 * @par Remarks
 * "GreDrawRLE is called by the area fill code in the graphics engine.
 * The calling function uses the driver's
 * CAPS_ADDITIONAL_GRAPHICS/CAPS_CLIP_FILLS field, which is queried
 * during the first instance of DevOpenDC. If it is set, the data
 * delivered to GreDrawRLE has already been clipped and the COM_PRECLIP
 * flag will be set in the flag's WORD of the function number. All
 * coordinates are passed as screen coordinates."
 *
 * @par Support
 * | Simulated | Hooked | Chained |
 * |-----------|--------|---------|
 * |    Yes    |   Can  |   Can   |
 *
 * @par Possible Errors
 * When an error is detected, the handling routine must call WinSetErrorInfo
 * to post the condition. Error codes for conditions that the handling
 * routine is expected to check include:
 * - PMERR_BITMAP_NOT_SELECTED
 * - PMERR_COORDINATE_OVERFLOW
 * - PMERR_DEV_FUNC_NOT_INSTALLED
 * - PMERR_HDC_BUSY
 * - PMERR_INV_COLOR_DATA
 * - PMERR_INV_COLOR_INDEX
 * - PMERR_INV_COORD_SPACE
 * - PMERR_INV_HDC
 * - PMERR_INV_IN_AREA
 * - PMERR_INV_IN_PATH
 * - PMERR_INV_LENGTH_OR_COUNT
 * - PMERR_INV_PICK_APERTURE_POSN
 *
 * Refer to the "Error Explanations" section in the Presentation Manager
 * Programming Reference for further explanation.
 */
ULONG __cdecl DrawRLE(HDC hdc, PRLEHDR pRLEHDR,
                                PVOID pInstance, ULONG lFunction)
{
    Fs_Dc *pDc = g_greDcs.Find(hdc);
    (void)pInstance; (void)lFunction;
    if (!pDc) return (ULONG)GPI_ERROR;
    return (ULONG)pDc->GetPolygon().DrawRLE((const RLEHDR *)pRLEHDR);
}

/*!
 * @brief Draw a device-dependent polygon set.
 *
 * @param[in] a
 * @param[in] b
 *
 * @return 
 *
 * @retval 
 *
 * @note Not found any information yet and not found any driver used it?
 */
/*!
 * @brief Draw a device-dependent polygon set.
 *
 * @param [in] a          Argument 1.  No verifiable EDM2 source found.
 * @param [in] b          Argument 2.  No verifiable EDM2 source found.
 * @param [in] pInstance  Pointer to instance data.
 * @param [in] lFunction  High-order WORD=flags; low-order
 *                        WORD=NGreDevicePolygonSet.
 *
 * @return ULONG result.
 * @retval GPI_ERROR Error.
 *
 * @note Not found any information yet and not found any driver used it?
 */
ULONG __cdecl DevicePolygonSet(ULONG a, ULONG b, ULONG pInstance,
                               ULONG lFunction)
{
    int ctx = F_DbgCtxEnterf(F_DBG_SEC_GRE, F_DBG_LVL_VERBOSE,
                             "[GRE] DevicePolygonSet(fn=0x%lx)",
                             (unsigned long)lFunction);
    (void)a; (void)b; (void)pInstance;
    F_DbgCtxExitf(ctx, "GPI_ERROR (stub)");
    return (ULONG)GPI_ERROR;
}

/*!
 * @def DevicePolygonSet32
 * @brief Compatibility alias for DevicePolygonSet.
 *
 * Legacy headers and driver sources refer to this entry point as the
 * 32-bit variant of the 16-bit GreDevicePolygonSet.  Resolves to the
 * canonical DevicePolygonSet export.
 */
#define DevicePolygonSet32 DevicePolygonSet

/*!
 * @brief Draw a 3-D polygon.
 *
 * @param [in] a          Argument 1.  No verifiable EDM2 source found.
 * @param [in] b          Argument 2.  No verifiable EDM2 source found.
 * @param [in] c          Argument 3.  No verifiable EDM2 source found.
 * @param [in] pInstance  Pointer to instance data.
 * @param [in] lFunction  High-order WORD=flags; low-order
 *                        WORD=NGrePolygon3d.
 *
 * @return ULONG result.
 * @retval GPI_ERROR Error.
 *
 * @note Not found any information yet and not found any driver used it?
 */
ULONG __cdecl Polygon3d(ULONG a, ULONG b, ULONG c, ULONG pInstance,
                        ULONG lFunction)
{
    int ctx = F_DbgCtxEnterf(F_DBG_SEC_GRE, F_DBG_LVL_VERBOSE,
                             "[GRE] Polygon3d(fn=0x%lx)",
                             (unsigned long)lFunction);
    (void)a; (void)b; (void)c; (void)pInstance;
    F_DbgCtxExitf(ctx, "GPI_ERROR (stub)");
    return (ULONG)GPI_ERROR;
}
