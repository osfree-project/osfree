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
 * @brief Test whether a message carries inbound pointer parameters.
 *
 * Posted delivery cannot carry marshalled pointers yet: the blob
 * would have to outlive the call and be owned by the queue until the
 * message is extracted. Callers reject such messages instead of
 * copying a client-side address into the queue.
 *
 * @param [in] msg  Message identifier.
 * @return TRUE if mp1 or mp2 is an IN/INOUT pointer.
 * @retval TRUE   At least one parameter is an inbound pointer.
 * @retval FALSE  No inbound pointer parameters, or message not registered.
 */
static BOOL MsgHasPointerParams(ULONG msg)
{
    const FS_MSGDESC *pDesc;

    F_PmTypeInit();
    pDesc = F_PmTypeFindMsg(msg);
    if (!pDesc) return FALSE;

    if (F_PmTypeIsPointer(pDesc->dt1) &&
        (pDesc->dir1 == RUM_IN || pDesc->dir1 == RUM_INOUT))
        return TRUE;
    if (F_PmTypeIsPointer(pDesc->dt2) &&
        (pDesc->dir2 == RUM_IN || pDesc->dir2 == RUM_INOUT))
        return TRUE;
    return FALSE;
}

/*!
 * @brief Test whether pWnd is a strict descendant of hwndAncestor.
 * @param [in] pWnds         Window registry.
 * @param [in] pWnd          Candidate window.
 * @param [in] hwndAncestor  Ancestor handle.
 * @return TRUE if hwndAncestor appears in pWnd's parent chain.
 * @retval TRUE   hwndAncestor found in the parent chain.
 * @retval FALSE  pWnd is NULL, the chain is broken, or ancestor not found.
 */
static BOOL WndIsDescendant(Fs_WndList *pWnds, Fs_Wnd *pWnd,
                            ULONG hwndAncestor)
{
    ULONG hwndParent;
    int   guard = 0;

    if (!pWnd) return FALSE;
    hwndParent = pWnd->GetParent();
    while (hwndParent != 0 && guard++ < F_MAX_WINDOWS) {
        if (hwndParent == hwndAncestor) return TRUE;
        pWnd = pWnds->Find(hwndParent);
        if (!pWnd) return FALSE;
        hwndParent = pWnd->GetParent();
    }
    return FALSE;
}

/*!
 * @brief Test whether a window belongs to a frame class (BMSG_FRAMEONLY).
 *
 * PM selects by the CS_FRAME class style. The server has no class
 * registry yet (Fs_ClassInfo is Phase 4), so only the built-in
 * WC_FRAME class is recognised.
 *
 * @param [in] pWnd  Candidate window.
 * @return TRUE for frame windows.
 * @retval TRUE   Class name is WC_FRAME.
 * @retval FALSE  Any other class, or class name unavailable.
 */
