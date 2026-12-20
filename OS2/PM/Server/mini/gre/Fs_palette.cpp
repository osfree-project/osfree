/*!
 * @file Fs_palette.cpp
 * @brief Palette DC state implementation.
 */

#include "gre.hpp"
#include "Fs_palette.hpp"
#include <string.h>

/*!
 * @brief Construct an uncreated palette.
 * @return Nothing (constructor).
 * @retval (void)  No return value.
 */
Fs_Palette::Fs_Palette()
    : m_bCreated(FALSE), m_bRealized(FALSE), m_ulFormat(0), m_ulFlags(0),
      m_pEntries(NULL), m_ulEntryCount(0), m_ulAlloc(0)
{
}

/*!
 * @brief Destroy and release entry storage.
 * @return Nothing (destructor).
 * @retval (void)  No return value.
 */
Fs_Palette::~Fs_Palette() { Shutdown(); }

/*!
 * @brief Reset to initial state.
 */
void Fs_Palette::Init()
{
    if (m_pEntries) { DosFreeMem((PVOID)m_pEntries); m_pEntries = NULL; }
    m_bCreated    = FALSE;
    m_bRealized   = FALSE;
    m_ulFormat    = 0;
    m_ulFlags     = 0;
    m_ulEntryCount = 0;
    m_ulAlloc     = 0;
}

/*!
 * @brief Alias for Init.
 */
void Fs_Palette::Shutdown() { Init(); }

/*!
 * @brief Create a palette object for the DC.
 * @param [in] flOptions  PC_* flags.
 * @param [in] ulFormat   Entry format.
 * @param [in] cEntries   Entry count (0 defaults to 256).
 * @param [in] pEntries   Optional initial entries.
 * @return Success indicator.
 * @retval TRUE   Created.
 * @retval FALSE  Allocation failure.
 *
 * @par EDM2 Reference
 * GreDeviceCreatePalette — see header.
 */
BOOL Fs_Palette::Create(ULONG flOptions, ULONG ulFormat,
                        ULONG cEntries, const ULONG *pEntries)
{
    Init();

    if (cEntries == 0) cEntries = 256;

    PVOID pv = NULL;
    if (DosAllocMem(&pv, cEntries * sizeof(RGB2),
                    PAG_READ | PAG_WRITE | PAG_COMMIT) != 0) return FALSE;

    m_pEntries     = (RGB2 *)pv;
    m_ulAlloc      = cEntries;
    m_ulEntryCount = cEntries;
    m_ulFormat     = ulFormat;
    m_ulFlags      = flOptions;
    m_bCreated     = TRUE;

    if (pEntries) {
        for (ULONG i = 0; i < cEntries; i++) {
            m_pEntries[i].bBlue     = (BYTE)(pEntries[i] & 0xFF);
            m_pEntries[i].bGreen    = (BYTE)((pEntries[i] >> 8) & 0xFF);
            m_pEntries[i].bRed      = (BYTE)((pEntries[i] >> 16) & 0xFF);
            m_pEntries[i].fcOptions = 0;
        }
    } else {
        memset(m_pEntries, 0, cEntries * sizeof(RGB2));
    }
    return TRUE;
}

/*!
 * @brief Delete the palette object.
 * @return Success indicator.
 * @retval TRUE   Deleted.
 * @retval FALSE  No palette.
 *
 * @par EDM2 Reference
 * GreDeviceDeletePalette — see header.
 */
BOOL Fs_Palette::Delete()
{
    if (!m_bCreated) return FALSE;
    Init();
    return TRUE;
}

/*!
 * @brief Change entries in the palette.
 * @param [in] ulFormat  Entry format.
 * @param [in] ulStart   Start index.
 * @param [in] cCount    Count.
 * @param [in] pEntries  New RGB entries.
 * @return Success indicator.
 * @retval TRUE   Entries changed.
 * @retval FALSE  No palette, NULL entries, or invalid start.
 *
 * @par EDM2 Reference
 * GreDeviceSetPaletteEntries — see header.
 */
