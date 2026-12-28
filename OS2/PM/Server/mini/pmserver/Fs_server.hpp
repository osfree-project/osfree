/*!
 * @file Fs_server.hpp
 * @brief Top-level server object: processes, connections, HABs, windows,
 *        wire, monitor.
 */
#ifndef FS_SERVER_HPP
#define FS_SERVER_HPP

#include <time.h>

/*! @brief Server configuration, defined in pmserver.cpp.
    Read from fpmsrv.ini before Fs_Server is constructed; Fs_Server's
    ctor copies it into m_cfg and applies ulMaxHabs to m_habs. */
extern F_ServerConfig FPMs_config;

#if defined(__OS2__) || defined(__OS2V2__)
  #define FS_CALLCONV   _System
#elif defined(__WIN32__) || defined(_WIN32)
  #define FS_CALLCONV   __stdcall
#endif

/*! @brief Transport recv callback: read pvData up to cbMax bytes,
    store actual length in *pcbLen. */
typedef APIRET (FS_CALLCONV *Fs_PfnRecv)(void *pRecvobj, void *pvData,
                                         int *pcbLen, int cbMax);
/*! @brief Transport send callback: write cbLen bytes from pvData. */
typedef APIRET (FS_CALLCONV *Fs_PfnSend)(void *pRecvobj, void *pvData,
                                         int cbLen);

/*!
 * @brief Top-level server object. One instance (global) per process.
 */
class Fs_Server {
public:
    Fs_Server();
    ~Fs_Server();

    void SetWire(Fs_PfnRecv pfnRecv, Fs_PfnSend pfnSend);
    void StartMonitor();
    void HandleCommand(void *pRecvobj, int ncmd, int data, int threadNum);
    void HandleDisconnect(void *pRecvobj);
    void MonitorLoop();
    int  ActiveCount() const { return m_procs.CountActive(); }

    Fs_ProcessList    *GetProcs() { return &m_procs; }
    Fs_ConnectionList *GetConns() { return &m_conns; }
    Fs_HabList        *GetHabs()  { return &m_habs;  }
    Fs_WndList        *GetWnds()  { return &m_wnds;  }

    /*! @brief HWND of the server-side desktop window.
        @return Monotonic HWND assigned in Fs_Server(), or 0 if the
                desktop slot could not be allocated.
        @retval 0    Allocation failed.
        @retval !=0  HWND of the desktop window (normally 1). */
    ULONG GetHwndDesktop() const { return m_iHwndDesktop; }

    /*!
     * @brief Current monotonic time in milliseconds (for QMSG.time).
     * @return Millisecond timestamp from system boot / epoch.
     */
    ULONG GetCurrentTimeMs() const;

    /*!
     * @brief Current mouse cursor position in desktop coordinates.
     *
     * Returns {0,0} until the input subsystem is wired up; callers
     * should treat the value as best-effort.
     * @return Current cursor position, or {0,0} if unavailable.
     */
    POINTL GetCurrentMousePos() const;

    /*!
     * @brief Allocate a blocked-send slot.
     * @return Index in m_aBlockedSends, or -1 if full.
     */
    int AllocBlockedSend(void);

    /*!
     * @brief Free a blocked-send slot.
     * @param [in] idx  Slot index.
     */
    void FreeBlockedSend(int idx);

    /*!
     * @brief Find the first blocked send matching the criteria.
     *
     * @param [in] hmqSender    Sender queue (0 = any).
     * @param [in] hmqReceiver  Receiver queue (0 = any).
     * @return Slot index, or -1 if not found.
     */
    int FindBlockedSend(ULONG hmqSender, ULONG hmqReceiver);

    Fs_ClassList *GetClasses() { return &m_classes; }

    /*! @brief Server-wide system atom table. */
    F_ATOMTABLE *GetSystemAtoms() { return &m_sysAtoms; }

private:
    /* ---- Client lifecycle ---- */
    void HandleClientConnect(void *pRecvobj, ULONG idClient);
    void HandleClientReconnect(void *pRecvobj, ULONG idClient);
    void HandleClientExit(Fs_Thread *pThread);
    void HandleClientPing(Fs_Thread *pThread, ULONG idClient);

    /*!
     * @brief Allocate a fresh HMQ (system-wide unique, monotonic,
     *        never reused).
     * @return HMQ value; never 0.
     */
    ULONG AllocHmq();

    /* ---- Session timeout ---- */
    void ExpireSessions(time_t now);
    void TeardownThread(Fs_Thread *pThread, const char *reason);

    /* ---- Top-level dispatch by class ---- */
    void HandleGpiCall(Fs_Thread *pThread, ULONG fnCode, ULONG data);
    void HandleWinCall(Fs_Thread *pThread, ULONG fnCode, ULONG data);
    void HandleCoreCommand(Fs_Thread *pThread, ULONG ncmd, ULONG data);

