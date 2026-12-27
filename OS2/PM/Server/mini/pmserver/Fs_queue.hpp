/*!
 * @file Fs_queue.hpp
 * @brief Server-side message queue (HMQ backing store).
 *
 * One Fs_Queue per HAB that called WinCreateMsgQueue. The queue is
 * owned by the HAB (in PM the AAB holds a pointer to the MQ, and the
 * MQ carries a back-reference to its owner); Fs_Queue keeps both the
 * owning iHab and the assigned HMQ so NWinDestroyMsgQueue and future
 * NWinGetMsg callers can validate ownership.
 *
 * Semantics follow OS/2 PM version 3 or higher:
 *   - the lQueuesize argument to WinCreateMsgQueue is ignored and the
 *     queue grows dynamically (PMERR_HEAP_OUT_OF_MEMORY is the only
 *     full-queue condition);
 *   - WinPostMsg (Add) never blocks;
 *   - WinGetMsg (Get) blocks the calling thread until a message is
 *     available;
 *   - WinPeekMsg (Peek) never blocks.
 *
 * Thread safety is provided by an internal OS/2 mutex; the blocking
 * Get uses an OS/2 event semaphore to wait for producers.
 */
#ifndef FS_QUEUE_HPP
#define FS_QUEUE_HPP

class Fs_WndList;  /* forward declaration */
class Fs_Hab;      /* forward declaration — used by association/creator pointers */

/*! @brief Initial capacity in messages; the buffer doubles on Grow. */
#define F_QUEUE_INITIAL_SIZE 10

/*!
 * @brief One WinSendMsg call blocked waiting for the receiver's reply.
 * Used by debug applications via WinQuerySendMsg / WinReplyMsg.
 */
struct Fs_BlockedSend {
    QMSG     qmsg;         /*!< The sent message. */
    HMQ      hmqSender;    /*!< Sender queue. */
    HMQ      hmqReceiver;  /*!< Receiver queue. */
    MRESULT  mres;         /*!< Reply, filled by receiver or WinReplyMsg. */
    BOOL     bReplied;     /*!< TRUE once a reply is available. */
    HEV      hevWake;      /*!< Event to unblock the sender thread. */
};

/*!
 * @brief One message queue backing an HMQ.
 *
 * Stores QMSG records in a linear buffer; the oldest message is at
 * index 0, and removing it shifts the tail down (memmove). This is
 * O(n) per removal but n is small: a message queue holds messages for
 * one thread, not a general work queue.
 */
class Fs_Queue {
public:
    /*!
     * @brief Allocate the buffer, mutex and event semaphore.
     *
     * If any of the three OS/2 resources fails to allocate, the
     * corresponding member is left NULL and the affected operations
     * return FALSE; the object remains safe to pass to
     * Add/Peek/Get/QueryStatus/Shutdown and to delete.
     *
     * @param [in] iHab  Owning anchor block id (from Fs_Hab::GetIHab).
     * @param [in] hmq   Server-assigned HMQ; stored for later
     *                   ownership checks.
     * @return Nothing (constructor).
     */
    Fs_Queue(ULONG iHab, ULONG hmq);

    /*! @brief Free the buffer, close the mutex and the semaphore. */
    ~Fs_Queue();

    /*!
     * @brief Append one message (WinPostMsg).
     *
     * Never blocks. Grows the internal buffer if needed. Returns
     * FALSE only when the message cannot be copied (NULL argument,
     * queue resources not allocated, or out of memory during Grow,
     * which corresponds to PMERR_HEAP_OUT_OF_MEMORY).
     *
     * @param [in] pmsg  Message to copy into the queue.
     * @return TRUE on success, FALSE on failure.
     * @retval TRUE   Message queued; a waiting Get is woken.
     * @retval FALSE  pmsg == NULL, queue resources lost, or OOM.
     */
    BOOL Add(PQMSG pmsg);

