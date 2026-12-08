#ifndef FS_POLYGON_HPP
#define FS_POLYGON_HPP


class Fs_Path;
class Fs_Dc;

/*!
 * @class Fs_Polygon
 * @brief Polygon and RLE state for one DC.
 *
 * Decomposes a set of closed polygons into line segments and emits them
 * into the owning Fs_Path via AddLine.  DrawRLE is the documented RLE
 * entry point.
 *
 * @par EDM2 Reference
 * "Polygon functions (INCL_GRE_POLYGON)" category.
 * GrePolygonSet and GreDrawRLE (both simulated).
 */
class Fs_Polygon {
public:
    /*!
     * @brief Construct with no owning path.
     * @return Nothing (constructor).
     * @retval (void)  No return value.
     */
    Fs_Polygon();

    /*!
     * @brief Destroy.
     * @return Nothing (destructor).
     * @retval (void)  No return value.
     */
    ~Fs_Polygon();

    /*!
     * @brief Reset state.
     * @return Nothing.
     * @retval (void)  No return value.
     */
    void Init();

    /*!
     * @brief Alias for Init.
     * @return Nothing.
     * @retval (void)  No return value.
     */
    void Shutdown();

    /*!
     * @brief Bind to the owning path (for line emission).
     * @param [in] pPath  Owning Fs_Path.
     * @return Nothing.
     * @retval (void)  No return value.
     */
    void SetPath(Fs_Path *pPath) { m_pPath = pPath; }

    /*!
     * @brief Bind to the owning DC (reserved for forwarders).
     * @param [in] hdc  Owning device context handle.
     * @return Nothing.
     * @retval (void)  No return value.
     */
    void SetHdc(ULONG hdc) { m_hdc = hdc; }

    /*!
     * @brief Draw an RLE shape (format iType = 0).
     * @param [in] pRLEHDR  Pointer to RLEHDR (lType, brectlBounds, pRLE).
     * @return cHits code.
     * @retval GPI_OK    Drawn.
     * @retval GPI_HITS  Correlation hit.
     * @retval GPI_ERROR pRLEHDR is NULL.
     *
     * @par EDM2 Reference
     * GreDrawRLE (https://www.edm2.com/index.php/GreDrawRLE):
     * "GreDrawRLE draws a run-length-encoded shape. If the call is passed
     * back to the graphics engine, it calls the GrePolyScanline entry point.
     * This function can be hooked by the presentation driver."
     *
     * @par Simulation support
     * "This function is simulated by a handling routine in the graphics engine."
     *
     * @warning RLE decoding into SCANDATA is not implemented; the call is
     *          accepted and returns GPI_OK.  Real decoding is a documented
     *          gap and belongs to a future SOFTDRAW integration.
     */
    LONG DrawRLE(const RLEHDR *pRLEHDR);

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
    LONG PolygonSet(LONG flModel, ULONG flOptions,
                    const POLYGON *paPolygon, LONG cPolygons);

private:
    /*!
     * @brief Emit a line segment into m_pPath.
     * @param [in] a  Start point.
     * @param [in] b  End point.
     * @return GPI_OK.
     * @retval GPI_OK  Always.
     */
    LONG EmitLine(const POINTL &a, const POINTL &b);

    Fs_Path *m_pPath;   /*!< Owning path (may be NULL). */
    ULONG    m_hdc;     /*!< Owning DC handle (reserved). */
};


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
static LONG __cdecl PolygonSet(HDC hdc, ULONG flModel,
                                  ULONG flOptions, PPOLYGON paPolygon,
                                  ULONG cPolygons, PVOID pInstance,
                                  ULONG lFunction);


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
static ULONG __cdecl DrawRLE(HDC hdc, PRLEHDR pRLEHDR,
                                PVOID pInstance, ULONG lFunction);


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
static ULONG __cdecl DevicePolygonSet(ULONG, ULONG, ULONG, ULONG);
#define DevicePolygonSet32 DevicePolygonSet

/*!
 * @brief Draw a 3-D polygon.
 *
 * @param[in] a
 * @param[in] b
 * @param[in] c
 *
 * @return 
 *
 * @retval 
 *
 * @note Not found any information yet and not found any driver used it?
 */
static ULONG __cdecl Polygon3d(ULONG, ULONG, ULONG, ULONG, ULONG);

#endif /* FS_POLYGON_HPP */
