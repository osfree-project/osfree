/*!
 * @file Fs_hab.hpp
 * @brief Per-thread anchor blocks (HABs) and their container.
 *
 * One Fs_Hab per WinInitialize() call on the client. Keyed by a
 * monotonically increasing m_iHab (never reused); linked to the
 * owning session through m_idClient. HABs own per-thread state
 * (last error, message queue) but do NOT own PS, WND
 * or DC — those live in their own global registries and only
 * back-reference the HAB via m_hHab.
 *
 * On WinTerminate(iHab) / CLIENT_EXIT / grace expiry, the HAB is
 * destroyed and its per-thread resources are released. PS and WND
 * with m_hHab == iHab are force-destroyed too (robustness against
 * clients that crash without calling GpiDestroyPS).
 *
 * All public methods take the internal mutex; callers do not need
 * Lock/Unlock unless they need a multi-call critical section
 * (not required by the current Fs_Server).
 */
#ifndef FS_HAB_HPP
#define FS_HAB_HPP

/* Phase 4 forward declaration. Not implemented yet. */
class Fs_ClassInfo;

/*! @brief Maximum per-HAB message-interest records (window and class). */
#define F_MAX_MSG_INTEREST 8

/*!
 * @brief One window message-interest record (WinSetMsgInterest).
 *
 * Kept on the HAB rather than on Fs_Wnd: a window belongs to exactly
 * one HAB, so a per-HAB table keyed by HWND is equivalent and needs
 * no change to the window registry.
 */
typedef struct _F_WNDINTEREST {
    HWND  hwnd;       /*!< Target window; NULLHANDLE = free slot. */
    ULONG ulClass;    /*!< Message class selector. */
    LONG  lInterest;  /*!< Interest flags. */
} F_WNDINTEREST, *PF_WNDINTEREST;

/*!
 * @brief One class message-interest record (WinSetClassMsgInterest).
 *
 * The server has no class registry yet (Fs_ClassInfo is Phase 4), so
 * the class name is stored directly in a small per-HAB table.
 */
typedef struct _F_CLSINTEREST {
    char  szClass[32]; /*!< Class name; empty string = free slot. */
    ULONG ulClass;     /*!< Message class selector. */
    LONG  lInterest;   /*!< Interest flags. */
} F_CLSINTEREST, *PF_CLSINTEREST;

/*!
 * @brief One per-thread anchor block slot.
 *
 * Keyed by the pair (@c m_idClient, @c m_tid): @c m_idClient identifies
 * the session (process), @c m_tid identifies the client thread within
 * that process. TIDs are unique only within a process, so both parts
 * are required to distinguish two HABs that happen to share a @c m_tid
 * in different sessions.
 */
class Fs_Hab {
public:
    Fs_Hab();

    /*!
     * @brief Install a new HAB into a FREE slot.
     * @param [in] idClient  Owning session.
     * @param [in] tid       Client thread id (unique within the process;
     *                       must be non-zero).
     * @param [in] iHab      Server-assigned HAB id.
     * @return TRUE on success, FALSE if the slot is used or any
     *         argument is zero.
     */
    BOOL  Init(ULONG idClient, ULONG tid, ULONG iHab);

    /*! @brief Release the slot (state -> FREE, all fields cleared). */
    void  Shutdown();

    /* ---- Accessors ---- */
    BOOL   IsUsed()       const { return m_bUsed; }
    ULONG  GetIHab()      const { return m_iHab; }
    ULONG  GetIdClient()  const { return m_idClient; }
    ULONG  GetTid()       const { return m_tid; }
    int    GetLastError() const { return m_lastError; }

    /*! @brief Set the per-thread last error (PMERR_*). */
    void   SetLastError(int err) { m_lastError = err; }

    /*! @brief Nesting depth of WinSendMsg on this HAB's thread. */
    LONG GetInSendMsg() const { return m_lInSendMsg; }

    /*! @brief Enter a WinSendMsg dispatch (NWinSendMsg). */
    void IncInSendMsg() { m_lInSendMsg++; }

    /*! @brief Leave a WinSendMsg dispatch; never goes negative. */
    void DecInSendMsg() { if (m_lInSendMsg > 0) m_lInSendMsg--; }

    /*!
     * @brief Owning message queue attached to this HAB, or NULL.
     * @return Queue pointer, or NULL if WinCreateMsgQueue was not
     *         called for this HAB.
     */
    Fs_Queue *GetQueue() const  { return m_pQueue; }

    /*!
     * @brief Attach a message queue (NWinCreateMsgQueue).
     *        Ownership transfers to this HAB.
     * @param [in] pQueue  Newly allocated queue.
     */
    void      SetQueue(Fs_Queue *pQueue) { m_pQueue = pQueue; }

    /*!
     * @brief Detach a message queue without deleting it
     *        (NWinDestroyMsgQueue after the caller has already
     *        deleted it).
     */
    void      ClearQueue()      { m_pQueue = NULL; }