static BOOL WndIsFrame(Fs_Wnd *pWnd)
{
    const char *pszClass = pWnd->GetClass();

    if (!pszClass) return FALSE;
    return (strcmp(pszClass, "WC_FRAME") == 0) ? TRUE : FALSE;
}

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
        pQ->SetCreator(pHab);
        pQ->SetAssocHab(pHab);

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
        qmsg.time  = GetCurrentTimeMs();
        qmsg.ptl   = GetCurrentMousePos();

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
        Fs_Queue *pQ = pHab->GetAssocQueue();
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

        if (!pQ->GetFiltered(&qmsg, a->hwndFilter, a->msgFirst, a->msgLast,
                             &m_wnds)) {
            F_DbgCtxExitf(ctx, "0 (Get failed)");
            return 0;
        }

        /* PM: record position/time of the last retrieved message, including
         * WM_QUIT (which terminates the loop but is still retrieved). */
        pQ->RecordLastMsg(&qmsg.ptl, qmsg.time);

        /* WM_QUIT terminates the loop without being delivered to the
         * caller (EDM2 WinGetMsg: returns FALSE if WM_QUIT is
         * received). 
         * Filtering is implemented in Fs_Queue::GetFiltered:
         *   - hwndFilter matches the exact hwnd or any descendant;
         *   - msgFirst/msgLast form an inclusive range, or an inverted
         *     range when msgFirst > msgLast; 0/0 means no range filter.
         * Messages that do not match remain in the queue. 
         */
        if (qmsg.msg == WM_QUIT) {
            F_DbgCtxExitf(ctx, "0 (WM_QUIT)");
            return 0;
        }

        a->qmsg = qmsg;
        if (pcbPayload) *pcbPayload = sizeof(*a);
        F_DbgCtxExitf(ctx, "1 (hwnd=%lu, msg=0x%lx, filter=%lu, range=0x%lx..0x%lx)",
                      (unsigned long)qmsg.hwnd, (unsigned long)qmsg.msg,
                      (unsigned long)a->hwndFilter,
                      (unsigned long)a->msgFirst, (unsigned long)a->msgLast);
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
    Fs_Wnd    *pWnd;
    Fs_Hab    *pHabSend, *pHabRecv;
    Fs_Queue  *pQSend, *pQRecv;
    BOOL      bSameQueue;
    int       idxBlocked = -1;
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
    if (pDesc && F_PmTypeIsPointer(pDesc->dt1) && a->mp1 == 0) {
        if (pDesc->dir1 == RUM_IN || pDesc->dir1 == RUM_INOUT) {
            if (cbBlob1 > 0 && pBlob1 != NULL &&
                F_PmUnpackParam(pDesc->dt1, pBlob1, cbBlob1, unpackBuf1)) {
                mp1 = (MPARAM)unpackBuf1;
                bMarshalled1 = TRUE;
            }
        } else if (pDesc->dir1 == RUM_OUT) {
            memset(unpackBuf1, 0, sizeof(unpackBuf1));
            mp1 = (MPARAM)unpackBuf1;
            bMarshalled1 = TRUE;
        }
    }
    if (pDesc && F_PmTypeIsPointer(pDesc->dt2) && a->mp2 == 0) {
        if (pDesc->dir2 == RUM_IN || pDesc->dir2 == RUM_INOUT) {
            if (cbBlob2 > 0 && pBlob2 != NULL &&
                F_PmUnpackParam(pDesc->dt2, pBlob2, cbBlob2, unpackBuf2)) {
                mp2 = (MPARAM)unpackBuf2;
                bMarshalled2 = TRUE;
            }
        } else if (pDesc->dir2 == RUM_OUT) {
            memset(unpackBuf2, 0, sizeof(unpackBuf2));
            mp2 = (MPARAM)unpackBuf2;
            bMarshalled2 = TRUE;
        }
    }
    
    pHabSend = pThread->GetHab();
    pQSend   = pHabSend ? pHabSend->GetQueue() : NULL;
    pWnd     = m_wnds.Find((ULONG)a->hwnd);
    pHabRecv = pWnd ? m_habs.FindByIHab(pWnd->GetHab()) : NULL;
    pQRecv   = pHabRecv ? pHabRecv->GetQueue() : NULL;
    
    bSameQueue = (pQSend && pQRecv && pQSend == pQRecv) ? TRUE : FALSE;
    
    if (!bSameQueue && pQSend && pQRecv) {
        /* Cross-queue SendMsg: block the sender until the receiver
         * processes the message or a debugger replies via WinReplyMsg. */
        idxBlocked = AllocBlockedSend();
        if (idxBlocked >= 0) {
            m_aBlockedSends[idxBlocked].qmsg.hwnd  = a->hwnd;
            m_aBlockedSends[idxBlocked].qmsg.msg   = a->msg;
            m_aBlockedSends[idxBlocked].qmsg.mp1   = mp1;
            m_aBlockedSends[idxBlocked].qmsg.mp2   = mp2;
            m_aBlockedSends[idxBlocked].qmsg.time  = GetCurrentTimeMs();
            m_aBlockedSends[idxBlocked].qmsg.ptl   = GetCurrentMousePos();
            m_aBlockedSends[idxBlocked].hmqSender  = (HMQ)pQSend->GetHmq();
            m_aBlockedSends[idxBlocked].hmqReceiver = (HMQ)pQRecv->GetHmq();
            m_aBlockedSends[idxBlocked].mres       = 0;
            m_aBlockedSends[idxBlocked].bReplied   = FALSE;
        }
    }
    
    pHabSend->IncInSendMsg();
    MRESULT mres = m_wnds.DispatchMsg(a->hwnd, a->msg, mp1, mp2);
    pHabSend->DecInSendMsg();
    
    if (idxBlocked >= 0) {
        /* If the receiver processed the message, mres is already set.
         * If a debugger replied via WinReplyMsg, use that reply instead. */
        if (m_aBlockedSends[idxBlocked].bReplied) {
            mres = m_aBlockedSends[idxBlocked].mres;
        } else {
            m_aBlockedSends[idxBlocked].mres = mres;
            m_aBlockedSends[idxBlocked].bReplied = TRUE;
        }
        /* Wait for the reply (either from receiver or debugger). */
        if (m_aBlockedSends[idxBlocked].hevWake) {
            ULONG ulPostCount;
            DosResetEventSem(m_aBlockedSends[idxBlocked].hevWake, &ulPostCount);
            DosWaitEventSem(m_aBlockedSends[idxBlocked].hevWake, SEM_INDEFINITE_WAIT);
        }
        FreeBlockedSend(idxBlocked);
    }
    
    /* Repack INOUT/OUT parameters back into the payload buffer. */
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
        Fs_Queue *pQ = pHab ? pHab->GetAssocQueue(): NULL;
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
        ok = bRemove
             ? pQ->RemoveFiltered(&qmsg, a->hwndFilter,
                                  a->msgFirst, a->msgLast, &m_wnds)
             : pQ->PeekFiltered(&qmsg, a->hwndFilter,
                                a->msgFirst, a->msgLast, &m_wnds);
        if (!ok) {
            F_DbgCtxExitf(ctx, "0 (no matching msg, remove=%d, "
                          "filter=%lu, range=0x%lx..0x%lx)",
                          (int)bRemove, (unsigned long)a->hwndFilter,
                          (unsigned long)a->msgFirst,
                          (unsigned long)a->msgLast);
            return 0;
        }

        /* PM: peeked message counts as "retrieved", including PM_NOREMOVE. */
        pQ->RecordLastMsg(&qmsg.ptl, qmsg.time);

        /* WM_QUIT terminates the loop and is not delivered to the caller
         * (EDM2 WinPeekMsg: same contract as WinGetMsg). The filter logic
         * in PeekFiltered / RemoveFiltered honours hwndFilter, msgFirst
         * and msgLast per the OS/2 PM specification. */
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

case NWinWaitMsg: {
    /* Async: pArgs = WinWaitMsg_Args. Blocks until a message in the
     * requested range is present; the message is left in the queue. */
    PWinWaitMsg_Args a = (PWinWaitMsg_Args)pArgs;
    Fs_Hab   *pHab = pThread->GetHab();
    Fs_Queue *pQ = pHab ? pHab->GetAssocQueue(): NULL;
    BOOL      ok;
    int       ctx;

    ctx = F_DbgCtxEnterf(F_DBG_SEC_DISPATCH, F_DBG_LVL_VERBOSE,
                         "[PMSERVER] NWinWaitMsg(first=0x%lx, last=0x%lx)",
                         a ? (unsigned long)a->msgFirst : 0,
                         a ? (unsigned long)a->msgLast : 0);
    if (!a || cbArgs < sizeof(*a) || !pQ) {
        F_DbgCtxExitf(ctx, "0 (bad args or no queue)");
        return 0;
    }
    ok = pQ->WaitMsg(a->msgFirst, a->msgLast);
    F_DbgCtxExitf(ctx, "%d", ok ? 1 : 0);
    return ok ? 1 : 0;
}

