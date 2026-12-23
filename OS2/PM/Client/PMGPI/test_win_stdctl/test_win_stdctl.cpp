/*!
 * @file test_win_stdctl.cpp
 * @brief S3: standard window-class procedures (WC_FRAME, WC_TITLEBAR,
 *        WC_BUTTON) and DefWindowProc fallback.
 *
 * Checks that:
 *   - WM_PAINT for WC_FRAME / WC_TITLEBAR / WC_BUTTON / TestClass does
 *     not destroy the window;
 *   - WM_CLOSE for WC_FRAME destroys the window (via FrameWndProc);
 *   - WM_CLOSE for TestClass / WC_BUTTON destroys the window (via
 *     DefWindowProc fallback);
 *   - WM_PAINT for TestClass leaves the window alive (DefWindowProc -> 0);
 *   - BM_SETHILITE, BM_SETCHECK, BM_CLICK on WC_BUTTON queue repaint and
 *     owner notifications (WM_COMMAND / WM_CONTROL).
 */
#define INCL_PM
#define INCL_WINWINDOWMGR
#define INCL_WINMESSAGEMGR
#define INCL_WINBUTTONS
#define INCL_DOSPROCESS
#include <F_platform.h>

#include <stdio.h>

static int g_fail = 0;

/*! @brief Print PASS/FAIL line and increment g_fail on failure. */
static void check(int ok, const char *msg) {
    printf("[%s] %s\n", ok ? "PASS" : "FAIL", msg);
    if (!ok) g_fail++;
}

/*! @brief Helper to create a visible top-level or child window. */
static HWND create(HWND parent, const char *cls, const char *title,
                   LONG x, LONG y, LONG cx, LONG cy)
{
    return WinCreateWindow(parent, cls, title,
                           WS_VISIBLE,
                           x, y, cx, cy,
                           NULLHANDLE, HWND_TOP, 0, NULL, NULL);
}

/*! @brief Post one message with parameters and dispatch it. */
static void post_and_dispatch(HAB hab, HWND hwnd, ULONG msg,
                              MPARAM mp1, MPARAM mp2)
{
    QMSG qmsg;
    BOOL rc;

    rc = WinPostMsg(hwnd, msg, mp1, mp2);
    check(rc, "WinPostMsg");
    if (!rc) return;

    rc = WinGetMsg(hab, &qmsg, NULLHANDLE, 0, 0);
    check(rc, "WinGetMsg");
    if (!rc) return;

    (void)WinDispatchMsg(hab, &qmsg);
}

/*!
 * @brief Test entry point.
 * @return 0 if all checks pass, 1 otherwise.
 */