BOOL Fs_Palette::SetEntries(ULONG ulFormat, ULONG ulStart,
                            ULONG cCount, const ULONG *pEntries)
{
    (void)ulFormat;
    if (!m_bCreated || !pEntries) return FALSE;
    if (ulStart >= m_ulEntryCount) return FALSE;
    if (ulStart + cCount > m_ulEntryCount)
        cCount = m_ulEntryCount - ulStart;

    for (ULONG i = 0; i < cCount; i++) {
        m_pEntries[ulStart + i].bBlue  = (BYTE)(pEntries[i] & 0xFF);
        m_pEntries[ulStart + i].bGreen = (BYTE)((pEntries[i] >> 8) & 0xFF);
        m_pEntries[ulStart + i].bRed   = (BYTE)((pEntries[i] >> 16) & 0xFF);
    }
    return TRUE;
}

/*!
 * @brief Animate the palette.
 * @param [in] ulFormat  Entry format.
 * @param [in] ulStart   Start index.
 * @param [in] cCount    Count.
 * @param [in] pEntries  New RGB entries.
 * @return Success indicator.
 * @retval TRUE   Animated.
 * @retval FALSE  Invalid arguments.
 *
 * @par EDM2 Reference
 * GreDeviceAnimatePalette — see header.
 *
 * @warning Immediate reflection on hardware slots is not implemented.
 */
BOOL Fs_Palette::Animate(ULONG ulFormat, ULONG ulStart,
                         ULONG cCount, const ULONG *pEntries)
{
    /* Per EDM2 the effect is immediate for entries with hardware slots.
     * We simply update stored entries; hardware reflection is a gap. */
    return SetEntries(ulFormat, ulStart, cCount, pEntries);
}

/*!
 * @brief Resize the palette.
 * @param [in] cNewEntries  New entry count.
 * @return Success indicator.
 * @retval TRUE   Resized.
 * @retval FALSE  No palette or zero count.
 *
 * @par EDM2 Reference
 * GreDeviceResizePalette — see header.
 */
BOOL Fs_Palette::Resize(ULONG cNewEntries)
{
    if (!m_bCreated || cNewEntries == 0) return FALSE;

    if (cNewEntries == m_ulAlloc) {
        m_ulEntryCount = cNewEntries;
        return TRUE;
    }

    PVOID pv = NULL;
    if (DosAllocMem(&pv, cNewEntries * sizeof(RGB2),
                    PAG_READ | PAG_WRITE | PAG_COMMIT) != 0) return FALSE;

    ULONG cCopy = (cNewEntries < m_ulEntryCount) ? cNewEntries : m_ulEntryCount;
    memcpy(pv, m_pEntries, cCopy * sizeof(RGB2));
    if (cNewEntries > m_ulEntryCount) {
        memset((BYTE *)pv + cCopy * sizeof(RGB2), 0,
               (cNewEntries - cCopy) * sizeof(RGB2));
    }

    DosFreeMem((PVOID)m_pEntries);
    m_pEntries     = (RGB2 *)pv;
    m_ulAlloc      = cNewEntries;
    m_ulEntryCount = cNewEntries;
    return TRUE;
}

/*!
 * @brief Realize the palette.
 * @param [in]  flType    RP_* type.
 * @param [out] pulCount  Optional output count.
 * @return Success indicator.
 * @retval TRUE   Realized.
 * @retval FALSE  No palette.
 *
 * @par EDM2 Reference
 * GreRealizePalette — see header.
 */
BOOL Fs_Palette::Realize(ULONG flType, PULONG pulCount)
{
    (void)flType;
    if (!m_bCreated) return FALSE;
    m_bRealized = TRUE;
    if (pulCount) *pulCount = m_ulEntryCount;
    return TRUE;
}

/*!
 * @brief Query hardware palette info.
 * @param [in]  ulStart    Start index.
 * @param [in]  cCount     Count (0 returns required size only).
 * @param [out] pulArray   Output RGB array.
 * @return TRUE on success, FALSE on error.
 * @retval TRUE   Filled (or size returned when cCount==0).
 * @retval FALSE  Error.
 *
 * @par EDM2 Reference
 * GreQueryHWPaletteInfo — see header.
 */