case NWinPostQueueMsg: {
    /* Async: pArgs = WinPostQueueMsg_Args. The queue is addressed by
     * HMQ, not by HWND, so the owning HAB is looked up via FindByHmq. */
    PWinPostQueueMsg_Args a = (PWinPostQueueMsg_Args)pArgs;
    Fs_Hab   *pHab;
    Fs_Queue *pQ;
    QMSG      qmsg;
    BOOL      ok;
    int       ctx;

    ctx = F_DbgCtxEnterf(F_DBG_SEC_DISPATCH, F_DBG_LVL_VERBOSE,
                         "[PMSERVER] NWinPostQueueMsg(hmq=%lu, msg=0x%lx)",
                         a ? (unsigned long)a->hmq : 0,
                         a ? (unsigned long)a->msg : 0);
    if (!a || cbArgs < sizeof(*a)) {
        F_DbgCtxExitf(ctx, "0 (bad args)");
        return 0;
    }
    pHab = m_habs.FindByHmq(a->hmq);
    pQ   = pHab ? pHab->GetQueue() : NULL;
    if (!pQ) {
        F_DbgCtxExitf(ctx, "0 (hmq=%lu not found)", (unsigned long)a->hmq);
        return 0;
    }
    if (MsgHasPointerParams(a->msg)) {
        F_DbgCtxExitf(ctx, "0 (pointer params unsupported for posted msg)");
        return 0;
    }
    qmsg.hwnd  = NULLHANDLE;
    qmsg.msg   = a->msg;
    qmsg.mp1   = a->mp1;
    qmsg.mp2   = a->mp2;
    qmsg.time  = GetCurrentTimeMs();
    qmsg.ptl   = GetCurrentMousePos();
    ok = pQ->Add(&qmsg);
    F_DbgCtxExitf(ctx, "%d (iHab=%lu)", ok ? 1 : 0,
                  (unsigned long)pHab->GetIHab());
    return ok ? 1 : 0;
}

case NWinInSendMsg: {
    /* Async: pArgs = WinInSendMsg_Args. Reports whether the target
     * HAB's thread is currently inside a WinSendMsg dispatch. */
    PWinInSendMsg_Args a = (PWinInSendMsg_Args)pArgs;
    Fs_Hab *pHab;
    LONG    lDepth;
    int     ctx;

    ctx = F_DbgCtxEnterf(F_DBG_SEC_DISPATCH, F_DBG_LVL_VERBOSE,
                         "[PMSERVER] NWinInSendMsg(iHab=%lu)",
                         a ? (unsigned long)a->iHab : 0);
    if (!a || cbArgs < sizeof(*a)) {
        F_DbgCtxExitf(ctx, "0 (bad args)");
        return 0;
    }
    pHab = pThread->GetHab();
    lDepth = pHab->GetInSendMsg();
    F_DbgCtxExitf(ctx, "%d (depth=%ld)", lDepth > 0 ? 1 : 0, (long)lDepth);
    return (lDepth > 0) ? 1 : 0;
}

case NWinQueryQueueStatus: {
    PWinQueryQueueStatus_Args a = (PWinQueryQueueStatus_Args)pArgs;
    Fs_Wnd   *pWnd;
    Fs_Hab   *pHab;
    Fs_Queue *pQ;
    ULONG     fl;
    int       ctx;

    ctx = F_DbgCtxEnterf(F_DBG_SEC_DISPATCH, F_DBG_LVL_VERBOSE,
                         "[PMSERVER] NWinQueryQueueStatus(hwndDesktop=%lu)",
                         a ? (unsigned long)a->hwndDesktop : 0);
    if (!a || cbArgs < sizeof(*a)) {
        F_DbgCtxExitf(ctx, "0 (bad args)");
        return 0;
    }

    /* Per EDM2: hwndDesktop is HWND_DESKTOP (or from WinQueryDesktopWindow).
     * All windows in a thread share the same queue, so we resolve the
     * HWND -> owner window -> its HAB -> queue. */
    pWnd = m_wnds.Find((ULONG)a->hwndDesktop);
    if (!pWnd) {
        F_DbgCtxExitf(ctx, "0 (hwnd=%lu not found)",
                      (unsigned long)a->hwndDesktop);
        return 0;
    }
    pHab = m_habs.FindByIHab(pWnd->GetHab());
    if (!pHab) {
        F_DbgCtxExitf(ctx, "0 (hab for hwnd=%lu not found)",
                      (unsigned long)a->hwndDesktop);
        return 0;
    }
    pQ = pHab->GetQueue();
    fl = pQ ? pQ->QueryFlags() : 0;
    F_DbgCtxExitf(ctx, "0x%lx", (unsigned long)fl);
    return fl;
}


    case NWinQueryMsgPos: {
        /* Async: pArgs = WinQueryMsgPos_Args. Returns TRUE and writes
         * ptl out; returns FALSE if no message has been retrieved yet. */
        PWinQueryMsgPos_Args a = (PWinQueryMsgPos_Args)pArgs;
        Fs_Hab   *pHab;
        Fs_Queue *pQ;
        int       ctx;

        ctx = F_DbgCtxEnterf(F_DBG_SEC_DISPATCH, F_DBG_LVL_VERBOSE,
                             "[PMSERVER] NWinQueryMsgPos(iHab=%lu)",
                             a ? (unsigned long)a->iHab : 0);
        if (!a || cbArgs < sizeof(*a)) {
            F_DbgCtxExitf(ctx, "0 (bad args)");
            return 0;
        }
        pHab = pThread->GetHab();
        pQ   = pHab ? pHab->GetQueue() : NULL;
        if (!pQ || !pQ->HasLastMsg()) {
            F_DbgCtxExitf(ctx, "0 (no last message)");
            return 0;
        }
        a->ptl = pQ->GetLastMsgPos();
        if (pcbPayload) *pcbPayload = sizeof(*a);
        F_DbgCtxExitf(ctx, "1 (x=%ld, y=%ld)",
                      (long)a->ptl.x, (long)a->ptl.y);
        return 1;
    }

    case NWinQueryMsgTime: {
        /* Async: pArgs = WinQueryMsgTime_Args. Returns the time via
         * ulResult; 0 when no message has been retrieved yet. */
        PWinQueryMsgTime_Args a = (PWinQueryMsgTime_Args)pArgs;
        Fs_Hab   *pHab;
        Fs_Queue *pQ;
        ULONG     t;
        int       ctx;

        ctx = F_DbgCtxEnterf(F_DBG_SEC_DISPATCH, F_DBG_LVL_VERBOSE,
                             "[PMSERVER] NWinQueryMsgTime(iHab=%lu)",
                             a ? (unsigned long)a->iHab : 0);
        if (!a || cbArgs < sizeof(*a)) {
            F_DbgCtxExitf(ctx, "0 (bad args)");
            return 0;
        }
        pHab = pThread->GetHab();
        pQ   = pHab ? pHab->GetQueue() : NULL;
        
        t = (pQ && pQ->HasLastMsg()) ? pQ->GetLastMsgTime() : 0;
        F_DbgCtxExitf(ctx, "%lu", (unsigned long)t);
        return t;
    }

