/*!
 * @file dispatch_win_mq.cpp
 * @brief Win* message-queue dispatcher (HMQ lifecycle, post, get,
 *        dispatch).
 *
 * Handles the PMMQ wire domain (fnCode 0x0010..0x0021):
 *
 *   NWinCreateMsgQueue    sync   data=hab           -> hmq
 *   NWinDestroyMsgQueue   sync   data=hmq           -> BOOL
 *   NWinPostMsg           async  WinPostMsg_Args    -> BOOL
 *   NWinGetMsg            async  WinGetMsg_Args     -> BOOL + QMSG
 *   NWinDispatchMsg       async  WinDispatchMsg_Args-> MRESULT
 *
 * The queue itself lives on the HAB that called WinCreateMsgQueue
 * (Fs_Hab::SetQueue). Ownership and HMQ validation follow OS/2 PM:
 *   - WinCreateMsgQueue fails if the thread already has a queue
 *     (PMERR_MSG_QUEUE_ALREADY_EXISTS);
 *   - WinDestroyMsgQueue requires the HMQ to match the caller's own
 *     queue.
 *
 * NWinGetMsg blocks on Fs_Queue::Get until a message is available;
 * WM_QUIT terminates the loop (returns FALSE without delivering a
 * QMSG), matching EDM2 WinGetMsg. Message filtering (hwndFilter /
 * msgFirst / msgLast) is accepted but not applied yet.
 *
 * NWinDispatchMsg routes the message through Fs_WndList::DispatchMsg,
 * which finds the target window and calls its Fs_Wnd::DispatchMsg.
 * That in turn picks the per-class handler (FrameWndProc /
 * TitleBarWndProc) and falls back to Fs_Wnd::DefWindowProc. This is
 * the server-side analogue of PMWIN's WinDispatchMsg -> class
 * window procedure -> WinDefWindowProc chain.
 *
 * NWinPeekMsg is deferred (it needs the same wire layout as
 * NWinGetMsg plus the PM_REMOVE flag).
 */

#include "pmserver.hpp"

/*!
 * @brief Server-side storage for the shared PM type registry.
 * The F_PmType* helpers live as static inline in F_pmtype.hpp; only the
 * storage itself is allocated here, one instance for the whole server.
 */
FS_PMSTORE g_PmStore;

/*!
 * @brief Dispatch NWin* commands in the message-queue domain
 *        (0x0010..0x0021).
 *
 * @param [in]  pRecvobj   Transport connection handle.
 * @param [in]  fnCode     NWin* opcode (with NWIN_SYNC_FLAG on sync path).
 * @param [in]  data       HAB (CreateMsgQueue), HMQ (DestroyMsgQueue);
 *                         unused for PostMsg / GetMsg / DispatchMsg.
 * @param [in]  pArgs      Async payload (WinPostMsg_Args,
 *                         WinGetMsg_Args, WinDispatchMsg_Args).
 * @param [in]  cbArgs     Payload size.
 * @param [out] pcbPayload Reply payload size (sizeof(WinGetMsg_Args)
 *                         for NWinGetMsg, 0 otherwise).
 * @return Function-specific result.
 * @retval 0  Failure / FALSE / NULLHANDLE.
 * @retval 1  Success (DestroyMsgQueue, PostMsg, GetMsg).
 * @retval >1 HMQ value (CreateMsgQueue) or MRESULT (DispatchMsg).
 */
