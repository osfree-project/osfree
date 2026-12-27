/*!
 * @file dispatch_win_atom.cpp
 * @brief Server-side atom dispatcher: the single system atom table.
 *
 * Handles fnCode 0x00F0..0x00F9. Private tables never reach the
 * server; any handle that is not the system-table handle is rejected
 * with 0. The system table is created lazily on first access (slot 0
 * of g_AtomStore, matching Fs_Server's desktop-DC pattern).
 *
 * Storage: FS_ATOMSTORE g_AtomStore, one instance for the server,
 * same pattern as g_PmStore in dispatch_win_mq.cpp.
 */
#include "pmserver.hpp"
#include "F_atom.h"

/*! @brief Server-side storage for the system atom table.
 * Only slot 0 is used. Defined here once per binary, matching
 * the g_PmStore pattern. */
FS_ATOMSTORE g_AtomStore;

/*!
 * @brief Return the initialised system atom table (slot 0).
 * @param [in] pSrv  Server instance (unused, kept for symmetry).
 * @return Pointer to the system table.
 */
static FS_ATOMTABLE *ServerAtomTable(Fs_Server *pSrv)
{
    (void)pSrv;
    if (!g_AtomStore.bInit) F_AtomStoreInit(&g_AtomStore);
    if (!g_AtomStore.aTable[0].bUsed)
        F_AtomTableInit(&g_AtomStore.aTable[0], F_ATOM_DEF_BUCKET);
    return &g_AtomStore.aTable[0];
}

/*!
 * @brief Dispatch NWin* commands in the atom domain (0x00F0..0x00F9)
 *        and NWin32IncrementAtomUsage (0x0194).
 * @param [in]  pRecvobj   Transport connection handle.
 * @param [in]  fnCode     NWin* opcode.
 * @param [in]  data       Unused for atom commands.
 * @param [in]  pArgs      Payload (WinAddAtom_Args, etc.).
 * @param [in]  cbArgs     Payload size.
 * @param [out] pcbPayload Reply payload size.
 * @return Function-specific result.
 * @retval F_ATOM_SYSTEM_HANDLE  System table handle (QuerySystemAtomTable).
 * @retval 0     Invalid handle, bad args, atom not found, or
 *               private-table create rejected.
 * @retval 1     Success for SetAtomTableOwner or DeleteAtom.
 * @retval 6     Integer atom name length (QueryAtomLength).
 * @retval F_ATOM_USAGE_INT  Integer atom usage (QueryAtomUsage).
 * @retval >1    Atom value (Add/Find), name length (QueryName),
 *               or atom echoed back (IncrementAtomUsage).
 * @retval other hatomtbl value returned unchanged (DestroyAtomTable refused).
 */