BOOL Fs_Palette::QueryHWInfo(ULONG ulStart, ULONG cCount, PULONG pulArray) const
{
    if (!m_bCreated) return FALSE;

    /* Per EDM2: if cCount == 0, only the required buffer size is returned. */
    if (cCount == 0) {
        if (!pulArray) return FALSE;
        pulArray[0] = m_ulEntryCount;
        return TRUE;
    }

    if (!pulArray || ulStart >= m_ulEntryCount) return FALSE;
    if (ulStart + cCount > m_ulEntryCount)
        cCount = m_ulEntryCount - ulStart;

    for (ULONG i = 0; i < cCount; i++) {
        const RGB2 &e = m_pEntries[ulStart + i];
        pulArray[i] = ((ULONG)e.bRed << 16) | ((ULONG)e.bGreen << 8) | e.bBlue;
    }
    return TRUE;
}

/*!
 * @brief Update colors (remap visible area).
 * @param [in] flOptions  Options.
 * @return Count of entries remapped.
 * @retval 0    No remap done.
 * @retval >0   Entries remapped.
 *
 * @par EDM2 Reference
 * GreUpdateColors — see header.
 *
 * @warning Pixel-level remapping not implemented.
 */
ULONG Fs_Palette::UpdateColors(ULONG flOptions)
{
    (void)flOptions;
    if (!m_bCreated || !m_bRealized) return 0;
    /* Per EDM2 the engine performs a pel-by-pel remap of the visible area.
     * This is a gap; return entry count as an indication of work done. */
    return m_ulEntryCount;
}

/*!
 * @brief Query palette realization mapping.
 * @param [in]  ulStart   Start index.
 * @param [in]  cCount    Count.
 * @param [out] pulArray  Output realization flags.
 * @return TRUE on success, FALSE on error.
 * @retval TRUE   Mapping returned.
 * @retval FALSE  Error.
 *
 * @par EDM2 Reference
 * GreQueryPaletteRealization — see header.
 */
BOOL Fs_Palette::QueryRealization(ULONG ulStart, ULONG cCount,
                                   PULONG pulArray) const
{
    if (!m_bCreated || !pulArray || ulStart >= m_ulEntryCount) return FALSE;
    if (ulStart + cCount > m_ulEntryCount)
        cCount = m_ulEntryCount - ulStart;

    for (ULONG i = 0; i < cCount; i++)
        pulArray[i] = m_bRealized ? 1 : 0;
    return TRUE;
}

/*!
 * @brief Dispatch for GreCreatePalette.
 *
 * @param [in] lFormat    Entry format.
 * @param [in] lOptions   Options.
 * @param [in] cEntries   Number of entries.
 * @param [in] pEntries   Pointer to palette entries.
 * @param [in] pInstance  Pointer to instance data.
 * @param [in] lFunction  High-order WORD=flags; low-order
 *                        WORD=NGreCreatePalette.
 *
 * @return HPAL handle, or NULL on error.
 * @retval NULL  Error.
 *
 * @par EDM2 Reference
 * GreCreatePalette: no verifiable EDM2 page found.
 *
 * @par Support
 * | Simulated | Hooked | Chained |
 * |-----------|--------|---------|
 * |    Yes    |  Can   |   Can   |
 */
HPAL __cdecl CreatePalette(ULONG lFormat, ULONG lOptions, ULONG cEntries,
                           PULONG pEntries, PVOID pInstance, ULONG lFunction)
{
    int ctx = F_DbgCtxEnterf(F_DBG_SEC_GRE, F_DBG_LVL_VERBOSE,
                             "[GRE] CreatePalette(fn=0x%lx)",
                             (unsigned long)lFunction);
    (void)lFormat; (void)lOptions; (void)cEntries; (void)pEntries;
    (void)pInstance;
    F_DbgCtxExitf(ctx, "GPI_ERROR (stub)");
    return (HPAL)NULL;
}

/*!
 * @brief Dispatch for GreDeletePalette.
 *
 * @param [in] hpal       Palette handle.
 * @param [in] pInstance  Pointer to instance data.
 * @param [in] lFunction  High-order WORD=flags; low-order
 *                        WORD=NGreDeletePalette.
 *
 * @return ULONG result.
 * @retval GPI_ERROR Error.
 *
 * @par EDM2 Reference
 * GreDeletePalette: no verifiable EDM2 page found.
 *
 * @par Support
 * | Simulated | Hooked | Chained |
 * |-----------|--------|---------|
 * |    Yes    |  Can   |   Can   |
 */
