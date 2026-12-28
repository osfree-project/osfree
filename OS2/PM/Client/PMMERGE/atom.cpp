/*!
 * @file atom.cpp
 * @brief Client-side PM atom manager.
 *
 * Private atom tables live here (per process, never touch the wire).
 * The system atom table lives on the server. Any handle without
 * F_ATOM_LOCAL_FLAG is forwarded to the server via NWin* opcodes.
 *
 * Storage: F_ATOMSTORE g_AtomStore, one instance per binary,
 * same pattern as g_PmStore in gpi_entry.cpp.
 */

#define INCL_BASE
#define INCL_PM
#include "F_platform.h"
#include "F_cmd.h"
#include "F_debug.h"
#include "pmclient.h"
#include "F_atom.h"

#include "pmmerge.hpp"
#include <string.h>

/*! @brief Client-side pool of private atom tables. */
static F_ATOMTABLE Fc_aAtomTables[F_ATOM_MAX_TABLE];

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
static BOOL Fc_AtomIsLocal(HATOMTBL hatomtbl)
{
    return ((ULONG)hatomtbl & F_ATOM_LOCAL_FLAG) ? TRUE : FALSE;
}

/*!
 * @brief Resolve a local handle to a private atom table pointer.
 * @param [in] hatomtbl  Local atom table handle.
 * @return Pointer to the local table, or NULL if handle is invalid/unused.
 * @retval NULL  Not a local handle, index out of range, or slot unused.
 */
static F_ATOMTABLE *Fc_AtomLocalTable(HATOMTBL hatomtbl)
{
    ULONG idx;
    if (!Fc_AtomIsLocal(hatomtbl)) return NULL;
    idx = ((ULONG)hatomtbl & ~F_ATOM_LOCAL_FLAG) - 1;
    if (idx >= F_ATOM_MAX_TABLE || !Fc_aAtomTables[idx].bUsed) return NULL;
    return &Fc_aAtomTables[idx];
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
    int i, idx = -1;
    (void)ulInitial;
    DosEnterCritSec();
    for (i = 0; i < F_ATOM_MAX_TABLE; i++) {
        if (!Fc_aAtomTables[i].bUsed) {
            F_AtomTableInit(&Fc_aAtomTables[i], ulBuckets);
            idx = i;
            break;
        }
    }
    DosExitCritSec();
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
    if (!Fc_AtomIsLocal(hatomtbl)) return hatomtbl;
    idx = ((ULONG)hatomtbl & ~F_ATOM_LOCAL_FLAG) - 1;
    if (idx >= F_ATOM_MAX_TABLE) return hatomtbl;
    DosEnterCritSec();
    if (!Fc_aAtomTables[idx].bUsed) {
        DosExitCritSec();
        return hatomtbl;
    }
    F_AtomTableDestroy(&Fc_aAtomTables[idx]);
    DosExitCritSec();
    return (HATOMTBL)NULL;
}

/*!
 * @brief Return the system atom table handle from the server.
 * @return System-table handle, or NULLHANDLE on transport error.
 */
