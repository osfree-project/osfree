
#define DBG_TAG "PMMERGE"
#define DBG_SECTION F_DBG_SEC_PMMERGE

extern "C" ULONG SendWinAsync(ULONG fnCode, ULONG data, const void *args, ULONG cbArgs);
extern "C" ULONG SendWinAsyncData(ULONG fnCode, ULONG data,
                               void *args, ULONG cbArgs);

/*!
 * @brief Return the client-side proxy procedure of a built-in PM class.
 * @param [in] atom  Class atom (integer atoms only).
 * @return Proxy procedure, or NULL for a non-built-in class.
 */
extern "C" PFNWP Fc_QueryClassProxy(ATOM atom);