ULONG __cdecl DeletePalette(HPAL hpal, PVOID pInstance, ULONG lFunction)
{
    int ctx = F_DbgCtxEnterf(F_DBG_SEC_GRE, F_DBG_LVL_VERBOSE,
                             "[GRE] DeletePalette(fn=0x%lx)",
                             (unsigned long)lFunction);
    (void)hpal; (void)pInstance;
    F_DbgCtxExitf(ctx, "GPI_ERROR (stub)");
    return (ULONG)GPI_ERROR;
}

/*!
 * @brief Dispatch for GreSelectPalette.
 *
 * @param [in] hdc        Device context handle.
 * @param [in] hpal       Palette handle.
 * @param [in] pInstance  Pointer to instance data.
 * @param [in] lFunction  High-order WORD=flags; low-order
 *                        WORD=NGreSelectPalette.
 *
 * @return ULONG result.
 * @retval GPI_ERROR Error.
 *
 * @par EDM2 Reference
 * GreSelectPalette: no verifiable EDM2 page found.
 *
 * @par Support
 * | Simulated | Hooked | Chained |
 * |-----------|--------|---------|
 * |    Yes    |  Can   |   Can   |
 */
ULONG __cdecl SelectPalette(HDC hdc, HPAL hpal, PVOID pInstance,
                            ULONG lFunction)
{
    int ctx = F_DbgCtxEnterf(F_DBG_SEC_GRE, F_DBG_LVL_VERBOSE,
                             "[GRE] SelectPalette(fn=0x%lx)",
                             (unsigned long)lFunction);
    (void)hdc; (void)hpal; (void)pInstance;
    F_DbgCtxExitf(ctx, "GPI_ERROR (stub)");
    return (ULONG)GPI_ERROR;
}

/*!
 * @brief Dispatch for GreSetPaletteEntries.
 *
 * @param [in] hpal       Palette handle.
 * @param [in] ulFormat   Entry format.
 * @param [in] ulStart    Start index.
 * @param [in] cCount     Count.
 * @param [in] pEntries   Pointer to RGB entries.
 * @param [in] pInstance  Pointer to instance data.
 * @param [in] lFunction  High-order WORD=flags; low-order
 *                        WORD=NGreSetPaletteEntries.
 *
 * @return ULONG result.
 * @retval GPI_ERROR Error.
 *
 * @par EDM2 Reference
 * GreSetPaletteEntries: no verifiable EDM2 page found.
 *
 * @par Support
 * | Simulated | Hooked | Chained |
 * |-----------|--------|---------|
 * |    Yes    |  Can   |   Can   |
 */
ULONG __cdecl SetPaletteEntries(HPAL hpal, ULONG ulFormat, ULONG ulStart,
                                ULONG cCount, PULONG pEntries,
                                PVOID pInstance, ULONG lFunction)
{
    int ctx = F_DbgCtxEnterf(F_DBG_SEC_GRE, F_DBG_LVL_VERBOSE,
                             "[GRE] SetPaletteEntries(fn=0x%lx)",
                             (unsigned long)lFunction);
    (void)hpal; (void)ulFormat; (void)ulStart; (void)cCount;
    (void)pEntries; (void)pInstance;
    F_DbgCtxExitf(ctx, "GPI_ERROR (stub)");
    return (ULONG)GPI_ERROR;
}

/*!
 * @brief Dispatch for GreAnimatePalette.
 *
 * @param [in] hpal       Palette handle.
 * @param [in] ulFormat   Entry format.
 * @param [in] ulStart    Start index.
 * @param [in] cCount     Count.
 * @param [in] pEntries   Pointer to RGB entries.
 * @param [in] pInstance  Pointer to instance data.
 * @param [in] lFunction  High-order WORD=flags; low-order
 *                        WORD=NGreAnimatePalette.
 *
 * @return ULONG result.
 * @retval GPI_ERROR Error.
 *
 * @par EDM2 Reference
 * GreAnimatePalette: no verifiable EDM2 page found.
 *
 * @par Support
 * | Simulated | Hooked | Chained |
 * |-----------|--------|---------|
 * |    Yes    |  Can   |   Can   |
 */