    /*!
     * @brief Set the per-HAB message processing mode (WinSetMsgMode).
     * @param [in] lMode  Mode value supplied by the caller.
     * @return Nothing.
     */
    void SetMsgMode(LONG lMode) { m_lMsgMode = lMode; }

    /*!
     * @brief Current message processing mode.
     * @return Mode last set by WinSetMsgMode; 0 if never set.
     */
    LONG GetMsgMode() const { return m_lMsgMode; }

    /*!
     * @brief Set the per-HAB synchronisation mode (WinSetSynchroMode).
     * @param [in] lMode  Mode value supplied by the caller.
     * @return Nothing.
     */
    void SetSynchroMode(LONG lMode) { m_lSynchroMode = lMode; }

    /*!
     * @brief Current synchronisation mode.
     * @return Mode last set by WinSetSynchroMode; 0 if never set.
     */
    LONG GetSynchroMode() const { return m_lSynchroMode; }

    /*!
     * @brief Record window message interest (WinSetMsgInterest).
     *
     * Replaces an existing record for the same HWND, otherwise takes
     * a free slot. With no hook support the state is inert; it is kept
     * so a later WinSetHook implementation can consume it.
     *
     * @param [in] hwnd       Target window.
     * @param [in] ulClass    Message class selector.
     * @param [in] lInterest  Interest flags.
     * @return TRUE when the record was stored.
     * @retval TRUE   Record replaced or inserted.
     * @retval FALSE  hwnd is NULLHANDLE or the table is full.
     */
    BOOL SetWndInterest(HWND hwnd, ULONG ulClass, LONG lInterest);

    /*!
     * @brief Record class message interest (WinSetClassMsgInterest).
     *
     * Replaces an existing record for the same class name, otherwise
     * takes a free slot.
     *
     * @param [in] pszClass   Class name, NUL-terminated, max 31 chars.
     * @param [in] ulClass    Message class selector.
     * @param [in] lInterest  Interest flags.
     * @return TRUE when the record was stored.
     * @retval TRUE   Record replaced or inserted.
     * @retval FALSE  pszClass NULL/empty/too long, or the table is full.
     */
    BOOL SetClsInterest(const char *pszClass, ULONG ulClass, LONG lInterest);

    Fs_Queue *GetAssocQueue(void) { return m_pAssocQueue ? m_pAssocQueue : m_pQueue; }
    void      SetAssocQueue(Fs_Queue *p) { m_pAssocQueue = p; }

private:
    BOOL     m_bUsed;
    ULONG    m_iHab;        /*!< Monotonic, unique, never reused. */
    ULONG    m_idClient;    /*!< Owning session (stable across reconnect). */
    ULONG    m_tid;         /*!< Client thread id (unique within process). */
    int      m_lastError;   /*!< Per-thread last error (PMERR_*). */
    LONG     m_lInSendMsg;  /*!< WinSendMsg nesting depth; 0 when idle. */

    Fs_Queue *m_pQueue;            /*!< Owning message queue; NULL if none. */
    Fs_Queue *m_pAssocQueue;       /*!< Queue this thread reads from. */
    LONG          m_lMsgMode;      /*!< WinSetMsgMode value; 0 default. */
    LONG          m_lSynchroMode;  /*!< WinSetSynchroMode value; 0 default. */
    F_WNDINTEREST m_aWndInterest[F_MAX_MSG_INTEREST]; /*!< Per-window interest. */
    F_CLSINTEREST m_aClsInterest[F_MAX_MSG_INTEREST]; /*!< Per-class interest. */
    /* Phase 4: Fs_ClassInfo *m_pClassList; */
};

/*!
 * @brief Container of all HAB slots, with an OS/2 mutex.
 *
 * Slots are keyed by the triple (@c idClient, @c tid, @c iHab): @c idClient
 * identifies the session (process), @c tid identifies the client thread
 * within that process, and @c iHab is the server-assigned anchor-block id.
 * TIDs are unique only within a process, so the first two parts are both
 * required to locate a HAB unambiguously; the third part is verified on
 * destroy to mirror OS/2's rule that the anchor block is identified by
 * the identity of the calling thread.
 *
 * Concurrency: the current transport (PMTCP) delivers all commands of one
 * client connection through a single server thread, so calls from one
 * session never run concurrently with themselves. The design anticipates
 * a future model in which each client thread has its own server thread:
 * every mutating operation (Create, Destroy, DestroyAll) runs atomically
 * under m_hmtx, and Destroy verifies (idClient, tid, iHab) in a single
 * pass so concurrent NWinTerminate calls — or MonitorLoop's grace sweep —
 * cannot race.
 *
 * All public methods take the lock internally. The Lock/Unlock pair is
 * provided for callers that need to inspect several slots atomically;
 * Fs_Server does not currently use it.
 */
class Fs_HabList {
public:
    Fs_HabList();
    ~Fs_HabList();