case NWinQueryQueueInfo: {
    /* Async: pArgs = WinQueryQueueInfo_Args; reply = raw MQINFO. */
    PWinQueryQueueInfo_Args a = (PWinQueryQueueInfo_Args)pArgs;
    Fs_Hab    *pHab;
    Fs_Queue  *pQ;
    MQINFO     mqi;
    ULONG      cbOut;
    int        ctx;

    ctx = F_DbgCtxEnterf(F_DBG_SEC_DISPATCH, F_DBG_LVL_VERBOSE,
                         "[PMSERVER] NWinQueryQueueInfo(hmq=%lu, cbCopy=%lu)",
                         a ? (unsigned long)a->hmq : 0,
                         a ? (unsigned long)a->cbCopy : 0);
    if (!a || cbArgs < sizeof(*a)) {
        F_DbgCtxExitf(ctx, "0 (bad args)");
        return 0;
    }
    pHab = m_habs.FindByHmq(a->hmq);
    pQ   = pHab ? pHab->GetQueue() : NULL;
    if (!pQ) {
        F_DbgCtxExitf(ctx, "0 (hmq=%lu not found)", (unsigned long)a->hmq);
        return 0;
    }
    memset(&mqi, 0, sizeof(mqi));
    mqi.cb        = sizeof(MQINFO);
    /* No client PID on the wire: idClient is the process identity. */
    mqi.pid       = pHab->GetIdClient();
    mqi.tid       = pHab->GetTid();
    mqi.cmsgs     = (ULONG)pQ->QueryStatus();
    mqi.pReserved = NULL;

    cbOut = (a->cbCopy < sizeof(MQINFO)) ? a->cbCopy : (ULONG)sizeof(MQINFO);
    if (cbOut > cbArgs) cbOut = cbArgs;
    memcpy(pArgs, &mqi, cbOut);
    if (pcbPayload) *pcbPayload = cbOut;
    F_DbgCtxExitf(ctx, "1 (tid=%lu, cmsgs=%lu, cbOut=%lu)",
                  (unsigned long)mqi.tid, (unsigned long)mqi.cmsgs,
                  (unsigned long)cbOut);
    return 1;
}

case NWinCancelShutdown: {
    /* Async: pArgs = WinCancelShutdown_Args. Queue-level flag. */
    PWinCancelShutdown_Args a = (PWinCancelShutdown_Args)pArgs;
    Fs_Hab   *pHab;
    Fs_Queue *pQ;
    int       ctx;

    ctx = F_DbgCtxEnterf(F_DBG_SEC_DISPATCH, F_DBG_LVL_VERBOSE,
                         "[PMSERVER] NWinCancelShutdown(hmq=%lu, fCancel=%d)",
                         a ? (unsigned long)a->hmq : 0,
                         a ? (int)a->fCancel : 0);
    if (!a || cbArgs < sizeof(*a)) {
        F_DbgCtxExitf(ctx, "0 (bad args)");
        return 0;
    }
    pHab = m_habs.FindByHmq(a->hmq);
    pQ   = pHab ? pHab->GetQueue() : NULL;
    if (!pQ) {
        F_DbgCtxExitf(ctx, "0 (hmq=%lu not found)", (unsigned long)a->hmq);
        return 0;
    }
    pQ->SetCancelShutdown(a->fCancel ? TRUE : FALSE);
    F_DbgCtxExitf(ctx, "1");
    return 1;
}

