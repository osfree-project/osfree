
#define DBG_TAG "PMMERGE"
#define DBG_SECTION F_DBG_SEC_PMMERGE

extern "C" ULONG SendWinAsync(ULONG fnCode, ULONG data, const void *args, ULONG cbArgs);
extern "C" ULONG SendWinAsyncData(ULONG fnCode, ULONG data,
                               void *args, ULONG cbArgs);

/*!
 * @brief Cross-domain hook into the window-manager local procedure table.
 * Defined in windowmgr.cpp; declared here at the single call site to
 * avoid polluting the shared pmmerge.hpp with domain internals.
 * @param [in] hwnd  Window handle.
 * @return Effective client-side procedure, or NULL if the window is
 * not tracked locally (foreign process or server-created).
 */
extern "C" PFNWP Fc_WndQueryProc(HWND hwnd);
