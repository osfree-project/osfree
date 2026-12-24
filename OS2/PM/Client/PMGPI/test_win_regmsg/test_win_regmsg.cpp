/*!
 * @file test_win_regmsg.cpp
 * @brief WinRegisterUserMsg / WinRegisterUserDatatype registration path.
 *
 * Exercises the client proxy -> DispatchWinMq -> F_PmType registry chain
 * and checks the BOOL results against the documented PM contract:
 *   - WinRegisterUserMsg requires msgid >= WM_USER, rejects duplicates;
 *   - WinRegisterUserDatatype requires datatype >= DTYP_USER and
 *     count >= 1, rejects duplicates.
 * Marshalling of a registered user message is a later step and is NOT
 * covered here.
 */
#define INCL_PM
#define INCL_WINWINDOWMGR
#define INCL_WINMESSAGEMGR
#define INCL_DOSPROCESS
#include <F_platform.h>
#include <pmtypes.h>
#include <stdio.h>

static int g_fail = 0;

/*! @brief Print PASS/FAIL and count failures. */
static void check(int ok, const char *msg) {
    printf("[%s] %s\n", ok ? "PASS" : "FAIL", msg);
    if (!ok) g_fail++;
}

/*!
 * @brief Test entry point.
 * @return 0 if all checks pass, 1 otherwise.
 */
int main(void)
{
    HAB hab;
    HMQ hmq;

    hab = WinInitialize(0);
    check(hab != NULLHANDLE, "WinInitialize");
    if (!hab) return 1;

    hmq = WinCreateMsgQueue(hab, 0);
    check(hmq != NULLHANDLE, "WinCreateMsgQueue");
    if (hmq == NULLHANDLE) goto terminate;

    /* R1: valid user message registration -> TRUE. */
    check(WinRegisterUserMsg(hab, WM_USER + 10,
                             DTYP_ULONG, RUM_IN,
                             DTYP_ULONG, RUM_IN,
                             DTYP_BOOL) == TRUE,
          "R1: WinRegisterUserMsg valid -> TRUE");

    /* R2: duplicate msgid -> FALSE. */
    check(WinRegisterUserMsg(hab, WM_USER + 10,
                             DTYP_ULONG, RUM_IN,
                             DTYP_ULONG, RUM_IN,
                             DTYP_BOOL) == FALSE,
          "R2: WinRegisterUserMsg duplicate -> FALSE");

    /* R3: msgid below WM_USER -> FALSE (PMERR_MSGID_TOO_SMALL). */
    check(WinRegisterUserMsg(hab, 0x0100,
                             DTYP_ULONG, RUM_IN,
                             DTYP_ULONG, RUM_IN,
                             DTYP_BOOL) == FALSE,
          "R3: WinRegisterUserMsg msgid<WM_USER -> FALSE");

    /* R4: valid user datatype registration -> TRUE. */
    {
        LONG types[3];
        types[0] = DTYP_ULONG;
        types[1] = DTYP_STRL;
        types[2] = DTYP_BOOL;
        check(WinRegisterUserDatatype(hab, DTYP_USER + 10, 3, types) == TRUE,
              "R4: WinRegisterUserDatatype valid -> TRUE");

        /* R5: duplicate datatype -> FALSE. */
        check(WinRegisterUserDatatype(hab, DTYP_USER + 10, 3, types) == FALSE,
              "R5: WinRegisterUserDatatype duplicate -> FALSE");
    }

    /* R6: datatype below DTYP_USER -> FALSE (PMERR_DATATYPE_TOO_SMALL). */
    {
        LONG types[1];
        types[0] = DTYP_ULONG;
        check(WinRegisterUserDatatype(hab, DTYP_USER - 1, 1, types) == FALSE,
              "R6: WinRegisterUserDatatype datatype<DTYP_USER -> FALSE");
    }

    /* R7: count < 1 -> FALSE. */
    {
        LONG types[1];
        types[0] = DTYP_ULONG;
        check(WinRegisterUserDatatype(hab, DTYP_USER + 11, 0, types) == FALSE,
              "R7: WinRegisterUserDatatype count=0 -> FALSE");
    }

    check(WinDestroyMsgQueue(hmq), "WinDestroyMsgQueue");

terminate:
    WinTerminate(hab);
    printf("\n%s (%d)\n", g_fail ? "FAIL" : "PASS", g_fail);
    return g_fail ? 1 : 0;
}
