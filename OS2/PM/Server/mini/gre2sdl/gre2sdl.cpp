/*!
 * @file gre2sdl.cpp
 * @brief GRE2SDL: presentation driver that renders Gre* calls via SDL2.
 *
 * @section model Driver model
 *
 * GRE2SDL is registered with GRE as a display presentation driver via
 * OS2_PM_DRV_ENABLE. It hooks a subset of Tier-1 Gre* functions by
 * overwriting entries in the dispatch table that GRE passes in
 * FillLogicalDeviceBlock (EN_FILL_LDB). Each hooked function receives
 * a per-DC instance pointer (pInstance) allocated in EnableDeviceContext.
 *
 * @section clients Per-client dispatch tables
 *
 * PMSERVER.EXE is a single process that translates requests from many
 * client processes into Gre* calls. GRE sees each client as a separate
 * "process" and issues a separate FillLogicalDeviceBlock with its own
 * dispatch table for each of them. Therefore:
 *
 *   - FillLogicalDeviceBlock runs once per client (per PMSERVER lifetime),
 *     must always be honoured, and must fill the dispatch table for the
 *     caller. It must NOT gate on global state.
 *   - Global resources (the SDL window, the offscreen surface, the draw
 *     mutex, the worker thread) belong to the PMSERVER process as a whole.
 *     They are created once, lazily, on the first FillLogicalDeviceBlock,
 *     and destroyed in DllMain(DLL_PROCESS_DETACH).
 *
 * @section rendering Rendering model
 *
 * All drawing goes to an offscreen SDL_Surface (g_pBuf). A dedicated
 * worker thread owns the SDL_Window and pumps the window's message queue
 * (SDL_PollEvent / SDL_UpdateWindowSurface) at ~60 Hz. Without a
 * dedicated owner thread the window is unresponsive between Gre* calls,
 * because SDL's message queue is thread-local and only the thread that
 * created the window can drain it.
 *
 * Draw-side Gre* hooks lock g_hmtxDraw, write into g_pBuf, and unlock.
 * The worker locks the same mutex while blitting g_pBuf to the window
 * surface. This serialises access without exposing SDL to the hook side.
 *
 * @section init Why initialisation lives in FillLogicalDeviceBlock
 *
 * Driver initialisation must NOT happen in DllMain: DllMain runs under
 * the process loader lock, and both _beginthread and SDL's internal
 * LoadLibrary/RegisterClass calls would deadlock against it. By the same
 * reason, worker creation from DllMain leaves the new thread unable to
 * run until DllMain returns, while DllMain may be waiting for it.
 * Initialisation therefore runs from the first FillLogicalDeviceBlock,
 * which is not called under the loader lock. This also matches the
 * documented role of FillLogicalDeviceBlock as the place where a
 * presentation driver allocates its global resources.
 *
 * @section state Per-DC vs per-process state
 *
 * GRE2SDL_INSTANCE (pInstance) carries per-DC state: current foreground
 * colour and current position. The window, surface, mutex and worker
 * are process-wide state (file-static globals).
 *
 * FLParamsLst, FLReturnsLst, PFN_OS2_PM_DRV_ENABLE and EN_* subfunction
 * codes are declared in pmddi.h.
 */

#include "gre2sdl.h"
#include "F_debug.h"
#include "F_config.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <process.h>

#include <SDL.h>

// Temporary disable debug
#define F_DbgCtxEnterf(x, ...) 0
#define F_DbgCtxExitf(x, ...) {}

/*!
 * @brief Signature of a 6-argument Gre* hook (arity GRE_DRV_6).
 *
 * Used to save and re-dispatch the default dispatch-table entry for
 * GreNotifyClipChange, as required by OS/2 PM Ref Vol. 2.
 */
typedef ULONG (__cdecl *PFN_GRE2SDL_HOOK6)(ULONG, ULONG, ULONG, ULONG,
                                            ULONG, ULONG);

/* ======================================================================== */
/*  Process-wide (PMSERVER-level) state                                     */
/* ======================================================================== */

/*! @brief SDL window owned by the worker thread (NULL until created). */
static SDL_Window   *g_pWin        = NULL;

/*! @brief Offscreen drawing surface; hooks write, worker blits. */
static SDL_Surface  *g_pBuf        = NULL;

/*! @brief Window width in pixels, from fpmsrv.ini (default 640). */
static int           g_cxScreen    = 640;

/*! @brief Window height in pixels, from fpmsrv.ini (default 480). */
static int           g_cyScreen    = 480;

/*! @brief Mutex protecting g_pBuf against concurrent hook/worker access. */
static HMTX          g_hmtxDraw    = NULL;

/*! @brief Worker run flag. Cleared by DllMain(DETACH) and by SDL_QUIT. */
static volatile BOOL g_bRun        = FALSE;

/*! @brief Worker thread id (OS/2 TID) or handle (Win32, cast to ULONG). */
static TID           g_tidWorker   = 0;

/*! @brief Set by the worker once the window and its surface exist. */
static volatile BOOL g_bWinReady   = FALSE;

/*! @brief TRUE once Gre2SdlInit has fully succeeded. */
static volatile BOOL g_bReady      = FALSE;

/*! @brief TRUE once Gre2SdlInit has been attempted (success or not). */
static volatile BOOL g_bInitTried  = FALSE;

/*! @brief Default (GRE-side) GreNotifyClipChange entry, captured in
 *         FillLogicalDeviceBlock before the driver overwrites the
 *         dispatch-table slot.  Gre2SdlNotifyClipChange re-dispatches
 *         to this pointer after its own processing, per OS/2 PM Ref
 *         Vol. 2. */
static PFN_GRE2SDL_HOOK6 g_pfnDefaultNotifyClipChange = NULL;

/*! @brief Device capabilities array, filled lazily from g_pBuf. */
static ULONG g_devCaps[CAPS_DEVICE_POLYSET_POINTS + 1];

/*! @brief TRUE once g_devCaps has been filled. */
static BOOL  g_bCapsValid = FALSE;

#define DEFAULT_FOREGROUND_COL SYSCLR_WINDOWTEXT
#define DEFAULT_BACKGROUND_COL SYSCLR_WINDOW
#define DEFAULT_FOREGROUND_MIX FM_OVERPAINT
#define DEFAULT_BACKGROUND_MIX BM_LEAVEALONE

#define ALL_DEFAULTS    0xFFFFFFFF

#define NUM_OF_FOREGROUND_MIXES 18

DLINEBUNDLE DefaultLineAttributes = 
{
    sizeof(LINEBUNDLE),
    sizeof(LINEDEFS),
    {
        DEFAULT_FOREGROUND_COL,
        DEFAULT_BACKGROUND_COL,
        DEFAULT_FOREGROUND_MIX,
        DEFAULT_BACKGROUND_MIX,
        0x00010000L,
        0xFFFFFFFFL,
        0x7,
        0x1,
        0x1
    },
    {
        0L 
    }
};

DCHARBUNDLE DefaultTextAttributes =
{
    sizeof(CHARBUNDLE),
    sizeof(CHARDEFS),
    {
        DEFAULT_FOREGROUND_COL,
        DEFAULT_BACKGROUND_COL,
        DEFAULT_FOREGROUND_MIX,
        DEFAULT_BACKGROUND_MIX,
        0,
        0x1,
        {0x0L,0x0L},
        {0x1L,0x0L},
        {0x0L,0x1L},
        0x1,
        TA_NORMAL_HORIZ | TA_NORMAL_VERT,
        0L,
        0L
    },
    {
        NULL,
        0,
        0,
        0
    }
};

DMARKERBUNDLE DefaultMarkerAttributes =
{
    sizeof(MARKERBUNDLE),
    sizeof(MARKERDEFS),
    {
        DEFAULT_FOREGROUND_COL,
        DEFAULT_BACKGROUND_COL,
        DEFAULT_FOREGROUND_MIX,
        DEFAULT_BACKGROUND_MIX,
        0,
        0,
        0x00090000,
        0x00090000,
    },
    {
        NULL,
        0,
        0
    }
};

DAREABUNDLE DefaultPatternAttributes =
{
    sizeof(AREABUNDLE),
    sizeof(AREADEFS),
    {
        DEFAULT_FOREGROUND_COL,
        DEFAULT_BACKGROUND_COL,
        DEFAULT_FOREGROUND_MIX,
        DEFAULT_BACKGROUND_MIX,
        0x00,
        0x10,
        {0x0L,0x0L},
    },
    {
        NULL,
        0,
        0
    }
};

DIMAGEBUNDLE DefaultImageAttributes =
{
    sizeof(IMAGEBUNDLE),
    0,
    {
        DEFAULT_FOREGROUND_COL,
        DEFAULT_BACKGROUND_COL,
        DEFAULT_FOREGROUND_MIX,
        DEFAULT_BACKGROUND_MIX
    }
};

/* ======================================================================== */
/*  Configuration                                                         */
/* ======================================================================== */

/*!
 * @class Gre2SdlConfig
 * @brief Reads DesktopNx/DesktopNy from fpmsrv.ini.
 *
 * Extends F_Config, which implements the "key=value" file reader and
 * calls AnalizeRecodrRead for each key. Only the two keys needed by the
 * driver are handled here; everything else is forwarded to the base
 * class so that shared settings (e.g. debugOptions) still work.
 */
class Gre2SdlConfig : public F_Config {
public:
    int DesktopNx;
    int DesktopNy;

    Gre2SdlConfig() : DesktopNx(640), DesktopNy(480)
    {
        int ctx = F_DbgCtxEnterf(F_DBG_SEC_GRE, F_DBG_LVL_VERBOSE,
                                 "[GRE2SDL] Gre2SdlConfig::Gre2SdlConfig");
        F_DbgCtxExitf(ctx, "Nx=%d Ny=%d", DesktopNx, DesktopNy);
    }

    /*!
     * @brief Handle one key from fpmsrv.ini.
     * @param [in] name  Key name.
     * @param [in] par   Value string.
     * @return 0 if handled, 1 to delegate to F_Config.
     */
    int AnalizeRecodrRead(char *name, char *par)
    {
        int ctx = F_DbgCtxEnterf(F_DBG_SEC_GRE, F_DBG_LVL_VERBOSE,
                                 "[GRE2SDL] Gre2SdlConfig::AnalizeRecodrRead(name=%s)",
                                 name ? name : "(null)");
        if (strcmp(name, "DesktopNx") == 0) { sscanf(par, "%i", &DesktopNx); F_DbgCtxExitf(ctx, "DesktopNx=%d", DesktopNx); return 0; }
        if (strcmp(name, "DesktopNy") == 0) { sscanf(par, "%i", &DesktopNy); F_DbgCtxExitf(ctx, "DesktopNy=%d", DesktopNy); return 0; }
        {
            int rc = F_Config::AnalizeRecodrRead(name, par);
            F_DbgCtxExitf(ctx, "delegated rc=%d", rc);
            return rc;
        }
    }
};

/* ======================================================================== */
/*  Per-DC instance data                                                  */
/* ======================================================================== */

/*!
 * @struct _GRE2SDL_INSTANCE
 * @brief Per-device-context state.
 *
 * Allocated in EnableDeviceContext (EN_ENABLE_CTX) and returned to GRE as
 * pInstance. Every hooked Gre* function receives it back through its
 * pInstance argument. Freed in DisableDeviceContext (EN_DISABLE_CTX).
 *
 * The struct deliberately does NOT contain the window, the surface, the
 * mutex or the worker. Those are process-wide (see the file-scope
 * globals) and shared by all DCs from all clients served by PMSERVER.
 */
typedef struct _GRE2SDL_INSTANCE
{
    POINTL ptlCurPos;   /*!< Current position for this DC. */
    POINTL ptlOrigin;   /*!< DC origin in screen coordinates. */
    RECTL  rclClip;     /*!< Clip bounding box in SDL surface coordinates (Y down), converted
                             from the PM RECTL by Gre2SdlNotifyClipChange. */
    BOOL   fClipSet;    /*!< TRUE if rclClip is valid. */

    DLINEBUNDLE     CurrentLineAttributes;    /*!< Current Line Attributes Bundle. */
    DCHARBUNDLE     CurrentTextAttributes;    /*!< Current Text Attributes Bundle. */
    DAREABUNDLE     CurrentPatternAttributes; /*!< Current Pattern Attributes Bundle. */
    DIMAGEBUNDLE    CurrentImageAttributes;   /*!< Current Image Attributes Bundle. */
    DMARKERBUNDLE   CurrentMarkerAttributes;  /*!< Current Marker Attributes Bundle. */

} GRE2SDL_INSTANCE, *PGRE2SDL_INSTANCE;

/* ======================================================================== */
/*  Forward declarations of hooked handlers                               */
/* ======================================================================== */

/*! @brief GreQueryDeviceCaps hook. */
static ULONG __cdecl Gre2SdlQueryDeviceCaps(ULONG, ULONG, ULONG, ULONG,
                                             ULONG, ULONG);
/*! @brief GreSetPel hook. */
static ULONG __cdecl Gre2SdlSetPel(ULONG, ULONG, ULONG, ULONG);
/*! @brief GreGetPel hook. */
static ULONG __cdecl Gre2SdlGetPel(ULONG, ULONG, ULONG, ULONG);
/*! @brief GreSetCurrentPosition hook. */
static ULONG __cdecl Gre2SdlSetCurrentPosition(ULONG, ULONG, ULONG, ULONG);
/*! @brief GreGetCurrentPosition hook. */
static ULONG __cdecl Gre2SdlGetCurrentPosition(ULONG, ULONG, ULONG, ULONG);
/*! @brief GrePolyLine hook. */
static ULONG __cdecl Gre2SdlPolyLine(ULONG, ULONG, ULONG, ULONG, ULONG);
/*! @brief GrePolyMarker hook. */
static ULONG __cdecl Gre2SdlPolyMarker(ULONG, ULONG, ULONG, ULONG, ULONG);
/*! @brief GreBoxInterior hook. */
static ULONG __cdecl Gre2SdlBoxInterior(ULONG, ULONG, ULONG, ULONG);
/*! @brief GreBoxBoundary hook. */
static ULONG __cdecl Gre2SdlBoxBoundary(ULONG, ULONG, ULONG, ULONG);
/*! @brief GreBoxBoth hook. */
static ULONG __cdecl Gre2SdlBoxBoth(ULONG, ULONG, ULONG, ULONG);
/*! @brief GreFullArcBoth hook. */
static ULONG __cdecl Gre2SdlFullArcBoth(ULONG, ULONG, ULONG, ULONG);
/*! @brief GrePartialArc hook. */
static ULONG __cdecl Gre2SdlPartialArc(ULONG, ULONG, ULONG, ULONG, ULONG,
                                       ULONG, ULONG);
/*! @brief GrePolySpline hook. */
static ULONG __cdecl Gre2SdlPolySpline(ULONG, ULONG, ULONG, ULONG, ULONG);
/*! @brief GrePolyFillet hook. */
static ULONG __cdecl Gre2SdlPolyFillet(ULONG, ULONG, ULONG, ULONG, ULONG);
/*! @brief GreCharString hook. */
static ULONG __cdecl Gre2SdlCharString(ULONG, ULONG, ULONG, ULONG, ULONG);
/*! @brief GreCharStringPos hook. */
static ULONG __cdecl Gre2SdlCharStringPos(ULONG, ULONG, ULONG, ULONG,
                                           ULONG, ULONG, ULONG, ULONG,
                                           ULONG, ULONG);
/*! @brief GreDeviceSetAttributes hook. */
static BOOL __cdecl DeviceSetAttributes(HDC hdc, ULONG lPrimType,
                                           ULONG flDefsMask, ULONG flAttrsMask,
                                           PVOID pBundle, PVOID pInstance,
                                           ULONG fnCode);
/*! @brief GreDeviceGetAttributes hook. */
static ULONG __cdecl DeviceGetAttributes(ULONG, ULONG, ULONG, ULONG,
                                           ULONG, ULONG);
/*! @brief GreDeviceSetDCOrigin hook (mandatory for drivers). */
static ULONG __cdecl Gre2SdlDeviceSetDCOrigin(ULONG, ULONG, ULONG, ULONG);
/*! @brief GreNotifyClipChange hook (mandatory for drivers). */
static ULONG __cdecl Gre2SdlNotifyClipChange(ULONG, ULONG, ULONG, ULONG,
                                              ULONG, ULONG);

/* ======================================================================== */
/*  Canvas primitives (write to g_pBuf)                                     */
/* ======================================================================== */

/*!
 * @brief Clear g_pBuf to a solid colour.
 * @note Caller must hold g_hmtxDraw.
 */
static void CanvasClear(Uint8 r, Uint8 g, Uint8 b)
{
    int ctx = F_DbgCtxEnterf(F_DBG_SEC_GRE, F_DBG_LVL_VERBOSE,
                             "[GRE2SDL] CanvasClear(r=%u g=%u b=%u)",
                             (unsigned)r, (unsigned)g, (unsigned)b);
    if (!g_pBuf) { F_DbgCtxExitf(ctx, "no buffer"); return; }
    SDL_FillRect(g_pBuf, NULL, SDL_MapRGB(g_pBuf->format, r, g, b));
    F_DbgCtxExitf(ctx, "ok");
}

/*!
 * @brief Write one pixel into g_pBuf, applying DC origin and clip.
 *
 * Coordinates are device coordinates (as received by Gre* hooks), with Y
 * increasing upwards. Surface coordinates are sx = x + origin.x and
 * sy = (screen height - 1) - (origin.y + y), mapping the PM bottom-left
 * origin onto the SDL top-left origin. If a clip region has been set by
 * GreNotifyClipChange, pixels outside it are dropped; rclClip is already
 * in surface coordinates.
 *
 * @param [in] usMix  Foreground mix (FM_*) applied to the pixel.
 *
 * @note Caller must hold g_hmtxDraw.
 */
static void CanvasPixel(LONG x, LONG y, Uint8 r, Uint8 g, Uint8 b,
                        PGRE2SDL_INSTANCE inst, USHORT usMix)
{
    LONG    sx, sy;
    Uint32 *row;
    Uint32  fg, dest;
    int ctx = F_DbgCtxEnterf(F_DBG_SEC_GRE, F_DBG_LVL_VERBOSE,
                             "[GRE2SDL] CanvasPixel(x=%ld y=%ld r=%u g=%u b=%u)",
                             (long)x, (long)y, (unsigned)r, (unsigned)g,
                             (unsigned)b);
    if (!g_pBuf) { F_DbgCtxExitf(ctx, "no buffer"); return; }
    if (!inst)   { F_DbgCtxExitf(ctx, "no inst");  return; }

    sx = x + inst->ptlOrigin.x;
    sy = (g_cyScreen - 1) - (inst->ptlOrigin.y + y);

    if (inst->fClipSet) {
        if (sx < inst->rclClip.xLeft   || sx >= inst->rclClip.xRight ||
            sy < inst->rclClip.yBottom || sy >= inst->rclClip.yTop) {
            F_DbgCtxExitf(ctx, "clipped (clip)");
            return;
        }
    }

    if (sx < 0 || sx >= g_pBuf->w || sy < 0 || sy >= g_pBuf->h) {
        F_DbgCtxExitf(ctx, "clipped (buf)");
        return;
    }

    row  = (Uint32 *)((Uint8 *)g_pBuf->pixels + (size_t)sy * g_pBuf->pitch);
    fg   = SDL_MapRGB(g_pBuf->format, r, g, b);
    dest = row[sx];

    switch (usMix) {
        case FM_OR:          row[sx] = dest | fg; break;
        case FM_OVERPAINT:   row[sx] = fg;        break;
        case FM_XOR:         row[sx] = dest ^ fg; break;
        case FM_AND:         row[sx] = dest & fg; break;
        case FM_LEAVEALONE:                       break;
        default:             row[sx] = fg;        break;
    }
    F_DbgCtxExitf(ctx, "ok");
}

/*!
 * @brief Bresenham line from (x0,y0) to (x1,y1), endpoints inclusive.
 * @param [in] usMix  Foreground mix (FM_*) passed through to CanvasPixel.
 * @note Caller must hold g_hmtxDraw.
 */
static void CanvasLine(LONG x0, LONG y0, LONG x1, LONG y1,
                       Uint8 r, Uint8 g, Uint8 b,
                       PGRE2SDL_INSTANCE inst, USHORT usMix)
{
    LONG dx =  labs(x1 - x0), sx = (x0 < x1) ? 1 : -1;
    LONG dy = -labs(y1 - y0), sy = (y0 < y1) ? 1 : -1;
    LONG err = dx + dy, e2;

    int ctx = F_DbgCtxEnterf(F_DBG_SEC_GRE, F_DBG_LVL_VERBOSE,
                             "[GRE2SDL] CanvasLine(%ld,%ld -> %ld,%ld)",
                             (long)x0, (long)y0, (long)x1, (long)y1);

    for (;;) {
        CanvasPixel(x0, y0, r, g, b, inst, usMix);
        if (x0 == x1 && y0 == y1) break;
        e2 = 2 * err;
        if (e2 >= dy) { err += dy; x0 += sx; }
        if (e2 <= dx) { err += dx; y0 += sy; }
    }
    F_DbgCtxExitf(ctx, "ok");
}

/*!
 * @brief Axis-aligned rectangle, filled or outlined.
 *
 * @param [in] usMix  Foreground mix (FM_*) applied to the fill or outline.
 *
 * @note Caller must hold g_hmtxDraw.
 */
static void CanvasRect(LONG x, LONG y, LONG w, LONG h,
                       Uint8 r, Uint8 g, Uint8 b, BOOL bFill,
                       PGRE2SDL_INSTANCE inst, USHORT usMix)
{
    int ctx = F_DbgCtxEnterf(F_DBG_SEC_GRE, F_DBG_LVL_VERBOSE,
                             "[GRE2SDL] CanvasRect(%ld,%ld %ldx%ld fill=%d)",
                             (long)x, (long)y, (long)w, (long)h, (int)bFill);

    if (!g_pBuf || w <= 0 || h <= 0) { F_DbgCtxExitf(ctx, "no-op"); return; }
    if (!inst) { F_DbgCtxExitf(ctx, "no inst"); return; }

    if (bFill) {
        if (usMix != FM_OVERPAINT) {
            /* Per-pixel path: honours mix. Slower but correct. */
            LONG yy;
            for (yy = 0; yy < h; yy++) {
                CanvasLine(x, y + yy, x + w - 1, y + yy, r, g, b, inst, usMix);
            }
        } else {
        /* Fast path: fill via SDL_FillRect on the clipped screen-space
         * rectangle.  The per-scanline CanvasLine path performed one
         * CanvasPixel call per pixel and produced O(w*h) log lines; for
         * a typical erase that was ~60 000 log records and tens of
         * seconds of wall time. */
 SDL_Rect rc;
            LONG     sx0, sy0, sx1, sy1;

            sx0 = x + inst->ptlOrigin.x;
            sy0 = (g_cyScreen - 1) - (inst->ptlOrigin.y + y + h - 1);
            sx1 = sx0 + w;
            sy1 = sy0 + h;

            if (inst->fClipSet) {
                if (sx0 < inst->rclClip.xLeft)   sx0 = inst->rclClip.xLeft;
                if (sy0 < inst->rclClip.yBottom) sy0 = inst->rclClip.yBottom;
                if (sx1 > inst->rclClip.xRight)  sx1 = inst->rclClip.xRight;
                if (sy1 > inst->rclClip.yTop)    sy1 = inst->rclClip.yTop;
            }
            if (sx0 < 0)         sx0 = 0;
            if (sy0 < 0)         sy0 = 0;
            if (sx1 > g_pBuf->w) sx1 = g_pBuf->w;
            if (sy1 > g_pBuf->h) sy1 = g_pBuf->h;

            if (sx1 <= sx0 || sy1 <= sy0) {
                F_DbgCtxExitf(ctx, "no-op (empty intersection)");
                return;
            }

            rc.x = (Sint16)sx0;
            rc.y = (Sint16)sy0;
            rc.w = (Uint16)(sx1 - sx0);
            rc.h = (Uint16)(sy1 - sy0);
            SDL_FillRect(g_pBuf, &rc, SDL_MapRGB(g_pBuf->format, r, g, b));
        }
    } else {
        CanvasLine(x,         y,         x + w - 1, y,         r, g, b, inst, usMix);
        CanvasLine(x,         y + h - 1, x + w - 1, y + h - 1, r, g, b, inst, usMix);
        CanvasLine(x,         y,         x,         y + h - 1, r, g, b, inst, usMix);
        CanvasLine(x + w - 1, y,         x + w - 1, y + h - 1, r, g, b, inst, usMix);
    }
    F_DbgCtxExitf(ctx, "ok");
}

