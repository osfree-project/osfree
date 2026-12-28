#include "pmwinx.h"
#include <stdio.h>
#include <ctype.h>

/* Константы Win32 для файлов, памяти и синхронизации */
#define INVALID_HANDLE_VALUE    ((HANDLE32)-1)
#define GENERIC_READ            0x80000000UL
#define GENERIC_WRITE           0x40000000UL
#define CREATE_NEW              1
#define CREATE_ALWAYS           2
#define OPEN_EXISTING           3
#define OPEN_ALWAYS             4
#define TRUNCATE_EXISTING       5

#define MEM_COMMIT              0x1000UL
#define MEM_RESERVE             0x2000UL
#define MEM_RELEASE             0x8000UL
#define PAGE_READWRITE          0x04UL

#define WAIT_OBJECT_0           0x00000000UL
#define WAIT_TIMEOUT            0x00000102UL
#define WAIT_FAILED             0xFFFFFFFFUL
#define INFINITE                0xFFFFFFFFUL

/* Внутренние структуры объектов ядра */
typedef struct _WIN32_KERNEL_OBJ {
    OBJ_HEADER hdr;
    LHANDLE    os2_handle;
    DWORD      tid;
} WIN32_KERNEL_OBJ;

typedef struct _CRITICAL_SECTION32 {
    HMTX  hmtx;
    DWORD lock_count;
    DWORD owner_tid;
} CRITICAL_SECTION32, *LPCRITICAL_SECTION32;

typedef struct _SYSTEMTIME32 {
    WORD wYear;
    WORD wMonth;
    WORD wDayOfWeek;
    WORD wDay;
    WORD wHour;
    WORD wMinute;
    WORD wSecond;
    WORD wMilliseconds;
} SYSTEMTIME32, *LPSYSTEMTIME32;

typedef struct _FILETIME32 {
    DWORD dwLowDateTime;
    DWORD dwHighDateTime;
} FILETIME32, *LPFILETIME32;

/* =========================================================================
 * 1. УПРАВЛЕНИЕ ПАМЯТЬЮ (VirtualAlloc, GlobalAlloc, LocalAlloc, HeapAlloc)
 * ========================================================================= */

/* Ординал @1009: VirtualAlloc */
LPVOID APIENTRY VIRTUALALLOC(LPVOID lpAddress, DWORD dwSize, DWORD flAllocationType, DWORD flProtect) {
    PVOID base = lpAddress;
    ULONG flags = PAG_READ | PAG_WRITE;
    APIRET rc;

    if (flAllocationType & MEM_COMMIT) flags |= PAG_COMMIT;

    if (base == NULL) {
        rc = DosAllocMem(&base, dwSize, flags);
    } else {
        rc = DosSetMem(base, dwSize, flags);
    }

    if (rc != NO_ERROR) {
        SetLastError32(rc);
        return NULL;
    }
    return base;
}

/* Ординал @1010: VirtualFree */
BOOL32 APIENTRY VIRTUALFREE(LPVOID lpAddress, DWORD dwSize, DWORD dwFreeType) {
    APIRET rc;
    if (dwFreeType & MEM_RELEASE) {
        rc = DosFreeMem(lpAddress);
    } else {
        rc = DosSetMem(lpAddress, dwSize, PAG_DECOMMIT);
    }
    return (rc == NO_ERROR);
}

/* Ординалы @396, @401, @404, @406, @408: GlobalAlloc / Free / Lock / ReAlloc */
HANDLE32 APIENTRY GLOBALALLOC(UINT uFlags, DWORD dwBytes) {
    void *ptr = malloc(dwBytes ? dwBytes : 1);
    if (ptr && (uFlags & 0x0040)) { /* GMEM_ZEROINIT */
        memset(ptr, 0, dwBytes);
    }
    return (HANDLE32)ptr;
}

HANDLE32 APIENTRY GLOBALFREE(HANDLE32 hMem) {
    if (hMem) free((void *)hMem);
    return 0;
}

LPVOID APIENTRY GLOBALLOCK(HANDLE32 hMem) {
    return (LPVOID)hMem;
}

BOOL32 APIENTRY GLOBALUNLOCK(HANDLE32 hMem) {
    return TRUE;
}

HANDLE32 APIENTRY GLOBALREALLOC(HANDLE32 hMem, DWORD dwBytes, UINT uFlags) {
    return (HANDLE32)realloc((void *)hMem, dwBytes ? dwBytes : 1);
}

