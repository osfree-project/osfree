/*!
 * @file Fs_class.cpp
 * @brief Fs_ClassList implementation.
 */
#include "pmserver.hpp"
#include <string.h>

Fs_ClassList::Fs_ClassList()
{
    memset(m_aClasses, 0, sizeof(m_aClasses));
    m_hmtx = NULL;
    if (DosCreateMutexSem(NULL, &m_hmtx, 0, FALSE) != 0) {
        F_DbgPrint(F_DBG_SEC_FS_SERVER, F_DBG_LVL_ERROR,
                   "[CLASSLIST] ERROR: DosCreateMutexSem failed");
        m_hmtx = NULL;
    }
}

Fs_ClassList::~Fs_ClassList()
{
    if (m_hmtx) {
        DosCloseMutexSem(m_hmtx);
        m_hmtx = NULL;
    }
}

void Fs_ClassList::Lock()
{
    if (m_hmtx) DosRequestMutexSem(m_hmtx, SEM_INDEFINITE_WAIT);
}

void Fs_ClassList::Unlock()
{
    if (m_hmtx) DosReleaseMutexSem(m_hmtx);
}

BOOL Fs_ClassList::Register(ULONG idClient, ATOM atom,
                            ULONG pfnWndProc, ULONG flStyle, ULONG cbWindowData,
                            BOOL *pbUpdated)
{
    int i, iFree = -1;
    BOOL bPublic = ((flStyle & CS_PUBLIC) != 0 || idClient == 0) ? TRUE : FALSE;
    ULONG ownerId = bPublic ? 0 : idClient;

    if (pbUpdated) *pbUpdated = FALSE;
    if (atom == 0) return FALSE;

    Lock();
    for (i = 0; i < F_MAX_CLASSES; i++) {
        if (m_aClasses[i].bUsed && m_aClasses[i].atom == atom) {
            /* Public class cannot be redefined (neither publicly nor privately). */
            if (m_aClasses[i].idClient == 0) {
                Unlock();
                return FALSE;
            }
            /* Private class in the same process: replace parameters and return TRUE. */
            if (!bPublic && m_aClasses[i].idClient == ownerId) {
                m_aClasses[i].pfnWndProc   = pfnWndProc;
                m_aClasses[i].flStyle      = flStyle;
                m_aClasses[i].cbWindowData = cbWindowData;
                if (pbUpdated) *pbUpdated = TRUE;
                Unlock();
                F_DbgPrint(F_DBG_SEC_FS_SERVER, F_DBG_LVL_VERBOSE,
                           "[CLASSLIST] Update private atom=0x%04X idClient=%lu style=0x%lx cb=%lu",
                           (unsigned)atom, (unsigned long)ownerId,
                           (unsigned long)flStyle, (unsigned long)cbWindowData);
                return TRUE;
            }
            /* Public registration cannot shadow an existing private class. */
            if (bPublic) {
                Unlock();
                return FALSE;
            }
        }
        if (!m_aClasses[i].bUsed && iFree < 0)
            iFree = i;
    }
    if (iFree < 0) {
        Unlock();
        F_DbgPrint(F_DBG_SEC_FS_SERVER, F_DBG_LVL_ERROR,
                   "[CLASSLIST] table full (%d classes)", F_MAX_CLASSES);
        return FALSE;
    }
    m_aClasses[iFree].bUsed        = TRUE;
    m_aClasses[iFree].atom         = atom;
    m_aClasses[iFree].idClient     = ownerId;
    m_aClasses[iFree].pfnWndProc   = pfnWndProc;
    m_aClasses[iFree].flStyle      = flStyle;
    m_aClasses[iFree].cbWindowData = cbWindowData;
    Unlock();

    F_DbgPrint(F_DBG_SEC_FS_SERVER, F_DBG_LVL_VERBOSE,
               "[CLASSLIST] Register atom=0x%04X idClient=%lu style=0x%lx cb=%lu",
               (unsigned)atom, (unsigned long)ownerId,
               (unsigned long)flStyle, (unsigned long)cbWindowData);
    return TRUE;
}

Fs_ClassInfo *Fs_ClassList::Find(ULONG idClient, ATOM atom)
{
    int i;
    Fs_ClassInfo *pPublic = NULL;
    if (atom == 0) return NULL;
    Lock();
    for (i = 0; i < F_MAX_CLASSES; i++) {
        if (!m_aClasses[i].bUsed || m_aClasses[i].atom != atom)
            continue;
        if (idClient != 0 && m_aClasses[i].idClient == idClient) {
            Unlock();
            return &m_aClasses[i];
        }
        if (m_aClasses[i].idClient == 0)
            pPublic = &m_aClasses[i];
   }
    Unlock();
    return pPublic;
}

void Fs_ClassList::DestroyByClient(ULONG idClient, F_ATOMTABLE *pSysAtoms)
{
    int i;
    if (idClient == 0) return;
    Lock();
    for (i = 0; i < F_MAX_CLASSES; i++) {
        if (m_aClasses[i].bUsed && m_aClasses[i].idClient == idClient) {
            ATOM atom = m_aClasses[i].atom;
            memset(&m_aClasses[i], 0, sizeof(Fs_ClassInfo));
            if (pSysAtoms && F_AtomIsString(atom))
                F_AtomTableDelete(pSysAtoms, atom);
        }
    }
    Unlock();
}

