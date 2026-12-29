/*!
 * @file Fs_queue.cpp
 * @brief Fs_Queue implementation.
 */
#include <string.h>

#include "pmserver.hpp"

/*!
 * @brief Allocate the buffer, mutex and event semaphore.
 * @param [in] iHab  Owning anchor block id.
 * @param [in] hmq   Server-assigned HMQ.
 * @return Nothing (constructor).
 */
Fs_Queue::Fs_Queue(ULONG iHab, ULONG hmq)
    : m_hHab(iHab), m_hmq(hmq),
      m_pQueue(NULL), m_cbQueue(0), m_lLength(0),
      m_hmtx(NULL), m_hevMsg(NULL), m_fCancelShutdown(FALSE)
{
    m_fHasLastMsg = FALSE;
    m_ptlLast.x   = 0;
    m_ptlLast.y   = 0;
    m_timeLast    = 0;
    m_fWakeRequested = FALSE;
    m_pAssocHab = NULL;
    m_pCreator  = NULL;

    if (DosCreateMutexSem(NULL, &m_hmtx, 0, FALSE) != 0) {
        F_DbgPrint(F_DBG_SEC_FS_SERVER, F_DBG_LVL_ERROR,
                   "[QUEUE] ERROR: DosCreateMutexSem failed");
        m_hmtx = NULL;
    }
    if (DosCreateEventSem(NULL, &m_hevMsg, 0, FALSE) != 0) {
        F_DbgPrint(F_DBG_SEC_FS_SERVER, F_DBG_LVL_ERROR,
                   "[QUEUE] ERROR: DosCreateEventSem failed");
        m_hevMsg = NULL;
    }
}

/*!
 * @brief Free the buffer, close the mutex and the semaphore.
 * @return Nothing (destructor).
 */
Fs_Queue::~Fs_Queue()
{
    if (m_pQueue) { DosFreeMem(m_pQueue);       m_pQueue = NULL; }
    if (m_hmtx)   { DosCloseMutexSem(m_hmtx);   m_hmtx   = NULL; }
    if (m_hevMsg) { DosCloseEventSem(m_hevMsg); m_hevMsg = NULL; }
    m_cbQueue = 0;
    m_lLength = 0;
}

/*!
 * @brief Acquire the queue mutex (no-op if it was not created).
 */
void Fs_Queue::Lock()
{
    if (m_hmtx) DosRequestMutexSem(m_hmtx, SEM_INDEFINITE_WAIT);
}

/*!
 * @brief Release the queue mutex (no-op if it was not created).
 */
void Fs_Queue::Unlock()
{
    if (m_hmtx) DosReleaseMutexSem(m_hmtx);
}

/*!
 * @brief Grow the buffer; returns FALSE on OOM.
 * @return TRUE on success, FALSE on allocation failure.
 * @retval TRUE   Buffer reallocated (or already large enough).
 * @retval FALSE  DosAllocMem failed.
 */
BOOL Fs_Queue::Grow()
{
    PVOID pvNew = NULL;
    LONG  cbNew = m_cbQueue ? m_cbQueue * 2 : F_QUEUE_INITIAL_SIZE;

    if (DosAllocMem(&pvNew, (ULONG)cbNew * (ULONG)sizeof(QMSG),
                    PAG_COMMIT | PAG_READ | PAG_WRITE) != 0)
        return FALSE;
    if (m_pQueue && m_lLength > 0)
        memcpy(pvNew, m_pQueue, (ULONG)m_lLength * (ULONG)sizeof(QMSG));
    if (m_pQueue) DosFreeMem(m_pQueue);
    m_pQueue  = (PQMSG)pvNew;
    m_cbQueue = cbNew;
    return TRUE;
}

/*!
 * @brief Test a message id against a WinGetMsg/PeekMsg range filter.
 * @param [in] msg       Message identifier.
 * @param [in] msgFirst  First id of the range (0 with msgLast 0 = all).
 * @param [in] msgLast   Last id of the range.
 * @return TRUE if the message passes the range filter.
 * @retval TRUE   Inside the range, or range is 0..0, or inverted and outside.
 * @retval FALSE  Outside the range (or inside an inverted range).
 */
static BOOL MsgPassesRange(ULONG msg, ULONG msgFirst, ULONG msgLast)
{
    if (msgFirst == 0 && msgLast == 0) return TRUE;
    if (msgFirst <= msgLast)
        return (msg >= msgFirst && msg <= msgLast) ? TRUE : FALSE;
    /* Inverted range: everything except (msgLast, msgFirst). */
    return (msg < msgFirst || msg > msgLast) ? TRUE : FALSE;
}

