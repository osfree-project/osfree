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
 * @brief Dispatch a message to its target window's procedure.
 */
MRESULT APIENTRY Win32DispatchMsg(HAB hab, PQMSG pqmsg)
{
    WinDispatchMsg_Args a;
    ULONG rc;

    F_DbgEnterContext("hab=%lu", (unsigned long)hab);

    if (!pqmsg) {
        F_DbgExitContext("0 (pqmsg NULL)");
        return 0;
    }

    a.iHab = (ULONG)hab;
    a.qmsg = *pqmsg;

    rc = SendWinAsync(NWinDispatchMsg, 0, &a, sizeof(a));
    F_DbgExitContext("0x%lx (hwnd=%lu, msg=0x%lx)",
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
    F_PmTypeInit();
    const FS_MSGDESC *pDesc = F_PmTypeFindMsg(msg);
    
    BYTE blob1[F_PM_MAX_MARSHAL];
    BYTE blob2[F_PM_MAX_MARSHAL];
    ULONG cbBlob1 = 0, cbBlob2 = 0;
    MPARAM wireMp1 = mp1;
    MPARAM wireMp2 = mp2;

    F_DbgEnterContext("hwnd=%d", hwnd);

    /* Pack pointer parameters into local blobs. */
    if (pDesc) {
        if (F_PmTypeIsPointer(pDesc->dt1) && mp1 != 0 &&
            (pDesc->dir1 == RUM_IN || pDesc->dir1 == RUM_INOUT)) {
            cbBlob1 = F_PmPackParam(pDesc->dt1, (PVOID)(mp1),
                                    blob1, sizeof(blob1));
            if (cbBlob1 > 0) wireMp1 = 0;
            else cbBlob1 = 0;
        }
        if (F_PmTypeIsPointer(pDesc->dt2) && mp2 != 0 &&
            (pDesc->dir2 == RUM_IN || pDesc->dir2 == RUM_INOUT)) {
            cbBlob2 = F_PmPackParam(pDesc->dt2, (PVOID)(mp2),
                                    blob2, sizeof(blob2));
            if (cbBlob2 > 0) wireMp2 = 0;
            else cbBlob2 = 0;
        }
    }

    /* Build wire buffer: [WinSendMsg_Args][cbBlob1][blob1][cbBlob2][blob2] */
    ULONG cbTotal = sizeof(WinSendMsg_Args)
                  + sizeof(ULONG) + cbBlob1
                  + sizeof(ULONG) + cbBlob2;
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

        if (cbBlob1 > 0 && (pDesc->dir1 == RUM_INOUT || pDesc->dir1 == RUM_OUT) &&
            mp1 != 0 && rCbBlob1 > 0) {
            F_PmUnpackReplyParam(pDesc->dt1, pReply1, rCbBlob1, (PVOID)(mp1));
        }
        if (cbBlob2 > 0 && (pDesc->dir2 == RUM_INOUT || pDesc->dir2 == RUM_OUT) &&
            mp2 != 0 && rCbBlob2 > 0) {
            F_PmUnpackReplyParam(pDesc->dt2, pReply2, rCbBlob2, (PVOID)(mp2));
        }
    }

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

}