    /* ---- Per-class dispatchers (uniform signature) ---- */
    ULONG DispatchGpi     (void *pRecvobj, ULONG fnCode, ULONG data,
                           PBYTE pArgs, ULONG cbArgs, PULONG pcbPayload);
    ULONG DispatchWinHab  (void *pRecvobj, ULONG fnCode, ULONG data,
                           PBYTE pArgs, ULONG cbArgs, PULONG pcbPayload);
    ULONG DispatchWinMq   (void *pRecvobj, ULONG fnCode, ULONG data,
                           PBYTE pArgs, ULONG cbArgs, PULONG pcbPayload);
    ULONG DispatchWinWnd  (void *pRecvobj, ULONG fnCode, ULONG data,
                           PBYTE pArgs, ULONG cbArgs, PULONG pcbPayload);
    ULONG DispatchWinPs   (void *pRecvobj, ULONG fnCode, ULONG data,
                           PBYTE pArgs, ULONG cbArgs, PULONG pcbPayload);
    ULONG DispatchWinDlg  (void *pRecvobj, ULONG fnCode, ULONG data,
                           PBYTE pArgs, ULONG cbArgs, PULONG pcbPayload);
    ULONG DispatchWinPtr  (void *pRecvobj, ULONG fnCode, ULONG data,
                           PBYTE pArgs, ULONG cbArgs, PULONG pcbPayload);
    ULONG DispatchWinClip (void *pRecvobj, ULONG fnCode, ULONG data,
                           PBYTE pArgs, ULONG cbArgs, PULONG pcbPayload);
    ULONG DispatchWinAtom (void *pRecvobj, ULONG fnCode, ULONG data,
                           PBYTE pArgs, ULONG cbArgs, PULONG pcbPayload);
    ULONG DispatchWinStr  (void *pRecvobj, ULONG fnCode, ULONG data,
                           PBYTE pArgs, ULONG cbArgs, PULONG pcbPayload);
    ULONG DispatchWinErr  (void *pRecvobj, ULONG fnCode, ULONG data,
                           PBYTE pArgs, ULONG cbArgs, PULONG pcbPayload);
    ULONG DispatchWinSys  (void *pRecvobj, ULONG fnCode, ULONG data,
                           PBYTE pArgs, ULONG cbArgs, PULONG pcbPayload);
    ULONG DispatchWinRect (void *pRecvobj, ULONG fnCode, ULONG data,
                           PBYTE pArgs, ULONG cbArgs, PULONG pcbPayload);
    ULONG DispatchWinInp  (void *pRecvobj, ULONG fnCode, ULONG data,
                           PBYTE pArgs, ULONG cbArgs, PULONG pcbPayload);
    ULONG DispatchWinDraw (void *pRecvobj, ULONG fnCode, ULONG data,
                           PBYTE pArgs, ULONG cbArgs, PULONG pcbPayload);
    ULONG DispatchWinFrame(void *pRecvobj, ULONG fnCode, ULONG data,
                           PBYTE pArgs, ULONG cbArgs, PULONG pcbPayload);
    ULONG DispatchWinSync (void *pRecvobj, ULONG fnCode, ULONG data,
                           PBYTE pArgs, ULONG cbArgs, PULONG pcbPayload);
    ULONG DispatchWinMisc (void *pRecvobj, ULONG fnCode, ULONG data,
                           PBYTE pArgs, ULONG cbArgs, PULONG pcbPayload);
    ULONG DispatchWin32   (void *pRecvobj, ULONG fnCode, ULONG data,
                           PBYTE pArgs, ULONG cbArgs, PULONG pcbPayload);
    ULONG DispatchWinDax  (void *pRecvobj, ULONG fnCode, ULONG data,
                           PBYTE pArgs, ULONG cbArgs, PULONG pcbPayload);

    /* ---- Response helpers ---- */
    void SendClientConfig(void *pRecvobj, Fs_Thread *pThread);
    void SendHeader(void *pRecvobj, ULONG ulStatus, ULONG ulResult,
                    ULONG cbPayload, ULONG ulLastError);

    /* Thread entry wrapper */
    static void MonitorThreadFn(void *param);

    Fs_PfnRecv        m_pfnRecv;
    Fs_PfnSend        m_pfnSend;
    volatile BOOL     m_fShutdown;
    volatile BOOL     m_fEverHadClient;
    F_ServerConfig    m_cfg;
    Fs_ProcessList    m_procs;
    Fs_ConnectionList m_conns;
    Fs_HabList        m_habs;
    Fs_WndList        m_wnds;
    Fs_ClassList      m_classes;        /*!< Window class registry. */
    F_ATOMTABLE       m_sysAtoms;       /*!< System atom table. */
    ULONG             m_iHwndDesktop;   /*!< Monotonic HWND of the desktop; 0 on failure. */
    HMTX              m_hmtxHmq;        /*!< Serializes HMQ allocation. */
    ULONG             m_ulNextHmq;      /*!< Monotonic HMQ counter; 0 reserved. */

    #define F_MAX_BLOCKED_SENDS 64
    Fs_BlockedSend m_aBlockedSends[F_MAX_BLOCKED_SENDS];
    HMTX           m_hmtxBlokedSends;


};

#endif /* FS_SERVER_HPP */