/*!
 * @brief One row of the system-color resolution table.
 *
 * Maps a negative SYSCLR_* index (pmwin.h) to its default 0x00BBGGRR
 * value. This is a stand-in for the reference driver's
 * DirectSpecialColorTable: on real OS/2 PM pushes the values down via
 * GreCreateLogColorTable with LCOL_SYSCOLORS, which GRE2SDL does not
 * receive yet.
 */
typedef struct _GRE2SDL_SYSCLR_ENTRY {
    LONG  lSysClr; /*!< Negative SYSCLR_* index, e.g. SYSCLR_WINDOWTEXT. */
    ULONG ulRgb;   /*!< Default colour in OS/2 0x00BBGGRR layout. */
} GRE2SDL_SYSCLR_ENTRY;

/*!
 * @brief Default PM system colours used to resolve negative SYSCLR_* values.
 *
 * Provenance per row: [INI] default string rewritten by EDDEFPDB.C
 * AdjustDefaultSysCols; [W] usual Warp default; [?] placeholder to be
 * confirmed against OS2.INI PM_Colors / PM_Default_Colors.
 */
static const GRE2SDL_SYSCLR_ENTRY g_SysClrDefaults[] = {
    { SYSCLR_SHADOWHILITEBGND,      0x00C0C0C0 }, /* -45: 192,192,192 */
    { SYSCLR_SHADOWHILITEFGND,      0x00808080 }, /* -44: 128,128,128 */
    { SYSCLR_SHADOWTEXT,            0x00808080 }, /* -43: 128,128,128 */
    { SYSCLR_ENTRYFIELD,            0x00FFFFFF }, /* -42: 255,255,255 */
    { SYSCLR_MENUDISABLEDTEXT,      0x00808080 }, /* -41: 128,128,128 */
    { SYSCLR_MENUHILITE,            0x00800000 }, /* -40:   0,  0,128 */
    { SYSCLR_MENUHILITEBGND,        0x00C0C0C0 }, /* -39: 192,192,192 */
    { SYSCLR_PAGEBACKGROUND,        0x00FFFFFF }, /* -38: 255,255,255 */
    { SYSCLR_FIELDBACKGROUND,       0x00C0C0C0 }, /* -37: 192,192,192 */
    { SYSCLR_BUTTONLIGHT,           0x00FFFFFF }, /* -36: 255,255,255 */
    { SYSCLR_BUTTONMIDDLE,          0x00CCCCCC }, /* -35: 204,204,204 */
    { SYSCLR_BUTTONDARK,            0x00808080 }, /* -34: 128,128,128 */
    { SYSCLR_BUTTONDEFAULT,         0x00000000 }, /* -33:   0,  0,  0 */
    { SYSCLR_TITLEBOTTOM,           0x00808080 }, /* -32: 128,128,128 */
    { SYSCLR_SHADOW,                0x00808080 }, /* -31: 128,128,128 */
    { SYSCLR_ICONTEXT,              0x00FFFFFF }, /* -30: 255,255,255 */
    { SYSCLR_DIALOGBACKGROUND,      0x00CCCCCC }, /* -29: 204,204,204 */
    { SYSCLR_HILITEFOREGROUND,      0x00FFFFFF }, /* -28: 255,255,255 */
    { SYSCLR_HILITEBACKGROUND,      0x00800000 }, /* -27:   0,  0,128 */
    { SYSCLR_INACTIVETITLETEXTBGND, 0x00808080 }, /* -26: 128,128,128 */
    { SYSCLR_ACTIVETITLETEXTBGND,   0x00800000 }, /* -25:   0,  0,128 */
    { SYSCLR_INACTIVETITLETEXT,     0x00C0C0C0 }, /* -24: 192,192,192 */
    { SYSCLR_OUTPUTTEXT,            0x00000000 }, /* -23:   0,  0,  0 */
    { SYSCLR_WINDOWSTATICTEXT,      0x00800000 }, /* -22:   0,  0,128 */
    { SYSCLR_SCROLLBAR,             0x00CCCCCC }, /* -21: 204,204,204 */
    { SYSCLR_BACKGROUND,            0x00808000 }, /* -20:   0,128,128 */
    { SYSCLR_ACTIVETITLE,           0x00800000 }, /* -19:   0,  0,128 */
    { SYSCLR_INACTIVETITLE,         0x00808080 }, /* -18: 128,128,128 */
    { SYSCLR_MENU,                  0x00CCCCCC }, /* -17: 204,204,204 */
    { SYSCLR_WINDOW,                0x00FFFFFF }, /* -16: 255,255,255 */
    { SYSCLR_WINDOWFRAME,           0x00000000 }, /* -15:   0,  0,  0 */
    { SYSCLR_MENUTEXT,              0x00000000 }, /* -14:   0,  0,  0 */
    { SYSCLR_WINDOWTEXT,            0x00000000 }, /* -13:   0,  0,  0 */
    { SYSCLR_TITLETEXT,             0x00FFFFFF }, /* -12: 255,255,255 */
    { SYSCLR_ACTIVEBORDER,          0x00CCCCCC }, /* -11: 204,204,204 */
    { SYSCLR_INACTIVEBORDER,        0x00CCCCCC }, /* -10: 204,204,204 */
    { SYSCLR_APPWORKSPACE,          0x00E2FBFF }, /*  -9: 255,251,226 */
    { SYSCLR_HELPBACKGROUND,        0x00FFFFFF }, /*  -8: 255,255,255 */
    { SYSCLR_HELPTEXT,              0x00000000 }, /*  -7:   0,  0,  0 */
    { SYSCLR_HELPHILITE,            0x0000FFFF }  /*  -6: 255,255,  0 */
};

/*!
 * @brief Number of rows in g_SysClrDefaults.
 */
#define GRE2SDL_SYSCLR_COUNT \
    (sizeof(g_SysClrDefaults) / sizeof(g_SysClrDefaults[0]))

/*!
 * @brief Resolve a negative SYSCLR_* index to its default RGB value.
 *
 * Linear scan over g_SysClrDefaults; the table is small and is
 * consulted only when a draw hook meets an unresolved system colour.
 *
 * @param [in]  lSysClr  Negative system colour index.
 * @param [out] pulRgb   Receives the 0x00BBGGRR value on success.
 * @return TRUE if the index is known, FALSE otherwise.
 * @retval TRUE   *pulRgb holds the default colour for lSysClr.
 * @retval FALSE  Unknown index; *pulRgb left untouched.
 */
static BOOL ResolveSysColor(LONG lSysClr, ULONG *pulRgb)
{
    size_t i;
    for (i = 0; i < GRE2SDL_SYSCLR_COUNT; i++) {
        if (g_SysClrDefaults[i].lSysClr == lSysClr) {
            *pulRgb = g_SysClrDefaults[i].ulRgb;
            return TRUE;
        }
    }
    return FALSE;
}

/*!
 * @brief Split an OS/2 0x00BBGGRR colour into SDL_MapRGB components.
 *
 * Negative values are SYSCLR_* system colour indices and are resolved
 * through g_SysClrDefaults first; an unknown index resolves to black.
 * The logical (negative) value stored in attribute bundles is never
 * modified by this function.
 *
 * @param [in]  lColor  Colour in OS/2 0x00BBGGRR layout, or SYSCLR_*.
 * @param [out] r       Receives the red component.
 * @param [out] g       Receives the green component.
 * @param [out] b       Receives the blue component.
 */
static void Os2ColorToRgb(LONG lColor, Uint8 *r, Uint8 *g, Uint8 *b)
{
    ULONG ulRgb;
    int ctx = F_DbgCtxEnterf(F_DBG_SEC_GRE, F_DBG_LVL_VERBOSE,
                             "[GRE2SDL] Os2ColorToRgb(lColor=0x%08lx)",
                             (unsigned long)lColor);
    if (lColor < 0) {
        if (!ResolveSysColor(lColor, &ulRgb)) {
            F_DbgPrint(F_DBG_SEC_GRE, F_DBG_LVL_WARNING,
                       "[GRE2SDL] Os2ColorToRgb: unknown SYSCLR %ld, "
                       "using black", (long)lColor);
            ulRgb = 0x00000000;
        }
        lColor = (LONG)ulRgb;
    }
    *r = (Uint8)( lColor        & 0xFF);
    *g = (Uint8)((lColor >>  8) & 0xFF);
    *b = (Uint8)((lColor >> 16) & 0xFF);
    F_DbgCtxExitf(ctx, "r=%u g=%u b=%u", (unsigned)*r, (unsigned)*g, (unsigned)*b);
}

/* ======================================================================== */
/*  Worker thread: owns the SDL window and pumps its message queue        */
/* ======================================================================== */

/*!
 * @brief Body of the window-owning worker thread.
 *
 * Responsibilities, in order:
 *   1. Create SDL_Window and get its window surface.
 *   2. Set g_bWinReady once the window is usable.
 *   3. Loop until g_bRun is cleared or SDL_QUIT is received:
 *      drain SDL events, blit g_pBuf to the window under g_hmtxDraw,
 *      call SDL_UpdateWindowSurface.
 *   4. Destroy the window on exit.
 *
 * Threading contract: SDL's message queue is thread-local.
 * Only this thread may call SDL_PollEvent / SDL_UpdateWindowSurface
 * for g_pWin. All other SDL calls that touch the window surface must
 * go through g_hmtxDraw, which this thread holds while blitting.
 *
 * @param [in] param  Unused.
 */
static void WorkerProc(void *param)
{
    SDL_Window  *pWin;
    SDL_Surface *pScr;

    int ctx = F_DbgCtxEnterf(F_DBG_SEC_GRE, F_DBG_LVL_VERBOSE,
                             "[GRE2SDL] WorkerProc(param=%p)", param);

    (void)param;

    F_DbgPrint(F_DBG_SEC_GRE, F_DBG_LVL_INFO,
               "[GRE2SDL] WorkerProc: entry");

    F_DbgPrint(F_DBG_SEC_GRE, F_DBG_LVL_INFO,
               "[GRE2SDL] WorkerProc: about to SDL_CreateWindow(%dx%d)",
               g_cxScreen, g_cyScreen);

    pWin = SDL_CreateWindow("GRE2SDL",
                            SDL_WINDOWPOS_CENTERED,
                            SDL_WINDOWPOS_CENTERED,
                            g_cxScreen, g_cyScreen,
                            SDL_WINDOW_SHOWN);
    if (!pWin) {
        F_DbgPrint(F_DBG_SEC_GRE, F_DBG_LVL_ERROR,
                   "[GRE2SDL] WorkerProc: SDL_CreateWindow failed: %s",
                   SDL_GetError());
        g_bRun = FALSE;
        F_DbgCtxExitf(ctx, "SDL_CreateWindow failed");
        return;
    }
    g_pWin = pWin;

    F_DbgPrint(F_DBG_SEC_GRE, F_DBG_LVL_INFO,
               "[GRE2SDL] WorkerProc: SDL_CreateWindow -> %p", (void *)pWin);
    F_DbgPrint(F_DBG_SEC_GRE, F_DBG_LVL_INFO,
               "[GRE2SDL] WorkerProc: about to SDL_GetWindowSurface");

    pScr = SDL_GetWindowSurface(pWin);
    if (!pScr) {
        F_DbgPrint(F_DBG_SEC_GRE, F_DBG_LVL_ERROR,
                   "[GRE2SDL] WorkerProc: SDL_GetWindowSurface failed: %s",
                   SDL_GetError());
        SDL_DestroyWindow(pWin);
        g_pWin = NULL;
        g_bRun = FALSE;
        F_DbgCtxExitf(ctx, "SDL_GetWindowSurface failed");
        return;
    }

    F_DbgPrint(F_DBG_SEC_GRE, F_DBG_LVL_INFO,
               "[GRE2SDL] WorkerProc: SDL_GetWindowSurface -> %p, "
               "setting g_bWinReady=TRUE", (void *)pScr);

    g_bWinReady = TRUE;

    F_DbgPrint(F_DBG_SEC_GRE, F_DBG_LVL_INFO,
               "[GRE2SDL] WorkerProc: entering main loop");

    while (g_bRun) {
        SDL_Event e;

        while (SDL_PollEvent(&e)) {
            if (e.type == SDL_QUIT) {
                F_DbgPrint(F_DBG_SEC_GRE, F_DBG_LVL_INFO,
                           "[GRE2SDL] WorkerProc: SDL_QUIT received");
                g_bRun = FALSE;
            }
        }

        DosRequestMutexSem(g_hmtxDraw, SEM_INDEFINITE_WAIT);
        SDL_BlitSurface(g_pBuf, NULL, pScr, NULL);
        DosReleaseMutexSem(g_hmtxDraw);

        SDL_UpdateWindowSurface(pWin);
        DosSleep(16);
    }

    F_DbgPrint(F_DBG_SEC_GRE, F_DBG_LVL_INFO,
               "[GRE2SDL] WorkerProc: main loop exited, destroying window");

    SDL_DestroyWindow(pWin);
    g_pWin      = NULL;
    g_bWinReady = FALSE;

    F_DbgPrint(F_DBG_SEC_GRE, F_DBG_LVL_INFO,
               "[GRE2SDL] WorkerProc: exit");
    F_DbgCtxExitf(ctx, "done");
}

/*!
 * @brief Start the worker thread.
 *
 * The Watcom _beginthread signature differs between targets:
 *   OS/2   : int  _beginthread(void (*)(void *), void *, unsigned, void *)
 *   Win32  : unsigned long _beginthread(void (*)(void *), unsigned, void *)
 *
 * @return TRUE on success, FALSE if the thread could not be created.
 */
static BOOL StartWorker(void)
{
    ULONG tid;

    int ctx = F_DbgCtxEnterf(F_DBG_SEC_GRE, F_DBG_LVL_VERBOSE,
                             "[GRE2SDL] StartWorker");

    F_DbgPrint(F_DBG_SEC_GRE, F_DBG_LVL_INFO,
               "[GRE2SDL] StartWorker: begin");

#if defined(__OS2__) || defined(__OS2V2__)
    tid = (ULONG)_beginthread(WorkerProc, NULL, 65536, NULL);
#else
    tid = (ULONG)_beginthread(WorkerProc, 65536, NULL);
#endif

    if (tid == (ULONG)-1) {
        F_DbgPrint(F_DBG_SEC_GRE, F_DBG_LVL_ERROR,
                   "[GRE2SDL] StartWorker: _beginthread failed");
        F_DbgCtxExitf(ctx, "FALSE (_beginthread failed)");
        return FALSE;
    }
    g_tidWorker = (TID)tid;

    F_DbgPrint(F_DBG_SEC_GRE, F_DBG_LVL_INFO,
               "[GRE2SDL] StartWorker: _beginthread -> tid=%lu",
               (unsigned long)g_tidWorker);
    F_DbgCtxExitf(ctx, "TRUE (tid=%lu)", (unsigned long)g_tidWorker);
    return TRUE;
}

/* ======================================================================== */
/*  Lazy driver initialisation                                            */
/* ======================================================================== */

/*!
 * @brief One-time driver initialisation.
 *
 * Called from the first FillLogicalDeviceBlock. Must NOT be called from
 * DllMain: it creates the worker thread and waits for it, and DllMain
 * runs under the process loader lock, which would deadlock the worker
 * on its first LoadLibrary (SDL loads system DLLs internally, and
 * SDL_CreateWindow registers a window class).
 *
 * On failure, resources are left to DllMain(DETACH): some of them
 * (e.g. the worker thread) cannot be safely reclaimed here if the
 * worker is stuck, and the DLL unload path already handles both the
 * "fully initialised" and "partially initialised" cases.
 *
 * Idempotent: once g_bInitTried is set, subsequent calls return the
 * cached g_bReady value without retrying.
 *
 * @return TRUE if SDL, mutex, surface, worker and window are all up.
 */
static BOOL Gre2SdlInit(void)
{
    int i;

    int ctx = F_DbgCtxEnterf(F_DBG_SEC_GRE, F_DBG_LVL_VERBOSE,
                             "[GRE2SDL] Gre2SdlInit");

    if (g_bReady)      { F_DbgCtxExitf(ctx, "TRUE (cached)"); return TRUE; }
    if (g_bInitTried)  { F_DbgCtxExitf(ctx, "FALSE (cached failure)"); return FALSE; }
    g_bInitTried = TRUE;

    F_DbgPrint(F_DBG_SEC_GRE, F_DBG_LVL_INFO,
               "[GRE2SDL] Gre2SdlInit: begin");

    {
        char szIni[] = "fpmsrv.ini";
        Gre2SdlConfig cfg;
        cfg.Read(szIni);
        g_cxScreen = cfg.DesktopNx;
        g_cyScreen = cfg.DesktopNy;
    }
    if (g_cxScreen < 64 || g_cxScreen > 4096) g_cxScreen = 640;
    if (g_cyScreen < 64 || g_cyScreen > 4096) g_cyScreen = 480;

    F_DbgPrint(F_DBG_SEC_GRE, F_DBG_LVL_INFO,
               "[GRE2SDL] Gre2SdlInit: size=%dx%d", g_cxScreen, g_cyScreen);

    F_DbgPrint(F_DBG_SEC_GRE, F_DBG_LVL_INFO,
               "[GRE2SDL] Gre2SdlInit: about to SDL_Init");
    if (SDL_Init(SDL_INIT_VIDEO) != 0) {
        F_DbgPrint(F_DBG_SEC_GRE, F_DBG_LVL_ERROR,
                   "[GRE2SDL] Gre2SdlInit: SDL_Init failed: %s",
                   SDL_GetError());
        F_DbgCtxExitf(ctx, "FALSE (SDL_Init failed)");
        return FALSE;
    }
    F_DbgPrint(F_DBG_SEC_GRE, F_DBG_LVL_INFO,
               "[GRE2SDL] Gre2SdlInit: SDL_Init ok");

    if (DosCreateMutexSem(NULL, &g_hmtxDraw, 0, FALSE) != 0) {
        F_DbgPrint(F_DBG_SEC_GRE, F_DBG_LVL_ERROR,
                   "[GRE2SDL] Gre2SdlInit: DosCreateMutexSem failed");
        g_hmtxDraw = NULL;
        F_DbgCtxExitf(ctx, "FALSE (DosCreateMutexSem failed)");
        return FALSE;
    }
    F_DbgPrint(F_DBG_SEC_GRE, F_DBG_LVL_INFO,
               "[GRE2SDL] Gre2SdlInit: mutex created");

    F_DbgPrint(F_DBG_SEC_GRE, F_DBG_LVL_INFO,
               "[GRE2SDL] Gre2SdlInit: about to SDL_CreateRGBSurfaceWithFormat");
    g_pBuf = SDL_CreateRGBSurfaceWithFormat(0, g_cxScreen, g_cyScreen,
                                            32, SDL_PIXELFORMAT_RGBA8888);
    if (!g_pBuf) {
        F_DbgPrint(F_DBG_SEC_GRE, F_DBG_LVL_ERROR,
                   "[GRE2SDL] Gre2SdlInit: SDL_CreateRGBSurfaceWithFormat "
                   "failed: %s", SDL_GetError());
        F_DbgCtxExitf(ctx, "FALSE (SDL_CreateRGBSurfaceWithFormat failed)");
        return FALSE;
    }
    F_DbgPrint(F_DBG_SEC_GRE, F_DBG_LVL_INFO,
               "[GRE2SDL] Gre2SdlInit: surface %dx%d created",
               g_pBuf->w, g_pBuf->h);

    DosRequestMutexSem(g_hmtxDraw, SEM_INDEFINITE_WAIT);
    CanvasClear(0, 0, 0);
    DosReleaseMutexSem(g_hmtxDraw);

    g_bRun = TRUE;
    F_DbgPrint(F_DBG_SEC_GRE, F_DBG_LVL_INFO,
               "[GRE2SDL] Gre2SdlInit: about to StartWorker");
    if (!StartWorker()) {
        F_DbgPrint(F_DBG_SEC_GRE, F_DBG_LVL_ERROR,
                   "[GRE2SDL] Gre2SdlInit: StartWorker failed");
        g_bRun = FALSE;
        F_DbgCtxExitf(ctx, "FALSE (StartWorker failed)");
        return FALSE;
    }

    F_DbgPrint(F_DBG_SEC_GRE, F_DBG_LVL_INFO,
               "[GRE2SDL] Gre2SdlInit: worker started, waiting for ready");

    for (i = 0; i < 500; i++) {
        if (g_bWinReady || !g_bRun) break;
        if ((i % 50) == 0) {
            F_DbgPrint(F_DBG_SEC_GRE, F_DBG_LVL_INFO,
                       "[GRE2SDL] Gre2SdlInit: wait i=%d "
                       "g_bRun=%d g_bWinReady=%d g_pWin=%p",
                       i, (int)g_bRun, (int)g_bWinReady, (void *)g_pWin);
        }
        DosSleep(10);
    }

    if (!g_bWinReady) {
        F_DbgPrint(F_DBG_SEC_GRE, F_DBG_LVL_ERROR,
                   "[GRE2SDL] Gre2SdlInit: worker did not report ready; "
                   "g_bRun=%d g_pWin=%p",
                   (int)g_bRun, (void *)g_pWin);
        F_DbgCtxExitf(ctx, "FALSE (worker not ready)");
        return FALSE;
    }

    g_bReady = TRUE;
    F_DbgPrint(F_DBG_SEC_GRE, F_DBG_LVL_INFO,
               "[GRE2SDL] Gre2SdlInit: done, ready=1");
    F_DbgCtxExitf(ctx, "TRUE");
    return TRUE;
}

/* ======================================================================== */
/*  Process attach / detach                                               */
/* ======================================================================== */

/*!
 * @brief Process-wide lifecycle for gre2sdl.dll.
 *
 * ATTACH does nothing but log: all real work happens lazily in the first
 * FillLogicalDeviceBlock. This keeps the loader lock out of SDL and
 * thread creation.
 *
 * DETACH tears down whatever Gre2SdlInit allocated. The worker wait is
 * bounded: if the worker is stuck (e.g. the display is gone), the wait
 * gives up rather than blocking DllMain indefinitely. On both OS/2 and
 * Win32 the loader is about to kill the worker anyway, so a stuck worker
 * is at worst a small leak in a dying process.
 *
 * The cleanup runs whether or not Gre2SdlInit succeeded, so that
 * partially-allocated resources from a failed init are also released.
 */