/*!
 * @brief Test a message's hwnd against the WinGetMsg/PeekMsg hwnd filter.
 * @param [in] pWnds       Window registry.
 * @param [in] msgHwnd     Hwnd of the queued message.
 * @param [in] hwndFilter  Filter hwnd from the caller.
 * @return TRUE if the message passes the hwnd filter.
 * @retval TRUE   hwndFilter is NULLHANDLE, or matches exactly,
 *                or is an ancestor of msgHwnd.
 * @retval FALSE  Does not match and not a descendant.
 */
static BOOL MsgPassesHwndFilter(Fs_WndList *pWnds,
                                HWND msgHwnd, HWND hwndFilter)
{
    if (hwndFilter == NULLHANDLE) return TRUE;
    if (msgHwnd == hwndFilter) return TRUE;
    if (!pWnds) return FALSE;
    return pWnds->IsDescendant((ULONG)msgHwnd, (ULONG)hwndFilter);
}

/*!
 * @brief Return the OS/2 PM message priority rank (1 = highest, 8 = lowest).
 *
 * Matches EDM2 PMGuide - Messages and Message Queues ("Message Priorities"):
 *   1: WM_SEM1
 *   2: Posted messages (WinPostMsg / WinPostQueueMsg, including WM_QUIT)
 *   3: Keyboard / mouse input (WM_CHAR, WM_MOUSEMOVE, WM_BUTTON*)
 *   4: WM_SEM2
 *   5: WM_PAINT
 *   6: WM_SEM3
 *   7: WM_TIMER
 *   8: WM_SEM4
 */
static int MsgPriority(ULONG msg)
{
    if (msg == WM_SEM1)  return 1;
    if (msg == WM_SEM2)  return 4;
    if (msg == WM_PAINT) return 5;
    if (msg == WM_SEM3)  return 6;
    if (msg == WM_TIMER) return 7;
    if (msg == WM_SEM4)  return 8;
    if (msg == WM_CHAR || msg == WM_MOUSEMOVE ||
        (msg >= WM_BUTTON1DOWN && msg <= WM_BUTTON3DBLCLK))
        return 3;
    return 2;
}

/*!
 * @brief Find the index of the first message matching filters.
 *
 * Must be called while holding the queue lock. Returns -1 when no
 * message matches. Honours OS/2 PM message priority levels (1..8)
 * and FIFO order within the same priority level.
 *
 * @param [in] hwndFilter  Window filter (NULLHANDLE for any).
 * @param [in] msgFirst    First message id of the range.
 * @param [in] msgLast     Last message id of the range.
 * @param [in] pWnds       Window registry for descendant checks.
 * @return Index in m_pQueue[], or -1 if no message matches.
 */
int Fs_Queue::FindMatchingIndex(HWND hwndFilter,
                                ULONG msgFirst, ULONG msgLast,
                                Fs_WndList *pWnds)
{
    int i = 0;
    int bestIdx  = -1;
    int bestPrio = 99;

    if (!m_pQueue) return -1;
    while (i < m_lLength) {
        int prio;
        if (pWnds && m_pQueue[i].hwnd != NULLHANDLE &&
            pWnds->Find((ULONG)m_pQueue[i].hwnd) == NULL) {
            if (i < m_lLength - 1) {
                memmove(&m_pQueue[i], &m_pQueue[i + 1],
                        (ULONG)(m_lLength - 1 - i) * (ULONG)sizeof(QMSG));
            }
            m_lLength--;
            continue;
        }
        if (!MsgPassesRange(m_pQueue[i].msg, msgFirst, msgLast))
            { i++; continue; }
        if (!MsgPassesHwndFilter(pWnds, m_pQueue[i].hwnd, hwndFilter))
            { i++; continue; }
        prio = MsgPriority(m_pQueue[i].msg);
        if (prio < bestPrio) {
            bestPrio = prio;
            bestIdx  = i;
            if (bestPrio == 1) break;
        }
        i++;
    }
    if (m_lLength == 0 && m_hevMsg)
        DosResetEventSem(m_hevMsg, NULL);
    return bestIdx;
}

