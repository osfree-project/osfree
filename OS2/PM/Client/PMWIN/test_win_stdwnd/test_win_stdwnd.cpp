/*!
 * @file test_win_stdwnd.cpp
 * @brief Visual test for WinCreateStdWindow without a client window.
 */
#define INCL_PM
#define INCL_DOS
#include <F_platform.h>

#include <stdio.h>
#include <string.h>

/*! @brief Passed assertion counter. */
static int g_cPass = 0;
/*! @brief Failed assertion counter. */
static int g_cFail = 0;

/*!
 * @brief Record a single test assertion result.
 * @param [in] cond     Assertion condition.
 * @param [in] pszName  Human-readable assertion description.
 */
static void check(BOOL cond, const char *pszName)
{
    if (cond) {
        printf("[PASS] %s\n", pszName);
        g_cPass++;
    } else {
        printf("[FAIL] %s\n", pszName);
        g_cFail++;
    }
}

/*!
 * @brief Test entry point: creates a standard frame window with no client,
 *        paints all frame controls, pauses to inspect the screen, then closes.
 * @return 0 on success, 1 on failure.
 * @retval 0  All checks passed.
 * @retval 1  One or more checks failed.
 */
int main(void)
{
    HAB   hab = WinInitialize(0);
    HMQ   hmq = WinCreateMsgQueue(hab, 0);
    ULONG flFlags     = FCF_STANDARD;
    HWND  hwndFrame   = NULLHANDLE;
    HWND  hwndClient  = (HWND)0x1234;
    HWND  hwndTitle   = NULLHANDLE;
    HWND  hwndMenu    = NULLHANDLE;
    HWND  hwndSysMenu = NULLHANDLE;
    HWND  hwndMinMax  = NULLHANDLE;
    QMSG  qmsg;

    check(hab != NULLHANDLE && hmq != NULLHANDLE, "Init HAB/HMQ");

    hwndFrame = WinCreateStdWindow(HWND_DESKTOP,
                                   WS_VISIBLE,
                                   &flFlags,
                                   NULL,
                                   (PCSZ)"FreePM Frame Only",
                                   0L,
                                   NULLHANDLE,
                                   0L,
                                   &hwndClient);

    check(hwndFrame != NULLHANDLE, "WinCreateStdWindow returned valid hwndFrame");
    check(hwndClient == NULLHANDLE, "hwndClient is NULLHANDLE when pszClientClass=NULL");

    hwndTitle   = WinWindowFromID(hwndFrame, FID_TITLEBAR);
    hwndSysMenu = WinWindowFromID(hwndFrame, FID_SYSMENU);
    hwndMinMax  = WinWindowFromID(hwndFrame, FID_MINMAX);
    hwndMenu    = WinWindowFromID(hwndFrame, FID_MENU);

    check(hwndTitle   != NULLHANDLE, "FID_TITLEBAR created");
    check(hwndSysMenu != NULLHANDLE, "FID_SYSMENU created");
    check(hwndMinMax  != NULLHANDLE, "FID_MINMAX created");
    check(hwndMenu    != NULLHANDLE, "FID_MENU created");

    /* Position and size the frame window on screen */
    check(WinSetWindowPos(hwndFrame, HWND_TOP,
                          80, 60, 460, 320,
                          SWP_SIZE | SWP_MOVE | SWP_SHOW | SWP_ACTIVATE),
          "WinSetWindowPos(80,60, 460x320)");

    /* Insert sample action-bar items so FID_MENU is visible */
    if (hwndMenu != NULLHANDLE) {
        MENUITEM mi;
        memset(&mi, 0, sizeof(mi));
        mi.iPosition = MIT_END;
        mi.afStyle   = MIS_TEXT;
        mi.id        = 101;
        WinSendMsg(hwndMenu, MM_INSERTITEM, MPFROMP(&mi), MPFROMP("File"));
        mi.id        = 102;
        WinSendMsg(hwndMenu, MM_INSERTITEM, MPFROMP(&mi), MPFROMP("Help"));
    }

    /* Paint frame and its standard controls */
    WinSendMsg(hwndFrame, WM_PAINT, 0, 0);
    if (hwndSysMenu != NULLHANDLE) WinSendMsg(hwndSysMenu, WM_PAINT, 0, 0);
    if (hwndTitle   != NULLHANDLE) WinSendMsg(hwndTitle,   WM_PAINT, 0, 0);
    if (hwndMinMax  != NULLHANDLE) WinSendMsg(hwndMinMax,  WM_PAINT, 0, 0);
    if (hwndMenu    != NULLHANDLE) WinSendMsg(hwndMenu,    WM_PAINT, 0, 0);

    /* Drain any queued messages */
    while (WinPeekMsg(hab, &qmsg, NULLHANDLE, 0, 0, PM_REMOVE)) {
        if (qmsg.msg == WM_QUIT)
            break;
        WinDispatchMsg(hab, &qmsg);
    }

    /* Keep the window visible for 2 seconds to inspect the rendering */
    DosSleep(2000);

    check(WinDestroyWindow(hwndFrame), "WinDestroyWindow(hwndFrame)");

    WinDestroyMsgQueue(hmq);
    WinTerminate(hab);

    printf("\nSummary: PASS=%d FAIL=%d\n", g_cPass, g_cFail);
    return (g_cFail == 0) ? 0 : 1;
}
