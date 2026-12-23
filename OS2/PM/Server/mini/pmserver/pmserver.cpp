/*! @file pmserver.cpp
    @brief osFree PM server with session management.

    The server itself lives in Fs_Server. main() reads fpmsrv.ini,
    initialises the debug subsystem with the config-derived levels,
    constructs Fs_Server (so its ctor logs go to pmserver.log, not
    the DllMain default freepm.log), loads transport, wires its send/recv
    functions into Fs_Server, starts the monitor thread, and enters
    the transport accept loop. Shutdown is handled by the monitor thread:
    when the last client session ends, it calls exit(0), which runs
    atexit() and lets the OS tear down the remaining transport threads.
*/

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <signal.h>
#include "pmserver.hpp"

/*! @brief Server-specific debug configuration.
 *
 * The defaults below are used only if the corresponding keys are not
 * present in fpmsrv.ini. The path is hardcoded for now; a server-side
 * .ini reader will replace it later.
 */
static const F_DbgConfig F_DBG_SERVER_CFG = {
    "pmserver.log",
    F_DBG_DEFAULT_ROTATENUMBER,
    F_DBG_DEFAULT_ROTATESIZE,
    F_DBG_DEFAULT_BUFFERED,
    F_DBG_DEFAULT_ANSICOLOR,
    F_DBG_DEFAULT_BEEPONFATAL,
    F_DBG_DEFAULT_USESYSLOG,
    F_DBG_DEFAULT_THRESHOLDLEVEL
};

#if defined(__OS2__) || defined(__OS2V2__)
/*!
 * @def PMCAPIENTRY
 * @brief Calling convention for PMTCP handler/callback typedefs (OS/2).
 */
#define PMCAPIENTRY _System
#elif defined(__WIN32__) || defined(_WIN32)
/*!
 * @def PMCAPIENTRY
 * @brief Calling convention for PMTCP handler/callback typedefs (Win32).
 */
#define PMCAPIENTRY __stdcall
#endif

/*! @brief PMTCP per-connection command handler. */
typedef void (PMCAPIENTRY *PMC_HANDLER)(void *obj, int ncmd, int data, int threadNum);
/*! @brief PMTCP accept-loop entry point. */
typedef APIRET (PMCAPIENTRY *PMC_START_SRV)(void *handl, void *disc_cb);
/*! @brief PMTCP blocking receive. */
typedef APIRET (PMCAPIENTRY *PMC_RECV_DATA)(void *recvobj, void *data, int *len, int maxlen);
/*! @brief PMTCP blocking send. */
typedef APIRET (PMCAPIENTRY *PMC_SEND_DATA)(void *recvobj, void *data, int len);

/*! @brief Server-side configuration (from fpmsrv.ini).
    Read in main() before any F_DbgPrint call. Fs_Server's ctor copies
    it into m_cfg. Non-static: Fs_server.cpp declares it extern. */
F_ServerConfig FPMs_config;

/*! @brief The server object. Constructed in main() after F_DbgInit
    so its ctor logs land in pmserver.log (not the DllMain default). */
Fs_Server *g_pServer = NULL;

/*! @brief Transport mutex handle; also the presence marker. */
static HMTX g_hmtx = 0;

/*!
 * @brief Create the named presence mutex semaphore.
 *
 * Used to ensure only a single instance of the PM server is running.
 *
 * @return APIRET status code from DosCreateMutexSem.
 * @retval NO_ERROR              Mutex created successfully.
 * @retval ERROR_DUPLICATE_NAME  Server instance is already running.
 */
int SetupSemaphore(void)
{
    return DosCreateMutexSem((PSZ)FREEPM_MUTEX_NAME, &g_hmtx, 0, FALSE);
}

/*!
 * @brief Close and release the presence mutex semaphore if open.
 */
void CleanupSemaphore(void)
{
    HMTX hmtx = g_hmtx;
    if (hmtx != 0) {
        g_hmtx = 0;
        DosCloseMutexSem(hmtx);
    }
}

/*!
 * @brief atexit/signal cleanup: close the presence mutex.
 */
static void CleanupServer(void)
{
    F_DbgEnterContext("Cleaning up");
    CleanupSemaphore();
    F_DbgExitContext("done");
}

/*!
 * @brief SIGINT/SIGTERM/etc handler: cleanup and _exit(1).
 * @param [in] sig  Signal number (unused).
 */
static void SignalHandler(int sig)
{
    signal(sig, SIG_DFL);
    CleanupSemaphore();
    _exit(EXIT_FAILURE);
}

/*!
 * @brief PMTCP command handler: forwards to Fs_Server::HandleCommand.
 * @param [in] recvobj    Transport connection handle.
 * @param [in] ncmd       Wire command code (class + opcode).
 * @param [in] data       Primary argument (class-specific).
 * @param [in] threadNum  PMTCP server thread index.
 */