/*!
 * @brief Copy the first message matching filters (WinPeekMsg PM_NOREMOVE).
 * @param [out] pmsg        Receives the copied message.
 * @param [in]  hwndFilter  Window filter (NULLHANDLE for any).
 * @param [in]  msgFirst    First message id of the range.
 * @param [in]  msgLast     Last message id of the range.
 * @param [in]  pWnds       Window registry for descendant checks.
 * @return TRUE if a matching message was found and copied.
 * @retval TRUE   Message copied; queue unchanged.
 * @retval FALSE  No matching message, pmsg is NULL, or queue empty.
 */
BOOL Fs_Queue::PeekFiltered(PQMSG pmsg, HWND hwndFilter,
                            ULONG msgFirst, ULONG msgLast,
                            Fs_WndList *pWnds)
{
    int idx;
    if (!pmsg) return FALSE;
    Lock();
    idx = FindMatchingIndex(hwndFilter, msgFirst, msgLast, pWnds);
    if (idx < 0) {
        Unlock();
        return FALSE;
    }
    *pmsg = m_pQueue[idx];
    Unlock();
    return TRUE;
}

/*!
 * @brief Remove and return the first message matching filters (WinPeekMsg PM_REMOVE).
 * @param [out] pmsg        Receives the removed message.
 * @param [in]  hwndFilter  Window filter (NULLHANDLE for any).
 * @param [in]  msgFirst    First message id of the range.
 * @param [in]  msgLast     Last message id of the range.
 * @param [in]  pWnds       Window registry for descendant checks.
 * @return TRUE if a matching message was found and removed.
 * @retval TRUE   Message extracted.
 * @retval FALSE  No matching message, pmsg is NULL, or queue empty.
 */
BOOL Fs_Queue::RemoveFiltered(PQMSG pmsg, HWND hwndFilter,
                              ULONG msgFirst, ULONG msgLast,
                              Fs_WndList *pWnds)
{
    int idx;
    if (!pmsg) return FALSE;
    Lock();
    idx = FindMatchingIndex(hwndFilter, msgFirst, msgLast, pWnds);
    if (idx < 0) {
        Unlock();
        return FALSE;
    }
    *pmsg = m_pQueue[idx];
    if (idx < m_lLength - 1) {
        memmove(&m_pQueue[idx], &m_pQueue[idx + 1],
                (ULONG)(m_lLength - 1 - idx) * (ULONG)sizeof(QMSG));
    }
    m_lLength--;
    if (m_lLength == 0 && m_hevMsg)
        DosResetEventSem(m_hevMsg, NULL);
    Unlock();
    return TRUE;
}

/*!
 * @brief Append one message (WinPostMsg).
 * @param [in] pmsg  Message to copy into the queue.
 * @return TRUE on success, FALSE on failure.
 * @retval TRUE   Message queued; a waiting Get is woken.
 * @retval FALSE  pmsg == NULL, queue resources lost, or OOM.
 */
BOOL Fs_Queue::Add(PQMSG pmsg)
{
    BOOL ok = FALSE;

    if (!pmsg) return FALSE;

    Lock();
    if (m_lLength >= m_cbQueue) {
        if (!Grow()) {
            Unlock();
            return FALSE;
        }
    }
    if (m_pQueue) {
        m_pQueue[m_lLength++] = *pmsg;
        ok = TRUE;
    }
    Unlock();

    if (ok && m_hevMsg) {
        /* Signal after Unlock: the message is already visible to a
         * consumer that wakes and re-checks under the lock. */
        DosPostEventSem(m_hevMsg);
    }

    return ok;
}

/*!
 * @brief Copy the oldest message without removing it (WinPeekMsg).
 * @param [out] pmsg  Receives the oldest message.
 * @return TRUE on success, FALSE on empty queue or bad argument.
 * @retval TRUE   Message copied.
 * @retval FALSE  Queue empty or pmsg == NULL.
 */
BOOL Fs_Queue::Peek(PQMSG pmsg)
{
    BOOL ok = FALSE;

    if (!pmsg) return FALSE;

    Lock();
    if (m_pQueue && m_lLength > 0) {
        *pmsg = m_pQueue[0];
        ok = TRUE;
    }
    Unlock();

    return ok;
}

/*!
 * @brief Remove and return the oldest message without blocking.
 * @param [out] pmsg  Receives the removed message.
 * @return TRUE on success, FALSE on empty queue or bad argument.
 * @retval TRUE   Message extracted.
 * @retval FALSE  Queue empty or pmsg == NULL.
 */
