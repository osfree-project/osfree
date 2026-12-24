/*!
 * @file F_pmtype.h
 * @brief PM message-parameter type descriptors and their registry.
 *
 * Two tables, mirroring the two PM registration calls:
 *   message table   <- WinRegisterUserMsg(hab, msgid, datatype1, dir1,
 *                                         datatype2, dir2, datatyper)
 *   data-type table <- WinRegisterUserDatatype(hab, datatype, count, types)
 *
 * Type codes are the DTYP_* constants from pmtypes.h. A pointer type is
 * the negation of its base type, so DTYP_PWNDPARAMS is -DTYP_WNDPARAMS.
 *
 * The helpers are static inline; the only thing each side must provide
 * is the storage itself:
 *   client: FS_PMSTORE g_PmStore;  in gpi_entry.cpp
 *   server: FS_PMSTORE g_PmStore;  in dispatch_win_mq.cpp
 *
 * The includer must already have the PM base types (ULONG, LONG, BOOL)
 * and the WM_* / RUM_* constants, exactly as gpi_ps.h relies on its
 * includer for DM_* / DCTL_*.
 *
 * Registration is append-only: PM defines no unregistration, so entries
 * live for the lifetime of the process.
 */
#ifndef F_PMTYPE_H
#define F_PMTYPE_H

#include <string.h>

