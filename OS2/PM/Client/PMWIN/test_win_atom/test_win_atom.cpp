/*!
 * @file test_win_atom.cpp
 * @brief PM atom manager tests (private tables and server system table).
 *
 * Checks that:
 *   - Private atom tables are created/destroyed locally and refuse
 *     destruction of the system atom table;
 *   - Integer atoms ("#ddddd", leading zeros, bounds 1..0xBFFF) are
 *     handled without storage or usage counts;
 *   - String atoms (0xC000..0xFFFF) track usage counts, length, name,
 *     case sensitivity, buffer truncation, and deletion;
 *   - Value forms ("!" + 2 bytes and 0xFFFF0000 | atom) increment usage
 *     on WinAddAtom and probe existence on WinFindAtom;
 *   - The server system atom table (WinQuerySystemAtomTable) supports
 *     all operations over IPC and is isolated from private tables.
 */
#define INCL_PM
#define INCL_WINATOM
#include <F_platform.h>

#include <stdio.h>
#include <string.h>

static int g_fail = 0;

/*! @brief Print PASS/FAIL line and increment g_fail on failure. */
static void check(int ok, const char *msg)
{
    printf("[%s] %s\n", ok ? "PASS" : "FAIL", msg);
    if (!ok) g_fail++;
}

/*! @brief Encode an atom into the 0xFFFF(low word) pointer form. */
static PCSZ make_ffff_atom(ATOM atom)
{
    return (PCSZ)(ULONG)(0xFFFF0000UL | (ULONG)atom);
}

/*! @brief Encode an atom into the "!",atom string form. */
static void make_bang_atom(char buf[4], ATOM atom)
{
    buf[0] = '!';
    buf[1] = (char)(atom & 0xFF);
    buf[2] = (char)((atom >> 8) & 0xFF);
    buf[3] = '\0';
}

