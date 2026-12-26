/*!
 * @file init.cpp
 * @brief PMMERGE.DLL initialisation and termination support.
 *
 * Resolves optional DOSCALLS entry points used for diagnostic
 * logging of the client library.
 */

/*  PMMERGE.DLL init/term: 
 *  (Load the communication backend)
 */

// libc includes
#include <string.h>
#include <stdio.h>

// OS/2 includes
#define  INCL_BASE
#include <F_platform.h>

//#include "Fc_config.hpp"

//class F_ClientConfig FPM_config;

/*!
 * @def LOG_ORD
 * @brief DOSCALLS ordinal number of the DosLogWrite entry point.
 */
#define LOG_ORD 1112

/*!
 * @typedef logwrt_t
 * @brief Prototype of the DosLogWrite DOSCALLS entry point.
 * @param [in] s  NUL-terminated message string.
 * @return OS/2 APIRET status code.
 */
typedef APIRET APIENTRY (*logwrt_t)(PSZ s);

/*! @brief Resolved DosLogWrite address; NULL until log_init succeeds. */
logwrt_t DosLogWrite = 0;

/*!
 * @brief Resolve the optional DosLogWrite entry point from DOSCALLS.
 *
 * Looks up DOSCALLS ordinal LOG_ORD and stores the address in
 * DosLogWrite. Returns silently when the module or the ordinal is
 * unavailable.
 */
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