#ifdef __cplusplus
extern "C" {
#endif

/*! @brief Maximum number of registered message descriptors. */
#define F_PM_MAX_MSG        128
/*! @brief Maximum number of registered data-type descriptors. */
#define F_PM_MAX_TYPE       64
/*! @brief Maximum number of component codes in one data-type descriptor. */
#define F_PM_MAX_TYPEFIELDS 64
/*! @brief Capacity of the component-code pool, in LONG entries. */
#define F_PM_POOL_ENTRIES   (F_PM_MAX_TYPE * F_PM_MAX_TYPEFIELDS)

/*! @brief dt value meaning "plain value, nothing to marshal". */
#define F_PM_DT_NONE        0
/*! @brief dir value for a parameter that carries no pointed-to storage. */
#define F_PM_DIR_NONE       0

/*!
 * @struct _FS_MSGDESC
 * @brief Marshalling descriptor of one window message.
 *
 * Field set mirrors WinRegisterUserMsg. A dt of F_PM_DT_NONE means the
 * parameter is a plain value (packed SHORTs, a handle, a flag word) that
 * needs no copying; its dir is then F_PM_DIR_NONE. dtr is always an
 * output, per the PM reference.
 */
typedef struct _FS_MSGDESC {
    ULONG ulMsg;   /*!< Message identifier (WM_*, TBM_*, ...).            */
    LONG  dt1;     /*!< Data type of mp1, DTYP_* or F_PM_DT_NONE.         */
    LONG  dir1;    /*!< RUM_IN / RUM_OUT / RUM_INOUT, or F_PM_DIR_NONE.   */
    LONG  dt2;     /*!< Data type of mp2.                                 */
    LONG  dir2;    /*!< Direction for mp2.                                */
    LONG  dtr;     /*!< Data type of the message result.                  */
} FS_MSGDESC;

/*!
 * @struct _FS_TYPEDESC
 * @brief Layout descriptor of one data type.
 *
 * Mirrors WinRegisterUserDatatype: an ordered array of component type
 * codes, where DTYP_CTL_ARRAY / DTYP_CTL_PARRAY / DTYP_CTL_OFFSET /
 * DTYP_CTL_LENGTH introduce sequences describing arrays, lengths and
 * offsets. count == 0 marks a leaf type whose size is cbFixed and which
 * has no internal layout. pTypes points into registry-owned storage.
 */
typedef struct _FS_TYPEDESC {
    LONG        dt;      /*!< Data type code being described.            */
    ULONG       cbFixed; /*!< Fixed-part size in bytes, 0 if unknown.    */
    ULONG       count;   /*!< Entries in pTypes, 0 = leaf.               */
    const LONG *pTypes;  /*!< Component codes, NULL when count is 0.     */
} FS_TYPEDESC;

/*!
 * @struct _FS_PMSTORE
 * @brief Registry storage: both tables, the code pool and the init flag.
 *
 * A POD, so static zero-initialisation of the single per-binary instance
 * is enough; no constructor is needed.
 */
typedef struct _FS_PMSTORE {
    FS_MSGDESC  aMsg[F_PM_MAX_MSG];       /*!< Message descriptors.      */
    ULONG       cMsg;                     /*!< Entries used in aMsg.     */
    FS_TYPEDESC aType[F_PM_MAX_TYPE];     /*!< Data-type descriptors.    */
    ULONG       cType;                    /*!< Entries used in aType.    */
    LONG        aPool[F_PM_POOL_ENTRIES]; /*!< Copied component codes.   */
    ULONG       cPool;                    /*!< Entries used in aPool.    */
    BOOL        bInit;                    /*!< Built-ins seeded.         */
} FS_PMSTORE;

/*! @brief Single registry per binary; defined in gpi_entry.cpp / dispatch.cpp. */
extern FS_PMSTORE g_PmStore;

/*!
 * @brief Test whether a code is one of the DTYP_CTL_* control codes.
 * @param [in] dt  Code to test.
 * @return TRUE for a control code, FALSE otherwise.
 * @retval TRUE   DTYP_CTL_ARRAY, DTYP_CTL_PARRAY, DTYP_CTL_OFFSET or
 *                DTYP_CTL_LENGTH.
 * @retval FALSE  An ordinary type code.
 */
static inline BOOL F_PmIsCtl(LONG dt)
{
    return (dt == DTYP_CTL_ARRAY  || dt == DTYP_CTL_PARRAY ||
            dt == DTYP_CTL_OFFSET || dt == DTYP_CTL_LENGTH) ? TRUE : FALSE;
}

/*!
 * @brief Entries a control code introduces, including itself.
 * @param [in] dt  Control code.
 * @return Sequence length.
 * @retval 3  DTYP_CTL_ARRAY or DTYP_CTL_PARRAY.
 * @retval 4  DTYP_CTL_OFFSET or DTYP_CTL_LENGTH.
 * @retval 0  Not a control code.
 */
static inline ULONG F_PmCtlLen(LONG dt)
{
    if (dt == DTYP_CTL_ARRAY || dt == DTYP_CTL_PARRAY) return 3;
    if (dt == DTYP_CTL_OFFSET || dt == DTYP_CTL_LENGTH) return 4;
    return 0;
}

/*!
 * @brief Test whether a type code denotes a pointer.
 *
 * DTYP_CTL_PARRAY is negative but is a control code, not a pointer type,
 * so it is excluded explicitly.
 *
 * @param [in] dt  Data type code.
 * @return TRUE for a pointer type, FALSE otherwise.
 * @retval TRUE   dt is negative and is not DTYP_CTL_PARRAY.
 * @retval FALSE  dt is a non-pointer type or a control code.
 */
static inline BOOL F_PmTypeIsPointer(LONG dt)
{
    return (dt < 0 && dt != DTYP_CTL_PARRAY) ? TRUE : FALSE;
}

/*!
 * @brief Reduce a pointer type code to its base type.
 * @param [in] dt  Data type code.
 * @return Base type code for a pointer, dt unchanged otherwise.
 */
static inline LONG F_PmTypeBase(LONG dt)
{
    return F_PmTypeIsPointer(dt) ? -dt : dt;
}

/*!
 * @brief Test whether a direction code is acceptable.
 * @param [in] dir  Direction code.
 * @return TRUE if valid, FALSE otherwise.
 * @retval TRUE   F_PM_DIR_NONE, RUM_IN, RUM_OUT or RUM_INOUT.
 * @retval FALSE  Any other value.
 */
static inline BOOL F_PmDirOk(LONG dir)
{
    return (dir == F_PM_DIR_NONE || dir == RUM_IN ||
            dir == RUM_OUT || dir == RUM_INOUT) ? TRUE : FALSE;
}

/*!
 * @brief Validate a component-code array without registering it.
 *
 * Structural checks only: control sequences must be complete, indices
 * must be in range, the ARRAY size component must precede its sequence,
 * and the LENGTH range must be ordered. Type-kind checks (numeric length
 * component, unsigned offset component, index not pointing into a control
 * sequence) need per-type kind data and are not done yet.
 *
 * @param [in] pTypes  Component type codes.
 * @param [in] count   Number of entries.
 * @return TRUE if the array is structurally well formed.
 * @retval TRUE   All sequences complete and indices in range.
 * @retval FALSE  Truncated sequence, stray code, or bad index.
 */
static inline BOOL F_PmTypeValidateLayout(const LONG *pTypes, ULONG count)
{
    ULONG i, len;
    LONG  idx, idx2;

    if (count == 0) return TRUE;
    if (!pTypes || count > F_PM_MAX_TYPEFIELDS) return FALSE;

    i = 0;
    while (i < count) {
        if (!F_PmIsCtl(pTypes[i])) {
            if (pTypes[i] == F_PM_DT_NONE) return FALSE;
            i++;
            continue;
        }
        len = F_PmCtlLen(pTypes[i]);
        if (i + len > count) return FALSE;

        switch (pTypes[i]) {
        case DTYP_CTL_ARRAY:
            idx = pTypes[i + 2];
            if (idx >= 0 && ((ULONG)idx >= count || (ULONG)idx >= i))
                return FALSE;
            break;
        case DTYP_CTL_PARRAY:
            idx = pTypes[i + 2];
            if (idx >= 0 && (ULONG)idx >= count) return FALSE;
            break;
        case DTYP_CTL_OFFSET:
            idx = pTypes[i + 3];
            if (idx >= 0 && (ULONG)idx >= count) return FALSE;
            break;
        case DTYP_CTL_LENGTH:
            idx  = pTypes[i + 2];
            idx2 = pTypes[i + 3];
            if (idx  >= 0 && (ULONG)idx  >= count) return FALSE;
            if (idx2 >= 0 && (ULONG)idx2 >= count) return FALSE;
            if (idx >= 0 && idx2 >= 0 && idx2 < idx) return FALSE;
            break;
        default:
            return FALSE;
        }
        i += len;
    }
    return TRUE;
}

/*!
 * @brief Register a message descriptor, built-in identifiers allowed.
 * @param [in] ulMsg  Message identifier.
 * @param [in] dt1    Data type of mp1, or F_PM_DT_NONE.
 * @param [in] dir1   Direction for mp1, or F_PM_DIR_NONE.
 * @param [in] dt2    Data type of mp2, or F_PM_DT_NONE.
 * @param [in] dir2   Direction for mp2, or F_PM_DIR_NONE.
 * @param [in] dtr    Data type of the result.
 * @return TRUE if registered, FALSE on rejection.
 * @retval TRUE   Descriptor appended.
 * @retval FALSE  Duplicate identifier, inconsistent dt/dir, invalid
 *                direction, or table full.
 */
static inline BOOL F_PmTypeRegMsg(ULONG ulMsg, LONG dt1, LONG dir1,
                                  LONG dt2, LONG dir2, LONG dtr)
{
    ULONG i;

    if (ulMsg == 0) return FALSE;
    if (!F_PmDirOk(dir1) || !F_PmDirOk(dir2)) return FALSE;
    if (F_PmIsCtl(dt1) || F_PmIsCtl(dt2) || F_PmIsCtl(dtr)) return FALSE;
    if ((dt1 == F_PM_DT_NONE) != (dir1 == F_PM_DIR_NONE)) return FALSE;
    if ((dt2 == F_PM_DT_NONE) != (dir2 == F_PM_DIR_NONE)) return FALSE;

    for (i = 0; i < g_PmStore.cMsg; i++)
        if (g_PmStore.aMsg[i].ulMsg == ulMsg) return FALSE;
    if (g_PmStore.cMsg >= F_PM_MAX_MSG) return FALSE;

    g_PmStore.aMsg[g_PmStore.cMsg].ulMsg = ulMsg;
    g_PmStore.aMsg[g_PmStore.cMsg].dt1   = dt1;
    g_PmStore.aMsg[g_PmStore.cMsg].dir1  = dir1;
    g_PmStore.aMsg[g_PmStore.cMsg].dt2   = dt2;
    g_PmStore.aMsg[g_PmStore.cMsg].dir2  = dir2;
    g_PmStore.aMsg[g_PmStore.cMsg].dtr   = dtr;
    g_PmStore.cMsg++;
    return TRUE;
}

/*!
 * @brief Register a user message descriptor (WinRegisterUserMsg rule).
 * @param [in] ulMsg  Message identifier, must be >= WM_USER.
 * @param [in] dt1    Data type of mp1, or F_PM_DT_NONE.
 * @param [in] dir1   Direction for mp1, or F_PM_DIR_NONE.
 * @param [in] dt2    Data type of mp2, or F_PM_DT_NONE.
 * @param [in] dir2   Direction for mp2, or F_PM_DIR_NONE.
 * @param [in] dtr    Data type of the result.
 * @return TRUE if registered, FALSE on rejection.
 * @retval TRUE   Descriptor appended.
 * @retval FALSE  ulMsg below WM_USER, or F_PmTypeRegMsg rejected it.
 */
static inline BOOL F_PmTypeRegUserMsg(ULONG ulMsg, LONG dt1, LONG dir1,
                                      LONG dt2, LONG dir2, LONG dtr)
{
    if (ulMsg < (ULONG)WM_USER) return FALSE;
    return F_PmTypeRegMsg(ulMsg, dt1, dir1, dt2, dir2, dtr);
}

/*!
 * @brief Register a data-type layout, built-in codes allowed.
 *
 * pTypes is copied into registry storage; the caller may release its own
 * buffer afterwards. count == 0 registers a leaf described by cbFixed
 * alone.
 *
 * @param [in] dt      Data type code, not 0 and not a DTYP_CTL_* code.
 * @param [in] cbFixed Fixed-part size in bytes, may be 0.
 * @param [in] count   Entries in pTypes, 0 for a leaf type.
 * @param [in] pTypes  Component type codes, NULL when count is 0.
 * @return TRUE if registered, FALSE on rejection.
 * @retval TRUE   Descriptor appended.
 * @retval FALSE  Duplicate code, bad layout, or storage exhausted.
 */
static inline BOOL F_PmTypeRegType(LONG dt, ULONG cbFixed, ULONG count,
                                   const LONG *pTypes)
{
    ULONG i;
    LONG *pDst;

    if (dt == F_PM_DT_NONE || F_PmIsCtl(dt)) return FALSE;
    if (count > F_PM_MAX_TYPEFIELDS) return FALSE;
    if (count == 0 && pTypes != NULL) return FALSE;
    if (count > 0 && pTypes == NULL) return FALSE;
    if (!F_PmTypeValidateLayout(pTypes, count)) return FALSE;

    for (i = 0; i < g_PmStore.cType; i++)
        if (g_PmStore.aType[i].dt == dt) return FALSE;
    if (g_PmStore.cType >= F_PM_MAX_TYPE) return FALSE;
    if (g_PmStore.cPool + count > (ULONG)F_PM_POOL_ENTRIES) return FALSE;

    pDst = NULL;
    if (count > 0) {
        pDst = &g_PmStore.aPool[g_PmStore.cPool];
        memcpy(pDst, pTypes, count * sizeof(LONG));
        g_PmStore.cPool += count;
    }

    g_PmStore.aType[g_PmStore.cType].dt      = dt;
    g_PmStore.aType[g_PmStore.cType].cbFixed = cbFixed;
    g_PmStore.aType[g_PmStore.cType].count   = count;
    g_PmStore.aType[g_PmStore.cType].pTypes  = pDst;
    g_PmStore.cType++;
    return TRUE;
}

/*!
 * @brief Register a user data type (WinRegisterUserDatatype rule).
 * @param [in] dt      Data type code, must be >= DTYP_USER.
 * @param [in] cbFixed Fixed-part size in bytes, may be 0.
 * @param [in] count   Entries in pTypes, must be >= 1.
 * @param [in] pTypes  Component type codes.
 * @return TRUE if registered, FALSE on rejection.
 * @retval TRUE   Descriptor appended.
 * @retval FALSE  dt below DTYP_USER, count is 0, or layout rejected.
 */
static inline BOOL F_PmTypeRegUserType(LONG dt, ULONG cbFixed, ULONG count,
                                       const LONG *pTypes)
{
    if (dt < DTYP_USER) return FALSE;
    if (count == 0) return FALSE;
    return F_PmTypeRegType(dt, cbFixed, count, pTypes);
}

/*!
 * @brief Look up a message descriptor.
 * @param [in] ulMsg  Message identifier.
 * @return Pointer to the descriptor, or NULL.
 * @retval NULL  Message not registered.
 */
static inline const FS_MSGDESC *F_PmTypeFindMsg(ULONG ulMsg)
{
    ULONG i;

    for (i = 0; i < g_PmStore.cMsg; i++)
        if (g_PmStore.aMsg[i].ulMsg == ulMsg) return &g_PmStore.aMsg[i];
    return NULL;
}

/*!
 * @brief Look up a data-type descriptor, resolving pointer forms.
 * @param [in] dt  Data type code, pointer or non-pointer form.
 * @return Pointer to the descriptor, or NULL.
 * @retval NULL  Type not registered. A NULL for DTYP_PWNDPARAMS means the
 *               layout is unknown and marshalling must be refused.
 */
static inline const FS_TYPEDESC *F_PmTypeFindType(LONG dt)
{
    ULONG i;
    LONG  base;

    base = F_PmTypeBase(dt);
    for (i = 0; i < g_PmStore.cType; i++)
        if (g_PmStore.aType[i].dt == base) return &g_PmStore.aType[i];
    return NULL;
}

/*!
 * @brief Number of registered message descriptors.
 * @return Entry count.
 */
static inline ULONG F_PmTypeMsgCount(void) { return g_PmStore.cMsg; }

/*!
 * @brief Number of registered data-type descriptors.
 * @return Entry count.
 */
static inline ULONG F_PmTypeTypeCount(void) { return g_PmStore.cType; }

/*!
 * @brief Seed the built-in message descriptors. Idempotent.
 *
 * Only messages whose parameter layout is established are seeded.
 * Pointer-bearing entries come first; the rest carry plain values.
 * The data-type table is left empty on purpose: layouts need the
 * structure definitions from pmwin.h, and an absent layout is a safe
 * refusal rather than a wrong copy.
 */
static inline void F_PmTypeInit(void)
{
    if (g_PmStore.bInit) return;
    g_PmStore.bInit = TRUE;

    /* Pointer-bearing: mp1 is a WNDPARAMS in the caller's memory. */
    F_PmTypeRegMsg(WM_SETWINDOWPARAMS,
                   DTYP_PWNDPARAMS, RUM_IN,
                   F_PM_DT_NONE, F_PM_DIR_NONE, DTYP_BOOL);
    F_PmTypeRegMsg(WM_QUERYWINDOWPARAMS,
                   DTYP_PWNDPARAMS, RUM_INOUT,
                   F_PM_DT_NONE, F_PM_DIR_NONE, DTYP_BOOL);

    /* Plain values: packed SHORTs, flag words, reserved zeros. */
    F_PmTypeRegMsg(WM_PAINT,            F_PM_DT_NONE, F_PM_DIR_NONE,
                   F_PM_DT_NONE, F_PM_DIR_NONE, DTYP_ULONG);
    F_PmTypeRegMsg(WM_CLOSE,            F_PM_DT_NONE, F_PM_DIR_NONE,
                   F_PM_DT_NONE, F_PM_DIR_NONE, DTYP_ULONG);
    F_PmTypeRegMsg(WM_QUIT,             F_PM_DT_NONE, F_PM_DIR_NONE,
                   F_PM_DT_NONE, F_PM_DIR_NONE, DTYP_ULONG);
    F_PmTypeRegMsg(WM_SIZE,             F_PM_DT_NONE, F_PM_DIR_NONE,
                   F_PM_DT_NONE, F_PM_DIR_NONE, DTYP_ULONG);
    F_PmTypeRegMsg(WM_SYSCOMMAND,       F_PM_DT_NONE, F_PM_DIR_NONE,
                   F_PM_DT_NONE, F_PM_DIR_NONE, DTYP_ULONG);
    F_PmTypeRegMsg(WM_SYSCOLORCHANGE,   F_PM_DT_NONE, F_PM_DIR_NONE,
                   F_PM_DT_NONE, F_PM_DIR_NONE, DTYP_ULONG);
    F_PmTypeRegMsg(WM_PRESPARAMCHANGED, F_PM_DT_NONE, F_PM_DIR_NONE,
                   F_PM_DT_NONE, F_PM_DIR_NONE, DTYP_ULONG);
    F_PmTypeRegMsg(WM_HITTEST,          F_PM_DT_NONE, F_PM_DIR_NONE,
                   F_PM_DT_NONE, F_PM_DIR_NONE, DTYP_ULONG);
    F_PmTypeRegMsg(WM_TRACKFRAME,       F_PM_DT_NONE, F_PM_DIR_NONE,
                   F_PM_DT_NONE, F_PM_DIR_NONE, DTYP_BOOL);
    F_PmTypeRegMsg(WM_MOUSEMOVE,        F_PM_DT_NONE, F_PM_DIR_NONE,
                   F_PM_DT_NONE, F_PM_DIR_NONE, DTYP_BOOL);
    F_PmTypeRegMsg(WM_BUTTON1DOWN,      F_PM_DT_NONE, F_PM_DIR_NONE,
                   F_PM_DT_NONE, F_PM_DIR_NONE, DTYP_BOOL);
    F_PmTypeRegMsg(WM_BUTTON1UP,        F_PM_DT_NONE, F_PM_DIR_NONE,
                   F_PM_DT_NONE, F_PM_DIR_NONE, DTYP_BOOL);
    F_PmTypeRegMsg(WM_BUTTON1DBLCLK,    F_PM_DT_NONE, F_PM_DIR_NONE,
                   F_PM_DT_NONE, F_PM_DIR_NONE, DTYP_BOOL);
    F_PmTypeRegMsg(TBM_SETHILITE,       F_PM_DT_NONE, F_PM_DIR_NONE,
                   F_PM_DT_NONE, F_PM_DIR_NONE, DTYP_BOOL);
    F_PmTypeRegMsg(TBM_QUERYHILITE,     F_PM_DT_NONE, F_PM_DIR_NONE,
                   F_PM_DT_NONE, F_PM_DIR_NONE, DTYP_BOOL);
    F_PmTypeRegMsg(EM_QUERYCHANGED,    F_PM_DT_NONE, F_PM_DIR_NONE,
                   F_PM_DT_NONE, F_PM_DIR_NONE, DTYP_BOOL);
    F_PmTypeRegMsg(EM_QUERYSEL,        F_PM_DT_NONE, F_PM_DIR_NONE,
                   F_PM_DT_NONE, F_PM_DIR_NONE, DTYP_ULONG);
    F_PmTypeRegMsg(EM_SETFIRSTCHAR,    F_PM_DT_NONE, F_PM_DIR_NONE,
                   F_PM_DT_NONE, F_PM_DIR_NONE, DTYP_BOOL);
    F_PmTypeRegMsg(EM_SETSEL,          F_PM_DT_NONE, F_PM_DIR_NONE,
                   F_PM_DT_NONE, F_PM_DIR_NONE, DTYP_BOOL);
    F_PmTypeRegMsg(EM_SETTEXTLIMIT,    F_PM_DT_NONE, F_PM_DIR_NONE,
                   F_PM_DT_NONE, F_PM_DIR_NONE, DTYP_BOOL);
    F_PmTypeRegMsg(EM_SETREADONLY,     F_PM_DT_NONE, F_PM_DIR_NONE,
                   F_PM_DT_NONE, F_PM_DIR_NONE, DTYP_BOOL);
    F_PmTypeRegMsg(EM_QUERYREADONLY,   F_PM_DT_NONE, F_PM_DIR_NONE,
                   F_PM_DT_NONE, F_PM_DIR_NONE, DTYP_BOOL);
    F_PmTypeRegMsg(EM_QUERYFIRSTCHAR,  F_PM_DT_NONE, F_PM_DIR_NONE,
                   F_PM_DT_NONE, F_PM_DIR_NONE, DTYP_USHORT);
    F_PmTypeRegMsg(EM_CLEAR,           F_PM_DT_NONE, F_PM_DIR_NONE,
                   F_PM_DT_NONE, F_PM_DIR_NONE, DTYP_BOOL);
    F_PmTypeRegMsg(EM_CUT,             F_PM_DT_NONE, F_PM_DIR_NONE,
                   F_PM_DT_NONE, F_PM_DIR_NONE, DTYP_BOOL);
    F_PmTypeRegMsg(WM_SETFOCUS,        F_PM_DT_NONE, F_PM_DIR_NONE,
                   F_PM_DT_NONE, F_PM_DIR_NONE, DTYP_ULONG);
    F_PmTypeRegMsg(WM_CHAR,            F_PM_DT_NONE, F_PM_DIR_NONE,
                   F_PM_DT_NONE, F_PM_DIR_NONE, DTYP_BOOL);
}

#ifdef __cplusplus
}
#endif

#endif /* F_PMTYPE_H */