/* Ординалы @465, @469, @471, @472, @474: LocalAlloc / Free / Lock / ReAlloc */
HANDLE32 APIENTRY LOCALALLOC(UINT uFlags, UINT uBytes) {
    return GLOBALALLOC(uFlags, uBytes);
}

HANDLE32 APIENTRY LOCALFREE(HANDLE32 hMem) {
    return GLOBALFREE(hMem);
}

LPVOID APIENTRY LOCALLOCK(HANDLE32 hMem) {
    return (LPVOID)hMem;
}

BOOL32 APIENTRY LOCALUNLOCK(HANDLE32 hMem) {
    return TRUE;
}

/* Ординалы @409 - @413: HeapCreate / HeapDestroy / HeapAlloc / HeapFree / HeapReAlloc */
HANDLE32 APIENTRY HEAPCREATE(DWORD flOptions, DWORD dwInitialSize, DWORD dwMaximumSize) {
    return (HANDLE32)1; /* Используем общий менеджер кучи процесса */
}

BOOL32 APIENTRY HEAPDESTROY(HANDLE32 hHeap) {
    return TRUE;
}

LPVOID APIENTRY HEAPALLOC(HANDLE32 hHeap, DWORD dwFlags, DWORD dwBytes) {
    void *ptr = malloc(dwBytes ? dwBytes : 1);
    if (ptr && (dwFlags & 0x00000008UL)) { /* HEAP_ZERO_MEMORY */
        memset(ptr, 0, dwBytes);
    }
    return ptr;
}

BOOL32 APIENTRY HEAPFREE(HANDLE32 hHeap, DWORD dwFlags, LPVOID lpMem) {
    if (lpMem) free(lpMem);
    return TRUE;
}

LPVOID APIENTRY HEAPREALLOC(HANDLE32 hHeap, DWORD dwFlags, LPVOID lpMem, DWORD dwBytes) {
    return realloc(lpMem, dwBytes ? dwBytes : 1);
}

/* Ординал @722: ZeroMemory */
void APIENTRY ZEROMEMORY(LPVOID Destination, DWORD Length) {
    if (Destination && Length) memset(Destination, 0, Length);
}

/* =========================================================================
 * 2. ФАЙЛОВАЯ СИСТЕМА И КАТАЛОГИ (CreateFile, ReadFile, WriteFile, FindFile)
 * ========================================================================= */

/* Ординал @74: CreateFileA */
HANDLE32 APIENTRY CREATEFILE(LPCSTR lpFileName, DWORD dwDesiredAccess, DWORD dwShareMode,
                             LPVOID lpSecurityAttributes, DWORD dwCreationDisposition,
                             DWORD dwFlagsAndAttributes, HANDLE32 hTemplateFile) {
    HFILE hf = NULLHANDLE;
    ULONG ulAction = 0;
    ULONG fsOpenFlags = 0;
    ULONG fsOpenMode = OPEN_SHARE_DENYNONE;
    APIRET rc;
    WIN32_KERNEL_OBJ *obj;

    if (dwDesiredAccess & GENERIC_WRITE) {
        fsOpenMode |= (dwDesiredAccess & GENERIC_READ) ? OPEN_ACCESS_READWRITE : OPEN_ACCESS_WRITEONLY;
    } else {
        fsOpenMode |= OPEN_ACCESS_READONLY;
    }

    switch (dwCreationDisposition) {
        case CREATE_NEW:        fsOpenFlags = OPEN_ACTION_CREATE_IF_NEW | OPEN_ACTION_FAIL_IF_EXISTS; break;
        case CREATE_ALWAYS:     fsOpenFlags = OPEN_ACTION_CREATE_IF_NEW | OPEN_ACTION_REPLACE_IF_EXISTS; break;
        case OPEN_EXISTING:     fsOpenFlags = OPEN_ACTION_OPEN_IF_EXISTS | OPEN_ACTION_FAIL_IF_NEW; break;
        case OPEN_ALWAYS:       fsOpenFlags = OPEN_ACTION_OPEN_IF_EXISTS | OPEN_ACTION_CREATE_IF_NEW; break;
        case TRUNCATE_EXISTING: fsOpenFlags = OPEN_ACTION_REPLACE_IF_EXISTS | OPEN_ACTION_FAIL_IF_NEW; break;
        default:                fsOpenFlags = OPEN_ACTION_OPEN_IF_EXISTS; break;
    }

    rc = DosOpen((PSZ)lpFileName, &hf, &ulAction, 0, FILE_NORMAL, fsOpenFlags, fsOpenMode, NULL);
    if (rc != NO_ERROR) {
        SetLastError32(rc);
        return INVALID_HANDLE_VALUE;
    }

    obj = (WIN32_KERNEL_OBJ *)calloc(1, sizeof(WIN32_KERNEL_OBJ));
    obj->hdr.magic = OBJ_MAGIC;
    obj->hdr.type  = HTYPE_FILE;
    obj->os2_handle = hf;
    return (HANDLE32)obj;
}