ULONG Fs_Server::DispatchWinAtom(void *pRecvobj, ULONG fnCode, ULONG data,
                                 PBYTE pArgs, ULONG cbArgs,
                                 PULONG pcbPayload)
{
    FS_ATOMTABLE *pT;
    int           ctx;
    (void)data;
    if (pcbPayload) *pcbPayload = 0;

    switch (fnCode) {

    case NWinQuerySystemAtomTable:
        /* The system handle is a fixed value; the client caches it. */
        return F_ATOM_SYSTEM_HANDLE;

    case NWinCreateAtomTable:
        /* Private tables live in the client process. The server has
         * no private tables to create. */
        return 0;

    case NWinDestroyAtomTable: {
        PWinDestroyAtomTable_Args a = (PWinDestroyAtomTable_Args)pArgs;
        ctx = F_DbgCtxEnterf(F_DBG_SEC_DISPATCH, F_DBG_LVL_VERBOSE,
                             "[PMSERVER] NWinDestroyAtomTable(hatomtbl=%lu)",
                             a ? (unsigned long)a->hatomtbl : 0);
        if (!a || cbArgs < sizeof(*a)) {
            F_DbgCtxExitf(ctx, "0 (bad args)");
            return 0;
        }
        /* EDM2 WinQuerySystemAtomTable: the system atom table is
         * created at boot time and cannot be destroyed. Any other
         * handle is a private table the server does not own. */
        F_DbgCtxExitf(ctx, "%lu (refused)", (unsigned long)a->hatomtbl);
        return a->hatomtbl;
    }

    case NWinSetAtomTableOwner: {
        PWinSetAtomTableOwner_Args a = (PWinSetAtomTableOwner_Args)pArgs;
        ctx = F_DbgCtxEnterf(F_DBG_SEC_DISPATCH, F_DBG_LVL_VERBOSE,
                             "[PMSERVER] NWinSetAtomTableOwner(hatomtbl=%lu, "
                             "pid=%lu)",
                             a ? (unsigned long)a->hatomtbl : 0,
                             a ? (unsigned long)a->pid : 0);
        if (!a || cbArgs < sizeof(*a)) {
            F_DbgCtxExitf(ctx, "0 (bad args)");
            return 0;
        }
        if (a->hatomtbl != F_ATOM_SYSTEM_HANDLE) {
            F_DbgCtxExitf(ctx, "0 (not system table)");
            return 0;
        }
        F_DbgCtxExitf(ctx, "1");
        return 1;
    }

    case NWinAddAtom:
    case NWinFindAtom: {
        PWinAddAtom_Args a = (PWinAddAtom_Args)pArgs;
        char  szName[F_ATOM_NAME_MAX];
        ATOM  atom = 0;
        int   fmt;
        BOOL  bAdd = (fnCode == NWinAddAtom) ? TRUE : FALSE;
        ctx = F_DbgCtxEnterf(F_DBG_SEC_DISPATCH, F_DBG_LVL_VERBOSE,
                             "[PMSERVER] %s(hatomtbl=%lu, cbName=%lu)",
                             bAdd ? "NWinAddAtom" : "NWinFindAtom",
                             a ? (unsigned long)a->hatomtbl : 0,
                             a ? (unsigned long)a->cbName : 0);
        if (!a || cbArgs < sizeof(ULONG) * 2) {
            F_DbgCtxExitf(ctx, "0 (bad args)");
            return 0;
        }
        if (a->hatomtbl != F_ATOM_SYSTEM_HANDLE) {
            F_DbgCtxExitf(ctx, "0 (not system table)");
            return 0;
        }
        if (a->cbName == 0 || a->cbName > 255) {
            F_DbgCtxExitf(ctx, "0 (bad name length)");
            return 0;
        }
        if (cbArgs < sizeof(ULONG) * 2 + a->cbName) {
            F_DbgCtxExitf(ctx, "0 (truncated payload)");
            return 0;
        }
        memcpy(szName, a->szName, a->cbName);
        szName[a->cbName] = '\0';
        fmt = F_AtomClassify(szName, &atom);
        pT  = ServerAtomTable(this);
        F_AtomStoreLock(&g_AtomStore);
        switch (fmt) {
        case F_ATOM_FMT_HASH:
            break;
        case F_ATOM_FMT_BANG:
        case F_ATOM_FMT_FFFF:
            if (F_AtomIsString(atom)) {
                FS_ATOMENTRY *pE = F_AtomTableEntry(pT, atom);
                if (!pE) atom = 0;
                else if (bAdd && pE->usUsage < F_ATOM_USAGE_MAX)
                    pE->usUsage++;
            } else if (!F_AtomIsInteger(atom)) {
                atom = 0;
            }
            break;
        default:
            atom = bAdd
                   ? F_AtomTableAdd(pT, szName, a->cbName)
                   : F_AtomTableFind(pT, szName, a->cbName);
            break;
        }
        F_AtomStoreUnlock(&g_AtomStore);
        F_DbgCtxExitf(ctx, "%u", (unsigned)atom);
        return (ULONG)atom;
    }

    case NWinDeleteAtom: {
        PWinDeleteAtom_Args a = (PWinDeleteAtom_Args)pArgs;
        BOOL ok;
        ctx = F_DbgCtxEnterf(F_DBG_SEC_DISPATCH, F_DBG_LVL_VERBOSE,
                             "[PMSERVER] NWinDeleteAtom(hatomtbl=%lu, atom=%lu)",
                             a ? (unsigned long)a->hatomtbl : 0,
                             a ? (unsigned long)a->atom : 0);
        if (!a || cbArgs < sizeof(*a)) {
            F_DbgCtxExitf(ctx, "0 (bad args)");
            return 0;
        }
        if (a->hatomtbl != F_ATOM_SYSTEM_HANDLE) {
            F_DbgCtxExitf(ctx, "%lu (not system table)", (unsigned long)a->atom);
            return a->atom;
        }
        if (F_AtomIsInteger((ATOM)a->atom)) {
            F_DbgCtxExitf(ctx, "0 (integer atom)");
            return 0;
        }
        pT = ServerAtomTable(this);
        F_AtomStoreLock(&g_AtomStore);
        ok = F_AtomTableDelete(pT, (ATOM)a->atom);
        F_AtomStoreUnlock(&g_AtomStore);
        F_DbgCtxExitf(ctx, "%d", ok ? 1 : 0);
        return ok ? 1 : 0;
    }

    case NWinQueryAtomLength: {
        PWinQueryAtomLength_Args a = (PWinQueryAtomLength_Args)pArgs;
        ULONG len;
        ctx = F_DbgCtxEnterf(F_DBG_SEC_DISPATCH, F_DBG_LVL_VERBOSE,
                             "[PMSERVER] NWinQueryAtomLength(hatomtbl=%lu, "
                             "atom=%lu)",
                             a ? (unsigned long)a->hatomtbl : 0,
                             a ? (unsigned long)a->atom : 0);
        if (!a || cbArgs < sizeof(*a)) {
            F_DbgCtxExitf(ctx, "0 (bad args)");
            return 0;
        }
        if (a->hatomtbl != F_ATOM_SYSTEM_HANDLE) {
            F_DbgCtxExitf(ctx, "0 (not system table)");
            return 0;
        }
        if (F_AtomIsInteger((ATOM)a->atom)) {
            F_DbgCtxExitf(ctx, "6 (integer atom)");
            return 6;
        }
        pT = ServerAtomTable(this);
        F_AtomStoreLock(&g_AtomStore);
        len = F_AtomTableQueryLength(pT, (ATOM)a->atom);
        F_AtomStoreUnlock(&g_AtomStore);
        F_DbgCtxExitf(ctx, "%lu", (unsigned long)len);
        return len;
    }

    case NWinQueryAtomUsage: {
        PWinQueryAtomUsage_Args a = (PWinQueryAtomUsage_Args)pArgs;
        ULONG usage;
        ctx = F_DbgCtxEnterf(F_DBG_SEC_DISPATCH, F_DBG_LVL_VERBOSE,
                             "[PMSERVER] NWinQueryAtomUsage(hatomtbl=%lu, "
                             "atom=%lu)",
                             a ? (unsigned long)a->hatomtbl : 0,
                             a ? (unsigned long)a->atom : 0);
        if (!a || cbArgs < sizeof(*a)) {
            F_DbgCtxExitf(ctx, "0 (bad args)");
            return 0;
        }
        if (a->hatomtbl != F_ATOM_SYSTEM_HANDLE) {
            F_DbgCtxExitf(ctx, "0 (not system table)");
            return 0;
        }
        if (F_AtomIsInteger((ATOM)a->atom)) {
            F_DbgCtxExitf(ctx, "%lu (integer atom)", (unsigned long)F_ATOM_USAGE_INT);
            return F_ATOM_USAGE_INT;
        }
        pT = ServerAtomTable(this);
        F_AtomStoreLock(&g_AtomStore);
        usage = F_AtomTableQueryUsage(pT, (ATOM)a->atom);
        F_AtomStoreUnlock(&g_AtomStore);
        F_DbgCtxExitf(ctx, "%lu", (unsigned long)usage);
        return usage;
    }

    case NWinQueryAtomName: {
        PWinQueryAtomName_Args a = (PWinQueryAtomName_Args)pArgs;
        ULONG len;
        ctx = F_DbgCtxEnterf(F_DBG_SEC_DISPATCH, F_DBG_LVL_VERBOSE,
                             "[PMSERVER] NWinQueryAtomName(hatomtbl=%lu, "
                             "atom=%lu, cbBuffer=%lu)",
                             a ? (unsigned long)a->hatomtbl : 0,
                             a ? (unsigned long)a->atom : 0,
                             a ? (unsigned long)a->cbBuffer : 0);
        if (!a || cbArgs < sizeof(*a)) {
            F_DbgCtxExitf(ctx, "0 (bad args)");
            return 0;
        }
        if (a->hatomtbl != F_ATOM_SYSTEM_HANDLE) {
            F_DbgCtxExitf(ctx, "0 (not system table)");
            return 0;
        }
        if (a->cbBuffer == 0) {
            F_DbgCtxExitf(ctx, "0 (zero buffer)");
            return 0;
        }
        if (F_AtomIsInteger((ATOM)a->atom)) {
            len = F_AtomFormatString((ATOM)a->atom,
                                     (char *)pArgs, a->cbBuffer);
        } else {
            pT = ServerAtomTable(this);
            F_AtomStoreLock(&g_AtomStore);
            len = F_AtomTableQueryName(pT, (ATOM)a->atom,
                                       (char *)pArgs, a->cbBuffer);
            F_AtomStoreUnlock(&g_AtomStore);
        }
        if (pcbPayload) *pcbPayload = len;
        F_DbgCtxExitf(ctx, "%lu", (unsigned long)len);
        return len;
    }

    case NWin32IncrementAtomUsage: {
        PWin32IncrementAtomUsage_Args a = (PWin32IncrementAtomUsage_Args)pArgs;
        FS_ATOMENTRY *pE;
        ULONG inc, i;
        ctx = F_DbgCtxEnterf(F_DBG_SEC_DISPATCH, F_DBG_LVL_VERBOSE,
                             "[PMSERVER] NWin32IncrementAtomUsage(hatomtbl=%lu, "
                             "atom=%lu, inc=%lu)",
                             a ? (unsigned long)a->hatomtbl : 0,
                             a ? (unsigned long)a->atom : 0,
                             a ? (unsigned long)a->inc : 0);
        if (!a || cbArgs < sizeof(*a)) {
            F_DbgCtxExitf(ctx, "0 (bad args)");
            return 0;
        }
        if (a->hatomtbl != F_ATOM_SYSTEM_HANDLE) {
            F_DbgCtxExitf(ctx, "0 (not system table)");
            return 0;
        }
        if (!F_AtomIsString((ATOM)a->atom)) {
            F_DbgCtxExitf(ctx, "0 (not a string atom)");
            return 0;
        }
        inc = (a->inc == 0) ? 1 : a->inc;
        pT  = ServerAtomTable(this);
        F_AtomStoreLock(&g_AtomStore);
        pE = F_AtomTableEntry(pT, (ATOM)a->atom);
        if (pE) {
            for (i = 0; i < inc && pE->usUsage < F_ATOM_USAGE_MAX; i++)
                pE->usUsage++;
        }
        F_AtomStoreUnlock(&g_AtomStore);
        F_DbgCtxExitf(ctx, "%lu", pE ? (unsigned long)a->atom : 0);
        return pE ? (ULONG)a->atom : 0;
    }

    default:
        return 0;
    }
}