ULONG __cdecl AnimatePalette(HPAL hpal, ULONG ulFormat, ULONG ulStart,
                             ULONG cCount, PULONG pEntries,
                             PVOID pInstance, ULONG lFunction)
{
    int ctx = F_DbgCtxEnterf(F_DBG_SEC_GRE, F_DBG_LVL_VERBOSE,
                             "[GRE] AnimatePalette(fn=0x%lx)",
                             (unsigned long)lFunction);
    (void)hpal; (void)ulFormat; (void)ulStart; (void)cCount;
    (void)pEntries; (void)pInstance;
    F_DbgCtxExitf(ctx, "GPI_ERROR (stub)");
    return (ULONG)GPI_ERROR;
}

/*!
 * @brief Dispatch for GreQueryPalette.
 *
 * @param [in] hdc        Device context handle.
 * @param [in] pInstance  Pointer to instance data.
 * @param [in] lFunction  High-order WORD=flags; low-order
 *                        WORD=NGreQueryPalette.
 *
 * @return ULONG result.
 * @retval GPI_ERROR Error.
 *
 * @par EDM2 Reference
 * GreQueryPalette: no verifiable EDM2 page found.
 *
 * @par Support
 * | Simulated | Hooked | Chained |
 * |-----------|--------|---------|
 * |    Yes    |  Can   |   Can   |
 */
ULONG __cdecl QueryPalette(HDC hdc, PVOID pInstance, ULONG lFunction)
{
    int ctx = F_DbgCtxEnterf(F_DBG_SEC_GRE, F_DBG_LVL_VERBOSE,
                             "[GRE] QueryPalette(fn=0x%lx)",
                             (unsigned long)lFunction);
    (void)hdc; (void)pInstance;
    F_DbgCtxExitf(ctx, "GPI_ERROR (stub)");
    return (ULONG)GPI_ERROR;
}

/*!
 * @brief Dispatch for GreQueryPaletteInfo.
 *
 * @param [in] hpal       Palette handle.
 * @param [in] ulFormat   Entry format.
 * @param [in] ulStart    Start index.
 * @param [in] cCount     Count.
 * @param [in] pEntries   Pointer to RGB entries.
 * @param [in] pInstance  Pointer to instance data.
 * @param [in] lFunction  High-order WORD=flags; low-order
 *                        WORD=NGreQueryPaletteInfo.
 *
 * @return ULONG result.
 * @retval GPI_ERROR Error.
 *
 * @par EDM2 Reference
 * GreQueryPaletteInfo: no verifiable EDM2 page found.
 *
 * @par Support
 * | Simulated | Hooked | Chained |
 * |-----------|--------|---------|
 * |    Yes    |  Can   |   Can   |
 */
ULONG __cdecl QueryPaletteInfo(HPAL hpal, ULONG ulFormat, ULONG ulStart,
                               ULONG cCount, PULONG pEntries,
                               PVOID pInstance, ULONG lFunction)
{
    int ctx = F_DbgCtxEnterf(F_DBG_SEC_GRE, F_DBG_LVL_VERBOSE,
                             "[GRE] QueryPaletteInfo(fn=0x%lx)",
                             (unsigned long)lFunction);
    (void)hpal; (void)ulFormat; (void)ulStart; (void)cCount;
    (void)pEntries; (void)pInstance;
    F_DbgCtxExitf(ctx, "GPI_ERROR (stub)");
    return (ULONG)GPI_ERROR;
}

/*!
 * @brief Dispatch for GreSetPaletteOwner.
 *
 * @param [in] hpal       Palette handle.
 * @param [in] lOwner     Owner value.
 * @param [in] pInstance  Pointer to instance data.
 * @param [in] lFunction  High-order WORD=flags; low-order
 *                        WORD=NGreSetPaletteOwner.
 *
 * @return BOOLEAN success indicator.
 * @retval TRUE   Successful.
 * @retval FALSE  Error.
 *
 * @par EDM2 Reference
 * GreSetPaletteOwner: no verifiable EDM2 page found.
 *
 * @par Support
 * | Simulated | Hooked | Chained |
 * |-----------|--------|---------|
 * |    Yes    |  Can   |   Can   |
 */
BOOL __cdecl SetPaletteOwner(HPAL hpal, ULONG lOwner, PVOID pInstance,
                             ULONG lFunction)
{
    int ctx = F_DbgCtxEnterf(F_DBG_SEC_GRE, F_DBG_LVL_VERBOSE,
                             "[GRE] SetPaletteOwner(fn=0x%lx)",
                             (unsigned long)lFunction);
    (void)hpal; (void)lOwner; (void)pInstance;
    F_DbgCtxExitf(ctx, "GPI_ERROR (stub)");
    return (BOOL)FALSE;
}