/*! @brief Run full atom lifecycle checks against a given atom table. */
static void test_table_ops(HATOMTBL htbl, const char *tag)
{
    ATOM  a1, a2, aCase, aFind;
    ULONG ulUsage, ulLen;
    char  szBuf[64];
    char  szSmall[4];
    char  szBang[4];
    char  msg[128];

    /* 1. Add string atom -> 0xC000..0xFFFF, usage == 1 */
    a1 = WinAddAtom(htbl, "AlphaAtom");
    sprintf(msg, "%s: WinAddAtom('AlphaAtom') -> 0x%04X (>= 0xC000)", tag, a1);
    check(a1 >= 0xC000 && a1 <= 0xFFFF, msg);

    ulUsage = WinQueryAtomUsage(htbl, a1);
    sprintf(msg, "%s: initial usage == 1 (got %lu)", tag, (unsigned long)ulUsage);
    check(ulUsage == 1, msg);

    ulLen = WinQueryAtomLength(htbl, a1);
    sprintf(msg, "%s: length == 9 (got %lu)", tag, (unsigned long)ulLen);
    check(ulLen == 9, msg);

    memset(szBuf, 0xCC, sizeof(szBuf));
    ulLen = WinQueryAtomName(htbl, a1, szBuf, sizeof(szBuf));
    sprintf(msg, "%s: WinQueryAtomName == 'AlphaAtom' (len=%lu)", tag, (unsigned long)ulLen);
    check(ulLen == 9 && strcmp(szBuf, "AlphaAtom") == 0, msg);

    /* Truncation check (buffer of 4 bytes -> 3 chars + NUL) */
    memset(szSmall, 0xCC, sizeof(szSmall));
    ulLen = WinQueryAtomName(htbl, a1, szSmall, sizeof(szSmall));
    sprintf(msg, "%s: WinQueryAtomName truncated to 3 chars", tag);
    check(ulLen == 3 && strcmp(szSmall, "Alp") == 0, msg);

    /* 2. Case sensitivity */
    aCase = WinAddAtom(htbl, "alphaatom");
    sprintf(msg, "%s: case-sensitive ('alphaatom' != 'AlphaAtom')", tag);
    check(aCase >= 0xC000 && aCase != a1, msg);
    check(WinDeleteAtom(htbl, aCase) == 0, "cleanup case atom");

    /* 3. Duplicate Add increments usage, Find does not */
    a2 = WinAddAtom(htbl, "AlphaAtom");
    sprintf(msg, "%s: duplicate WinAddAtom returns same atom", tag);
    check(a2 == a1, msg);
    check(WinQueryAtomUsage(htbl, a1) == 2, "usage incremented to 2");

    aFind = WinFindAtom(htbl, "AlphaAtom");
    check(aFind == a1 && WinQueryAtomUsage(htbl, a1) == 2,
          "WinFindAtom finds atom without incrementing usage");

    check(WinFindAtom(htbl, "NoSuchAtom") == 0, "WinFindAtom missing -> 0");

    /* 4. "!" form (by value) */
    make_bang_atom(szBang, a1);
    check(WinFindAtom(htbl, szBang) == a1 && WinQueryAtomUsage(htbl, a1) == 2,
          "WinFindAtom('!') probes without incrementing usage");
    check(WinAddAtom(htbl, szBang) == a1 && WinQueryAtomUsage(htbl, a1) == 3,
          "WinAddAtom('!') increments usage to 3");

    /* 5. 0xFFFF(low word) form (by value) */
    check(WinFindAtom(htbl, make_ffff_atom(a1)) == a1 &&
          WinQueryAtomUsage(htbl, a1) == 3,
          "WinFindAtom(0xFFFF) probes without incrementing usage");
    check(WinAddAtom(htbl, make_ffff_atom(a1)) == a1 &&
          WinQueryAtomUsage(htbl, a1) == 4,
          "WinAddAtom(0xFFFF) increments usage to 4");

    /* 6. Decrement usage down to 0 and verify removal */
    check(WinDeleteAtom(htbl, a1) == 0 && WinQueryAtomUsage(htbl, a1) == 3,
          "WinDeleteAtom 4 -> 3");
    check(WinDeleteAtom(htbl, a1) == 0 && WinQueryAtomUsage(htbl, a1) == 2,
          "WinDeleteAtom 3 -> 2");
    check(WinDeleteAtom(htbl, a1) == 0 && WinQueryAtomUsage(htbl, a1) == 1,
          "WinDeleteAtom 2 -> 1");
    check(WinDeleteAtom(htbl, a1) == 0 && WinQueryAtomUsage(htbl, a1) == 0,
          "WinDeleteAtom 1 -> 0 (removed)");

    /* Deleting again or querying removed atom must fail */
    check(WinDeleteAtom(htbl, a1) == a1, "WinDeleteAtom on dead atom returns atom");
    check(WinFindAtom(htbl, "AlphaAtom") == 0, "WinFindAtom after delete -> 0");
    check(WinFindAtom(htbl, make_ffff_atom(a1)) == 0, "WinFindAtom(0xFFFF) after delete -> 0");
    check(WinAddAtom(htbl, make_ffff_atom(a1)) == 0, "WinAddAtom(0xFFFF) after delete -> 0");
    check(WinQueryAtomLength(htbl, a1) == 0, "WinQueryAtomLength after delete -> 0");
    szBuf[0] = 'X';
    check(WinQueryAtomName(htbl, a1, szBuf, sizeof(szBuf)) == 0,
          "WinQueryAtomName after delete -> 0");
}

/*!
 * @brief Test entry point.
 * @return 0 if all checks pass, 1 otherwise.
 */