    /*!
     * @brief Allocate a new HAB for the given session and thread.
     *
     * Creation honours the runtime limit set by SetMax(). Both
     * @c idClient and @c tid must be non-zero.
     *
     * @param [in]  idClient   Owning session.
     * @param [in]  tid        Client thread id (unique within the process).
     * @param [out] pNewIHab   Receives the freshly assigned HAB id.
     * @return Slot pointer, or NULL if the table is full, the runtime
     *         limit is reached, or an argument is zero.
     */
    Fs_Hab *Create(ULONG idClient, ULONG tid, ULONG *pNewIHab);

    /*! @brief Find a HAB by its id. @return Slot, or NULL. */
    Fs_Hab *FindByIHab(ULONG iHab);

    /*!
     * @brief Find a HAB by (session, thread) identity.
     *
     * Used by NWinInitialize (to detect a thread that already called
     * WinInitialize) and by NWinTerminate (to locate the caller's
     * HAB from the client-supplied TID).
     *
     * @param [in] idClient  Owning session.
     * @param [in] tid       Client thread id.
     * @return Slot, or NULL if no match.
     */
    Fs_Hab *FindByTid(ULONG idClient, ULONG tid);

    /*!
     @brief Find the HAB that owns the given message queue handle.
     @param [in] hmq  Queue handle assigned by AllocHmq.
     @return Owning HAB, or NULL if hmq is 0 or no queue matches.
     @retval !NULL  HAB whose queue carries this HMQ.
     @retval NULL   hmq is 0, or no active HAB owns such a queue.
     */
    Fs_Hab *FindByHmq(ULONG hmq);

    /*!
     * @brief Destroy one HAB, verifying that idClient, tid and iHab all
     *        refer to the same slot.
     *
     * Mirrors OS/2's rule that the anchor block is identified by the
     * identity of the calling thread: idClient (process), tid (thread
     * within process) and iHab must agree. If any part does not match,
     * the slot is left untouched and the call fails.
     *
     * The check-and-Shutdown is performed under one lock acquisition;
     * GpiPsDestroyByHab runs outside the lock because it may be slow.
     *
     * @param [in] idClient  Owning session.
     * @param [in] tid       Client thread id.
     * @param [in] iHab      HAB id supplied by the client.
     * @return TRUE if a matching HAB was found and destroyed, FALSE otherwise.
     */
    BOOL    Destroy(ULONG idClient, ULONG tid, ULONG iHab);

    /*!
     * @brief Destroy all HABs belonging to a session.
     *
     * Used on CLIENT_EXIT and on grace expiry (reconnect window
     * closed). Cascades through GpiPsDestroyByHab for each HAB.
     * In the future per-thread-server model this remains the correct
     * fallback for a lost session (all threads of the process are gone).
     *
     * @return Number of HABs destroyed.
     */
    int     DestroyAll(ULONG idClient);

    /*! @brief Number of HABs owned by the given session. */
    int     CountByClient(ULONG idClient);

    /*! @brief Total number of active HABs. */
    int     CountActive();

    /*! @brief Table capacity (F_MAX_HABS). */
    int     Capacity() const { return F_MAX_HABS; }

    /*!
     * @brief Direct slot access by index [0..F_MAX_HABS-1].
     *
     * Required by NWinBroadcastMsg with BMSG_POSTQUEUE, which must
     * reach every thread that owns a message queue, not only the
     * caller's. Mirrors Fs_WndList::GetByIndex.
     *
     * @param [in] idx  Slot index.
     * @return Slot pointer, or NULL when idx is out of range.
     * @retval !NULL  Slot address; check IsUsed() before use.
     * @retval NULL   idx outside [0..F_MAX_HABS-1].
     */
    Fs_Hab *GetByIndex(int idx)
    { return (idx >= 0 && idx < F_MAX_HABS) ? &m_aHabs[idx] : NULL; }

    /*!
     * @brief Set the runtime HAB limit (clamped to [0, F_MAX_HABS]).
     * Called from Fs_Server::SetConfig. Not applied retroactively:
     * existing HABs stay; new Create() calls honour the new limit.
     */
    void    SetMax(ULONG ulMaxHabs);

    /*! @brief Current runtime limit. */
    ULONG   GetMax() const { return m_ulMaxHabs; }

/*!
@brief Find a used HAB by process and thread identity.
@param [in] pid  Process identity (idClient).
@param [in] tid  Thread identity.
@return Matching Fs_Hab, or NULL when no used HAB matches.
@retval NULL  No used HAB has this (pid, tid) pair.
*/
Fs_Hab *Fs_HabList::FindByPidTid(ULONG pid, ULONG tid)
{
    int i;
    if (pid == 0 || tid == 0) return NULL;
    Lock();
    for (i = 0; i < F_MAX_HABS; i++) {
        if (m_aHabs[i].IsUsed() &&
            m_aHabs[i].GetIdClient() == pid &&
            m_aHabs[i].GetTid() == tid) {
            Unlock();
            return &m_aHabs[i];
        }
    }
    Unlock();
    return NULL;
}

private:
    void Lock();
    void Unlock();

    Fs_Hab  m_aHabs[F_MAX_HABS];
    ULONG   m_ulNextHab;
    ULONG   m_ulMaxHabs;
    HMTX    m_hmtx;
};

#endif /* FS_HAB_HPP */