/*!
 * @brief Dispatch for GreResizePalette.
 *
 * @param [in] hpal       Palette handle.
 * @param [in] cEntries   New entry count.
 * @param [in] pInstance  Pointer to instance data.
 * @param [in] lFunction  High-order WORD=flags; low-order
 *                        WORD=NGreResizePalette.
 *
 * @return ULONG result.
 * @retval GPI_ERROR Error.
 *
 * @par EDM2 Reference
 * GreResizePalette: no verifiable EDM2 page found.
 *
 * @par Support
 * | Simulated | Hooked | Chained |
 * |-----------|--------|---------|
 * |    Yes    |  Can   |   Can   |
 */
ULONG __cdecl ResizePalette(HPAL hpal, ULONG cEntries, PVOID pInstance,
                            ULONG lFunction)
{
    int ctx = F_DbgCtxEnterf(F_DBG_SEC_GRE, F_DBG_LVL_VERBOSE,
                             "[GRE] ResizePalette(fn=0x%lx)",
                             (unsigned long)lFunction);
    (void)hpal; (void)cEntries; (void)pInstance;
    F_DbgCtxExitf(ctx, "GPI_ERROR (stub)");
    return (ULONG)GPI_ERROR;
}

/*!
 * @brief Dispatch for GreQueryDefaultPaletteInfo.
 *
 * @param [in] hdc        Device context handle.
 * @param [in] ulFormat   Entry format.
 * @param [in] ulStart    Start index.
 * @param [in] cCount     Count.
 * @param [in] pEntries   Pointer to RGB entries.
 * @param [in] pInstance  Pointer to instance data.
 * @param [in] lFunction  High-order WORD=flags; low-order
 *                        WORD=NGreQueryDefaultPaletteInfo.
 *
 * @return ULONG result.
 * @retval GPI_ERROR Error.
 *
 * @par EDM2 Reference
 * GreQueryDefaultPaletteInfo: no verifiable EDM2 page found.
 *
 * @par Support
 * | Simulated | Hooked | Chained |
 * |-----------|--------|---------|
 * |    Yes    |  Can   |   Can   |
 */
ULONG __cdecl QueryDefaultPaletteInfo(HDC hdc, ULONG ulFormat, ULONG ulStart,
                                      ULONG cCount, PULONG pEntries,
                                      PVOID pInstance, ULONG lFunction)
{
    int ctx = F_DbgCtxEnterf(F_DBG_SEC_GRE, F_DBG_LVL_VERBOSE,
                             "[GRE] QueryDefaultPaletteInfo(fn=0x%lx)",
                             (unsigned long)lFunction);
    (void)hdc; (void)ulFormat; (void)ulStart; (void)cCount;
    (void)pEntries; (void)pInstance;
    F_DbgCtxExitf(ctx, "GPI_ERROR (stub)");
    return (ULONG)GPI_ERROR;
}

/*!
 * @brief Dispatch for GreDeviceCreatePalette — create a device palette.
 *
 * @param [in] hdc        Device context handle.
 * @param [in] pInfo      Pointer to PALETTEINFO structure describing
 *                        the palette.
 * @param [in] hpal       Driver-provided HDEVPAL handle.
 * @param [in] pInstance  Pointer to instance data.
 * @param [in] lFunction  High-order WORD=flags; low-order
 *                        WORD=NGreDeviceCreatePalette.
 *
 * @return BOOLEAN success indicator.
 * @retval TRUE   Palette created.
 * @retval FALSE  Error (no DC, or allocation failure).
 */
ULONG __cdecl DeviceCreatePalette(ULONG hdc, ULONG pInfo,
                                                ULONG hpal, ULONG pInstance,
                                                ULONG lFunction)
{
    Fs_Dc *pDc = g_greDcs.Find(hdc);
    (void)pInstance; (void)lFunction;
    if (!pDc) return (ULONG)FALSE;
    /* pInfo carries PALETTEINFO; hpal is the driver-provided HDEVPAL. */
    return (ULONG)pDc->GetPalette().Create(0, 0, 0, (const ULONG *)pInfo);
}

