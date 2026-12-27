/*!
 * @file F_atom.h
 * @brief PM atom-table core: hash storage, integer/string atom rules.
 *
 * One shared implementation used by both binaries, same pattern as
 * F_pmtype.h: types + extern storage + static inline logic. The
 * server defines g_AtomStore for the single system table; the client
 * defines g_AtomStore for private (per-process) tables. Storage is
 * allocated once per binary, exactly like g_PmStore.
 *
 * EDM2 rules implemented:
 *   - integer atoms 0x0001..0xBFFF: no storage, no usage count;
 *   - string atoms  0xC000..0xFFFF: stored, usage count;
 *   - the four psz forms (FFFF, "!", "#ddddd", plain string).
 *
 * The FFFF and "!" forms are normalised by the caller: both mean
 * "atom passed by value". For a string atom, WinAddAtom increments
 * the usage count, WinFindAtom only checks existence. The "#" form
 * is an integer atom and never touches the table.
 */
#ifndef F_ATOM_H
#define F_ATOM_H

#include <string.h>

#ifdef __cplusplus
extern "C" {
#endif

#define F_ATOM_LOCAL_FLAG    0x80000000UL /*!< Client private-handle tag. */
#define F_ATOM_SYSTEM_HANDLE 1UL          /*!< Server system-table handle. */

/*! @brief psz format classification for WinAddAtom / WinFindAtom. */
#define F_ATOM_FMT_STR   0  /*!< Plain string. */
#define F_ATOM_FMT_HASH  1  /*!< "#ddddd" integer atom. */
#define F_ATOM_FMT_BANG  2  /*!< "!" + 2 bytes as atom. */
#define F_ATOM_FMT_FFFF  3  /*!< Pointer value, HIWORD == -1, LOWORD = atom. */

#define F_ATOM_INT_MAX       0xBFFFUL   /*!< Highest integer atom. */
#define F_ATOM_STR_BASE      0xC000UL   /*!< Lowest string atom. */
#define F_ATOM_STR_MAX       0xFFFFUL   /*!< Highest string atom. */
#define F_ATOM_USAGE_INT     65535UL    /*!< WinQueryAtomUsage: integer atom. */
#define F_ATOM_USAGE_MAX     65534UL    /*!< Saturation, avoids the sentinel. */
#define F_ATOM_NAME_MAX      256        /*!< 255 chars + NUL. */
#define F_ATOM_MAX_ENTRY     1024       /*!< String atoms per table. */
#define F_ATOM_MAX_BUCKET    256
#define F_ATOM_DEF_BUCKET    37         /*!< EDM2 default when ulBuckets == 0. */
#define F_ATOM_MAX_TABLE     8          /*!< Tables per binary. */
#define F_ATOM_POOL_SIZE     16384      /*!< Name-pool bytes per table. */
#define F_ATOM_LOCAL_FLAG    0x80000000UL /*!< Client private-handle tag. */

/*!
 * @brief One stored string atom.
 * 8 bytes, matching the EDM2 control-data budget of 8 bytes per atom.
 */
typedef struct _FS_ATOMENTRY {
    USHORT usNext;     /*!< Next in bucket chain (index+1), 0 = end. */
    USHORT usUsage;    /*!< Usage count; 0 = slot free. */
    USHORT cchName;    /*!< Name length excluding NUL. */
    USHORT offName;    /*!< Offset into the name pool. */
} FS_ATOMENTRY;

/*!
 * @brief A single atom table: hash buckets, entry pool, name pool.
 */
typedef struct _FS_ATOMTABLE {
    BOOL         bUsed;
    USHORT       cBucket;
    USHORT       cEntry;
    USHORT       cbPool;
    USHORT       ausBucket[F_ATOM_MAX_BUCKET];
    FS_ATOMENTRY aEntry[F_ATOM_MAX_ENTRY];
    CHAR         szPool[F_ATOM_POOL_SIZE];
} FS_ATOMTABLE;

/*!
 * @brief Top-level atom store for one binary.
 * Server: slot 0 is the system table. Client: slots are private
 * tables allocated by WinCreateAtomTable.
 */
typedef struct _FS_ATOMSTORE {
    FS_ATOMTABLE aTable[F_ATOM_MAX_TABLE];
    HMTX         hmtx;   /*!< Optional; NULL = no locking. */
    BOOL         bInit;
} FS_ATOMSTORE;

/*! @brief Per-binary storage, defined once in atom.cpp (client) and
 *  once in dispatch_win_atom.cpp (server). */
extern FS_ATOMSTORE g_AtomStore;

/* --------------------------------------------------------------------- */
/*  Integer/string classification (pure arithmetic, no table state)      */
/* --------------------------------------------------------------------- */

/*!
 * @brief Test whether an atom is an integer atom.
 * @param [in] atom  Atom value.
 * @return TRUE for 0x0001..0xBFFF.
 * @retval TRUE   Integer atom.
 * @retval FALSE  String atom or zero.
 */
static inline BOOL F_AtomIsInteger(ATOM atom)
{
    return (atom >= 1 && atom <= (ATOM)F_ATOM_INT_MAX) ? TRUE : FALSE;
}

/*!
 * @brief Test whether an atom is a string atom.
 * @param [in] atom  Atom value.
 * @return TRUE for 0xC000..0xFFFF.
 * @retval TRUE   String atom.
 * @retval FALSE  Integer atom or zero.
 */
static inline BOOL F_AtomIsString(ATOM atom)
{
    return (atom >= (ATOM)F_ATOM_STR_BASE && atom <= (ATOM)F_ATOM_STR_MAX)
           ? TRUE : FALSE;
}

/*!
 * @brief Parse "#ddddd" into an integer atom.
 * @param [in] psz  String starting with '#'.
 * @return Atom 1..F_ATOM_INT_MAX, or 0 if not a valid integer atom.
 * @retval 0  No digits, or value outside the integer range.
 */
static inline ATOM F_AtomFromHashString(const char *psz)
{
    ULONG val = 0;
    int   i, ndig = 0;
    if (!psz || psz[0] != '#') return 0;
    for (i = 1; i <= 5 && psz[i] >= '0' && psz[i] <= '9'; i++) {
        val = val * 10 + (ULONG)(psz[i] - '0');
        ndig++;
    }
    if (ndig == 0) return 0;
    if (val < 1 || val > F_ATOM_INT_MAX) return 0;
    return (ATOM)val;
}

/*!
 * @brief Format an integer atom as "#ddddd" (no leading zeros).
 * @param [in]  atom    Integer atom.
 * @param [out] pszOut  Output buffer.
 * @param [in]  cbMax   Buffer size in bytes.
 * @return Bytes written excluding NUL, or 0 on error.
 * @retval 0  Not an integer atom, or buffer too small.
 */
static inline ULONG F_AtomFormatString(ATOM atom, char *pszOut, ULONG cbMax)
{
    char  tmp[6];
    ULONG val = (ULONG)atom;
    int   n = 0, i;
    if (!pszOut || cbMax == 0 || !F_AtomIsInteger(atom)) return 0;
    while (val > 0 && n < 5) { tmp[n++] = (char)('0' + val % 10); val /= 10; }
    if ((ULONG)(n + 1) > cbMax) return 0;
    pszOut[0] = '#';
    for (i = 0; i < n; i++) pszOut[1 + i] = tmp[n - 1 - i];
    if ((ULONG)(n + 1) < cbMax) pszOut[n + 1] = '\0';
    return (ULONG)(n + 1);
}

/*!
 * @brief Classify a WinAddAtom / WinFindAtom psz argument.
 *
 * The FFFF form is detected from the pointer value before any
 * dereference, so an encoded atom pointer is never read as a string.
 * WinAddAtom reads 2 bytes after "!" (ATOM width); the EDM2 page for
 * WinAddAtom says "four bytes" but WinFindAtom says "two", and ATOM
 * is USHORT, so 2 bytes is used consistently.
 *
 * @param [in]  psz   Atom name in one of the four forms.
 * @param [out] patom Receives the atom for HASH/BANG/FFFF forms.
 * @return One of F_ATOM_FMT_STR / _HASH / _BANG / _FFFF.
 */
static inline int F_AtomClassify(PCSZ psz, ATOM *patom)
{
    ULONG ptr = (ULONG)(const void *)psz;
    *patom = 0;
    if (HIUSHORT(ptr) == 0xFFFF) {           /* FFFF form: never dereference */
        *patom = (ATOM)LOUSHORT(ptr);
        return F_ATOM_FMT_FFFF;
    }
    if (!psz || psz[0] == '\0') return F_ATOM_FMT_STR;
    if (psz[0] == '#') {
        *patom = F_AtomFromHashString(psz);
        return F_ATOM_FMT_HASH;
    }
    if (psz[0] == '!') {
        *patom = (ATOM)(((UCHAR)psz[1]) | ((UCHAR)psz[2] << 8));
        return F_ATOM_FMT_BANG;
    }
    return F_ATOM_FMT_STR;
}

/* --------------------------------------------------------------------- */
/*  Hash helper                                                          */
/* --------------------------------------------------------------------- */

/*!
 * @brief Hash a name into a bucket index.
 * @param [in] psz      Name bytes.
 * @param [in] cch      Name length excluding NUL.
 * @param [in] cBucket  Bucket count.
 * @return Bucket index in 0..cBucket-1.
 */
static inline ULONG F_AtomHash(const char *psz, ULONG cch, ULONG cBucket)
{
    ULONG h = 0, i;
    for (i = 0; i < cch; i++) h = h * 31 + (UCHAR)psz[i];
    return (cBucket > 0) ? (h % cBucket) : 0;
}

/* --------------------------------------------------------------------- */
/*  Store lifecycle / locking                                            */
/* --------------------------------------------------------------------- */

/*!
 * @brief Initialise a store (once). Creates the lock mutex.
 * @param [in,out] pS  Store to initialise.
 */
static inline void F_AtomStoreInit(FS_ATOMSTORE *pS)
{
    if (pS->bInit) return;
    memset(pS->aTable, 0, sizeof(pS->aTable));
    pS->hmtx = NULL;
    DosCreateMutexSem(NULL, &pS->hmtx, 0, FALSE);
    pS->bInit = TRUE;
}

/*!
 * @brief Acquire the store lock. No-op when the mutex is absent.
 * @param [in,out] pS  Store.
 */
static inline void F_AtomStoreLock(FS_ATOMSTORE *pS)
{
    if (pS->bInit && pS->hmtx)
        DosRequestMutexSem(pS->hmtx, SEM_INDEFINITE_WAIT);
}

/*!
 * @brief Release the store lock. No-op when the mutex is absent.
 * @param [in,out] pS  Store.
 */
static inline void F_AtomStoreUnlock(FS_ATOMSTORE *pS)
{
    if (pS->bInit && pS->hmtx)
        DosReleaseMutexSem(pS->hmtx);
}

/*!
 * @brief Initialise one table.
 * @param [in,out] pT       Table slot.
 * @param [in]     cBucket  Hash buckets; 0 -> 37, clamped to max.
 */
static inline void F_AtomTableInit(FS_ATOMTABLE *pT, ULONG cBucket)
{
    memset(pT, 0, sizeof(*pT));
    if (cBucket == 0) cBucket = F_ATOM_DEF_BUCKET;
    if (cBucket > F_ATOM_MAX_BUCKET) cBucket = F_ATOM_MAX_BUCKET;
    pT->cBucket = (USHORT)cBucket;
    pT->bUsed   = TRUE;
}

/*!
 * @brief Allocate a free table slot and initialise it.
 * @param [in,out] pS       Store.
 * @param [in]     cBucket  Hash buckets for the new table.
 * @return Slot index, or -1 when the store is full.
 * @retval >=0  Allocated slot index.
 * @retval -1   No free slot.
 */
static inline int F_AtomStoreAllocTable(FS_ATOMSTORE *pS, ULONG cBucket)
{
    int i;
    if (!pS->bInit) F_AtomStoreInit(pS);
    for (i = 0; i < F_ATOM_MAX_TABLE; i++) {
        if (!pS->aTable[i].bUsed) {
            F_AtomTableInit(&pS->aTable[i], cBucket);
            return i;
        }
    }
    return -1;
}

/*!
 * @brief Free a table slot.
 * @param [in,out] pS   Store.
 * @param [in]     idx  Slot index.
 */
static inline void F_AtomStoreFreeTable(FS_ATOMSTORE *pS, int idx)
{
    if (idx < 0 || idx >= F_ATOM_MAX_TABLE) return;
    memset(&pS->aTable[idx], 0, sizeof(FS_ATOMTABLE));
}

/* --------------------------------------------------------------------- */
/*  Table operations (caller holds F_AtomStoreLock)                      */
/* --------------------------------------------------------------------- */

/*!
 * @brief Look up an entry by string-atom value.
 * @param [in] pT    Table.
 * @param [in] atom  String atom.
 * @return Entry pointer, or NULL when the atom is not live.
 * @retval NULL  Not a string atom, out of range, or usage count zero.
 */
static inline FS_ATOMENTRY *F_AtomTableEntry(FS_ATOMTABLE *pT, ATOM atom)
{
    ULONG idx;
    if (!pT || !pT->bUsed || !F_AtomIsString(atom)) return NULL;
    idx = (ULONG)(atom - (ATOM)F_ATOM_STR_BASE);
    if (idx >= F_ATOM_MAX_ENTRY) return NULL;
    if (pT->aEntry[idx].usUsage == 0) return NULL;
    return &pT->aEntry[idx];
}

/*!
 * @brief Add a string, or increment the usage count if present.
 * @param [in,out] pT   Table.
 * @param [in]     psz  Name bytes (not necessarily NUL-terminated).
 * @param [in]     cch  Name length excluding NUL.
 * @return String atom, or 0 on failure.
 * @retval 0  Invalid args, table full, or name pool exhausted.
 */
static inline ATOM F_AtomTableAdd(FS_ATOMTABLE *pT, const char *psz, ULONG cch)
{
    ULONG         h, i;
    USHORT        idx;
    FS_ATOMENTRY *pE;
    if (!pT || !pT->bUsed || !psz || cch == 0 || cch > 255) return 0;
    h = F_AtomHash(psz, cch, pT->cBucket);
    idx = pT->ausBucket[h];
    while (idx != 0) {
        pE = &pT->aEntry[idx - 1];
        if (pE->cchName == cch &&
            memcmp(&pT->szPool[pE->offName], psz, cch) == 0) {
            if (pE->usUsage < F_ATOM_USAGE_MAX) pE->usUsage++;
            return (ATOM)(F_ATOM_STR_BASE + (idx - 1));
        }
        idx = pE->usNext;
    }
    for (i = 0; i < F_ATOM_MAX_ENTRY; i++)
        if (pT->aEntry[i].usUsage == 0) break;
    if (i >= F_ATOM_MAX_ENTRY) return 0;
    if ((ULONG)pT->cbPool + cch + 1 > F_ATOM_POOL_SIZE) return 0;
    pE = &pT->aEntry[i];
    pE->offName = pT->cbPool;
    pE->cchName = (USHORT)cch;
    pE->usUsage = 1;
    memcpy(&pT->szPool[pT->cbPool], psz, cch);
    pT->szPool[pT->cbPool + cch] = '\0';
    pT->cbPool += (USHORT)(cch + 1);
    pE->usNext = pT->ausBucket[h];
    pT->ausBucket[h] = (USHORT)(i + 1);
    pT->cEntry++;
    return (ATOM)(F_ATOM_STR_BASE + i);
}

/*!
 * @brief Find a string without adding it or touching the usage count.
 * @param [in] pT   Table.
 * @param [in] psz  Name bytes.
 * @param [in] cch  Name length excluding NUL.
 * @return String atom, or 0 if not found.
 */
static inline ATOM F_AtomTableFind(FS_ATOMTABLE *pT, const char *psz, ULONG cch)
{
    ULONG         h;
    USHORT        idx;
    FS_ATOMENTRY *pE;
    if (!pT || !pT->bUsed || !psz || cch == 0 || cch > 255) return 0;
    h = F_AtomHash(psz, cch, pT->cBucket);
    idx = pT->ausBucket[h];
    while (idx != 0) {
        pE = &pT->aEntry[idx - 1];
        if (pE->cchName == cch &&
            memcmp(&pT->szPool[pE->offName], psz, cch) == 0)
            return (ATOM)(F_ATOM_STR_BASE + (idx - 1));
        idx = pE->usNext;
    }
    return 0;
}

/*!
 * @brief Decrement an atom's usage count; remove it at zero.
 * @param [in,out] pT    Table.
 * @param [in]     atom  String atom.
 * @return TRUE on success, FALSE when the atom is not live.
 * @retval TRUE  Count decremented (and entry removed at zero).
 * @retval FALSE Atom not found.
 * @remark Pool space is not reclaimed; freed entries are reused but
 *         the pool only grows within the table's lifetime.
 */
static inline BOOL F_AtomTableDelete(FS_ATOMTABLE *pT, ATOM atom)
{
    FS_ATOMENTRY *pE;
    ULONG         i, h;
    USHORT        cur, prev = 0;
    if (!pT || !pT->bUsed) return FALSE;
    pE = F_AtomTableEntry(pT, atom);
    if (!pE) return FALSE;
    if (pE->usUsage > 1) { pE->usUsage--; return TRUE; }
    i = (ULONG)(atom - (ATOM)F_ATOM_STR_BASE);
    h = F_AtomHash(&pT->szPool[pE->offName], pE->cchName, pT->cBucket);
    cur = pT->ausBucket[h];
    while (cur != 0) {
        if (cur == (USHORT)(i + 1)) {
            if (prev == 0) pT->ausBucket[h] = pT->aEntry[i].usNext;
            else           pT->aEntry[prev - 1].usNext = pT->aEntry[i].usNext;
            break;
        }
        prev = cur;
        cur  = pT->aEntry[cur - 1].usNext;
    }
    memset(&pT->aEntry[i], 0, sizeof(FS_ATOMENTRY));
    if (pT->cEntry > 0) pT->cEntry--;
    return TRUE;
}

/*!
 * @brief Copy an atom's name into the caller's buffer.
 * @param [in]  pT      Table.
 * @param [in]  atom    String atom.
 * @param [out] pszOut  Output buffer.
 * @param [in]  cbMax   Buffer size in bytes.
 * @return Bytes copied excluding NUL, or 0 on error.
 * @retval 0  Atom not live, or NULL/zero buffer.
 */
static inline ULONG F_AtomTableQueryName(FS_ATOMTABLE *pT, ATOM atom,
                                         char *pszOut, ULONG cbMax)
{
    FS_ATOMENTRY *pE = F_AtomTableEntry(pT, atom);
    ULONG         n;
    if (!pE || !pszOut || cbMax == 0) return 0;
    n = pE->cchName;
    if (n > cbMax - 1) n = cbMax - 1;
    memcpy(pszOut, &pT->szPool[pE->offName], n);
    pszOut[n] = '\0';
    return n;
}

/*!
 * @brief Return an atom's name length.
 * @param [in] pT    Table.
 * @param [in] atom  String atom.
 * @return Length excluding NUL, or 0 when the atom is not live.
 */
static inline ULONG F_AtomTableQueryLength(FS_ATOMTABLE *pT, ATOM atom)
{
    FS_ATOMENTRY *pE = F_AtomTableEntry(pT, atom);
    return pE ? (ULONG)pE->cchName : 0;
}

/*!
 * @brief Return an atom's usage count.
 * @param [in] pT    Table.
 * @param [in] atom  String atom.
 * @return Usage count, or 0 when the atom is not live.
 */
static inline ULONG F_AtomTableQueryUsage(FS_ATOMTABLE *pT, ATOM atom)
{
    FS_ATOMENTRY *pE = F_AtomTableEntry(pT, atom);
    return pE ? (ULONG)pE->usUsage : 0;
}

#ifdef __cplusplus
}
#endif
#endif /* F_ATOM_H */