#if defined(__WIN32__) || defined(_WIN32)
BOOL WINAPI DllMain(HINSTANCE hinst, DWORD reason, LPVOID reserved)
{
    int ctx = F_DbgCtxEnterf(F_DBG_SEC_GRE, F_DBG_LVL_VERBOSE,
                             "[GRE2SDL] DllMain(reason=%lu)",
                             (unsigned long)reason);

    (void)hinst; (void)reserved;

    if (reason == DLL_PROCESS_ATTACH) {
        F_DbgPrint(F_DBG_SEC_GRE, F_DBG_LVL_INFO,
                   "[GRE2SDL] DllMain(ATTACH)");
        F_DbgCtxExitf(ctx, "TRUE (ATTACH)");
        return TRUE;
    }

    if (reason == DLL_PROCESS_DETACH) {
        F_DbgPrint(F_DBG_SEC_GRE, F_DBG_LVL_INFO,
                   "[GRE2SDL] DllMain(DETACH): tid=%lu",
                   (unsigned long)g_tidWorker);

        g_bRun = FALSE;
        if (g_tidWorker) {
            int i;
            /* Bounded wait: g_bWinReady is TRUE while the worker is in
               its main loop and FALSE once it has exited (or before it
               started). Wait at most 3 s for it to leave the loop. */
            for (i = 0; i < 300 && g_bWinReady; i++) DosSleep(10);
            g_tidWorker = 0;
        }
        if (g_pBuf)     { SDL_FreeSurface(g_pBuf); g_pBuf = NULL; }
        if (g_hmtxDraw) { DosCloseMutexSem(g_hmtxDraw); g_hmtxDraw = NULL; }
        if (SDL_WasInit(SDL_INIT_VIDEO) != 0) SDL_Quit();
        g_bWinReady = FALSE;
        g_bReady    = FALSE;
        g_bInitTried = FALSE;

        F_DbgPrint(F_DBG_SEC_GRE, F_DBG_LVL_INFO,
                   "[GRE2SDL] DllMain(DETACH): done");
        F_DbgCtxExitf(ctx, "TRUE (DETACH)");
        return TRUE;
    }

    F_DbgCtxExitf(ctx, "TRUE (passthrough reason=%lu)", (unsigned long)reason);
    return TRUE;
}
#else
/*!
 * @brief OS/2 DLL entry point (equivalent of Win32 DllMain).
 *
 * flag == 0: process attach; flag == 1: process detach. Both must
 * return non-zero on success.
 */
unsigned long _System _DLL_InitTerm(unsigned long hmod, unsigned long flag)
{
    int ctx = F_DbgCtxEnterf(F_DBG_SEC_GRE, F_DBG_LVL_VERBOSE,
                             "[GRE2SDL] _DLL_InitTerm(flag=%lu)",
                             (unsigned long)flag);

    (void)hmod;

    if (flag == 0) {
        F_DbgPrint(F_DBG_SEC_GRE, F_DBG_LVL_INFO,
                   "[GRE2SDL] _DLL_InitTerm(attach)");
        F_DbgCtxExitf(ctx, "1 (attach)");
        return 1;
    }

    F_DbgPrint(F_DBG_SEC_GRE, F_DBG_LVL_INFO,
               "[GRE2SDL] _DLL_InitTerm(detach): tid=%lu",
               (unsigned long)g_tidWorker);

    g_bRun = FALSE;
    if (g_tidWorker) {
        int i;
        for (i = 0; i < 300 && g_bWinReady; i++) DosSleep(10);
        g_tidWorker = 0;
    }
    if (g_pBuf)     { SDL_FreeSurface(g_pBuf); g_pBuf = NULL; }
    if (g_hmtxDraw) { DosCloseMutexSem(g_hmtxDraw); g_hmtxDraw = NULL; }
    if (SDL_WasInit(SDL_INIT_VIDEO) != 0) SDL_Quit();
    g_bWinReady  = FALSE;
    g_bReady     = FALSE;
    g_bInitTried = FALSE;

    F_DbgPrint(F_DBG_SEC_GRE, F_DBG_LVL_INFO,
               "[GRE2SDL] _DLL_InitTerm(detach): done");
    F_DbgCtxExitf(ctx, "1 (detach)");
    return 1;
}
#endif

/* ======================================================================== */
/*  Mandatory stubs: arity from Gre32EntryN in pmddim.h                     */
/* ======================================================================== */

/*!
 @brief NGreAccumulateBounds stub (Gre32Entry4).
 @param [in] hdc       Device context handle.
 @param [in] prcl      Pointer to a RECTL to accumulate.
 @param [in] pInstance Per-DC instance data.
 @param [in] fnCode    NGreAccumulateBounds.
 @return GPI_OK.
 @retval GPI_OK  Stub; bounds not accumulated.
*/
static ULONG __cdecl Gre2SdlAccumulateBounds(ULONG hdc, ULONG prcl,
                                             ULONG pInstance, ULONG fnCode)
{
    int ctx = F_DbgCtxEnterf(F_DBG_SEC_GRE, F_DBG_LVL_VERBOSE,
                             "[GRE2SDL] Gre2SdlAccumulateBounds(fn=0x%lx, hdc=%lu)",
                             (unsigned long)fnCode, (unsigned long)hdc);
    (void)hdc; (void)prcl; (void)pInstance;
    F_DbgCtxExitf(ctx, "GPI_OK (stub)");
    return (ULONG)GPI_OK;
}

/*!
 @brief NGreBitblt stub (Gre32Entry9).
 @param [in] hdcSrc    Source device context handle.
 @param [in] hdcDest   Destination device context handle.
 @param [in] lCount    Number of bitblt operations.
 @param [in] pParams   Pointer to BITBLTPARAMETERS.
 @param [in] lSrcX     Source X coordinate.
 @param [in] lDestX    Destination X coordinate.
 @param [in] pAttrs    Pointer to BITBLTATTRS.
 @param [in] pInstance Per-DC instance data.
 @param [in] fnCode    NGreBitblt.
 @return GPI_OK.
 @retval GPI_OK  Stub; no transfer performed.
*/
static ULONG __cdecl Gre2SdlBitblt(ULONG hdcSrc, ULONG hdcDest, ULONG lCount,
                                   ULONG pParams, ULONG lSrcX, ULONG lDestX,
                                   ULONG pAttrs, ULONG pInstance, ULONG fnCode)
{
    int ctx = F_DbgCtxEnterf(F_DBG_SEC_GRE, F_DBG_LVL_VERBOSE,
                             "[GRE2SDL] Gre2SdlBitblt(fn=0x%lx, hdcSrc=%lu, hdcDest=%lu, lCount=%lu)",
                             (unsigned long)fnCode, (unsigned long)hdcSrc,
                             (unsigned long)hdcDest, (unsigned long)lCount);
    (void)pParams; (void)lSrcX; (void)lDestX; (void)pAttrs; (void)pInstance;
    F_DbgCtxExitf(ctx, "GPI_OK (stub)");
    return (ULONG)GPI_OK;
}

/*!
 @brief NGreCharStr stub (Gre32Entry5). AVIO cell string, not GPI text.
 @param [in] hdc       Device context handle.
 @param [in] pPs       Pointer to the VIO presentation space.
 @param [in] pStr      Pointer to a grid string reference.
 @param [in] pInstance Per-DC instance data.
 @param [in] fnCode    NGreCharStr.
 @return GPI_OK.
 @retval GPI_OK  Stub; no cells drawn.
*/
static ULONG __cdecl Gre2SdlCharStr(ULONG hdc, ULONG pPs, ULONG pStr,
                                    ULONG pInstance, ULONG fnCode)
{
    int ctx = F_DbgCtxEnterf(F_DBG_SEC_GRE, F_DBG_LVL_VERBOSE,
                             "[GRE2SDL] Gre2SdlCharStr(fn=0x%lx, hdc=%lu)",
                             (unsigned long)fnCode, (unsigned long)hdc);
    (void)hdc; (void)pPs; (void)pStr; (void)pInstance;
    F_DbgCtxExitf(ctx, "GPI_OK (stub)");
    return (ULONG)GPI_OK;
}

/*!
 @brief NGreCreateLogColorTable stub (Gre32Entry8).
 @param [in] hdc       Device context handle.
 @param [in] lFormat   Table format.
 @param [in] lOptions  Options.
 @param [in] lStart    Start index.
 @param [in] lCount    Number of entries.
 @param [in] plArray   Pointer to the input colour array.
 @param [in] pInstance Per-DC instance data.
 @param [in] fnCode    NGreCreateLogColorTable.
 @return TRUE.
 @retval TRUE  Stub; table not created.
*/
static ULONG __cdecl Gre2SdlCreateLogColorTable(ULONG hdc, ULONG lFormat,
                                                ULONG lOptions, ULONG lStart,
                                                ULONG lCount, ULONG plArray,
                                                ULONG pInstance, ULONG fnCode)
{
    int ctx = F_DbgCtxEnterf(F_DBG_SEC_GRE, F_DBG_LVL_VERBOSE,
                             "[GRE2SDL] Gre2SdlCreateLogColorTable(fn=0x%lx, hdc=%lu, lStart=%ld, lCount=%ld)",
                             (unsigned long)fnCode, (unsigned long)hdc,
                             (long)lStart, (long)lCount);
    (void)lFormat; (void)lOptions; (void)plArray; (void)pInstance;
    F_DbgCtxExitf(ctx, "TRUE (stub)");
    return (ULONG)TRUE;
}

/*!
 @brief NGreDeviceCreateBitmap stub (Gre32Entry7).
 @param [in] hdc       Device context handle.
 @param [in] pBmih     Pointer to BITMAPINFOHEADER2.
 @param [in] cOptions  Creation options.
 @param [in] pBits     Pointer to bitmap data.
 @param [in] pBmi      Pointer to BITMAPINFO2.
 @param [in] pInstance Per-DC instance data.
 @param [in] fnCode    NGreDeviceCreateBitmap.
 @return NULL.
 @retval 0  Stub; no bitmap created (documented error return).
*/
static ULONG __cdecl Gre2SdlDeviceCreateBitmap(ULONG hdc, ULONG pBmih,
                                               ULONG cOptions, ULONG pBits,
                                               ULONG pBmi, ULONG pInstance,
                                               ULONG fnCode)
{
    int ctx = F_DbgCtxEnterf(F_DBG_SEC_GRE, F_DBG_LVL_VERBOSE,
                             "[GRE2SDL] Gre2SdlDeviceCreateBitmap(fn=0x%lx, hdc=%lu)",
                             (unsigned long)fnCode, (unsigned long)hdc);
    (void)hdc; (void)pBmih; (void)cOptions; (void)pBits; (void)pBmi;
    (void)pInstance;
    F_DbgCtxExitf(ctx, "NULL (stub)");
    return (ULONG)0;
}

/*!
 @brief NGreDeviceDeleteBitmap stub (Gre32Entry6).
 @param [in] hdc       Device context handle.
 @param [in] hbm       Bitmap handle.
 @param [in] pDelete   Pointer to DELETERETURN.
 @param [in] cOptions  Options.
 @param [in] pInstance Per-DC instance data.
 @param [in] fnCode    NGreDeviceDeleteBitmap.
 @return TRUE.
 @retval TRUE  Stub; nothing deleted.
*/
static ULONG __cdecl Gre2SdlDeviceDeleteBitmap(ULONG hdc, ULONG hbm,
                                               ULONG pDelete, ULONG cOptions,
                                               ULONG pInstance, ULONG fnCode)
{
    int ctx = F_DbgCtxEnterf(F_DBG_SEC_GRE, F_DBG_LVL_VERBOSE,
                             "[GRE2SDL] Gre2SdlDeviceDeleteBitmap(fn=0x%lx, hdc=%lu, hbm=%lu)",
                             (unsigned long)fnCode, (unsigned long)hdc,
                             (unsigned long)hbm);
    (void)pDelete; (void)cOptions; (void)pInstance;
    F_DbgCtxExitf(ctx, "TRUE (stub)");
    return (ULONG)TRUE;
}

/*!
 @brief NGreDeviceQueryFontAttributes stub (Gre32Entry5).
 @param [in] hdc       Device context handle.
 @param [in] lCode     Font code.
 @param [in] pMetrics  Pointer to FONTMETRICS.
 @param [in] pInstance Per-DC instance data.
 @param [in] fnCode    NGreDeviceQueryFontAttributes.
 @return TRUE.
 @retval TRUE  Stub; metrics left untouched.
*/
static ULONG __cdecl Gre2SdlDeviceQueryFontAttributes(ULONG hdc, ULONG lCode,
                                                      ULONG pMetrics,
                                                      ULONG pInstance,
                                                      ULONG fnCode)
{
    int ctx = F_DbgCtxEnterf(F_DBG_SEC_GRE, F_DBG_LVL_VERBOSE,
                             "[GRE2SDL] Gre2SdlDeviceQueryFontAttributes(fn=0x%lx, hdc=%lu, lCode=%ld)",
                             (unsigned long)fnCode, (unsigned long)hdc,
                             (long)lCode);
    (void)pMetrics; (void)pInstance;
    F_DbgCtxExitf(ctx, "TRUE (stub)");
    return (ULONG)TRUE;
}

/*!
 @brief NGreDeviceQueryFonts stub (Gre32Entry8).
 @param [in] hdc       Device context handle.
 @param [in] lOptions  Query options.
 @param [in] pszFace   Pointer to the face name string.
 @param [in] pMetrics  Pointer to FONTMETRICS array.
 @param [in] lCount    Capacity of the array.
 @param [in] plCount   Pointer to the returned count.
 @param [in] pInstance Per-DC instance data.
 @param [in] fnCode    NGreDeviceQueryFonts.
 @return 0.
 @retval 0  Stub; zero fonts reported.
*/
static ULONG __cdecl Gre2SdlDeviceQueryFonts(ULONG hdc, ULONG lOptions,
                                             ULONG pszFace, ULONG pMetrics,
                                             ULONG lCount, ULONG plCount,
                                             ULONG pInstance, ULONG fnCode)
{
    int ctx = F_DbgCtxEnterf(F_DBG_SEC_GRE, F_DBG_LVL_VERBOSE,
                             "[GRE2SDL] Gre2SdlDeviceQueryFonts(fn=0x%lx, hdc=%lu, lCount=%ld)",
                             (unsigned long)fnCode, (unsigned long)hdc,
                             (long)lCount);
    (void)lOptions; (void)pszFace; (void)pMetrics; (void)plCount;
    (void)pInstance;
    F_DbgCtxExitf(ctx, "0 (stub)");
    return (ULONG)0;
}

/*!
 @brief NGreDeviceSelectBitmap stub (Gre32Entry4).
 @param [in] hdc       Device context handle.
 @param [in] hbm       Bitmap handle to select.
 @param [in] pInstance Per-DC instance data.
 @param [in] fnCode    NGreDeviceSelectBitmap.
 @return 0.
 @retval 0  Stub; no previous bitmap (documented error return).
*/
static ULONG __cdecl Gre2SdlDeviceSelectBitmap(ULONG hdc, ULONG hbm,
                                               ULONG pInstance, ULONG fnCode)
{
    int ctx = F_DbgCtxEnterf(F_DBG_SEC_GRE, F_DBG_LVL_VERBOSE,
                             "[GRE2SDL] Gre2SdlDeviceSelectBitmap(fn=0x%lx, hdc=%lu, hbm=%lu)",
                             (unsigned long)fnCode, (unsigned long)hdc,
                             (unsigned long)hbm);
    (void)pInstance;
    F_DbgCtxExitf(ctx, "0 (stub)");
    return (ULONG)0;
}

/*!
 @brief NGreDeviceSetGlobalAttribute stub (Gre32Entry6).
 @param [in] hdc       Device context handle.
 @param [in] ulParam1  First attribute parameter (undocumented in pmddim.h).
 @param [in] ulParam2  Second attribute parameter (undocumented in pmddim.h).
 @param [in] ulParam3  Third attribute parameter (undocumented in pmddim.h).
 @param [in] pInstance Per-DC instance data.
 @param [in] fnCode    NGreDeviceSetGlobalAttribute.
 @return GPI_OK.
 @retval GPI_OK  Stub; attribute not applied.
*/
static ULONG __cdecl Gre2SdlDeviceSetGlobalAttribute(ULONG hdc, ULONG ulParam1,
                                                     ULONG ulParam2,
                                                     ULONG ulParam3,
                                                     ULONG pInstance,
                                                     ULONG fnCode)
{
    int ctx = F_DbgCtxEnterf(F_DBG_SEC_GRE, F_DBG_LVL_VERBOSE,
                             "[GRE2SDL] Gre2SdlDeviceSetGlobalAttribute(fn=0x%lx, hdc=%lu)",
                             (unsigned long)fnCode, (unsigned long)hdc);
    (void)hdc; (void)ulParam1; (void)ulParam2; (void)ulParam3; (void)pInstance;
    F_DbgCtxExitf(ctx, "GPI_OK (stub)");
    return (ULONG)GPI_OK;
}

/*!
 @brief NGreDrawBits stub (Gre32Entry9).
 @param [in] hdc       Device context handle.
 @param [in] pBits     Pointer to source bitmap data.
 @param [in] pBmi      Pointer to BITMAPINFO2.
 @param [in] lSrcX     Source X coordinate.
 @param [in] pptl      Pointer to a POINTL.
 @param [in] lDestX    Destination X coordinate.
 @param [in] lDestY    Destination Y coordinate.
 @param [in] pInstance Per-DC instance data.
 @param [in] fnCode    NGreDrawBits.
 @return GPI_OK.
 @retval GPI_OK  Stub; nothing drawn.
*/
static ULONG __cdecl Gre2SdlDrawBits(ULONG hdc, ULONG pBits, ULONG pBmi,
                                     ULONG lSrcX, ULONG pptl, ULONG lDestX,
                                     ULONG lDestY, ULONG pInstance,
                                     ULONG fnCode)
{
    int ctx = F_DbgCtxEnterf(F_DBG_SEC_GRE, F_DBG_LVL_VERBOSE,
                             "[GRE2SDL] Gre2SdlDrawBits(fn=0x%lx, hdc=%lu, lDestX=%ld, lDestY=%ld)",
                             (unsigned long)fnCode, (unsigned long)hdc,
                             (long)lDestX, (long)lDestY);
    (void)pBits; (void)pBmi; (void)lSrcX; (void)pptl; (void)pInstance;
    F_DbgCtxExitf(ctx, "GPI_OK (stub)");
    return (ULONG)GPI_OK;
}

/*!
 @brief NGreDrawBorder stub (Gre32Entry9).
 @param [in] hdc       Device context handle.
 @param [in] prcl      Pointer to a RECTL.
 @param [in] lThick    Border thickness.
 @param [in] lType     Border type.
 @param [in] clr       Foreground colour.
 @param [in] clrBk     Background colour.
 @param [in] cOptions  Options.
 @param [in] pInstance Per-DC instance data.
 @param [in] fnCode    NGreDrawBorder.
 @return TRUE.
 @retval TRUE  Stub; no border drawn.
*/
static ULONG __cdecl Gre2SdlDrawBorder(ULONG hdc, ULONG prcl, ULONG lThick,
                                       ULONG lType, ULONG clr, ULONG clrBk,
                                       ULONG cOptions, ULONG pInstance,
                                       ULONG fnCode)
{
    int ctx = F_DbgCtxEnterf(F_DBG_SEC_GRE, F_DBG_LVL_VERBOSE,
                             "[GRE2SDL] Gre2SdlDrawBorder(fn=0x%lx, hdc=%lu, lThick=%ld)",
                             (unsigned long)fnCode, (unsigned long)hdc,
                             (long)lThick);
    (void)prcl; (void)lType; (void)clr; (void)clrBk; (void)cOptions;
    (void)pInstance;
    F_DbgCtxExitf(ctx, "TRUE (stub)");
    return (ULONG)TRUE;
}

/*!
 * @brief NGreErasePS: clear the presentation space to the background colour.
 *
 * Per the PDRREF contract, GreErasePS fills the presentation space of the
 * device context with CLR_BACKGROUND (which maps to SYSCLR_WINDOW when no
 * explicit logical colour table entry 0 is defined). The fill is subject
 * to all clipping; only the cached bounding clip rectangle is erased.
 *
 * @param [in] hdc       Device context handle.
 * @param [in] pInstance Per-DC instance data.
 * @param [in] fnCode    NGreErasePS.
 * @return TRUE on success, FALSE on error.
 * @retval TRUE   Presentation space erased, or empty clip region.
 * @retval FALSE  Bad arguments (NULL inst or no surface).
 */
static ULONG __cdecl Gre2SdlErasePS(ULONG hdc, ULONG pInstance, ULONG fnCode)
{
    PGRE2SDL_INSTANCE inst = (PGRE2SDL_INSTANCE)pInstance;
    LONG sx0, sy0, sx1, sy1;
    SDL_Rect rc;
    Uint8 r, g, b;
    int ctx = F_DbgCtxEnterf(F_DBG_SEC_GRE, F_DBG_LVL_VERBOSE,
                             "[GRE2SDL] Gre2SdlErasePS(fn=0x%lx, hdc=%lu)",
                             (unsigned long)fnCode, (unsigned long)hdc);
    (void)hdc; (void)fnCode;

    if (!inst || !g_pBuf) {
        F_DbgCtxExitf(ctx, "FALSE (bad args)");
        return (ULONG)FALSE;
    }

    /* Resolve the background colour. Without full LCT tracking we
       default to SYSCLR_WINDOW, matching the reference driver's
       fallback when DCIBackgndDefined is false. */
    Os2ColorToRgb(DEFAULT_BACKGROUND_COL, &r, &g, &b);

    if (inst->fClipSet) {
        sx0 = inst->rclClip.xLeft;
        sy0 = inst->rclClip.yBottom;
        sx1 = inst->rclClip.xRight;
        sy1 = inst->rclClip.yTop;
    } else {
        /* Fallback to full surface if no clip region is cached */
        sx0 = 0;
        sy0 = 0;
        sx1 = g_pBuf->w;
        sy1 = g_pBuf->h;
    }

    /* Clamp to surface bounds */
    if (sx0 < 0)         sx0 = 0;
    if (sy0 < 0)         sy0 = 0;
    if (sx1 > g_pBuf->w) sx1 = g_pBuf->w;
    if (sy1 > g_pBuf->h) sy1 = g_pBuf->h;

    if (sx1 <= sx0 || sy1 <= sy0) {
        F_DbgCtxExitf(ctx, "TRUE (empty clip)");
        return (ULONG)TRUE;
    }

    rc.x = (Sint16)sx0;
    rc.y = (Sint16)sy0;
    rc.w = (Uint16)(sx1 - sx0);
    rc.h = (Uint16)(sy1 - sy0);

    DosRequestMutexSem(g_hmtxDraw, SEM_INDEFINITE_WAIT);
    SDL_FillRect(g_pBuf, &rc, SDL_MapRGB(g_pBuf->format, r, g, b));
    DosReleaseMutexSem(g_hmtxDraw);

    F_DbgCtxExitf(ctx, "TRUE (fill %d,%d %dx%d)",
                  (int)rc.x, (int)rc.y, (int)rc.w, (int)rc.h);
    return (ULONG)TRUE;
}

