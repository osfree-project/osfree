/*!
 * @file F_pmmarshal.h
 * @brief Generic table-driven marshalling engine for PM message parameters.
 */
#ifndef F_PMMARSHAL_H
#define F_PMMARSHAL_H

#include "F_pmtype.h"
#include <string.h>

#ifdef __cplusplus
extern "C" {
#endif

#define F_PM_MAX_MARSHAL 4096

/*!
 * @brief Pack a pointer parameter into a flat wire blob.
 */
static inline ULONG F_PmPackParam(LONG dt, const void *pSrc, PBYTE pOut, ULONG cbOut)
{
    if (!F_PmTypeIsPointer(dt) || !pSrc || !pOut) return 0;
    const FS_TYPEDESC *pDesc = F_PmTypeFindType(dt);
    if (!pDesc || !pDesc->pTypes || pDesc->cbFixed > cbOut) return 0;

    memcpy(pOut, pSrc, pDesc->cbFixed);
    ULONG blobOff = pDesc->cbFixed;
    ULONG fieldOff[64];
    ULONG structOff = 0;
    ULONG i = 0;

    /* Pass 1: compute byte offsets of each field in the struct */
    while (i < pDesc->count) {
        LONG code = pDesc->pTypes[i];
        fieldOff[i] = structOff;
        if (code == DTYP_CTL_PARRAY) { structOff += sizeof(void*); i += 3; }
        else if (code == DTYP_CTL_ARRAY) { 
            LONG elemDt = pDesc->pTypes[i+1];
            LONG countIdx = pDesc->pTypes[i+2];
            ULONG count = (countIdx < 0) ? (ULONG)(-countIdx) : *(ULONG*)((PBYTE)pSrc + fieldOff[countIdx]);
            structOff += count * F_PmTypeSize(elemDt);
            i += 3;
        }
        else if (code == DTYP_CTL_OFFSET || code == DTYP_CTL_LENGTH) { structOff += sizeof(ULONG); i += 4; }
        else { structOff += F_PmTypeSize(code); i++; }
    }

    /* Pass 2: serialize PARRAY data into the blob tail */
    i = 0;
    while (i < pDesc->count) {
        LONG code = pDesc->pTypes[i];
        if (code == DTYP_CTL_PARRAY) {
            LONG elemDt = pDesc->pTypes[i + 1];
            LONG lenIdx = pDesc->pTypes[i + 2];
            void *pPtr = *(void **)((PBYTE)pSrc + fieldOff[i]);
            if (!pPtr) {
                memset(pOut + fieldOff[i], 0, sizeof(void*));
            } else {
                ULONG dataLen = 0;
                ULONG elemSize = F_PmTypeSize(elemDt);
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
                } else if (lenIdx < 0) {
                    dataLen = (ULONG)(-lenIdx);
                }
                if (elemSize > 0) dataLen *= elemSize;

                if (blobOff + dataLen > cbOut) return 0;
                *(ULONG *)(pOut + fieldOff[i]) = blobOff;
                memcpy(pOut + blobOff, pPtr, dataLen);
                blobOff += dataLen;
            }
            i += 3;
        } else if (code == DTYP_CTL_ARRAY) { i += 3; }
        else if (code == DTYP_CTL_OFFSET || code == DTYP_CTL_LENGTH) { i += 4; }
        else { i++; }
    }
    return blobOff;
}

/*!
 * @brief Unpack a wire blob into a local structure (server side).
 */
static inline BOOL F_PmUnpackParam(LONG dt, PBYTE pBlob, ULONG cbBlob, void *pDst)
{
    if (!F_PmTypeIsPointer(dt) || !pBlob || !pDst) return FALSE;
    const FS_TYPEDESC *pDesc = F_PmTypeFindType(dt);
    if (!pDesc || !pDesc->pTypes || cbBlob < pDesc->cbFixed) return FALSE;

    memcpy(pDst, pBlob, pDesc->cbFixed);
    ULONG fieldOff[64];
    ULONG structOff = 0;
    ULONG i = 0;

    while (i < pDesc->count) {
        LONG code = pDesc->pTypes[i];
        fieldOff[i] = structOff;
        if (code == DTYP_CTL_PARRAY) { structOff += sizeof(void*); i += 3; }
        else if (code == DTYP_CTL_ARRAY) { 
            LONG elemDt = pDesc->pTypes[i+1];
            LONG countIdx = pDesc->pTypes[i+2];
            ULONG count = (countIdx < 0) ? (ULONG)(-countIdx) : *(ULONG*)((PBYTE)pDst + fieldOff[countIdx]);
            structOff += count * F_PmTypeSize(elemDt);
            i += 3;
        }
        else if (code == DTYP_CTL_OFFSET || code == DTYP_CTL_LENGTH) { structOff += sizeof(ULONG); i += 4; }
        else { structOff += F_PmTypeSize(code); i++; }
    }

    i = 0;
    while (i < pDesc->count) {
        LONG code = pDesc->pTypes[i];
        if (code == DTYP_CTL_PARRAY) {
            ULONG dataOff = *(ULONG *)((PBYTE)pDst + fieldOff[i]);
            if (dataOff == 0) {
                *(void **)((PBYTE)pDst + fieldOff[i]) = NULL;
            } else {
                if (dataOff >= cbBlob) return FALSE;
                *(void **)((PBYTE)pDst + fieldOff[i]) = (void *)(pBlob + dataOff);
            }
            i += 3;
        } else if (code == DTYP_CTL_ARRAY) { i += 3; }
        else if (code == DTYP_CTL_OFFSET || code == DTYP_CTL_LENGTH) { i += 4; }
        else { i++; }
    }
    return TRUE;
}