/* Ординал @535: ReadFile */
BOOL32 APIENTRY READFILE(HANDLE32 hFile, LPVOID lpBuffer, DWORD nNumberOfBytesToRead,
                         DWORD *lpNumberOfBytesRead, LPVOID lpOverlapped) {
    WIN32_KERNEL_OBJ *obj = (WIN32_KERNEL_OBJ *)hFile;
    ULONG actual = 0;
    APIRET rc;

    if (!obj || obj == (WIN32_KERNEL_OBJ *)INVALID_HANDLE_VALUE) return FALSE;
    rc = DosRead((HFILE)obj->os2_handle, lpBuffer, nNumberOfBytesToRead, &actual);
    if (lpNumberOfBytesRead) *lpNumberOfBytesRead = actual;
    return (rc == NO_ERROR);
}

/* Ординал @717: WriteFile */
BOOL32 APIENTRY WRITEFILE(HANDLE32 hFile, LPCVOID lpBuffer, DWORD nNumberOfBytesToWrite,
                          DWORD *lpNumberOfBytesWritten, LPVOID lpOverlapped) {
    WIN32_KERNEL_OBJ *obj = (WIN32_KERNEL_OBJ *)hFile;
    ULONG actual = 0;
    APIRET rc;

    if (!obj || obj == (WIN32_KERNEL_OBJ *)INVALID_HANDLE_VALUE) return FALSE;
    rc = DosWrite((HFILE)obj->os2_handle, (PVOID)lpBuffer, nNumberOfBytesToWrite, &actual);
    if (lpNumberOfBytesWritten) *lpNumberOfBytesWritten = actual;
    return (rc == NO_ERROR);
}

/* Ординал @618: SetFilePointer */
DWORD APIENTRY SETFILEPOINTER(HANDLE32 hFile, LONG32 lDistanceToMove, LONG32 *lpDistanceToMoveHigh, DWORD dwMoveMethod) {
    WIN32_KERNEL_OBJ *obj = (WIN32_KERNEL_OBJ *)hFile;
    ULONG new_pos = 0;
    ULONG method = FILE_BEGIN;

    if (dwMoveMethod == 1) method = FILE_CURRENT;
    else if (dwMoveMethod == 2) method = FILE_END;

    if (DosSetFilePtr((HFILE)obj->os2_handle, lDistanceToMove, method, &new_pos) != NO_ERROR) {
        return 0xFFFFFFFFUL;
    }
    return new_pos;
}

/* Ординал @44: CloseHandle */
BOOL32 APIENTRY CLOSEHANDLE(HANDLE32 hObject) {
    WIN32_KERNEL_OBJ *obj = (WIN32_KERNEL_OBJ *)hObject;
    if (!obj || obj == (WIN32_KERNEL_OBJ *)INVALID_HANDLE_VALUE) return FALSE;

    if (obj->hdr.magic == OBJ_MAGIC) {
        switch (obj->hdr.type) {
            case HTYPE_FILE:      DosClose((HFILE)obj->os2_handle); break;
            case HTYPE_EVENT:     DosCloseEventSem((HEV)obj->os2_handle); break;
            case HTYPE_MUTEX:     DosCloseMutexSem((HMTX)obj->os2_handle); break;
            case HTYPE_SEMAPHORE: DosCloseMuxWaitSem((HMUX)obj->os2_handle); break;
        }
        free(obj);
        return TRUE;
    }
    return FALSE;
}

/* Ординалы @137, @52, @490, @69, @563: Операции с файлами и папками */
BOOL32 APIENTRY DELETEFILE(LPCSTR lpFileName) {
    return (DosDelete((PSZ)lpFileName) == NO_ERROR);
}

BOOL32 APIENTRY COPYFILE(LPCSTR lpExistingFileName, LPCSTR lpNewFileName, BOOL32 bFailIfExists) {
    ULONG option = bFailIfExists ? 0 : DCPY_EXISTING;
    return (DosCopy((PSZ)lpExistingFileName, (PSZ)lpNewFileName, option) == NO_ERROR);
}

