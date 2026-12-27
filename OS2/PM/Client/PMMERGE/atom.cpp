/*!
 * @file atom.cpp
 * @brief Client-side PM atom manager.
 *
 * Private atom tables live here (per process, never touch the wire).
 * The system atom table lives on the server. Any handle without
 * F_ATOM_LOCAL_FLAG is forwarded to the server via NWin* opcodes.
 *
 * Storage: FS_ATOMSTORE g_AtomStore, one instance per binary,
 * same pattern as g_PmStore in gpi_entry.cpp.
 */

#define INCL_BASE
#define INCL_PM
#include "F_platform.h"
#include "F_cmd.h"
#include "F_debug.h"
#include "pmclient.h"
#include "F_atom.h"
#include <string.h>

#include "pmmerge.hpp"
#include <string.h>

/*! @brief Client-side storage for private atom tables. */
FS_ATOMSTORE g_AtomStore;

/* ====================================================================== */
/*  Transport                                                             */
/* ====================================================================== */

/*!
 * @brief Client dispatcher for Win* commands.
 * @param [in]  ulFnCode  NWin* opcode (16-bit, without NWIN_SYNC_FLAG).
 * @param [in]  data      Primary handle (HATOMTBL or 0).
 * @param [in]  pArgs     Marshaled arguments.
 * @param [in]  cbArgs    Size of pArgs in bytes.
 * @param [out] pulResult Receives result from server.
 * @return 0 on success, non-zero on transport error.
 * @retval 0 Successful transport; *pulResult holds the result.
 * @retval 1 Transport-level or protocol error.
 */
static ULONG WinDispatch(ULONG ulFnCode, ULONG data,
                         const void *pArgs, ULONG cbArgs,
                         ULONG *pulResult)
{
    struct {
        ULONG ulStatus;
        ULONG ulResult;
        ULONG cbPayload;
        ULONG ulLastError;
    } resp;
    LONG   len;
    APIRET rc;
    ULONG  cmd;

    if ((ulFnCode & 0xFFFF0000UL) != 0) return 1;
    cmd = F_CMD_WIN(ulFnCode);

    rc = Fc_SesPostCommand(cmd, data);
    if (rc) return rc;

    rc = Fc_SesPostData(&cbArgs, sizeof(cbArgs));
    if (rc) return rc;

    if (cbArgs > 0 && pArgs != NULL) {
        rc = Fc_SesPostData((PVOID)pArgs, cbArgs);
        if (rc) return rc;
    }

    len = 0;
    rc = Fc_SesGetData(&resp, &len, sizeof(resp));
    if (rc || len != (LONG)sizeof(resp)) return rc ? rc : 1;

    if (resp.cbPayload > 0 && pArgs != NULL && cbArgs >= resp.cbPayload) {
        len = 0;
        rc = Fc_SesGetData((PVOID)pArgs, &len, resp.cbPayload);
        if (rc) return rc;
    }

    *pulResult = resp.ulResult;
    return (resp.ulStatus != 0) ? resp.ulStatus : 0;
}

/* ====================================================================== */
/*  Local table helpers                                                   */
/* ====================================================================== */

/*!
 * @brief Test whether a handle is a local (private) table handle.
 * @param [in] hatomtbl  Atom table handle.
 * @return TRUE if the handle carries F_ATOM_LOCAL_FLAG.
 * @retval TRUE   Local table.
 * @retval FALSE  System table or invalid handle.
 */
static BOOL AtomIsLocal(HATOMTBL hatomtbl)
{
    return ((ULONG)hatomtbl & F_ATOM_LOCAL_FLAG) ? TRUE : FALSE;
}

/*!
 * @brief Resolve a local handle to a table pointer.
 * @param [in] hatomtbl  Local atom table handle.
 * @return Table pointer, or NULL if the handle is invalid or the
 *         slot is not in use.
 */
static FS_ATOMTABLE *AtomLocalTable(HATOMTBL hatomtbl)
{
    ULONG idx;
    if (!AtomIsLocal(hatomtbl)) return NULL;
    idx = ((ULONG)hatomtbl & ~F_ATOM_LOCAL_FLAG) - 1;
    if (idx >= F_ATOM_MAX_TABLE) return NULL;
    if (!g_AtomStore.aTable[idx].bUsed) return NULL;
    return &g_AtomStore.aTable[idx];
}

/*!
 * @brief Touch an atom by value ("!" / FFFF forms).
 * @param [in] pT    Local table.
 * @param [in] atom  String atom to touch.
 * @param [in] bInc  TRUE = increment usage (Add), FALSE = lookup only.
 * @return The atom when valid, else 0.
 */