int main(void)
{
    HAB   hab;
    HMQ   hmq;
    HWND  hwnd;

    hab = WinInitialize(0);
    check(hab != 0, "WinInitialize");
    if (!hab) return 1;

    hmq = WinCreateMsgQueue(hab, 0);
    check(hmq != NULLHANDLE, "WinCreateMsgQueue");
    if (hmq == NULLHANDLE) goto terminate;

    /* S3-1: WC_FRAME + WM_PAINT -> window stays alive. */
    hwnd = create(HWND_DESKTOP, "WC_FRAME", "Frame", 50, 50, 200, 100);
    check(hwnd != NULLHANDLE, "S3-1: create WC_FRAME");
    if (hwnd) {
        check(WinOpenWindowDC(hwnd) != NULLHANDLE, "S3-1: WinOpenWindowDC");
        post_and_dispatch(hab, hwnd, WM_PAINT, 0, 0);
        check(WinDestroyWindow(hwnd), "S3-1: window alive after WM_PAINT");
    }

    /* S3-2: WC_TITLEBAR + WM_PAINT -> window stays alive. */
    hwnd = create(HWND_DESKTOP, "WC_TITLEBAR", "Bar", 50, 50, 200, 20);
    check(hwnd != NULLHANDLE, "S3-2: create WC_TITLEBAR");
    if (hwnd) {
        check(WinOpenWindowDC(hwnd) != NULLHANDLE, "S3-2: WinOpenWindowDC");
        post_and_dispatch(hab, hwnd, WM_PAINT, 0, 0);
        check(WinDestroyWindow(hwnd), "S3-2: window alive after WM_PAINT");
    }

    /* S3-3: WC_FRAME + WM_CLOSE -> window destroyed (FrameWndProc). */
    hwnd = create(HWND_DESKTOP, "WC_FRAME", "FrameClose", 50, 50, 200, 100);
    check(hwnd != NULLHANDLE, "S3-3: create WC_FRAME");
    if (hwnd) {
        post_and_dispatch(hab, hwnd, WM_CLOSE, 0, 0);
        check(!WinDestroyWindow(hwnd), "S3-3: window gone after WM_CLOSE");
    }

    /* S3-4: TestClass + WM_CLOSE -> window destroyed (DefWindowProc). */
    hwnd = create(HWND_DESKTOP, "TestClass", "DefClose", 50, 50, 200, 100);
    check(hwnd != NULLHANDLE, "S3-4: create TestClass");
    if (hwnd) {
        post_and_dispatch(hab, hwnd, WM_CLOSE, 0, 0);
        check(!WinDestroyWindow(hwnd), "S3-4: window gone after WM_CLOSE");
    }

    /* S3-5: TestClass + WM_PAINT -> window stays alive (DefWindowProc). */
    hwnd = create(HWND_DESKTOP, "TestClass", "DefPaint", 50, 50, 200, 100);
    check(hwnd != NULLHANDLE, "S3-5: create TestClass");
    if (hwnd) {
        post_and_dispatch(hab, hwnd, WM_PAINT, 0, 0);
        check(WinDestroyWindow(hwnd), "S3-5: window alive after WM_PAINT");
    }

    /* S3-6: WC_BUTTON + WM_PAINT -> window stays alive. */
    hwnd = create(HWND_DESKTOP, "WC_BUTTON", "OK", 50, 50, 80, 25);
    check(hwnd != NULLHANDLE, "S3-6: create WC_BUTTON");
    if (hwnd) {
        check(WinOpenWindowDC(hwnd) != NULLHANDLE, "S3-6: WinOpenWindowDC");
        post_and_dispatch(hab, hwnd, WM_PAINT, 0, 0);
        check(WinDestroyWindow(hwnd), "S3-6: window alive after WM_PAINT");
    }

    /* S3-7: WC_BUTTON + BM_CLICK / WM_CLOSE -> DefWindowProc destroys. */
    hwnd = create(HWND_DESKTOP, "WC_BUTTON", "Cancel", 50, 50, 80, 25);
    check(hwnd != NULLHANDLE, "S3-7: create WC_BUTTON");
    if (hwnd) {
        post_and_dispatch(hab, hwnd, BM_CLICK, 0, 0);
        post_and_dispatch(hab, hwnd, WM_CLOSE, 0, 0);
        check(!WinDestroyWindow(hwnd), "S3-7: window gone after WM_CLOSE");
    }

    /* S3-8: WC_BUTTON BM_SETHILITE queues WM_PAINT -> dispatch & verify. */
    hwnd = create(HWND_DESKTOP, "WC_BUTTON", "HiliteBtn", 160, 50, 80, 25);
    check(hwnd != NULLHANDLE, "S3-8: create WC_BUTTON");
    if (hwnd) {
        QMSG qmsg;
        check(WinOpenWindowDC(hwnd) != NULLHANDLE, "S3-8: WinOpenWindowDC");
        post_and_dispatch(hab, hwnd, BM_SETHILITE, MPFROMSHORT(TRUE), 0);
        /* BM_SETHILITE queued WM_PAINT on the server */
        check(WinGetMsg(hab, &qmsg, NULLHANDLE, 0, 0), "S3-8: got queued WM_PAINT");
        check(qmsg.msg == WM_PAINT && qmsg.hwnd == hwnd, "S3-8: msg is WM_PAINT");
        (void)WinDispatchMsg(hab, &qmsg);
        check(WinDestroyWindow(hwnd), "S3-8: window alive");
    }

    /* S3-9: BS_AUTOCHECKBOX + BM_CLICK queues WM_PAINT and WM_CONTROL. */
    {
        HWND hOwner = create(HWND_DESKTOP, "WC_FRAME", "ChkHost", 160, 90, 150, 60);
        HWND hChk   = WinCreateWindow(hOwner, "WC_BUTTON", "Check",
                                      WS_VISIBLE | BS_AUTOCHECKBOX,
                                      10, 10, 90, 20,
                                      hOwner, HWND_TOP, 101, NULL, NULL);
        check(hOwner != NULLHANDLE && hChk != NULLHANDLE, "S3-9: create BS_AUTOCHECKBOX");
        if (hOwner && hChk) {
            QMSG qmsg;
            WinOpenWindowDC(hChk);
            post_and_dispatch(hab, hChk, BM_CLICK, 0, 0);

            /* Expect WM_PAINT for hChk and WM_CONTROL for hOwner */
            check(WinGetMsg(hab, &qmsg, NULLHANDLE, 0, 0), "S3-9: msg 1");
            check(qmsg.msg == WM_PAINT && qmsg.hwnd == hChk, "S3-9: msg 1 is WM_PAINT");
            (void)WinDispatchMsg(hab, &qmsg);

            check(WinGetMsg(hab, &qmsg, NULLHANDLE, 0, 0), "S3-9: msg 2");
            check(qmsg.msg == WM_CONTROL && qmsg.hwnd == hOwner, "S3-9: msg 2 is WM_CONTROL");
            check(SHORT1FROMMP(qmsg.mp1) == 101 && SHORT2FROMMP(qmsg.mp1) == BN_CLICKED,
                  "S3-9: WM_CONTROL id=101 BN_CLICKED");
            (void)WinDispatchMsg(hab, &qmsg);
        }
        if (hOwner) WinDestroyWindow(hOwner);
    }

    /* S3-10: BS_AUTORADIOBUTTON group + BM_CLICK unchecks sibling. */
    {
        HWND hOwner = create(HWND_DESKTOP, "WC_FRAME", "RadioHost", 50, 160, 220, 80);
        HWND hR1    = WinCreateWindow(hOwner, "WC_BUTTON", "R1",
                                      WS_VISIBLE | WS_GROUP | BS_AUTORADIOBUTTON,
                                      10, 40, 80, 20,
                                      hOwner, HWND_TOP, 201, NULL, NULL);
        HWND hR2    = WinCreateWindow(hOwner, "WC_BUTTON", "R2",
                                      WS_VISIBLE | BS_AUTORADIOBUTTON,
                                      10, 10, 80, 20,
                                      hOwner, HWND_TOP, 202, NULL, NULL);
        check(hOwner && hR1 && hR2, "S3-10: create radio group");
        if (hOwner && hR1 && hR2) {
            QMSG qmsg;
            WinOpenWindowDC(hR1);
            WinOpenWindowDC(hR2);

            /* Select R1 first */
            post_and_dispatch(hab, hR1, BM_CLICK, 0, 0);
            WinGetMsg(hab, &qmsg, NULLHANDLE, 0, 0); (void)WinDispatchMsg(hab, &qmsg); /* WM_PAINT R1 */
            WinGetMsg(hab, &qmsg, NULLHANDLE, 0, 0); (void)WinDispatchMsg(hab, &qmsg); /* WM_CONTROL */

            /* Now select R2 -> R1 should receive WM_PAINT (unchecked), R2 WM_PAINT, hOwner WM_CONTROL */
            post_and_dispatch(hab, hR2, BM_CLICK, 0, 0);
            check(WinGetMsg(hab, &qmsg, NULLHANDLE, 0, 0) && qmsg.msg == WM_PAINT && qmsg.hwnd == hR1,
                  "S3-10: R1 repainted (unchecked)");
            (void)WinDispatchMsg(hab, &qmsg);

            check(WinGetMsg(hab, &qmsg, NULLHANDLE, 0, 0) && qmsg.msg == WM_PAINT && qmsg.hwnd == hR2,
                  "S3-10: R2 repainted (checked)");
            (void)WinDispatchMsg(hab, &qmsg);

            check(WinGetMsg(hab, &qmsg, NULLHANDLE, 0, 0) && qmsg.msg == WM_CONTROL && qmsg.hwnd == hOwner,
                  "S3-10: owner notified");
            (void)WinDispatchMsg(hab, &qmsg);
        }
        if (hOwner) WinDestroyWindow(hOwner);
    }

    check(WinDestroyMsgQueue(hmq), "WinDestroyMsgQueue");

terminate:
    WinTerminate(hab);

    printf("\n%s (%d)\n", g_fail ? "FAIL" : "PASS", g_fail);
    return g_fail ? 1 : 0;
}