BOOL32 APIENTRY MOVEFILE(LPCSTR lpExistingFileName, LPCSTR lpNewFileName) {
    return (DosMove((PSZ)lpExistingFileName, (PSZ)lpNewFileName) == NO_ERROR);
}

BOOL32 APIENTRY CREATEDIRECTORY(LPCSTR lpPathName, LPVOID lpSecurityAttributes) {
    return (DosCreateDir((PSZ)lpPathName, NULL) == NO_ERROR);
}

BOOL32 APIENTRY REMOVEDIRECTORY(LPCSTR lpPathName) {
    return (DosDeleteDir((PSZ)lpPathName) == NO_ERROR);
}

/* =========================================================================
 * 3. ПОТОКИ И СИНХРОНИЗАЦИЯ (CreateThread, Sleep, Events, Mutex, CriticalSection)
 * ========================================================================= */

typedef struct _THREAD_TRAMPOLINE {
    LPTHREAD_START_ROUTINE proc;
    LPVOID param;
} THREAD_TRAMPOLINE;
static void APIENTRY ThreadWrapper(ULONG arg) {
THREAD_TRAMPOLINE *tr = (THREAD_TRAMPOLINE *)arg;
LPTHREAD_START_ROUTINE proc = tr->proc;
LPVOID param = tr->param;
free(tr);
DosExit(EXIT_THREAD, proc(param));
}
/* Ординал @98: CreateThread */
HANDLE32 APIENTRY CREATETHREAD(LPVOID lpThreadAttributes, DWORD dwStackSize,
LPTHREAD_START_ROUTINE lpStartAddress, LPVOID lpParameter,
DWORD dwCreationFlags, DWORD *lpThreadId) {
TID tid = 0;
ULONG flags = (dwCreationFlags & 0x00000004UL) ? CREATE_SUSPENDED : CREATE_READY;
THREAD_TRAMPOLINE *tr = (THREAD_TRAMPOLINE *)malloc(sizeof(THREAD_TRAMPOLINE));
WIN32_KERNEL_OBJ *obj;
tr->proc = lpStartAddress;
tr->param = lpParameter;
if (DosCreateThread(&tid, ThreadWrapper, (ULONG)tr, flags, dwStackSize ? dwStackSize : 65536) != NO_ERROR) {
free(tr);
return 0;
}
if (lpThreadId) *lpThreadId = tid;
obj = (WIN32_KERNEL_OBJ *)calloc(1, sizeof(WIN32_KERNEL_OBJ));
obj->hdr.magic = OBJ_MAGIC;
obj->hdr.type  = HTYPE_THREAD;
obj->tid       = tid;
return (HANDLE32)obj;
}
/* Ординал @673: Sleep */
void APIENTRY SLEEP(DWORD dwMilliseconds) {
DosSleep(dwMilliseconds);
}
/* Ординал @373: GetTickCount */
DWORD APIENTRY GETTICKCOUNT(void) {
ULONG ms = 0;
DosQuerySysInfo(QSV_MS_COUNT, QSV_MS_COUNT, &ms, sizeof(ms));
return ms;
}
/* Ординалы @419, @175, @454, @134: CriticalSection */
void APIENTRY INITIALIZECRITICALSECTION(LPCRITICAL_SECTION32 lpCriticalSection) {
DosCreateMutexSem(NULL, &lpCriticalSection->hmtx, 0, FALSE);
lpCriticalSection->lock_count = 0;
lpCriticalSection->owner_tid = 0;
}
void APIENTRY ENTERCRITICALSECTION(LPCRITICAL_SECTION32 lpCriticalSection) {
DosRequestMutexSem(lpCriticalSection->hmtx, SEM_INDEFINITE_WAIT);
}
void APIENTRY LEAVECRITICALSECTION(LPCRITICAL_SECTION32 lpCriticalSection) {
DosReleaseMutexSem(lpCriticalSection->hmtx);
}
void APIENTRY DELETECRITICALSECTION(LPCRITICAL_SECTION32 lpCriticalSection) {
DosCloseMutexSem(lpCriticalSection->hmtx);
}
/* Ординалы @73, @616, @570, @711: CreateEvent / SetEvent / ResetEvent / WaitForSingleObject */
HANDLE32 APIENTRY CREATEEVENT(LPVOID lpEventAttributes, BOOL32 bManualReset, BOOL32 bInitialState, LPCSTR lpName) {
HEV hev = NULLHANDLE;
WIN32_KERNEL_OBJ *obj;
if (DosCreateEventSem(NULL, &hev, DC_SEM_SHARED, bInitialState ? TRUE : FALSE) != NO_ERROR) return 0;
obj = (WIN32_KERNEL_OBJ *)calloc(1, sizeof(WIN32_KERNEL_OBJ));
obj->hdr.magic  = OBJ_MAGIC;
obj->hdr.type   = HTYPE_EVENT;
obj->os2_handle = hev;
return (HANDLE32)obj;
}
BOOL32 APIENTRY SETEVENT(HANDLE32 hEvent) {
WIN32_KERNEL_OBJ *obj = (WIN32_KERNEL_OBJ *)hEvent;
return (DosPostEventSem((HEV)obj->os2_handle) == NO_ERROR);
}
BOOL32 APIENTRY RESETEVENT(HANDLE32 hEvent) {
WIN32_KERNEL_OBJ *obj = (WIN32_KERNEL_OBJ *)hEvent;
ULONG count = 0;
return (DosResetEventSem((HEV)obj->os2_handle, &count) == NO_ERROR);
}
DWORD APIENTRY WAITFORSINGLEOBJECT(HANDLE32 hHandle, DWORD dwMilliseconds) {
WIN32_KERNEL_OBJ *obj = (WIN32_KERNEL_OBJ *)hHandle;
ULONG timeout = (dwMilliseconds == INFINITE) ? SEM_INDEFINITE_WAIT : dwMilliseconds;
APIRET rc = NO_ERROR;
if (!obj || obj->hdr.magic != OBJ_MAGIC) return WAIT_FAILED;
if (obj->hdr.type == HTYPE_EVENT) {
rc = DosWaitEventSem((HEV)obj->os2_handle, timeout);
} else if (obj->hdr.type == HTYPE_MUTEX) {
rc = DosRequestMutexSem((HMTX)obj->os2_handle, timeout);
} else if (obj->hdr.type == HTYPE_THREAD) {
TID tid = (TID)obj->tid;
rc = DosWaitThread(&tid, DCWW_WAIT);
}
if (rc == NO_ERROR) return WAIT_OBJECT_0;
if (rc == ERROR_TIMEOUT) return WAIT_TIMEOUT;
return WAIT_FAILED;
}
/* =========================================================================
• 
	4. РЕЕСТР WINDOWS (Эмуляция через HINI / OS2USER.INI в Open32)
• ========================================================================= */
typedef HANDLE32 HKEY32;
/* Ординалы @549, @550, @542, @543: RegOpenKey / RegCreateKey */
LONG32 APIENTRY REGOPENKEYEX(HKEY32 hKey, LPCSTR lpSubKey, DWORD ulOptions, DWORD samDesired, HKEY32 *phkResult) {
char *key_path = (char *)malloc(512);
sprintf(key_path, "WIN32_%08lX\%s", (ULONG)hKey, lpSubKey ? lpSubKey : "");
phkResult = (HKEY32)key_path;
return 0; / ERROR_SUCCESS */
}
LONG32 APIENTRY REGCREATEKEYEX(HKEY32 hKey, LPCSTR lpSubKey, DWORD Reserved, LPSTR lpClass,
DWORD dwOptions, DWORD samDesired, LPVOID lpSecurityAttributes,
HKEY32 *phkResult, DWORD *lpdwDisposition) {
if (lpdwDisposition) lpdwDisposition = 1; / REG_CREATED_NEW_KEY */
return REGOPENKEYEX(hKey, lpSubKey, 0, samDesired, phkResult);
}
/* Ординал @553: RegQueryValueExA */
LONG32 APIENTRY REGQUERYVALUEEX(HKEY32 hKey, LPCSTR lpValueName, DWORD *lpReserved,
DWORD *lpType, BYTE *lpData, DWORD *lpcbData) {
ULONG size = lpcbData ? lpcbData : 0;
if (!hKey) return 6; / ERROR_INVALID_HANDLE */
if (PrfQueryProfileData(HINI_USERPROFILE, (PSZ)hKey, (PSZ)lpValueName, lpData, &size)) {
if (lpcbData) *lpcbData = size;
if (lpType) lpType = 1; / REG_SZ / BINARY /
return 0;
}
return 2; / ERROR_FILE_NOT_FOUND */
}
/* Ординал @555: RegSetValueExA */
LONG32 APIENTRY REGSETVALUEEX(HKEY32 hKey, LPCSTR lpValueName, DWORD Reserved,
DWORD dwType, const BYTE lpData, DWORD cbData) {
if (!hKey) return 6;
if (PrfWriteProfileData(HINI_USERPROFILE, (PSZ)hKey, (PSZ)lpValueName, (PVOID)lpData, cbData)) {
return 0;
}
return 5; / ERROR_ACCESS_DENIED */
}
/* Ординал @541: RegCloseKey */
LONG32 APIENTRY REGCLOSEKEY(HKEY32 hKey) {
if (hKey && (ULONG)hKey > 0x80000100UL) {
free((void *)hKey);
}
return 0;
}
/* =========================================================================
• 
	5. СТРОКИ, МОДУЛИ И ВРЕМЯ (lstrcpy, GetModuleHandle, GetLocalTime, GetVersion)
• ========================================================================= */
LPSTR  APIENTRY LSTRCPY(LPSTR dst, LPCSTR src) { return strcpy(dst, src); }
LPSTR  APIENTRY LSTRCAT(LPSTR dst, LPCSTR src) { return strcat(dst, src); }
int    APIENTRY LSTRCMP(LPCSTR s1, LPCSTR s2)  { return strcmp(s1, s2); }
int    APIENTRY LSTRCMPI(LPCSTR s1, LPCSTR s2) { return stricmp(s1, s2); }
int    APIENTRY LSTRLEN(LPCSTR s)              { return s ? (int)strlen(s) : 0; }
/* Ординал @1019: GetVersion (возвращаем версию Windows 95 / NT 4.0) /
DWORD APIENTRY GETVERSION(void) {
return 0x040003B6UL; / Windows 95 (4.00 build 950) */
}
/* Ординал @301: GetLocalTime */
void APIENTRY GETLOCALTIME(LPSYSTEMTIME32 lpSystemTime) {
DATETIME dt;
if (DosGetDateTime(&dt) == NO_ERROR && lpSystemTime) {
lpSystemTime->wYear         = dt.year;
lpSystemTime->wMonth        = dt.month;
lpSystemTime->wDayOfWeek    = dt.weekday;
lpSystemTime->wDay          = dt.day;
lpSystemTime->wHour         = dt.hours;
lpSystemTime->wMinute       = dt.minutes;
lpSystemTime->wSecond       = dt.seconds;
lpSystemTime->wMilliseconds = dt.hundredths * 10;
}
}
/* Ординалы @319, @461, @341, @223: LoadLibrary / GetProcAddress / FreeLibrary */
HMODULE32 APIENTRY GETMODULEHANDLE(LPCSTR lpModuleName) {
HMODULE hmod = NULLHANDLE;
if (!lpModuleName) {
PTIB ptib; PPIB ppib;
DosGetInfoBlocks(&ptib, &ppib);
return (HMODULE32)ppib->pib_hmte;
}
if (DosQueryModuleHandle((PSZ)lpModuleName, &hmod) == NO_ERROR) return (HMODULE32)hmod;
return 0;
}
HINSTANCE32 APIENTRY LOADLIBRARY(LPCSTR lpLibFileName) {
HMODULE hmod = NULLHANDLE;
char err[256];
if (DosLoadModule(err, sizeof(err), (PSZ)lpLibFileName, &hmod) == NO_ERROR) {
return (HINSTANCE32)hmod;
}
return 0;
}
FARPROC APIENTRY GETPROCADDRESS(HMODULE32 hModule, LPCSTR lpProcName) {
PFN pfn = NULL;
if ((ULONG)lpProcName <= 0xFFFFUL) {
DosQueryProcAddr((HMODULE)hModule, (ULONG)lpProcName, NULL, &pfn);
} else {
DosQueryProcAddr((HMODULE)hModule, 0, (PSZ)lpProcName, &pfn);
}
return (FARPROC)pfn;
}
BOOL32 APIENTRY FREELIBRARY(HMODULE32 hLibModule) {
return (DosFreeModule((HMODULE)hLibModule) == NO_ERROR);
}
/* Ординалы @192, @193: ExitProcess / ExitThread */
void APIENTRY EXITPROCESS(UINT uExitCode) {
DosExit(EXIT_PROCESS, uExitCode);
}
void APIENTRY EXITTHREAD(DWORD dwExitCode) {
DosExit(EXIT_THREAD, dwExitCode);
}