/*!
 @brief NGreGetBitmapBits stub (Gre32Entry8).
 @param [in] hdc       Device context handle.
 @param [in] hbm       Bitmap handle.
 @param [in] lSrcX     Source X coordinate.
 @param [in] lSrcY     Source Y coordinate.
 @param [in] pBits     Pointer to the output buffer.
 @param [in] pBmi      Pointer to BITMAPINFO2.
 @param [in] pInstance Per-DC instance data.
 @param [in] fnCode    NGreGetBitmapBits.
 @return GPI_OK.
 @retval GPI_OK  Stub; buffer left untouched.
*/
static ULONG __cdecl Gre2SdlGetBitmapBits(ULONG hdc, ULONG hbm, ULONG lSrcX,
                                          ULONG lSrcY, ULONG pBits, ULONG pBmi,
                                          ULONG pInstance, ULONG fnCode)
{
    int ctx = F_DbgCtxEnterf(F_DBG_SEC_GRE, F_DBG_LVL_VERBOSE,
                             "[GRE2SDL] Gre2SdlGetBitmapBits(fn=0x%lx, hdc=%lu, hbm=%lu)",
                             (unsigned long)fnCode, (unsigned long)hdc,
                             (unsigned long)hbm);
    (void)lSrcX; (void)lSrcY; (void)pBits; (void)pBmi; (void)pInstance;
    F_DbgCtxExitf(ctx, "GPI_OK (stub)");
    return (ULONG)GPI_OK;
}

/*!
 @brief NGreGetBoundsData stub (Gre32Entry5).
 @param [in] hdc       Device context handle.
 @param [in] ulMode    Bounds mode (undocumented in pmddim.h).
 @param [in] prcl      Pointer to a RECTL receiving the bounds.
 @param [in] pInstance Per-DC instance data.
 @param [in] fnCode    NGreGetBoundsData.
 @return TRUE.
 @retval TRUE  Stub; rectangle left untouched.
*/
static ULONG __cdecl Gre2SdlGetBoundsData(ULONG hdc, ULONG ulMode, ULONG prcl,
                                          ULONG pInstance, ULONG fnCode)
{
    int ctx = F_DbgCtxEnterf(F_DBG_SEC_GRE, F_DBG_LVL_VERBOSE,
                             "[GRE2SDL] Gre2SdlGetBoundsData(fn=0x%lx, hdc=%lu)",
                             (unsigned long)fnCode, (unsigned long)hdc);
    (void)hdc; (void)ulMode; (void)prcl; (void)pInstance;
    F_DbgCtxExitf(ctx, "TRUE (stub)");
    return (ULONG)TRUE;
}

/*!
 @brief NGreGetCodePage stub (Gre32Entry3).
 @param [in] hdc       Device context handle.
 @param [in] pInstance Per-DC instance data.
 @param [in] fnCode    NGreGetCodePage.
 @return 0.
 @retval 0  Stub; no code page reported.
*/
static ULONG __cdecl Gre2SdlGetCodePage(ULONG hdc, ULONG pInstance, ULONG fnCode)
{
    int ctx = F_DbgCtxEnterf(F_DBG_SEC_GRE, F_DBG_LVL_VERBOSE,
                             "[GRE2SDL] Gre2SdlGetCodePage(fn=0x%lx, hdc=%lu)",
                             (unsigned long)fnCode, (unsigned long)hdc);
    (void)hdc; (void)pInstance;
    F_DbgCtxExitf(ctx, "0 (stub)");
    return (ULONG)0;
}

/*!
 @brief NGreGetDCOrigin stub (Gre32Entry4).
 @param [in] hdc       Device context handle.
 @param [in] pptl      Pointer to a POINTL receiving the origin.
 @param [in] pInstance Per-DC instance data.
 @param [in] fnCode    NGreGetDCOrigin.
 @return TRUE.
 @retval TRUE  Stub; origin left untouched.
*/
static ULONG __cdecl Gre2SdlGetDCOrigin(ULONG hdc, ULONG pptl,
                                        ULONG pInstance, ULONG fnCode)
{
    int ctx = F_DbgCtxEnterf(F_DBG_SEC_GRE, F_DBG_LVL_VERBOSE,
                             "[GRE2SDL] Gre2SdlGetDCOrigin(fn=0x%lx, hdc=%lu)",
                             (unsigned long)fnCode, (unsigned long)hdc);
    (void)hdc; (void)pptl; (void)pInstance;
    F_DbgCtxExitf(ctx, "TRUE (stub)");
    return (ULONG)TRUE;
}

/*!
 @brief NGreGetLineOrigin stub (Gre32Entry4).
 @param [in] hdc       Device context handle.
 @param [in] pptl      Pointer to a POINTL receiving the line origin.
 @param [in] pInstance Per-DC instance data.
 @param [in] fnCode    NGreGetLineOrigin.
 @return GPI_OK.
 @retval GPI_OK  Stub; origin left untouched.
*/
static ULONG __cdecl Gre2SdlGetLineOrigin(ULONG hdc, ULONG pptl,
                                          ULONG pInstance, ULONG fnCode)
{
    int ctx = F_DbgCtxEnterf(F_DBG_SEC_GRE, F_DBG_LVL_VERBOSE,
                             "[GRE2SDL] Gre2SdlGetLineOrigin(fn=0x%lx, hdc=%lu)",
                             (unsigned long)fnCode, (unsigned long)hdc);
    (void)hdc; (void)pptl; (void)pInstance;
    F_DbgCtxExitf(ctx, "GPI_OK (stub)");
    return (ULONG)GPI_OK;
}

/*!
 @brief NGreGetPairKerningTable stub (Gre32Entry5).
 @param [in] hdc       Device context handle.
 @param [in] lCode     Font code.
 @param [in] pKerning  Pointer to KERNINGPAIRS.
 @param [in] pInstance Per-DC instance data.
 @param [in] fnCode    NGreGetPairKerningTable.
 @return 0.
 @retval 0  Stub; no kerning pairs reported.
*/
static ULONG __cdecl Gre2SdlGetPairKerningTable(ULONG hdc, ULONG lCode,
                                                ULONG pKerning,
                                                ULONG pInstance, ULONG fnCode)
{
    int ctx = F_DbgCtxEnterf(F_DBG_SEC_GRE, F_DBG_LVL_VERBOSE,
                             "[GRE2SDL] Gre2SdlGetPairKerningTable(fn=0x%lx, hdc=%lu, lCode=%ld)",
                             (unsigned long)fnCode, (unsigned long)hdc,
                             (long)lCode);
    (void)pKerning; (void)pInstance;
    F_DbgCtxExitf(ctx, "0 (stub)");
    return (ULONG)0;
}

/*!
 @brief NGreImageData stub (Gre32Entry6).
 @param [in] hdc       Device context handle.
 @param [in] pData     Pointer to the image data string.
 @param [in] cBits     Number of bits in the row.
 @param [in] offRow    Row offset from the current y-position.
 @param [in] pInstance Per-DC instance data.
 @param [in] fnCode    NGreImageData.
 @return GPI_OK.
 @retval GPI_OK  Stub; no row drawn.
*/
static ULONG __cdecl Gre2SdlImageData(ULONG hdc, ULONG pData, ULONG cBits,
                                      ULONG offRow, ULONG pInstance,
                                      ULONG fnCode)
{
    int ctx = F_DbgCtxEnterf(F_DBG_SEC_GRE, F_DBG_LVL_VERBOSE,
                             "[GRE2SDL] Gre2SdlImageData(fn=0x%lx, hdc=%lu, cBits=%ld)",
                             (unsigned long)fnCode, (unsigned long)hdc,
                             (long)cBits);
    (void)pData; (void)offRow; (void)pInstance;
    F_DbgCtxExitf(ctx, "GPI_OK (stub)");
    return (ULONG)GPI_OK;
}

/*!
 @brief NGreLockDevice stub (Gre32Entry3).
 @param [in] hdc       Device context handle.
 @param [in] pInstance Per-DC instance data.
 @param [in] fnCode    NGreLockDevice.
 @return TRUE.
 @retval TRUE  Stub; device not locked.
*/
static ULONG __cdecl Gre2SdlLockDevice(ULONG hdc, ULONG pInstance, ULONG fnCode)
{
    int ctx = F_DbgCtxEnterf(F_DBG_SEC_GRE, F_DBG_LVL_VERBOSE,
                             "[GRE2SDL] Gre2SdlLockDevice(fn=0x%lx, hdc=%lu)",
                             (unsigned long)fnCode, (unsigned long)hdc);
    (void)hdc; (void)pInstance;
    F_DbgCtxExitf(ctx, "TRUE (stub)");
    return (ULONG)TRUE;
}

/*!
 @brief NGreNotifyTransformChange stub (Gre32Entry5).
 @param [in] hdc       Device context handle.
 @param [in] lOptions  Notification options.
 @param [in] pData     Pointer to NOTIFYTRANSFORMDATA.
 @param [in] pInstance Per-DC instance data.
 @param [in] fnCode    NGreNotifyTransformChange.
 @return TRUE.
 @retval TRUE  Stub; transform not cached.
*/
static ULONG __cdecl Gre2SdlNotifyTransformChange(ULONG hdc, ULONG lOptions,
                                                  ULONG pData, ULONG pInstance,
                                                  ULONG fnCode)
{
    int ctx = F_DbgCtxEnterf(F_DBG_SEC_GRE, F_DBG_LVL_VERBOSE,
                             "[GRE2SDL] Gre2SdlNotifyTransformChange(fn=0x%lx, hdc=%lu, lOptions=0x%lx)",
                             (unsigned long)fnCode, (unsigned long)hdc,
                             (unsigned long)lOptions);
    (void)pData; (void)pInstance;
    F_DbgCtxExitf(ctx, "TRUE (stub)");
    return (ULONG)TRUE;
}

/*!
 @brief NGreDisjointLines stub (Gre32Entry5).
 @param [in] hdc        Device context handle.
 @param [in] paptlPoint Pointer to a POINTL array of line end points.
 @param [in] cPoints    Number of (X,Y) pairs.
 @param [in] pInstance  Per-DC instance data.
 @param [in] fnCode     NGreDisjointLines.
 @return GPI_OK.
 @retval GPI_OK  Stub; no lines drawn.
*/
static ULONG __cdecl Gre2SdlDisjointLines(ULONG hdc, ULONG paptlPoint,
                                          ULONG cPoints, ULONG pInstance,
                                          ULONG fnCode)
{
    int ctx = F_DbgCtxEnterf(F_DBG_SEC_GRE, F_DBG_LVL_VERBOSE,
                             "[GRE2SDL] Gre2SdlDisjointLines(fn=0x%lx, hdc=%lu, cPoints=%lu)",
                             (unsigned long)fnCode, (unsigned long)hdc,
                             (unsigned long)cPoints);
    (void)paptlPoint; (void)pInstance;
    F_DbgCtxExitf(ctx, "GPI_OK (stub)");
    return (ULONG)GPI_OK;
}

/*!
 @brief NGreDrawLinesInPath stub (Gre32Entry6).
 @param [in] hdc       Device context handle.
 @param [in] pPath     Pointer to a PATH structure.
 @param [in] pCurve    Pointer to a CURVE structure.
 @param [in] cLines    Number of lines to draw.
 @param [in] pInstance Per-DC instance data.
 @param [in] fnCode    NGreDrawLinesInPath.
 @return TRUE.
 @retval TRUE  Stub; no path lines drawn.
*/
static ULONG __cdecl Gre2SdlDrawLinesInPath(ULONG hdc, ULONG pPath, ULONG pCurve,
                                            ULONG cLines, ULONG pInstance,
                                            ULONG fnCode)
{
    int ctx = F_DbgCtxEnterf(F_DBG_SEC_GRE, F_DBG_LVL_VERBOSE,
                             "[GRE2SDL] Gre2SdlDrawLinesInPath(fn=0x%lx, hdc=%lu, cLines=%ld)",
                             (unsigned long)fnCode, (unsigned long)hdc,
                             (long)cLines);
    (void)pPath; (void)pCurve; (void)pInstance;
    F_DbgCtxExitf(ctx, "TRUE (stub)");
    return (ULONG)TRUE;
}

/*!
 @brief NGrePolyShortLine stub (Gre32Entry4).
 @param [in] hdc       Device context handle.
 @param [in] psl       Pointer to the first SHORTLINE in the list.
 @param [in] pInstance Per-DC instance data.
 @param [in] fnCode    NGrePolyShortLine.
 @return GPI_OK.
 @retval GPI_OK  Stub; no short lines drawn.
*/
static ULONG __cdecl Gre2SdlPolyShortLine(ULONG hdc, ULONG psl,
                                          ULONG pInstance, ULONG fnCode)
{
    int ctx = F_DbgCtxEnterf(F_DBG_SEC_GRE, F_DBG_LVL_VERBOSE,
                             "[GRE2SDL] Gre2SdlPolyShortLine(fn=0x%lx, hdc=%lu)",
                             (unsigned long)fnCode, (unsigned long)hdc);
    (void)hdc; (void)psl; (void)pInstance;
    F_DbgCtxExitf(ctx, "GPI_OK (stub)");
    return (ULONG)GPI_OK;
}

/*!
 @brief NGrePolyScanline stub (Gre32Entry4).
 @param [in] hdc       Device context handle.
 @param [in] pScan     Pointer to a SCANDATA structure.
 @param [in] pInstance Per-DC instance data.
 @param [in] fnCode    NGrePolyScanline.
 @return GPI_OK.
 @retval GPI_OK  Stub; no scanlines drawn.
*/
static ULONG __cdecl Gre2SdlPolyScanline(ULONG hdc, ULONG pScan,
                                         ULONG pInstance, ULONG fnCode)
{
    int ctx = F_DbgCtxEnterf(F_DBG_SEC_GRE, F_DBG_LVL_VERBOSE,
                             "[GRE2SDL] Gre2SdlPolyScanline(fn=0x%lx, hdc=%lu)",
                             (unsigned long)fnCode, (unsigned long)hdc);
    (void)hdc; (void)pScan; (void)pInstance;
    F_DbgCtxExitf(ctx, "GPI_OK (stub)");
    return (ULONG)GPI_OK;
}

/*!
 @brief NGreQueryCharPositions stub (Gre32Entry9).
 @param [in] hdc       Device context handle.
 @param [in] pptlStart Pointer to the starting position.
 @param [in] lOptions  Option flags.
 @param [in] cChars    Number of bytes in the string.
 @param [in] pchString Pointer to the character string.
 @param [in] pAdx      Pointer to the increment array.
 @param [in] paptXY    Pointer to the output position array.
 @param [in] pInstance Per-DC instance data.
 @param [in] fnCode    NGreQueryCharPositions.
 @return GPI_OK.
 @retval GPI_OK  Stub; positions not filled.
*/
static ULONG __cdecl Gre2SdlQueryCharPositions(ULONG hdc, ULONG pptlStart,
                                               ULONG lOptions, ULONG cChars,
                                               ULONG pchString, ULONG pAdx,
                                               ULONG paptXY, ULONG pInstance,
                                               ULONG fnCode)
{
    int ctx = F_DbgCtxEnterf(F_DBG_SEC_GRE, F_DBG_LVL_VERBOSE,
                             "[GRE2SDL] Gre2SdlQueryCharPositions(fn=0x%lx, hdc=%lu, cChars=%ld)",
                             (unsigned long)fnCode, (unsigned long)hdc,
                             (long)cChars);
    (void)pptlStart; (void)lOptions; (void)pchString; (void)pAdx; (void)paptXY;
    (void)pInstance;
    F_DbgCtxExitf(ctx, "GPI_OK (stub)");
    return (ULONG)GPI_OK;
}

/*!
 @brief NGreQueryColorData stub (Gre32Entry5).
 @param [in] hdc       Device context handle.
 @param [in] lStart    Start index.
 @param [in] plData    Pointer to the output data array.
 @param [in] pInstance Per-DC instance data.
 @param [in] fnCode    NGreQueryColorData.
 @return TRUE.
 @retval TRUE  Stub; array left untouched.
*/
static ULONG __cdecl Gre2SdlQueryColorData(ULONG hdc, ULONG lStart, ULONG plData,
                                           ULONG pInstance, ULONG fnCode)
{
    int ctx = F_DbgCtxEnterf(F_DBG_SEC_GRE, F_DBG_LVL_VERBOSE,
                             "[GRE2SDL] Gre2SdlQueryColorData(fn=0x%lx, hdc=%lu, lStart=%ld)",
                             (unsigned long)fnCode, (unsigned long)hdc,
                             (long)lStart);
    (void)plData; (void)pInstance;
    F_DbgCtxExitf(ctx, "TRUE (stub)");
    return (ULONG)TRUE;
}

/*!
 @brief NGreQueryColorIndex stub (Gre32Entry5).
 @param [in] hdc       Device context handle.
 @param [in] lOptions  Query options.
 @param [in] clr       Colour to look up.
 @param [in] pInstance Per-DC instance data.
 @param [in] fnCode    NGreQueryColorIndex.
 @return 0.
 @retval 0  Stub; index 0 reported.
*/
static ULONG __cdecl Gre2SdlQueryColorIndex(ULONG hdc, ULONG lOptions, ULONG clr,
                                            ULONG pInstance, ULONG fnCode)
{
    int ctx = F_DbgCtxEnterf(F_DBG_SEC_GRE, F_DBG_LVL_VERBOSE,
                             "[GRE2SDL] Gre2SdlQueryColorIndex(fn=0x%lx, hdc=%lu, clr=0x%lx)",
                             (unsigned long)fnCode, (unsigned long)hdc,
                             (unsigned long)clr);
    (void)lOptions; (void)pInstance;
    F_DbgCtxExitf(ctx, "0 (stub)");
    return (ULONG)0;
}

/*!
 @brief NGreQueryDeviceBitmaps stub (Gre32Entry5).
 @param [in] hdc       Device context handle.
 @param [in] pFormat   Pointer to a BITMAPFORMAT structure.
 @param [in] lCount    Capacity of the format array.
 @param [in] pInstance Per-DC instance data.
 @param [in] fnCode    NGreQueryDeviceBitmaps.
 @return TRUE.
 @retval TRUE  Stub; formats left untouched.
*/
static ULONG __cdecl Gre2SdlQueryDeviceBitmaps(ULONG hdc, ULONG pFormat,
                                               ULONG lCount, ULONG pInstance,
                                               ULONG fnCode)
{
    int ctx = F_DbgCtxEnterf(F_DBG_SEC_GRE, F_DBG_LVL_VERBOSE,
                             "[GRE2SDL] Gre2SdlQueryDeviceBitmaps(fn=0x%lx, hdc=%lu, lCount=%ld)",
                             (unsigned long)fnCode, (unsigned long)hdc,
                             (long)lCount);
    (void)pFormat; (void)pInstance;
    F_DbgCtxExitf(ctx, "TRUE (stub)");
    return (ULONG)TRUE;
}

/*!
 @brief NGreQueryDevResource2 stub (Gre32Entry5).
 @param [in] hdc       Device context handle.
 @param [in] lType     Resource type.
 @param [in] lIndex    Resource index.
 @param [in] pInstance Per-DC instance data.
 @param [in] fnCode    NGreQueryDevResource2.
 @return NULL.
 @retval 0  Stub; no resource (documented error return).
*/
static ULONG __cdecl Gre2SdlQueryDevResource2(ULONG hdc, ULONG lType,
                                              ULONG lIndex, ULONG pInstance,
                                              ULONG fnCode)
{
    int ctx = F_DbgCtxEnterf(F_DBG_SEC_GRE, F_DBG_LVL_VERBOSE,
                             "[GRE2SDL] Gre2SdlQueryDevResource2(fn=0x%lx, hdc=%lu, lType=%lu)",
                             (unsigned long)fnCode, (unsigned long)hdc,
                             (unsigned long)lType);
    (void)lIndex; (void)pInstance;
    F_DbgCtxExitf(ctx, "NULL (stub)");
    return (ULONG)0;
}

/*!
 @brief NGreQueryLogColorTable stub (Gre32Entry7).
 @param [in] hdc       Device context handle.
 @param [in] lStart    Start index.
 @param [in] lCount    Number of entries.
 @param [in] lOptions  Query options.
 @param [in] plArray   Pointer to the output array.
 @param [in] pInstance Per-DC instance data.
 @param [in] fnCode    NGreQueryLogColorTable.
 @return 0.
 @retval 0  Stub; zero entries reported.
*/
static ULONG __cdecl Gre2SdlQueryLogColorTable(ULONG hdc, ULONG lStart,
                                               ULONG lCount, ULONG lOptions,
                                               ULONG plArray, ULONG pInstance,
                                               ULONG fnCode)
{
    int ctx = F_DbgCtxEnterf(F_DBG_SEC_GRE, F_DBG_LVL_VERBOSE,
                             "[GRE2SDL] Gre2SdlQueryLogColorTable(fn=0x%lx, hdc=%lu, lCount=%ld)",
                             (unsigned long)fnCode, (unsigned long)hdc,
                             (long)lCount);
    (void)lStart; (void)lOptions; (void)plArray; (void)pInstance;
    F_DbgCtxExitf(ctx, "0 (stub)");
    return (ULONG)0;
}

/*!
 @brief NGreQueryNearestColor stub (Gre32Entry5).
 @param [in] hdc       Device context handle.
 @param [in] lOptions  Query options.
 @param [in] clr       Colour to match.
 @param [in] pInstance Per-DC instance data.
 @param [in] fnCode    NGreQueryNearestColor.
 @return The input colour unchanged.
 @retval clr  Stub; nearest colour assumed identical to the request.
*/
static ULONG __cdecl Gre2SdlQueryNearestColor(ULONG hdc, ULONG lOptions,
                                              ULONG clr, ULONG pInstance,
                                              ULONG fnCode)
{
    int ctx = F_DbgCtxEnterf(F_DBG_SEC_GRE, F_DBG_LVL_VERBOSE,
                             "[GRE2SDL] Gre2SdlQueryNearestColor(fn=0x%lx, hdc=%lu, clr=0x%lx)",
                             (unsigned long)fnCode, (unsigned long)hdc,
                             (unsigned long)clr);
    (void)hdc; (void)lOptions; (void)pInstance;
    F_DbgCtxExitf(ctx, "0x%lx (stub, passthrough)", (unsigned long)clr);
    return clr;
}

/*!
 @brief NGreQueryRealColors stub (Gre32Entry7).
 @param [in] hdc       Device context handle.
 @param [in] lStart    Start index.
 @param [in] lCount    Number of entries.
 @param [in] lOptions  Query options.
 @param [in] plArray   Pointer to the output array.
 @param [in] pInstance Per-DC instance data.
 @param [in] fnCode    NGreQueryRealColors.
 @return 0.
 @retval 0  Stub; zero entries reported.
*/
static ULONG __cdecl Gre2SdlQueryRealColors(ULONG hdc, ULONG lStart,
                                            ULONG lCount, ULONG lOptions,
                                            ULONG plArray, ULONG pInstance,
                                            ULONG fnCode)
{
    int ctx = F_DbgCtxEnterf(F_DBG_SEC_GRE, F_DBG_LVL_VERBOSE,
                             "[GRE2SDL] Gre2SdlQueryRealColors(fn=0x%lx, hdc=%lu, lCount=%ld)",
                             (unsigned long)fnCode, (unsigned long)hdc,
                             (long)lCount);
    (void)lStart; (void)lOptions; (void)plArray; (void)pInstance;
    F_DbgCtxExitf(ctx, "0 (stub)");
    return (ULONG)0;
}