case NWinSetMsgMode: {
    /* Async: [WinSetMsgMode_Args fixed][cbClass bytes][LONG lMode].
     * lMode follows the variable class name, so it is read by offset. */
    PWinSetMsgMode_Args a = (PWinSetMsgMode_Args)pArgs;
    Fs_Hab *pHab = pThread->GetHab();
    char    szClass[32];
    ULONG   offMode;
    LONG    lMode;
    int     ctx;
    ULONG offClass;

    ctx = F_DbgCtxEnterf(F_DBG_SEC_DISPATCH, F_DBG_LVL_VERBOSE,
                         "[PMSERVER] NWinSetMsgMode(cbClass=%lu)",
                         a ? (unsigned long)a->cbClass : 0);
    offClass = sizeof(ULONG) * 2;
    if (!a || cbArgs < offClass) {
        F_DbgCtxExitf(ctx, "0 (bad args)");
        return 0;
    }
    if (a->cbClass >= sizeof(szClass)) {
        F_DbgCtxExitf(ctx, "0 (class name too long)");
        return 0;
    }
    offMode = offClass + a->cbClass;
    if (offMode + sizeof(LONG) > cbArgs) {
        F_DbgCtxExitf(ctx, "0 (truncated payload)");
        return 0;
    }
    if (a->cbClass) memcpy(szClass, pArgs + offClass, a->cbClass);
    szClass[a->cbClass] = '\0';
    memcpy(&lMode, pArgs + offMode, sizeof(LONG));

    /* The class name is accepted but not keyed: the server has no
     * class registry yet, so the mode is stored per HAB. */
    pHab->SetMsgMode(lMode);
    F_DbgCtxExitf(ctx, "1 (class=%s, mode=%ld)", szClass, (long)lMode);
    return 1;
}

case NWinSetSynchroMode: {
    /* Async: pArgs = WinSetSynchroMode_Args (two fixed fields). */
    PWinSetSynchroMode_Args a = (PWinSetSynchroMode_Args)pArgs;
    Fs_Hab *pHab = pThread->GetHab();
    int     ctx;

    ctx = F_DbgCtxEnterf(F_DBG_SEC_DISPATCH, F_DBG_LVL_VERBOSE,
                         "[PMSERVER] NWinSetSynchroMode(mode=%ld)",
                         a ? (long)a->lMode : 0);
    if (!a || cbArgs < sizeof(*a)) {
        F_DbgCtxExitf(ctx, "0 (bad args)");
        return 0;
    }
    pHab->SetSynchroMode(a->lMode);
    F_DbgCtxExitf(ctx, "1");
    return 1;
}

case NWinSetMsgInterest: {
    /* Async: pArgs = WinSetMsgInterest_Args. Stored on the HAB,
     * keyed by HWND; the window must belong to the caller. */
    PWinSetMsgInterest_Args a = (PWinSetMsgInterest_Args)pArgs;
    Fs_Hab *pHab = pThread->GetHab();
    Fs_Wnd *pWnd;
    BOOL    ok;
    int     ctx;

    ctx = F_DbgCtxEnterf(F_DBG_SEC_DISPATCH, F_DBG_LVL_VERBOSE,
                         "[PMSERVER] NWinSetMsgInterest(hwnd=%lu, "
                         "ulClass=0x%lx, lInterest=%ld)",
                         a ? (unsigned long)a->hwnd : 0,
                         a ? (unsigned long)a->ulClass : 0,
                         a ? (long)a->lInterest : 0);
    if (!a || cbArgs < sizeof(*a)) {
        F_DbgCtxExitf(ctx, "0 (bad args)");
        return 0;
    }
    pWnd = m_wnds.Find((ULONG)a->hwnd);
    if (!pWnd || !pWnd->IsUsed()) {
        F_DbgCtxExitf(ctx, "0 (hwnd=%lu not owned by caller)",
                      (unsigned long)a->hwnd);
        return 0;
    }
    ok = pHab->SetWndInterest(a->hwnd, a->ulClass, a->lInterest);
    F_DbgCtxExitf(ctx, "%d", ok ? 1 : 0);
    return ok ? 1 : 0;
}