static ATOM AtomLocalByValue(FS_ATOMTABLE *pT, ATOM atom, BOOL bInc)
{
    FS_ATOMENTRY *pE;
    if (!pT) return 0;
    pE = F_AtomTableEntry(pT, atom);
    if (!pE) return 0;
    if (bInc && pE->usUsage < F_ATOM_USAGE_MAX) pE->usUsage++;
    return atom;
}

/* ====================================================================== */
/*  Public API                                                            */
/* ====================================================================== */

extern "C" {
/*!
 * @brief Create a private atom table.
 *
 * The table lives in the client process and never touches the wire.
 * ulInitial is ignored (v3+, per EDM2). ulBuckets selects the hash
 * size; 0 means the default of 37.
 *
 * @param [in] ulInitial  Ignored (v3+).
 * @param [in] ulBuckets  Hash buckets; 0 -> 37, clamped to max.
 * @return Table handle tagged F_ATOM_LOCAL_FLAG, or NULLHANDLE when
 *         the store is full.
 */
HATOMTBL APIENTRY Win32CreateAtomTable(ULONG ulInitial, ULONG ulBuckets)
{
    int idx;
    (void)ulInitial;
    F_AtomStoreInit(&g_AtomStore);
    F_AtomStoreLock(&g_AtomStore);
    idx = F_AtomStoreAllocTable(&g_AtomStore, ulBuckets);
    F_AtomStoreUnlock(&g_AtomStore);
    if (idx < 0) return (HATOMTBL)NULL;
    return (HATOMTBL)(F_ATOM_LOCAL_FLAG | (ULONG)(idx + 1));
}

/*!
 * @brief Destroy a private atom table.
 *
 * NULLHANDLE is a no-op (per EDM2 WinDestroyAtomTable). A non-local
 * handle (system table) cannot be destroyed and is returned unchanged.
 *
 * @param [in] hatomtbl  Table handle; NULLHANDLE is a no-op.
 * @return NULLHANDLE on success, or hatomtbl on failure.
 */
HATOMTBL APIENTRY Win32DestroyAtomTable(HATOMTBL hatomtbl)
{
    ULONG idx;
    if (hatomtbl == (HATOMTBL)NULL) return (HATOMTBL)NULL;
    if (!AtomIsLocal(hatomtbl)) return hatomtbl;
    idx = ((ULONG)hatomtbl & ~F_ATOM_LOCAL_FLAG) - 1;
    F_AtomStoreLock(&g_AtomStore);
    if (idx >= F_ATOM_MAX_TABLE || !g_AtomStore.aTable[idx].bUsed) {
        F_AtomStoreUnlock(&g_AtomStore);
        return hatomtbl;
    }
    F_AtomStoreFreeTable(&g_AtomStore, (int)idx);
    F_AtomStoreUnlock(&g_AtomStore);
    return (HATOMTBL)NULL;
}

/*!
 * @brief Return the system atom table handle from the server.
 * @return System-table handle, or NULLHANDLE on transport error.
 */
HATOMTBL APIENTRY Win32QuerySystemAtomTable(VOID)
{
    WinQuerySystemAtomTable_Args a;
    ULONG result = 0;
    int   rc;
    a.dummy = 0;
    rc = WinDispatch(NWinQuerySystemAtomTable, 0, &a, sizeof(a), &result);
    if (rc != 0) return (HATOMTBL)NULL;
    return (HATOMTBL)result;
}

/*!
 * @brief Add an atom to a table.
 *
 * Integer atoms ("#ddddd", "!" / FFFF with an integer value) are
 * resolved locally for any table; they do not touch the table.
 * "!" / FFFF forms with a string atom increment the usage count.
 * Plain strings are added or have their usage count incremented.
 *
 * @param [in] hatomtbl  Atom table handle.
 * @param [in] psz       Atom name in one of the four forms.
 * @return Atom value, or 0 on error.
 */
ATOM APIENTRY Win32AddAtom(HATOMTBL hatomtbl, PCSZ psz)
{
    WinAddAtom_Args wa;
    ATOM            atom = 0;
    int             fmt;
    ULONG           result = 0;
    ULONG           cbName;
    int             rc;

    fmt = F_AtomClassify(psz, &atom);

    /* "#" form: integer atom, resolved locally, table untouched. */
    if (fmt == F_ATOM_FMT_HASH) return atom;

    /* "!" / FFFF forms. */
    if (fmt == F_ATOM_FMT_BANG || fmt == F_ATOM_FMT_FFFF) {
        if (F_AtomIsInteger(atom)) return atom;
        if (AtomIsLocal(hatomtbl)) {
            ATOM r = 0;
            F_AtomStoreLock(&g_AtomStore);
            r = AtomLocalByValue(AtomLocalTable(hatomtbl), atom, TRUE);
            F_AtomStoreUnlock(&g_AtomStore);
            return r;
        }
        {
            Win32IncrementAtomUsage_Args ia;
            ia.hatomtbl = (ULONG)hatomtbl;
            ia.atom     = (ULONG)atom;
            ia.inc      = 1;
            rc = WinDispatch(NWin32IncrementAtomUsage, (ULONG)hatomtbl,
                             &ia, sizeof(ia), &result);
            return (ATOM)result;
        }
    }

    /* Plain string. */
    if (AtomIsLocal(hatomtbl)) {
        FS_ATOMTABLE *pT = AtomLocalTable(hatomtbl);
        ATOM r = 0;
        if (pT && psz) {
            F_AtomStoreLock(&g_AtomStore);
            r = F_AtomTableAdd(pT, psz, (ULONG)strlen(psz));
            F_AtomStoreUnlock(&g_AtomStore);
        }
        return r;
    }
    if (!psz) return 0;
    cbName = (ULONG)strlen(psz);
    if (cbName == 0 || cbName > 255) return 0;
    wa.hatomtbl = (ULONG)hatomtbl;
    wa.cbName   = cbName;
    memcpy(wa.szName, psz, cbName);
    rc = WinDispatch(NWinAddAtom, (ULONG)hatomtbl,
                     &wa, sizeof(ULONG) * 2 + cbName, &result);
    return (ATOM)result;
}

/*!
 * @brief Find an atom without adding it or touching the usage count.
 * @param [in] hatomtbl  Atom table handle.
 * @param [in] psz       Atom name in one of the four forms.
 * @return Atom value, or 0 if not found.
 */
ATOM APIENTRY Win32FindAtom(HATOMTBL hatomtbl, PCSZ psz)
{
    WinFindAtom_Args wf;
    ATOM             atom = 0;
    int              fmt;
    ULONG            result = 0;
    ULONG            cbName;
    int              rc;

    fmt = F_AtomClassify(psz, &atom);

    if (fmt == F_ATOM_FMT_HASH) return atom;

    if (fmt == F_ATOM_FMT_BANG || fmt == F_ATOM_FMT_FFFF) {
        if (F_AtomIsInteger(atom)) return atom;
        if (AtomIsLocal(hatomtbl)) {
            ATOM r = 0;
            F_AtomStoreLock(&g_AtomStore);
            r = AtomLocalByValue(AtomLocalTable(hatomtbl), atom, FALSE);
            F_AtomStoreUnlock(&g_AtomStore);
            return r;
        }
        {
            WinQueryAtomUsage_Args qu;
            qu.hatomtbl = (ULONG)hatomtbl;
            qu.atom     = (ULONG)atom;
            rc = WinDispatch(NWinQueryAtomUsage, (ULONG)hatomtbl,
                             &qu, sizeof(qu), &result);
            return (result > 0 && result != F_ATOM_USAGE_INT) ? atom : 0;
        }
    }

    if (AtomIsLocal(hatomtbl)) {
        FS_ATOMTABLE *pT = AtomLocalTable(hatomtbl);
        ATOM r = 0;
        if (pT && psz) {
            F_AtomStoreLock(&g_AtomStore);
            r = F_AtomTableFind(pT, psz, (ULONG)strlen(psz));
            F_AtomStoreUnlock(&g_AtomStore);
        }
        return r;
    }
    if (!psz) return 0;
    cbName = (ULONG)strlen(psz);
    if (cbName == 0 || cbName > 255) return 0;
    wf.hatomtbl = (ULONG)hatomtbl;
    wf.cbName   = cbName;
    memcpy(wf.szName, psz, cbName);
    rc = WinDispatch(NWinFindAtom, (ULONG)hatomtbl,
                     &wf, sizeof(ULONG) * 2 + cbName, &result);
    return (ATOM)result;
}

/*!
 * @brief Decrement an atom's usage count; remove it at zero.
 * @param [in] hatomtbl  Atom table handle.
 * @param [in] atom      Atom to delete.
 * @return 0 on success, the atom on failure. Integer atoms return 0.
 */
ATOM APIENTRY Win32DeleteAtom(HATOMTBL hatomtbl, ATOM atom)
{
    WinDeleteAtom_Args wd;
    FS_ATOMTABLE      *pT;
    ULONG              result = 0;
    int                rc;

    if (F_AtomIsInteger(atom)) return 0;
    if (!F_AtomIsString(atom)) return atom;

    if (AtomIsLocal(hatomtbl)) {
        BOOL ok;
        pT = AtomLocalTable(hatomtbl);
        if (!pT) return atom;
        F_AtomStoreLock(&g_AtomStore);
        ok = F_AtomTableDelete(pT, atom);
        F_AtomStoreUnlock(&g_AtomStore);
        return ok ? 0 : atom;
    }
    wd.hatomtbl = (ULONG)hatomtbl;
    wd.atom     = (ULONG)atom;
    rc = WinDispatch(NWinDeleteAtom, (ULONG)hatomtbl,
                     &wd, sizeof(wd), &result);
    return (result == 1) ? 0 : atom;
}

/*!
 * @brief Return an atom's usage count (65535 for integer atoms).
 * @param [in] hatomtbl  Atom table handle.
 * @param [in] atom      Atom to query.
 * @return Usage count, 65535 for integer atoms, 0 on error.
 */
ULONG APIENTRY Win32QueryAtomUsage(HATOMTBL hatomtbl, ATOM atom)
{
    WinQueryAtomUsage_Args wq;
    FS_ATOMTABLE          *pT;
    ULONG                  result = 0;
    int                    rc;

    if (F_AtomIsInteger(atom)) return F_ATOM_USAGE_INT;
    if (!F_AtomIsString(atom)) return 0;

    if (AtomIsLocal(hatomtbl)) {
        ULONG r;
        pT = AtomLocalTable(hatomtbl);
        if (!pT) return 0;
        F_AtomStoreLock(&g_AtomStore);
        r = F_AtomTableQueryUsage(pT, atom);
        F_AtomStoreUnlock(&g_AtomStore);
        return r;
    }
    wq.hatomtbl = (ULONG)hatomtbl;
    wq.atom     = (ULONG)atom;
    rc = WinDispatch(NWinQueryAtomUsage, (ULONG)hatomtbl,
                     &wq, sizeof(wq), &result);
    return result;
}

/*!
 * @brief Return an atom's name length (6 for integer atoms).
 * @param [in] hatomtbl  Atom table handle.
 * @param [in] atom      Atom to query.
 * @return Length excluding NUL, 6 for integer atoms, 0 on error.
 */
ULONG APIENTRY Win32QueryAtomLength(HATOMTBL hatomtbl, ATOM atom)
{
    WinQueryAtomLength_Args wl;
    FS_ATOMTABLE           *pT;
    ULONG                   result = 0;
    int                     rc;

    if (F_AtomIsInteger(atom)) return 6;
    if (!F_AtomIsString(atom)) return 0;

    if (AtomIsLocal(hatomtbl)) {
        ULONG r;
        pT = AtomLocalTable(hatomtbl);
        if (!pT) return 0;
        F_AtomStoreLock(&g_AtomStore);
        r = F_AtomTableQueryLength(pT, atom);
        F_AtomStoreUnlock(&g_AtomStore);
        return r;
    }
    wl.hatomtbl = (ULONG)hatomtbl;
    wl.atom     = (ULONG)atom;
    rc = WinDispatch(NWinQueryAtomLength, (ULONG)hatomtbl,
                     &wl, sizeof(wl), &result);
    return result;
}

/*!
 * @brief Copy an atom's name into the caller's buffer.
 *
 * For integer atoms the name is formatted as "#ddddd" with no
 * leading zeros. For string atoms the stored name is copied.
 *
 * @param [in]  hatomtbl    Atom table handle.
 * @param [in]  atom        Atom to query.
 * @param [out] pszBuffer   Output buffer.
 * @param [in]  ulBufferMax Buffer size in bytes.
 * @return Bytes copied excluding NUL, or 0 on error.
 */
ULONG APIENTRY Win32QueryAtomName(HATOMTBL hatomtbl, ATOM atom,
                                PSZ pszBuffer, ULONG ulBufferMax)
{
    BYTE buf[sizeof(WinQueryAtomName_Args) + 255];
    WinQueryAtomName_Args *wn = (WinQueryAtomName_Args *)buf;
    FS_ATOMTABLE          *pT;
    ULONG                  result = 0;
    int                    rc;

    if (!pszBuffer || ulBufferMax == 0) return 0;

    if (F_AtomIsInteger(atom))
        return F_AtomFormatString(atom, pszBuffer, ulBufferMax);
    if (!F_AtomIsString(atom)) return 0;

    if (AtomIsLocal(hatomtbl)) {
        ULONG r;
        pT = AtomLocalTable(hatomtbl);
        if (!pT) return 0;
        F_AtomStoreLock(&g_AtomStore);
        r = F_AtomTableQueryName(pT, atom, pszBuffer, ulBufferMax);
        F_AtomStoreUnlock(&g_AtomStore);
        return r;
    }
    wn->hatomtbl  = (ULONG)hatomtbl;
    wn->atom      = (ULONG)atom;
    wn->cbBuffer  = ulBufferMax;
    rc = WinDispatch(NWinQueryAtomName, (ULONG)hatomtbl,
                     buf, sizeof(*wn), &result);
    if (rc != 0 || result == 0 || result >= ulBufferMax) {
        pszBuffer[0] = '\0';
        return 0;
    }
    memmove(pszBuffer, buf + sizeof(WinQueryAtomName_Args) - 1, result);
    pszBuffer[result] = '\0';
    return result;
}

}