    /*!
     * @brief Copy the oldest message without removing it (WinPeekMsg).
     * @param [out] pmsg  Receives the oldest message.
     * @return TRUE on success, FALSE on empty queue or bad argument.
     * @retval TRUE   Message copied; queue unchanged.
     * @retval FALSE  Queue empty or pmsg == NULL.
     */
    BOOL Peek(PQMSG pmsg);

    /*!
     * @brief Remove and return the oldest message without blocking.
     *
     * Non-blocking counterpart of Get, used by WinPeekMsg with
     * PM_REMOVE. Like Get, the consumer resets the event semaphore
     * under the lock when the last message is drained; leaving it
     * posted would make a later Get spin instead of waiting.
     *
     * @param [out] pmsg  Receives the removed message.
     * @return TRUE on success, FALSE on empty queue or bad argument.
     * @retval TRUE   Message extracted; queue shortened by one.
     * @retval FALSE  Queue empty or pmsg == NULL.
     */
    BOOL Remove(PQMSG pmsg);

    /*!
     * @brief Remove and return the oldest message (WinGetMsg).
     *
     * Blocks the calling thread until a message is available. The
     * consumer resets the event semaphore under the lock when the
     * last message is drained; a producer's PostEventSem after the
     * matching Unlock cannot be lost because it happens after this
     * reset.
     *
     * @param [out] pmsg  Receives the oldest message.
     * @return TRUE on success, FALSE if pmsg == NULL or the wait
     *         failed (event semaphore not allocated).
     * @retval TRUE   Message extracted.
     * @retval FALSE  pmsg == NULL or no event semaphore.
     */
    BOOL Get(PQMSG pmsg);

    /*!
     * @brief Block until a message in the given range is queued.
     *
     * Server-side equivalent of WinWaitMsg. The message is NOT removed:
     * a subsequent Get/Remove still returns it. A zero/zero range matches
     * every message. The event semaphore is reset under the lock before
     * waiting, so a producer that posted between Unlock and the reset
     * cannot leave the semaphore posted with no matching message.
     *
     * @param [in] msgFirst  First message id of the range.
     * @param [in] msgLast   Last message id of the range.
     * @return TRUE when a matching message is present, FALSE if the
     *         event semaphore is unavailable or the wait failed.
     */
    BOOL WaitMsg(ULONG msgFirst, ULONG msgLast);

    BOOL Wake(void);

    /*!
     * @brief Build the QS_* source mask of the queued messages.
     *
     * Server-side equivalent of WinQueryQueueStatus. Unlike QueryStatus,
     * which returns the message count, this classifies every queued
     * message by its id and ORs the corresponding QS_* bit.
     *
     * @return QS_* bitmask; 0 when the queue is empty.
     */
    ULONG QueryFlags();

    /*!
     * @brief Number of messages currently queued
     *        (WinQueryQueueStatus).
     * @return Message count in the range 0..current capacity.
     */
    int QueryStatus();

    /*! @brief Drop all queued messages; the buffer is not freed. */
    void Shutdown();

    /*! @brief Owning HAB id (set at construction, never changes). */
    ULONG GetHab() const { return m_hHab; }

    /*! @brief HMQ assigned to this queue (set at construction). */
    ULONG GetHmq() const { return m_hmq;  }

    /*!
     * @brief Set the WinCancelShutdown state of this queue.
     * @param [in] fCancel  TRUE to refuse shutdown, FALSE to allow it.
     * @return Nothing.
     */
    void SetCancelShutdown(BOOL fCancel) { m_fCancelShutdown = fCancel; }

    /*!
     * @brief Current WinCancelShutdown state.
     * @return TRUE when shutdown is refused.
     * @retval TRUE   Shutdown refused by WinCancelShutdown.
     * @retval FALSE  Shutdown allowed (default).
     */
    BOOL GetCancelShutdown() const { return m_fCancelShutdown; }

    void   RecordLastMsg(const POINTL *ptl, ULONG time);
    BOOL   HasLastMsg() const { return m_fHasLastMsg; }
    POINTL GetLastMsgPos() const { return m_ptlLast; }
    ULONG  GetLastMsgTime() const { return m_timeLast; }