case NWinBroadcastMsg: {
/* Async: pArgs = WinBroadcastMsg_Args, optionally followed by
* [cbBlob1][blob1][cbBlob2][blob2] when BMSG_SEND is selected
* (same layout as NWinSendMsg). */
PWinBroadcastMsg_Args a = (PWinBroadcastMsg_Args)pArgs;
const FS_MSGDESC *pDesc;
Fs_Wnd *pWnd;
MPARAM  mp1, mp2;
BYTE    unpackBuf1[F_PM_MAX_MARSHAL];
BYTE    unpackBuf2[F_PM_MAX_MARSHAL];
BOOL    bMarshalled1 = FALSE, bMarshalled2 = FALSE;
BOOL    bSend, bPostQueue, bDescendants, bFrameOnly;
BOOL    bOk = TRUE;
ULONG   off, cbBlob1 = 0, cbBlob2 = 0;
PBYTE   pBlob1 = NULL, pBlob2 = NULL;
ULONG   cbReply = 0, cbOut1 = 0, cbOut2 = 0;
PBYTE   pOut = NULL;
int     i, nTarget = 0;
int     ctx;
ctx = F_DbgCtxEnterf(F_DBG_SEC_DISPATCH, F_DBG_LVL_VERBOSE,
                      "[PMSERVER] NWinBroadcastMsg(hwnd=%lu, "
                      "msg=0x%lx, fl=0x%lx)",
                      a ? (unsigned long)a->hwnd : 0,
                      a ? (unsigned long)a->msg : 0,
                      a ? (unsigned long)a->fl : 0);
 if (!a || cbArgs < sizeof(*a)) {
     F_DbgCtxExitf(ctx, "0 (bad args)");
     return 0;
 }
 bSend        = (a->fl & BMSG_SEND)        ? TRUE : FALSE;
 bPostQueue   = (a->fl & BMSG_POSTQUEUE)   ? TRUE : FALSE;
 bDescendants = (a->fl & BMSG_DESCENDANTS) ? TRUE : FALSE;
 bFrameOnly   = (a->fl & BMSG_FRAMEONLY)   ? TRUE : FALSE;
 /* EDM2: BMSG_POST / BMSG_SEND / BMSG_POSTQUEUE are mutually
  * exclusive. BMSG_POST is 0, so only the two non-zero bits
  * can conflict. */
 if (bSend && bPostQueue) {
     F_DbgCtxExitf(ctx, "0 (SEND and POSTQUEUE are exclusive)");
     return 0;
 }
 F_PmTypeInit();
 pDesc = F_PmTypeFindMsg(a->msg);
 mp1   = a->mp1;
 mp2   = a->mp2;
 if (!bSend && MsgHasPointerParams(a->msg)) {
     F_DbgCtxExitf(ctx, "0 (pointer params unsupported for posted msg)");
     return 0;
 }
 off = sizeof(*a);
 if (bSend) {
     if (off + sizeof(ULONG) <= cbArgs) {
         cbBlob1 = *(ULONG *)(pArgs + off);
         off += sizeof(ULONG);
         if (cbBlob1 > 0 && off + cbBlob1 <= cbArgs) {
             pBlob1 = pArgs + off;
             off += cbBlob1;
         }
     }
     if (off + sizeof(ULONG) <= cbArgs) {
         cbBlob2 = *(ULONG *)(pArgs + off);
         off += sizeof(ULONG);
         if (cbBlob2 > 0 && off + cbBlob2 <= cbArgs) {
             pBlob2 = pArgs + off;
             off += cbBlob2;
         }
     }
     if (pDesc && F_PmTypeIsPointer(pDesc->dt1) && a->mp1 == 0) {
         if (pDesc->dir1 == RUM_IN || pDesc->dir1 == RUM_INOUT) {
             if (cbBlob1 > 0 && pBlob1 != NULL &&
                 F_PmUnpackParam(pDesc->dt1, pBlob1, cbBlob1, unpackBuf1)) {
                 mp1 = (MPARAM)unpackBuf1;
                 bMarshalled1 = TRUE;
             }
         } else if (pDesc->dir1 == RUM_OUT) {
             memset(unpackBuf1, 0, sizeof(unpackBuf1));
             mp1 = (MPARAM)unpackBuf1;
             bMarshalled1 = TRUE;
         }
     }
     if (pDesc && F_PmTypeIsPointer(pDesc->dt2) && a->mp2 == 0) {
         if (pDesc->dir2 == RUM_IN || pDesc->dir2 == RUM_INOUT) {
             if (cbBlob2 > 0 && pBlob2 != NULL &&
                 F_PmUnpackParam(pDesc->dt2, pBlob2, cbBlob2, unpackBuf2)) {
                 mp2 = (MPARAM)unpackBuf2;
                 bMarshalled2 = TRUE;
             }
         } else if (pDesc->dir2 == RUM_OUT) {
             memset(unpackBuf2, 0, sizeof(unpackBuf2));
             mp2 = (MPARAM)unpackBuf2;
             bMarshalled2 = TRUE;
         }
     }
 }
 if (bPostQueue) {
     /* EDM2: post to every thread that has a message queue;
      * the QMSG hwnd field is NULLHANDLE. hwndParent, scope and
      * FRAMEONLY do not apply to this mode. */
     QMSG qmsg;
     qmsg.hwnd  = NULLHANDLE;
     qmsg.msg   = a->msg;
     qmsg.mp1   = mp1;
     qmsg.mp2   = mp2;
     qmsg.time  = GetCurrentTimeMs();
     qmsg.ptl   = GetCurrentMousePos();
     for (i = 0; i < m_habs.Capacity(); i++) {
         Fs_Hab   *pHab = m_habs.GetByIndex(i);
         Fs_Queue *pQ;
         if (!pHab || !pHab->IsUsed()) continue;
         pQ = pHab->GetQueue();
         if (!pQ) continue;
         if (!pQ->Add(&qmsg)) bOk = FALSE;
         nTarget++;
     }
 } else {
     /* EDM2: immediate children of hwndParent, or all descendants
      * when BMSG_DESCENDANTS is set. Delivery order is registry
      * slot order. */
     for (i = 0; i < F_MAX_WINDOWS; i++) {
         BOOL bTarget;
         pWnd = m_wnds.GetByIndex(i);
         if (!pWnd || !pWnd->IsUsed()) continue;
         if (pWnd->GetHwnd() == (ULONG)a->hwnd) continue;
         if (bFrameOnly && !WndIsFrame(pWnd)) continue;
         bTarget = bDescendants
                 ? WndIsDescendant(&m_wnds, pWnd, (ULONG)a->hwnd)
                 : ((pWnd->GetParent() == (ULONG)a->hwnd) ? TRUE : FALSE);
         if (!bTarget) continue;
         if (bSend)
             m_wnds.DispatchMsg((HWND)pWnd->GetHwnd(), a->msg, mp1, mp2);
         else if (!m_wnds.PostMsg(pWnd->GetHwnd(), a->msg, mp1, mp2))
             bOk = FALSE;
         nTarget++;
     }
 }
 /* Reply layout mirrors NWinSendMsg so the client unpacks
  * INOUT/OUT parameters with the same code path. Posted delivery
  * carries no blobs: cbArgs == sizeof(*a), so nothing is written
  * back and pcbPayload stays 0. */
 if (bSend) {
     cbReply = sizeof(*a);
     pOut    = pArgs + sizeof(*a);
     if (bMarshalled1 && pDesc &&
         (pDesc->dir1 == RUM_INOUT || pDesc->dir1 == RUM_OUT)) {
         ULONG maxBlob1 = cbArgs - sizeof(*a) - sizeof(ULONG) * 2;
         if (bMarshalled2 && pDesc &&
             (pDesc->dir2 == RUM_INOUT || pDesc->dir2 == RUM_OUT) &&
             maxBlob1 > F_PM_MAX_MARSHAL)
             maxBlob1 -= F_PM_MAX_MARSHAL;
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
     cbReply += sizeof(ULONG) + cbOut2;
     if (pcbPayload) *pcbPayload = cbReply;
 }
 F_DbgCtxExitf(ctx, "%d (%d targets, send=%d, postqueue=%d)",
               bOk ? 1 : 0, nTarget, bSend ? 1 : 0, bPostQueue ? 1 : 0);
 return bOk ? 1 : 0;
}

case NWinSetClassMsgInterest: {
/* Async: [iHab][cbClass][class bytes][ULONG ulClass][LONG lInterest].
* ulClass/lInterest follow the variable class name, so they are
* read by offset, not as struct fields. */
PWinSetClassMsgInterest_Args a = (PWinSetClassMsgInterest_Args)pArgs;
Fs_Hab *pHab = pThread->GetHab();
char    szClass[32];
ULONG   offClass, offTail, ulClass;
LONG    lInterest;
BOOL    ok;
int     ctx;

ctx = F_DbgCtxEnterf(F_DBG_SEC_DISPATCH, F_DBG_LVL_VERBOSE,
                     "[PMSERVER] NWinSetClassMsgInterest(cbClass=%lu)",
                     a ? (unsigned long)a->cbClass : 0);

/* iHab + cbClass are the only fixed fields before szClass. */
offClass = sizeof(ULONG) * 2;
if (!a || cbArgs < offClass) {
    F_DbgCtxExitf(ctx, "0 (bad args)");
    return 0;
}
if (a->cbClass == 0 || a->cbClass >= sizeof(szClass)) {
    F_DbgCtxExitf(ctx, "0 (bad class name length)");
    return 0;
}
offTail = offClass + a->cbClass;
if (offTail + sizeof(ULONG) + sizeof(LONG) > cbArgs) {
    F_DbgCtxExitf(ctx, "0 (truncated payload)");
    return 0;
}
memcpy(szClass, pArgs + offClass, a->cbClass);
szClass[a->cbClass] = '\0';
memcpy(&ulClass,   pArgs + offTail,                 sizeof(ULONG));
memcpy(&lInterest, pArgs + offTail + sizeof(ULONG), sizeof(LONG));

ok = pHab->SetClsInterest(szClass, ulClass, lInterest);
F_DbgCtxExitf(ctx, "%d (class=%s, ulClass=0x%lx, lInterest=%ld)",
              ok ? 1 : 0, szClass, (unsigned long)ulClass,
              (long)lInterest);
return ok ? 1 : 0;
}

case NWinWakeThread: {
    /* Async: pArgs = WinWakeThread_Args. Wake a thread blocked in
     * WinGetMsg / WinWaitMsg on the given queue so a DosPtrace STOP
     * can be processed. The blocked call returns FALSE. */
    PWinWakeThread_Args a = (PWinWakeThread_Args)pArgs;
    Fs_Hab   *pHab;
    Fs_Queue *pQ;
    BOOL      ok;
    int       ctx;
    ctx = F_DbgCtxEnterf(F_DBG_SEC_DISPATCH, F_DBG_LVL_VERBOSE,
                         "[PMSERVER] NWinWakeThread(hmq=%lu)",
                         a ? (unsigned long)a->hmq : 0);
    if (!a || cbArgs < sizeof(*a)) {
        F_DbgCtxExitf(ctx, "0 (bad args)");
        return 0;
    }
    pHab = m_habs.FindByHmq(a->hmq);
    pQ   = pHab ? pHab->GetQueue() : NULL;
    if (!pQ) {
        F_DbgCtxExitf(ctx, "0 (hmq=%lu not found)",
                      (unsigned long)a->hmq);
        return 0;
    }
    ok = pQ->Wake();
    F_DbgCtxExitf(ctx, "%d", ok ? 1 : 0);
    return ok ? 1 : 0;
}

case NWinQueueFromID: {
    /* Async: pArgs = WinQueueFromID_Args. Returns the queue
     * created by the target thread; associations are ignored. */
    PWinQueueFromID_Args a = (PWinQueueFromID_Args)pArgs;
    Fs_Hab   *pHab;
    Fs_Queue *pQ;
    ULONG     hmq;
    int       ctx;
    ctx = F_DbgCtxEnterf(F_DBG_SEC_DISPATCH, F_DBG_LVL_VERBOSE,
                         "[PMSERVER] NWinQueueFromID(pid=%lu, tid=%lu)",
                         a ? (unsigned long)a->pid : 0,
                         a ? (unsigned long)a->tid : 0);
    if (!a || cbArgs < sizeof(*a)) {
        F_DbgCtxExitf(ctx, "0 (bad args)");
        return 0;
    }
    pHab = m_habs.FindByPidTid(a->pid, a->tid);
    pQ   = pHab ? pHab->GetQueue() : NULL;
    hmq  = pQ ? pQ->GetHmq() : 0;
    F_DbgCtxExitf(ctx, "%lu", (unsigned long)hmq);
    return hmq;
}

case NWinThreadAssocQueue: {
    /* Async: pArgs = WinThreadAssocQueue_Args. Associate the
     * calling thread with a foreign queue (debug use). hmq == 0
     * disassociates and returns the thread to its own queue. */
    PWinThreadAssocQueue_Args a = (PWinThreadAssocQueue_Args)pArgs;
    Fs_Hab   *pHab;
    Fs_Queue *pOwn;
    Fs_Queue *pCur;
    Fs_Queue *pTarget;
    int       ctx;
    ctx = F_DbgCtxEnterf(F_DBG_SEC_DISPATCH, F_DBG_LVL_VERBOSE,
                         "[PMSERVER] NWinThreadAssocQueue(hmq=%lu)",
                         a ? (unsigned long)a->hmq : 0);
    if (!a || cbArgs < sizeof(*a)) {
        F_DbgCtxExitf(ctx, "0 (bad args)");
        return 0;
    }
    pHab = pThread->GetHab();
    pOwn = pHab->GetQueue();
    if (!pOwn) {
        F_DbgCtxExitf(ctx, "0 (caller has no queue)");
        return 0;
    }

    if (a->hmq == 0) {
        /* Disassociate: release the foreign queue, return to own. */
        pCur = pHab->GetAssocQueue();
        if (pCur != pOwn) {
            pCur->SetAssocHab(NULL);
            if (pCur->GetCreator() &&
                pCur->GetCreator()->GetAssocQueue() == pCur)
                pCur->SetAssocHab(pCur->GetCreator());
        }
        if (pOwn->GetAssocHab() == NULL ||
            pOwn->GetAssocHab() == pHab)
            pOwn->SetAssocHab(pHab);
        pHab->SetAssocQueue(pOwn);
        F_DbgCtxExitf(ctx, "1 (disassociated)");
        return 1;
    }

    pTarget = NULL;
    pHab    = m_habs.FindByHmq(a->hmq);
    pTarget = pHab ? pHab->GetQueue() : NULL;
    if (!pTarget) {
        F_DbgCtxExitf(ctx, "0 (hmq=%lu not found)",
                      (unsigned long)a->hmq);
        return 0;
    }

    /* Release the previous foreign queue if any. */
    pCur = pThread->GetHab()->GetAssocQueue();
    if (pCur != pThread->GetHab()->GetQueue() &&
        pCur != pTarget)
        pCur->SetAssocHab(NULL);

    /* Occupy the target: only the creator cannot be displaced. */
    if (pTarget->GetAssocHab() != NULL &&
        pTarget->GetAssocHab() != pThread->GetHab()) {
        if (pTarget->GetAssocHab() == pTarget->GetCreator()) {
            F_DbgCtxExitf(ctx, "0 (occupied by creator)");
            return 0;
        }
        pTarget->GetAssocHab()->SetAssocQueue(
            pTarget->GetAssocHab()->GetQueue());
    }
    pTarget->SetAssocHab(pThread->GetHab());
    pThread->GetHab()->SetAssocQueue(pTarget);
    F_DbgCtxExitf(ctx, "1 (associated hmq=%lu)",
                  (unsigned long)a->hmq);
    return 1;
}

case NWinQuerySendMsg: {
    /* Async: pArgs = WinQuerySendMsg_Args. Find the first blocked
     * WinSendMsg matching the criteria and return its QMSG. */
    PWinQuerySendMsg_Args a = (PWinQuerySendMsg_Args)pArgs;
    int idx;
    HMQ hmqFound = NULLHANDLE;
    int ctx;
    ctx = F_DbgCtxEnterf(F_DBG_SEC_DISPATCH, F_DBG_LVL_VERBOSE,
                         "[PMSERVER] NWinQuerySendMsg(hmqSender=%lu, "
                         "hmqReceiver=%lu)",
                         a ? (unsigned long)a->hmqSender : 0,
                         a ? (unsigned long)a->hmqReceiver : 0);
    if (!a || cbArgs < sizeof(*a)) {
        F_DbgCtxExitf(ctx, "0 (bad args)");
        return 0;
    }
    if (a->hmqSender == 0 && a->hmqReceiver == 0) {
        F_DbgCtxExitf(ctx, "0 (both hmq NULL)");
        return 0;
    }
    idx = FindBlockedSend(a->hmqSender, a->hmqReceiver);
    if (idx < 0) {
        F_DbgCtxExitf(ctx, "0 (no blocked send found)");
        return 0;
    }
    a->qmsg = m_aBlockedSends[idx].qmsg;
    hmqFound = m_aBlockedSends[idx].hmqSender;
    if (pcbPayload) *pcbPayload = sizeof(*a);
    F_DbgCtxExitf(ctx, "%lu (hmqSender=%lu, msg=0x%lx)",
                  (unsigned long)hmqFound,
                  (unsigned long)m_aBlockedSends[idx].hmqSender,
                  (unsigned long)m_aBlockedSends[idx].qmsg.msg);
    return (ULONG)hmqFound;
}

case NWinReplyMsg: {
    /* Async: pArgs = WinReplyMsg_Args. Reply to a blocked WinSendMsg
     * and wake the sender thread. */
    PWinReplyMsg_Args a = (PWinReplyMsg_Args)pArgs;
    int idx;
    int ctx;
    ctx = F_DbgCtxEnterf(F_DBG_SEC_DISPATCH, F_DBG_LVL_VERBOSE,
                         "[PMSERVER] NWinReplyMsg(hmqSender=%lu, "
                         "hmqReceiver=%lu, mres=0x%lx)",
                         a ? (unsigned long)a->hmqSender : 0,
                         a ? (unsigned long)a->hmqReceiver : 0,
                         a ? (unsigned long)a->mres : 0);
    if (!a || cbArgs < sizeof(*a)) {
        F_DbgCtxExitf(ctx, "0 (bad args)");
        return 0;
    }
    if (a->hmqSender == 0 && a->hmqReceiver == 0) {
        F_DbgCtxExitf(ctx, "0 (both hmq NULL)");
        return 0;
    }
    idx = FindBlockedSend(a->hmqSender, a->hmqReceiver);
    if (idx < 0) {
        F_DbgCtxExitf(ctx, "0 (no blocked send found)");
        return 0;
    }
    m_aBlockedSends[idx].mres = a->mres;
    m_aBlockedSends[idx].bReplied = TRUE;
    if (m_aBlockedSends[idx].hevWake) {
        DosPostEventSem(m_aBlockedSends[idx].hevWake);
    }
    F_DbgCtxExitf(ctx, "1 (replied to hmqSender=%lu)",
                  (unsigned long)m_aBlockedSends[idx].hmqSender);
    return 1;
}
    default:
        return 0;
    }
}