/*!
 * @brief NGreQueryRGBColor: translate a colour index to RGB.
 *
 * Negative indices are SYSCLR_* system colours and are resolved through
 * the default system-color table (g_SysClrDefaults); an unknown negative
 * index yields GPI_ALTERROR. Non-negative indices pass through unchanged
 * because the driver stays in RGB mode and every 0x00BBGGRR value is
 * representable on the 32-bit surface.
 *
 * @param [in] hdc        Device context handle.
 * @param [in] lOptions   Query options (LCOLOPT_REALIZED, LCOLOPT_INDEX).
 * @param [in] clr        Colour index to translate, or a SYSCLR_* value.
 * @param [in] pInstance  Per-DC instance data.
 * @param [in] fnCode     NGreQueryRGBColor.
 * @return The resolved 0x00BBGGRR value, or GPI_ALTERROR on error.
 * @retval GPI_ALTERROR  Unknown negative system-color index.
 */
static ULONG __cdecl Gre2SdlQueryRGBColor(ULONG hdc, ULONG lOptions, ULONG clr,
                                          ULONG pInstance, ULONG fnCode)
{
    ULONG ulRgb;
    int ctx = F_DbgCtxEnterf(F_DBG_SEC_GRE, F_DBG_LVL_VERBOSE,
                             "[GRE2SDL] Gre2SdlQueryRGBColor(fn=0x%lx, hdc=%lu, clr=0x%lx)",
                             (unsigned long)fnCode, (unsigned long)hdc,
                             (unsigned long)clr);
    (void)hdc; (void)lOptions; (void)pInstance;
    if ((LONG)clr < 0) {
        if (!ResolveSysColor((LONG)clr, &ulRgb)) {
            F_DbgCtxExitf(ctx, "GPI_ALTERROR (unknown SYSCLR %ld)", (long)clr);
            return (ULONG)GPI_ALTERROR;
        }
        F_DbgCtxExitf(ctx, "0x%lx (SYSCLR resolved)", (unsigned long)ulRgb);
        return ulRgb;
    }
    F_DbgCtxExitf(ctx, "0x%lx (passthrough, RGB mode)", (unsigned long)clr);
    return clr;
}

/*!
 @brief NGreQueryTextBox stub (Gre32Entry7).
 @param [in] hdc       Device context handle.
 @param [in] lCount    Number of characters.
 @param [in] pch       Pointer to the character string.
 @param [in] lOptions  Query options.
 @param [in] pptl      Pointer to the output POINTL array.
 @param [in] pInstance Per-DC instance data.
 @param [in] fnCode    NGreQueryTextBox.
 @return TRUE.
 @retval TRUE  Stub; box left untouched.
*/
static ULONG __cdecl Gre2SdlQueryTextBox(ULONG hdc, ULONG lCount, ULONG pch,
                                         ULONG lOptions, ULONG pptl,
                                         ULONG pInstance, ULONG fnCode)
{
    int ctx = F_DbgCtxEnterf(F_DBG_SEC_GRE, F_DBG_LVL_VERBOSE,
                             "[GRE2SDL] Gre2SdlQueryTextBox(fn=0x%lx, hdc=%lu, lCount=%ld)",
                             (unsigned long)fnCode, (unsigned long)hdc,
                             (long)lCount);
    (void)pch; (void)lOptions; (void)pptl; (void)pInstance;
    F_DbgCtxExitf(ctx, "TRUE (stub)");
    return (ULONG)TRUE;
}

/*!
 @brief NGreQueryWidthTable stub (Gre32Entry6).
 @param [in] hdc       Device context handle.
 @param [in] lStart    Start index.
 @param [in] cEntries  Number of entries.
 @param [in] plWidths  Pointer to the output width array.
 @param [in] pInstance Per-DC instance data.
 @param [in] fnCode    NGreQueryWidthTable.
 @return TRUE.
 @retval TRUE  Stub; widths left untouched.
*/
static ULONG __cdecl Gre2SdlQueryWidthTable(ULONG hdc, ULONG lStart,
                                            ULONG cEntries, ULONG plWidths,
                                            ULONG pInstance, ULONG fnCode)
{
    int ctx = F_DbgCtxEnterf(F_DBG_SEC_GRE, F_DBG_LVL_VERBOSE,
                             "[GRE2SDL] Gre2SdlQueryWidthTable(fn=0x%lx, hdc=%lu, cEntries=%ld)",
                             (unsigned long)fnCode, (unsigned long)hdc,
                             (long)cEntries);
    (void)lStart; (void)plWidths; (void)pInstance;
    F_DbgCtxExitf(ctx, "TRUE (stub)");
    return (ULONG)TRUE;
}

/*!
 @brief NGreRealizeColorTable stub (Gre32Entry3).
 @param [in] hdc       Device context handle.
 @param [in] pInstance Per-DC instance data.
 @param [in] fnCode    NGreRealizeColorTable.
 @return TRUE.
 @retval TRUE  Stub; table not realized.
*/
static ULONG __cdecl Gre2SdlRealizeColorTable(ULONG hdc, ULONG pInstance,
                                              ULONG fnCode)
{
    int ctx = F_DbgCtxEnterf(F_DBG_SEC_GRE, F_DBG_LVL_VERBOSE,
                             "[GRE2SDL] Gre2SdlRealizeColorTable(fn=0x%lx, hdc=%lu)",
                             (unsigned long)fnCode, (unsigned long)hdc);
    (void)hdc; (void)pInstance;
    F_DbgCtxExitf(ctx, "TRUE (stub)");
    return (ULONG)TRUE;
}

/*!
 @brief NGreRealizeFont stub (Gre32Entry6).
 @param [in] hdc       Device context handle.
 @param [in] lOptions  Realization options.
 @param [in] pAttrs    Pointer to FATTRS.
 @param [in] pFont     Pointer to FOCAFONT.
 @param [in] pInstance Per-DC instance data.
 @param [in] fnCode    NGreRealizeFont.
 @return GPI_OK.
 @retval GPI_OK  Stub; font not realized.
*/
static ULONG __cdecl Gre2SdlRealizeFont(ULONG hdc, ULONG lOptions, ULONG pAttrs,
                                        ULONG pFont, ULONG pInstance,
                                        ULONG fnCode)
{
    int ctx = F_DbgCtxEnterf(F_DBG_SEC_GRE, F_DBG_LVL_VERBOSE,
                             "[GRE2SDL] Gre2SdlRealizeFont(fn=0x%lx, hdc=%lu, lOptions=0x%lx)",
                             (unsigned long)fnCode, (unsigned long)hdc,
                             (unsigned long)lOptions);
    (void)pAttrs; (void)pFont; (void)pInstance;
    F_DbgCtxExitf(ctx, "GPI_OK (stub)");
    return (ULONG)GPI_OK;
}

/*!
 @brief NGreResetBounds stub (Gre32Entry4).
 @param [in] hdc       Device context handle.
 @param [in] lMode     Reset mode.
 @param [in] pInstance Per-DC instance data.
 @param [in] fnCode    NGreResetBounds.
 @return TRUE.
 @retval TRUE  Stub; bounds not reset.
*/
static ULONG __cdecl Gre2SdlResetBounds(ULONG hdc, ULONG lMode,
                                        ULONG pInstance, ULONG fnCode)
{
    int ctx = F_DbgCtxEnterf(F_DBG_SEC_GRE, F_DBG_LVL_VERBOSE,
                             "[GRE2SDL] Gre2SdlResetBounds(fn=0x%lx, hdc=%lu, lMode=%lu)",
                             (unsigned long)fnCode, (unsigned long)hdc,
                             (unsigned long)lMode);
    (void)pInstance;
    F_DbgCtxExitf(ctx, "TRUE (stub)");
    return (ULONG)TRUE;
}

/*!
 @brief NGreSetBitmapBits stub (Gre32Entry8).
 @param [in] hdc       Device context handle.
 @param [in] hbm       Bitmap handle.
 @param [in] lSrcX     Source X coordinate.
 @param [in] lSrcY     Source Y coordinate.
 @param [in] pBits     Pointer to the input data.
 @param [in] pBmi      Pointer to BITMAPINFO2.
 @param [in] pInstance Per-DC instance data.
 @param [in] fnCode    NGreSetBitmapBits.
 @return GPI_OK.
 @retval GPI_OK  Stub; bits not stored.
*/
static ULONG __cdecl Gre2SdlSetBitmapBits(ULONG hdc, ULONG hbm, ULONG lSrcX,
                                          ULONG lSrcY, ULONG pBits, ULONG pBmi,
                                          ULONG pInstance, ULONG fnCode)
{
    int ctx = F_DbgCtxEnterf(F_DBG_SEC_GRE, F_DBG_LVL_VERBOSE,
                             "[GRE2SDL] Gre2SdlSetBitmapBits(fn=0x%lx, hdc=%lu, hbm=%lu)",
                             (unsigned long)fnCode, (unsigned long)hdc,
                             (unsigned long)hbm);
    (void)lSrcX; (void)lSrcY; (void)pBits; (void)pBmi; (void)pInstance;
    F_DbgCtxExitf(ctx, "GPI_OK (stub)");
    return (ULONG)GPI_OK;
}

/*!
 @brief NGreSetCodePage stub (Gre32Entry4).
 @param [in] hdc       Device context handle.
 @param [in] lCodePage Code page to select.
 @param [in] pInstance Per-DC instance data.
 @param [in] fnCode    NGreSetCodePage.
 @return TRUE.
 @retval TRUE  Stub; code page not stored.
*/
static ULONG __cdecl Gre2SdlSetCodePage(ULONG hdc, ULONG lCodePage,
                                        ULONG pInstance, ULONG fnCode)
{
    int ctx = F_DbgCtxEnterf(F_DBG_SEC_GRE, F_DBG_LVL_VERBOSE,
                             "[GRE2SDL] Gre2SdlSetCodePage(fn=0x%lx, hdc=%lu, lCodePage=%lu)",
                             (unsigned long)fnCode, (unsigned long)hdc,
                             (unsigned long)lCodePage);
    (void)pInstance;
    F_DbgCtxExitf(ctx, "TRUE (stub)");
    return (ULONG)TRUE;
}

/*!
 @brief NGreSetLineOrigin stub (Gre32Entry5).
 @param [in] hdc       Device context handle.
 @param [in] pptl      Pointer to a POINTL holding the line origin.
 @param [in] lStyle    Line style.
 @param [in] pInstance Per-DC instance data.
 @param [in] fnCode    NGreSetLineOrigin.
 @return TRUE.
 @retval TRUE  Stub; origin not stored.
*/
static ULONG __cdecl Gre2SdlSetLineOrigin(ULONG hdc, ULONG pptl, ULONG lStyle,
                                          ULONG pInstance, ULONG fnCode)
{
    int ctx = F_DbgCtxEnterf(F_DBG_SEC_GRE, F_DBG_LVL_VERBOSE,
                             "[GRE2SDL] Gre2SdlSetLineOrigin(fn=0x%lx, hdc=%lu, lStyle=%ld)",
                             (unsigned long)fnCode, (unsigned long)hdc,
                             (long)lStyle);
    (void)pptl; (void)pInstance;
    F_DbgCtxExitf(ctx, "TRUE (stub)");
    return (ULONG)TRUE;
}

/*!
 @brief NGreUnlockDevice stub (Gre32Entry3).
 @param [in] hdc       Device context handle.
 @param [in] pInstance Per-DC instance data.
 @param [in] fnCode    NGreUnlockDevice.
 @return TRUE.
 @retval TRUE  Stub; device not unlocked.
*/
static ULONG __cdecl Gre2SdlUnlockDevice(ULONG hdc, ULONG pInstance, ULONG fnCode)
{
    int ctx = F_DbgCtxEnterf(F_DBG_SEC_GRE, F_DBG_LVL_VERBOSE,
                             "[GRE2SDL] Gre2SdlUnlockDevice(fn=0x%lx, hdc=%lu)",
                             (unsigned long)fnCode, (unsigned long)hdc);
    (void)hdc; (void)pInstance;
    F_DbgCtxExitf(ctx, "TRUE (stub)");
    return (ULONG)TRUE;
}

/*!
 @brief NGreUnrealizeColorTable stub (Gre32Entry3).
 @param [in] hdc       Device context handle.
 @param [in] pInstance Per-DC instance data.
 @param [in] fnCode    NGreUnrealizeColorTable.
 @return TRUE.
 @retval TRUE  Stub; table not unrealized.
*/
static ULONG __cdecl Gre2SdlUnrealizeColorTable(ULONG hdc, ULONG pInstance,
                                                ULONG fnCode)
{
    int ctx = F_DbgCtxEnterf(F_DBG_SEC_GRE, F_DBG_LVL_VERBOSE,
                             "[GRE2SDL] Gre2SdlUnrealizeColorTable(fn=0x%lx, hdc=%lu)",
                             (unsigned long)fnCode, (unsigned long)hdc);
    (void)hdc; (void)pInstance;
    F_DbgCtxExitf(ctx, "TRUE (stub)");
    return (ULONG)TRUE;
}

/*!
 @brief NGreSaveScreenBits stub (Gre32Entry4). Display-mandatory.
 @param [in] hdc       Device context handle.
 @param [in] prcl      Pointer to a RECTL to save.
 @param [in] pInstance Per-DC instance data.
 @param [in] fnCode    NGreSaveScreenBits.
 @return 0.
 @retval 0  Stub; no saved-bits handle (documented error return).
*/
static ULONG __cdecl Gre2SdlSaveScreenBits(ULONG hdc, ULONG prcl,
                                           ULONG pInstance, ULONG fnCode)
{
    int ctx = F_DbgCtxEnterf(F_DBG_SEC_GRE, F_DBG_LVL_VERBOSE,
                             "[GRE2SDL] Gre2SdlSaveScreenBits(fn=0x%lx, hdc=%lu)",
                             (unsigned long)fnCode, (unsigned long)hdc);
    (void)hdc; (void)prcl; (void)pInstance;
    F_DbgCtxExitf(ctx, "0 (stub)");
    return (ULONG)0;
}

/*!
 @brief NGreRestoreScreenBits stub (Gre32Entry6). Display-mandatory.
 @param [in] hdc       Device context handle.
 @param [in] hsbBits   Handle returned by GreSaveScreenBits.
 @param [in] prcl      Pointer to a RECTL to restore.
 @param [in] lOptions  Restore options.
 @param [in] pInstance Per-DC instance data.
 @param [in] fnCode    NGreRestoreScreenBits.
 @return TRUE.
 @retval TRUE  Stub; nothing restored.
*/
static ULONG __cdecl Gre2SdlRestoreScreenBits(ULONG hdc, ULONG hsbBits,
                                              ULONG prcl, ULONG lOptions,
                                              ULONG pInstance, ULONG fnCode)
{
    int ctx = F_DbgCtxEnterf(F_DBG_SEC_GRE, F_DBG_LVL_VERBOSE,
                             "[GRE2SDL] Gre2SdlRestoreScreenBits(fn=0x%lx, hdc=%lu, hsbBits=%lu)",
                             (unsigned long)fnCode, (unsigned long)hdc,
                             (unsigned long)hsbBits);
    (void)prcl; (void)lOptions; (void)pInstance;
    F_DbgCtxExitf(ctx, "TRUE (stub)");
    return (ULONG)TRUE;
}

/*!
 @brief NGreDeviceSetCursor stub (Gre32Entry5). Display-mandatory.
 @param [in] hdc       Device context handle.
 @param [in] pptl      Pointer to a POINTL holding the hot spot.
 @param [in] hbm       Cursor bitmap handle.
 @param [in] pInstance Per-DC instance data.
 @param [in] fnCode    NGreDeviceSetCursor.
 @return TRUE.
 @retval TRUE  Stub; cursor not set.
*/
static ULONG __cdecl Gre2SdlDeviceSetCursor(ULONG hdc, ULONG pptl, ULONG hbm,
                                            ULONG pInstance, ULONG fnCode)
{
    int ctx = F_DbgCtxEnterf(F_DBG_SEC_GRE, F_DBG_LVL_VERBOSE,
                             "[GRE2SDL] Gre2SdlDeviceSetCursor(fn=0x%lx, hdc=%lu, hbm=%lu)",
                             (unsigned long)fnCode, (unsigned long)hdc,
                             (unsigned long)hbm);
    (void)pptl; (void)pInstance;
    F_DbgCtxExitf(ctx, "TRUE (stub)");
    return (ULONG)TRUE;
}

/*!
 @brief NGreSetColorCursor stub (Gre32Entry4). Display-mandatory.
 @param [in] hdc       Device context handle.
 @param [in] pInfo     Pointer to a POINTERINFO structure.
 @param [in] pInstance Per-DC instance data.
 @param [in] fnCode    NGreSetColorCursor.
 @return TRUE.
 @retval TRUE  Stub; colour cursor not set.
*/
static ULONG __cdecl Gre2SdlSetColorCursor(ULONG hdc, ULONG pInfo,
                                           ULONG pInstance, ULONG fnCode)
{
    int ctx = F_DbgCtxEnterf(F_DBG_SEC_GRE, F_DBG_LVL_VERBOSE,
                             "[GRE2SDL] Gre2SdlSetColorCursor(fn=0x%lx, hdc=%lu)",
                             (unsigned long)fnCode, (unsigned long)hdc);
    (void)hdc; (void)pInfo; (void)pInstance;
    F_DbgCtxExitf(ctx, "TRUE (stub)");
    return (ULONG)TRUE;
}

/* ======================================================================== */
/*  OS2_PM_DRV_ENABLE                                                     */
/* ======================================================================== */

/*!
 * @brief OS/2 PM presentation-driver entry point.
 *
 * Subfunctions of interest:
 *   - EN_FILL_LDB:    per-client dispatch-table hook-up. Runs once for
 *                     every client that PMSERVER opens a DC for, and may
 *                     be re-invoked by GRE at any time; must always be
 *                     honoured and must always fill pRet->DispTab. Also
 *                     drives the lazy one-time global initialisation
 *                     (Gre2SdlInit), because DllMain must not do it.
 *   - EN_FILL_PDB:    no-op. GRE2SDL requests a single physical device
 *                     block (bit 0 of *pRet->Flags cleared in
 *                     EN_FILL_LDB), so there is nothing to do here.
 *   - EN_DISABLE_PDB: no-op. A display never terminates; window teardown
 *                     happens in DllMain(DETACH).
 *   - EN_ENABLE_CTX:  allocate per-DC instance data, return as pInstance.
 *   - EN_DISABLE_CTX: free the per-DC instance data.
 *
 * @param [in]  ulSubFunc  EN_* subfunction code.
 * @param [in]  pParam1    Subfunction-specific first parameter.
 * @param [in]  pParam2    Subfunction-specific second parameter.
 * @return 0 on success, (ULONG)-1 on failure.
 */
