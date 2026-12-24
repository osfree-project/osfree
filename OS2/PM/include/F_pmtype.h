/*!
 * @file F_pmtype.h
 * @brief PM message-parameter type descriptors and their registry.
 */
#ifndef F_PMTYPE_H
#define F_PMTYPE_H

#include <string.h>

#ifdef __cplusplus
extern "C" {
#endif

#define F_PM_MAX_MSG        128
#define F_PM_MAX_TYPE       64
#define F_PM_MAX_TYPEFIELDS 64
#define F_PM_POOL_ENTRIES   (F_PM_MAX_TYPE * F_PM_MAX_TYPEFIELDS)
#define F_PM_MAX_MARSHAL    4096
#define F_PM_NO_LEN         0xFFFFFFFFUL

typedef struct _FS_MSGDESC {
    ULONG ulMsg;
    LONG  dt1, dir1;
    LONG  dt2, dir2;
    LONG  dtr;
} FS_MSGDESC;

typedef struct _FS_TYPEDESC {
    LONG        dt;
    ULONG       cbFixed;
    ULONG       count;
    const LONG *pTypes;
} FS_TYPEDESC;

typedef struct _FS_PMSTORE {
    FS_MSGDESC  aMsg[F_PM_MAX_MSG];
    ULONG       cMsg;
    FS_TYPEDESC aType[F_PM_MAX_TYPE];
    ULONG       cType;
    LONG        aPool[F_PM_POOL_ENTRIES];
    ULONG       cPool;
    BOOL        bInit;
} FS_PMSTORE;

extern FS_PMSTORE g_PmStore;

static inline BOOL F_PmIsCtl(LONG dt)
{
    return (dt == DTYP_CTL_ARRAY  || dt == DTYP_CTL_PARRAY ||
            dt == DTYP_CTL_OFFSET || dt == DTYP_CTL_LENGTH) ? TRUE : FALSE;
}

static inline ULONG F_PmCtlLen(LONG dt)
{
    if (dt == DTYP_CTL_ARRAY || dt == DTYP_CTL_PARRAY) return 3;
    if (dt == DTYP_CTL_OFFSET || dt == DTYP_CTL_LENGTH) return 4;
    return 0;
}

static inline BOOL F_PmTypeIsPointer(LONG dt)
{
    return (dt < 0 && dt != DTYP_CTL_PARRAY) ? TRUE : FALSE;
}

static inline LONG F_PmTypeBase(LONG dt)
{
    return F_PmTypeIsPointer(dt) ? -dt : dt;
}

static inline BOOL F_PmDirOk(LONG dir)
{
    return (dir == RUM_IN || dir == RUM_OUT || dir == RUM_INOUT) ? TRUE : FALSE;
}

static inline ULONG F_PmTypeSize(LONG dt);

static inline const FS_TYPEDESC *F_PmTypeFindType(LONG dt)
{
    ULONG i;
    LONG  base = F_PmTypeBase(dt);
    for (i = 0; i < g_PmStore.cType; i++)
        if (g_PmStore.aType[i].dt == base) return &g_PmStore.aType[i];
    return NULL;
}

static inline ULONG F_PmTypeSize(LONG dt)
{
    const FS_TYPEDESC *pDesc;
    if (F_PmTypeIsPointer(dt))
        return sizeof(PVOID);
    pDesc = F_PmTypeFindType(dt);
    return pDesc ? pDesc->cbFixed : 0;
}

static inline BOOL F_PmTypeValidateLayout(const LONG *pTypes, ULONG count)
{
    ULONG i, len;
    LONG  idx, idx2;

    if (count == 0) return TRUE;
    if (!pTypes || count > F_PM_MAX_TYPEFIELDS) return FALSE;

    i = 0;
    while (i < count) {
        if (!F_PmIsCtl(pTypes[i])) {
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

static inline BOOL F_PmTypeRegMsg(ULONG ulMsg, LONG dt1, LONG dir1,
                                  LONG dt2, LONG dir2, LONG dtr)
{
    ULONG i;

    if (ulMsg == 0) return FALSE;
    if (!F_PmDirOk(dir1) || !F_PmDirOk(dir2)) return FALSE;
    if (F_PmIsCtl(dt1) || F_PmIsCtl(dt2) || F_PmIsCtl(dtr)) return FALSE;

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

static inline BOOL F_PmTypeRegUserMsg(ULONG ulMsg, LONG dt1, LONG dir1,
                                      LONG dt2, LONG dir2, LONG dtr)
{
    if (ulMsg < (ULONG)WM_USER) return FALSE;
    return F_PmTypeRegMsg(ulMsg, dt1, dir1, dt2, dir2, dtr);
}

static inline BOOL F_PmTypeRegType(LONG dt, ULONG cbFixed, ULONG count,
                                   const LONG *pTypes)
{
    ULONG i;
    LONG *pDst;

    if (F_PmIsCtl(dt)) return FALSE;
    if (count > F_PM_MAX_TYPEFIELDS) return FALSE;
    if (count == 0 && pTypes != NULL) return FALSE;
    if (count > 0 && pTypes == NULL) return FALSE;
    if (count > 0 && !F_PmTypeValidateLayout(pTypes, count)) return FALSE;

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

static inline BOOL F_PmTypeRegUserType(LONG dt, ULONG cbFixed, ULONG count,
                                       const LONG *pTypes)
{
    if (dt < DTYP_USER) return FALSE;
    if (count == 0) return FALSE;
    return F_PmTypeRegType(dt, cbFixed, count, pTypes);
}

static inline const FS_MSGDESC *F_PmTypeFindMsg(ULONG ulMsg)
{
    ULONG i;
    for (i = 0; i < g_PmStore.cMsg; i++)
        if (g_PmStore.aMsg[i].ulMsg == ulMsg) return &g_PmStore.aMsg[i];
    return NULL;
}

static inline ULONG F_PmTypeMsgCount(void) { return g_PmStore.cMsg; }
static inline ULONG F_PmTypeTypeCount(void) { return g_PmStore.cType; }

/* Marshalling functions (same as before) */
static inline ULONG F_PmPackParam(LONG dt, const void *pSrc,
                                  PBYTE pOut, ULONG cbOut)
{
    const FS_TYPEDESC *pDesc;
    ULONG off, i, fieldIdx;
    ULONG fieldOff;

    if (!F_PmTypeIsPointer(dt) || !pSrc || !pOut)
        return 0;

    /* Special case: null-terminated string (DTYP_PSTRL). */
    if (F_PmTypeBase(dt) == DTYP_STRL) {
        const char *psz = (const char *)pSrc;
        ULONG len = psz ? (ULONG)strlen(psz) + 1 : 0;
        if (len == 0 || len > cbOut) return 0;
        memcpy(pOut, psz, len);
        return len;
    }

    pDesc = F_PmTypeFindType(dt);
    if (!pDesc || pDesc->cbFixed > cbOut)
        return 0;

    memcpy(pOut, pSrc, pDesc->cbFixed);
    off = pDesc->cbFixed;
    fieldOff = 0;
    fieldIdx = 0;

    for (i = 0; i < pDesc->count; ) {
        LONG code = pDesc->pTypes[i];
        ULONG fldSize;

        if (code == DTYP_CTL_PARRAY) {
            LONG elemDt = pDesc->pTypes[i + 1];
            LONG lenIdx = pDesc->pTypes[i + 2];
            void *pPtr = *(void **)((PBYTE)pSrc + fieldOff);
            ULONG dataLen = 0;
            ULONG elemSize;

            if (!pPtr) {
                memset(pOut + fieldOff, 0, sizeof(void*));
            } else {
                if (lenIdx >= 0 && (ULONG)lenIdx < pDesc->count) {
                    ULONG countOff = 0, j;
                    for (j = 0; j < (ULONG)lenIdx; j++) {
                        LONG c = pDesc->pTypes[j];
                        if (c == DTYP_CTL_PARRAY || c == DTYP_CTL_ARRAY ||
                            c == DTYP_CTL_OFFSET || c == DTYP_CTL_LENGTH)
                            j += F_PmCtlLen(c) - 1;
                        else
                            countOff += F_PmTypeSize(c);
                    }
                    dataLen = *(ULONG *)((PBYTE)pSrc + countOff);
                }
                elemSize = F_PmTypeSize(elemDt);
                if (elemSize > 0)
                    dataLen *= elemSize;

                if (off + dataLen > cbOut)
                    return 0;

                *(ULONG *)(pOut + fieldOff) = off;
                memcpy(pOut + off, pPtr, dataLen);
                off += dataLen;
            }
            fieldOff += sizeof(void*);
            i += 3;
        } else if (F_PmIsCtl(code)) {
            i += F_PmCtlLen(code);
        } else {
            fldSize = F_PmTypeSize(code);
            fieldOff += fldSize;
            i++;
        }
        fieldIdx++;
    }
    return off;
}

static inline BOOL F_PmUnpackParam(LONG dt, PBYTE pBlob, ULONG cbBlob,
                                   void *pDst)
{
    const FS_TYPEDESC *pDesc;
    ULONG i, fieldOff;

    if (!F_PmTypeIsPointer(dt) || !pBlob || !pDst)
        return FALSE;

    /* Special case: null-terminated string (DTYP_PSTRL). */
    if (F_PmTypeBase(dt) == DTYP_STRL) {
        if (cbBlob > 0) memcpy(pDst, pBlob, cbBlob);
        return TRUE;
    }

    pDesc = F_PmTypeFindType(dt);
    if (!pDesc || cbBlob < pDesc->cbFixed)
        return FALSE;

    memcpy(pDst, pBlob, pDesc->cbFixed);
    fieldOff = 0;

    for (i = 0; i < pDesc->count; ) {
        LONG code = pDesc->pTypes[i];

        if (code == DTYP_CTL_PARRAY) {
            ULONG dataOff = *(ULONG *)(pBlob + fieldOff);
            if (dataOff == 0) {
                *(void **)((PBYTE)pDst + fieldOff) = NULL;
            } else {
                if (dataOff >= cbBlob)
                    return FALSE;
                *(void **)((PBYTE)pDst + fieldOff) = (void *)(pBlob + dataOff);
            }
            fieldOff += sizeof(void*);
            i += 3;
        } else if (F_PmIsCtl(code)) {
            i += F_PmCtlLen(code);
        } else {
            fieldOff += F_PmTypeSize(code);
            i++;
        }
    }
    return TRUE;
}

static inline BOOL F_PmUnpackReplyParam(LONG dt, const PBYTE pReply,
                                        ULONG cbReply, void *pDst)
{
    const FS_TYPEDESC *pDesc;
    ULONG i, fieldOff;

    if (!F_PmTypeIsPointer(dt) || !pReply || !pDst)
        return FALSE;

    /* Special case: null-terminated string (DTYP_PSTRL). */
    if (F_PmTypeBase(dt) == DTYP_STRL) {
        if (cbReply > 0 && pDst) memcpy(pDst, pReply, cbReply);
        return TRUE;
    }

    pDesc = F_PmTypeFindType(dt);
    if (!pDesc || cbReply < pDesc->cbFixed)
        return FALSE;

    fieldOff = 0;
    for (i = 0; i < pDesc->count; ) {
        LONG code = pDesc->pTypes[i];

        if (code == DTYP_CTL_PARRAY) {
            LONG elemDt = pDesc->pTypes[i + 1];
            LONG lenIdx = pDesc->pTypes[i + 2];
            ULONG dataOff = *(ULONG *)(pReply + fieldOff);
            void *pClient = *(void **)((PBYTE)pDst + fieldOff);

            if (dataOff > 0 && dataOff < cbReply && pClient) {
                ULONG dataLen = 0;
                if (lenIdx >= 0 && (ULONG)lenIdx < pDesc->count) {
                    ULONG countOff = 0, j;
                    for (j = 0; j < (ULONG)lenIdx; j++) {
                        LONG c = pDesc->pTypes[j];
                        if (c == DTYP_CTL_PARRAY || c == DTYP_CTL_ARRAY ||
                            c == DTYP_CTL_OFFSET || c == DTYP_CTL_LENGTH)
                            j += F_PmCtlLen(c) - 1;
                        else
                            countOff += F_PmTypeSize(c);
                    }
                    ULONG count = *(ULONG *)(pReply + countOff);
                    ULONG elemSize = F_PmTypeSize(elemDt);
                    dataLen = count * elemSize;
                    *(ULONG *)((PBYTE)pDst + countOff) = count;
                }
                if (dataOff + dataLen <= cbReply)
                    memcpy(pClient, pReply + dataOff, dataLen);
            }
            fieldOff += sizeof(void*);
            i += 3;
        } else if (F_PmIsCtl(code)) {
            i += F_PmCtlLen(code);
        } else {
            ULONG fldSize = F_PmTypeSize(code);
            memcpy((PBYTE)pDst + fieldOff, pReply + fieldOff, fldSize);
            fieldOff += fldSize;
            i++;
        }
    }
    return TRUE;
}

static inline void F_PmTypeInit(void)
{
    if (g_PmStore.bInit) return;
    g_PmStore.bInit = TRUE;

    /* Base types */
    F_PmTypeRegType(DTYP_BOOL,    sizeof(BOOL),    0, NULL);
    F_PmTypeRegType(DTYP_CHAR,    sizeof(CHAR),    0, NULL);
    F_PmTypeRegType(DTYP_BYTE,    sizeof(BYTE),    0, NULL);
    F_PmTypeRegType(DTYP_SHORT,   sizeof(SHORT),   0, NULL);
    F_PmTypeRegType(DTYP_USHORT,  sizeof(USHORT),  0, NULL);
    F_PmTypeRegType(DTYP_LONG,    sizeof(LONG),    0, NULL);
    F_PmTypeRegType(DTYP_ULONG,   sizeof(ULONG),   0, NULL);
    F_PmTypeRegType(DTYP_HWND,    sizeof(HWND),    0, NULL);
    F_PmTypeRegType(DTYP_HDC,     sizeof(HDC),     0, NULL);
    F_PmTypeRegType(DTYP_HPS,     sizeof(HPS),     0, NULL);
    F_PmTypeRegType(DTYP_HMQ,     sizeof(HMQ),     0, NULL);
    F_PmTypeRegType(DTYP_HAB,     sizeof(HAB),     0, NULL);
    F_PmTypeRegType(DTYP_POINTL,  sizeof(POINTL),  0, NULL);
    F_PmTypeRegType(DTYP_RECTL,   sizeof(RECTL),   0, NULL);
    F_PmTypeRegType(DTYP_QMSG,    sizeof(QMSG),    0, NULL);

    /* String types */
    F_PmTypeRegType(DTYP_STR8,  8,  0, NULL);
    F_PmTypeRegType(DTYP_STR16, 16, 0, NULL);
    F_PmTypeRegType(DTYP_STR32, 32, 0, NULL);
    F_PmTypeRegType(DTYP_STR64, 64, 0, NULL);
    F_PmTypeRegType(DTYP_STRL,  0,  0, NULL);

    /* WNDPARAMS layout */
    {
        static const LONG s_wpTypes[] = {
            DTYP_ULONG,
            DTYP_ULONG,
            DTYP_CTL_PARRAY, DTYP_CHAR, 1,
            DTYP_ULONG,
            DTYP_CTL_PARRAY, DTYP_BYTE, 3,
            DTYP_ULONG,
            DTYP_CTL_PARRAY, DTYP_BYTE, 5
        };
        F_PmTypeRegType(DTYP_WNDPARAMS, sizeof(WNDPARAMS), 11, s_wpTypes);
    }

    /* Message descriptors - all parameters have explicit types and directions */
    F_PmTypeRegMsg(WM_SETWINDOWPARAMS,
                   DTYP_PWNDPARAMS, RUM_IN,
                   DTYP_ULONG, RUM_IN,
                   DTYP_BOOL);
    F_PmTypeRegMsg(WM_QUERYWINDOWPARAMS,
                   DTYP_PWNDPARAMS, RUM_INOUT,
                   DTYP_ULONG, RUM_IN,
                   DTYP_BOOL);
    F_PmTypeRegMsg(WM_PAINT,
                   DTYP_HPS, RUM_IN,
                   DTYP_ULONG, RUM_IN,
                   DTYP_ULONG);
    F_PmTypeRegMsg(WM_CLOSE,
                   DTYP_ULONG, RUM_IN,
                   DTYP_ULONG, RUM_IN,
                   DTYP_ULONG);
    F_PmTypeRegMsg(WM_QUIT,
                   DTYP_ULONG, RUM_IN,
                   DTYP_ULONG, RUM_IN,
                   DTYP_ULONG);
    F_PmTypeRegMsg(WM_SIZE,
                   DTYP_USHORT, RUM_IN,
                   DTYP_ULONG, RUM_IN,
                   DTYP_ULONG);
    F_PmTypeRegMsg(WM_SYSCOMMAND,
                   DTYP_USHORT, RUM_IN,
                   DTYP_ULONG, RUM_IN,
                   DTYP_ULONG);
    F_PmTypeRegMsg(WM_SYSCOLORCHANGE,
                   DTYP_ULONG, RUM_IN,
                   DTYP_ULONG, RUM_IN,
                   DTYP_ULONG);
    F_PmTypeRegMsg(WM_PRESPARAMCHANGED,
                   DTYP_ULONG, RUM_IN,
                   DTYP_ULONG, RUM_IN,
                   DTYP_ULONG);
    F_PmTypeRegMsg(WM_HITTEST,
                   DTYP_LONG, RUM_IN,
                   DTYP_LONG, RUM_IN,
                   DTYP_USHORT);
    F_PmTypeRegMsg(WM_TRACKFRAME,
                   DTYP_ULONG, RUM_IN,
                   DTYP_ULONG, RUM_IN,
                   DTYP_BOOL);
    F_PmTypeRegMsg(WM_MOUSEMOVE,
                   DTYP_USHORT, RUM_IN,
                   DTYP_LONG, RUM_IN,
                   DTYP_ULONG);
    F_PmTypeRegMsg(WM_BUTTON1DOWN,
                   DTYP_USHORT, RUM_IN,
                   DTYP_LONG, RUM_IN,
                   DTYP_ULONG);
    F_PmTypeRegMsg(WM_BUTTON1UP,
                   DTYP_USHORT, RUM_IN,
                   DTYP_LONG, RUM_IN,
                   DTYP_ULONG);
    F_PmTypeRegMsg(WM_BUTTON1DBLCLK,
                   DTYP_USHORT, RUM_IN,
                   DTYP_LONG, RUM_IN,
                   DTYP_ULONG);
    F_PmTypeRegMsg(TBM_SETHILITE,
                   DTYP_USHORT, RUM_IN,
                   DTYP_ULONG, RUM_IN,
                   DTYP_BOOL);
    F_PmTypeRegMsg(TBM_QUERYHILITE,
                   DTYP_USHORT, RUM_IN,
                   DTYP_ULONG, RUM_IN,
                   DTYP_BOOL);
/* ---------- Menu messages (MM_*) ---------- */

/* Menu messages */
F_PmTypeRegMsg(MM_INSERTITEM,
               DTYP_PSTR16, RUM_IN,      /* mp1 = PMENUITEM (16 bytes) */
               DTYP_PSTRL,  RUM_IN,      /* mp2 = PSZ (text) */
               DTYP_SHORT);

/* MM_DELETEITEM: mp1 = packed(id, bInclude), no pointers */
F_PmTypeRegMsg(MM_DELETEITEM,
               DTYP_ULONG, RUM_IN,
               DTYP_ULONG, RUM_IN,
               DTYP_SHORT);

/* MM_QUERYITEMCOUNT: both params unused */
F_PmTypeRegMsg(MM_QUERYITEMCOUNT,
               DTYP_ULONG, RUM_IN,
               DTYP_ULONG, RUM_IN,
               DTYP_SHORT);

/* MM_ITEMIDFROMPOSITION: mp1 = SHORT pos */
F_PmTypeRegMsg(MM_ITEMIDFROMPOSITION,
               DTYP_ULONG, RUM_IN,
               DTYP_ULONG, RUM_IN,
               DTYP_SHORT);

/* MM_QUERYITEMTEXT: mp1 = packed(id, cbMax), mp2 = PSZ buffer (INOUT) */
F_PmTypeRegMsg(MM_QUERYITEMTEXT,
               DTYP_ULONG, RUM_IN,
               DTYP_PSTRL, RUM_INOUT,
               DTYP_SHORT);

/* MM_SETITEMATTR: mp1 = packed(id, bInclude), mp2 = packed(mask, flags) */
F_PmTypeRegMsg(MM_SETITEMATTR,
               DTYP_ULONG, RUM_IN,
               DTYP_ULONG, RUM_IN,
               DTYP_BOOL);

/* MM_QUERYITEMATTR: mp1 = packed(id, bInclude), mp2 = SHORT mask */
F_PmTypeRegMsg(MM_QUERYITEMATTR,
               DTYP_ULONG, RUM_IN,
               DTYP_ULONG, RUM_IN,
               DTYP_USHORT);

/* MM_SELECTITEM: mp1 = packed(id, bPost), mp2 = SHORT bInclude */
F_PmTypeRegMsg(MM_SELECTITEM,
               DTYP_ULONG, RUM_IN,
               DTYP_ULONG, RUM_IN,
               DTYP_BOOL);
}

#ifdef __cplusplus
}
#endif

#endif /* F_PMTYPE_H */