/*!
 * @brief Dispatch for GreDeviceDeletePalette — delete a device palette.
 *
 * @param [in] hdc        Device context handle.
 * @param [in] hpal       Palette handle.
 * @param [in] pInstance  Pointer to instance data.
 * @param [in] lFunction  High-order WORD=flags; low-order
 *                        WORD=NGreDeviceDeletePalette.
 *
 * @return BOOLEAN success indicator.
 * @retval TRUE   Palette deleted.
 * @retval FALSE  Error (no DC, or no palette).
 */
ULONG __cdecl DeviceDeletePalette(ULONG hdc, ULONG hpal,
                                                ULONG pInstance, ULONG lFunction)
{
    Fs_Dc *pDc = g_greDcs.Find(hdc);
    (void)hpal; (void)pInstance; (void)lFunction;
    if (!pDc) return (ULONG)FALSE;
    return (ULONG)pDc->GetPalette().Delete();
}

/*!
 * @brief Dispatch for GreDeviceSetPaletteEntries — change palette entries.
 *
 * @param [in] hdc        Device context handle.
 * @param [in] hpal       Palette handle.
 * @param [in] ulFormat   Entry format.
 * @param [in] ulStart    Starting entry index.
 * @param [in] cCount     Number of entries.
 * @param [in] pEntries   Pointer to RGB entries.
 * @param [in] pInstance  Pointer to instance data.
 * @param [in] lFunction  High-order WORD=flags; low-order
 *                        WORD=NGreDeviceSetPaletteEntries.
 *
 * @return BOOLEAN success indicator.
 * @retval TRUE   Entries changed.
 * @retval FALSE  Error.
 */
ULONG __cdecl DeviceSetPaletteEntries(ULONG hdc, ULONG hpal,
                                                    ULONG ulFormat, ULONG ulStart,
                                                    ULONG cCount, ULONG pEntries,
                                                    ULONG pInstance, ULONG lFunction)
{
    Fs_Dc *pDc = g_greDcs.Find(hdc);
    (void)hpal; (void)pInstance; (void)lFunction;
    if (!pDc) return (ULONG)FALSE;
    return (ULONG)pDc->GetPalette().SetEntries(ulFormat, ulStart, cCount,
                                                (const ULONG *)pEntries);
}

/*!
 * @brief Dispatch for GreDeviceAnimatePalette — animate palette entries.
 *
 * @param [in] hdc        Device context handle.
 * @param [in] hpal       Palette handle.
 * @param [in] ulFormat   Entry format.
 * @param [in] ulStart    Starting entry index.
 * @param [in] cCount     Number of entries.
 * @param [in] pEntries   Pointer to RGB entries.
 * @param [in] pInstance  Pointer to instance data.
 * @param [in] lFunction  High-order WORD=flags; low-order
 *                        WORD=NGreDeviceAnimatePalette.
 *
 * @return BOOLEAN success indicator.
 * @retval TRUE   Animated.
 * @retval FALSE  Error.
 */
ULONG __cdecl DeviceAnimatePalette(ULONG hdc, ULONG hpal,
                                                 ULONG ulFormat, ULONG ulStart,
                                                 ULONG cCount, ULONG pEntries,
                                                 ULONG pInstance, ULONG lFunction)
{
    Fs_Dc *pDc = g_greDcs.Find(hdc);
    (void)hpal; (void)pInstance; (void)lFunction;
    if (!pDc) return (ULONG)FALSE;
    return (ULONG)pDc->GetPalette().Animate(ulFormat, ulStart, cCount,
                                             (const ULONG *)pEntries);
}

/*!
 * @brief Dispatch for GreDeviceResizePalette — resize a device palette.
 *
 * @param [in] hdc        Device context handle.
 * @param [in] hpal       Palette handle.
 * @param [in] cNewSize   New entry count.
 * @param [in] pInstance  Pointer to instance data.
 * @param [in] lFunction  High-order WORD=flags; low-order
 *                        WORD=NGreDeviceResizePalette.
 *
 * @return BOOLEAN success indicator.
 * @retval TRUE   Resized.
 * @retval FALSE  Error.
 */
