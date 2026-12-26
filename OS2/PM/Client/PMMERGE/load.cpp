/*!
 * @file load.cpp
 * @brief Client-side dynamic loading helpers (PMMERGE).
 *
 * Implements WinLoadLibrary and WinLoadProcedure on top of the
 * OS/2 module manager (DosLoadModule / DosQueryProcAddr).
 */

#define INCL_DOSERRORS
#define INCL_DOSMODULEMGR
#define INCL_WINLOAD
#include <F_platform.h>

extern "C"
{

/*!
 * @brief Load a dynamic link library.
 * @param [in] hab        Anchor block handle.
 * @param [in] pszLibName Module file name.
 * @return Module handle cast to HLIB.
 * @retval !NULL  Module loaded successfully.
 * @retval NULLHANDLE  DosLoadModule failed.
 */
HLIB APIENTRY Win32LoadLibrary(HAB hab, PCSZ pszLibName)
{
  APIRET rc;
  HMODULE hmod;

  rc=DosLoadModule(NULL, 0, pszLibName, &hmod);

  if (rc!=NO_ERROR) hmod=NULLHANDLE;

  return (HLIB)hmod;
};

/*!
 * @brief Query the address of a procedure in a loaded module.
 * @param [in] a  Anchor block handle.
 * @param [in] b  Module handle (HLIB).
 * @param [in] c  Procedure name.
 * @return Procedure address cast to PFNWP.
 * @retval !NULL  Address resolved.
 * @retval NULL   DosQueryProcAddr failed.
 */
PFNWP APIENTRY Win32LoadProcedure(HAB a, HLIB b, PCSZ c)
{
  APIRET rc;
  PFN ModuleAddr;

  rc = DosQueryProcAddr(b,         /* Handle to module           */
                        0,                   /* No ProcName specified      */
                        c,                 /* ProcName (not specified)   */
                        &ModuleAddr);         /* Address returned */

  if (rc!=NO_ERROR) return (PFNWP)NULL;
  return (PFNWP)ModuleAddr;
};

BOOL  APIENTRY Win32DeleteLibrary(HAB a, HLIB hlib)
{
  APIRET rc;

  rc=DosFreeModule(hlib);

  if (rc==NO_ERROR) return TRUE;
  return FALSE;
};

BOOL  APIENTRY Win32DeleteProcedure(HAB a, PFNWP b)
{
  return TRUE;
};

}