/*  PMMERGE.DLL init/term: 
 *  (Load the communication backend)
 */

// libc includes
#include <string.h>
#include <stdio.h>

// FreePM includes
//#include "FreePM.hpp"
//#include "FreePM_err.hpp"
#include "Fc_config.hpp"
//#include "F_def.hpp"

// OS/2 includes
#define  INCL_DOSMISC
#define  INCL_DOSMODULEMGR
#include <os2.h>


class F_ClientConfig FPM_config;

// DosLogWrite ordinal
#define LOG_ORD 1112

typedef APIRET APIENTRY (*logwrt_t)(PSZ s);

logwrt_t DosLogWrite = 0;

void log_init(void)
{
  long __syscall (*pfn)(void);
  APIRET  rc;
  HMODULE handle;

  /* now check if DosLogWrite is available */
  rc = DosQueryModuleHandle("DOSCALLS", &handle);

  if (rc) return;

  rc = DosQueryProcAddr(handle, LOG_ORD, 0, (PFN *)&pfn);

  if (rc != 182) // ERROR_INVALID_ORDINAL
    DosLogWrite = (logwrt_t)pfn;
}


/* ======================================================================== */
/*  Platform entry points                                                   */
/* ======================================================================== */

#if defined(__OS2__) || defined(__OS2V2__)

/*! @brief OS/2 DLL entry point. On load (flag == 0), initialise the
    debug subsystem.

    @param [in] hModule  DLL module handle (unused).
    @param [in] flag     0 = load, non-zero = unload.
    @return 1 on success.
    @retval 1  Always. */
unsigned long _System _DLL_InitTerm(unsigned long hModule, unsigned long flag)
{
    (void)hModule;
    if (flag == 0) {
      // init osFree DosLogWrite output
      log_init();
    }
    return 1;
}

#else /* Win32 */

/*! @brief Win32 DLL entry point. On process attach, initialise the
    debug subsystem.

    @param [in] hinstDLL    DLL instance handle (unused).
    @param [in] fdwReason   Reason for calling.
    @param [in] lpReserved  Reserved (unused).
    @return TRUE on success.
    @retval TRUE  Always. */
BOOL WINAPI DllMain(HINSTANCE hinstDLL, DWORD fdwReason, LPVOID lpReserved)
{
    (void)hinstDLL; (void)lpReserved;
    if (fdwReason == DLL_PROCESS_ATTACH) {
      // init osFree DosLogWrite output
      log_init();
    }
    return TRUE;
}

#endif