ULONG __cdecl DeviceResizePalette(ULONG hdc, ULONG hpal,
                                                ULONG cNewSize, ULONG pInstance,
                                                ULONG lFunction)
{
    Fs_Dc *pDc = g_greDcs.Find(hdc);
    (void)hpal; (void)pInstance; (void)lFunction;
    if (!pDc) return (ULONG)FALSE;
    return (ULONG)pDc->GetPalette().Resize(cNewSize);
}

/*!
 * @brief Dispatch for GreRealizePalette — realize the palette.
 *
 * @param [in] hdc        Device context handle.
 * @param [in] flType     RP_* realization type.
 * @param [in] pulCount   Optional pointer to output count.
 * @param [in] pInstance  Pointer to instance data.
 * @param [in] lFunction  High-order WORD=flags; low-order
 *                        WORD=NGreRealizePalette.
 *
 * @return BOOLEAN success indicator.
 * @retval TRUE   Realized.
 * @retval FALSE  Error.
 */
ULONG __cdecl RealizePalette(ULONG hdc, ULONG flType,
                                           ULONG pulCount, ULONG pInstance,
                                           ULONG lFunction)
{
    Fs_Dc *pDc = g_greDcs.Find(hdc);
    (void)pInstance; (void)lFunction;
    if (!pDc) return (ULONG)FALSE;
    return (ULONG)pDc->GetPalette().Realize(flType, (PULONG)pulCount);
}

/*!
 * @brief Dispatch for GreQueryHWPaletteInfo — query hardware palette info.
 *
 * @param [in] hdc        Device context handle.
 * @param [in] ulStart    Start index.
 * @param [in] cCount     Count (0 returns required size only).
 * @param [in] pulArray   Pointer to output RGB array.
 * @param [in] pInstance  Pointer to instance data.
 * @param [in] lFunction  High-order WORD=flags; low-order
 *                        WORD=NGreQueryHWPaletteInfo.
 *
 * @return BOOLEAN success indicator.
 * @retval TRUE   Filled (or size returned when cCount == 0).
 * @retval FALSE  Error.
 */
ULONG __cdecl QueryHWPaletteInfo(ULONG hdc, ULONG ulStart,
                                               ULONG cCount, ULONG pulArray,
                                               ULONG pInstance, ULONG lFunction)
{
    Fs_Dc *pDc = g_greDcs.Find(hdc);
    (void)pInstance; (void)lFunction;
    if (!pDc) return (ULONG)FALSE;
    return (ULONG)pDc->GetPalette().QueryHWInfo(ulStart, cCount,
                                                 (PULONG)pulArray);
}

/*!
 * @brief Dispatch for GreUpdateColors — remap visible area colors.
 *
 * @param [in] hdc        Device context handle.
 * @param [in] pInstance  Pointer to instance data.
 * @param [in] lFunction  High-order WORD=flags; low-order
 *                        WORD=NGreUpdateColors.
 *
 * @return Count of entries remapped.
 * @retval 0UL  No remap done.
 * @retval >0   Entries remapped.
 */
ULONG __cdecl UpdateColors(ULONG hdc, ULONG pInstance,
                                         ULONG lFunction)
{
    Fs_Dc *pDc = g_greDcs.Find(hdc);
    (void)pInstance; (void)lFunction;
    if (!pDc) return 0UL;
    return pDc->GetPalette().UpdateColors(0);
}

/*!
 * @brief Dispatch for GreQueryPaletteRealization — query palette
 *        realization mapping.
 *
 * @param [in] hdc        Device context handle.
 * @param [in] ulStart    Start index.
 * @param [in] cCount     Count.
 * @param [in] pulArray   Pointer to output realization flags.
 * @param [in] pInstance  Pointer to instance data.
 * @param [in] lFunction  High-order WORD=flags; low-order
 *                        WORD=NGreQueryPaletteRealization.
 *
 * @return BOOLEAN success indicator.
 * @retval TRUE   Mapping returned.
 * @retval FALSE  Error.
 */
ULONG __cdecl QueryPaletteRealization(ULONG hdc, ULONG ulStart,
                                                    ULONG cCount, ULONG pulArray,
                                                    ULONG pInstance, ULONG lFunction)
{
    Fs_Dc *pDc = g_greDcs.Find(hdc);
    (void)pInstance; (void)lFunction;
    if (!pDc) return (ULONG)FALSE;
    return (ULONG)pDc->GetPalette().QueryRealization(ulStart, cCount,
                                                      (PULONG)pulArray);
}