extern "C" ULONG EXPENTRY OS2_PM_DRV_ENABLE(ULONG ulSubFunc,
                                            PULONG pParam1,
                                            PLONG pParam2)
{
    int ctx = F_DbgCtxEnterf(F_DBG_SEC_GRE, F_DBG_LVL_VERBOSE,
                             "[GRE2SDL] OS2_PM_DRV_ENABLE(sub=%02lxh)",
                             (unsigned long)ulSubFunc);

    switch (ulSubFunc) {

    case EN_FILL_LDB: { /* FillLogicalDeviceBlock */
        PFLParamsLst  pInfo  = (PFLParamsLst)pParam1;
        PFLReturnsLst pRet   = (PFLReturnsLst)pParam2;
        ULONG         ulVersion;
        USHORT        cTableSize;
        PFN          *pTable;
        ULONG         idx;

        F_DbgPrint(F_DBG_SEC_GRE, F_DBG_LVL_INFO,
                   "[GRE2SDL] FillLogicalDeviceBlock: enter, "
                   "g_bReady=%d g_bInitTried=%d",
                   (int)g_bReady, (int)g_bInitTried);

        if (!Gre2SdlInit()) {
            F_DbgPrint(F_DBG_SEC_GRE, F_DBG_LVL_ERROR,
                       "[GRE2SDL] FillLogicalDeviceBlock: Gre2SdlInit failed");
            F_DbgCtxExitf(ctx, "-1 (Gre2SdlInit failed)");
            return (ULONG)-1;
        }

        if (!pInfo || !pRet || !pRet->DispTab) {
            F_DbgPrint(F_DBG_SEC_GRE, F_DBG_LVL_ERROR,
                       "[GRE2SDL] FillLogicalDeviceBlock: NULL pParam1/pParam2");
            F_DbgCtxExitf(ctx, "-1 (NULL pParam1/pParam2)");
            return (ULONG)-1;
        }

        ulVersion  = pInfo->Version;
        cTableSize = pInfo->TableSize;

        F_DbgPrint(F_DBG_SEC_GRE, F_DBG_LVL_INFO,
                   "[GRE2SDL] FillLogicalDeviceBlock: version=0x%lx, "
                   "cTableSize=%lu", (unsigned long)ulVersion,
                   (unsigned long)cTableSize);

        pTable = pRet->DispTab;

        /* Install hooks. Slot indices are the low-order byte of the
           corresponding NGre* code, per DDK practice. Attribute set/get
           is hooked at the GreDevice* level (0x9D / 0xA2), not at
           GreSet/GetAttributes (0x17 / 0x18). The latter two codes alias
           Set/GetCurrentPosition in a 256-slot table and must remain
           dedicated to them. */
#define HOOK(ngre, fn) \
            do { \
                idx = (ULONG)((ngre) & 0xFF); \
                if (idx < cTableSize) \
                    pTable[idx] = (PFN)(fn); \
            } while (0)

        /* Save the default (GRE-side) entry for GreNotifyClipChange
         * before overwriting the slot.  Gre2SdlNotifyClipChange will
         * re-dispatch to it, per OS/2 PM Ref Vol. 2. */
        idx = (ULONG)(NGreNotifyClipChange & 0xFF);
        if (idx < cTableSize) {
            g_pfnDefaultNotifyClipChange = (PFN_GRE2SDL_HOOK6)pTable[idx];
        } else {
            g_pfnDefaultNotifyClipChange = NULL;
        }

        HOOK(NGreSetCurrentPosition,   Gre2SdlSetCurrentPosition);
        HOOK(NGreGetCurrentPosition,   Gre2SdlGetCurrentPosition);
        HOOK(NGrePolyLine,             Gre2SdlPolyLine);
        HOOK(NGrePolyMarker,           Gre2SdlPolyMarker);
        HOOK(NGreBoxInterior,          Gre2SdlBoxInterior);
        HOOK(NGreBoxBoundary,          Gre2SdlBoxBoundary);
        HOOK(NGreBoxBoth,              Gre2SdlBoxBoth);
        HOOK(NGreFullArcBoth,          Gre2SdlFullArcBoth);
        HOOK(NGrePartialArc,           Gre2SdlPartialArc);
        HOOK(NGrePolySpline,           Gre2SdlPolySpline);
        HOOK(NGrePolyFillet,           Gre2SdlPolyFillet);
        HOOK(NGreCharString,           Gre2SdlCharString);
        HOOK(NGreCharStringPos,        Gre2SdlCharStringPos);
        HOOK(NGreDeviceSetAttributes,  DeviceSetAttributes);
        HOOK(NGreDeviceGetAttributes,  DeviceGetAttributes);
        HOOK(NGreDeviceSetDCOrigin,    Gre2SdlDeviceSetDCOrigin);
        HOOK(NGreNotifyClipChange,     Gre2SdlNotifyClipChange);
        HOOK(NGreQueryDeviceCaps,      Gre2SdlQueryDeviceCaps);
        HOOK(NGreSetPel,               Gre2SdlSetPel);
        HOOK(NGreGetPel,               Gre2SdlGetPel);

        /* Mandatory stubs: one function per slot, returns GPI_OK. */
        HOOK(NGreAccumulateBounds,          Gre2SdlAccumulateBounds);
        HOOK(NGreBitblt,                    Gre2SdlBitblt);
        HOOK(NGreCharStr,                   Gre2SdlCharStr);
        HOOK(NGreCreateLogColorTable,       Gre2SdlCreateLogColorTable);
        HOOK(NGreDeviceCreateBitmap,        Gre2SdlDeviceCreateBitmap);
        HOOK(NGreDeviceDeleteBitmap,        Gre2SdlDeviceDeleteBitmap);
        HOOK(NGreDeviceQueryFontAttributes, Gre2SdlDeviceQueryFontAttributes);
        HOOK(NGreDeviceQueryFonts,          Gre2SdlDeviceQueryFonts);
        HOOK(NGreDeviceSelectBitmap,        Gre2SdlDeviceSelectBitmap);
        HOOK(NGreDeviceSetGlobalAttribute,  Gre2SdlDeviceSetGlobalAttribute);
        HOOK(NGreDrawBits,                  Gre2SdlDrawBits);
        HOOK(NGreDrawBorder,                Gre2SdlDrawBorder);
        HOOK(NGreErasePS,                   Gre2SdlErasePS);
        HOOK(NGreGetBitmapBits,             Gre2SdlGetBitmapBits);
        HOOK(NGreGetBoundsData,             Gre2SdlGetBoundsData);
        HOOK(NGreGetCodePage,               Gre2SdlGetCodePage);
        HOOK(NGreGetDCOrigin,               Gre2SdlGetDCOrigin);
        HOOK(NGreGetLineOrigin,             Gre2SdlGetLineOrigin);
        HOOK(NGreGetPairKerningTable,       Gre2SdlGetPairKerningTable);
        HOOK(NGreImageData,                 Gre2SdlImageData);
        HOOK(NGreLockDevice,                Gre2SdlLockDevice);
        HOOK(NGreNotifyTransformChange,     Gre2SdlNotifyTransformChange);
        HOOK(NGreDisjointLines,             Gre2SdlDisjointLines);
        HOOK(NGreDrawLinesInPath,           Gre2SdlDrawLinesInPath);
        HOOK(NGrePolyShortLine,             Gre2SdlPolyShortLine);
        HOOK(NGrePolyScanline,              Gre2SdlPolyScanline);
        HOOK(NGreQueryCharPositions,        Gre2SdlQueryCharPositions);
        HOOK(NGreQueryColorData,            Gre2SdlQueryColorData);
        HOOK(NGreQueryColorIndex,           Gre2SdlQueryColorIndex);
        HOOK(NGreQueryDeviceBitmaps,        Gre2SdlQueryDeviceBitmaps);
        HOOK(NGreQueryDevResource2,         Gre2SdlQueryDevResource2);
        HOOK(NGreQueryLogColorTable,        Gre2SdlQueryLogColorTable);
        HOOK(NGreQueryNearestColor,         Gre2SdlQueryNearestColor);
        HOOK(NGreQueryRealColors,           Gre2SdlQueryRealColors);
        HOOK(NGreQueryRGBColor,             Gre2SdlQueryRGBColor);
        HOOK(NGreQueryTextBox,              Gre2SdlQueryTextBox);
        HOOK(NGreQueryWidthTable,           Gre2SdlQueryWidthTable);
        HOOK(NGreRealizeColorTable,         Gre2SdlRealizeColorTable);
        HOOK(NGreRealizeFont,               Gre2SdlRealizeFont);
        HOOK(NGreResetBounds,               Gre2SdlResetBounds);
        HOOK(NGreSetBitmapBits,             Gre2SdlSetBitmapBits);
        HOOK(NGreSetCodePage,               Gre2SdlSetCodePage);
        HOOK(NGreSetLineOrigin,             Gre2SdlSetLineOrigin);
        HOOK(NGreUnlockDevice,              Gre2SdlUnlockDevice);
        HOOK(NGreUnrealizeColorTable,       Gre2SdlUnrealizeColorTable);
        /* Display-mandatory stubs */
        HOOK(NGreSaveScreenBits,            Gre2SdlSaveScreenBits);
        HOOK(NGreRestoreScreenBits,         Gre2SdlRestoreScreenBits);
        HOOK(NGreDeviceSetCursor,           Gre2SdlDeviceSetCursor);
        HOOK(NGreSetColorCursor,            Gre2SdlSetColorCursor);

#undef HOOK

        /* FLReturnsLst::Flags is PUSHORT. Only bits 0 and 2 belong to
           the presentation driver; bits 3..15 are reserved and must be
           preserved.
             bit 0 = 0: single shared PDB
             bit 1 = 0: arbitrary DC count
             bit 2 = 1: ignore device/file name in DevOpenDC */
        if (pRet->Flags) {
            *pRet->Flags = (USHORT)((*pRet->Flags & 0xFFF8U) | 0x0004U);
        }

        F_DbgCtxExitf(ctx, "0 (FILL_LDB)");
        return 0;
    }

    case EN_FILL_PDB: { /* FillPhysicalDeviceBlock */
        F_DbgPrint(F_DBG_SEC_GRE, F_DBG_LVL_VERBOSE,
                   "[GRE2SDL] FillPhysicalDeviceBlock");
        F_DbgCtxExitf(ctx, "0 (FILL_PDB)");
        return 0;
    }

    case EN_DISABLE_PDB: /* DisablePhysicalDeviceBlock */
        F_DbgPrint(F_DBG_SEC_GRE, F_DBG_LVL_VERBOSE,
                   "[GRE2SDL] DisablePhysicalDeviceBlock");
        F_DbgCtxExitf(ctx, "0 (DISABLE_PDB)");
        return 0;

    case EN_ENABLE_CTX: { /* EnableDeviceContext */
        PDENPARAMS pDen = (PDENPARAMS)pParam1;
        PGRE2SDL_INSTANCE inst;
        PVOID  pv  = NULL;
        APIRET arc;

        if (!pDen) {
            F_DbgPrint(F_DBG_SEC_GRE, F_DBG_LVL_ERROR,
                       "[GRE2SDL] EnableDeviceContext: NULL pParam1");
            F_DbgCtxExitf(ctx, "-1 (NULL pParam1)");
            return (ULONG)-1;
        }

        F_DbgPrint(F_DBG_SEC_GRE, F_DBG_LVL_INFO,
                   "[GRE2SDL] EnableDeviceContext: ulType=0x%lx, hdc=%lu",
                   (unsigned long)pDen->ulType,
                   (unsigned long)pDen->ulHDC);

        arc = DosAllocMem(&pv, sizeof(GRE2SDL_INSTANCE),
                          PAG_COMMIT | PAG_READ | PAG_WRITE);
        if (arc != 0 || pv == NULL) {
            F_DbgPrint(F_DBG_SEC_GRE, F_DBG_LVL_ERROR,
                       "[GRE2SDL] EnableDeviceContext: out of memory");
            F_DbgCtxExitf(ctx, "-1 (out of memory)");
            return (ULONG)-1;
        }
        inst = (PGRE2SDL_INSTANCE)pv;
        memset(inst, 0, sizeof(*inst));
        inst->CurrentLineAttributes    = DefaultLineAttributes;
        inst->CurrentTextAttributes    = DefaultTextAttributes;
        inst->CurrentMarkerAttributes  = DefaultMarkerAttributes;
        inst->CurrentPatternAttributes = DefaultPatternAttributes;
        inst->CurrentImageAttributes   = DefaultImageAttributes;
        inst->ptlCurPos.x     = 0;
        inst->ptlCurPos.y     = 0;
        inst->ptlOrigin.x     = 0;
        inst->ptlOrigin.y     = 0;
        inst->rclClip.xLeft   = 0;
        inst->rclClip.yBottom = 0;
        inst->rclClip.xRight  = 0;
        inst->rclClip.yTop    = 0;
        inst->fClipSet        = FALSE;

        F_DbgPrint(F_DBG_SEC_GRE, F_DBG_LVL_INFO,
                   "[GRE2SDL] EnableDeviceContext -> pInstance=%p",
                   (void *)inst);
        F_DbgCtxExitf(ctx, "pInstance=%p", (void *)inst);
        return (ULONG)inst;
    }

    case EN_DISABLE_CTX: { /* DisableDeviceContext */
        PGRE2SDL_INSTANCE inst = (PGRE2SDL_INSTANCE)pParam1;
        if (inst) DosFreeMem(inst);
        F_DbgPrint(F_DBG_SEC_GRE, F_DBG_LVL_INFO,
                   "[GRE2SDL] DisableDeviceContext");
        F_DbgCtxExitf(ctx, "0 (DISABLE_CTX)");
        return 0;
    }

    case EN_SAVE_CTX:    /* SaveDCState */
    case EN_RESTORE_CTX: /* RestoreDCState */
    case EN_RESET_CTX:   /* ResetDCState */
        F_DbgPrint(F_DBG_SEC_GRE, F_DBG_LVL_VERBOSE,
                   "[GRE2SDL] subfunction %02lxh", (unsigned long)ulSubFunc);
        F_DbgCtxExitf(ctx, "0 (ctx state)");
        return 0;

    case EN_COMPLETE_OPENDC: { /* CompleteOpenDC */
        PGRE2SDL_INSTANCE inst = (PGRE2SDL_INSTANCE)pParam2;
        F_DbgPrint(F_DBG_SEC_GRE, F_DBG_LVL_INFO,
                   "[GRE2SDL] CompleteOpenDC: hdc=%lu, pInstance=%p",
                   (unsigned long)pParam1, (void *)inst);
        F_DbgCtxExitf(ctx, "0 (COMPLETE_OPENDC)");
        return 0;
    }

    case EN_BEGIN_CLOSEDC: /* BeginCloseDC */
        F_DbgPrint(F_DBG_SEC_GRE, F_DBG_LVL_INFO,
                   "[GRE2SDL] BeginCloseDC");
        F_DbgCtxExitf(ctx, "0 (BEGIN_CLOSEDC)");
        return 0;

    case EN_INSTALL_HOOKS: /* InstallPMEngineDisplayHooks */
        F_DbgPrint(F_DBG_SEC_GRE, F_DBG_LVL_WARNING,
                   "[GRE2SDL] InstallPMEngineDisplayHooks not implemented");
        F_DbgCtxExitf(ctx, "0 (INSTALL_HOOKS)");
        return 0;

    default:
        F_DbgPrint(F_DBG_SEC_GRE, F_DBG_LVL_WARNING,
                   "[GRE2SDL] unsupported subfunction %02lxh",
                   (unsigned long)ulSubFunc);
        F_DbgCtxExitf(ctx, "-1 (unsupported subfunction %02lxh)",
                      (unsigned long)ulSubFunc);
        return (ULONG)-1;
    }
}

/* ======================================================================== */
/*  Tier 1: rendering hooks                                               */
/* ======================================================================== */


/*!
 * @brief GreSetCurrentPosition: record the current position for this DC.
 *
 * Pure state update; no drawing.
 */
static ULONG __cdecl Gre2SdlSetCurrentPosition(ULONG hdc, ULONG pptl,
                                                ULONG pInstance, ULONG fnCode)
{
    PGRE2SDL_INSTANCE inst = (PGRE2SDL_INSTANCE)pInstance;
    PPOINTL p = (PPOINTL)pptl;

    int ctx = F_DbgCtxEnterf(F_DBG_SEC_GRE, F_DBG_LVL_VERBOSE,
                             "[GRE2SDL] Gre2SdlSetCurrentPosition(fn=0x%lx, hdc=%lu)",
                             (unsigned long)fnCode, (unsigned long)hdc);

    (void)hdc; (void)fnCode;
    if (!inst || !p) { F_DbgCtxExitf(ctx, "-1 (bad args)"); return (ULONG)-1; }
    inst->ptlCurPos = *p;
    F_DbgCtxExitf(ctx, "0");
    return 0;
}

/*!
 * @brief GreGetCurrentPosition: return the current position for this DC.
 */
static ULONG __cdecl Gre2SdlGetCurrentPosition(ULONG hdc, ULONG pptl,
                                                ULONG pInstance, ULONG fnCode)
{
    PGRE2SDL_INSTANCE inst = (PGRE2SDL_INSTANCE)pInstance;
    PPOINTL p = (PPOINTL)pptl;

    int ctx = F_DbgCtxEnterf(F_DBG_SEC_GRE, F_DBG_LVL_VERBOSE,
                             "[GRE2SDL] Gre2SdlGetCurrentPosition(fn=0x%lx, hdc=%lu)",
                             (unsigned long)fnCode, (unsigned long)hdc);

    (void)hdc; (void)fnCode;
    if (!inst || !p) { F_DbgCtxExitf(ctx, "-1 (bad args)"); return (ULONG)-1; }
    *p = inst->ptlCurPos;
    F_DbgCtxExitf(ctx, "0");
    return 0;
}

/*!
 * @brief GrePolyLine: draw a polyline in the DC's foreground colour.
 *
 * The current position supplies the first vertex: cPoints counts segments
 * and pptl holds their end points. Zero segments is a successful no-op
 * that leaves the current position unchanged.
 *
 * Each segment is drawn with Bresenham into g_pBuf under g_hmtxDraw.
 * The current position is updated to the last point.
 */
static ULONG __cdecl Gre2SdlPolyLine(ULONG hdc, ULONG pptl, ULONG cPoints,
                                      ULONG pInstance, ULONG fnCode)
{
    PGRE2SDL_INSTANCE inst = (PGRE2SDL_INSTANCE)pInstance;
    PPOINTL pts = (PPOINTL)pptl;
    Uint8   r, g, b;
    ULONG   i;

    int ctx = F_DbgCtxEnterf(F_DBG_SEC_GRE, F_DBG_LVL_VERBOSE,
                             "[GRE2SDL] Gre2SdlPolyLine(fn=0x%lx, hdc=%lu, cPoints=%lu)",
                             (unsigned long)fnCode, (unsigned long)hdc,
                             (unsigned long)cPoints);

    (void)hdc; (void)fnCode;

    if (!inst) { F_DbgCtxExitf(ctx, "-1 (no inst)"); return (ULONG)-1; }
    if (cPoints == 0) { F_DbgCtxExitf(ctx, "0 (no segments)"); return 0; }
    if (!pts) { F_DbgCtxExitf(ctx, "-1 (bad args)"); return (ULONG)-1; }

    Os2ColorToRgb(inst->CurrentLineAttributes.lbnd.lColor, &r, &g, &b);

    DosRequestMutexSem(g_hmtxDraw, SEM_INDEFINITE_WAIT);
    CanvasLine(inst->ptlCurPos.x, inst->ptlCurPos.y,
               pts[0].x, pts[0].y, r, g, b, inst,
               inst->CurrentLineAttributes.lbnd.usMixMode);
    for (i = 0; i < cPoints - 1; i++) {
        CanvasLine(pts[i].x,   pts[i].y,
                   pts[i+1].x, pts[i+1].y, r, g, b, inst,
                   inst->CurrentLineAttributes.lbnd.usMixMode);
    }
    DosReleaseMutexSem(g_hmtxDraw);

    inst->ptlCurPos = pts[cPoints - 1];
    F_DbgCtxExitf(ctx, "0");
    return 0;
}

/*!
 * @brief GrePolyMarker: draw marker pixels in the DC's foreground colour.
 */
static ULONG __cdecl Gre2SdlPolyMarker(ULONG hdc, ULONG pptl, ULONG cPoints,
                                        ULONG pInstance, ULONG fnCode)
{
    PGRE2SDL_INSTANCE inst = (PGRE2SDL_INSTANCE)pInstance;
    PPOINTL pts = (PPOINTL)pptl;
    Uint8   r, g, b;
    ULONG   i;

    int ctx = F_DbgCtxEnterf(F_DBG_SEC_GRE, F_DBG_LVL_VERBOSE,
                             "[GRE2SDL] Gre2SdlPolyMarker(fn=0x%lx, hdc=%lu, cPoints=%lu)",
                             (unsigned long)fnCode, (unsigned long)hdc,
                             (unsigned long)cPoints);

    (void)hdc; (void)fnCode;

    if (!inst || !pts || cPoints < 1) { F_DbgCtxExitf(ctx, "-1 (bad args)"); return (ULONG)-1; }

    Os2ColorToRgb(inst->CurrentMarkerAttributes.mbnd.lColor, &r, &g, &b);

    DosRequestMutexSem(g_hmtxDraw, SEM_INDEFINITE_WAIT);
    for (i = 0; i < cPoints; i++) {
        CanvasPixel(pts[i].x, pts[i].y, r, g, b, inst,
                    inst->CurrentMarkerAttributes.mbnd.usMixMode);
    }
    DosReleaseMutexSem(g_hmtxDraw);

    inst->ptlCurPos = pts[cPoints - 1];
    F_DbgCtxExitf(ctx, "0");
    return 0;
}

/*!
 * @brief GreBoxInterior: filled rectangle from current position to bp->ptl.
 */
static ULONG __cdecl Gre2SdlBoxInterior(ULONG hdc, ULONG pBoxParams,
                                         ULONG pInstance, ULONG fnCode)
{
    PGRE2SDL_INSTANCE inst = (PGRE2SDL_INSTANCE)pInstance;
    PBOXPARAMS bp = (PBOXPARAMS)pBoxParams;
    Uint8 r, g, b;

    int ctx = F_DbgCtxEnterf(F_DBG_SEC_GRE, F_DBG_LVL_VERBOSE,
                             "[GRE2SDL] Gre2SdlBoxInterior(fn=0x%lx, hdc=%lu)",
                             (unsigned long)fnCode, (unsigned long)hdc);

    (void)hdc; (void)fnCode;

    if (!inst || !bp) { F_DbgCtxExitf(ctx, "-1 (bad args)"); return (ULONG)-1; }

    Os2ColorToRgb(inst->CurrentPatternAttributes.abnd.lColor, &r, &g, &b);

    DosRequestMutexSem(g_hmtxDraw, SEM_INDEFINITE_WAIT);
    CanvasRect(inst->ptlCurPos.x, inst->ptlCurPos.y,
               bp->ptl.x - inst->ptlCurPos.x,
               bp->ptl.y - inst->ptlCurPos.y,
               r, g, b, TRUE, inst,
               inst->CurrentPatternAttributes.abnd.usMixMode);
    DosReleaseMutexSem(g_hmtxDraw);

    inst->ptlCurPos = bp->ptl;
    F_DbgCtxExitf(ctx, "0");
    return 0;
}

/*!
 * @brief GreBoxBoundary: outlined rectangle from current position to bp->ptl.
 */
static ULONG __cdecl Gre2SdlBoxBoundary(ULONG hdc, ULONG pBoxParams,
                                         ULONG pInstance, ULONG fnCode)
{
    PGRE2SDL_INSTANCE inst = (PGRE2SDL_INSTANCE)pInstance;
    PBOXPARAMS bp = (PBOXPARAMS)pBoxParams;
    Uint8 r, g, b;

    int ctx = F_DbgCtxEnterf(F_DBG_SEC_GRE, F_DBG_LVL_VERBOSE,
                             "[GRE2SDL] Gre2SdlBoxBoundary(fn=0x%lx, hdc=%lu)",
                             (unsigned long)fnCode, (unsigned long)hdc);

    (void)hdc; (void)fnCode;

    if (!inst || !bp) { F_DbgCtxExitf(ctx, "-1 (bad args)"); return (ULONG)-1; }

    Os2ColorToRgb(inst->CurrentPatternAttributes.abnd.lColor, &r, &g, &b);

    DosRequestMutexSem(g_hmtxDraw, SEM_INDEFINITE_WAIT);
    CanvasRect(inst->ptlCurPos.x, inst->ptlCurPos.y,
               bp->ptl.x - inst->ptlCurPos.x,
               bp->ptl.y - inst->ptlCurPos.y,
               r, g, b, FALSE, inst,
               inst->CurrentPatternAttributes.abnd.usMixMode);
    DosReleaseMutexSem(g_hmtxDraw);

    inst->ptlCurPos = bp->ptl;
    F_DbgCtxExitf(ctx, "0");
    return 0;
}

/*!
 * @brief GreBoxBoth: filled rectangle with an outline.
 */
static ULONG __cdecl Gre2SdlBoxBoth(ULONG hdc, ULONG pBoxParams,
                                     ULONG pInstance, ULONG fnCode)
{
    PGRE2SDL_INSTANCE inst = (PGRE2SDL_INSTANCE)pInstance;
    PBOXPARAMS bp = (PBOXPARAMS)pBoxParams;
    Uint8 r, g, b;

    int ctx = F_DbgCtxEnterf(F_DBG_SEC_GRE, F_DBG_LVL_VERBOSE,
                             "[GRE2SDL] Gre2SdlBoxBoth(fn=0x%lx, hdc=%lu)",
                             (unsigned long)fnCode, (unsigned long)hdc);

    (void)hdc; (void)fnCode;

    if (!inst || !bp) { F_DbgCtxExitf(ctx, "-1 (bad args)"); return (ULONG)-1; }

    Os2ColorToRgb(inst->CurrentPatternAttributes.abnd.lColor, &r, &g, &b);

    DosRequestMutexSem(g_hmtxDraw, SEM_INDEFINITE_WAIT);
    CanvasRect(inst->ptlCurPos.x, inst->ptlCurPos.y,
               bp->ptl.x - inst->ptlCurPos.x,
               bp->ptl.y - inst->ptlCurPos.y,
               r, g, b, TRUE, inst,
               inst->CurrentPatternAttributes.abnd.usMixMode);
    CanvasRect(inst->ptlCurPos.x, inst->ptlCurPos.y,
               bp->ptl.x - inst->ptlCurPos.x,
               bp->ptl.y - inst->ptlCurPos.y,
               r, g, b, FALSE, inst,
               inst->CurrentPatternAttributes.abnd.usMixMode);
    DosReleaseMutexSem(g_hmtxDraw);

    inst->ptlCurPos = bp->ptl;
    F_DbgCtxExitf(ctx, "0");
    return 0;
}

/*!
 * @brief GreFullArcBoth: approximate a full circle from the current point.
 *
 * fxMultiplier is a FIXED radius in the high 16 bits. The circle is
 * rasterised by scanning x and solving y = sqrt(r^2 - (x-r)^2), one pair
 * of points per column. Fine enough for a first-pass display driver.
 */