static void PMCAPIENTRY pm_handler(void *recvobj, int ncmd, int data, int threadNum)
{
    int ctx = F_DbgCtxEnterf(F_DBG_SEC_PMSERVER, F_DBG_LVL_VERBOSE,
                             "pm_handler(ncmd=%d, data=%d, thread=%d)",
                             ncmd, data, threadNum);
    if (g_pServer) g_pServer->HandleCommand(recvobj, ncmd, data, threadNum);
    F_DbgCtxExitf(ctx, "done");
}

/*!
 * @brief PMTCP disconnect callback: forwards to Fs_Server::HandleDisconnect.
 * @param [in] recvobj  Transport connection handle being dropped.
 */
static void PMCAPIENTRY pm_disconnect(void *recvobj)
{
    int ctx = F_DbgCtxEnterf(F_DBG_SEC_PMSERVER, F_DBG_LVL_VERBOSE,
                             "pm_disconnect(recvobj=%p)", recvobj);
    if (g_pServer) g_pServer->HandleDisconnect(recvobj);
    F_DbgCtxExitf(ctx, "done");
}

/*!
 * @brief Install SignalHandler for standard termination and fault signals.
 *
 * Registers handlers for SIGINT, SIGTERM, SIGABRT, SIGBREAK, SIGFPE,
 * SIGSEGV, and SIGILL.
 *
 * @return Status code.
 * @retval NO_ERROR      All signal handlers installed successfully.
 * @retval EXIT_FAILURE  Failed to register one or more signal handlers.
 */
int SetupSignals(void)
{
    if (SIG_ERR == signal(SIGINT, SignalHandler))
    {
        F_DbgPrint(F_DBG_SEC_PMSERVER, F_DBG_LVL_ERROR,
                   DBG_TAG ": Could not set SIGINT");
        return EXIT_FAILURE;
    }
    if (SIG_ERR == signal(SIGTERM, SignalHandler))
    {
        F_DbgPrint(F_DBG_SEC_PMSERVER, F_DBG_LVL_ERROR,
                   DBG_TAG ": Could not set SIGTERM");
        return EXIT_FAILURE;
    }
    if (SIG_ERR == signal(SIGABRT, SignalHandler))
    {
        F_DbgPrint(F_DBG_SEC_PMSERVER, F_DBG_LVL_ERROR,
                   DBG_TAG ": Could not set SIGABRT");
        return EXIT_FAILURE;
    }
    if (SIG_ERR == signal(SIGBREAK, SignalHandler))
    {
        F_DbgPrint(F_DBG_SEC_PMSERVER, F_DBG_LVL_ERROR,
                   DBG_TAG ": Could not set SIGBREAK");
        return EXIT_FAILURE;
    }
    if (SIG_ERR == signal(SIGFPE, SignalHandler))
    {
        F_DbgPrint(F_DBG_SEC_PMSERVER, F_DBG_LVL_ERROR,
                   DBG_TAG ": Could not set SIGFPE");
        return EXIT_FAILURE;
    }
    if (SIG_ERR == signal(SIGSEGV, SignalHandler))
    {
        F_DbgPrint(F_DBG_SEC_PMSERVER, F_DBG_LVL_ERROR,
                   DBG_TAG ": Could not set SIGSEGV");
        return EXIT_FAILURE;
    }
    if (SIG_ERR == signal(SIGILL, SignalHandler))
    {
        F_DbgPrint(F_DBG_SEC_PMSERVER, F_DBG_LVL_ERROR,
                   DBG_TAG ": Could not set SIGILL");
        return EXIT_FAILURE;
    }

    return NO_ERROR;
}

/*!
 * @brief Process entry point.
 *
 * Order matters:
 *   1. Read fpmsrv.ini into FPMs_config (before any F_DbgPrint).
 *   2. F_DbgInit with levels from FPMs_config.debugOptions and the
 *      server logfile pmserver.log. Per F_debug spec §11.4, F_DbgInit
 *      does not open the log file: the first write below creates it.
 *      Any file the DllMain default might have opened is closed here;
 *      freepm.log never appears for this process.
 *   3. Create the presence mutex.
 *   4. Load transport dll and resolve ordinals 8/11/9.
 *   5. Construct Fs_Server (ctor picks up FPMs_config).
 *   6. Start monitor, enter PMTCP accept loop.
 *
 * @param [in] argc  Argument count (unused).
 * @param [in] argv  Argument vector (unused).
 * @return Error code.
 * @retval NO_ERROR      Accept loop exited cleanly.
 * @retval EXIT_FAILURE  Init or accept loop failed.
 */