BOOL Fs_Queue::Remove(PQMSG pmsg)
{
    BOOL ok = FALSE;

    if (!pmsg) return FALSE;

    Lock();
    if (m_pQueue && m_lLength > 0) {
        *pmsg = m_pQueue[0];
        if (m_lLength > 1)
            memmove(&m_pQueue[0], &m_pQueue[1],
                    (ULONG)(m_lLength - 1) * (ULONG)sizeof(QMSG));
        m_lLength--;
        if (m_lLength == 0 && m_hevMsg)
            DosResetEventSem(m_hevMsg, NULL);
        ok = TRUE;
    }
    Unlock();

    return ok;
}

/*!
 * @brief Remove and return the oldest message (WinGetMsg).
 *
 * Blocks until a message is available. The consumer resets the
 * event semaphore under the lock when the last message is drained;
 * a producer's PostEventSem after the matching Unlock cannot be lost
 * because it happens after this reset.
 *
 * @param [out] pmsg  Receives the oldest message.
 * @return TRUE on success, FALSE on failure.
 * @retval TRUE   Message extracted.
 * @retval FALSE  pmsg == NULL or event semaphore not available.
 */
BOOL Fs_Queue::Get(PQMSG pmsg)
{
    if (!pmsg) return FALSE;

    for (;;) {
        Lock();
        if (m_pQueue && m_lLength > 0) {
            *pmsg = m_pQueue[0];
            if (m_lLength > 1)
                memmove(&m_pQueue[0], &m_pQueue[1],
                        (ULONG)(m_lLength - 1) * (ULONG)sizeof(QMSG));
            m_lLength--;
            if (m_lLength == 0 && m_hevMsg)
                DosResetEventSem(m_hevMsg, NULL);
            Unlock();
            return TRUE;
        }
        Unlock();

        if (!m_hevMsg) return FALSE;

        if (DosWaitEventSem(m_hevMsg, SEM_INDEFINITE_WAIT) != 0)
            return FALSE;
    }
}


/*!
 * @brief Remove and return the first message matching filters.
 * Scans the queue from oldest to newest under the lock. The first
 * message that passes both the hwnd filter and the id range filter
 * is extracted (the tail is shifted down with memmove). If no
 * message matches, a pending WinWakeThread request is honoured by
 * returning FALSE; otherwise the lock is released and the caller
 * blocks on the event semaphore, then retries.
 * @param [out] pmsg        Receives the extracted message.
 * @param [in]  hwndFilter  Window filter (NULLHANDLE for no filter).
 * @param [in]  msgFirst    First message id of the range.
 * @param [in]  msgLast     Last message id of the range.
 * @param [in]  pWnds       Window registry for descendant checks.
 * @return TRUE on success, FALSE on failure or wake.
 * @retval TRUE   Matching message extracted.
 * @retval FALSE  pmsg is NULL, the wait failed, or the queue was
 *                woken by WinWakeThread with no matching message.
 */
BOOL Fs_Queue::GetFiltered(PQMSG pmsg, HWND hwndFilter,
                           ULONG msgFirst, ULONG msgLast,
                           Fs_WndList *pWnds)
{
    int idx;
    if (!pmsg) return FALSE;
    for (;;) {
        Lock();
        idx = FindMatchingIndex(hwndFilter, msgFirst, msgLast, pWnds);
        if (idx >= 0) {
            *pmsg = m_pQueue[idx];
            if (idx < m_lLength - 1) {
                memmove(&m_pQueue[idx], &m_pQueue[idx + 1],
                        (ULONG)(m_lLength - 1 - idx) * (ULONG)sizeof(QMSG));
            }
            m_lLength--;
            m_fWakeRequested = FALSE;
            if (m_lLength == 0 && m_hevMsg)
                DosResetEventSem(m_hevMsg, NULL);
            Unlock();
            return TRUE;
        }
        if (m_fWakeRequested) {
            m_fWakeRequested = FALSE;
            if (m_hevMsg) DosResetEventSem(m_hevMsg, NULL);
            Unlock();
            return FALSE;
        }
        Unlock();
        if (!m_hevMsg) return FALSE;
        if (DosWaitEventSem(m_hevMsg, SEM_INDEFINITE_WAIT) != 0)
            return FALSE;
    }
}

/*!
 @brief Test a message id against a WinWaitMsg range filter.
 @param [in] msg       Message identifier.
 @param [in] msgFirst  First id of the range (0 with msgLast 0 = all).
 @param [in] msgLast   Last id of the range.
 @return TRUE if the message passes the filter.
 @retval TRUE   Message id is inside the range, or the range is 0..0.
 @retval FALSE  Message id is outside the range.
*/
static BOOL QueueMsgInRange(ULONG msg, ULONG msgFirst, ULONG msgLast)
{
    if (msgFirst == 0 && msgLast == 0) return TRUE;
    return (msg >= msgFirst && msg <= msgLast) ? TRUE : FALSE;
}