ULONG Fs_Server::DispatchWinMq(void *pRecvobj, ULONG fnCode, ULONG data,
                                PBYTE pArgs, ULONG cbArgs,
                                PULONG pcbPayload)
{
    Fs_Connection *pConn   = m_conns.FindByRecvobj(pRecvobj);
    Fs_Thread     *pThread = pConn ? pConn->GetThread() : NULL;

    if (pcbPayload) *pcbPayload = 0;
    if (!pThread || !pThread->GetHab()) return 0;

    switch (fnCode) {

    case NWinCreateMsgQueue: {
        Fs_Hab   *pHab = pThread->GetHab();
        Fs_Queue *pQ;
        ULONG     hmq;
        int       ctx;

        ctx = F_DbgCtxEnterf(F_DBG_SEC_DISPATCH, F_DBG_LVL_VERBOSE,
                             "[PMSERVER] NWinCreateMsgQueue(recvobj=%p, "
                             "iHab=%lu)",
                             pRecvobj, (unsigned long)pHab->GetIHab());

        if (pHab->GetQueue() != NULL) {
            F_DbgCtxExitf(ctx, "NULLHANDLE (PMERR_MSG_QUEUE_ALREADY_EXISTS)");
            return 0;
        }

        hmq = AllocHmq();
        pQ  = new Fs_Queue(pHab->GetIHab(), hmq);
        if (!pQ) {
            F_DbgCtxExitf(ctx, "NULLHANDLE (Fs_Queue allocation failed)");
            return 0;
        }
        pHab->SetQueue(pQ);
        F_DbgCtxExitf(ctx, "hmq=%lu", (unsigned long)hmq);
        return hmq;
    }

    case NWinDestroyMsgQueue: {
        Fs_Hab   *pHab = pThread->GetHab();
        Fs_Queue *pQ   = pHab->GetQueue();
        int       ctx;

        ctx = F_DbgCtxEnterf(F_DBG_SEC_DISPATCH, F_DBG_LVL_VERBOSE,
                             "[PMSERVER] NWinDestroyMsgQueue(recvobj=%p, "
                             "hmq=%lu)", pRecvobj, (unsigned long)data);

        if (!pQ) {
            F_DbgCtxExitf(ctx, "0 (no queue)");
            return 0;
        }
        if ((ULONG)data != pQ->GetHmq()) {
            F_DbgCtxExitf(ctx, "0 (hmq mismatch: expected %lu)",
                          (unsigned long)pQ->GetHmq());
            return 0;
        }
        delete pQ;
        pHab->ClearQueue();
        F_DbgCtxExitf(ctx, "1");
        return 1;
    }

    case NWinPostMsg: {
        /* Async: pArgs = WinPostMsg_Args. */
        PWinPostMsg_Args a = (PWinPostMsg_Args)pArgs;
        Fs_Wnd    *pWnd;
        Fs_Hab    *pHab;
        Fs_Queue  *pQ;
        QMSG       qmsg;
        BOOL       ok;
        int        ctx;

        ctx = F_DbgCtxEnterf(F_DBG_SEC_DISPATCH, F_DBG_LVL_VERBOSE,
                             "[PMSERVER] NWinPostMsg(recvobj=%p, cbArgs=%u)",
                             pRecvobj, (unsigned)cbArgs);

        if (!a || cbArgs < sizeof(*a)) {
            F_DbgCtxExitf(ctx, "0 (bad args)");
            return 0;
        }

        if (a->hwnd == NULLHANDLE) {
            /* EDM2 WinPostMsg: "If hwnd is NULLHANDLE, the message is
             * placed on the message queue of the calling thread." No
             * window lookup is performed; the calling HAB owns the
             * queue. This is the canonical path for WM_QUIT. */
            pHab = pThread->GetHab();
            if (!pHab || !pHab->GetQueue()) {
                F_DbgCtxExitf(ctx, "0 (no queue on calling HAB)");
                return 0;
            }
            pQ = pHab->GetQueue();
        } else {
            pWnd = m_wnds.Find((ULONG)a->hwnd);
            if (!pWnd) {
                F_DbgCtxExitf(ctx, "0 (hwnd=%lu not found)",
                              (unsigned long)a->hwnd);
                return 0;
            }
            pHab = m_habs.FindByIHab(pWnd->GetHab());
            if (!pHab || !pHab->GetQueue()) {
                F_DbgCtxExitf(ctx, "0 (no queue for hwnd owner)");
                return 0;
            }
            pQ = pHab->GetQueue();
        }

        /* Build QMSG from wire args. time and ptl are not tracked by
         * the minimal server yet. */
        qmsg.hwnd       = a->hwnd;
        qmsg.msg        = a->msg;
        qmsg.mp1        = a->mp1;
        qmsg.mp2        = a->mp2;
        qmsg.time       = 0;
        qmsg.ptl.x      = 0;
        qmsg.ptl.y      = 0;

        ok = pQ->Add(&qmsg);
        F_DbgCtxExitf(ctx, "%d (hwnd=%lu, msg=0x%lx, iHab=%lu)",
                      ok ? 1 : 0, (unsigned long)a->hwnd,
                      (unsigned long)a->msg,
                      (unsigned long)pHab->GetIHab());
        return ok ? 1 : 0;
    }

    case NWinGetMsg: {
        /* Async: pArgs = WinGetMsg_Args. Blocks until a message is
         * available on the caller's HAB queue. */
        PWinGetMsg_Args a = (PWinGetMsg_Args)pArgs;
        Fs_Hab   *pHab = pThread->GetHab();
        Fs_Queue *pQ   = pHab->GetQueue();
        QMSG      qmsg;
        int       ctx;

        ctx = F_DbgCtxEnterf(F_DBG_SEC_DISPATCH, F_DBG_LVL_VERBOSE,
                             "[PMSERVER] NWinGetMsg(recvobj=%p, cbArgs=%u)",
                             pRecvobj, (unsigned)cbArgs);

        if (!a || cbArgs < sizeof(*a)) {
            F_DbgCtxExitf(ctx, "0 (bad args)");
            return 0;
        }
        if (!pQ) {
            F_DbgCtxExitf(ctx, "0 (no queue)");
            return 0;
        }

        if (!pQ->Get(&qmsg)) {
            F_DbgCtxExitf(ctx, "0 (Get failed)");
            return 0;
        }

        /* WM_QUIT terminates the loop without being delivered to the
         * caller (EDM2 WinGetMsg: returns FALSE if WM_QUIT is
         * received). Filtering (hwndFilter / msgFirst / msgLast) is
         * not implemented yet; the values are accepted and ignored. */
        if (qmsg.msg == WM_QUIT) {
            F_DbgCtxExitf(ctx, "0 (WM_QUIT)");
            return 0;
        }

        a->qmsg = qmsg;
        if (pcbPayload) *pcbPayload = sizeof(*a);
        F_DbgCtxExitf(ctx, "1 (hwnd=%lu, msg=0x%lx)",
                      (unsigned long)qmsg.hwnd, (unsigned long)qmsg.msg);
        return 1;
    }

    case NWinDispatchMsg: {
        /* Async: pArgs = WinDispatchMsg_Args. Routes the message via
         * the window registry; per-class handlers live on Fs_Wnd. */
        PWinDispatchMsg_Args a = (PWinDispatchMsg_Args)pArgs;
        MRESULT   mres;
        int       ctx;

        ctx = F_DbgCtxEnterf(F_DBG_SEC_DISPATCH, F_DBG_LVL_VERBOSE,
                             "[PMSERVER] NWinDispatchMsg(recvobj=%p, "
                             "cbArgs=%u)", pRecvobj, (unsigned)cbArgs);

        if (!a || cbArgs < sizeof(*a)) {
            F_DbgCtxExitf(ctx, "0 (bad args)");
            return 0;
        }

        mres = m_wnds.DispatchMsg(a->qmsg.hwnd, a->qmsg.msg,
                                  a->qmsg.mp1, a->qmsg.mp2);
        F_DbgCtxExitf(ctx, "0x%lx (hwnd=%lu, msg=0x%lx)",
                      (unsigned long)mres,
                      (unsigned long)a->qmsg.hwnd,
                      (unsigned long)a->qmsg.msg);
        return (ULONG)mres;
    }

    case NWinRegisterUserMsg: {
        PWinRegisterUserMsg_Args a = (PWinRegisterUserMsg_Args)pArgs;
        BOOL bOk;
        int  ctx;
        ctx = F_DbgCtxEnterf(F_DBG_SEC_DISPATCH, F_DBG_LVL_VERBOSE,
                             "[PMSERVER] NWinRegisterUserMsg(msgid=0x%lx)",
                             a ? (unsigned long)a->ulMsgId : 0);
        if (!a || cbArgs < sizeof(*a)) {
            F_DbgCtxExitf(ctx, "FALSE (bad args)");
            return 0;
        }
        bOk = F_PmTypeRegUserMsg(a->ulMsgId,
                                 a->lDatatype1, a->lDir1,
                                 a->lDatatype2, a->lDir2,
                                 a->lDatatypeR);
        F_DbgCtxExitf(ctx, "%s", bOk ? "TRUE" : "FALSE");
        return bOk ? 1 : 0;
    }

    case NWinRegisterUserDatatype: {
        PWinRegisterUserDatatype_Args a = (PWinRegisterUserDatatype_Args)pArgs;
        PLONG types;
        BOOL  bOk;
        int   ctx;
        ctx = F_DbgCtxEnterf(F_DBG_SEC_DISPATCH, F_DBG_LVL_VERBOSE,
                             "[PMSERVER] NWinRegisterUserDatatype(dt=%ld,count=%ld)",
                             a ? (long)a->lDatatype : 0,
                             a ? (long)a->lCount : 0);
        if (!a || cbArgs < sizeof(*a)) {
            F_DbgCtxExitf(ctx, "FALSE (bad args)");
            return 0;
        }
        if (a->lCount < 1 ||
            cbArgs < sizeof(*a) + (ULONG)a->lCount * sizeof(LONG)) {
            F_DbgCtxExitf(ctx, "FALSE (bad count/cbArgs)");
            return 0;
        }
        types = (PLONG)(pArgs + sizeof(*a));
        bOk = F_PmTypeRegUserType(a->lDatatype, 0, (ULONG)a->lCount, types);
        F_DbgCtxExitf(ctx, "%s", bOk ? "TRUE" : "FALSE");
        return bOk ? 1 : 0;
    }

case NWinSendMsg: {
    /* Async: pArgs = WinSendMsg_Args + [cbBlob1][blob1][cbBlob2][blob2]. */
    PWinSendMsg_Args a = (PWinSendMsg_Args)pArgs;
    int ctx = F_DbgCtxEnterf(F_DBG_SEC_DISPATCH, F_DBG_LVL_VERBOSE,
                             "[PMSERVER] NWinSendMsg(hwnd=%lu, msg=0x%lx)",
                             a ? (unsigned long)a->hwnd : 0,
                             a ? (unsigned long)a->msg : 0);
    if (!a || cbArgs < sizeof(*a)) {
        F_DbgCtxExitf(ctx, "0 (bad args)");
        return 0;
    }

    F_PmTypeInit();
    const FS_MSGDESC *pDesc = F_PmTypeFindMsg(a->msg);

    MPARAM mp1 = a->mp1;
    MPARAM mp2 = a->mp2;

    BYTE unpackBuf1[F_PM_MAX_MARSHAL];
    BYTE unpackBuf2[F_PM_MAX_MARSHAL];
    BOOL bMarshalled1 = FALSE;
    BOOL bMarshalled2 = FALSE;

    ULONG off = sizeof(*a);
    ULONG cbBlob1 = 0, cbBlob2 = 0;
    PBYTE pBlob1 = NULL, pBlob2 = NULL;

    /* Read blob1 header + data. */
    if (off + sizeof(ULONG) <= cbArgs) {
        cbBlob1 = *(ULONG *)(pArgs + off);
        off += sizeof(ULONG);
        if (cbBlob1 > 0 && off + cbBlob1 <= cbArgs) {
            pBlob1 = pArgs + off;
            off += cbBlob1;
        }
    }
    /* Read blob2 header + data. */
    if (off + sizeof(ULONG) <= cbArgs) {
        cbBlob2 = *(ULONG *)(pArgs + off);
        off += sizeof(ULONG);
        if (cbBlob2 > 0 && off + cbBlob2 <= cbArgs) {
            pBlob2 = pArgs + off;
            off += cbBlob2;
        }
    }

    /* Unpack mp1 if it was marshalled. */
    if (pDesc && F_PmTypeIsPointer(pDesc->dt1) && a->mp1 == 0 &&
        cbBlob1 > 0 && pBlob1 != NULL) {
        if (F_PmUnpackParam(pDesc->dt1, pBlob1, cbBlob1, unpackBuf1)) {
            mp1 = (MPARAM)(unpackBuf1);
            bMarshalled1 = TRUE;
        }
    }
    /* Unpack mp2 if it was marshalled. */
    if (pDesc && F_PmTypeIsPointer(pDesc->dt2) && a->mp2 == 0 &&
        cbBlob2 > 0 && pBlob2 != NULL) {
        if (F_PmUnpackParam(pDesc->dt2, pBlob2, cbBlob2, unpackBuf2)) {
            mp2 = (MPARAM)(unpackBuf2);
            bMarshalled2 = TRUE;
        }
    }

    MRESULT mres = m_wnds.DispatchMsg(a->hwnd, a->msg, mp1, mp2);

    /* Repack INOUT/OUT parameters back into the payload buffer.
       Format: [WinSendMsg_Args][cbBlob1][blob1][cbBlob2][blob2]. */
    ULONG cbReply = sizeof(*a);
    PBYTE pOut = pArgs + sizeof(*a);
    ULONG cbOut1 = 0, cbOut2 = 0;

    if (bMarshalled1 && pDesc &&
        (pDesc->dir1 == RUM_INOUT || pDesc->dir1 == RUM_OUT)) {
        ULONG maxBlob1 = cbArgs - sizeof(*a) - sizeof(ULONG) * 2;
        cbOut1 = F_PmPackParam(pDesc->dt1, unpackBuf1,
                               pOut + sizeof(ULONG), maxBlob1);
    }
    *(ULONG *)pOut = cbOut1;
    pOut += sizeof(ULONG) + cbOut1;
    cbReply += sizeof(ULONG) + cbOut1;

    if (bMarshalled2 && pDesc &&
        (pDesc->dir2 == RUM_INOUT || pDesc->dir2 == RUM_OUT)) {
        ULONG maxBlob2 = (cbReply + sizeof(ULONG) <= cbArgs)
                 ? cbArgs - cbReply - sizeof(ULONG) : 0;
        cbOut2 = F_PmPackParam(pDesc->dt2, unpackBuf2,
                               pOut + sizeof(ULONG), maxBlob2);
    }
    *(ULONG *)pOut = cbOut2;
    pOut += sizeof(ULONG) + cbOut2;
    cbReply += sizeof(ULONG) + cbOut2;

    if (pcbPayload) *pcbPayload = cbReply;

    F_DbgCtxExitf(ctx, "0x%lx (hwnd=%lu, msg=0x%lx)",
                  (unsigned long)mres,
                  (unsigned long)a->hwnd,
                  (unsigned long)a->msg);
    return (ULONG)mres;
}

    case NWinPeekMsg: {
        /* Async: pArgs = WinPeekMsg_Args. Never blocks: PM_REMOVE
         * extracts the oldest message, PM_NOREMOVE only copies it. */
        PWinPeekMsg_Args a = (PWinPeekMsg_Args)pArgs;
        Fs_Hab   *pHab = pThread->GetHab();
        Fs_Queue *pQ   = pHab ? pHab->GetQueue() : NULL;
        QMSG      qmsg;
        BOOL      bRemove;
        BOOL      ok;
        int       ctx;

        ctx = F_DbgCtxEnterf(F_DBG_SEC_DISPATCH, F_DBG_LVL_VERBOSE,
                             "[PMSERVER] NWinPeekMsg(recvobj=%p, cbArgs=%u)",
                             pRecvobj, (unsigned)cbArgs);

        if (!a || cbArgs < sizeof(*a) || !pQ) {
            F_DbgCtxExitf(ctx, "0 (bad args or no queue)");
            return 0;
        }

        bRemove = (a->fl & PM_REMOVE) ? TRUE : FALSE;
        ok = bRemove ? pQ->Remove(&qmsg) : pQ->Peek(&qmsg);
        if (!ok) {
            F_DbgCtxExitf(ctx, "0 (empty queue, remove=%d)", (int)bRemove);
            return 0;
        }

        /* Same contract as NWinGetMsg: WM_QUIT ends the message loop
         * and is not delivered to the caller. Filtering (hwndFilter /
         * msgFirst / msgLast) is not implemented yet; the values are
         * accepted and ignored. */
        if (qmsg.msg == WM_QUIT) {
            F_DbgCtxExitf(ctx, "0 (WM_QUIT, remove=%d)", (int)bRemove);
            return 0;
        }

        a->qmsg = qmsg;
        if (pcbPayload) *pcbPayload = sizeof(*a);
        F_DbgCtxExitf(ctx, "1 (hwnd=%lu, msg=0x%lx, remove=%d)",
                      (unsigned long)qmsg.hwnd, (unsigned long)qmsg.msg,
                      (int)bRemove);
        return 1;
    }

    default:
        return 0;
    }
}
