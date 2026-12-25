
#define DBG_TAG "PMMERGE"
#define DBG_SECTION F_DBG_SEC_PMMERGE

extern "C" ULONG SendWinAsync(ULONG fnCode, ULONG data, const void *args, ULONG cbArgs);
extern "C" ULONG SendWinAsyncData(ULONG fnCode, ULONG data,
                               void *args, ULONG cbArgs);