/*!
 * @brief Copy a replied blob back into the client's original structure.
 */
static inline BOOL F_PmUnpackReplyParam(LONG dt, const PBYTE pReply, ULONG cbReply, void *pDst)
{
    if (!F_PmTypeIsPointer(dt) || !pReply || !pDst) return FALSE;
    const FS_TYPEDESC *pDesc = F_PmTypeFindType(dt);
    if (!pDesc || !pDesc->pTypes || cbReply < pDesc->cbFixed) return FALSE;

    ULONG fieldOff[64];
    ULONG structOff = 0;
    ULONG i = 0;
    
    while (i < pDesc->count) {
        LONG code = pDesc->pTypes[i];
        fieldOff[i] = structOff;
        if (code == DTYP_CTL_PARRAY) { structOff += sizeof(void*); i += 3; }
        else if (code == DTYP_CTL_ARRAY) { 
            LONG elemDt = pDesc->pTypes[i+1];
            LONG countIdx = pDesc->pTypes[i+2];
            ULONG count = (countIdx < 0) ? (ULONG)(-countIdx) : *(ULONG*)((PBYTE)pDst + fieldOff[countIdx]);
            structOff += count * F_PmTypeSize(elemDt);
            i += 3;
        }
        else if (code == DTYP_CTL_OFFSET || code == DTYP_CTL_LENGTH) { structOff += sizeof(ULONG); i += 4; }
        else { structOff += F_PmTypeSize(code); i++; }
    }

    /* Copy scalar fields back (server may have updated them). */
    i = 0;
    while (i < pDesc->count) {
        LONG code = pDesc->pTypes[i];
        if (code == DTYP_CTL_PARRAY) { i += 3; }
        else if (code == DTYP_CTL_ARRAY) { i += 3; }
        else if (code == DTYP_CTL_OFFSET || code == DTYP_CTL_LENGTH) { i += 4; }
        else {
            ULONG fldSize = F_PmTypeSize(code);
            memcpy((PBYTE)pDst + fieldOff[i], pReply + fieldOff[i], fldSize);
            i++;
        }
    }

    /* Copy variable data back into client buffers. */
    i = 0;
    while (i < pDesc->count) {
        LONG code = pDesc->pTypes[i];
        if (code == DTYP_CTL_PARRAY) {
            LONG elemDt = pDesc->pTypes[i + 1];
            LONG lenIdx = pDesc->pTypes[i + 2];
            ULONG dataOff = *(ULONG *)(pReply + fieldOff[i]);
            void *pClient = *(void **)((PBYTE)pDst + fieldOff[i]);

            if (dataOff > 0 && dataOff < cbReply && pClient) {
                ULONG dataLen = 0;
                ULONG elemSize = F_PmTypeSize(elemDt);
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
                    dataLen = count * elemSize;
                    *(ULONG *)((PBYTE)pDst + countOff) = count;
                } else if (lenIdx < 0) {
                    dataLen = (ULONG)(-lenIdx) * elemSize;
                }
                if (dataOff + dataLen <= cbReply)
                    memcpy(pClient, pReply + dataOff, dataLen);
            }
            i += 3;
        } else if (code == DTYP_CTL_ARRAY) { i += 3; }
        else if (code == DTYP_CTL_OFFSET || code == DTYP_CTL_LENGTH) { i += 4; }
        else { i++; }
    }
    return TRUE;
}

#ifdef __cplusplus
}
#endif
#endif /* F_PMMARSHAL_H */