static ULONG __cdecl Gre2SdlFullArcBoth(ULONG hdc, ULONG fxMultiplier,
                                         ULONG pInstance, ULONG fnCode)
{
    PGRE2SDL_INSTANCE inst = (PGRE2SDL_INSTANCE)pInstance;
    FIXED  fx = (FIXED)fxMultiplier;
    int    rx = (int)((fx >> 16) & 0xFFFF);
    Uint8  r, g, b;
    int    w;

    int ctx = F_DbgCtxEnterf(F_DBG_SEC_GRE, F_DBG_LVL_VERBOSE,
                             "[GRE2SDL] Gre2SdlFullArcBoth(fn=0x%lx, hdc=%lu, fxMultiplier=0x%lx)",
                             (unsigned long)fnCode, (unsigned long)hdc,
                             (unsigned long)fxMultiplier);

    (void)hdc; (void)fnCode;

    if (!inst || rx <= 0) { F_DbgCtxExitf(ctx, "-1 (bad args)"); return (ULONG)-1; }

    Os2ColorToRgb(inst->CurrentPatternAttributes.abnd.lColor, &r, &g, &b);

    DosRequestMutexSem(g_hmtxDraw, SEM_INDEFINITE_WAIT);
    for (w = 0; w < rx * 2; w++) {
        int h = (int)sqrt((double)(rx * rx - (w - rx) * (w - rx)));
        CanvasPixel(inst->ptlCurPos.x + w - rx, inst->ptlCurPos.y + h,
                    r, g, b, inst,
                    inst->CurrentPatternAttributes.abnd.usMixMode);
        CanvasPixel(inst->ptlCurPos.x + w - rx, inst->ptlCurPos.y - h,
                    r, g, b, inst,
                    inst->CurrentPatternAttributes.abnd.usMixMode);
    }
    DosReleaseMutexSem(g_hmtxDraw);

    F_DbgCtxExitf(ctx, "0");
    return 0;
}

/*!
 * @brief GrePartialArc: currently delegates to GreFullArcBoth.
 *
 * Start angle and sweep are not honoured yet; TODO when the transform
 * layer arrives.
 */
static ULONG __cdecl Gre2SdlPartialArc(ULONG hdc, ULONG pptlCenter,
                                        ULONG fxMultiplier, ULONG fxStart,
                                        ULONG fxSweep, ULONG pInstance,
                                        ULONG fnCode)
{
    int ctx = F_DbgCtxEnterf(F_DBG_SEC_GRE, F_DBG_LVL_VERBOSE,
                             "[GRE2SDL] Gre2SdlPartialArc(fn=0x%lx, hdc=%lu)",
                             (unsigned long)fnCode, (unsigned long)hdc);
    ULONG rc;
    (void)pptlCenter; (void)fxStart; (void)fxSweep;
    rc = Gre2SdlFullArcBoth(hdc, fxMultiplier, pInstance, fnCode);
    F_DbgCtxExitf(ctx, "0x%lx (delegated)", (unsigned long)rc);
    return rc;
}

/*!
 * @brief GrePolySpline: currently delegates to GrePolyLine.
 */
static ULONG __cdecl Gre2SdlPolySpline(ULONG hdc, ULONG pptl, ULONG cPoints,
                                        ULONG pInstance, ULONG fnCode)
{
    int ctx = F_DbgCtxEnterf(F_DBG_SEC_GRE, F_DBG_LVL_VERBOSE,
                             "[GRE2SDL] Gre2SdlPolySpline(fn=0x%lx, hdc=%lu)",
                             (unsigned long)fnCode, (unsigned long)hdc);
    ULONG rc = Gre2SdlPolyLine(hdc, pptl, cPoints, pInstance, fnCode);
    F_DbgCtxExitf(ctx, "0x%lx (delegated)", (unsigned long)rc);
    return rc;
}

/*!
 * @brief GrePolyFillet: currently delegates to GrePolyLine.
 */
static ULONG __cdecl Gre2SdlPolyFillet(ULONG hdc, ULONG pptl, ULONG cPoints,
                                        ULONG pInstance, ULONG fnCode)
{
    int ctx = F_DbgCtxEnterf(F_DBG_SEC_GRE, F_DBG_LVL_VERBOSE,
                             "[GRE2SDL] Gre2SdlPolyFillet(fn=0x%lx, hdc=%lu)",
                             (unsigned long)fnCode, (unsigned long)hdc);
    ULONG rc = Gre2SdlPolyLine(hdc, pptl, cPoints, pInstance, fnCode);
    F_DbgCtxExitf(ctx, "0x%lx (delegated)", (unsigned long)rc);
    return rc;
}

/*!
 * @brief GreCharString: placeholder that draws a single pixel.
 *
 * Real glyph rendering requires SDL_ttf and an IFI/font-resolution path.
 * Until that is in place, this preserves the current-position contract
 * (the position is not advanced, matching "no visible advance").
 */
static ULONG __cdecl Gre2SdlCharString(ULONG hdc, ULONG cch, ULONG pch,
                                        ULONG pInstance, ULONG fnCode)
{
    PGRE2SDL_INSTANCE inst = (PGRE2SDL_INSTANCE)pInstance;
    Uint8 r, g, b;

    int ctx = F_DbgCtxEnterf(F_DBG_SEC_GRE, F_DBG_LVL_VERBOSE,
                             "[GRE2SDL] Gre2SdlCharString(fn=0x%lx, hdc=%lu, cch=%lu)",
                             (unsigned long)fnCode, (unsigned long)hdc,
                             (unsigned long)cch);

    (void)hdc; (void)cch; (void)pch; (void)fnCode;

    if (!inst) { F_DbgCtxExitf(ctx, "-1 (no inst)"); return (ULONG)-1; }

    Os2ColorToRgb(inst->CurrentTextAttributes.cbnd.lColor, &r, &g, &b);

    DosRequestMutexSem(g_hmtxDraw, SEM_INDEFINITE_WAIT);
    CanvasPixel(inst->ptlCurPos.x, inst->ptlCurPos.y, r, g, b, inst,
                inst->CurrentTextAttributes.cbnd.usMixMode);
    DosReleaseMutexSem(g_hmtxDraw);

    F_DbgCtxExitf(ctx, "0");
    return 0;
}

/*!
 * @brief GreCharStringPos: set current position, then draw at it.
 */
static ULONG __cdecl Gre2SdlCharStringPos(ULONG hdc, ULONG pptl, ULONG prcl,
                                           ULONG flOptions, ULONG cch,
                                           ULONG pch, ULONG pAdx,
                                           ULONG pCspInfo, ULONG pInstance,
                                           ULONG fnCode)
{
    PGRE2SDL_INSTANCE inst = (PGRE2SDL_INSTANCE)pInstance;
    PPOINTL p = (PPOINTL)pptl;

    int ctx = F_DbgCtxEnterf(F_DBG_SEC_GRE, F_DBG_LVL_VERBOSE,
                             "[GRE2SDL] Gre2SdlCharStringPos(fn=0x%lx, hdc=%lu)",
                             (unsigned long)fnCode, (unsigned long)hdc);
    ULONG rc;

    (void)hdc; (void)prcl; (void)flOptions; (void)cch; (void)pch;
    (void)pAdx; (void)pCspInfo; (void)fnCode;

    if (!inst || !p) { F_DbgCtxExitf(ctx, "-1 (bad args)"); return (ULONG)-1; }
    inst->ptlCurPos = *p;
    rc = Gre2SdlCharString(hdc, cch, pch, pInstance, fnCode);
    F_DbgCtxExitf(ctx, "0x%lx", (unsigned long)rc);
    return rc;
}

/*!
 * @brief GreDeviceSetAttributes: update the DC's attributes.
 *
 * Accepts any of PRIM_LINE / PRIM_CHAR / PRIM_MARKER / PRIM_AREA / PRIM_IMAGE. 
 */

static BOOL __cdecl DeviceSetAttributes(HDC hdc, ULONG lPrimType,
                                         ULONG flDefsMask, ULONG flAttrsMask,
                                         PVOID pBundle, PVOID pInstance,
                                         ULONG fnCode)
{
    PGRE2SDL_INSTANCE inst = (PGRE2SDL_INSTANCE)pInstance;
    PBUNDLE pb = (PBUNDLE)pBundle;

    int ctx = F_DbgCtxEnterf(F_DBG_SEC_GRE, F_DBG_LVL_VERBOSE,
                             "[GRE2SDL] DeviceSetAttributes(fn=0x%lx, hdc=%lu, lPrimType=0x%lx, flDefs=0x%lx, flAttrs=0x%lx)",
                             fnCode, (unsigned long)hdc,
                             lPrimType,
                             flDefsMask,
                             flAttrsMask);

    (void)hdc;

    if (!inst || !pb)
    {
        F_DbgCtxExitf(ctx, "FALSE");
        return FALSE;
    }

    if (!flAttrsMask)
    {
        F_DbgCtxExitf(ctx, "TRUE"); 
        return TRUE;
    }

    switch (lPrimType) {
        case PRIM_LINE: {
            PDLINEBUNDLE lb = (PDLINEBUNDLE)pb;

            if (flDefsMask == ALL_DEFAULTS && flAttrsMask == ALL_DEFAULTS)
            {
                inst->CurrentLineAttributes = DefaultLineAttributes;
                break;
            }
            inst->CurrentLineAttributes.ldef = lb->ldef;

            if (flAttrsMask & LBB_COLOR)
            {
                inst->CurrentLineAttributes.lbnd.lColor = (flDefsMask & LBB_COLOR) ?
                                        DefaultLineAttributes.lbnd.lColor :
                                        lb->lbnd.lColor;
            }

            if (flAttrsMask & LBB_BACK_COLOR)
            {
                inst->CurrentLineAttributes.lbnd.lBackColor = (flDefsMask & LBB_BACK_COLOR) ?
                                         DefaultLineAttributes.lbnd.lBackColor :
                                         lb->lbnd.lBackColor;
            }

            if (flAttrsMask & LBB_WIDTH)
            {
                inst->CurrentLineAttributes.lbnd.fxWidth = (flDefsMask & LBB_WIDTH) ?
                                 DefaultLineAttributes.lbnd.fxWidth :
                                 lb->lbnd.fxWidth;
            }
            if (flAttrsMask & LBB_TYPE)
            {
                inst->CurrentLineAttributes.lbnd.usType = (flDefsMask & LBB_TYPE) ?
                                DefaultLineAttributes.lbnd.usType :
                                lb->lbnd.usType;
            }

            if (flAttrsMask & LBB_END)
            {
                inst->CurrentLineAttributes.lbnd.usEnd = (flDefsMask & LBB_END) ?
                               DefaultLineAttributes.lbnd.usEnd :
                               lb->lbnd.usEnd;
            }

            if (flAttrsMask & LBB_JOIN)
            {
                inst->CurrentLineAttributes.lbnd.usJoin = (flDefsMask & LBB_JOIN) ?
                                DefaultLineAttributes.lbnd.usJoin :
                                lb->lbnd.usJoin;
            }

            if (flAttrsMask & LBB_MIX_MODE)
            {
                USHORT MixMode = (flDefsMask & LBB_MIX_MODE) ?
                      DefaultLineAttributes.lbnd.usMixMode :
                      lb->lbnd.usMixMode;

                if (MixMode == 0)
                {
                    inst->CurrentLineAttributes.lbnd.usMixMode = DEFAULT_FOREGROUND_MIX;
                } else if (MixMode > 0 &&
                    MixMode < NUM_OF_FOREGROUND_MIXES &&
                    MixMode != (USHORT)3) //No such mix code in pmgpi
                {
                    inst->CurrentLineAttributes.lbnd.usMixMode = MixMode;
                }
                else
                {
                    F_DbgCtxExitf(ctx, "FALSE");
                    return FALSE;
                }

            }
            if (flAttrsMask & LBB_BACK_MIX_MODE)
            {
                USHORT MixMode = (flDefsMask & LBB_BACK_MIX_MODE) ?
                      DefaultLineAttributes.lbnd.usBackMixMode :
                      lb->lbnd.usBackMixMode;

                switch (MixMode)
                {
                    case BM_DEFAULT: MixMode = DEFAULT_BACKGROUND_MIX;
                    case BM_OR:
                    case BM_OVERPAINT:
                    case BM_XOR:
                    case BM_LEAVEALONE:
                    case BM_SRCTRANSPARENT:
                    case BM_DESTTRANSPARENT:
                    {
                        inst->CurrentLineAttributes.lbnd.usBackMixMode = MixMode;
                        break;
                    }
                    default:
                    {
                        F_DbgCtxExitf(ctx, "FALSE");
                        return FALSE;
                    }
                }
            }

            if (flAttrsMask & LBB_GEOM_WIDTH)
            {
                LONG GeomWidth = (flDefsMask & LBB_GEOM_WIDTH) ?
                        DefaultLineAttributes.lbnd.lGeomWidth :
                        lb->lbnd.lGeomWidth;

                if (GeomWidth < 0)
                {
                    F_DbgCtxExitf(ctx, "FALSE");
                    return FALSE;
                } else {
                    inst->CurrentLineAttributes.lbnd.lGeomWidth = GeomWidth;
                }
            }

            break;
        }
        case PRIM_CHAR: {
            PDCHARBUNDLE cb = (PDCHARBUNDLE)pb;

            if (flDefsMask == ALL_DEFAULTS && flAttrsMask == ALL_DEFAULTS)
            {
                inst->CurrentTextAttributes = DefaultTextAttributes;
                break;
            }
            inst->CurrentTextAttributes.cdef = cb->cdef;

            if (flAttrsMask & CBB_COLOR)
            {
                inst->CurrentTextAttributes.cbnd.lColor = (flDefsMask & CBB_COLOR) ?
                                    DefaultTextAttributes.cbnd.lColor :
                                    cb->cbnd.lColor;
            }
            if (flAttrsMask & CBB_BACK_COLOR)
            {
                inst->CurrentTextAttributes.cbnd.lBackColor = (flDefsMask & CBB_BACK_COLOR) ?
                                    DefaultTextAttributes.cbnd.lBackColor :
                                    cb->cbnd.lBackColor;
            }
            if (flAttrsMask & CBB_MIX_MODE)
            {
                USHORT MixMode = (flDefsMask & CBB_MIX_MODE) ?
                                    DefaultTextAttributes.cbnd.usMixMode :
                                    cb->cbnd.usMixMode;
                if (MixMode == 0)
                {
                    inst->CurrentTextAttributes.cbnd.usMixMode = DEFAULT_FOREGROUND_MIX;
                }
                else if (MixMode > 0 &&
                         MixMode < NUM_OF_FOREGROUND_MIXES &&
                         MixMode != (USHORT)3)
                {
                    inst->CurrentTextAttributes.cbnd.usMixMode = MixMode;
                }
                else
                {
                    F_DbgCtxExitf(ctx, "FALSE (char fg mix)");
                    return FALSE;
                }
            }
            if (flAttrsMask & CBB_BACK_MIX_MODE)
            {
                USHORT MixMode = (flDefsMask & CBB_BACK_MIX_MODE) ?
                                    DefaultTextAttributes.cbnd.usBackMixMode :
                                    cb->cbnd.usBackMixMode;
                if (MixMode == BM_DEFAULT)
                {
                    inst->CurrentTextAttributes.cbnd.usBackMixMode = DEFAULT_BACKGROUND_MIX;
                }
                else if (MixMode == BM_OR || MixMode == BM_OVERPAINT ||
                         MixMode == BM_XOR || MixMode == BM_LEAVEALONE ||
                         MixMode == BM_SRCTRANSPARENT ||
                         MixMode == BM_DESTTRANSPARENT)
                {
                    inst->CurrentTextAttributes.cbnd.usBackMixMode = MixMode;
                }
                else
                {
                    F_DbgCtxExitf(ctx, "FALSE (char bg mix)");
                    return FALSE;
                }
            }
            if (flAttrsMask & CBB_SET)
            {
                inst->CurrentTextAttributes.cbnd.usSet = (flDefsMask & CBB_SET) ?
                                    DefaultTextAttributes.cbnd.usSet :
                                    cb->cbnd.usSet;
            }
            if (flAttrsMask & CBB_MODE)
            {
                inst->CurrentTextAttributes.cbnd.usPrecision = (flDefsMask & CBB_MODE) ?
                                    DefaultTextAttributes.cbnd.usPrecision :
                                    cb->cbnd.usPrecision;
            }
            if (flAttrsMask & CBB_BOX)
            {
                inst->CurrentTextAttributes.cbnd.sizfxCell = (flDefsMask & CBB_BOX) ?
                                    DefaultTextAttributes.cbnd.sizfxCell :
                                    cb->cbnd.sizfxCell;
            }
            if (flAttrsMask & CBB_ANGLE)
            {
                inst->CurrentTextAttributes.cbnd.ptlAngle = (flDefsMask & CBB_ANGLE) ?
                                    DefaultTextAttributes.cbnd.ptlAngle :
                                    cb->cbnd.ptlAngle;
            }
            if (flAttrsMask & CBB_SHEAR)
            {
                inst->CurrentTextAttributes.cbnd.ptlShear = (flDefsMask & CBB_SHEAR) ?
                                    DefaultTextAttributes.cbnd.ptlShear :
                                    cb->cbnd.ptlShear;
            }
            if (flAttrsMask & CBB_DIRECTION)
            {
                inst->CurrentTextAttributes.cbnd.usDirection = (flDefsMask & CBB_DIRECTION) ?
                                    DefaultTextAttributes.cbnd.usDirection :
                                    cb->cbnd.usDirection;
            }
            if (flAttrsMask & CBB_TEXT_ALIGN)
            {
                inst->CurrentTextAttributes.cbnd.usTextAlign = (flDefsMask & CBB_TEXT_ALIGN) ?
                                    DefaultTextAttributes.cbnd.usTextAlign :
                                    cb->cbnd.usTextAlign;
            }
            if (flAttrsMask & CBB_EXTRA)
            {
                inst->CurrentTextAttributes.cbnd.fxExtra = (flDefsMask & CBB_EXTRA) ?
                                    DefaultTextAttributes.cbnd.fxExtra :
                                    cb->cbnd.fxExtra;
            }
            if (flAttrsMask & CBB_BREAK_EXTRA)
            {
                inst->CurrentTextAttributes.cbnd.fxBreakExtra = (flDefsMask & CBB_BREAK_EXTRA) ?
                                    DefaultTextAttributes.cbnd.fxBreakExtra :
                                    cb->cbnd.fxBreakExtra;
            }
            break;
        }
        case PRIM_MARKER: {
            PDMARKERBUNDLE mb = (PDMARKERBUNDLE)pb;

            if (flDefsMask == ALL_DEFAULTS && flAttrsMask == ALL_DEFAULTS)
            {
                inst->CurrentMarkerAttributes = DefaultMarkerAttributes;
                break;
            }
            inst->CurrentMarkerAttributes.mdef = mb->mdef;

            if (flAttrsMask & MBB_COLOR)
            {
                inst->CurrentMarkerAttributes.mbnd.lColor = (flDefsMask & MBB_COLOR) ?
                                    DefaultMarkerAttributes.mbnd.lColor :
                                    mb->mbnd.lColor;
            }
            if (flAttrsMask & MBB_BACK_COLOR)
            {
                inst->CurrentMarkerAttributes.mbnd.lBackColor = (flDefsMask & MBB_BACK_COLOR) ?
                                    DefaultMarkerAttributes.mbnd.lBackColor :
                                    mb->mbnd.lBackColor;
            }
            if (flAttrsMask & MBB_MIX_MODE)
            {
                USHORT MixMode = (flDefsMask & MBB_MIX_MODE) ?
                                    DefaultMarkerAttributes.mbnd.usMixMode :
                                    mb->mbnd.usMixMode;
                if (MixMode == 0)
                {
                    inst->CurrentMarkerAttributes.mbnd.usMixMode = DEFAULT_FOREGROUND_MIX;
                }
                else if (MixMode > 0 &&
                         MixMode < NUM_OF_FOREGROUND_MIXES &&
                         MixMode != (USHORT)3)
                {
                    inst->CurrentMarkerAttributes.mbnd.usMixMode = MixMode;
                }
                else
                {
                    F_DbgCtxExitf(ctx, "FALSE (marker fg mix)");
                    return FALSE;
                }
            }
            if (flAttrsMask & MBB_BACK_MIX_MODE)
            {
                USHORT MixMode = (flDefsMask & MBB_BACK_MIX_MODE) ?
                                    DefaultMarkerAttributes.mbnd.usBackMixMode :
                                    mb->mbnd.usBackMixMode;
                if (MixMode == BM_DEFAULT)
                {
                    inst->CurrentMarkerAttributes.mbnd.usBackMixMode = DEFAULT_BACKGROUND_MIX;
                }
                else if (MixMode == BM_OR || MixMode == BM_OVERPAINT ||
                         MixMode == BM_XOR || MixMode == BM_LEAVEALONE ||
                         MixMode == BM_SRCTRANSPARENT ||
                         MixMode == BM_DESTTRANSPARENT)
                {
                    inst->CurrentMarkerAttributes.mbnd.usBackMixMode = MixMode;
                }
                else
                {
                    F_DbgCtxExitf(ctx, "FALSE (marker bg mix)");
                    return FALSE;
                }
            }
            if (flAttrsMask & MBB_SET)
            {
                inst->CurrentMarkerAttributes.mbnd.usSet = (flDefsMask & MBB_SET) ?
                                    DefaultMarkerAttributes.mbnd.usSet :
                                    mb->mbnd.usSet;
            }
            if (flAttrsMask & MBB_SYMBOL)
            {
                 inst->CurrentMarkerAttributes.mbnd.usSymbol = (flDefsMask & MBB_SYMBOL) ?
                                    DefaultMarkerAttributes.mbnd.usSymbol :
                                    mb->mbnd.usSymbol;
            }
            if (flAttrsMask & MBB_BOX)
            {
                inst->CurrentMarkerAttributes.mbnd.sizfxCell = (flDefsMask & MBB_BOX) ?
                                    DefaultMarkerAttributes.mbnd.sizfxCell :
                                    mb->mbnd.sizfxCell;
            }
            break;
        }
        case PRIM_AREA: {
            PDAREABUNDLE ab = (PDAREABUNDLE)pb;

            if (flDefsMask == ALL_DEFAULTS && flAttrsMask == ALL_DEFAULTS)
            {
                inst->CurrentPatternAttributes = DefaultPatternAttributes;
                break;
            }

            if (flAttrsMask & ABB_COLOR)
            {
                inst->CurrentPatternAttributes.abnd.lColor = (flDefsMask & ABB_COLOR) ?
                                    DefaultPatternAttributes.abnd.lColor :
                                    ab->abnd.lColor;
            }
            if (flAttrsMask & ABB_BACK_COLOR)
            {
                inst->CurrentPatternAttributes.abnd.lBackColor = (flDefsMask & ABB_BACK_COLOR) ?
                                    DefaultPatternAttributes.abnd.lBackColor :
                                    ab->abnd.lBackColor;
            }
            if (flAttrsMask & ABB_MIX_MODE)
            {
                USHORT MixMode = (flDefsMask & ABB_MIX_MODE) ?
                                    DefaultPatternAttributes.abnd.usMixMode :
                                    ab->abnd.usMixMode;
                if (MixMode == 0)
                {
                    inst->CurrentPatternAttributes.abnd.usMixMode = DEFAULT_FOREGROUND_MIX;
                }
                else if (MixMode > 0 &&
                         MixMode < NUM_OF_FOREGROUND_MIXES &&
                         MixMode != (USHORT)3)
                {
                    inst->CurrentPatternAttributes.abnd.usMixMode = MixMode;
                }
                else
                {
                    F_DbgCtxExitf(ctx, "FALSE (area fg mix)");
                    return FALSE;
                }
            }
            if (flAttrsMask & ABB_BACK_MIX_MODE)
            {
                USHORT MixMode = (flDefsMask & ABB_BACK_MIX_MODE) ?
                                    DefaultPatternAttributes.abnd.usBackMixMode :
                                    ab->abnd.usBackMixMode;
                if (MixMode == BM_DEFAULT)
                {
                    inst->CurrentPatternAttributes.abnd.usBackMixMode = DEFAULT_BACKGROUND_MIX;
                }
                else if (MixMode == BM_OR || MixMode == BM_OVERPAINT ||
                         MixMode == BM_XOR || MixMode == BM_LEAVEALONE ||
                         MixMode == BM_SRCTRANSPARENT ||
                         MixMode == BM_DESTTRANSPARENT)
                {
                    inst->CurrentPatternAttributes.abnd.usBackMixMode = MixMode;
                }
                else
                {
                    F_DbgCtxExitf(ctx, "FALSE (area bg mix)");
                    return FALSE;
                }
            }
            if (flAttrsMask & ABB_SET)
            {
                if (flDefsMask & ABB_SET)
                {
                    inst->CurrentPatternAttributes.abnd.usSet = DefaultPatternAttributes.abnd.usSet;
                    inst->CurrentPatternAttributes.adef       = DefaultPatternAttributes.adef;
                }
                else if (inst->CurrentPatternAttributes.abnd.usSet != ab->abnd.usSet)
                {
                    inst->CurrentPatternAttributes.abnd.usSet = ab->abnd.usSet;
                    inst->CurrentPatternAttributes.adef       = ab->adef;
                }
            }
            if (flAttrsMask & ABB_SYMBOL)
            {
                inst->CurrentPatternAttributes.abnd.usSymbol = (flDefsMask & ABB_SYMBOL) ?
                                    DefaultPatternAttributes.abnd.usSymbol :
                                    ab->abnd.usSymbol;
            }
            if (flAttrsMask & ABB_REF_POINT)
            {
                inst->CurrentPatternAttributes.abnd.ptlRefPoint = (flDefsMask & ABB_REF_POINT) ?
                                    DefaultPatternAttributes.abnd.ptlRefPoint :
                                    ab->abnd.ptlRefPoint;
            }
            break;
        }
        
        case PRIM_IMAGE: {
            PDIMAGEBUNDLE ib = (PDIMAGEBUNDLE)pb;

            if (flDefsMask == ALL_DEFAULTS && flAttrsMask == ALL_DEFAULTS)
            {
                inst->CurrentImageAttributes = DefaultImageAttributes;
                break;
            }

            if (flAttrsMask & IBB_COLOR)
            {
                inst->CurrentImageAttributes.ibnd.lColor = (flDefsMask & IBB_COLOR) ?
                                    DefaultImageAttributes.ibnd.lColor :
                                    ib->ibnd.lColor;
            }
            if (flAttrsMask & IBB_BACK_COLOR)
            {
                inst->CurrentImageAttributes.ibnd.lBackColor = (flDefsMask & IBB_BACK_COLOR) ?
                                    DefaultImageAttributes.ibnd.lBackColor :
                                    ib->ibnd.lBackColor;
            }
            if (flAttrsMask & IBB_MIX_MODE)
            {
                USHORT MixMode = (flDefsMask & IBB_MIX_MODE) ?
                                    DefaultImageAttributes.ibnd.usMixMode :
                                    ib->ibnd.usMixMode;
                if (MixMode == 0)
                {
                    inst->CurrentImageAttributes.ibnd.usMixMode = DEFAULT_FOREGROUND_MIX;
                }
                else if (MixMode > 0 &&
                         MixMode < NUM_OF_FOREGROUND_MIXES &&
                         MixMode != (USHORT)3)
                {
                    inst->CurrentImageAttributes.ibnd.usMixMode = MixMode;
                }
                else
                {
                    F_DbgCtxExitf(ctx, "FALSE (image fg mix)");
                    return FALSE;
                }
            }
            if (flAttrsMask & IBB_BACK_MIX_MODE)
            {
                USHORT MixMode = (flDefsMask & IBB_BACK_MIX_MODE) ?
                                    DefaultImageAttributes.ibnd.usBackMixMode :
                                    ib->ibnd.usBackMixMode;
                if (MixMode == BM_DEFAULT)
                {
                    inst->CurrentImageAttributes.ibnd.usBackMixMode = DEFAULT_BACKGROUND_MIX;
                }
                else if (MixMode == BM_OR || MixMode == BM_OVERPAINT ||
                         MixMode == BM_XOR || MixMode == BM_LEAVEALONE ||
                         MixMode == BM_SRCTRANSPARENT ||
                         MixMode == BM_DESTTRANSPARENT)
                {
                    inst->CurrentImageAttributes.ibnd.usBackMixMode = MixMode;
                }
                else
                {
                    F_DbgCtxExitf(ctx, "FALSE (image bg mix)");
                    return FALSE;
                }
            }
            break;
        }
        default: 
        {
            F_DbgCtxExitf(ctx, "Unknown bundle");
            return FALSE;
        }
    }
    F_DbgCtxExitf(ctx, "TRUE");
    return TRUE;
}

