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

BOOL Fs_ClassList::Register(const char *pszClass, ULONG atom,
                            ULONG pfnWndProc, ULONG flStyle, ULONG cbWindowData)
{
    int i, iFree = -1;
    if (!pszClass || !pszClass[0]) return FALSE;
    if (strlen(pszClass) >= sizeof(m_aClasses[0].szName)) return FALSE;

    Lock();
    for (i = 0; i < F_MAX_CLASSES; i++) {
        if (m_aClasses[i].bUsed &&
            strcmp(m_aClasses[i].szName, pszClass) == 0) {
            Unlock();
            return FALSE;  /* already registered */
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
    m_aClasses[iFree].bUsed = TRUE;
    m_aClasses[iFree].atom  = atom;
    strncpy(m_aClasses[iFree].szName, pszClass,
            sizeof(m_aClasses[iFree].szName) - 1);
    m_aClasses[iFree].szName[sizeof(m_aClasses[iFree].szName) - 1] = '\0';
    m_aClasses[iFree].pfnWndProc   = pfnWndProc;
    m_aClasses[iFree].flStyle      = flStyle;
    m_aClasses[iFree].cbWindowData = cbWindowData;
    Unlock();

    F_DbgPrint(F_DBG_SEC_FS_SERVER, F_DBG_LVL_VERBOSE,
               "[CLASSLIST] Register class=%s atom=%lu style=0x%lx cb=%lu",
               pszClass, (unsigned long)atom,
               (unsigned long)flStyle, (unsigned long)cbWindowData);
    return TRUE;
}

Fs_ClassInfo *Fs_ClassList::FindByName(const char *pszClass)
{
    int i;
    if (!pszClass || !pszClass[0]) return NULL;
    Lock();
    for (i = 0; i < F_MAX_CLASSES; i++) {
        if (m_aClasses[i].bUsed &&
            strcmp(m_aClasses[i].szName, pszClass) == 0) {
            Unlock();
            return &m_aClasses[i];
        }
    }
    Unlock();
    return NULL;
}

Fs_ClassInfo *Fs_ClassList::FindByAtom(ULONG atom)
{
    int i;
    if (atom == 0) return NULL;
    Lock();
    for (i = 0; i < F_MAX_CLASSES; i++) {
        if (m_aClasses[i].bUsed && m_aClasses[i].atom == atom) {
            Unlock();
            return &m_aClasses[i];
        }
    }
    Unlock();
    return NULL;
}

BOOL Fs_ClassList::QueryInfo(const char *pszClass, ULONG *pflStyle,
                             ULONG *ppfnWndProc, ULONG *pcbWindowData)
{
    Fs_ClassInfo *pInfo = FindByName(pszClass);
    if (!pInfo) return FALSE;
    if (pflStyle)      *pflStyle      = pInfo->flStyle;
    if (ppfnWndProc)   *ppfnWndProc   = pInfo->pfnWndProc;
    if (pcbWindowData) *pcbWindowData = pInfo->cbWindowData;
    return TRUE;
}
