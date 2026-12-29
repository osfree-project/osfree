#define INCL_BASE
#define INCL_DDIDEFS
#define INCL_WINPOINTERS
#define INCL_AVIOP
#define INCL_GPIREGIONS
#define INCL_GPITRANSFORMS
#include "F_platform.h"

#include "Fs_config.hpp"

// PPATH not defined. But seems to be PRECTL
#define PPATH PRECTL
// PPIPELINEINFO not defined. Info not found.
#define PPIPELINEINFO PVOID

#define INCL_GREALL
#define INCL_GRE_HFONT
#define INCL_GRE_PATHS
#define INCL_DDIPATHS
#define INCL_DDIMISC
#define INCL_DDIBUNDLES
#include "pmddi.h"

#include "F_debug.h"

#include "Fs_dc.hpp"

/*! @brief DC registry owned by GRE; keyed by HDC. */
extern Fs_DcList              g_greDcs;

/*! @brief OS2_PM_DRV_ENABLE entry point; NULL until loaded. */
extern PFN_OS2_PM_DRV_ENABLE  g_pfnEnable;

/*! @brief TRUE after the driver has been loaded and FillLogicalDeviceBlock
 *         has succeeded. */
extern BOOL                   g_bDriverLoaded;

/*! @brief Handle of GRE2SDL.DLL; 0 until loaded.  Never freed: the
 *         dispatch table points into the driver's code. */
extern HMODULE                g_hmodGre2Sdl;

/*! @def GRE_DISPATCH_SIZE
 *  @brief Number of slots in internal dispatch table.
 */
#define GRE_DISPATCH_SIZE 256

#include "gre_debug.hpp"

extern DISPATCHER      g_tblDriver;
extern PFN             g_tblDriverBefore[MAXTABLEENTRIES];

int    MandatoryCount(void);
int    MandatoryDisplayCount(void);
ULONG  MandatorySlot(int index);
ULONG  MandatoryDisplaySlot(int index);
int    HookedCount(void);

// Temporary disable debug
#define F_DbgCtxEnterf(x, ...) 0
#define F_DbgCtxExitf(x, ...) {}