HATOMTBL APIENTRY Win32QuerySystemAtomTable(VOID)
{
    WinQuerySystemAtomTable_Args a;
    a.dummy = 0;
    return (HATOMTBL)SendWinAsync(NWinQuerySystemAtomTable, 0, &a, sizeof(a));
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
    ULONG           cbName;

    fmt = F_AtomClassify(psz, &atom);

    /* "#" form: integer atom, resolved locally, table untouched. */
    if (fmt == F_ATOM_FMT_HASH) return atom;

    /* "!" / FFFF forms. */
    if (fmt == F_ATOM_FMT_BANG || fmt == F_ATOM_FMT_FFFF) {
        if (F_AtomIsInteger(atom)) return atom;
        if (Fc_AtomIsLocal(hatomtbl))
            return F_AtomTableTouchByValue(Fc_AtomLocalTable(hatomtbl), atom, TRUE);
        {
            Win32IncrementAtomUsage_Args ia;
            ia.hatomtbl = (ULONG)hatomtbl;
            ia.atom     = (ULONG)atom;
            ia.inc      = 1;
            return (ATOM)SendWinAsync(NWin32IncrementAtomUsage,
                                      (ULONG)hatomtbl, &ia, sizeof(ia));
        }
    }

    /* Plain string. */
    if (Fc_AtomIsLocal(hatomtbl))
        return psz ? F_AtomTableAdd(Fc_AtomLocalTable(hatomtbl), psz, (ULONG)strlen(psz)) : 0;
    if (!psz) return 0;
    cbName = (ULONG)strlen(psz);
    if (cbName == 0 || cbName > 255) return 0;
    wa.hatomtbl = (ULONG)hatomtbl;
    wa.cbName   = cbName;
    memcpy(wa.szName, psz, cbName);
    return (ATOM)SendWinAsync(NWinAddAtom, (ULONG)hatomtbl,
                              &wa, sizeof(ULONG) * 2 + cbName);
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

    fmt = F_AtomClassify(psz, &atom);

    if (fmt == F_ATOM_FMT_HASH) return atom;

    if (fmt == F_ATOM_FMT_BANG || fmt == F_ATOM_FMT_FFFF) {
        if (F_AtomIsInteger(atom)) return atom;
        if (Fc_AtomIsLocal(hatomtbl))
            return F_AtomTableTouchByValue(Fc_AtomLocalTable(hatomtbl), atom, FALSE);
        {
            WinQueryAtomUsage_Args qu;
            qu.hatomtbl = (ULONG)hatomtbl;
            qu.atom     = (ULONG)atom;
            result = SendWinAsync(NWinQueryAtomUsage,
                                  (ULONG)hatomtbl, &qu, sizeof(qu));
            return (result > 0 && result != F_ATOM_USAGE_INT) ? atom : 0;
        }
    }

    if (Fc_AtomIsLocal(hatomtbl))
        return psz ? F_AtomTableFind(Fc_AtomLocalTable(hatomtbl), psz, (ULONG)strlen(psz)) : 0;
    if (!psz) return 0;
    cbName = (ULONG)strlen(psz);
    if (cbName == 0 || cbName > 255) return 0;
    wf.hatomtbl = (ULONG)hatomtbl;
    wf.cbName   = cbName;
    memcpy(wf.szName, psz, cbName);
    return (ATOM)SendWinAsync(NWinFindAtom, (ULONG)hatomtbl,
                              &wf, sizeof(ULONG) * 2 + cbName);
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
    ULONG              result = 0;

    if (F_AtomIsInteger(atom)) return 0;
    if (!F_AtomIsString(atom)) return atom;

    if (Fc_AtomIsLocal(hatomtbl))
        return F_AtomTableDelete(Fc_AtomLocalTable(hatomtbl), atom) ? 0 : atom;
    wd.hatomtbl = (ULONG)hatomtbl;
    wd.atom     = (ULONG)atom;
    result = SendWinAsync(NWinDeleteAtom, (ULONG)hatomtbl, &wd, sizeof(wd));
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

    if (F_AtomIsInteger(atom)) return F_ATOM_USAGE_INT;
    if (!F_AtomIsString(atom)) return 0;

    if (Fc_AtomIsLocal(hatomtbl))
        return F_AtomTableQueryUsage(Fc_AtomLocalTable(hatomtbl), atom);
    wq.hatomtbl = (ULONG)hatomtbl;
    wq.atom     = (ULONG)atom;
    return SendWinAsync(NWinQueryAtomUsage, (ULONG)hatomtbl, &wq, sizeof(wq));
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

    if (F_AtomIsInteger(atom)) return 6;
    if (!F_AtomIsString(atom)) return 0;

    if (Fc_AtomIsLocal(hatomtbl))
        return F_AtomTableQueryLength(Fc_AtomLocalTable(hatomtbl), atom);
    wl.hatomtbl = (ULONG)hatomtbl;
    wl.atom     = (ULONG)atom;
    return SendWinAsync(NWinQueryAtomLength, (ULONG)hatomtbl, &wl, sizeof(wl));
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
    ULONG                  result = 0;

    if (!pszBuffer || ulBufferMax == 0) return 0;

    if (F_AtomIsInteger(atom))
        return F_AtomFormatString(atom, pszBuffer, ulBufferMax);
    if (!F_AtomIsString(atom)) return 0;

    if (Fc_AtomIsLocal(hatomtbl))
        return F_AtomTableQueryName(Fc_AtomLocalTable(hatomtbl), atom, pszBuffer, ulBufferMax);
    memset(buf, 0, sizeof(buf));
    wn->hatomtbl  = (ULONG)hatomtbl;
    wn->atom      = (ULONG)atom;
    wn->cbBuffer  = ulBufferMax;
    result = SendWinAsyncData(NWinQueryAtomName, (ULONG)hatomtbl,
                              buf, sizeof(buf));
    if (result == 0 || result >= ulBufferMax) {
        pszBuffer[0] = '\0';
        return 0;
    }
    memmove(pszBuffer, buf + sizeof(WinQueryAtomName_Args) - 1, result);
    pszBuffer[result] = '\0';
    return result;
}

}