    /*!
     * @brief Remove and return the first message matching filters (WinGetMsg).
     *
     * Blocks until a matching message is available. Messages that do not
     * satisfy the filter criteria remain in the queue untouched. The filter
     * is the server-side equivalent of the OS/2 PM WinGetMsg contract:
     *
     *   - hwndFilter == NULLHANDLE  ->  any hwnd matches.
     *   - hwndFilter != NULLHANDLE  ->  qmsg.hwnd must equal hwndFilter or
     *                                   be a descendant of hwndFilter.
     *   - msgFirst == 0 && msgLast == 0  ->  any message id matches.
     *   - msgFirst <= msgLast  ->  inclusive range [msgFirst, msgLast].
     *   - msgFirst > msgLast   ->  inverted range (everything except
     *                              messages with id in (msgLast, msgFirst)).
     *
     * @param [out] pmsg        Receives the extracted message.
     * @param [in]  hwndFilter  Window filter (NULLHANDLE for no filter).
     * @param [in]  msgFirst    First message id of the range.
     * @param [in]  msgLast     Last message id of the range.
     * @param [in]  pWnds       Window registry used for descendant check;
     *                          may be NULL if hwndFilter is NULLHANDLE.
     * @return TRUE on success, FALSE on failure.
     * @retval TRUE   Matching message extracted.
     * @retval FALSE  pmsg is NULL or the wait failed.
     */
    BOOL GetFiltered(PQMSG pmsg, HWND hwndFilter,
                     ULONG msgFirst, ULONG msgLast,
                     Fs_WndList *pWnds);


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
    BOOL PeekFiltered(PQMSG pmsg, HWND hwndFilter,
                      ULONG msgFirst, ULONG msgLast,
                      Fs_WndList *pWnds);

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
    BOOL RemoveFiltered(PQMSG pmsg, HWND hwndFilter,
                        ULONG msgFirst, ULONG msgLast,
                        Fs_WndList *pWnds);

    Fs_Hab *GetAssocHab(void)  { return m_pAssocHab; }
    void    SetAssocHab(Fs_Hab *p) { m_pAssocHab = p; }
    Fs_Hab *GetCreator(void)   { return m_pCreator; }
    void    SetCreator(Fs_Hab *p) { m_pCreator = p; }

private:
    /*! @brief Grow the buffer; returns FALSE on OOM. */
    BOOL Grow();
    /*! @brief Acquire m_hmtx (no-op if not created). */
    void Lock();
    /*! @brief Release m_hmtx (no-op if not created). */
    void Unlock();

    ULONG  m_hHab;      /*!< Owning HAB; immutable.                       */
    ULONG  m_hmq;       /*!< HMQ assigned to this queue; immutable.       */
    PQMSG  m_pQueue;    /*!< Linear buffer of QMSG slots.                 */
    LONG   m_cbQueue;   /*!< Capacity in messages.                        */
    LONG   m_lLength;   /*!< Number of queued messages.                   */
    HMTX   m_hmtx;      /*!< Queue mutex; NULL if creation failed.        */
    HEV    m_hevMsg;    /*!< Message-available event sem; NULL on failure.*/
    BOOL   m_fCancelShutdown; /*!< WinCancelShutdown state; FALSE by default. */
    BOOL   m_fWakeRequested;   /*!< TRUE when WinWakeThread requested a wake. */
    BOOL   m_fHasLastMsg;
    POINTL m_ptlLast;
    ULONG  m_timeLast;
    Fs_Hab *m_pAssocHab;   /*!< Thread currently consuming this queue. */
    Fs_Hab *m_pCreator;    /*!< Thread that created this queue. */

    /*! @brief Find the first queue entry matching the Get/Peek filters. */
    int FindMatchingIndex(HWND hwndFilter, ULONG msgFirst, ULONG msgLast,
                          Fs_WndList *pWnds);
    
};

#endif /* FS_QUEUE_HPP */
