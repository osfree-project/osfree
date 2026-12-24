/*!
 * @file test_win_stdctl.cpp
 * @brief S3: standard window-class procedures (WC_FRAME, WC_TITLEBAR,
 *        WC_BUTTON) and DefWindowProc fallback.
 *
 * Checks that:
 *   - WM_PAINT for WC_FRAME / WC_TITLEBAR / WC_BUTTON / TestClass does
 *     not destroy the window;
 *   - WM_CLOSE for WC_FRAME destroys the window (via FrameWndProc);
 *   - WM_CLOSE for TestClass / WC_BUTTON posts WM_QUIT and leaves the
 *     window alive (via DefWindowProc fallback);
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
#include <string.h>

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

    /* S3-4: TestClass + WM_CLOSE -> DefWindowProc posts WM_QUIT, window stays alive. */
    hwnd = create(HWND_DESKTOP, "TestClass", "DefClose", 50, 50, 200, 100);
    check(hwnd != NULLHANDLE, "S3-4: create TestClass");
    if (hwnd) {
        QMSG qmsg;
        post_and_dispatch(hab, hwnd, WM_CLOSE, 0, 0);
        check(!WinGetMsg(hab, &qmsg, NULLHANDLE, 0, 0) && qmsg.msg == WM_QUIT,
              "S3-4: DefWindowProc posted WM_QUIT on WM_CLOSE");
        check(WinDestroyWindow(hwnd), "S3-4: window still alive after DefWindowProc(WM_CLOSE)");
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

    /* S3-7: WC_BUTTON + BM_CLICK / WM_CLOSE -> DefWindowProc posts WM_QUIT. */
    hwnd = create(HWND_DESKTOP, "WC_BUTTON", "Cancel", 50, 50, 80, 25);
    check(hwnd != NULLHANDLE, "S3-7: create WC_BUTTON");
    if (hwnd) {
        QMSG qmsg;
        post_and_dispatch(hab, hwnd, BM_CLICK, 0, 0);

        post_and_dispatch(hab, hwnd, WM_CLOSE, 0, 0);
        check(!WinGetMsg(hab, &qmsg, NULLHANDLE, 0, 0) && qmsg.msg == WM_QUIT,
              "S3-7: DefWindowProc posted WM_QUIT on WM_CLOSE");
        check(WinDestroyWindow(hwnd), "S3-7: button still alive after DefWindowProc(WM_CLOSE)");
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

    /* S3-11: WC_STATIC (SS_GROUPBOX, SS_FGNDFRAME, SM_SETHANDLE) */
    {
        HWND hGrp = WinCreateWindow(HWND_DESKTOP, "WC_STATIC", "Group",
                                    WS_VISIBLE | SS_GROUPBOX,
                                    280, 50, 140, 90,
                                    NULLHANDLE, HWND_TOP, 301, NULL, NULL);
        HWND hRect = WinCreateWindow(HWND_DESKTOP, "WC_STATIC", "",
                                     WS_VISIBLE | SS_FGNDRECT,
                                     295, 65, 40, 25,
                                     NULLHANDLE, HWND_TOP, 302, NULL, NULL);
        check(hGrp != NULLHANDLE && hRect != NULLHANDLE, "S3-11: create WC_STATIC");
        if (hGrp && hRect) {
            WinOpenWindowDC(hGrp);
            WinOpenWindowDC(hRect);
            post_and_dispatch(hab, hGrp, WM_PAINT, 0, 0);
            post_and_dispatch(hab, hRect, WM_PAINT, 0, 0);
            post_and_dispatch(hab, hGrp, SM_SETHANDLE, MPFROMLONG(0x1234), 0);
            check(WinDestroyWindow(hRect), "S3-11: destroy rect");
            check(WinDestroyWindow(hGrp), "S3-11: destroy group");
        }
    }

    /* S3-12: WC_TITLEBAR close button click emulation -> closes parent WC_FRAME. */
    {
        HWND hFrame = create(HWND_DESKTOP, "WC_FRAME", "TitleCloseTest", 50, 260, 200, 100);
        HWND hTitle = WinCreateWindow(hFrame, "WC_TITLEBAR", "TitleBar",
                                      WS_VISIBLE,
                                      0, 80, 200, 20,
                                      hFrame, HWND_TOP, FID_TITLEBAR, NULL, NULL);
        check(hFrame != NULLHANDLE && hTitle != NULLHANDLE, "S3-12: create frame + titlebar");
        if (hFrame && hTitle) {
            QMSG   qmsg;
            MPARAM mpClosePt = MPFROM2SHORT(190, 10); /* center of close cross */

            WinOpenWindowDC(hTitle);

            /* 1. Press left mouse button on close cross */
            post_and_dispatch(hab, hTitle, WM_BUTTON1DOWN, mpClosePt, 0);
            /* Consume queued WM_PAINT (pressed close box) */
            check(WinGetMsg(hab, &qmsg, NULLHANDLE, 0, 0) && qmsg.msg == WM_PAINT,
                  "S3-12: titlebar WM_PAINT on press");
            (void)WinDispatchMsg(hab, &qmsg);

            /* 2. Release left mouse button on close cross */
            post_and_dispatch(hab, hTitle, WM_BUTTON1UP, mpClosePt, 0);

            /* Consume queued WM_PAINT (unpressed) and WM_SYSCOMMAND(SC_CLOSE) -> WM_CLOSE */
            while (WinGetMsg(hab, &qmsg, NULLHANDLE, 0, 0)) {
                (void)WinDispatchMsg(hab, &qmsg);
                if (qmsg.msg == WM_CLOSE && qmsg.hwnd == hFrame)
                    break;
            }

            /* 3. Verify frame and child titlebar were destroyed by close chain */
            check(!WinDestroyWindow(hFrame), "S3-12: frame destroyed via titlebar close click");
        }
    }

    /* S3-13: WC_ENTRYFIELD (ES_MARGIN, WM_PAINT, WM_CHAR -> EN_CHANGE) */
    {
        HWND hOwner = create(HWND_DESKTOP, "WC_FRAME", "EfHost", 280, 160, 180, 60);
        HWND hEf    = WinCreateWindow(hOwner, "WC_ENTRYFIELD", "abc",
                                      WS_VISIBLE | ES_MARGIN,
                                      285, 170, 140, 22,
                                      hOwner, HWND_TOP, 401, NULL, NULL);
        check(hOwner != NULLHANDLE && hEf != NULLHANDLE, "S3-13: create WC_ENTRYFIELD");
        if (hOwner && hEf) {
            QMSG qmsg;
            WinOpenWindowDC(hEf);
            post_and_dispatch(hab, hEf, WM_PAINT, 0, 0);

            /* Type 'X' via WM_CHAR -> queues WM_PAINT for hEf and WM_CONTROL(EN_CHANGE) for hOwner */
            post_and_dispatch(hab, hEf, WM_CHAR,
                              MPFROMSHORT(KC_CHAR), MPFROMSHORT('X'));

            check(WinGetMsg(hab, &qmsg, NULLHANDLE, 0, 0) &&
                  qmsg.msg == WM_PAINT && qmsg.hwnd == hEf,
                  "S3-13: entryfield WM_PAINT on char");
            (void)WinDispatchMsg(hab, &qmsg);

            check(WinGetMsg(hab, &qmsg, NULLHANDLE, 0, 0) &&
                  qmsg.msg == WM_CONTROL && qmsg.hwnd == hOwner &&
                  SHORT1FROMMP(qmsg.mp1) == 401 &&
                  SHORT2FROMMP(qmsg.mp1) == EN_CHANGE,
                  "S3-13: owner notified EN_CHANGE");
            (void)WinDispatchMsg(hab, &qmsg);
        }
        if (hOwner) WinDestroyWindow(hOwner);
    }

    /* S3-14: WC_MENU (MM_INSERTITEM, MM_QUERY*, WM_PAINT, MM_SELECTITEM -> WM_COMMAND) */
    {
        HWND hOwner = create(HWND_DESKTOP, "WC_FRAME", "MenuHost", 50, 380, 260, 80);
        HWND hMenu  = WinCreateWindow(hOwner, "WC_MENU", "",
                                      WS_VISIBLE | MS_ACTIONBAR,
                                      50, 440, 260, 20,
                                      hOwner, HWND_TOP, FID_MENU, NULL, NULL);
        check(hOwner != NULLHANDLE && hMenu != NULLHANDLE, "S3-14: create WC_MENU");
        if (hOwner && hMenu) {
            MENUITEM mi;
            char     szBuf[32];
            QMSG     qmsg;
            SHORT    sPos, sCnt, sId, sLen;
            USHORT   usAttr;

            WinOpenWindowDC(hMenu);

            /* Insert two items */
            mi.iPosition   = MIT_END;
            mi.afStyle     = MIS_TEXT;
            mi.afAttribute = 0;
            mi.id          = 501;
            mi.hwndSubMenu = NULLHANDLE;
            mi.hItem       = 0;
            sPos = SHORT1FROMMR(WinSendMsg(hMenu, MM_INSERTITEM,
                                           (MPARAM)(&mi), (MPARAM)("File")));
            check(sPos == 0, "S3-14: MM_INSERTITEM item 0");

            mi.id = 502;
            sPos = SHORT1FROMMR(WinSendMsg(hMenu, MM_INSERTITEM,
                                           (MPARAM)(&mi), (MPARAM)("Edit")));
            check(sPos == 1, "S3-14: MM_INSERTITEM item 1");

            /* Query count, ID, and text */
            sCnt = SHORT1FROMMR(WinSendMsg(hMenu, MM_QUERYITEMCOUNT, 0, 0));
            check(sCnt == 2, "S3-14: MM_QUERYITEMCOUNT == 2");

            sId = SHORT1FROMMR(WinSendMsg(hMenu, MM_ITEMIDFROMPOSITION,
                                          MPFROMSHORT(1), 0));
            check(sId == 502, "S3-14: MM_ITEMIDFROMPOSITION(1) == 502");

            szBuf[0] = '\0';
            sLen = SHORT1FROMMR(WinSendMsg(hMenu, MM_QUERYITEMTEXT,
                                           MPFROM2SHORT(501, sizeof(szBuf)),
                                           (MPARAM)(szBuf)));
            check(sLen == 4 && szBuf[0] == 'F' && szBuf[3] == 'e',
                  "S3-14: MM_QUERYITEMTEXT(501) == File");

            /* Set and query attribute (MIA_CHECKED) */
            check(LONGFROMMR(WinSendMsg(hMenu, MM_SETITEMATTR,
                                        MPFROM2SHORT(501, FALSE),
                                        MPFROM2SHORT(MIA_CHECKED, MIA_CHECKED))) != 0,
                  "S3-14: MM_SETITEMATTR MIA_CHECKED");
            usAttr = SHORT1FROMMR(WinSendMsg(hMenu, MM_QUERYITEMATTR,
                                             MPFROM2SHORT(501, FALSE),
                                             MPFROMSHORT(MIA_CHECKED)));
            check((usAttr & MIA_CHECKED) != 0, "S3-14: MM_QUERYITEMATTR MIA_CHECKED");

            /* Drain queued WM_PAINTs from insert/attr updates and test explicit WM_PAINT */
            while (WinPeekMsg(hab, &qmsg, NULLHANDLE, 0, 0, PM_REMOVE)) {
                (void)WinDispatchMsg(hab, &qmsg);
            }
            post_and_dispatch(hab, hMenu, WM_PAINT, 0, 0);

            /* Select & activate item 502 -> queues WM_PAINT, WM_MENUSELECT, WM_COMMAND */
            check(LONGFROMMR(WinSendMsg(hMenu, MM_SELECTITEM,
                                        MPFROM2SHORT(502, TRUE),
                                        MPFROMSHORT(FALSE))) != 0,
                  "S3-14: MM_SELECTITEM(502, post=TRUE)");

            {
                BOOL gotCmd = FALSE;
                while (WinGetMsg(hab, &qmsg, NULLHANDLE, 0, 0)) {
                    (void)WinDispatchMsg(hab, &qmsg);
                    if (qmsg.msg == WM_COMMAND && qmsg.hwnd == hOwner &&
                        SHORT1FROMMP(qmsg.mp1) == 502) {
                        gotCmd = TRUE;
                        break;
                    }
                }
                check(gotCmd, "S3-14: owner received WM_COMMAND(502)");
            }

            /* Delete item 501 and verify count == 1 */
            sCnt = SHORT1FROMMR(WinSendMsg(hMenu, MM_DELETEITEM,
                                           MPFROM2SHORT(501, FALSE), 0));
            check(sCnt == 1, "S3-14: MM_DELETEITEM -> 1 left");
        }
        if (hOwner) WinDestroyWindow(hOwner);
    }

/* S3-15: WinSendMsg + WM_SETWINDOWPARAMS (marshalling WNDPARAMS). */
{
    HWND hTitle = create(HWND_DESKTOP, "WC_TITLEBAR", "OldTitle", 50, 50, 200, 20);
    check(hTitle != NULLHANDLE, "S3-15: create WC_TITLEBAR");
    if (hTitle) {
        WNDPARAMS wp;
        char szNewTitle[] = "NewTitle";
        wp.fsStatus = WPM_TEXT;
        wp.cchText = sizeof(szNewTitle);
        wp.pszText = szNewTitle;
        wp.cbPresParams = 0; wp.pPresParams = NULL;
        wp.cbCtlData = 0; wp.pCtlData = NULL;
        
        BOOL rc = (BOOL)WinSendMsg(hTitle, WM_SETWINDOWPARAMS, (MPARAM)(&wp), 0);
        check(rc == TRUE, "S3-15: WinSendMsg WM_SETWINDOWPARAMS -> TRUE");
        
        char szBuf[32] = {0};
        wp.fsStatus = WPM_TEXT;
        wp.cchText = sizeof(szBuf);
        wp.pszText = szBuf;
        rc = (BOOL)WinSendMsg(hTitle, WM_QUERYWINDOWPARAMS, (MPARAM)(&wp), 0);
        check(rc == TRUE && strcmp(szBuf, "NewTitle") == 0, "S3-15: WM_QUERYWINDOWPARAMS roundtrip");
        
        WinDestroyWindow(hTitle);
    }
}

    check(WinDestroyMsgQueue(hmq), "WinDestroyMsgQueue");


terminate:
    WinTerminate(hab);

    printf("\n%s (%d)\n", g_fail ? "FAIL" : "PASS", g_fail);
    return g_fail ? 1 : 0;
}

