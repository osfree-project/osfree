/*!
 * @file messagemgr.cpp
 * @brief Client-side message manager proxies (PMMERGE).
 */
#define INCL_BASE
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

extern "C" {

FS_PMSTORE g_PmStore;

HMQ APIENTRY Win32CreateMsgQueue(HAB hab, LONG cmsg)
{
    (void)cmsg;  /* PM v3+: lQueuesize is ignored */
    return (HMQ)Fc_SesSendCommand(F_CMD_WIN(NWinCreateMsgQueue), (ULONG)hab);
}


BOOL APIENTRY Win32DestroyMsgQueue(HMQ hmq)
{
    return (BOOL)Fc_SesSendCommand(F_CMD_WIN(NWinDestroyMsgQueue), (ULONG)hmq);
}


/*!
 * @brief Retrieve the next message from the calling thread's queue.
 */
BOOL APIENTRY Win32GetMsg(HAB hab, PQMSG pqmsg, HWND hwndFilter,
                        ULONG msgFirst, ULONG msgLast)
{
    WinGetMsg_Args a;
    ULONG rc;

    F_DbgEnterContext("hab=%lu filter=%lu first=0x%lx last=0x%lx",
                      (unsigned long)hab, (unsigned long)hwndFilter,
                      (unsigned long)msgFirst, (unsigned long)msgLast);

    if (!pqmsg) {
        F_DbgExitContext("FALSE (pqmsg NULL)");
        return FALSE;
    }

    a.iHab       = (ULONG)hab;
    a.hwndFilter = hwndFilter;
    a.msgFirst   = msgFirst;
    a.msgLast    = msgLast;
    a.qmsg.hwnd       = NULLHANDLE;
    a.qmsg.msg        = 0;
    a.qmsg.mp1        = 0;
    a.qmsg.mp2        = 0;
    a.qmsg.time       = 0;
    a.qmsg.ptl.x      = 0;
    a.qmsg.ptl.y      = 0;

    rc = SendWinAsyncData(NWinGetMsg, 0, &a, sizeof(a));

    /* PM fills the QMSG even when returning FALSE for WM_QUIT.
     * The server returns rc=0 for WM_QUIT, but still writes the
     * QMSG into the reply payload. */
    if (pqmsg) *pqmsg = a.qmsg;

    if (rc != 1) {
        F_DbgExitContext("FALSE (rc=0x%lx)", (unsigned long)rc);
        return FALSE;
    }

    F_DbgExitContext("TRUE (hwnd=%lu, msg=0x%lx)",
                     (unsigned long)a.qmsg.hwnd,
                     (unsigned long)a.qmsg.msg);
    return TRUE;
}

/*!
@brief Dispatch a message to its target window's procedure.
Resolution order:
1. Client-local effective procedure (user class or built-in proxy),
   called directly, no server round-trip.
2. Server fallback via NWinDispatchMsg for windows not tracked
   locally (created by another process, or before the local table
   existed).
@param [in] hab   Anchor block handle.
@param [in] pqmsg Message to dispatch.
@return MRESULT from the window procedure.
*/
MRESULT APIENTRY Win32DispatchMsg(HAB hab, PQMSG pqmsg)
{
    WinDispatchMsg_Args a;
    ULONG               rc;
    PFNWP               pfn;
    MRESULT             mres;

    F_DbgEnterContext("hab=%lu hwnd=%lu msg=0x%lx",
                      (unsigned long)hab,
                      pqmsg ? (unsigned long)pqmsg->hwnd : 0,
                      pqmsg ? (unsigned long)pqmsg->msg : 0);

    if (!pqmsg) {
        F_DbgExitContext("0 (pqmsg NULL)");
        return 0;
    }

    /* 1. Local dispatch: user-class procedure or built-in proxy. */
    pfn = Fc_WndQueryProc(pqmsg->hwnd);
    if (pfn != NULL) {
        mres = pfn(pqmsg->hwnd, pqmsg->msg, pqmsg->mp1, pqmsg->mp2);
        F_DbgExitContext("0x%lx (local, hwnd=%lu, msg=0x%lx)",
                         (unsigned long)mres,
                         (unsigned long)pqmsg->hwnd,
                         (unsigned long)pqmsg->msg);
        return mres;
    }

    /* 2. Server fallback. */
    a.iHab = (ULONG)hab;
    a.qmsg = *pqmsg;
    rc = SendWinAsync(NWinDispatchMsg, 0, &a, sizeof(a));
    F_DbgExitContext("0x%lx (server, hwnd=%lu, msg=0x%lx)",
                     (unsigned long)rc,
                     (unsigned long)pqmsg->hwnd,
                     (unsigned long)pqmsg->msg);
    return (MRESULT)rc;
}

/*!
@brief Send a message synchronously, marshalling pointer parameters.
*/

MRESULT APIENTRY Win32SendMsg(HWND hwnd, ULONG msg, MPARAM mp1, MPARAM mp2)
{
    PFNWP pfn;

    F_DbgEnterContext("hwnd=%d", hwnd);

    /* Local dispatch: if the window has a client-side procedure
     * (user class or built-in proxy), call it directly without a
     * server round-trip. This matches PM semantics where SendMsg
     * to a same-process window invokes the window procedure
     * synchronously in the caller's context. */
    pfn = Fc_WndQueryProc(hwnd);
    if (pfn != NULL) {
        MRESULT mres = pfn(hwnd, msg, mp1, mp2);
        F_DbgExitContext("0x%lx (local send, hwnd=%lu, msg=0x%lx)",
                         (unsigned long)mres,
                         (unsigned long)hwnd,
                         (unsigned long)msg);
        return mres;
    }

    /* Server fallback: marshal and send over the wire. */
    F_PmTypeInit();
    const FS_MSGDESC *pDesc = F_PmTypeFindMsg(msg);
    
    BYTE blob1[F_PM_MAX_MARSHAL];
    BYTE blob2[F_PM_MAX_MARSHAL];
    ULONG cbBlob1 = 0, cbBlob2 = 0;
    MPARAM wireMp1 = mp1;
    MPARAM wireMp2 = mp2;

    if (pDesc && F_PmTypeIsPointer(pDesc->dt1) && mp1 != 0) {
        if (pDesc->dir1 == RUM_IN || pDesc->dir1 == RUM_INOUT) {
            cbBlob1 = F_PmPackParam(pDesc->dt1, (PVOID)mp1,
                                    blob1, sizeof(blob1));
            if (cbBlob1 == 0) {
                F_DbgExitContext("0 (pack mp1 failed)");
                return 0;
            }
        }
        wireMp1 = 0;
    }
    if (pDesc && F_PmTypeIsPointer(pDesc->dt2) && mp2 != 0) {
        if (pDesc->dir2 == RUM_IN || pDesc->dir2 == RUM_INOUT) {
            cbBlob2 = F_PmPackParam(pDesc->dt2, (PVOID)mp2,
                                    blob2, sizeof(blob2));
            if (cbBlob2 == 0) {
                F_DbgExitContext("0 (pack mp2 failed)");
                return 0;
            }
        }
        wireMp2 = 0;
    }


    /* Build wire buffer: [WinSendMsg_Args][cbBlob1][blob1][cbBlob2][blob2] */
    ULONG outReserve = 0;
    if (pDesc) {
        if (F_PmTypeIsPointer(pDesc->dt1) && mp1 != 0 &&
            (pDesc->dir1 == RUM_INOUT || pDesc->dir1 == RUM_OUT))
            outReserve += F_PM_MAX_MARSHAL;
        if (F_PmTypeIsPointer(pDesc->dt2) && mp2 != 0 &&
            (pDesc->dir2 == RUM_INOUT || pDesc->dir2 == RUM_OUT))
            outReserve += F_PM_MAX_MARSHAL;
    }
    ULONG cbTotal = sizeof(WinSendMsg_Args)
                  + sizeof(ULONG) + cbBlob1
                  + sizeof(ULONG) + cbBlob2
                  + outReserve;
    BYTE buf[sizeof(WinSendMsg_Args) + sizeof(ULONG) * 2 + F_PM_MAX_MARSHAL * 2];
    if (cbTotal > sizeof(buf)) {
        F_DbgExitContext("0 (payload too large)");
        return 0;
    }

    WinSendMsg_Args *a = (WinSendMsg_Args *)buf;
    a->hwnd = hwnd;
    a->msg  = msg;
    a->mp1  = wireMp1;
    a->mp2  = wireMp2;

    ULONG off = sizeof(WinSendMsg_Args);
    *(ULONG *)(buf + off) = cbBlob1; off += sizeof(ULONG);
    if (cbBlob1 > 0) { memcpy(buf + off, blob1, cbBlob1); off += cbBlob1; }
    *(ULONG *)(buf + off) = cbBlob2; off += sizeof(ULONG);
    if (cbBlob2 > 0) { memcpy(buf + off, blob2, cbBlob2); off += cbBlob2; }

    /* Send and receive reply. SendWinAsyncData copies the server's
       reply payload back into buf. */
    ULONG rc = SendWinAsyncData(NWinSendMsg, (ULONG)hwnd, buf, cbTotal);

    /* Unpack INOUT/OUT parameters back into the caller's buffers. */
    if (pDesc && rc != 0) {
        off = sizeof(WinSendMsg_Args);
        ULONG rCbBlob1 = *(ULONG *)(buf + off); off += sizeof(ULONG);
        PBYTE pReply1 = buf + off; off += rCbBlob1;
        ULONG rCbBlob2 = *(ULONG *)(buf + off); off += sizeof(ULONG);
        PBYTE pReply2 = buf + off;

        if ((pDesc->dir1 == RUM_INOUT || pDesc->dir1 == RUM_OUT) &&
            mp1 != 0 && rCbBlob1 > 0) {
            F_PmUnpackReplyParam(pDesc->dt1, pReply1, rCbBlob1, (PVOID)(mp1));
        }
        if ((pDesc->dir2 == RUM_INOUT || pDesc->dir2 == RUM_OUT) &&
            mp2 != 0 && rCbBlob2 > 0) {
            F_PmUnpackReplyParam(pDesc->dt2, pReply2, rCbBlob2, (PVOID)(mp2));
        }
    }

    F_DbgExitContext("0x%lx", (unsigned long)rc);
    return (MRESULT)rc;
}

/*!
 * @brief Peek at a message in the calling thread's queue.
 *
 * @param [in]  hab        Anchor block handle.
 * @param [out] pqmsg      Pointer to QMSG structure to receive the message.
 * @param [in]  hwndFilter Window handle filter (NULLHANDLE for all).
 * @param [in]  msgFirst   First message ID filter.
 * @param [in]  msgLast    Last message ID filter.
 * @param [in]  fl         PM_REMOVE or PM_NOREMOVE.
 * @return TRUE if a message was found, FALSE otherwise.
 */
BOOL APIENTRY Win32PeekMsg(HAB hab, PQMSG pqmsg, HWND hwndFilter,
                         ULONG msgFirst, ULONG msgLast, ULONG fl)
{
    WinPeekMsg_Args a;
    ULONG rc;

    F_DbgEnterContext("hab=%lu filter=%lu first=0x%lx last=0x%lx fl=0x%lx",
                      (unsigned long)hab, (unsigned long)hwndFilter,
                      (unsigned long)msgFirst, (unsigned long)msgLast,
                      (unsigned long)fl);

    if (!pqmsg) {
        F_DbgExitContext("FALSE (pqmsg NULL)");
        return FALSE;
    }

    a.iHab       = (ULONG)hab;
    a.hwndFilter = hwndFilter;
    a.msgFirst   = msgFirst;
    a.msgLast    = msgLast;
    a.fl         = fl;
    a.qmsg.hwnd  = NULLHANDLE;
    a.qmsg.msg   = 0;
    a.qmsg.mp1   = 0;
    a.qmsg.mp2   = 0;
    a.qmsg.time  = 0;
    a.qmsg.ptl.x = 0;
    a.qmsg.ptl.y = 0;

    rc = SendWinAsyncData(NWinPeekMsg, 0, &a, sizeof(a));
    if (rc != 1) {
        F_DbgExitContext("FALSE (rc=0x%lx)", (unsigned long)rc);
        return FALSE;
    }

    *pqmsg = a.qmsg;
    F_DbgExitContext("TRUE (hwnd=%lu, msg=0x%lx)",
                     (unsigned long)a.qmsg.hwnd,
                     (unsigned long)a.qmsg.msg);
    return TRUE;
}

/*!
 * @brief Post a message to a window's message queue.
 */
BOOL APIENTRY Win32PostMsg(HWND hwnd, ULONG msg, MPARAM mp1, MPARAM mp2)
{
    WinPostMsg_Args a;
    ULONG rc;

    a.hwnd = hwnd;
    a.msg  = msg;
    a.mp1  = mp1;
    a.mp2  = mp2;

    rc = SendWinAsync(NWinPostMsg, (ULONG)hwnd, &a, sizeof(a));
    return (rc == 1) ? TRUE : FALSE;
}

/*!
@brief Register a user message and its parameter types.
*/
BOOL APIENTRY Win32RegisterUserMsg(HAB hab, ULONG msgid,
                                 LONG datatype1, LONG dir1,
                                 LONG datatype2, LONG dir2,
                                 LONG datatyper)
{
    WinRegisterUserMsg_Args a;
    ULONG rc;
    F_DbgEnterContext("hab=%lu msgid=0x%lx",
                      (unsigned long)hab, (unsigned long)msgid);
    a.iHab       = (ULONG)hab;
    a.ulMsgId    = msgid;
    a.lDatatype1 = datatype1;
    a.lDir1      = dir1;
    a.lDatatype2 = datatype2;
    a.lDir2      = dir2;
    a.lDatatypeR = datatyper;
    rc = SendWinAsync(NWinRegisterUserMsg, (ULONG)hab, &a, sizeof(a));
    F_DbgExitContext("%s", rc == 1 ? "TRUE" : "FALSE");
    return (rc == 1) ? TRUE : FALSE;
}

/*!
@brief Register a user datatype layout.
*/
BOOL APIENTRY Win32RegisterUserDatatype(HAB hab, LONG datatype,
                                      LONG count, PLONG types)
{
    BYTE  buf[1024];
    WinRegisterUserDatatype_Args *a = (WinRegisterUserDatatype_Args *)buf;
    ULONG off, cbTotal, rc;
    F_DbgEnterContext("hab=%lu dt=%ld count=%ld",
                      (unsigned long)hab, (long)datatype, (long)count);
    if (count < 1 || !types) {
        F_DbgExitContext("FALSE (bad count/types)");
        return FALSE;
    }
    cbTotal = sizeof(WinRegisterUserDatatype_Args)
            + (ULONG)count * sizeof(LONG);
    if (cbTotal > sizeof(buf)) {
        F_DbgExitContext("FALSE (count too large)");
        return FALSE;
    }
    a->iHab      = (ULONG)hab;
    a->lDatatype = datatype;
    a->lCount    = count;
    off = sizeof(WinRegisterUserDatatype_Args);
    memcpy(buf + off, types, (size_t)count * sizeof(LONG));
    off += (ULONG)count * sizeof(LONG);
    rc = SendWinAsync(NWinRegisterUserDatatype, (ULONG)hab, buf, off);
    F_DbgExitContext("%s", rc == 1 ? "TRUE" : "FALSE");
    return (rc == 1) ? TRUE : FALSE;
}

/*!
 * @brief Block until a message in the given range is queued.
 * @param [in] hab       Anchor block handle.
 * @param [in] msgFirst  First message id of the range (0 with last 0 = all).
 * @param [in] msgLast   Last message id of the range.
 * @return TRUE when a matching message is present, FALSE otherwise.
 */
BOOL APIENTRY Win32WaitMsg(HAB hab, ULONG msgFirst, ULONG msgLast)
{
    WinWaitMsg_Args a;
    ULONG rc;

    F_DbgEnterContext("hab=%lu first=0x%lx last=0x%lx",
                      (unsigned long)hab, (unsigned long)msgFirst,
                      (unsigned long)msgLast);
    a.iHab     = (ULONG)hab;
    a.msgFirst = msgFirst;
    a.msgLast  = msgLast;
    rc = SendWinAsync(NWinWaitMsg, 0, &a, sizeof(a));
    F_DbgExitContext("%s", rc == 1 ? "TRUE" : "FALSE");
    return (rc == 1) ? TRUE : FALSE;
}

/*!
 * @brief Post a message directly to a message queue.
 * @param [in] hmq  Queue handle.
 * @param [in] msg  Message identifier.
 * @param [in] mp1  First message parameter.
 * @param [in] mp2  Second message parameter.
 * @return TRUE on success, FALSE otherwise.
 */
BOOL APIENTRY Win32PostQueueMsg(HMQ hmq, ULONG msg, MPARAM mp1, MPARAM mp2)
{
    WinPostQueueMsg_Args a;
    ULONG rc;

    F_DbgEnterContext("hmq=%lu msg=0x%lx",
                      (unsigned long)hmq, (unsigned long)msg);
    a.hmq = (ULONG)hmq;
    a.msg = msg;
    a.mp1 = mp1;
    a.mp2 = mp2;
    rc = SendWinAsync(NWinPostQueueMsg, (ULONG)hmq, &a, sizeof(a));
    F_DbgExitContext("%s", rc == 1 ? "TRUE" : "FALSE");
    return (rc == 1) ? TRUE : FALSE;
}

/*!
 * @brief Report whether the given HAB's thread is inside WinSendMsg.
 * @param [in] hab  Anchor block handle.
 * @return TRUE while a WinSendMsg dispatch is active on that thread.
 */
BOOL APIENTRY Win32InSendMsg(HAB hab)
{
    WinInSendMsg_Args a;
    ULONG rc;

    F_DbgEnterContext("hab=%lu", (unsigned long)hab);
    a.iHab = (ULONG)hab;
    rc = SendWinAsync(NWinInSendMsg, (ULONG)hab, &a, sizeof(a));
    F_DbgExitContext("%s", rc == 1 ? "TRUE" : "FALSE");
    return (rc == 1) ? TRUE : FALSE;
}

ULONG APIENTRY Win32QueryQueueStatus(HWND hwndDesktop)
{
    WinQueryQueueStatus_Args a;
    ULONG rc;

    F_DbgEnterContext("hwndDesktop=%lu", (unsigned long)hwndDesktop);
    a.hwndDesktop = hwndDesktop;
    rc = SendWinAsync(NWinQueryQueueStatus, (ULONG)hwndDesktop, &a, sizeof(a));
    F_DbgExitContext("0x%lx", (unsigned long)rc);
    return rc;
}

/*!
@brief Broadcast a message to a window's children or descendants.

BMSG_POST (default) and BMSG_SEND select the delivery mode;
BMSG_POSTQUEUE posts to every thread queue and ignores hwnd.
BMSG_DESCENDANTS widens the scope from immediate children to all
descendants; BMSG_FRAMEONLY restricts it to frame windows.
Pointer parameters are marshalled for BMSG_SEND only.

@param [in] hwnd  Parent window whose relatives receive the message.
@param [in] msg   Message identifier.
@param [in] mp1   First message parameter.
@param [in] mp2   Second message parameter.
@param [in] fl    BMSG_* delivery and scope flags.
@return TRUE if delivered to all applicable targets.
@retval TRUE   Message sent or posted to every applicable target.
@retval FALSE  Bad flags, payload too large, or a delivery failed.
*/
BOOL APIENTRY Win32BroadcastMsg(HWND hwnd, ULONG msg, MPARAM mp1,
                                MPARAM mp2, ULONG fl)
{
    BYTE   blob1[F_PM_MAX_MARSHAL];
    BYTE   blob2[F_PM_MAX_MARSHAL];
    BYTE   buf[sizeof(WinBroadcastMsg_Args) + sizeof(ULONG) * 2
               + F_PM_MAX_MARSHAL * 2];
    const FS_MSGDESC *pDesc;
    WinBroadcastMsg_Args *a;
    MPARAM wireMp1 = mp1, wireMp2 = mp2;
    ULONG  cbBlob1 = 0, cbBlob2 = 0, cbTotal, off, rc;
    BOOL   bSend;

    F_DbgEnterContext("hwnd=%lu msg=0x%lx fl=0x%lx",
                      (unsigned long)hwnd, (unsigned long)msg,
                      (unsigned long)fl);

    if ((fl & BMSG_SEND) && (fl & BMSG_POSTQUEUE)) {
        F_DbgExitContext("FALSE (SEND and POSTQUEUE are exclusive)");
        return FALSE;
    }

    F_PmTypeInit();
    pDesc = F_PmTypeFindMsg(msg);
    bSend = (fl & BMSG_SEND) ? TRUE : FALSE;

    if (bSend && pDesc) {
        if (F_PmTypeIsPointer(pDesc->dt1) && mp1 != 0) {
            if (pDesc->dir1 == RUM_IN || pDesc->dir1 == RUM_INOUT) {
                cbBlob1 = F_PmPackParam(pDesc->dt1, (PVOID)mp1,
                                        blob1, sizeof(blob1));
                if (cbBlob1 == 0) {
                    F_DbgExitContext("FALSE (pack mp1 failed)");
                    return FALSE;
                }
            }
            wireMp1 = 0;
        }
        if (F_PmTypeIsPointer(pDesc->dt2) && mp2 != 0) {
            if (pDesc->dir2 == RUM_IN || pDesc->dir2 == RUM_INOUT) {
                cbBlob2 = F_PmPackParam(pDesc->dt2, (PVOID)mp2,
                                        blob2, sizeof(blob2));
                if (cbBlob2 == 0) {
                    F_DbgExitContext("FALSE (pack mp2 failed)");
                    return FALSE;
                }
            }
            wireMp2 = 0;
        }
    }

    ULONG outReserve = 0;
    if (bSend && pDesc) {
        if (F_PmTypeIsPointer(pDesc->dt1) && mp1 != 0 &&
            (pDesc->dir1 == RUM_INOUT || pDesc->dir1 == RUM_OUT))
            outReserve += F_PM_MAX_MARSHAL;
        if (F_PmTypeIsPointer(pDesc->dt2) && mp2 != 0 &&
            (pDesc->dir2 == RUM_INOUT || pDesc->dir2 == RUM_OUT))
            outReserve += F_PM_MAX_MARSHAL;
    }
    cbTotal = sizeof(WinBroadcastMsg_Args);
    if (bSend)
        cbTotal += sizeof(ULONG) * 2 + cbBlob1 + cbBlob2 + outReserve;

    if (cbTotal > sizeof(buf)) {
        F_DbgExitContext("FALSE (payload too large)");
        return FALSE;
    }

    a = (WinBroadcastMsg_Args *)buf;
    a->hwnd = hwnd;
    a->msg  = msg;
    a->mp1  = wireMp1;
    a->mp2  = wireMp2;
    a->fl   = fl;

    off = sizeof(WinBroadcastMsg_Args);
    if (bSend) {
        *(ULONG *)(buf + off) = cbBlob1; off += sizeof(ULONG);
        if (cbBlob1 > 0) { memcpy(buf + off, blob1, cbBlob1); off += cbBlob1; }
        *(ULONG *)(buf + off) = cbBlob2; off += sizeof(ULONG);
        if (cbBlob2 > 0) { memcpy(buf + off, blob2, cbBlob2); off += cbBlob2; }
    }

    rc = bSend ? SendWinAsyncData(NWinBroadcastMsg, (ULONG)hwnd, buf, cbTotal)
               : SendWinAsync(NWinBroadcastMsg, (ULONG)hwnd, buf, cbTotal);

    if (bSend && pDesc && rc != 0) {
        ULONG rCbBlob1, rCbBlob2;
        PBYTE pReply1, pReply2;
        off = sizeof(WinBroadcastMsg_Args);
        rCbBlob1 = *(ULONG *)(buf + off); off += sizeof(ULONG);
        pReply1  = buf + off;             off += rCbBlob1;
        rCbBlob2 = *(ULONG *)(buf + off); off += sizeof(ULONG);
        pReply2  = buf + off;
        if (rCbBlob1 > 0 && mp1 != 0 &&
            (pDesc->dir1 == RUM_INOUT || pDesc->dir1 == RUM_OUT))
            F_PmUnpackReplyParam(pDesc->dt1, pReply1, rCbBlob1, (PVOID)mp1);
        if (rCbBlob2 > 0 && mp2 != 0 &&
            (pDesc->dir2 == RUM_INOUT || pDesc->dir2 == RUM_OUT))
            F_PmUnpackReplyParam(pDesc->dt2, pReply2, rCbBlob2, (PVOID)mp2);
    }

    F_DbgExitContext("%s", rc == 1 ? "TRUE" : "FALSE");
    return (rc == 1) ? TRUE : FALSE;
}

/*!
@brief Query information about a message queue.
@param [in]  hmq      Queue handle.
@param [out] pmqinfo  Receives the MQINFO record.
@param [in]  cbCopied Size of the caller's buffer in bytes.
@return TRUE on success, FALSE otherwise.
@retval TRUE   MQINFO copied (truncated to cbCopied if smaller).
@retval FALSE  Bad arguments, unknown HMQ, or short reply.
*/
BOOL APIENTRY Win32QueryQueueInfo(HMQ hmq, PMQINFO pmqinfo, ULONG cbCopied)
{
    BYTE  buf[sizeof(WinQueryQueueInfo_Args) + sizeof(MQINFO)];
    WinQueryQueueInfo_Args *a = (WinQueryQueueInfo_Args *)buf;
    ULONG rc, cbWant;

    F_DbgEnterContext("hmq=%lu cbCopied=%lu",
                      (unsigned long)hmq, (unsigned long)cbCopied);
    if (!pmqinfo || cbCopied == 0) {
        F_DbgExitContext("FALSE (bad args)");
        return FALSE;
    }
    cbWant = (cbCopied < sizeof(MQINFO)) ? cbCopied : (ULONG)sizeof(MQINFO);
    a->hmq    = (ULONG)hmq;
    a->cbCopy = cbWant;
    rc = SendWinAsyncData(NWinQueryQueueInfo, (ULONG)hmq, buf, sizeof(buf));
    if (rc != 1) {
        F_DbgExitContext("FALSE (rc=0x%lx)", (unsigned long)rc);
        return FALSE;
    }
    memcpy(pmqinfo, buf, cbWant);
    F_DbgExitContext("TRUE (cmsgs=%lu)", (unsigned long)pmqinfo->cmsgs);
    return TRUE;
}

/*!
@brief Allow or refuse shutdown for a message queue.
@param [in] hmq           Queue handle.
@param [in] fCancelAlways TRUE to refuse shutdown.
@return TRUE on success, FALSE otherwise.
@retval TRUE   Flag stored on the queue.
@retval FALSE  Unknown HMQ or transport error.
*/
BOOL APIENTRY Win32CancelShutdown(HMQ hmq, BOOL fCancelAlways)
{
    WinCancelShutdown_Args a;
    ULONG rc;

    F_DbgEnterContext("hmq=%lu fCancel=%d",
                      (unsigned long)hmq, (int)fCancelAlways);
    a.hmq     = (ULONG)hmq;
    a.fCancel = fCancelAlways;
    rc = SendWinAsync(NWinCancelShutdown, (ULONG)hmq, &a, sizeof(a));
    F_DbgExitContext("%s", rc == 1 ? "TRUE" : "FALSE");
    return (rc == 1) ? TRUE : FALSE;
}

/*!
@brief Set the message processing mode for a window class.
@param [in] hab      Anchor block handle.
@param [in] pszClass Class name, or NULL for the default.
@param [in] lMode    Mode value.
@return TRUE on success, FALSE otherwise.
@retval TRUE   Mode stored on the HAB.
@retval FALSE  Class name too long or transport error.
*/
BOOL APIENTRY Win32SetMsgMode(HAB hab, PCSZ pszClass, LONG lMode)
{
    BYTE  buf[sizeof(WinSetMsgMode_Args) + 32 + sizeof(LONG)];
    WinSetMsgMode_Args *a = (WinSetMsgMode_Args *)buf;
    ULONG cbClass, off, cbTotal, rc;

    F_DbgEnterContext("hab=%lu mode=%ld", (unsigned long)hab, (long)lMode);
    cbClass = pszClass ? (ULONG)strlen(pszClass) : 0;
    if (cbClass > 31) {
        F_DbgExitContext("FALSE (class name too long)");
        return FALSE;
    }
    cbTotal = sizeof(*a) - 1 + cbClass + sizeof(LONG);
    a->iHab    = (ULONG)hab;
    a->cbClass = cbClass;
    off = sizeof(*a) - 1;
    if (cbClass) { memcpy(buf + off, pszClass, cbClass); off += cbClass; }
    memcpy(buf + off, &lMode, sizeof(LONG));
    rc = SendWinAsync(NWinSetMsgMode, (ULONG)hab, buf, cbTotal);
    F_DbgExitContext("%s", rc == 1 ? "TRUE" : "FALSE");
    return (rc == 1) ? TRUE : FALSE;
}

/*!
@brief Set the synchronisation mode of an anchor block.
@param [in] hab   Anchor block handle.
@param [in] lMode Mode value.
@return TRUE on success, FALSE otherwise.
@retval TRUE   Mode stored on the HAB.
@retval FALSE  Transport error.
*/
BOOL APIENTRY Win32SetSynchroMode(HAB hab, LONG lMode)
{
    WinSetSynchroMode_Args a;
    ULONG rc;

    F_DbgEnterContext("hab=%lu mode=%ld", (unsigned long)hab, (long)lMode);
    a.iHab  = (ULONG)hab;
    a.lMode = lMode;
    rc = SendWinAsync(NWinSetSynchroMode, (ULONG)hab, &a, sizeof(a));
    F_DbgExitContext("%s", rc == 1 ? "TRUE" : "FALSE");
    return (rc == 1) ? TRUE : FALSE;
}

/*!
@brief Set message interest for a window.
@param [in] hwnd      Target window.
@param [in] ulClass   Message class selector.
@param [in] lInterest Interest flags.
@return TRUE on success, FALSE otherwise.
@retval TRUE   Record stored.
@retval FALSE  Window not owned by the caller, table full, or transport error.
*/
BOOL APIENTRY Win32SetMsgInterest(HWND hwnd, ULONG ulClass, LONG lInterest)
{
    WinSetMsgInterest_Args a;
    ULONG rc;

    F_DbgEnterContext("hwnd=%lu ulClass=0x%lx lInterest=%ld",
                      (unsigned long)hwnd, (unsigned long)ulClass,
                      (long)lInterest);
    a.hwnd      = hwnd;
    a.ulClass   = ulClass;
    a.lInterest = lInterest;
    rc = SendWinAsync(NWinSetMsgInterest, (ULONG)hwnd, &a, sizeof(a));
    F_DbgExitContext("%s", rc == 1 ? "TRUE" : "FALSE");
    return (rc == 1) ? TRUE : FALSE;
}

/*!
@brief Set message interest for a window class.
@param [in] hab       Anchor block handle.
@param [in] pszClass  Class name.
@param [in] ulClass   Message class selector.
@param [in] lInterest Interest flags.
@return TRUE on success, FALSE otherwise.
@retval TRUE   Record stored.
@retval FALSE  Bad class name, table full, or transport error.
*/
BOOL APIENTRY Win32SetClassMsgInterest(HAB hab, PCSZ pszClass,
                                       ULONG ulClass, LONG lInterest)
{
    BYTE  buf[sizeof(WinSetClassMsgInterest_Args) + 32 + sizeof(ULONG) + sizeof(LONG)];
    WinSetClassMsgInterest_Args *a = (WinSetClassMsgInterest_Args *)buf;
    ULONG cbClass, off, cbTotal, rc;

    F_DbgEnterContext("hab=%lu ulClass=0x%lx lInterest=%ld",
                      (unsigned long)hab, (unsigned long)ulClass,
                      (long)lInterest);
    cbClass = pszClass ? (ULONG)strlen(pszClass) : 0;
    if (cbClass == 0 || cbClass > 31) {
        F_DbgExitContext("FALSE (bad class name)");
        return FALSE;
    }
    cbTotal = sizeof(*a) - 1 - sizeof(ULONG) - sizeof(LONG)
            + cbClass + sizeof(ULONG) + sizeof(LONG);
    a->iHab    = (ULONG)hab;
    a->cbClass = cbClass;
    off = sizeof(*a) - 1 - sizeof(ULONG) - sizeof(LONG);
    memcpy(buf + off, pszClass, cbClass); off += cbClass;
    memcpy(buf + off, &ulClass,   sizeof(ULONG)); off += sizeof(ULONG);
    memcpy(buf + off, &lInterest, sizeof(LONG));
    rc = SendWinAsync(NWinSetClassMsgInterest, (ULONG)hab, buf, cbTotal);
    F_DbgExitContext("%s", rc == 1 ? "TRUE" : "FALSE");
    return (rc == 1) ? TRUE : FALSE;
}

/*!
@brief Wait for an event semaphore. Local Dos* wrapper, no server call.
@param [in] hev       Event semaphore handle.
@param [in] ulTimeout Timeout in ms, or SEM_INDEFINITE_WAIT.
@return APIRET from DosWaitEventSem.
*/
APIRET APIENTRY Win32WaitEventSem(HEV hev, ULONG ulTimeout)
{
    APIRET rc;

    F_DbgEnterContext("hev=%lu timeout=%lu",
                      (unsigned long)hev, (unsigned long)ulTimeout);
    rc = DosWaitEventSem(hev, ulTimeout);
    F_DbgExitContext("%lu", (unsigned long)rc);
    return rc;
}

/*!
@brief Request a mutex semaphore. Local Dos* wrapper, no server call.
@param [in] hmtx      Mutex semaphore handle.
@param [in] ulTimeout Timeout in ms, or SEM_INDEFINITE_WAIT.
@return APIRET from DosRequestMutexSem.
*/
APIRET APIENTRY Win32RequestMutexSem(HMTX hmtx, ULONG ulTimeout)
{
    APIRET rc;

    F_DbgEnterContext("hmtx=%lu timeout=%lu",
                      (unsigned long)hmtx, (unsigned long)ulTimeout);
    rc = DosRequestMutexSem(hmtx, ulTimeout);
    F_DbgExitContext("%lu", (unsigned long)rc);
    return rc;
}

/*!
@brief Wait on a mux-wait semaphore. Local Dos* wrapper, no server call.
@param [in]  hmux      Mux-wait semaphore handle.
@param [in]  ulTimeout Timeout in ms, or SEM_INDEFINITE_WAIT.
@param [out] pulUser   Receives the user value of the signalled member.
@return APIRET from DosWaitMuxWaitSem.
*/
APIRET APIENTRY Win32WaitMuxWaitSem(HMUX hmux, ULONG ulTimeout, PULONG pulUser)
{
    APIRET rc;

    F_DbgEnterContext("hmux=%lu timeout=%lu",
                      (unsigned long)hmux, (unsigned long)ulTimeout);
    rc = DosWaitMuxWaitSem(hmux, ulTimeout, pulUser);
    F_DbgExitContext("%lu", (unsigned long)rc);
    return rc;
}

/*!
@brief Retrieve the position of the last message retrieved from the queue.
@param [in]  hab     Anchor block handle.
@param [out] pPoint  Receives the position of the last message.
@return TRUE on success, FALSE if no message has been retrieved yet.
*/
BOOL APIENTRY Win32QueryMsgPos(HAB hab, PPOINTL pPoint)
{
    WinQueryMsgPos_Args a;
    ULONG rc;

    F_DbgEnterContext("hab=%lu", (unsigned long)hab);
    if (!pPoint) {
        F_DbgExitContext("FALSE (pPoint NULL)");
        return FALSE;
    }
    a.iHab = (ULONG)hab;
    a.ptl.x = 0;
    a.ptl.y = 0;
    rc = SendWinAsyncData(NWinQueryMsgPos, (ULONG)hab, &a, sizeof(a));
    if (rc != 1) {
        F_DbgExitContext("FALSE (rc=0x%lx)", (unsigned long)rc);
        return FALSE;
    }
    *pPoint = a.ptl;
    F_DbgExitContext("TRUE (x=%ld, y=%ld)", (long)a.ptl.x, (long)a.ptl.y);
    return TRUE;
}

/*!
@brief Return the time the last message was posted to the queue.
@param [in] hab  Anchor block handle.
@return Time; 0 if no message has been retrieved yet.
*/
ULONG APIENTRY Win32QueryMsgTime(HAB hab)
{
    WinQueryMsgTime_Args a;
    ULONG rc;

    F_DbgEnterContext("hab=%lu", (unsigned long)hab);
    a.iHab = (ULONG)hab;
    rc = SendWinAsync(NWinQueryMsgTime, (ULONG)hab, &a, sizeof(a));
    F_DbgExitContext("%lu", (unsigned long)rc);
    return rc;
}

/*!
 * @brief Wake a thread blocked waiting for input.
 * @param [in] hmq  Queue handle of the thread to reschedule.
 * @return TRUE on success, FALSE on error.
 */
BOOL APIENTRY Win32WakeThread(HMQ hmq)
{
    WinWakeThread_Args a;
    a.hmq = (ULONG)hmq;
    return (BOOL)SendWinAsync(NWinWakeThread, 0, &a, sizeof(a));
}

/*!
 * @brief Return the message queue created by the given thread.
 *
 * Ignores any association set up by WinThreadAssocQueue; only the
 * queue the thread itself created is returned.
 *
 * @param [in] hab  Anchor-block handle of the caller.
 * @param [in] pid  Process identity of the target thread.
 * @param [in] tid  Thread identity of the target thread.
 * @return Queue handle, or NULLHANDLE if the thread has no queue.
 * @retval NULLHANDLE  The thread has not created a message queue.
 * @retval other       HMQ of the queue created by the thread.
 */
HMQ APIENTRY Win32QueueFromID(HAB hab, PID pid, TID tid)
{
    WinQueueFromID_Args a;
    ULONG rc;
    F_DbgEnterContext("hab=%lu pid=%lu tid=%lu",
                      (unsigned long)hab, (unsigned long)pid,
                      (unsigned long)tid);
    a.iHab = (ULONG)hab;
    a.pid  = (ULONG)pid;
    a.tid  = (ULONG)tid;
    rc = SendWinAsync(NWinQueueFromID, 0, &a, sizeof(a));
    F_DbgExitContext("hmq=%lu", (unsigned long)rc);
    return (HMQ)rc;
}

/*!
 * @brief Associate the calling thread with a message queue.
 *
 * Used by debug applications to process messages on behalf of the
 * program being debugged. hmq == NULLHANDLE disassociates the
 * thread; it is automatically reassociated with its own queue if
 * that queue is otherwise unassociated.
 *
 * @param [in] hab  Anchor-block handle of the caller.
 * @param [in] hmq  Queue to associate, or NULLHANDLE to disassociate.
 * @return TRUE on success, FALSE on error.
 * @retval TRUE   Association changed.
 * @retval FALSE  Bad arguments, unknown queue, or transport error.
 */
BOOL APIENTRY Win32ThreadAssocQueue(HAB hab, HMQ hmq)
{
    WinThreadAssocQueue_Args a;
    ULONG rc;
    F_DbgEnterContext("hab=%lu hmq=%lu",
                      (unsigned long)hab, (unsigned long)hmq);
    a.iHab = (ULONG)hab;
    a.hmq  = (ULONG)hmq;
    rc = SendWinAsync(NWinThreadAssocQueue, 0, &a, sizeof(a));
    F_DbgExitContext("%s", rc == 1 ? "TRUE" : "FALSE");
    return (rc == 1) ? TRUE : FALSE;
}

/*!
 * @brief Find the first blocked WinSendMsg matching the criteria.
 * Used by debug applications to inspect messages waiting for processing.
 * @param [in]  hab         Anchor-block handle of the caller.
 * @param [in]  hmqSender   Sender queue (0 = any).
 * @param [in]  hmqReceiver Receiver queue (0 = any).
 * @param [out] pQmsg       Receives the blocked message.
 * @return HMQ of the sender, or NULLHANDLE if not found.
 */
HMQ APIENTRY Win32QuerySendMsg(HAB hab, HMQ hmqSender, HMQ hmqReceiver,
                                PQMSG pQmsg)
{
    WinQuerySendMsg_Args a;
    ULONG rc;
    F_DbgEnterContext("hab=%lu hmqSender=%lu hmqReceiver=%lu",
                      (unsigned long)hab, (unsigned long)hmqSender,
                      (unsigned long)hmqReceiver);
    if (!pQmsg) {
        F_DbgExitContext("0 (pQmsg NULL)");
        return NULLHANDLE;
    }
    a.iHab        = (ULONG)hab;
    a.hmqSender   = (ULONG)hmqSender;
    a.hmqReceiver = (ULONG)hmqReceiver;
    memset(&a.qmsg, 0, sizeof(QMSG));
    rc = SendWinAsyncData(NWinQuerySendMsg, 0, &a, sizeof(a));
    if (rc == 0) {
        F_DbgExitContext("0 (not found)");
        return NULLHANDLE;
    }
    *pQmsg = a.qmsg;
    F_DbgExitContext("%lu (msg=0x%lx)", (unsigned long)rc,
                     (unsigned long)a.qmsg.msg);
    return (HMQ)rc;
}

/*!
 * @brief Reply to a blocked WinSendMsg and wake the sender.
 * Used by debug applications to release blocked senders.
 * @param [in] hab         Anchor-block handle of the caller.
 * @param [in] hmqSender   Sender queue (0 = any).
 * @param [in] hmqReceiver Receiver queue (0 = any).
 * @param [in] Reply       Reply value to return to the sender.
 * @return TRUE on success, FALSE if no matching blocked send found.
 */
BOOL APIENTRY Win32ReplyMsg(HAB hab, HMQ hmqSender, HMQ hmqReceiver,
                             MRESULT Reply)
{
    WinReplyMsg_Args a;
    ULONG rc;
    F_DbgEnterContext("hab=%lu hmqSender=%lu hmqReceiver=%lu mres=0x%lx",
                      (unsigned long)hab, (unsigned long)hmqSender,
                      (unsigned long)hmqReceiver, (unsigned long)Reply);
    a.iHab        = (ULONG)hab;
    a.hmqSender   = (ULONG)hmqSender;
    a.hmqReceiver = (ULONG)hmqReceiver;
    a.mres        = Reply;
    rc = SendWinAsync(NWinReplyMsg, 0, &a, sizeof(a));
    F_DbgExitContext("%s", rc == 1 ? "TRUE" : "FALSE");
    return (rc == 1) ? TRUE : FALSE;
}

}