int main(int argc, char *argv[])
{
    HMODULE hmod = 0;
    APIRET  rc;
    PFN     pfn = 0;
    PMC_START_SRV pStartSrv = 0;
    char    szFail[256];

    (void)argv;

    /* 1. Config first, before any F_DbgPrint. */
    FPMs_config.Read("fpmsrv.ini");

    /* 2. Debug init with levels from the config. */
    F_DbgInit(&F_DBG_SERVER_CFG, FPMs_config.debugOptions);

    /* 3. Enter to PMSERVER debug context */
    F_DbgEnterContext("arg=%d", argc);

    /* 4. Setup signals handler */
    atexit(CleanupServer);
    rc = SetupSignals();
    if (rc != NO_ERROR) 
    {
        F_DbgExitContext("failed signal setup, rc=%u", rc);
        return EXIT_FAILURE;
    }

    /* 5. Create semaphore */
    rc = SetupSemaphore();
    if (rc == ERROR_DUPLICATE_NAME) {
        F_DbgPrint(F_DBG_SEC_PMSERVER, F_DBG_LVL_INFO,
                   DBG_TAG ": server is already running ('%s' exists)",
                   FREEPM_MUTEX_NAME);
        F_DbgExitContext("already running");
        return NO_ERROR;
    }
    if (rc != NO_ERROR) {
        F_DbgPrint(F_DBG_SEC_PMSERVER, F_DBG_LVL_ERROR,
                   DBG_TAG ": failed to create mutex '%s', rc=%u",
                   FREEPM_MUTEX_NAME, rc);
        F_DbgExitContext("failed mutex creation, rc=%u", rc);
        return EXIT_FAILURE;
    }

    /* 6. Load transport */
    {
        PSZ  pszValue = NULL;
        char szBackend[256];

        if (DosScanEnv((PSZ)"PM_COMM_BACKEND", &pszValue) == 0 && pszValue != NULL && pszValue[0] != '\0')
            strncpy(szBackend, (const char *)pszValue, sizeof(szBackend) - 1);
        else if (FPMs_config.BackendName[0] != '\0')
            strncpy(szBackend, FPMs_config.BackendName, sizeof(szBackend) - 1);
        else
            strcpy(szBackend, FREEPM_TRANSPORT);
        szBackend[sizeof(szBackend) - 1] = '\0';

        F_DbgPrint(F_DBG_SEC_PMSERVER, F_DBG_LVL_INFO,
                   DBG_TAG ": loading transport backend '%s'", szBackend);

        rc = DosLoadModule(szFail, sizeof(szFail), (PSZ)szBackend, &hmod);
        if (rc != NO_ERROR) {
            F_DbgPrint(F_DBG_SEC_PMSERVER, F_DBG_LVL_ERROR,
                       DBG_TAG ": cannot load %s.DLL (module '%s'), rc=%u",
                       szBackend, szFail, rc);
            F_DbgExitContext("failed load %s, rc=%u", szBackend, rc);
            return EXIT_FAILURE;
        }
    }

    rc = DosQueryProcAddr(hmod, 8, 0, &pfn);   /* Fs_TrnRunListener */
    if (rc != NO_ERROR) {
        F_DbgPrint(F_DBG_SEC_PMSERVER, F_DBG_LVL_ERROR,
                   DBG_TAG ": missing ordinal 8");
        F_DbgExitContext("missing ordinal 8, rc=%u", rc);
        return EXIT_FAILURE;
    }
    pStartSrv = (PMC_START_SRV)pfn;

    {
        PMC_RECV_DATA pfnRecv = NULL;
        PMC_SEND_DATA pfnSend = NULL;

        rc = DosQueryProcAddr(hmod, 11, 0, &pfn);   /* Fs_TrnGetData */
        if (rc != NO_ERROR) {
            F_DbgPrint(F_DBG_SEC_PMSERVER, F_DBG_LVL_ERROR,
                       DBG_TAG ": missing ordinal 11");
            F_DbgExitContext("missing ordinal 11, rc=%u", rc);
            return EXIT_FAILURE;
        }
        pfnRecv = (PMC_RECV_DATA)pfn;

        rc = DosQueryProcAddr(hmod, 9, 0, &pfn);    /* Fs_TrnPostData */
        if (rc != NO_ERROR) {
            F_DbgPrint(F_DBG_SEC_PMSERVER, F_DBG_LVL_ERROR,
                       DBG_TAG ": missing ordinal 9");
            F_DbgExitContext("missing ordinal 9, rc=%u", rc);
            return EXIT_FAILURE;
        }
        pfnSend = (PMC_SEND_DATA)pfn;

        /* 7. Construct the server now. Ctor picks up FPMs_config and
              its log line lands in pmserver.log. */
        g_pServer = new Fs_Server();
        if (!g_pServer) {
            F_DbgPrint(F_DBG_SEC_PMSERVER, F_DBG_LVL_ERROR,
                       DBG_TAG ": new Fs_Server() failed");
            F_DbgExitContext("new Fs_Server() failed");
            return EXIT_FAILURE;
        }

        g_pServer->SetWire((Fs_PfnRecv)pfnRecv, (Fs_PfnSend)pfnSend);
    }

    /* 8. Start monitor */
    g_pServer->StartMonitor();

    F_DbgPrint(F_DBG_SEC_PMSERVER, F_DBG_LVL_INFO,
               DBG_TAG ": monitor thread started");

    /* 9. Start listener */
    rc = pStartSrv((void*)pm_handler, (void*)pm_disconnect);
    F_DbgExitContext("main %u", rc);

    return rc;
}
