/*!
 * @file common.cpp
 * @brief Client-side transport helpers for the PMMERGE wire protocol.
 *
 * Implements the asynchronous command/response helpers used by the
 * Win* client proxies: SendWinAsync for commands whose reply payload
 * is not needed by the caller, and SendWinAsyncData for commands whose
 * reply payload must be copied back into the caller's argument block.
 */

#define INCL_PM
#define INCL_WINWINDOWMGR
#define INCL_WINMESSAGEMGR
#define INCL_DOSPROCESS
#include "F_platform.h"
#include "F_cmd.h"
#include "F_pmtype.h"
#include "F_debug.h"
#include "pmclient.h"
#include <string.h>

#include "pmmerge.hpp"

/* ---- Window lifecycle proxies (PMMERGE) ---- */

/*! @brief 16-byte wire response header. */
struct FPM_RESP_HEADER {
    ULONG ulStatus;
    ULONG ulResult;
    ULONG cbPayload;
    ULONG ulLastError;
};

/*!
 * @brief Send one async WIN command with payload and return the server result.
 *
 * Posts the command, the argument size and the argument payload to the
 * session, then waits for the 16-byte response header. Any reply payload
 * is discarded; use SendWinAsyncData when the caller must receive it.
 *
 * @param [in] fnCode  NWin* opcode, async form without NWIN_SYNC_FLAG.
 * @param [in] data    Primary handle passed to Fc_SesPostCommand.
 * @param [in] args    Input payload; may be NULL when cbArgs is 0.
 * @param [in] cbArgs  Size of @p args in bytes.
 * @return Server ulResult on success.
 * @retval 0   Transport error, non-zero ulStatus, or short response.
 * @retval >0  Server ulResult: BOOL, handle, or MRESULT.
 */
ULONG SendWinAsync(ULONG fnCode, ULONG data, const void *args, ULONG cbArgs)
{
    struct FPM_RESP_HEADER resp;
    LONG  received = 0;
    ULONG cb = cbArgs;

    if (Fc_SesPostCommand(F_CMD_WIN(fnCode), data) != 0) return 0;
    if (Fc_SesPostData(&cb, sizeof(cb)) != 0) return 0;
    if (cb > 0 && args && Fc_SesPostData((PVOID)args, cb) != 0) return 0;

    if (Fc_SesGetData(&resp, &received, sizeof(resp)) != 0) return 0;
    if (received < (LONG)sizeof(resp)) return 0;
    if (resp.ulStatus != 0) return 0;
    return resp.ulResult;
}

/*!
 * @brief Send one async WIN command; copy the reply payload back
 *        into `args` in place.
 *
 * The counterpart of SendWinAsync for commands whose server-side
 * reply includes an updated copy of the input argument structure
 * (currently NWinGetMsg, whose out QMSG is written back into
 * WinGetMsg_Args.qmsg). Uses cbArgs on the way out and
 * FPM_RESP_HEADER.cbPayload on the way back, matching HandleWinCall's
 * "in-place payload" contract.
 *
 * @param [in]     fnCode  NWin* opcode (async, no NWIN_SYNC_FLAG).
 * @param [in]     data    Primary handle for Fc_SesPostCommand.
 * @param [in,out] args    Input payload; receives the reply payload
 *                         when cbPayload > 0.
 * @param [in]     cbArgs  Size of `args` in bytes.
 * @return Server ulResult; 0 on transport error or cbPayload too large.
 * @retval 0  Transport error, status != 0, or reply larger than cbArgs.
 * @retval >0 Server ulResult (BOOL, handle, or MRESULT).
 */
ULONG SendWinAsyncData(ULONG fnCode, ULONG data,
                               void *args, ULONG cbArgs)
{
    struct FPM_RESP_HEADER resp;
    LONG  received = 0;
    LONG  len      = 0;
    ULONG cb       = cbArgs;

    if (Fc_SesPostCommand(F_CMD_WIN(fnCode), data) != 0) return 0;
    if (Fc_SesPostData(&cb, sizeof(cb)) != 0) return 0;
    if (cb > 0 && args && Fc_SesPostData(args, cb) != 0) return 0;

    if (Fc_SesGetData(&resp, &received, sizeof(resp)) != 0) return 0;
    if (received < (LONG)sizeof(resp)) return 0;
    if (resp.ulStatus != 0) return 0;

    if (resp.cbPayload > 0) {
        if (!args || resp.cbPayload > cbArgs) return 0;
        if (Fc_SesGetData(args, &len, (LONG)resp.cbPayload) != 0) return 0;
    }
    return resp.ulResult;
}