/*!
 * @brief Block until a message in the given range is queued.
 * A pending WinWakeThread request with no matching message returns
 * FALSE instead of continuing to wait.
 * @param [in] msgFirst  First message id of the range.
 * @param [in] msgLast   Last message id of the range.
 * @return TRUE when a matching message is present, FALSE otherwise.
 * @retval TRUE   Matching message present; queue unchanged.
 * @retval FALSE  Event semaphore unavailable, the wait failed, or the
 *                queue was woken by WinWakeThread with no match.
 */
BOOL Fs_Queue::WaitMsg(ULONG msgFirst, ULONG msgLast)
{
    if (!m_hevMsg) return FALSE;
    for (;;) {
        BOOL found = FALSE;
        LONG i;
        Lock();
        if (m_pQueue) {
            for (i = 0; i < m_lLength; i++) {
                if (QueueMsgInRange(m_pQueue[i].msg, msgFirst, msgLast)) {
                    found = TRUE;
                    break;
                }
            }
        }
        if (found) {
            m_fWakeRequested = FALSE;
            Unlock();
            return TRUE;
        }
        if (m_fWakeRequested) {
            m_fWakeRequested = FALSE;
            DosResetEventSem(m_hevMsg, NULL);
            Unlock();
            return FALSE;
        }
        /* Reset before waiting: Add posts after its Unlock, so a post
         * that races this reset is still seen by the wait below. */
        DosResetEventSem(m_hevMsg, NULL);
        Unlock();
        if (DosWaitEventSem(m_hevMsg, SEM_INDEFINITE_WAIT) != 0)
            return FALSE;
    }
}

/*!
 * @brief Wake a thread blocked in GetFiltered / WaitMsg.
 * Sets the wake flag and posts the message event so the blocked
 * consumer re-checks under the lock, sees the flag, and returns
 * FALSE. Used by WinWakeThread (debug applications).
 * @return TRUE if the wake was posted.
 * @retval TRUE   Wake flag set and event posted.
 * @retval FALSE  No message event semaphore available.
 */
BOOL Fs_Queue::Wake(void)
{
    if (!m_hevMsg) return FALSE;
    Lock();
    m_fWakeRequested = TRUE;
    Unlock();
    DosPostEventSem(m_hevMsg);
    return TRUE;
}

/*!
 * @brief Build the QS_* source mask of the queued messages.
 * @return QS_* bitmask; 0 when the queue is empty.
 */
ULONG Fs_Queue::QueryFlags()
{
    ULONG fl = 0;
    LONG  i;

    Lock();
    if (m_pQueue) {
        for (i = 0; i < m_lLength; i++) {
            ULONG msg = m_pQueue[i].msg;
            if (msg == WM_PAINT)
                fl |= QS_PAINT;
            else if (msg == WM_TIMER)
                fl |= QS_TIMER;
            else if (msg == WM_MOUSEMOVE)
                fl |= QS_MOUSEMOVE;
            else if (msg >= WM_BUTTON1DOWN && msg <= WM_BUTTON3DBLCLK)
                fl |= QS_MOUSEBUTTON;
            else if (msg == WM_CHAR)
                fl |= QS_KEY;
            else
                fl |= QS_POSTMSG;
        }
    }
    Unlock();
    return fl;
}

/*!
 * @brief Number of messages currently queued
 *        (WinQueryQueueStatus).
 * @return Message count in the range 0..m_cbQueue.
 */
int Fs_Queue::QueryStatus()
{
    int n;

    Lock();
    n = (int)m_lLength;
    Unlock();

    return n;
}

/*!
 * @brief Drop all queued messages (WinDestroyMsgQueue pre-step).
 *
 * Does not free the buffer; the buffer is released by the destructor.
 */
void Fs_Queue::Shutdown()
{
    Lock();
    m_lLength = 0;
    if (m_hevMsg) DosResetEventSem(m_hevMsg, NULL);
    Unlock();
}

void Fs_Queue::RecordLastMsg(const POINTL *ptl, ULONG time)
{
    m_fHasLastMsg = TRUE;
    if (ptl) {
        m_ptlLast = *ptl;
    } else {
        m_ptlLast.x = 0;
        m_ptlLast.y = 0;
    }
    m_timeLast = time;
}