int main(void)
{
    HAB      hab;
    HATOMTBL hPriv, hSys;
    char     szBuf[32];
    char     szBang[4];

    hab = WinInitialize(0);
    check(hab != 0, "WinInitialize");
    if (!hab) return 1;

    /* AT-1: Create private table & query system table */
    hPriv = WinCreateAtomTable(0, 0);
    check(hPriv != NULLHANDLE, "AT-1: WinCreateAtomTable(0, 0)");

    hSys = WinQuerySystemAtomTable();
    check(hSys != NULLHANDLE && hSys != hPriv, "AT-1: WinQuerySystemAtomTable");

    /* Destroying NULLHANDLE is a no-op returning NULLHANDLE;
       destroying system table is refused and returns hSys unchanged. */
    check(WinDestroyAtomTable(NULLHANDLE) == NULLHANDLE,
          "AT-1: WinDestroyAtomTable(NULLHANDLE) -> NULLHANDLE");
    check(WinDestroyAtomTable(hSys) == hSys,
          "AT-1: WinDestroyAtomTable(hSys) refused");

    /* AT-2: Integer atoms (#ddddd, !, 0xFFFF) */
    if (hPriv) {
        ATOM aInt;

        aInt = WinAddAtom(hPriv, "#1");
        check(aInt == 1, "AT-2: WinAddAtom('#1') == 1");

        aInt = WinAddAtom(hPriv, "#000042");
        check(aInt == 42, "AT-2: WinAddAtom('#000042') == 42 (leading zeros)");

        aInt = WinFindAtom(hPriv, "#49151");
        check(aInt == 0xBFFF, "AT-2: WinFindAtom('#49151') == 0xBFFF");

        /* Invalid # forms */
        check(WinAddAtom(hPriv, "#0") == 0, "AT-2: '#0' -> 0");
        check(WinAddAtom(hPriv, "#49152") == 0, "AT-2: '#49152' (> 0xBFFF) -> 0");
        check(WinAddAtom(hPriv, "#123abc") == 0, "AT-2: '#123abc' -> 0");
        check(WinAddAtom(hPriv, "#") == 0, "AT-2: '#' -> 0");

        /* Value forms for integer atoms */
        make_bang_atom(szBang, 77);
        check(WinAddAtom(hPriv, szBang) == 77, "AT-2: WinAddAtom('!', 77) == 77");
        check(WinFindAtom(hPriv, make_ffff_atom(77)) == 77,
              "AT-2: WinFindAtom(0xFFFF004D) == 77");

        /* Usage, length, name, delete on integer atoms */
        check(WinQueryAtomUsage(hPriv, 42) == 65535,
              "AT-2: WinQueryAtomUsage(42) == 65535");
        check(WinQueryAtomLength(hPriv, 42) == 6,
              "AT-2: WinQueryAtomLength(42) == 6");

        memset(szBuf, 0, sizeof(szBuf));
        check(WinQueryAtomName(hPriv, 42, szBuf, sizeof(szBuf)) == 3 &&
              strcmp(szBuf, "#42") == 0,
              "AT-2: WinQueryAtomName(42) == '#42'");

        check(WinDeleteAtom(hPriv, 42) == 0,
              "AT-2: WinDeleteAtom(42) == 0 (no-op)");
    }

    /* AT-3 & AT-4: Private table full lifecycle */
    if (hPriv) {
        test_table_ops(hPriv, "AT-3/4(Private)");
    }

    /* AT-5: System table full lifecycle + isolation from private table */
    if (hSys && hPriv) {
        ATOM aPrivOnly = WinAddAtom(hPriv, "PrivateOnlyAtom");
        check(aPrivOnly >= 0xC000, "AT-5: add 'PrivateOnlyAtom' to private table");
        check(WinFindAtom(hSys, "PrivateOnlyAtom") == 0,
              "AT-5: private atom not visible in system table");

        test_table_ops(hSys, "AT-5(System)");

        check(WinDeleteAtom(hPriv, aPrivOnly) == 0, "AT-5: cleanup private atom");
    }

    /* AT-6: Destroy private table & test table pool capacity (8 slots) */
    if (hPriv) {
        HATOMTBL aPool[10];
        int i;

        check(WinDestroyAtomTable(hPriv) == NULLHANDLE,
              "AT-6: WinDestroyAtomTable(hPriv) -> NULLHANDLE");
        check(WinDestroyAtomTable(hPriv) == hPriv,
              "AT-6: double WinDestroyAtomTable(hPriv) fails");

        for (i = 0; i < 10; i++)
            aPool[i] = WinCreateAtomTable(0, 0);

        check(aPool[0] != NULLHANDLE && aPool[7] != NULLHANDLE,
              "AT-6: allocated all 8 private table slots");
        check(aPool[8] == NULLHANDLE && aPool[9] == NULLHANDLE,
              "AT-6: 9th and 10th WinCreateAtomTable return NULLHANDLE");

        for (i = 0; i < 8; i++) {
            if (aPool[i]) WinDestroyAtomTable(aPool[i]);
        }
    }

    WinTerminate(hab);

    printf("\n%s (%d)\n", g_fail ? "FAIL" : "PASS", g_fail);
    return g_fail ? 1 : 0;
}