#define GET_FORE_COLOR    0x0001L
#define GET_BACK_COLOR    0x0002L

/*!
 * @brief GreDeviceGetAttributes: return the DC's colour attributes.
 *
 * Per the DDI contract (EDDAGETB.C, EDDACONE.H) the only attributes this
 * function reports are the foreground and background colours, selected
 * by GET_FORE_COLOR and GET_BACK_COLOR. The values written are the
 * logical colours stored in the per-prim bundles; SYSCLR_* indices are
 * returned unresolved, exactly as stored. Mix modes are not reported
 * here: the engine keeps them itself.
 *
 * @param [in]  hdc        Device context handle.
 * @param [in]  lPrimType  PRIM_LINE / PRIM_CHAR / PRIM_MARKER /
 *                         PRIM_AREA / PRIM_IMAGE.
 * @param [in]  flAttrs    Mask of GET_FORE_COLOR / GET_BACK_COLOR.
 * @param [in]  pBundle    Pointer to the logical bundle (P*BUNDLE)
 *                         receiving the requested colours.
 * @param [in]  pInstance  Per-DC instance data.
 * @param [in]  fnCode     NGreDeviceGetAttributes.
 * @return TRUE on success, FALSE on error (numerically OK / ERROR_ZERO).
 * @retval TRUE   Requested colours written to pBundle.
 * @retval FALSE  Bad arguments or unknown primitive type.
 */
static ULONG __cdecl DeviceGetAttributes(ULONG hdc, ULONG lPrimType,
                                          ULONG flAttrs, ULONG pBundle,
                                          ULONG pInstance, ULONG fnCode)
{
    PGRE2SDL_INSTANCE inst = (PGRE2SDL_INSTANCE)pInstance;
    PBUNDLE pb = (PBUNDLE)pBundle;
    int ctx = F_DbgCtxEnterf(F_DBG_SEC_GRE, F_DBG_LVL_VERBOSE,
                             "[GRE2SDL] GetAttributes(fn=0x%lx, hdc=%lu, lPrimType=0x%lx, flAttrs=0x%lx)",
                             (unsigned long)fnCode, (unsigned long)hdc,
                             (unsigned long)lPrimType, (unsigned long)flAttrs);
    (void)hdc; (void)fnCode;
    if (!inst || !pb) {
        F_DbgCtxExitf(ctx, "FALSE (bad args)");
        return (ULONG)FALSE;
    }
    switch (lPrimType) {
    case PRIM_LINE: {
        PLINEBUNDLE lb = (PLINEBUNDLE)pb;
        if (flAttrs & GET_FORE_COLOR) lb->lColor     = inst->CurrentLineAttributes.lbnd.lColor;
        if (flAttrs & GET_BACK_COLOR) lb->lBackColor = inst->CurrentLineAttributes.lbnd.lBackColor;
        break;
    }
    case PRIM_CHAR: {
        PCHARBUNDLE cb = (PCHARBUNDLE)pb;
        if (flAttrs & GET_FORE_COLOR) cb->lColor     = inst->CurrentTextAttributes.cbnd.lColor;
        if (flAttrs & GET_BACK_COLOR) cb->lBackColor = inst->CurrentTextAttributes.cbnd.lBackColor;
        break;
    }
    case PRIM_MARKER: {
        PMARKERBUNDLE mb = (PMARKERBUNDLE)pb;
        if (flAttrs & GET_FORE_COLOR) mb->lColor     = inst->CurrentMarkerAttributes.mbnd.lColor;
        if (flAttrs & GET_BACK_COLOR) mb->lBackColor = inst->CurrentMarkerAttributes.mbnd.lBackColor;
        break;
    }
    case PRIM_AREA: {
        PAREABUNDLE ab = (PAREABUNDLE)pb;
        if (flAttrs & GET_FORE_COLOR) ab->lColor     = inst->CurrentPatternAttributes.abnd.lColor;
        if (flAttrs & GET_BACK_COLOR) ab->lBackColor = inst->CurrentPatternAttributes.abnd.lBackColor;
        break;
    }
    case PRIM_IMAGE: {
        PIMAGEBUNDLE ib = (PIMAGEBUNDLE)pb;
        if (flAttrs & GET_FORE_COLOR) ib->lColor     = inst->CurrentImageAttributes.ibnd.lColor;
        if (flAttrs & GET_BACK_COLOR) ib->lBackColor = inst->CurrentImageAttributes.ibnd.lBackColor;
        break;
    }
    default:
        F_DbgCtxExitf(ctx, "FALSE (unknown bundle 0x%lx)", (unsigned long)lPrimType);
        return (ULONG)FALSE;
    }
    F_DbgCtxExitf(ctx, "TRUE");
    return (ULONG)TRUE;
}

/*!
 * @brief GreDeviceSetDCOrigin: record the DC origin (screen coordinates).
 *
 * Mandatory for all drivers.  The origin is added to every device
 * coordinate before conversion to screen coordinates, per OS/2 PM Ref
 * Vol. 2 ("the presentation driver must add it to all device
 * coordinates to make them screen coordinates").
 *
 * @param [in] hdc       Device context handle.
 * @param [in] pptlDC    Pointer to the DC origin in screen coordinates.
 * @param [in] pInstance Per-DC instance data (GRE2SDL_INSTANCE *).
 * @param [in] fnCode    NGreDeviceSetDCOrigin.
 * @return GPI_OK on success, (ULONG)-1 on failure.
 * @retval GPI_OK     Origin recorded.
 * @retval (ULONG)-1  Bad arguments (NULL inst or pptlDC).
 */
static ULONG __cdecl Gre2SdlDeviceSetDCOrigin(ULONG hdc, ULONG pptlDC,
                                               ULONG pInstance, ULONG fnCode)
{
    PGRE2SDL_INSTANCE inst = (PGRE2SDL_INSTANCE)pInstance;
    PPOINTL p = (PPOINTL)pptlDC;

    int ctx = F_DbgCtxEnterf(F_DBG_SEC_GRE, F_DBG_LVL_VERBOSE,
                             "[GRE2SDL] Gre2SdlDeviceSetDCOrigin(fn=0x%lx, hdc=%lu)",
                             (unsigned long)fnCode, (unsigned long)hdc);

    (void)hdc; (void)fnCode;

    if (!inst || !p) { F_DbgCtxExitf(ctx, "-1 (bad args)"); return (ULONG)-1; }
    inst->ptlOrigin = *p;
    F_DbgCtxExitf(ctx, "GPI_OK (origin=(%ld,%ld))", (long)p->x, (long)p->y);
    return (ULONG)GPI_OK;
}

/*!
 * @brief GreNotifyClipChange: cache the new clip region in surface coords.
 *
 * Mandatory for all drivers. The incoming PM rectangle is inclusive on
 * left and bottom, exclusive on right and top, with Y increasing upwards.
 * It is converted to SDL surface coordinates on storage: x is unchanged,
 * yBottom = height - yTop and yTop = height - yBottom. Only the bounding
 * rectangle is cached; the full region (cRect rects) is not enumerated.
 *
 * On completion re-dispatches to the default (GRE-side) entry saved
 * in FillLogicalDeviceBlock, per OS/2 PM Ref Vol. 2.
 *
 * @param [in] hdc        Device context handle.
 * @param [in] prclBound  Bounding rectangle of the new clip region in
 *                        screen coordinates.
 * @param [in] cRect      Number of rectangles in the new clip region.
 * @param [in] idClipPath Current ClipPath ID (unused for display).
 * @param [in] pInstance  Per-DC instance data (GRE2SDL_INSTANCE *).
 * @param [in] fnCode     NGreNotifyClipChange.
 * @return GPI_OK on success, (ULONG)-1 on failure.
 * @retval GPI_OK     Clip region cached, GRE-side entry dispatched.
 * @retval (ULONG)-1  Bad arguments (NULL inst or prclBound).
 */
static ULONG __cdecl Gre2SdlNotifyClipChange(ULONG hdc, ULONG prclBound,
                                              ULONG cRect, ULONG idClipPath,
                                              ULONG pInstance, ULONG fnCode)
{
    PGRE2SDL_INSTANCE inst = (PGRE2SDL_INSTANCE)pInstance;
    PRECTL p = (PRECTL)prclBound;
    ULONG  rc;

    int ctx = F_DbgCtxEnterf(F_DBG_SEC_GRE, F_DBG_LVL_VERBOSE,
                             "[GRE2SDL] Gre2SdlNotifyClipChange(fn=0x%lx, hdc=%lu)",
                             (unsigned long)fnCode, (unsigned long)hdc);

    (void)hdc; (void)fnCode;

    if (!inst || !p) {
        F_DbgCtxExitf(ctx, "-1 (bad args)");
        rc = (ULONG)-1;
    } else {
        inst->rclClip.xLeft   = p->xLeft;
        inst->rclClip.xRight  = p->xRight;
        inst->rclClip.yBottom = g_cyScreen - p->yTop;
        inst->rclClip.yTop    = g_cyScreen - p->yBottom;
        inst->fClipSet = TRUE;
        F_DbgCtxExitf(ctx, "GPI_OK (clip=(%ld,%ld)-(%ld,%ld))",
                      (long)p->xLeft, (long)p->yBottom,
                      (long)p->xRight, (long)p->yTop);
        rc = (ULONG)GPI_OK;
    }

    if (g_pfnDefaultNotifyClipChange) {
        g_pfnDefaultNotifyClipChange(hdc, prclBound, cRect, idClipPath,
                                      pInstance, fnCode);
    }
    return rc;
}

/*!
 * @brief Fill g_devCaps from the actual drawable surface and from what
 *        this driver actually implements. Idempotent.
 */
static void Gre2SdlFillDevCaps(void)
{
    ULONG *c = g_devCaps;
    float  hdpi = 0.0f, vdpi = 0.0f;
    ULONG  hres = 0, vres = 0;

    if (g_bCapsValid) return;

    memset(c, 0, sizeof(g_devCaps));

    c[CAPS_FAMILY]         = (ULONG)OD_DIRECT;
    c[CAPS_IO_CAPS]        = CAPS_IO_SUPPORTS_OP;
    c[CAPS_TECHNOLOGY]     = CAPS_TECH_RASTER_DISPLAY;
    c[CAPS_DRIVER_VERSION] = 0x00000200UL;

    c[CAPS_WIDTH]  = g_pBuf ? (ULONG)g_pBuf->w : (ULONG)g_cxScreen;
    c[CAPS_HEIGHT] = g_pBuf ? (ULONG)g_pBuf->h : (ULONG)g_cyScreen;

    c[CAPS_WIDTH_IN_CHARS]  = c[CAPS_WIDTH]  / 8;
    c[CAPS_HEIGHT_IN_CHARS] = c[CAPS_HEIGHT] / 16;

    if (SDL_GetDisplayDPI(0, NULL, &hdpi, &vdpi) == 0) {
        hres = (ULONG)(hdpi * 39.3701f);
        vres = (ULONG)(vdpi * 39.3701f);
    }
    c[CAPS_HORIZONTAL_RESOLUTION] = hres;
    c[CAPS_VERTICAL_RESOLUTION]   = vres;

    c[CAPS_CHAR_WIDTH]        = 8;
    c[CAPS_CHAR_HEIGHT]       = 16;
    c[CAPS_SMALL_CHAR_WIDTH]  = 0;
    c[CAPS_SMALL_CHAR_HEIGHT] = 0;

    c[CAPS_COLORS]              = 1UL << 24;
    c[CAPS_COLOR_PLANES]        = 1;
    c[CAPS_COLOR_BITCOUNT]      = g_pBuf
                                  ? (ULONG)g_pBuf->format->BitsPerPixel
                                  : 32UL;
    c[CAPS_COLOR_TABLE_SUPPORT] = 0;
    c[CAPS_MOUSE_BUTTONS]       = 0;

    c[CAPS_FOREGROUND_MIX_SUPPORT] =
        CAPS_FM_OR | CAPS_FM_OVERPAINT | CAPS_FM_XOR |
        CAPS_FM_LEAVEALONE | CAPS_FM_AND;
    c[CAPS_BACKGROUND_MIX_SUPPORT] =
        CAPS_BM_OVERPAINT | CAPS_BM_LEAVEALONE;

    c[CAPS_VIO_LOADABLE_FONTS]    = 0;
    c[CAPS_WINDOW_BYTE_ALIGNMENT] = CAPS_BYTE_ALIGN_NOT_REQUIRED;
    c[CAPS_BITMAP_FORMATS]        = 0;
    c[CAPS_RASTER_CAPS]           = CAPS_RASTER_SET_PEL;

    c[CAPS_MARKER_HEIGHT] = 1;
    c[CAPS_MARKER_WIDTH]  = 1;
    c[CAPS_DEVICE_FONTS]  = 0;

    /* DR/2: lines, markers, boxes, chars, arcs, fillets. No FullArc / Image. */
    c[CAPS_GRAPHICS_SUBSET]        = 2;
    c[CAPS_GRAPHICS_VERSION]       = 1;
    c[CAPS_GRAPHICS_VECTOR_SUBSET] = 2;

    c[CAPS_DEVICE_WINDOWING]    = CAPS_DEV_WINDOWING_SUPPORT;
    c[CAPS_ADDITIONAL_GRAPHICS] = 0;

    c[CAPS_PHYS_COLORS]           = c[CAPS_COLORS];
    c[CAPS_COLOR_INDEX]           = 0;
    c[CAPS_GRAPHICS_CHAR_WIDTH]   = 0;
    c[CAPS_GRAPHICS_CHAR_HEIGHT]  = 0;
    c[CAPS_HORIZONTAL_FONT_RES]   = 0;
    c[CAPS_VERTICAL_FONT_RES]     = 0;
    c[CAPS_DEVICE_FONT_SIM]       = 0;
    c[CAPS_LINEWIDTH_THICK]       = 1;
    c[CAPS_DEVICE_POLYSET_POINTS] = 0;

    g_bCapsValid = TRUE;
}

static ULONG __cdecl Gre2SdlQueryDeviceCaps(ULONG hdc, ULONG lIndex,
                                             ULONG paOutData, ULONG cOutData,
                                             ULONG pInstance, ULONG fnCode)
{
    PLONG out = (PLONG)paOutData;
    ULONG i;

    int ctx = F_DbgCtxEnterf(F_DBG_SEC_GRE, F_DBG_LVL_VERBOSE,
                             "[GRE2SDL] Gre2SdlQueryDeviceCaps(fn=0x%lx, hdc=%lu, lIndex=%lu, cOutData=%lu)",
                             (unsigned long)fnCode, (unsigned long)hdc,
                             (unsigned long)lIndex, (unsigned long)cOutData);

    (void)hdc; (void)pInstance; (void)fnCode;

    if (!out) {
        F_DbgCtxExitf(ctx, "FALSE (null out)");
        return FALSE;
    }
    if ((LONG)lIndex < 0 ||
        lIndex + cOutData > (ULONG)(CAPS_DEVICE_POLYSET_POINTS + 1)) {
        F_DbgCtxExitf(ctx, "FALSE (lIndex=%lu cOutData=%lu out of range)",
                      (unsigned long)lIndex, (unsigned long)cOutData);
        return FALSE;
    }

    Gre2SdlFillDevCaps();

    for (i = 0; i < cOutData; i++)
        out[i] = (LONG)g_devCaps[lIndex + i];

    F_DbgCtxExitf(ctx, "TRUE");
    return TRUE;
}

/*!
 * @brief GreSetPel: write one pel in the current foreground colour.
 *        Honours the current foreground mix (via CanvasPixel).
 */
static ULONG __cdecl Gre2SdlSetPel(ULONG hdc, ULONG pptl,
                                    ULONG pInstance, ULONG fnCode)
{
    PGRE2SDL_INSTANCE inst = (PGRE2SDL_INSTANCE)pInstance;
    PPOINTL p = (PPOINTL)pptl;
    Uint8 r, g, b;

    int ctx = F_DbgCtxEnterf(F_DBG_SEC_GRE, F_DBG_LVL_VERBOSE,
                             "[GRE2SDL] Gre2SdlSetPel(fn=0x%lx, hdc=%lu)",
                             (unsigned long)fnCode, (unsigned long)hdc);

    (void)hdc; (void)fnCode;

    if (!inst || !p) { F_DbgCtxExitf(ctx, "-1 (bad args)"); return (ULONG)-1; }

    Os2ColorToRgb(inst->CurrentLineAttributes.lbnd.lColor, &r, &g, &b);

    DosRequestMutexSem(g_hmtxDraw, SEM_INDEFINITE_WAIT);
    CanvasPixel(p->x, p->y, r, g, b, inst,
                inst->CurrentLineAttributes.lbnd.usMixMode);
    DosReleaseMutexSem(g_hmtxDraw);

    F_DbgCtxExitf(ctx, "0");
    return 0;
}

/*!
 * @brief GreGetPel: read one pel, return it as 0x00BBGGRR. Returns
 *        (ULONG)-1 if the point is outside the drawable surface.
 */
static ULONG __cdecl Gre2SdlGetPel(ULONG hdc, ULONG pptl,
                                    ULONG pInstance, ULONG fnCode)
{
    PGRE2SDL_INSTANCE inst = (PGRE2SDL_INSTANCE)pInstance;
    PPOINTL p = (PPOINTL)pptl;
    LONG    sx, sy;
    Uint32 *row;
    Uint32  px;
    Uint8   r, g, b;
    LONG    lColor;

    int ctx = F_DbgCtxEnterf(F_DBG_SEC_GRE, F_DBG_LVL_VERBOSE,
                             "[GRE2SDL] Gre2SdlGetPel(fn=0x%lx, hdc=%lu)",
                             (unsigned long)fnCode, (unsigned long)hdc);

    (void)hdc; (void)fnCode;

    if (!inst || !p || !g_pBuf) {
        F_DbgCtxExitf(ctx, "-1 (bad args)");
        return (ULONG)-1;
    }

    sx = p->x + inst->ptlOrigin.x;
    sy = (g_cyScreen - 1) - (inst->ptlOrigin.y + p->y);

    if (sx < 0 || sx >= g_pBuf->w || sy < 0 || sy >= g_pBuf->h) {
        F_DbgCtxExitf(ctx, "-1 (out of bounds)");
        return (ULONG)-1;
    }

    DosRequestMutexSem(g_hmtxDraw, SEM_INDEFINITE_WAIT);
    row = (Uint32 *)((Uint8 *)g_pBuf->pixels + (size_t)sy * g_pBuf->pitch);
    px  = row[sx];
    DosReleaseMutexSem(g_hmtxDraw);

    SDL_GetRGB(px, g_pBuf->format, &r, &g, &b);
    lColor = ((LONG)r) | ((LONG)g << 8) | ((LONG)b << 16);

    F_DbgCtxExitf(ctx, "0x%06lx", (unsigned long)lColor);
    return (ULONG)lColor;
}

#undef F_DbgCtxEnterf
#undef F_DbgCtxExitf
