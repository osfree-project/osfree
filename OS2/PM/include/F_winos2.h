#ifndef F_WINOS2_H
#define F_WINOS2_H

#include <string.h>

#ifdef __cplusplus
      extern "C" {
#endif

#ifdef INCL_BASE
#define INCL_DOSSEMAPHORES
#define INC_DOSMISC
#endif

#ifdef INCL_PM
#define INCL_WINSYS
#define INCL_WINBUTTONS
#define INCL_WINFRAMECTLS
#define INCL_WINSTATICS
#define INCL_WINMESSAGEMGR
#define INCL_WINWINDOWMGR
#define INCL_WINFRAMEMGR
#define INCL_WINTRACKRECT
#define INCL_WINTYPES
#define INCL_WINENTRYFIELDS
#define INCL_WINMENUS
#define INCL_WINATOM
#endif

#define WC_FRAME           ((PSZ)0xffff0001)
#define WC_COMBOBOX        ((PSZ)0xffff0002)
#define WC_BUTTON          ((PSZ)0xffff0003)
#define WC_MENU            ((PSZ)0xffff0004)
#define WC_STATIC          ((PSZ)0xffff0005)
#define WC_ENTRYFIELD      ((PSZ)0xffff0006)
#define WC_LISTBOX         ((PSZ)0xffff0007)
#define WC_SCROLLBAR       ((PSZ)0xffff0008)
#define WC_TITLEBAR        ((PSZ)0xffff0009)
#define WC_MLE             ((PSZ)0xffff000A)
#define WC_APPSTAT         ((PSZ)0xffff0010)
#define WC_KBDSTAT         ((PSZ)0xffff0011)
#define WC_PECIC           ((PSZ)0xffff0012)
#define WC_DBE_KKPOPUP     ((PSZ)0xffff0013)
#define WC_SPINBUTTON      ((PSZ)0xffff0020)
#define WC_CONTAINER       ((PSZ)0xffff0025)
#define WC_SLIDER          ((PSZ)0xffff0026)
#define WC_VALUESET        ((PSZ)0xffff0027)
#define WC_NOTEBOOK        ((PSZ)0xffff0028)
#define WC_PENFIRST        ((PSZ)0xffff0029)
#define WC_PENLAST         ((PSZ)0xffff002C)
#define WC_MMPMFIRST       ((PSZ)0xffff0040)
#define WC_CIRCULARSLIDER  ((PSZ)0xffff0041)
#define WC_MMPMLAST        ((PSZ)0xffff004f)
#define WC_PRISTDDLGFIRST  ((PSZ)0xffff0050)
#define WC_PRISTDDLGLAST   ((PSZ)0xffff0057)
#define WC_PUBSTDDLGFIRST  ((PSZ)0xffff0058)
#define WC_PUBSTDDLGLAST   ((PSZ)0xffff005f)


#ifdef INCL_WINSTATICS

#define SS_TEXT          0x0001
#define SS_GROUPBOX      0x0002
#define SS_ICON          0x0003
#define SS_BITMAP        0x0004
#define SS_FGNDRECT      0x0005
#define SS_HALFTONERECT  0x0006
#define SS_BKGNDRECT     0x0007
#define SS_FGNDFRAME     0x0008
#define SS_HALFTONEFRAME 0x0009
#define SS_BKGNDFRAME    0x000A
#define SS_SYSICON       0x000B
#define SS_AUTOSIZE      0x0040

#define SM_SETHANDLE     0x0100
#define SM_QUERYHANDLE   0x0101

#define WM_MSGBOXINIT    0x010E
#define WM_MSGBOXDISMISS 0x010F

#endif

  #define FAR far

  /* ---------- Базовые типы ---------- */
  typedef unsigned long DWORD;
  typedef unsigned int  UINT;
  typedef unsigned long ULONG;
  typedef long          LONG;
  typedef unsigned short USHORT;
  typedef short         SHORT;
  typedef USHORT       *PUSHORT;  
  typedef SHORT        *PSHORT;   
  typedef unsigned char BYTE;
  typedef unsigned char UCHAR;
  typedef char          CHAR;
  typedef void         VOID;
  typedef void         *PVOID;
  typedef PVOID        *PPVOID;
  typedef char         *PCH;
  typedef unsigned char *PBYTE;
  typedef LONG         *PLONG;
  typedef ULONG        *PULONG;
  typedef int           BOOL;
  typedef BOOL         *PBOOL;
  typedef LONG          FIXED;
  typedef FIXED        *PFIXED;
  typedef char         *PSTR8;
  typedef unsigned int  SIZE_T;
  typedef unsigned long APIRET;
  typedef int           INT;
  typedef unsigned long ULONG32;
  typedef long          LONG32;
  typedef unsigned long MPARAM;
  typedef unsigned long MRESULT;
  typedef ULONG         COLOR;

#define LOUSHORT(l) ((USHORT)((ULONG)l))
#define HIUSHORT(l) ((USHORT)(((ULONG)(l) >> 16) & 0xffff))

  /* OS/2-compatible pointer to a generic procedure (for DosQueryProcAddr). */
  typedef void (*PFN)(void);

  #define TRUE 1
  #define FALSE 0
  #ifndef NULL
  #  define NULL ((void*)0)
  #endif

  /* ---------- Хэндлы ---------- */
  typedef void *HAB;
  typedef void *HDC;
  typedef void *HPS;
  typedef void *HWND;
  typedef HWND *PHWND;
  typedef void *HBITMAP;
  typedef void *HRGN;
  typedef void *HPAL;
  typedef void *HMF;
  typedef void *HMODULE;
  typedef HMODULE  HLIB;
  typedef void *HANDLE;
  typedef HANDLE LHANDLE;
  typedef void *HMQ;
  typedef HANDLE HMTX;
  typedef void *HINSTANCE;
  typedef void *LPVOID;

  /* ---------- Строковые и указательные типы ---------- */
  typedef const char   *PCSZ;
  typedef char         *PSZ;
  typedef void         *PBUNDLE;
  typedef HRGN         *PHRGN;

#define NO_ERROR                        0

  /* ---------- Конвенции вызова ---------- */
  /* Custom calling convention: __stdcall stack cleanup, no name
     decoration. Prevents _GpiSetColor@8 / _PmcPostCommand@8, so the
     DLL exports match the .def entries and the client resolves the
     PMCLIENT.LIB imports. Same pragma as F_platform.hpp. */
    #pragma aux __estdcall "*" \
               parm routine [] \
               value struct struct caller [] \
               modify [eax ecx edx]

  #undef EXPENTRY
  #define EXPENTRY __declspec(__pragma("__estdcall"))

  #define APIENTRY   __declspec(__pragma("__estdcall"))
  #define APIENTRY16 far pascal

  #define EXTERN extern "C" 

  #define WINAPI __stdcall


#define SEARCH_PATH          0
#define SEARCH_CUR_DIRECTORY 1
#define SEARCH_ENVIRONMENT   2
#define SEARCH_IGNORENETERRS 4

#define FIXEDINT(fx)                 ((SHORT)HIUSHORT(fx))
#define FIXEDFRAC(fx)                (LOUSHORT(fx))
#define MAKEFIXED(intpart,fractpart) MAKELONG(fractpart,intpart)

  /* ---------- Коды ошибок GPI ---------- */
  #define GPI_ERROR 0
  #define GPI_OK 1
  #define GPI_ALTERROR (-1)

  /* ---------- PS_FORMAT / PS_UNITS / PS_NORESET ---------- */
    #define PS_UNITS_MASK     0x000000FCL
    #define PU_ARBITRARY      0x00000004L
    #define PU_PELS           0x00000008L
    #define PU_LOMETRIC       0x0000000CL
    #define PU_HIMETRIC       0x00000010L
    #define PU_LOENGLISH      0x00000014L
    #define PU_HIENGLISH      0x00000018L
    #define PU_TWIPS          0x0000001CL

  #define PS_FORMAT_MASK    0x00000F00L
  #define GPIF_DEFAULT      0x00000000L
  #define GPIF_LONG         0x00000200L
  #define GPIF_SHORT        0x00000100L
  #define PS_NORESET        0x00008000L

  /* ---------- Константы DosAllocMem ---------- */
  #define PAG_COMMIT     0x00010000
  #define PAG_READ       0x00000001
  #define PAG_WRITE      0x00000004

  /* ---------- Константы BITMAPINFOHEADER2 ---------- */
    #define BCA_UNCOMP          0L
    #define BRU_METRIC          0L
    #define BRA_BOTTOMUP        0L
    #define BRH_NOTHALFTONED    0L
    #define BCE_RGB             0L

  /* ---------- Константы Win32 API ---------- */
    #define MEM_COMMIT     0x1000
    #define MEM_RELEASE    0x8000
    #define PAGE_READWRITE 0x04
    #define SYNCHRONIZE    0x00100000L
    #define MUTEX_MODIFY_STATE      0x0001L
    #define SEMAPHORE_MODIFY_STATE  0x0002L

  /* ---------- DevQueryCaps indices (pmdev.h values) ---------- */
  #define CAPS_FAMILY                     0L
  #define CAPS_IO_CAPS                    1L
  #define CAPS_TECHNOLOGY                 2L
  #define CAPS_DRIVER_VERSION             3L
  #define CAPS_WIDTH                      4L
  #define CAPS_HEIGHT                     5L
  #define CAPS_WIDTH_IN_CHARS             6L
  #define CAPS_HEIGHT_IN_CHARS            7L
  #define CAPS_HORIZONTAL_RESOLUTION      8L
  #define CAPS_VERTICAL_RESOLUTION        9L
  #define CAPS_CHAR_WIDTH                10L
  #define CAPS_CHAR_HEIGHT               11L
  #define CAPS_SMALL_CHAR_WIDTH          12L
  #define CAPS_SMALL_CHAR_HEIGHT         13L
  #define CAPS_COLORS                    14L
  #define CAPS_COLOR_PLANES              15L
  #define CAPS_COLOR_BITCOUNT            16L
  #define CAPS_COLOR_TABLE_SUPPORT       17L
  #define CAPS_MOUSE_BUTTONS             18L
  #define CAPS_FOREGROUND_MIX_SUPPORT    19L
  #define CAPS_BACKGROUND_MIX_SUPPORT    20L
  #define CAPS_VIO_LOADABLE_FONTS        21L
  #define CAPS_WINDOW_BYTE_ALIGNMENT     22L
  #define CAPS_BITMAP_FORMATS            23L
  #define CAPS_RASTER_CAPS               24L
  #define CAPS_MARKER_HEIGHT             25L
  #define CAPS_MARKER_WIDTH              26L
  #define CAPS_DEVICE_FONTS              27L
  #define CAPS_GRAPHICS_SUBSET           28L
  #define CAPS_GRAPHICS_VERSION          29L
  #define CAPS_GRAPHICS_VECTOR_SUBSET    30L
  #define CAPS_DEVICE_WINDOWING          31L
  #define CAPS_ADDITIONAL_GRAPHICS       32L
  #define CAPS_PHYS_COLORS               33L
  #define CAPS_COLOR_INDEX               34L
  #define CAPS_GRAPHICS_CHAR_WIDTH       35L
  #define CAPS_GRAPHICS_CHAR_HEIGHT      36L
  #define CAPS_HORIZONTAL_FONT_RES       37L
  #define CAPS_VERTICAL_FONT_RES         38L
  #define CAPS_DEVICE_FONT_SIM           39L
  #define CAPS_LINEWIDTH_THICK           40L
  #define CAPS_DEVICE_POLYSET_POINTS     41L

  /* CAPS_IO_CAPS values */
  #define CAPS_IO_DUMMY                   1L
  #define CAPS_IO_SUPPORTS_OP             2L
  #define CAPS_IO_SUPPORTS_IP             3L
  #define CAPS_IO_SUPPORTS_IO             4L

  /* CAPS_TECHNOLOGY values */
  #define CAPS_TECH_UNKNOWN               0L
  #define CAPS_TECH_VECTOR_PLOTTER        1L
  #define CAPS_TECH_RASTER_DISPLAY        2L
  #define CAPS_TECH_RASTER_PRINTER        3L
  #define CAPS_TECH_RASTER_CAMERA         4L
  #define CAPS_TECH_POSTSCRIPT            5L

  /* CAPS_FOREGROUND_MIX_SUPPORT bitmask */
  #define CAPS_FM_OR                      1L
  #define CAPS_FM_OVERPAINT               2L
  #define CAPS_FM_XOR                     8L
  #define CAPS_FM_LEAVEALONE             16L
  #define CAPS_FM_AND                    32L

  /* CAPS_BACKGROUND_MIX_SUPPORT bitmask */
  #define CAPS_BM_OR                      1L
  #define CAPS_BM_OVERPAINT               2L
  #define CAPS_BM_XOR                     8L
  #define CAPS_BM_LEAVEALONE             16L
  #define CAPS_BM_AND                    32L

  /* CAPS_DEVICE_WINDOWING */
  #define CAPS_DEV_WINDOWING_SUPPORT      1L

  /* CAPS_WINDOW_BYTE_ALIGNMENT */
  #define CAPS_BYTE_ALIGN_REQUIRED        0L
  #define CAPS_BYTE_ALIGN_RECOMMENDED     1L
  #define CAPS_BYTE_ALIGN_NOT_REQUIRED    2L

  /* CAPS_RASTER_CAPS */
  #define CAPS_RASTER_BITBLT              1L
  #define CAPS_RASTER_SET_PEL            16L

  /* ---------- Paths (Win32 fallback) ---------- */
  #define MPATH_STROKE          6L
  #define FPATH_ALTERNATE       0L
  #define FPATH_WINDING         2L
  #define FPATH_INCL            0L
  #define FPATH_EXCL            8L
  #define SCP_ALTERNATE         0L
  #define SCP_WINDING           2L
  #define SCP_AND               4L
  #define SCP_RESET             0L
  #define SCP_INCL              0L
  #define SCP_EXCL              8L

   #define DM_ERROR                        0L
   #define DM_DRAW                         1L
   #define DM_RETAIN                       2L
   #define DM_DRAWANDRETAIN                3L

  #define ATTR_DETECTABLE      1L
  #define ATTR_VISIBLE         2L
  #define ATTR_CHAINED         6L
  #define ATTR_DYNAMIC         8L
  #define ATTR_FASTCHAIN       9L
  #define ATTR_PROP_DETECTABLE 10L
  #define ATTR_PROP_VISIBLE    11L
  #define ATTR_OFF             0L
  #define ATTR_ON              1L

  #define DCTL_ERASE           1L
  #define DCTL_DISPLAY         2L
  #define DCTL_BOUNDARY        3L
  #define DCTL_DYNAMIC         4L
  #define DCTL_CORRELATE       5L
  #define DCTL_OFF             0L
  #define DCTL_ON              1L

  #define SDW_OFF              0L
  #define SDW_ON               1L

/* ---------- DevOpenDC output device types (Win32 fallback) ---------- */

  #define OD_SCREEN            0L
  #define OD_QUEUED            2L
  #define OD_DIRECT            5L
  #define OD_INFO              6L
  #define OD_METAFILE          7L
  #define OD_MEMORY            8L
  #define OD_METAFILE_NOQUERY  9L

  /* ---------- Segment priority (Win32 fallback) ---------- */
  #define LOWER_PRI            (-1L)
  #define HIGHER_PRI              1L

  /* ---------- Foreground/background mix modes (PMGPI.H) ---------- */
#define FM_ERROR         (-1)
#define FM_DEFAULT         0
#define FM_OR              1
#define FM_OVERPAINT       2
#define FM_XOR             4
#define FM_LEAVEALONE      5
#define FM_AND             6
#define FM_SUBTRACT        7
#define FM_MASKSRCNOT      8
#define FM_ZERO            9
#define FM_NOTMERGESRC    10
#define FM_NOTXORSRC      11
#define FM_INVERT         12
#define FM_MERGESRCNOT    13
#define FM_NOTCOPYSRC     14
#define FM_MERGENOTSRC    15
#define FM_NOTMASKSRC     16
#define FM_ONE            17

#define BM_ERROR          (-1)
#define BM_DEFAULT          0
#define BM_OR               1
#define BM_OVERPAINT        2
#define BM_XOR              4
#define BM_LEAVEALONE       5
#define BM_AND              6
#define BM_SUBTRACT         7
#define BM_MASKSRCNOT       8
#define BM_ZERO             9
#define BM_NOTMERGESRC     10
#define BM_NOTXORSRC       11
#define BM_INVERT          12
#define BM_MERGESRCNOT     13
#define BM_NOTCOPYSRC      14
#define BM_MERGENOTSRC     15
#define BM_NOTMASKSRC      16
#define BM_ONE             17
#define BM_SRCTRANSPARENT  18
#define BM_DESTTRANSPARENT 19

#define TA_NORMAL_HORIZ     0x0001
#define TA_LEFT             0x0002
#define TA_CENTER           0x0003
#define TA_RIGHT            0x0004
#define TA_STANDARD_HORIZ   0x0005
#define TA_NORMAL_VERT      0x0100
#define TA_TOP              0x0200
#define TA_HALF             0x0300
#define TA_BASE             0x0400
#define TA_BOTTOM           0x0500
#define TA_STANDARD_VERT    0x0600

  /* ---------- MAKELONG (Win32) ---------- */
    #define MAKELONG(a, b) \
        ((LONG)(((USHORT)(a)) | ((ULONG)((USHORT)(b)) << 16)))

  /* ---------- Win32 API ---------- */
  __declspec(dllimport) PVOID __stdcall VirtualAlloc(PVOID lpAddress, SIZE_T dwSize, DWORD flAllocationType, DWORD flProtect);
  __declspec(dllimport) DWORD __stdcall VirtualFree(PVOID lpAddress, SIZE_T dwSize, DWORD dwFreeType);
  __declspec(dllimport) HMODULE __stdcall GetModuleHandleA(const char *lpModuleName);
  __declspec(dllimport) PVOID __stdcall GetProcAddress(HMODULE hModule, const char *lpProcName);
  __declspec(dllimport) void __stdcall OutputDebugStringA(const char *lpOutputString);
  __declspec(dllimport) HMODULE __stdcall LoadLibraryA(const char *lpLibFileName);
  __declspec(dllimport) BOOL __stdcall FreeLibrary(HMODULE hLibModule);
  __declspec(dllimport) HANDLE __stdcall CreateMutexA(void *lpMutexAttributes, BOOL bInitialOwner, const char *lpName);
  __declspec(dllimport) HANDLE __stdcall OpenMutexA(DWORD dwDesiredAccess, BOOL bInheritHandle, const char *lpName);
  __declspec(dllimport) BOOL __stdcall CloseHandle(HANDLE hObject);
  __declspec(dllimport) DWORD __stdcall GetEnvironmentVariableA(const char *lpName, char *lpBuffer, DWORD nSize);
  __declspec(dllimport) DWORD __stdcall SearchPathA(const char *lpPath, const char *lpFileName, const char *lpExtension, DWORD nBufferLength, char *lpBuffer, char **lpFilePart);
  __declspec(dllimport) void __stdcall Sleep(DWORD dwMilliseconds);
  __declspec(dllimport) DWORD __stdcall GetLastError(void);

  /* Named pipes. */
  __declspec(dllimport) HANDLE __stdcall CreateNamedPipeA(const char *lpName, DWORD dwOpenMode, DWORD dwPipeMode, DWORD nMaxInstances, DWORD nOutBufferSize, DWORD nInBufferSize, DWORD nDefaultTimeOut, void *lpSecurityAttributes);
  __declspec(dllimport) BOOL   __stdcall ConnectNamedPipe(HANDLE hNamedPipe, void *lpOverlapped);
  __declspec(dllimport) BOOL   __stdcall DisconnectNamedPipe(HANDLE hNamedPipe);
  __declspec(dllimport) HANDLE __stdcall CreateFileA(const char *lpFileName, DWORD dwDesiredAccess, DWORD dwShareMode, void *lpSecurityAttributes, DWORD dwCreationDisposition, DWORD dwFlagsAndAttributes, HANDLE hTemplateFile);
  __declspec(dllimport) BOOL   __stdcall ReadFile(HANDLE hFile, void *lpBuffer, DWORD nNumberOfBytesToRead, DWORD *lpNumberOfBytesRead, void *lpOverlapped);
  __declspec(dllimport) BOOL   __stdcall WriteFile(HANDLE hFile, const void *lpBuffer, DWORD nNumberOfBytesToWrite, DWORD *lpNumberOfBytesWritten, void *lpOverlapped);
  __declspec(dllimport) BOOL   __stdcall WaitNamedPipeA(const char *lpNamedPipeName, DWORD nTimeOut);

  /* Shared memory and semaphores (queues). */
  __declspec(dllimport) HANDLE __stdcall CreateFileMappingA(HANDLE hFile, void *lpFileMappingAttributes, DWORD flProtect, DWORD dwMaximumSizeHigh, DWORD dwMaximumSizeLow, const char *lpName);
  __declspec(dllimport) HANDLE __stdcall OpenFileMappingA(DWORD dwDesiredAccess, BOOL bInheritHandle, const char *lpName);
  __declspec(dllimport) PVOID  __stdcall MapViewOfFile(HANDLE hFileMappingObject, DWORD dwDesiredAccess, DWORD dwFileOffsetHigh, DWORD dwFileOffsetLow, DWORD dwNumberOfBytesToMap);
  __declspec(dllimport) BOOL   __stdcall UnmapViewOfFile(PVOID lpBaseAddress);
  __declspec(dllimport) HANDLE __stdcall CreateSemaphoreA(void *lpSemaphoreAttributes, LONG lInitialCount, LONG lMaximumCount, const char *lpName);
  __declspec(dllimport) HANDLE __stdcall OpenSemaphoreA(DWORD dwDesiredAccess, BOOL bInheritHandle, const char *lpName);
  __declspec(dllimport) BOOL   __stdcall ReleaseSemaphore(HANDLE hSemaphore, LONG lReleaseCount, LONG *lpPreviousCount);
  __declspec(dllimport) DWORD  __stdcall GetCurrentProcessId(void);
  __declspec(dllimport) DWORD  __stdcall GetCurrentThreadId(void);
  __declspec(dllimport) LONG  __stdcall InterlockedCompareExchange(
                                 LONG volatile *dest, LONG exch, LONG cmp);

  #define FILE_MAP_ALL_ACCESS 0xF001F

  /* ---------- Error codes used by the client/server ---------- */
  #define ERROR_OPEN_FAILED    110L
  #define ERROR_BROKEN_PIPE    109L
  #define ERROR_ALREADY_EXISTS 183L
  #define ERROR_DUPLICATE_NAME 285

  #define ERROR_QUE_PROC_NOT_OWNED      330L
  #define ERROR_QUE_DUPLICATE       332L
  #define ERROR_QUE_ELEMENT_NOT_EXIST   333L
  #define ERROR_QUE_NO_MEMORY       334L
  #define ERROR_QUE_INVALID_HANDLE  337L
  #define ERROR_QUE_EMPTY           342L
  #define ERROR_QUE_NAME_NOT_EXIST      343L

  /* ---------- DosExecPgm constants & RESULTCODES ---------- */
    #define EXEC_ASYNC          0L
    #define EXEC_ASYNCB         1L
    #define EXEC_SYNC           2L
    #define EXEC_SYNCB          3L
    #define EXEC_LOAD           4L
    #define EXEC_ASYNCRESULT    5L

  /* Legacy name used by F_platform.hpp. */
  #define EXEC_BACKGROUND     EXEC_ASYNCRESULT

  typedef struct _RESULTCODES {
      ULONG codeTerminate;
      ULONG codeResult;
      ULONG pidProcess;
  } RESULTCODES, *PRESULTCODES;

  /* ---------- Minimal STARTUPINFOA/PROCESS_INFORMATION for DosExecPgm ----------
     Layout matches the Win32 ANSI ABI (cb = 68 / 16 bytes on Win32).
     Declared locally so this header does not need <windows.h>, which
     would clash with the OS/2-compatible typedefs above. */
  typedef struct _STARTUPINFOA_LITE {
      DWORD   cb;
      char   *lpReserved;
      char   *lpDesktop;
      char   *lpTitle;
      DWORD   dwX, dwY, dwXSize, dwYSize;
      DWORD   dwXCountChars, dwYCountChars, dwFillAttribute, dwFlags;
      USHORT  wShowWindow, cbReserved2;
      BYTE   *lpReserved2;
      HANDLE  hStdInput, hStdOutput, hStdError;
  } STARTUPINFOA_LITE;

  typedef struct _PROCESS_INFORMATION_LITE {
      HANDLE hProcess, hThread;
      DWORD  dwProcessId, dwThreadId;
  } PROCESS_INFORMATION_LITE;

  #define DETACHED_PROCESS    0x00000008L

  #define DLL_PROCESS_ATTACH  1
  #define DLL_PROCESS_DETACH  0

  __declspec(dllimport) void __stdcall ExitProcess(UINT uExitCode);

  __declspec(dllimport) BOOL __stdcall CreateProcessA(
      const char *lpApplicationName,
      char       *lpCommandLine,
      void       *lpProcessAttributes,
      void       *lpThreadAttributes,
      BOOL        bInheritHandles,
      DWORD       dwCreationFlags,
      void       *lpEnvironment,
      const char *lpCurrentDirectory,
      STARTUPINFOA_LITE        *lpStartupInfo,
      PROCESS_INFORMATION_LITE *lpProcessInformation);

  __declspec(dllimport) DWORD __stdcall WaitForMultipleObjects(DWORD nCount, const HANDLE *lpHandles, BOOL bWaitAll, DWORD dwMilliseconds);
  __declspec(dllimport) DWORD __stdcall WaitForSingleObject(HANDLE hHandle, DWORD dwMilliseconds);
  __declspec(dllimport) BOOL  __stdcall ReleaseMutex(HANDLE hMutex);
  __declspec(dllimport) HANDLE __stdcall CreateThread(void *lpThreadAttributes,
                                                      SIZE_T dwStackSize,
                                                      unsigned long (__stdcall *lpStartAddress)(void *),
                                                      void *lpParameter,
                                                      DWORD dwCreationFlags,
                                                      DWORD *lpThreadId);


    #define CREATE_NEW_CONSOLE  0x00000010L

  __declspec(dllimport) BOOL __stdcall Beep(DWORD dwFreq, DWORD dwDuration);

  __declspec(dllimport) BOOL __stdcall GetExitCodeProcess(HANDLE hProcess, DWORD *lpExitCode);
  /* ---------- Эмуляция OS/2 API ---------- */

  #define CCHMAXPATH   260

    #define INFINITE             0xFFFFFFFFUL
    #define WAIT_OBJECT_0        0x00000000UL
    #define WAIT_ABANDONED       0x00000080UL

#define WAIT_TIMEOUT         0x00000102UL
#define WAIT_FAILED          0xFFFFFFFFUL

  static inline APIRET DosBeep(ULONG freq, ULONG duration)
  {
      Beep(freq, duration);
      return 0;
  }

static inline APIRET DosExecPgm(char *pszFailName, LONG cbFailName,
                                ULONG execFlags,
                                const char *pszArg,
                                const char *pszEnv,
                                PRESULTCODES pResCodes,
                                const char *pszExe)
{
    STARTUPINFOA_LITE        si;
    PROCESS_INFORMATION_LITE pi;
    char szCmd[1024];
    char *p;
    int   n;
    DWORD flags = 0;
    BOOL  wait  = FALSE;

    (void)pszFailName; (void)cbFailName; (void)pszEnv;

    p = (char *)&si;
    for (n = 0; n < (int)sizeof(si); n++) p[n] = 0;
    p = (char *)&pi;
    for (n = 0; n < (int)sizeof(pi); n++) p[n] = 0;
    si.cb = sizeof(si);

    /* Build "exe arg" (pszArg may be NULL or empty). */
    n = 0;
    while (pszExe[n] && n < 1023) { szCmd[n] = pszExe[n]; n++; }
    if (pszArg && *pszArg) {
        szCmd[n++] = ' ';
        while (*pszArg && n < 1023) { szCmd[n++] = *pszArg++; }
    }
    szCmd[n] = 0;

    /* EXEC_ASYNC* -> don't wait, own console (caller wants it visible).
       EXEC_SYNC*  -> wait for completion, inherit parent's console. */
    switch (execFlags) {
    case EXEC_ASYNC:
    case EXEC_ASYNCB:
    case EXEC_ASYNCRESULT:
        flags = CREATE_NEW_CONSOLE;
        wait  = FALSE;
        break;
    case EXEC_SYNC:
    case EXEC_SYNCB:
    case EXEC_LOAD:
    default:
        flags = 0;
        wait  = TRUE;
        break;
    }

    if (!CreateProcessA((const char *)NULL, szCmd, NULL, NULL, FALSE,
                        flags, NULL, (const char *)NULL,
                        &si, &pi))
        return 1;

    if (wait) {
        WaitForSingleObject(pi.hProcess, INFINITE);
        if (pResCodes) {
            DWORD code = 0;
            GetExitCodeProcess(pi.hProcess, &code);
            pResCodes->codeTerminate = code;
            pResCodes->codeResult    = 0;
            pResCodes->pidProcess    = pi.dwProcessId;
        }
    } else if (pResCodes) {
        pResCodes->codeTerminate = 0;
        pResCodes->codeResult    = 0;
        pResCodes->pidProcess    = pi.dwProcessId;
    }

    CloseHandle(pi.hProcess);
    CloseHandle(pi.hThread);
    return 0;
}

/* ======================================================================
   Shared-memory registry (Win32 only)
   ======================================================================
   On Windows the file-mapping NAME is removed from the object namespace
   as soon as the last HANDLE to the object is closed — even if mapped
   views still exist. The object lives until the last view is unmapped,
   but its name is gone, so peer processes calling OpenFileMappingA get
   ERROR_FILE_NOT_FOUND (rc=2).

   The OS/2-compatible DosAllocSharedMem / DosGetNamedSharedMem wrappers
   below MUST keep the file-mapping handle open for the entire lifetime
   of the mapped view. We track {view -> handle} in a small registry so
   that DosFreeMem can close the handle when the view is unmapped.
   ====================================================================== */

#define F_SHMREG_MAX 64
static PVOID  g_shmRegView[F_SHMREG_MAX];
static HANDLE g_shmRegMap [F_SHMREG_MAX];
static int    g_shmRegCount   = 0;
static HANDLE g_shmRegMtx     = NULL;
static LONG   g_shmRegMtxInit = 0;

static void F_ShmRegLock(void)
{
    if (InterlockedCompareExchange(&g_shmRegMtxInit, 1, 0) == 0) {
        g_shmRegMtx = CreateMutexA(NULL, FALSE, NULL);
        g_shmRegMtxInit = 2;
    } else {
        while (g_shmRegMtxInit != 2) Sleep(0);
    }
    if (g_shmRegMtx) WaitForSingleObject(g_shmRegMtx, INFINITE);
}

static void F_ShmRegUnlock(void)
{
    if (g_shmRegMtx) ReleaseMutex(g_shmRegMtx);
}

/*! @brief Register a {view,handle} pair. Returns 0 on success, -1 on
    overflow (registry full). */
static int F_ShmRegAdd(PVOID view, HANDLE hMap)
{
    int rc = -1;
    F_ShmRegLock();
    if (g_shmRegCount < F_SHMREG_MAX) {
        g_shmRegView[g_shmRegCount] = view;
        g_shmRegMap [g_shmRegCount] = hMap;
        g_shmRegCount++;
        rc = 0;
    }
    F_ShmRegUnlock();
    return rc;
}

/*! @brief Remove the {view,handle} pair; return handle (caller closes),
    or NULL if not found (view belongs to VirtualAlloc, not a mapping). */
static HANDLE F_ShmRegTake(PVOID view)
{
    int    i;
    HANDLE h = NULL;
    F_ShmRegLock();
    for (i = 0; i < g_shmRegCount; i++) {
        if (g_shmRegView[i] == view) {
            h = g_shmRegMap[i];
            g_shmRegView[i] = g_shmRegView[g_shmRegCount - 1];
            g_shmRegMap [i] = g_shmRegMap [g_shmRegCount - 1];
            g_shmRegCount--;
            break;
        }
    }
    F_ShmRegUnlock();
    return h;
}

  static inline APIRET DosAllocMem(PVOID *ppv, ULONG cb, ULONG flags) {
      (void)flags;
      *ppv = VirtualAlloc(NULL, cb, MEM_COMMIT, PAGE_READWRITE);
      return (*ppv != NULL) ? 0 : 1;
  }

static inline APIRET DosFreeMem(PVOID pv)
{
    HANDLE h;
    if (!pv) return 1;
    h = F_ShmRegTake(pv);
    if (h) {
        /* pv is a named file-mapping view: unmap + release our handle,
           which destroys the name once both are gone. */
        UnmapViewOfFile(pv);
        CloseHandle(h);
        return 0;
    }
    /* pv was allocated by DosAllocMem -> VirtualAlloc. */
    if (UnmapViewOfFile(pv)) return 0;
    if (VirtualFree(pv, 0, MEM_RELEASE)) return 0;
    return 1;
}

  /*! @brief Translate OS/2 "\SHAREMEM\name" to Win32 "Local\name"
      by replacing backslashes with underscores. */
static inline void dos_shm_name(const char *pszOS2, char *out, int cbMax)
{
    const char *p = pszOS2 ? pszOS2 : "";
    char *o = out;
    int i;
    if (strncmp(p, "\\SHAREMEM\\", 10) == 0) p += 10;
    else if (strncmp(p, "\\sharemem\\", 10) == 0) p += 10;
    else if (*p == '\\') p++;
    memcpy(o, "Local\\", 6);
    o += 6;
    for (i = 0; p[i] && (int)(o - out) < cbMax - 1; i++) {
        *o++ = (p[i] == '\\') ? '_' : p[i];
    }
    *o = 0;
}

static inline APIRET DosAllocSharedMem(PVOID *ppv, const char *pszName,
                                       ULONG cb, ULONG flAttr)
{
    HANDLE hMap;
    PVOID  pView;
    DWORD  err;
    char   localName[300];

    (void)flAttr;
    if (pszName) dos_shm_name(pszName, localName, sizeof(localName));
    hMap = CreateFileMappingA((HANDLE)(long)-1, NULL, PAGE_READWRITE,
                              0, (DWORD)cb,
                              pszName ? localName : NULL);
    err = GetLastError();
    if (!hMap) return (APIRET)err;
    if (pszName && err == ERROR_ALREADY_EXISTS) {
        CloseHandle(hMap);
        *ppv = NULL;
        return ERROR_ALREADY_EXISTS;
    }
    pView = MapViewOfFile(hMap, FILE_MAP_ALL_ACCESS, 0, 0, 0);
    if (!pView) {
        CloseHandle(hMap);
        return (APIRET)GetLastError();
    }
    if (F_ShmRegAdd(pView, hMap) != 0) {
        /* Registry full — fall back to old (buggy) behaviour: name will
           vanish. Should not happen with F_SHMREG_MAX = 64. */
        CloseHandle(hMap);
    }
    *ppv = pView;
    return 0;
}

static inline APIRET DosGetNamedSharedMem(PVOID *ppv, const char *pszName,
                                          ULONG flAttr)
{
    HANDLE hMap;
    PVOID  pView;
    char   localName[300];

    (void)flAttr;
    dos_shm_name(pszName, localName, sizeof(localName));
    hMap = OpenFileMappingA(FILE_MAP_ALL_ACCESS, FALSE, localName);
    if (!hMap) return (APIRET)GetLastError();
    pView = MapViewOfFile(hMap, FILE_MAP_ALL_ACCESS, 0, 0, 0);
    if (!pView) {
        CloseHandle(hMap);
        return (APIRET)GetLastError();
    }
    if (F_ShmRegAdd(pView, hMap) != 0) {
        CloseHandle(hMap);
    }
    *ppv = pView;
    return 0;
}

  static inline APIRET DosQueryModuleHandle(const char *pszName, HMODULE *phmod) {
      *phmod = GetModuleHandleA(pszName);
      return (*phmod != NULL) ? 0 : 1;
  }
  static inline APIRET DosQueryProcAddr(HMODULE hmod, ULONG ord, const char *pszName, PFN *ppfn) {
      *ppfn = (PFN)GetProcAddress(hmod,
                                  pszName ? pszName : (const char *)(ULONG)ord);
      return (*ppfn != 0) ? 0 : 1;
  }
  static inline APIRET DosLoadModule(const char *pszFailName, ULONG cbFailName,
                                     const char *pszModName, HMODULE *phmod) {
      (void)pszFailName; (void)cbFailName;
      *phmod = LoadLibraryA(pszModName);
      return (*phmod != NULL) ? 0 : 1;
  }
  static inline APIRET DosFreeModule(HMODULE hmod) {
      return FreeLibrary(hmod) ? 0 : 1;
  }
  static inline APIRET DosScanEnv(const char *pszName, char **ppszValue) {
      static char szBuf[1024];
      DWORD dwLen = GetEnvironmentVariableA(pszName, szBuf, sizeof(szBuf));
      if (dwLen == 0 || dwLen >= sizeof(szBuf)) {
          *ppszValue = 0;
          return 1;
      }
      *ppszValue = szBuf;
      return 0;
  }


  static inline APIRET DosSearchPath(ULONG ulFlags, const char *pszPath,
               const char *pszFilename, unsigned char *pBuf, ULONG cbBuf) 
  {
      char *pszPathValue = NULL;
      DWORD dwLen;
      (void)ulFlags;
      if (ulFlags & SEARCH_ENVIRONMENT) {
          if (DosScanEnv(pszPath, &pszPathValue) != 0 || pszPathValue == NULL)
              return 1;
      }
      dwLen = SearchPathA(pszPathValue, pszFilename, NULL, cbBuf, (char *)pBuf, NULL);
      if (dwLen == 0) return 1;
      return 0;
  }

  static inline APIRET DosSleep(ULONG msec) {
      Sleep(msec);
      return 0;
  }

  /* ---------- Thread handle emulation for DosWaitThread ----------
     _beginthread() on Win32 Watcom returns a thread HANDLE cast to
     int; on OS/2 it returns a TID. Callers treat the two opaquely
     and only pass them to DosWaitThread(). */
  typedef ULONG TID;
  typedef TID  *PTID;

  #define DCWW_WAIT     0
  #define DCWW_NOWAIT   1

  static inline APIRET DosWaitThread(PTID ptid, ULONG option) {
      (void)option;
      WaitForSingleObject((HANDLE)(*ptid), INFINITE);
      return 0;
  }

  static inline APIRET DosCreateMutexSem(const char *pszName, HMTX *phmtx,
                                         ULONG flAttr, BOOL fState) {
      HANDLE h;
      DWORD  err;

      (void)flAttr;
      h   = CreateMutexA(NULL, fState ? TRUE : FALSE, pszName);
      err = GetLastError();
      if (!h) return (APIRET)err;
      if (pszName && err == ERROR_ALREADY_EXISTS) {
          CloseHandle(h);
          return ERROR_ALREADY_EXISTS;
      }
      *phmtx = (HMTX)h;
      return 0;
  }
  static inline APIRET DosOpenMutexSem(const char *pszName, HMTX *phmtx) {
      *phmtx = OpenMutexA(SYNCHRONIZE | MUTEX_MODIFY_STATE, FALSE, pszName);
      return (*phmtx != NULL) ? 0 : 1;
  }
  static inline APIRET DosCloseMutexSem(HMTX hmtx) {
      return CloseHandle(hmtx) ? 0 : 1;
  }


  /* ---------- Thread-local storage (Win32) ---------- */
   #define TLS_OUT_OF_INDEXES  ((DWORD)0xFFFFFFFF)
  __declspec(dllimport) DWORD __stdcall TlsAlloc(void);
  __declspec(dllimport) PVOID __stdcall TlsGetValue(DWORD dwTlsIndex);
  __declspec(dllimport) BOOL  __stdcall TlsSetValue(DWORD dwTlsIndex, PVOID lpTlsValue);
  __declspec(dllimport) BOOL  __stdcall TlsFree(DWORD dwTlsIndex);
	
  /* ---------- TIB/TIB2/PIB + DosGetInfoBlocks (Win32, TLS-backed) ---------- */

  typedef struct _TIB2 { ULONG tib2_ultid; } TIB2, *PTIB2;
  typedef struct _TIB  { PTIB2 tib_ptib2; }  TIB,  *PTIB;
  typedef struct _PIB  { ULONG pib_ulpid; }  PIB,  *PPIB;

  static inline APIRET DosGetInfoBlocks(PTIB *pptib, PPIB *pppib)
  {
      static DWORD s_tls = TLS_OUT_OF_INDEXES;
      TIB *pTib;
      TIB2 *pTib2;
      PIB *pPib;
      DWORD idx;

      if (s_tls == TLS_OUT_OF_INDEXES) {
          DWORD ni = TlsAlloc();
          if (ni == TLS_OUT_OF_INDEXES) return 1;
          s_tls = ni;
      }
      idx = s_tls;

      pTib = (TIB *)TlsGetValue(idx);
      if (!pTib) {
          BYTE *b = (BYTE *)VirtualAlloc(NULL,
                          sizeof(TIB) + sizeof(TIB2) + sizeof(PIB),
                          MEM_COMMIT, PAGE_READWRITE);
          if (!b) return 1;
          pTib  = (TIB *)b;
          pTib2 = (TIB2 *)(b + sizeof(TIB));
          pPib  = (PIB  *)(b + sizeof(TIB) + sizeof(TIB2));
          pTib->tib_ptib2 = pTib2;
          TlsSetValue(idx, pTib);
      } else {
          pTib2 = pTib->tib_ptib2;
          pPib  = (PIB *)((BYTE *)pTib + sizeof(TIB) + sizeof(TIB2));
      }

      pTib2->tib2_ultid = (ULONG)GetCurrentThreadId();
      pPib->pib_ulpid   = (ULONG)GetCurrentProcessId();

      if (pptib) *pptib = pTib;
      if (pppib) *pppib = pPib;
      return 0;
  }

  /* ---------- Структуры ---------- */
  typedef struct _POINTL { LONG x; LONG y; } POINTL, *PPOINTL;
  typedef struct _POINTS { SHORT x; SHORT y; } POINTS, *PPOINTS;
  typedef struct _SIZEL { LONG cx; LONG cy; } SIZEL, *PSIZEL;
  typedef struct _SIZEF { FIXED cx; FIXED cy; } SIZEF, *PSIZEF;
  typedef struct _RECTL { LONG xLeft; LONG yBottom; LONG xRight; LONG yTop; } RECTL, *PRECTL;
  typedef struct _MATRIXLF { FIXED fxM11; FIXED fxM12; LONG lM13; FIXED fxM21; FIXED fxM22; LONG lM23; LONG lM31; LONG lM32; LONG lM33; } MATRIXLF, *PMATRIXLF;
  typedef struct _ARCPARAMS { LONG lP; LONG lQ; LONG lR; LONG lS; } ARCPARAMS, *PARCPARAMS;
  typedef struct _GRADIENTL { LONG x; LONG y; } GRADIENTL, *PGRADIENTL;

  typedef struct _RGB { BYTE bBlue; BYTE bGreen; BYTE bRed; BYTE fcOptions; } RGB, *PRGB;
  typedef RGB RGB2, *PRGB2;

  typedef struct _BITMAPINFOHEADER {
      ULONG cbFix, cx, cy; USHORT cPlanes, cBitCount;
  } BITMAPINFOHEADER, *PBITMAPINFOHEADER;

  typedef struct _BITMAPINFOHEADER2 {
      ULONG cbFix, cx, cy; USHORT cPlanes, cBitCount;
      ULONG ulCompression, cbImage, cxResolution, cyResolution, cclrUsed, cclrImportant;
      USHORT usUnits, usReserved, usRecording, usRendering;
      ULONG cSize1, cSize2, ulColorEncoding, ulIdentifier;
  } BITMAPINFOHEADER2, *PBITMAPINFOHEADER2;

  /* Плоские: поля заголовка доступны напрямую (pInfo->cbFix) */
  typedef struct _BITMAPINFO {
      ULONG cbFix, cx, cy; USHORT cPlanes, cBitCount; RGB argbColor[1];
  } BITMAPINFO, *PBITMAPINFO;

  typedef struct _BITMAPINFO2 {
      ULONG cbFix, cx, cy; USHORT cPlanes, cBitCount;
      ULONG ulCompression, cbImage, cxResolution, cyResolution, cclrUsed, cclrImportant;
      USHORT usUnits, usReserved, usRecording, usRendering;
      ULONG cSize1, cSize2, ulColorEncoding, ulIdentifier;
      RGB2 argbColor[1];
  } BITMAPINFO2, *PBITMAPINFO2;

  typedef struct _FATTRS { USHORT usRecordLength, fsSelection; LONG lMatch; CHAR szFacename[32]; USHORT idRegistry, usCodePage; LONG lMaxBaselineExt, lAveCharWidth; } FATTRS, *PFATTRS;
  typedef struct _FONTMETRICS { CHAR szFamilyname[32], szFacename[32]; USHORT usCodepage, usWeight, usWidth; } FONTMETRICS, *PFONTMETRICS;
  typedef struct _KERNINGPAIRS { SHORT sFirstChar, sSecondChar; LONG lKerningAmount; } KERNINGPAIRS, *PKERNINGPAIRS;
  typedef struct _FACENAMEDESC { USHORT usSize, usWeightClass, usWidthClass, usReserved; ULONG flOptions; } FACENAMEDESC, *PFACENAMEDESC;
  typedef struct _RASTERIZERCAPS { ULONG cb, ulAvailFlags, ulEnabledFlags; } RASTERIZERCAPS, *PRASTERIZERCAPS;
  typedef struct _POLYGON { ULONG ulPoints; PPOINTL aPointl; } POLYGON, *PPOLYGON;
  typedef struct _POLYSET { ULONG ulPolys; POLYGON aPolygon[1]; } POLYSET, *PPOLYSET;
  typedef struct _RGNRECT { ULONG ircStart, crc, crcReturned, ulDirection; } RGNRECT, *PRGNRECT;
  typedef CHAR FFDESCS[2][32];
  typedef FFDESCS *PFFDESCS;
  typedef struct _QMSG { HWND hwnd; ULONG msg; MPARAM mp1, mp2; ULONG time; POINTL ptl; } QMSG, *PQMSG;

  typedef PSZ *PDEVOPENDATA;                          /* user-provided */

  typedef struct _DRIVDATA {
      LONG cb;
      LONG lVersion;
      CHAR szDeviceName[32];
      CHAR abGeneralData[1];
  } DRIVDATA, *PDRIVDATA;

  typedef struct _HCINFO {
      CHAR szFormname[32];
      LONG cx;
      LONG cy;
      LONG xLeftClip;
      LONG yBottomClip;
      LONG xRightClip;
      LONG yTopClip;
      LONG xPels;
      LONG yPels;
      LONG flAttributes;
  } HCINFO, *PHCINFO;

  typedef CHAR STR16[16], *PSTR16;
  typedef CHAR STR32[32], *PSTR32;
  typedef CHAR STR64[64], *PSTR64;

  /* ---------- GPI foreground bundles ---------- */
typedef struct _IMAGEBUNDLE {
    LONG   lColor;
    LONG   lBackColor;
    USHORT usMixMode;
    USHORT usBackMixMode;
} IMAGEBUNDLE, *PIMAGEBUNDLE;

  typedef struct _LINEBUNDLE {
      LONG   lColor;
      LONG   lBackColor;
      USHORT usMixMode;
      USHORT usBackMixMode;
      FIXED  fxWidth;
      LONG   lGeomWidth;
      USHORT usType;
      USHORT usEnd;
      USHORT usJoin;
      USHORT usReserved;
  } LINEBUNDLE, *PLINEBUNDLE;

  typedef struct _CHARBUNDLE {
      LONG   lColor;
      LONG   lBackColor;
      USHORT usMixMode;
      USHORT usBackMixMode;
      USHORT usSet;
      USHORT usPrecision;
      SIZEF  sizfxCell;
      POINTL ptlAngle;
      POINTL ptlShear;
      USHORT usDirection;
      USHORT usTextAlign;
      FIXED  fxExtra;
      FIXED  fxBreakExtra;
  } CHARBUNDLE, *PCHARBUNDLE;

  typedef struct _MARKERBUNDLE {
      LONG   lColor;
      LONG   lBackColor;
      USHORT usMixMode;
      USHORT usBackMixMode;
      USHORT usSet;
      USHORT usSymbol;
      SIZEF  sizfxCell;
  } MARKERBUNDLE, *PMARKERBUNDLE;

  typedef struct _AREABUNDLE {
      LONG   lColor;
      LONG   lBackColor;
      USHORT usMixMode;
      USHORT usBackMixMode;
      USHORT usSet;
      USHORT usSymbol;
      POINTL ptlRefPoint;
  } AREABUNDLE, *PAREABUNDLE;

  /* ---------- Primitive selectors, masks, flags ---------- */
  #define PRIM_LINE      1L
  #define PRIM_CHAR      2L
  #define PRIM_MARKER    3L
  #define PRIM_AREA      4L
  #define PRIM_IMAGE     5L

  #define LBB_COLOR          0x0001L
  #define LBB_BACK_COLOR     0x0002L
  #define LBB_MIX_MODE       0x0004L
  #define LBB_BACK_MIX_MODE  0x0008L
  #define LBB_WIDTH          0x0010L
  #define LBB_GEOM_WIDTH     0x0020L
  #define LBB_TYPE           0x0040L
  #define LBB_END            0x0080L
  #define LBB_JOIN           0x0100L

  #define CBB_COLOR          0x0001L
  #define CBB_BACK_COLOR     0x0002L
  #define CBB_MIX_MODE       0x0004L
  #define CBB_BACK_MIX_MODE  0x0008L
  #define CBB_SET            0x0010L
  #define CBB_MODE           0x0020L
  #define CBB_BOX            0x0040L
  #define CBB_ANGLE          0x0080L
  #define CBB_SHEAR          0x0100L
  #define CBB_DIRECTION      0x0200L
  #define CBB_TEXT_ALIGN     0x0400L
  #define CBB_EXTRA          0x0800L
  #define CBB_BREAK_EXTRA    0x1000L

  #define MBB_COLOR          0x0001L
  #define MBB_BACK_COLOR     0x0002L
  #define MBB_MIX_MODE       0x0004L
  #define MBB_BACK_MIX_MODE  0x0008L
  #define MBB_SET            0x0010L
  #define MBB_SYMBOL         0x0020L
  #define MBB_BOX            0x0040L

  #define ABB_COLOR          0x0001L
  #define ABB_BACK_COLOR     0x0002L
  #define ABB_MIX_MODE       0x0004L
  #define ABB_BACK_MIX_MODE  0x0008L
  #define ABB_SET            0x0010L
  #define ABB_SYMBOL         0x0020L
  #define ABB_REF_POINT      0x0040L


  #define IBB_COLOR                  0x0001L
  #define IBB_BACK_COLOR             0x0002L
  #define IBB_MIX_MODE               0x0004L
  #define IBB_BACK_MIX_MODE          0x0008L

  #define CHS_CLIP           0x0010L

  /* ==================================================================
     Прототипы Gpi* (для gpi16*.c). Пропущены GpiBeginElement /
     GpiQueryElementType / GpiElement: они объявлены в pmgpi16.c с
     PSZ (non-const), дубликат с PCSZ вызвал бы конфликт типов.
     ================================================================== */

  /* GPICONTROL */
  HPS   APIENTRY GpiCreatePS(HAB hab, HDC hdc, PSIZEL psizlSize, ULONG flOptions);
  BOOL  APIENTRY GpiDestroyPS(HPS hps);
  BOOL  APIENTRY GpiAssociate(HPS hps, HDC hdc);
  BOOL  APIENTRY GpiRestorePS(HPS hps, LONG lPSid);
  LONG  APIENTRY GpiSavePS(HPS hps);
  BOOL  APIENTRY GpiErase(HPS hps);
  HDC   APIENTRY GpiQueryDevice(HPS hps);
  BOOL  APIENTRY GpiResetPS(HPS hps, ULONG flOptions);
  BOOL  APIENTRY GpiSetPS(HPS hps, PSIZEL psizlsize, ULONG flOptions);
  ULONG APIENTRY GpiQueryPS(HPS hps, PSIZEL psizlSize);
  LONG  APIENTRY GpiErrorSegmentData(HPS hps, PLONG plSegment, PLONG plContext);
  LONG  APIENTRY GpiQueryDrawControl(HPS hps, LONG lControl);
  BOOL  APIENTRY GpiSetDrawControl(HPS hps, LONG lControl, LONG lValue);
  LONG  APIENTRY GpiQueryDrawingMode(HPS hps);
  BOOL  APIENTRY GpiSetDrawingMode(HPS hps, LONG lMode);
  LONG  APIENTRY GpiQueryStopDraw(HPS hps);
  BOOL  APIENTRY GpiSetStopDraw(HPS hps, LONG lValue);

  /* GPICORRELATION */
  LONG  APIENTRY GpiCorrelateChain(HPS hps, LONG lType, PPOINTL pptlPick, LONG lMaxHits, LONG lMaxDepth, PLONG pl2);
  BOOL  APIENTRY GpiQueryTag(HPS hps, PLONG plTag);
  BOOL  APIENTRY GpiSetTag(HPS hps, LONG lTag);
  BOOL  APIENTRY GpiQueryPickApertureSize(HPS hps, PSIZEL psizlSize);
  BOOL  APIENTRY GpiSetPickApertureSize(HPS hps, LONG lOptions, PSIZEL psizlSize);
  BOOL  APIENTRY GpiQueryPickAperturePosition(HPS hps, PPOINTL pptlPoint);
  BOOL  APIENTRY GpiSetPickAperturePosition(HPS hps, PPOINTL pptlPick);
  BOOL  APIENTRY GpiQueryBoundaryData(HPS hps, PRECTL prclBoundary);
  BOOL  APIENTRY GpiResetBoundaryData(HPS hps);
  LONG  APIENTRY GpiCorrelateFrom(HPS hps, LONG lFirstSegment, LONG lLastSegment, LONG lType, PPOINTL pptlPick, LONG lMaxHits, LONG lMaxDepth, PLONG plSegTag);
  LONG  APIENTRY GpiCorrelateSegment(HPS hps, LONG lSegment, LONG lType, PPOINTL pptlPick, LONG lMaxHits, LONG lMaxDepth, PLONG alSegTag);

  /* GPISEGMENTS */
  BOOL  APIENTRY GpiOpenSegment(HPS hps, LONG lSegment);
  BOOL  APIENTRY GpiCloseSegment(HPS hps);
  BOOL  APIENTRY GpiDeleteSegment(HPS hps, LONG lSegid);
  LONG  APIENTRY GpiQueryInitialSegmentAttrs(HPS hps, LONG lAttribute);
  BOOL  APIENTRY GpiSetInitialSegmentAttrs(HPS hps, LONG lAttribute, LONG lValue);
  LONG  APIENTRY GpiQuerySegmentAttrs(HPS hps, LONG lSegid, LONG lAttribute);
  BOOL  APIENTRY GpiSetSegmentAttrs(HPS hps, LONG lSegid, LONG lAttribute, LONG lValue);
  LONG  APIENTRY GpiQuerySegmentPriority(HPS hps, LONG lRefSegid, LONG lOrder);
  BOOL  APIENTRY GpiSetSegmentPriority(HPS hps, LONG lSegid, LONG lRefSegid, LONG lOrder);
  BOOL  APIENTRY GpiDeleteSegments(HPS hps, LONG lFirstSegment, LONG lLastSegment);
  LONG  APIENTRY GpiQuerySegmentNames(HPS hps, LONG lFirstSegid, LONG lLastSegid, LONG lMax, PLONG alSegids);
  LONG  APIENTRY GpiGetData(HPS hps, LONG lSegid, PLONG plOffset, LONG lFormat, LONG lLength, PBYTE pbData);
  LONG  APIENTRY GpiPutData(HPS hps, LONG lFormat, PLONG plCount, PBYTE pbData);
  BOOL  APIENTRY GpiDrawChain(HPS hps);
  BOOL  APIENTRY GpiDrawFrom(HPS hps, LONG lFirstSegment, LONG lLastSegment);
  BOOL  APIENTRY GpiDrawSegment(HPS hps, LONG lSegment);
  BOOL  APIENTRY GpiDrawDynamics(HPS hps);
  BOOL  APIENTRY GpiRemoveDynamics(HPS hps, LONG lFirstSegid, LONG lLastSegid);

  /* GPISEGEDITING */
  LONG  APIENTRY GpiQueryEditMode(HPS hps);
  BOOL  APIENTRY GpiSetEditMode(HPS hps, LONG lMode);
  LONG  APIENTRY GpiQueryElementPointer(HPS hps);
  BOOL  APIENTRY GpiSetElementPointer(HPS hps, LONG lElement);
  BOOL  APIENTRY GpiOffsetElementPointer(HPS hps, LONG loffset);
  BOOL  APIENTRY GpiDeleteElement(HPS hps);
  BOOL  APIENTRY GpiDeleteElementRange(HPS hps, LONG lFirstElement, LONG lLastElement);
  BOOL  APIENTRY GpiLabel(HPS hps, LONG lLabel);
  BOOL  APIENTRY GpiDeleteElementsBetweenLabels(HPS hps, LONG lFirstLabel, LONG lLastLabel);
  BOOL  APIENTRY GpiSetElementPointerAtLabel(HPS hps, LONG lLabel);
  LONG  APIENTRY GpiQueryElement(HPS hps, LONG lOff, LONG lMaxLength, PBYTE pbData);
  BOOL  APIENTRY GpiEndElement(HPS hps);

  /* GPITRANSFORMS */
  BOOL  APIENTRY GpiQuerySegmentTransformMatrix(HPS hps, LONG lSegid, LONG lCount, PMATRIXLF pmatlfArray);
  BOOL  APIENTRY GpiSetSegmentTransformMatrix(HPS hps, LONG lSegid, LONG lCount, PMATRIXLF pmatlfarray, LONG lOptions);
  BOOL  APIENTRY GpiConvert(HPS hps, LONG lSrc, LONG lTarg, LONG lCount, PPOINTL aptlPoints);
  BOOL  APIENTRY GpiConvertWithMatrix(HPS hps, LONG lCountp, PPOINTL aptlPoints, LONG lCount, PMATRIXLF pmatlfArray);
  BOOL  APIENTRY GpiQueryModelTransformMatrix(HPS hps, LONG lCount, PMATRIXLF pmatlfArray);
  BOOL  APIENTRY GpiSetModelTransformMatrix(HPS hps, LONG lCount, PMATRIXLF pmatlfArray, LONG lOptions);
  LONG  APIENTRY GpiCallSegmentMatrix(HPS hps, LONG lSegment, LONG lCount, PMATRIXLF pmatlfArray, LONG lOptions);
  BOOL  APIENTRY GpiQueryDefaultViewMatrix(HPS hps, LONG lCount, PMATRIXLF pmatlfArray);
  BOOL  APIENTRY GpiSetDefaultViewMatrix(HPS hps, LONG lCount, PMATRIXLF pmatlfarray, LONG lOptions);
  BOOL  APIENTRY GpiQueryPageViewport(HPS hps, PRECTL prclViewport);
  BOOL  APIENTRY GpiSetPageViewport(HPS hps, PRECTL prclViewport);
  BOOL  APIENTRY GpiQueryViewingTransformMatrix(HPS hps, LONG lCount, PMATRIXLF pmatlfArray);
  BOOL  APIENTRY GpiSetViewingTransformMatrix(HPS hps, LONG lCount, PMATRIXLF pmatlfArray, LONG lOptions);
  BOOL  APIENTRY GpiTranslate(HPS hps, PMATRIXLF pmatlf, LONG lOptions, PPOINTL pptl);
  BOOL  APIENTRY GpiScale(HPS hps, PMATRIXLF pmatlf, LONG lOptions, PFIXED afx, PPOINTL pptl);
  BOOL  APIENTRY GpiRotate(HPS hps, PMATRIXLF pmatlf, LONG lOptions, FIXED fxAngle, PPOINTL pptl);
  BOOL  APIENTRY GpiSetGraphicsField(HPS hps, PRECTL prclField);
  BOOL  APIENTRY GpiQueryGraphicsField(HPS hps, PRECTL prclField);
  BOOL  APIENTRY GpiSetViewingLimits(HPS hps, PRECTL prclLimits);
  BOOL  APIENTRY GpiQueryViewingLimits(HPS hps, PRECTL prclLimits);

  /* GPIPATHS */
  BOOL  APIENTRY GpiBeginPath(HPS hps, LONG lPath);
  BOOL  APIENTRY GpiEndPath(HPS hps);
  BOOL  APIENTRY GpiCloseFigure(HPS hps);
  BOOL  APIENTRY GpiModifyPath(HPS hps, LONG lPath, LONG lMode);
  LONG  APIENTRY GpiFillPath(HPS hps, LONG lPath, LONG lOptions);
  BOOL  APIENTRY GpiSetClipPath(HPS hps, LONG lPath, LONG lOptions);
  LONG  APIENTRY GpiOutlinePath(HPS hps, LONG lPath, LONG lOptions);
  HRGN  APIENTRY GpiPathToRegion(HPS hps, LONG lPath, LONG lOptions);
  LONG  APIENTRY GpiStrokePath(HPS hps, LONG lPath, ULONG flOptions);

  /* GPILOGCOLORTABLE */
  BOOL  APIENTRY GpiCreateLogColorTable(HPS hps, ULONG flOptions, LONG lFormat, LONG lStart, LONG lCount, PLONG alTable);
  BOOL  APIENTRY GpiQueryColorData(HPS hps, LONG lCount, PLONG alArray);
  LONG  APIENTRY GpiQueryLogColorTable(HPS hps, ULONG flOptions, LONG lStart, LONG lCount, PLONG alArray);
  LONG  APIENTRY GpiQueryRealColors(HPS hps, ULONG flOptions, LONG lStart, LONG lCount, PLONG alColors);
  LONG  APIENTRY GpiQueryNearestColor(HPS hps, ULONG flOptions, LONG lRgbIn);
  LONG  APIENTRY GpiQueryColorIndex(HPS hps, ULONG flOptions, LONG lRgbColor);
  LONG  APIENTRY GpiQueryRGBColor(HPS hps, ULONG flOptions, LONG lColorIndex);
  HPAL  APIENTRY GpiCreatePalette(HAB hab, ULONG flOptions, ULONG ulFormat, ULONG ulCount, PULONG aulTable);
  BOOL  APIENTRY GpiDeletePalette(HPAL hpal);
  HPAL  APIENTRY GpiSelectPalette(HPS hps, HPAL hpal);
  LONG  APIENTRY GpiAnimatePalette(HPAL hpal, ULONG ulFormat, ULONG ulStart, ULONG ulCount, PULONG aulTable);
  BOOL  APIENTRY GpiSetPaletteEntries(HPAL hpal, ULONG ulFormat, ULONG ulStart, ULONG ulCount, PULONG aulTable);
  HPAL  APIENTRY GpiQueryPalette(HPS hps);
  LONG  APIENTRY GpiQueryPaletteInfo(HPAL hpal, HPS hps, ULONG flOptions, ULONG ulStart, ULONG ulCount, PULONG aulArray);
  ULONG APIENTRY GpiResizePalette(HPAL hpal, ULONG newsize);
  LONG  APIENTRY GpiQueryNearestPaletteIndex(HPAL hpal, ULONG color);

  /* GPIPRIMITIVES */
  BOOL  APIENTRY GpiSetColor(HPS hps, LONG lColor);
  LONG  APIENTRY GpiQueryColor(HPS hps);
  LONG  APIENTRY GpiBox(HPS hps, LONG lControl, PPOINTL pptlPoint, LONG lHRound, LONG lVRound);
  BOOL  APIENTRY GpiMove(HPS hps, PPOINTL pptlPoint);
  LONG  APIENTRY GpiLine(HPS hps, PPOINTL pptlEndPoint);
  LONG  APIENTRY GpiPolyLine(HPS hps, LONG lCount, PPOINTL aptlPoints);
  LONG  APIENTRY GpiPolyLineDisjoint(HPS hps, LONG lCount, PPOINTL aptlPoints);
  BOOL  APIENTRY GpiSetPattern(HPS hps, LONG lPatternSymbol);
  LONG  APIENTRY GpiQueryPattern(HPS hps);
  BOOL  APIENTRY GpiBeginArea(HPS hps, ULONG flOptions);
  LONG  APIENTRY GpiEndArea(HPS hps);
  LONG  APIENTRY GpiCharString(HPS hps, LONG lCount, PCH pchString);
  LONG  APIENTRY GpiCharStringAt(HPS hps, PPOINTL pptlPoint, LONG lCount, PCH pchString);
  BOOL  APIENTRY GpiSetAttrMode(HPS hps, LONG lMode);
  LONG  APIENTRY GpiQueryAttrMode(HPS hps);
  BOOL  APIENTRY GpiSetAttrs(HPS hps, LONG lPrimType, ULONG flAttrMask, ULONG flDefMask, PBUNDLE ppbunAttrs);
  LONG  APIENTRY GpiQueryAttrs(HPS hps, LONG lPrimType, ULONG flAttrMask, PBUNDLE ppbunAttrs);
  BOOL  APIENTRY GpiSetBackColor(HPS hps, LONG lColor);
  LONG  APIENTRY GpiQueryBackColor(HPS hps);
  BOOL  APIENTRY GpiSetMix(HPS hps, LONG lMixMode);
  LONG  APIENTRY GpiQueryMix(HPS hps);
  BOOL  APIENTRY GpiSetBackMix(HPS hps, LONG lMixMode);
  LONG  APIENTRY GpiQueryBackMix(HPS hps);
  BOOL  APIENTRY GpiSetLineType(HPS hps, LONG lLineType);
  LONG  APIENTRY GpiQueryLineType(HPS hps);
  BOOL  APIENTRY GpiSetLineWidth(HPS hps, FIXED fxLineWidth);
  FIXED APIENTRY GpiQueryLineWidth(HPS hps);
  BOOL  APIENTRY GpiSetLineWidthGeom(HPS hps, LONG lLineWidth);
  LONG  APIENTRY GpiQueryLineWidthGeom(HPS hps);
  BOOL  APIENTRY GpiSetLineEnd(HPS hps, LONG lLineEnd);
  LONG  APIENTRY GpiQueryLineEnd(HPS hps);
  BOOL  APIENTRY GpiSetLineJoin(HPS hps, LONG lLineJoin);
  LONG  APIENTRY GpiQueryLineJoin(HPS hps);
  BOOL  APIENTRY GpiSetCurrentPosition(HPS hps, PPOINTL pptlPoint);
  BOOL  APIENTRY GpiQueryCurrentPosition(HPS hps, PPOINTL pptlPoint);
  BOOL  APIENTRY GpiSetArcParams(HPS hps, PARCPARAMS parcpArcParams);
  BOOL  APIENTRY GpiQueryArcParams(HPS hps, PARCPARAMS parcpArcParams);
  LONG  APIENTRY GpiPointArc(HPS hps, PPOINTL pptl2);
  LONG  APIENTRY GpiFullArc(HPS hps, LONG lControl, FIXED fxMultiplier);
  LONG  APIENTRY GpiPartialArc(HPS hps, PPOINTL pptlCenter, FIXED fxMultiplier, FIXED fxStartAngle, FIXED fxSweepAngle);
  LONG  APIENTRY GpiOval(HPS hps, PPOINTL aptlPoints, FIXED fxStartAngle, FIXED fxSweepAngle, ULONG ulOptions);
  LONG  APIENTRY GpiPolyFillet(HPS hps, LONG lCount, PPOINTL aptlPoints);
  LONG  APIENTRY GpiPolySpline(HPS hps, LONG lCount, PPOINTL aptlPoints);
  LONG  APIENTRY GpiPolyFilletSharp(HPS hps, LONG lCount, PPOINTL aptlPoints, PFIXED afxPoints);
  BOOL  APIENTRY GpiSetPatternSet(HPS hps, LONG lSet);
  LONG  APIENTRY GpiQueryPatternSet(HPS hps);
  BOOL  APIENTRY GpiSetPatternRefPoint(HPS hps, PPOINTL pptlRefPoint);
  BOOL  APIENTRY GpiQueryPatternRefPoint(HPS hps, PPOINTL pptlRefPoint);
  BOOL  APIENTRY GpiQueryCharStringPos(HPS hps, ULONG flOptions, LONG lCount, PCH pchString, PLONG alXincrements, PPOINTL aptlPositions);
  BOOL  APIENTRY GpiQueryCharStringPosAt(HPS hps, PPOINTL pptlStart, ULONG flOptions, LONG lCount, PCH pchString, PLONG alXincrements, PPOINTL aptlPositions);
  LONG  APIENTRY GpiQueryTabbedTextExtent(HPS hps, LONG lCount, PCH pchString, LONG lTabCount, PULONG puTabStops);
  BOOL  APIENTRY GpiQueryTextBox(HPS hps, LONG lCount1, PCH pchString, LONG lCount2, PPOINTL aptlPoints);
  BOOL  APIENTRY GpiQueryDefCharBox(HPS hps, PSIZEL psizlSize);
  BOOL  APIENTRY GpiSetCharSet(HPS hps, LONG llcid);
  LONG  APIENTRY GpiQueryCharSet(HPS hps);
  BOOL  APIENTRY GpiSetCharBox(HPS hps, PSIZEF psizfxBox);
  BOOL  APIENTRY GpiQueryCharBox(HPS hps, PSIZEF psizfxSize);
  BOOL  APIENTRY GpiSetCharAngle(HPS hps, PGRADIENTL pgradlAngle);
  BOOL  APIENTRY GpiQueryCharAngle(HPS hps, PGRADIENTL pgradlAngle);
  BOOL  APIENTRY GpiSetCharShear(HPS hps, PPOINTL pptlAngle);
  BOOL  APIENTRY GpiQueryCharShear(HPS hps, PPOINTL pptlShear);
  BOOL  APIENTRY GpiSetCharDirection(HPS hps, LONG lDirection);
  LONG  APIENTRY GpiQueryCharDirection(HPS hps);
  BOOL  APIENTRY GpiSetCharMode(HPS hps, LONG lMode);
  LONG  APIENTRY GpiQueryCharMode(HPS hps);
  BOOL  APIENTRY GpiSetTextAlignment(HPS hps, LONG lHoriz, LONG lVert);
  BOOL  APIENTRY GpiQueryTextAlignment(HPS hps, PLONG plHoriz, PLONG plVert);
  LONG  APIENTRY GpiCharStringPos(HPS hps, PRECTL prclRect, ULONG flOptions, LONG lCount, PCH pchString, PLONG alAdx);
  LONG  APIENTRY GpiTabbedCharStringAt(HPS hps, PPOINTL pPtStart, PRECTL prclRect, ULONG flOptions, LONG lCount, PCH pchString, LONG lTabCount, PULONG puTabStops, LONG lTabOrigin);
  LONG  APIENTRY GpiCharStringPosAt(HPS hps, PPOINTL pptlStart, PRECTL prclRect, ULONG flOptions, LONG lCount, PCH pchString, PLONG alAdx);
  BOOL  APIENTRY GpiSetCharExtra(HPS hps, FIXED Extra);
  BOOL  APIENTRY GpiSetCharBreakExtra(HPS hps, FIXED BreakExtra);
  BOOL  APIENTRY GpiQueryCharExtra(HPS hps, PFIXED Extra);
  BOOL  APIENTRY GpiQueryCharBreakExtra(HPS hps, PFIXED BreakExtra);
  LONG  APIENTRY GpiMarker(HPS hps, PPOINTL pptlPoint);
  LONG  APIENTRY GpiPolyMarker(HPS hps, LONG lCount, PPOINTL aptlPoints);
  BOOL  APIENTRY GpiSetMarker(HPS hps, LONG lSymbol);
  BOOL  APIENTRY GpiSetMarkerBox(HPS hps, PSIZEF psizfxSize);
  BOOL  APIENTRY GpiSetMarkerSet(HPS hps, LONG lSet);
  LONG  APIENTRY GpiQueryMarker(HPS hps);
  BOOL  APIENTRY GpiQueryMarkerBox(HPS hps, PSIZEF psizfxSize);
  LONG  APIENTRY GpiQueryMarkerSet(HPS hps);
  LONG  APIENTRY GpiImage(HPS hps, LONG lFormat, PSIZEL psizlImageSize, LONG lLength, PBYTE pbData);
  BOOL  APIENTRY GpiPop(HPS hps, LONG lCount);
  LONG  APIENTRY GpiPtVisible(HPS hps, PPOINTL pptlPoint);
  LONG  APIENTRY GpiRectVisible(HPS hps, PRECTL prclRectangle);
  BOOL  APIENTRY GpiComment(HPS hps, LONG lLength, PBYTE pbData);

  /* GPILCIDS */
  BOOL  APIENTRY GpiQueryRasterizerCaps(PRASTERIZERCAPS pCaps);
  LONG  APIENTRY GpiCreateLogFont(HPS hps, PSTR8 pName, LONG lLcid, PFATTRS pfatAttrs);
  BOOL  APIENTRY GpiDeleteSetId(HPS hps, LONG lLcid);
  BOOL  APIENTRY GpiLoadFonts(HAB hab, PCSZ pszFilename);
  BOOL  APIENTRY GpiUnloadFonts(HAB hab, PCSZ pszFilename);
  LONG  APIENTRY GpiQueryFonts(HPS hps, ULONG flOptions, PCSZ pszFacename, PLONG plReqFonts, LONG lMetricsLength, PFONTMETRICS afmMetrics);
  BOOL  APIENTRY GpiQueryFontMetrics(HPS hps, LONG lMetricsLength, PFONTMETRICS pfmMetrics);
  LONG  APIENTRY GpiQueryKerningPairs(HPS hps, LONG lCount, PKERNINGPAIRS akrnprData);
  BOOL  APIENTRY GpiQueryWidthTable(HPS hps, LONG lFirstChar, LONG lCount, PLONG alData);
  LONG  APIENTRY GpiQueryNumberSetIds(HPS hps);
  BOOL  APIENTRY GpiQuerySetIds(HPS hps, LONG lCount, PLONG alTypes, PSTR8 aNames, PLONG allcids);
  ULONG APIENTRY GpiQueryFaceString(HPS hps, PCSZ FamilyName, PFACENAMEDESC attrs, LONG length, PCSZ CompoundFaceName);
  BOOL  APIENTRY GpiQueryLogicalFont(HPS hps, LONG lcid, PSTR8 name, PFATTRS attrs, LONG length);
  ULONG APIENTRY GpiQueryFontAction(HAB anchor, ULONG options);
  BOOL  APIENTRY GpiLoadPublicFonts(HAB hab, PCSZ pszFilename);
  BOOL  APIENTRY GpiUnloadPublicFonts(HAB hab, PCSZ pszFilename);
  BOOL  APIENTRY GpiSetCp(HPS hps, ULONG ulCodePage);
  ULONG APIENTRY GpiQueryCp(HPS hps);
  LONG  APIENTRY GpiQueryFullFontFileDescs(HAB hab, PCSZ pszFilename, PLONG plCount, PVOID pNames, PLONG plNamesBuffLength);
  ULONG APIENTRY GpiSetFontMappingFlags(HPS hps, ULONG flags);
  ULONG APIENTRY GpiQueryFontMappingFlags(HPS hps);
  LONG  APIENTRY GpiQueryFontFileDescriptions(HAB hab, PCSZ pszFilename, PLONG plCount, PFFDESCS affdescsNames);

  /* GPIBITMAPS */
  LONG    APIENTRY GpiBitBlt(HPS hpsTarget, HPS hpsSource, LONG lCount, PPOINTL aptlPoints, LONG lRop, ULONG flOptions);
  BOOL    APIENTRY GpiDeleteBitmap(HBITMAP hbm);
  HBITMAP APIENTRY GpiLoadBitmap(HPS hps, HMODULE Resource, ULONG idBitmap, LONG lWidth, LONG lHeight);
  HBITMAP APIENTRY GpiSetBitmap(HPS hps, HBITMAP hbm);
  LONG    APIENTRY GpiWCBitBlt(HPS hpsTarget, HBITMAP hbmSource, LONG lCount, PPOINTL aptlPoints, LONG lRop, ULONG flOptions);
  HBITMAP APIENTRY GpiCreateBitmap(HPS hps, PBITMAPINFOHEADER2 pbmpNew, ULONG flOptions, PBYTE pbInitData, PBITMAPINFO2 pbmiInfoTable);
  LONG    APIENTRY GpiSetBitmapBits(HPS hps, LONG lScanStart, LONG lScans, PBYTE pbBuffer, PBITMAPINFO2 pbmiInfoTable);
  BOOL    APIENTRY GpiSetBitmapDimension(HBITMAP hbm, PSIZEL psizlBitmapDimension);
  BOOL    APIENTRY GpiSetBitmapId(HPS hps, HBITMAP hbm, LONG lLcid);
  LONG    APIENTRY GpiQueryBitmapBits(HPS hps, LONG lScanStart, LONG lScans, PBYTE pbBuffer, PBITMAPINFO2 pbmiInfoTable);
  BOOL    APIENTRY GpiQueryBitmapDimension(HBITMAP hbm, PSIZEL psizlBitmapDimension);
  HBITMAP APIENTRY GpiQueryBitmapHandle(HPS hps, LONG lLcid);
  BOOL    APIENTRY GpiQueryBitmapParameters(HBITMAP hbm, PBITMAPINFOHEADER pbmpData);
  BOOL    APIENTRY GpiQueryBitmapInfoHeader(HBITMAP hbm, PBITMAPINFOHEADER2 pbmpData);
  BOOL    APIENTRY GpiQueryDeviceBitmapFormats(HPS hps, LONG lCount, PLONG alArray);
  LONG    APIENTRY GpiSetPel(HPS hps, PPOINTL pptlPoint);
  LONG    APIENTRY GpiQueryPel(HPS hps, PPOINTL pptlPoint);
  LONG    APIENTRY GpiFloodFill(HPS hps, LONG lOptions, LONG lColor);
  LONG    APIENTRY GpiDrawBits(HPS hps, PVOID pBits, PBITMAPINFO2 pbmiInfoTable, LONG lCount, PPOINTL aptlPoints, LONG lRop, ULONG flOptions);

  /* GPIREGIONS */
  LONG  APIENTRY GpiCombineRegion(HPS hps, HRGN hrgnDest, HRGN hrgnSrc1, HRGN hrgnSrc2, LONG lMode);
  HRGN  APIENTRY GpiCreateRegion(HPS hps, LONG lCount, PRECTL arclRectangles);
  BOOL  APIENTRY GpiDestroyRegion(HPS hps, HRGN hrgn);
  LONG  APIENTRY GpiEqualRegion(HPS hps, HRGN hrgnSrc1, HRGN hrgnSrc2);
  BOOL  APIENTRY GpiOffsetRegion(HPS hps, HRGN hrgn, PPOINTL pptlOffset);
  LONG  APIENTRY GpiPaintRegion(HPS hps, HRGN hrgn);
  LONG  APIENTRY GpiFrameRegion(HPS hps, HRGN hrgn, PSIZEL thickness);
  LONG  APIENTRY GpiPtInRegion(HPS hps, HRGN hrgn, PPOINTL pptlPoint);
  LONG  APIENTRY GpiQueryRegionBox(HPS hps, HRGN hrgn, PRECTL prclBound);
  BOOL  APIENTRY GpiQueryRegionRects(HPS hps, HRGN hrgn, PRECTL prclBound, PRGNRECT prgnrcControl, PRECTL prclRect);
  LONG  APIENTRY GpiRectInRegion(HPS hps, HRGN hrgn, PRECTL prclRect);
  BOOL  APIENTRY GpiSetRegion(HPS hps, HRGN hrgn, LONG lcount, PRECTL arclRectangles);
  LONG  APIENTRY GpiSetClipRegion(HPS hps, HRGN hrgn, PHRGN phrgnOld);
  HRGN  APIENTRY GpiQueryClipRegion(HPS hps);
  LONG  APIENTRY GpiQueryClipBox(HPS hps, PRECTL prclBound);
  LONG  APIENTRY GpiExcludeClipRectangle(HPS hps, PRECTL prclRectangle);
  LONG  APIENTRY GpiIntersectClipRectangle(HPS hps, PRECTL prclRectangle);
  LONG  APIENTRY GpiOffsetClipRegion(HPS hps, PPOINTL pptlPoint);
  HRGN  APIENTRY GpiCreateRoundRectRegion(HPS hps, PPOINTL pptlPoint, LONG lHround, LONG lVRound);
  HRGN  APIENTRY GpiCreateEllipticRegion(HPS hps, PRECTL prclRect);

  /* GPIMETAFILES */
  BOOL  APIENTRY GpiResumePlay(HPS hps);
  BOOL  APIENTRY GpiSuspendPlay(HPS hps);
  HMF   APIENTRY GpiCopyMetaFile(HMF hmf);
  BOOL  APIENTRY GpiDeleteMetaFile(HMF hmf);
  HMF   APIENTRY GpiLoadMetaFile(HAB hab, PCSZ pszFilename);
  LONG  APIENTRY GpiPlayMetaFile(HPS hps, HMF hmf, LONG lCount1, PLONG alOptarray, PLONG plSegCount, LONG lCount2, PCSZ pszDesc);
  BOOL  APIENTRY GpiQueryMetaFileBits(HMF hmf, LONG lOffset, LONG lLength, PBYTE pbData);
  LONG  APIENTRY GpiQueryMetaFileLength(HMF hmf);
  BOOL  APIENTRY GpiSaveMetaFile(HMF hmf, PCSZ pszFilename);
  BOOL  APIENTRY GpiSetMetaFileBits(HMF hmf, LONG lOffset, LONG lLength, PBYTE pbBuffer);

  /* GPIDEFAULTS */
  BOOL  APIENTRY GpiQueryDefArcParams(HPS hps, PARCPARAMS parcpArcParams);
  BOOL  APIENTRY GpiQueryDefAttrs(HPS hps, LONG lPrimType, ULONG flAttrMask, PBUNDLE ppbunAttrs);
  BOOL  APIENTRY GpiQueryDefTag(HPS hps, PLONG plTag);
  BOOL  APIENTRY GpiQueryDefViewingLimits(HPS hps, PRECTL prclLimits);
  BOOL  APIENTRY GpiSetDefArcParams(HPS hps, PARCPARAMS parcpArcParams);
  BOOL  APIENTRY GpiSetDefAttrs(HPS hps, LONG lPrimType, ULONG flAttrMask, PBUNDLE ppbunAttrs);
  BOOL  APIENTRY GpiSetDefTag(HPS hps, LONG lTag);
  BOOL  APIENTRY GpiSetDefViewingLimits(HPS hps, PRECTL prclLimits);

  /* GPIPOLYGON */
  LONG  APIENTRY GpiPolygons(HPS hps, ULONG ulCount, PPOLYGON paplgn, ULONG flOptions, ULONG flModel);
  HRGN  APIENTRY GpiCreatePolygonRegion(HPS hps, ULONG ulCount, PPOLYGON paplgn, ULONG flOptions);

  /* GPIINK */
  BOOL  APIENTRY GpiBeginInkPath(HPS hps, LONG lPath, ULONG flOptions);
  BOOL  APIENTRY GpiEndInkPath(HPS hps, ULONG flOptions);
  LONG  APIENTRY GpiStrokeInkPath(HPS hps, LONG lPath, LONG lCount, PPOINTL aptlPoints, ULONG flOptions);



  /* Server-side placeholder entry points from pmgpi.c
     ("fix prototype !!!"). Real prototypes are unknown yet;
     each is a no-op stub in gpi_manual.cpp. Declaring them here
     gives them extern "C" linkage so .def EXPORTS matches. */
EXTERN ULONG APIENTRY GpiSetDCOwner(void);
EXTERN ULONG APIENTRY GpiSetBitmapOwner(void);
EXTERN ULONG APIENTRY GpiSetRegionOwner(void);
EXTERN ULONG APIENTRY GpiInstallIFIFont(void);
EXTERN ULONG APIENTRY GpiOpenMetafile(void);
EXTERN ULONG APIENTRY GpiCloseMetafile(void);
EXTERN ULONG APIENTRY GpiConvPSH(void);
EXTERN ULONG APIENTRY GpiMtAssociate(void);
EXTERN ULONG APIENTRY GpiMtDisassociate(void);
EXTERN ULONG APIENTRY GpiEnableYInversion(void);
EXTERN ULONG APIENTRY GpiQueryYInversion(void);
EXTERN ULONG APIENTRY GpiSaveMetaFile2(void);
EXTERN ULONG APIENTRY GpiAllocateDCData(void);
EXTERN ULONG APIENTRY GpiQueryDCData(void);

  /* 32-bit mixed-case Dev* entry points (uppercase DEV* are 16-bit
     thunks in pmgpi16.cpp; these are the plain 32-bit stubs). */
  HMF    APIENTRY DevCloseDC(HDC);
  HDC    APIENTRY DevOpenDC(HAB, LONG, PCSZ, LONG, PDEVOPENDATA, HDC);
  LONG   APIENTRY DevPostDeviceModes(HAB, PDRIVDATA, PCSZ, PCSZ, PCSZ, ULONG);
  BOOL   APIENTRY DevQueryCaps(HDC, LONG, LONG, PLONG);
  LONG   APIENTRY DevEscape(HDC, LONG, LONG, PBYTE, PLONG, PBYTE);
  BOOL   APIENTRY DevQueryDeviceNames(HAB, PCSZ, PLONG, PSTR32, PSTR64, PLONG, PSTR16);
  LONG   APIENTRY DevQueryHardcopyCaps(HDC, LONG, LONG, PHCINFO);

  /* ---------- Winsock (без <windows.h>) ---------- */

  #define INADDR_ANY       ((ULONG)0x00000000)

    typedef UINT SOCKET;
    #define INVALID_SOCKET   ((SOCKET)(~0))
    #define SOCKET_ERROR     (-1)

    #define AF_INET          2
    #define SOCK_STREAM      1
    #define SOL_SOCKET       0xFFFF
    #define SO_REUSEADDR     0x0004
    #define SHUT_WR          1
    #define SD_SEND          1

  struct in_addr {
      ULONG s_addr;
  };
  struct sockaddr {
      USHORT sa_family;
      CHAR   sa_data[14];
  };
  struct sockaddr_in {
      SHORT  sin_family;
      USHORT sin_port;
      struct in_addr sin_addr;
      CHAR   sin_zero[8];
  };

  typedef struct WSAData {
      USHORT wVersion;
      USHORT wHighVersion;
      char   szDescription[257];
      char   szSystemStatus[129];
      USHORT iMaxSockets;
      USHORT iMaxUdpDg;
      char  *lpVendorInfo;
  } WSADATA, *LPWSADATA;

    #define MAKEWORD(a, b) ((USHORT)(((BYTE)(a)) | ((BYTE)(b)) << 8))

  #define WSAEINTR          10004
  #define WSAECONNREFUSED   10061
  #define WSAECONNABORTED   10053
  #define WSAECONNRESET     10054
  #define WSANOTINITIALISED 10093

  __declspec(dllimport) int __stdcall WSAStartup(USHORT wVersionRequested,
                                                 LPWSADATA lpWSAData);
  __declspec(dllimport) int __stdcall WSACleanup(void);
  __declspec(dllimport) int __stdcall WSAGetLastError(void);


  #define MAXGETHOSTSTRUCT 1024

  struct hostent {
      char  *h_name;
      char **h_aliases;
      short  h_addrtype;
      short  h_length;
      char **h_addr_list;
  };
  #define h_addr h_addr_list[0]

  __declspec(dllimport) struct hostent * __stdcall gethostbyname(const char *name);

  __declspec(dllimport) SOCKET __stdcall socket(int af, int type, int protocol);
  __declspec(dllimport) int    __stdcall connect(SOCKET s,
                                                 const struct sockaddr *name,
                                                 int namelen);
  __declspec(dllimport) int    __stdcall bind(SOCKET s,
                                              const struct sockaddr *name,
                                              int namelen);
  __declspec(dllimport) int    __stdcall listen(SOCKET s, int backlog);
  __declspec(dllimport) SOCKET __stdcall accept(SOCKET s,
                                                struct sockaddr *addr,
                                                int *addrlen);
  __declspec(dllimport) int    __stdcall send(SOCKET s,
                                              const char *buf, int len, int flags);
  __declspec(dllimport) int    __stdcall recv(SOCKET s,
                                              char *buf, int len, int flags);
  __declspec(dllimport) int    __stdcall closesocket(SOCKET s);
  __declspec(dllimport) int    __stdcall shutdown(SOCKET s, int how);
  __declspec(dllimport) int    __stdcall setsockopt(SOCKET s, int level,
                                                    int optname,
                                                    const char *optval,
                                                    int optlen);
  __declspec(dllimport) USHORT __stdcall htons(USHORT hostshort);
  __declspec(dllimport) ULONG  __stdcall htonl(ULONG hostlong);
  __declspec(dllimport) USHORT __stdcall ntohs(USHORT netshort);
  __declspec(dllimport) ULONG  __stdcall ntohl(ULONG netlong);
  __declspec(dllimport) ULONG  __stdcall inet_addr(const char *cp);

/* ---------- Winsock additions: select, non-blocking connect ---------- */

    #define INADDR_NONE      ((ULONG)0xFFFFFFFF)

    #define FD_SETSIZE 64

typedef struct fd_set {
    unsigned int fd_count;
    SOCKET       fd_array[FD_SETSIZE];
} fd_set;

__declspec(dllimport) int __stdcall __WSAFDIsSet(SOCKET, fd_set *);

#define FD_ZERO(set) ((set)->fd_count = 0)
#define FD_SET(s, set) do { \
    if ((set)->fd_count < FD_SETSIZE) \
        (set)->fd_array[(set)->fd_count++] = (s); \
} while (0)
#define FD_ISSET(s, set) (__WSAFDIsSet((s), (set)))

struct timeval {
    long tv_sec;
    long tv_usec;
};

__declspec(dllimport) int __stdcall select(int nfds, fd_set *rfds, fd_set *wfds,
                                           fd_set *efds, struct timeval *timeout);
__declspec(dllimport) int __stdcall ioctlsocket(SOCKET s, long cmd,
                                                 unsigned long *argp);
__declspec(dllimport) int __stdcall getsockopt(SOCKET s, int level, int optname,
                                               char *optval, int *optlen);

#define FIONBIO  0x8004667E

    #define WSAEWOULDBLOCK 10035
    #define WSAEINPROGRESS 10036
    #define WSAETIMEDOUT   10060

    #define SO_ERROR       0x1007
    #define SO_KEEPALIVE   0x0008
    #define TCP_NODELAY    0x0001
    #define IPPROTO_TCP    6

/* ---------- Named pipes (Win32 emulation of OS/2 Dos*NPipe) ---------- */

typedef void *HPIPE;
#define NULLHANDLE ((HPIPE)0)
#define INVALID_HANDLE_VALUE ((void *)(long)-1)

/* OS/2 pipe-mode constants. */
#define NP_ACCESS_DUPLEX        0x00000003UL
#define NP_NOINHERIT            0x00000080UL
#define NP_WMESG                0x00000400UL
#define NP_RMESG                0x00000100UL
#define NP_TYPE_BYTE            0x00000000UL
#define NP_TYPE_MESSAGE         0x00000400UL

/* OS/2 DosOpen constants (subset needed by FreePM transport). */
#define OPEN_ACTION_OPEN_IF_EXISTS   2L
#define OPEN_FLAGS_WRITE_THROUGH     0x00004000UL
#define OPEN_FLAGS_FAIL_ON_ERROR     0x00002000UL
#define OPEN_FLAGS_RANDOM            0x00000008UL
#define OPEN_SHARE_DENYNONE          0x00000040UL
#define OPEN_ACCESS_READWRITE        0x00000002UL

  #define ERROR_PIPE_BUSY            231L
  #define ERROR_PIPE_CONNECTED       535L
  #define PIPE_ACCESS_DUPLEX         0x00000003UL
  #define PIPE_TYPE_BYTE             0x00000000UL
  #define PIPE_READMODE_BYTE         0x00000000UL
  #define PIPE_WAIT                  0x00000000UL
  #define PIPE_UNLIMITED_INSTANCES   255
  #define GENERIC_READ               0x80000000UL
  #define GENERIC_WRITE              0x40000000UL
  #define OPEN_EXISTING              3


static inline APIRET DosCreateNPipe(const char *pszName, HPIPE *phpipe,
                                    ULONG flOpenMode, ULONG flPipeMode,
                                    ULONG cbOutBuf, ULONG cbInBuf,
                                    ULONG ulTimeout)
{
    DWORD nInst = (flPipeMode & 0xFF);
    if (nInst == 0) nInst = PIPE_UNLIMITED_INSTANCES;
    (void)flOpenMode;   /* DUPLEX only */
    (void)flPipeMode;   /* byte mode only */
    *phpipe = (HPIPE)CreateNamedPipeA(pszName, PIPE_ACCESS_DUPLEX,
                                      PIPE_TYPE_BYTE | PIPE_READMODE_BYTE | PIPE_WAIT,
                                      nInst, cbOutBuf, cbInBuf, ulTimeout, NULL);
    return (*phpipe != INVALID_HANDLE_VALUE) ? 0 : 1;
}

static inline APIRET DosConnectNPipe(HPIPE hpipe)
{
    if (ConnectNamedPipe((HANDLE)hpipe, NULL)) return 0;
    if (GetLastError() == ERROR_PIPE_CONNECTED) return 0;  /* already connected */
    return 1;
}

static inline APIRET DosDisConnectNPipe(HPIPE hpipe)
{
    return DisconnectNamedPipe((HANDLE)hpipe) ? 0 : 1;
}

static inline APIRET DosClose(HPIPE hpipe)
{
    return CloseHandle((HANDLE)hpipe) ? 0 : 1;
}

static inline APIRET DosOpen(const char *pszName, HPIPE *phpipe,
                             ULONG *pulAction, ULONG cbFile, ULONG ulAttribute,
                             ULONG flOpenFlag, ULONG flOpenMode, ULONG ulTimeout)
{
    (void)cbFile; (void)ulAttribute; (void)flOpenFlag; (void)flOpenMode;
    (void)ulTimeout;
    *phpipe = (HPIPE)CreateFileA(pszName, GENERIC_READ | GENERIC_WRITE,
                                 0, NULL, OPEN_EXISTING, 0, NULL);
    if (*phpipe == (HPIPE)INVALID_HANDLE_VALUE) {
        DWORD err = GetLastError();
        if (err == ERROR_PIPE_BUSY) return ERROR_PIPE_BUSY;
        return (APIRET)err;
    }
    if (pulAction) *pulAction = 0;
    return 0;
}

static inline APIRET DosWaitNPipe(const char *pszName, ULONG ulTimeout)
{
    if (WaitNamedPipeA(pszName, (DWORD)ulTimeout)) return 0;
    return (APIRET)GetLastError();
}

static inline APIRET DosRead(HPIPE hpipe, void *pv, ULONG cb, ULONG *pcbRead)
{
    DWORD dwRead = 0;
    if (!ReadFile((HANDLE)hpipe, pv, cb, &dwRead, NULL)) {
        *pcbRead = 0;
        return GetLastError();   /* ERROR_BROKEN_PIPE / ERROR_OPERATION_ABORTED */
    }
    *pcbRead = (ULONG)dwRead;
    return 0;
}

static inline APIRET DosWrite(HPIPE hpipe, const void *pv, ULONG cb,
                              ULONG *pcbWritten)
{
    DWORD dwWritten = 0;
    if (!WriteFile((HANDLE)hpipe, pv, cb, &dwWritten, NULL)) {
        *pcbWritten = 0;
        return GetLastError();
    }
    *pcbWritten = (ULONG)dwWritten;
    return 0;
}

/* ---------- Queues (Win32 emulation of OS/2 Dos*Queue) ---------- */


typedef ULONG PID;

typedef PVOID HQUEUE;

#define QUE_FIFO      0
#define QUE_LIFO      1
#define QUE_PRIORITY  2

#define DCWW_WAIT     0
#define DCWW_NOWAIT   1

typedef struct _REQUESTDATA {
    ULONG ulData;
    PID   pid;
} REQUESTDATA, *PREQUESTDATA;

typedef void *HEV;

#define WQ_MAGIC         0x57513031UL   /* 'WQ01' */
#define WQ_MAX_ELEMENTS  8              /* 1-2 in flight; spare capacity */
#define WQ_MAX_ELEMENT   16             /* 8B notification + 9B handshake */

#define WQ_MAP_SIZE      (sizeof(WQHeader) + \
                          WQ_MAX_ELEMENTS * sizeof(WQSlot) + \
                          WQ_MAX_ELEMENTS * WQ_MAX_ELEMENT)

typedef struct _WQHeader {
    ULONG magic;
    ULONG attrs;
    ULONG maxElements;
    ULONG elementSize;
    ULONG writeIdx;
    ULONG count;
    PID   ownerPid;
} WQHeader;

typedef struct _WQSlot {
    ULONG ulRequest;
    ULONG cbData;
    PID   pid;
} WQSlot;

typedef struct _WQQueue {
    HANDLE    hMap;
    HANDLE    hMtx;
    HANDLE    hSemFull;
    HANDLE    hSemFree;
    WQHeader *pHeader;
    BYTE     *pSlots;
    BYTE     *pData;
    int       isOwner;
} WQQueue;

static inline void wq_build_names(const char *pszName,
                                  char *mapName, char *mtxName,
                                  char *semFullName, char *semFreeName,
                                  int cbMax)
{
    const char *p = pszName ? pszName : "";
    const char *suf[4] = { "_MAP", "_MTX", "_FL", "_FR" };
    char *outs[4];
    int  k, i;

    outs[0] = mapName; outs[1] = mtxName;
    outs[2] = semFullName; outs[3] = semFreeName;

    for (k = 0; k < 4; k++) {
        char *o = outs[k];
        memcpy(o, "Local\\", 6);
        o += 6;
        for (i = 0; p[i] && (int)(o - outs[k]) < cbMax - 12; i++) {
            *o++ = (p[i] == '\\') ? '_' : p[i];
        }
        for (i = 0; suf[k][i]; i++) *o++ = suf[k][i];
        *o = 0;
    }
}

static inline APIRET DosCreateQueue(HQUEUE *phq, ULONG priority,
                                    const char *pszName)
{
    char mapName[300], mtxName[300], semFullName[300], semFreeName[300];
    WQQueue *q;
    HANDLE hMap;
    void *pView;

    wq_build_names(pszName, mapName, mtxName, semFullName, semFreeName,
                   sizeof(mapName));

    hMap = CreateFileMappingA((HANDLE)(long)-1, NULL, PAGE_READWRITE, 0,
                              (DWORD)WQ_MAP_SIZE, mapName);
    if (!hMap) return (APIRET)GetLastError();
    if (GetLastError() == ERROR_ALREADY_EXISTS) {
        CloseHandle(hMap);
        return ERROR_QUE_DUPLICATE;
    }

    pView = MapViewOfFile(hMap, FILE_MAP_ALL_ACCESS, 0, 0, 0);
    if (!pView) { CloseHandle(hMap); return (APIRET)GetLastError(); }

    q = (WQQueue *)VirtualAlloc(NULL, sizeof(WQQueue), MEM_COMMIT,
                                PAGE_READWRITE);
    if (!q) { UnmapViewOfFile(pView); CloseHandle(hMap); return ERROR_QUE_NO_MEMORY; }

    q->pHeader = (WQHeader *)pView;
    q->pSlots  = (BYTE *)pView + sizeof(WQHeader);
    q->pData   = q->pSlots + WQ_MAX_ELEMENTS * sizeof(WQSlot);
    q->hMap    = hMap;
    q->isOwner = 1;

    q->pHeader->magic       = WQ_MAGIC;
    q->pHeader->attrs       = priority & 0x07;
    q->pHeader->maxElements = WQ_MAX_ELEMENTS;
    q->pHeader->elementSize = WQ_MAX_ELEMENT;
    q->pHeader->writeIdx    = 0;
    q->pHeader->count       = 0;
    q->pHeader->ownerPid    = (PID)GetCurrentProcessId();

    q->hMtx     = CreateMutexA(NULL, FALSE, mtxName);
    q->hSemFull = CreateSemaphoreA(NULL, 0, WQ_MAX_ELEMENTS, semFullName);
    q->hSemFree = CreateSemaphoreA(NULL, WQ_MAX_ELEMENTS, WQ_MAX_ELEMENTS,
                                   semFreeName);

    if (!q->hMtx || !q->hSemFull || !q->hSemFree) goto fail;

    *phq = (HQUEUE)q;
    return 0;

fail:
    if (q->hSemFree) CloseHandle(q->hSemFree);
    if (q->hSemFull) CloseHandle(q->hSemFull);
    if (q->hMtx)     CloseHandle(q->hMtx);
    UnmapViewOfFile(pView);
    CloseHandle(hMap);
    VirtualFree(q, 0, MEM_RELEASE);
    return ERROR_QUE_NO_MEMORY;
}

static inline APIRET DosOpenQueue(PULONG ppid, HQUEUE *phq,
                                  const char *pszName)
{
    char mapName[300], mtxName[300], semFullName[300], semFreeName[300];
    WQQueue *q;
    HANDLE hMap;
    void *pView;
    DWORD mtxAccess, semAccess;

    if (ppid) *ppid = 0;

    wq_build_names(pszName, mapName, mtxName, semFullName, semFreeName,
                   sizeof(mapName));

    hMap = OpenFileMappingA(FILE_MAP_ALL_ACCESS, FALSE, mapName);
    if (!hMap) return ERROR_QUE_NAME_NOT_EXIST;

    pView = MapViewOfFile(hMap, FILE_MAP_ALL_ACCESS, 0, 0, 0);
    if (!pView) { CloseHandle(hMap); return (APIRET)GetLastError(); }

    q = (WQQueue *)VirtualAlloc(NULL, sizeof(WQQueue), MEM_COMMIT,
                                PAGE_READWRITE);
    if (!q) { UnmapViewOfFile(pView); CloseHandle(hMap); return ERROR_QUE_NO_MEMORY; }

    q->pHeader = (WQHeader *)pView;
    q->pSlots  = (BYTE *)pView + sizeof(WQHeader);
    q->pData   = q->pSlots + WQ_MAX_ELEMENTS * sizeof(WQSlot);
    q->hMap    = hMap;
    q->isOwner = 0;

    if (q->pHeader->magic != WQ_MAGIC) goto fail;

    /* Caller will WaitForSingleObject, ReleaseMutex / ReleaseSemaphore on
       these handles. Need MODIFY_STATE in addition to SYNCHRONIZE. */
    mtxAccess = SYNCHRONIZE | MUTEX_MODIFY_STATE;
    semAccess = SYNCHRONIZE | SEMAPHORE_MODIFY_STATE;

    q->hMtx     = OpenMutexA(mtxAccess, FALSE, mtxName);
    q->hSemFull = OpenSemaphoreA(semAccess, FALSE, semFullName);
    q->hSemFree = OpenSemaphoreA(semAccess, FALSE, semFreeName);

    if (!q->hMtx || !q->hSemFull || !q->hSemFree) goto fail;

    if (ppid) *ppid = (ULONG)q->pHeader->ownerPid;

    *phq = (HQUEUE)q;
    return 0;

fail:
    if (q->hSemFree) CloseHandle(q->hSemFree);
    if (q->hSemFull) CloseHandle(q->hSemFull);
    if (q->hMtx)     CloseHandle(q->hMtx);
    UnmapViewOfFile(pView);
    CloseHandle(hMap);
    VirtualFree(q, 0, MEM_RELEASE);
    return ERROR_QUE_INVALID_HANDLE;
}

static inline APIRET DosWriteQueue(HQUEUE hq, ULONG ulRequest, ULONG cbData,
                                   PVOID pBuf, ULONG priority)
{
    WQQueue *q = (WQQueue *)hq;
    ULONG idx;
    WQSlot *slot;

    (void)priority;
    if (!q) return ERROR_QUE_INVALID_HANDLE;
    if (cbData > WQ_MAX_ELEMENT) return ERROR_QUE_NO_MEMORY;

    if (WaitForSingleObject(q->hSemFree, INFINITE) != WAIT_OBJECT_0)
        return ERROR_QUE_INVALID_HANDLE;
    if (WaitForSingleObject(q->hMtx, INFINITE) != WAIT_OBJECT_0) {
        ReleaseSemaphore(q->hSemFree, 1, NULL);
        return ERROR_QUE_INVALID_HANDLE;
    }

    idx  = q->pHeader->writeIdx;
    slot = (WQSlot *)(q->pSlots + idx * sizeof(WQSlot));
    slot->ulRequest = ulRequest;
    slot->cbData    = cbData;
    slot->pid       = (PID)GetCurrentProcessId();
    if (cbData && pBuf)
        memcpy(q->pData + (size_t)idx * WQ_MAX_ELEMENT, pBuf, cbData);

    q->pHeader->writeIdx = (idx + 1) % WQ_MAX_ELEMENTS;
    q->pHeader->count++;

    if (!ReleaseMutex(q->hMtx)) {
        return (APIRET)GetLastError();
    }
    if (!ReleaseSemaphore(q->hSemFull, 1, NULL)) {
        return (APIRET)GetLastError();
    }
    return 0;
}

static inline APIRET DosReadQueue(HQUEUE hq, PREQUESTDATA pReqData,
                                  PULONG pcbData, PVOID *ppElemHandle,
                                  ULONG element, ULONG wait,
                                  PBYTE pPriority, HEV hsem)
{
    WQQueue *q = (WQQueue *)hq;
    ULONG idx, cbMax, cbActual;
    DWORD waitMs;
    WQSlot *slot;
    PVOID pElem;

    (void)element;
    (void)hsem;
    if (!q || !pcbData || !ppElemHandle) return ERROR_QUE_INVALID_HANDLE;

    cbMax  = *pcbData;
    waitMs = (wait == DCWW_NOWAIT) ? 0 : INFINITE;

    if (WaitForSingleObject(q->hSemFull, waitMs) != WAIT_OBJECT_0) {
        if (wait == DCWW_NOWAIT) return ERROR_QUE_EMPTY;
        return ERROR_QUE_INVALID_HANDLE;
    }
    if (WaitForSingleObject(q->hMtx, INFINITE) != WAIT_OBJECT_0) {
        ReleaseSemaphore(q->hSemFull, 1, NULL);
        return ERROR_QUE_INVALID_HANDLE;
    }

    idx      = (q->pHeader->writeIdx - q->pHeader->count + WQ_MAX_ELEMENTS)
               % WQ_MAX_ELEMENTS;
    slot     = (WQSlot *)(q->pSlots + idx * sizeof(WQSlot));
    cbActual = slot->cbData;
    if (cbActual > cbMax) cbActual = cbMax;

    pElem = VirtualAlloc(NULL, cbActual ? cbActual : 1, MEM_COMMIT,
                         PAGE_READWRITE);
    if (!pElem) {
        ReleaseMutex(q->hMtx);
        ReleaseSemaphore(q->hSemFull, 1, NULL);
        return ERROR_QUE_NO_MEMORY;
    }
    if (cbActual)
        memcpy(pElem, q->pData + (size_t)idx * WQ_MAX_ELEMENT, cbActual);

    if (pReqData) {
        pReqData->ulData = slot->ulRequest;
        pReqData->pid    = slot->pid;
    }
    *pcbData      = cbActual;
    *ppElemHandle = pElem;
    if (pPriority) *pPriority = 0;

    q->pHeader->count--;

    if (!ReleaseMutex(q->hMtx)) {
        return (APIRET)GetLastError();
    }
    if (!ReleaseSemaphore(q->hSemFree, 1, NULL)) {
        return (APIRET)GetLastError();
    }
    return 0;
}

static inline APIRET DosCloseQueue(HQUEUE hq)
{
    WQQueue *q = (WQQueue *)hq;
    if (!q) return 0;
    if (q->hSemFree) CloseHandle(q->hSemFree);
    if (q->hSemFull) CloseHandle(q->hSemFull);
    if (q->hMtx)     CloseHandle(q->hMtx);
    UnmapViewOfFile(q->pHeader);
    CloseHandle(q->hMap);
    VirtualFree(q, 0, MEM_RELEASE);
    return 0;
}

static inline APIRET DosQueryQueue(HQUEUE hq, PULONG pcbEntries)
{
    WQQueue *q = (WQQueue *)hq;
    if (!q) return 1;
    if (WaitForSingleObject(q->hMtx, INFINITE) != WAIT_OBJECT_0) return 1;
    if (pcbEntries) *pcbEntries = q->pHeader->count;
    ReleaseMutex(q->hMtx);
    return 0;
}

/* ---------- Event semaphores (Win32 emulation of OS/2 Dos*EventSem) ----------
 *
 * OS/2 event semaphores carry a post count; DosPostEventSem increments
 * it, DosWaitEventSem waits for it to be non-zero, DosResetEventSem
 * clears it. The Win32 emulation uses a manual-reset event: the
 * producer's SetEvent is idempotent, and the consumer resets the
 * event under its own lock when the last queued item is drained, so
 * no wakeup is lost.
 */

__declspec(dllimport) HANDLE __stdcall CreateEventA(void *lpEventAttributes,
                                                     BOOL bManualReset,
                                                     BOOL bInitialState,
                                                     const char *lpName);
__declspec(dllimport) BOOL   __stdcall SetEvent(HANDLE hEvent);
__declspec(dllimport) BOOL   __stdcall ResetEvent(HANDLE hEvent);

#define WS_VISIBLE         0x80000000
#define WS_DISABLED        0x40000000
#define WS_CLIPCHILDREN    0x20000000
#define WS_CLIPSIBLINGS    0x10000000
#define WS_PARENTCLIP      0x08000000
#define WS_SAVEBITS        0x04000000
#define WS_SYNCPAINT       0x02000000
#define WS_MINIMIZED       0x01000000
#define WS_MAXIMIZED       0x00800000
#define WS_ANIMATE         0x00400000

#define CMDSRC_PUSHBUTTON  1
#define CMDSRC_MENU        2
#define CMDSRC_ACCELERATOR 3
#define CMDSRC_FONTDLG     4
#define CMDSRC_FILEDLG     5
#define CMDSRC_PRINTDLG    6
#define CMDSRC_COLORDLG    7
#define CMDSRC_OTHER       0

#define WM_NULL                 0x0000
#define WM_CREATE               0x0001
#define WM_DESTROY              0x0002
#define WM_ENABLE               0x0004
#define WM_SHOW                 0x0005
#define WM_MOVE                 0x0006
#define WM_SIZE                 0x0007
#define WM_ADJUSTWINDOWPOS      0x0008
#define WM_CALCVALIDRECTS       0x0009
#define WM_SETWINDOWPARAMS      0x000a
#define WM_QUERYWINDOWPARAMS    0x000b
#define WM_HITTEST              0x000c
#define WM_ACTIVATE             0x000d
#define WM_SETFOCUS             0x000f
#define WM_SETSELECTION         0x0010
#define WM_PPAINT               0x0011
#define WM_PSETFOCUS            0x0012
#define WM_PSYSCOLORCHANGE      0x0013
#define WM_PSIZE                0x0014
#define WM_PACTIVATE            0x0015
#define WM_PCONTROL             0x0016
#define WM_COMMAND              0x0020
#define WM_SYSCOMMAND           0x0021
#define WM_HELP                 0x0022
#define WM_PAINT                0x0023
#define WM_TIMER                0x0024
#define WM_SEM1                 0x0025
#define WM_SEM2                 0x0026
#define WM_SEM3                 0x0027
#define WM_SEM4                 0x0028
#define WM_CLOSE                0x0029
#define WM_QUIT                 0x002a
#define WM_SYSCOLORCHANGE       0x002b
#define WM_SYSVALUECHANGED      0x002d
#define WM_APPTERMINATENOTIFY   0x002e
#define WM_PRESPARAMCHANGED     0x002f
#define WM_CONTROL              0x0030
#define WM_VSCROLL              0x0031
#define WM_HSCROLL              0x0032
#define WM_INITMENU             0x0033
#define WM_MENUSELECT           0x0034
#define WM_MENUEND              0x0035
#define WM_DRAWITEM             0x0036
#define WM_MEASUREITEM          0x0037
#define WM_CONTROLPOINTER       0x0038
#define WM_QUERYDLGCODE         0x003a
#define WM_INITDLG              0x003b
#define WM_SUBSTITUTESTRING     0x003c
#define WM_MATCHMNEMONIC        0x003d
#define WM_SAVEAPPLICATION      0x003e
#define WM_SEMANTICEVENT        0x0490
#define WM_HELPBASE             0x0F00
#define WM_HELPTOP              0x0FFF
#define WM_USER                 0x1000

//mouse msg
#define WM_MOUSEFIRST         0x0070
#define WM_MOUSELAST          0x0079
#define WM_BUTTONCLICKFIRST   0x0071
#define WM_BUTTONCLICKLAST    0x0079
#define WM_MOUSEMOVE          0x0070
#define WM_BUTTON1DOWN        0x0071
#define WM_BUTTON1UP          0x0072
#define WM_BUTTON1DBLCLK      0x0073
#define WM_BUTTON2DOWN        0x0074
#define WM_BUTTON2UP          0x0075
#define WM_BUTTON2DBLCLK      0x0076
#define WM_BUTTON3DOWN        0x0077
#define WM_BUTTON3UP          0x0078
#define WM_BUTTON3DBLCLK      0x0079
#define WM_JOURNALNOTIFY      0x007C
#define WM_MOUSEMAP           0x007D
#define WM_EXTMOUSEFIRST      0x0410
#define WM_EXTMOUSELAST       0x0419
#define WM_CHORD              0x0410
#define WM_BUTTON1MOTIONSTART 0x0411
#define WM_BUTTON1MOTIONEND   0x0412
#define WM_BUTTON1CLICK       0x0413
#define WM_BUTTON2MOTIONSTART 0x0414
#define WM_BUTTON2MOTIONEND   0x0415
#define WM_BUTTON2CLICK       0x0416
#define WM_BUTTON3MOTIONSTART 0x0417
#define WM_BUTTON3MOTIONEND   0x0418
#define WM_BUTTON3CLICK       0x0419
#define WM_BEGINDRAG          0x0420
#define WM_ENDDRAG            0x0421
#define WM_SINGLESELECT       0x0422
#define WM_OPEN               0x0423
#define WM_CONTEXTMENU        0x0424
#define WM_CONTEXTHELP        0x0425
#define WM_TEXTEDIT           0x0426
#define WM_BEGINSELECT        0x0427
#define WM_ENDSELECT          0x0428
#define WM_PICKUP             0x0429
#define WM_PENFIRST           0x04C0
#define WM_PENLAST            0x04FF
#define WM_MMPMFIRST          0x0500
#define WM_MMPMLAST           0x05FF
#define WM_STDDLGFIRST        0x0600
#define WM_STDDLGLAST         0x065F
#define WM_BIDI_FIRST         0x0BD0
#define WM_BIDI_LAST          0x0BFF
#define WM_CHAR               0x007A
#define WM_VIOCHAR            0x007B

// keys
#define KC_NONE        0x0000
#define KC_CHAR        0x0001
#define KC_VIRTUALKEY  0x0002
#define KC_SCANCODE    0x0004
#define KC_SHIFT       0x0008
#define KC_CTRL        0x0010
#define KC_ALT         0x0020
#define KC_KEYUP       0x0040
#define KC_PREVDOWN    0x0080
#define KC_LONEKEY     0x0100
#define KC_DEADKEY     0x0200
#define KC_COMPOSITE   0x0400
#define KC_INVALIDCOMP 0x0800
#define KC_TOGGLE      0x1000
#define KC_INVALIDCHAR 0x2000
#define KC_DBCSRSRVD1  0x4000
#define KC_DBCSRSRVD2  0x8000

// vkeys
#define VK_BUTTON1   0x01
#define VK_BUTTON2   0x02
#define VK_BUTTON3   0x03
#define VK_BREAK     0x04
#define VK_BACKSPACE 0x05
#define VK_TAB       0x06
#define VK_BACKTAB   0x07
#define VK_NEWLINE   0x08
#define VK_SHIFT     0x09
#define VK_CTRL      0x0a
#define VK_ALT       0x0b
#define VK_ALTGRAF   0x0c
#define VK_PAUSE     0x0d
#define VK_CAPSLOCK  0x0e
#define VK_ESC       0x0f
#define VK_SPACE     0x10
#define VK_PAGEUP    0x11
#define VK_PAGEDOWN  0x12
#define VK_END       0x13
#define VK_HOME      0x14
#define VK_LEFT      0x15
#define VK_UP        0x16
#define VK_RIGHT     0x17
#define VK_DOWN      0x18
#define VK_PRINTSCRN 0x19
#define VK_INSERT    0x1a
#define VK_DELETE    0x1b
#define VK_SCRLLOCK  0x1c
#define VK_NUMLOCK   0x1d
#define VK_ENTER     0x1e
#define VK_SYSRQ     0x1f
#define VK_F1        0x20
#define VK_F2        0x21
#define VK_F3        0x22
#define VK_F4        0x23
#define VK_F5        0x24
#define VK_F6        0x25
#define VK_F7        0x26
#define VK_F8        0x27
#define VK_F9        0x28
#define VK_F10       0x29
#define VK_F11       0x2a
#define VK_F12       0x2b
#define VK_F13       0x2c
#define VK_F14       0x2d
#define VK_F15       0x2e
#define VK_F16       0x2f
#define VK_F17       0x30
#define VK_F18       0x31
#define VK_F19       0x32
#define VK_F20       0x33
#define VK_F21       0x34
#define VK_F22       0x35
#define VK_F23       0x36
#define VK_F24       0x37
#define VK_ENDDRAG   0x38
#define VK_CLEAR     0x39
#define VK_EREOF     0x3a
#define VK_PA1       0x3b
#define VK_ATTN      0x3c
#define VK_CRSEL     0x3d
#define VK_EXSEL     0x3e
#define VK_COPY      0x3f
#define VK_BLK1      0x40
#define VK_BLK2      0x41
#define VK_MENU      VK_F10
#define VK_USERFIRST 0x0100
#define VK_USERLAST  0x01ff

#define MPVOID              ((MPARAM)0)
#define MPFROMP(p)          ((MPARAM)(VOID *)(p))
#define MPFROMHWND(hwnd)    ((MPARAM)(HWND)(hwnd))
#define MPFROMCHAR(ch)      ((MPARAM)(USHORT)(ch))
#define MPFROMSHORT(s)      ((MPARAM)(USHORT)(s))
#define MPFROM2SHORT(s1, s2)((MPARAM)MAKELONG(s1, s2))
#define MPFROMSH2CH(s, uch1, uch2)   ((MPARAM)MAKELONG(s, MAKESHORT(uch1, uch2)))
#define MPFROMLONG(l)       ((MPARAM)(ULONG)(l))
#define PVOIDFROMMP(mp)     ((VOID *)(mp))
#define HWNDFROMMP(mp)      ((HWND)(mp))
#define CHAR1FROMMP(mp)     ((UCHAR)(mp))
#define CHAR2FROMMP(mp)     ((UCHAR)((ULONG)mp >> 8))
#define CHAR3FROMMP(mp)     ((UCHAR)((ULONG)mp >> 16))
#define CHAR4FROMMP(mp)     ((UCHAR)((ULONG)mp >> 24))
#define SHORT1FROMMP(mp)    ((USHORT)(ULONG)(mp))
#define SHORT2FROMMP(mp)    ((USHORT)((ULONG)mp >> 16))
#define LONGFROMMP(mp)      ((ULONG)(mp))
#define MRFROMP(p)          ((MRESULT)(VOID *)(p))
#define MRFROMSHORT(s)      ((MRESULT)(USHORT)(s))
#define MRFROM2SHORT(s1, s2)((MRESULT)MAKELONG(s1, s2))
#define MRFROMLONG(l)       ((MRESULT)(ULONG)(l))
#define PVOIDFROMMR(mr)     ((VOID *)(mr))
#define SHORT1FROMMR(mr)    ((USHORT)((ULONG)mr))
#define SHORT2FROMMR(mr)    ((USHORT)((ULONG)mr >> 16))
#define LONGFROMMR(mr)      ((ULONG)(mr))

#define CLR_FALSE        (-5)
#define CLR_TRUE         (-4)
  #define CLR_BLACK       (-1L)
  #define CLR_BACKGROUND     0L
  #define CLR_BLUE           1L
  #define CLR_RED            2L
  #define CLR_PINK           3L
  #define CLR_GREEN          4L
  #define CLR_CYAN           5L
  #define CLR_YELLOW         6L
  #define CLR_NEUTRAL        7L
  #define CLR_WHITE          (-2L)

  #define HWND_DESKTOP     ((HWND)1)
  #define HWND_TOP         ((HWND)3)
  #define HWND_BOTTOM      ((HWND)4)


#define CS_MOVENOTIFY      0x00000001
#define CS_SIZEREDRAW      0x00000004
#define CS_HITTEST         0x00000008
#define CS_PUBLIC          0x00000010
#define CS_FRAME           0x00000020
#define CS_SYNCPAINT       0x02000000
#define CS_SAVEBITS        0x04000000
#define CS_PARENTCLIP      0x08000000
#define CS_CLIPSIBLINGS    0x10000000
#define CS_CLIPCHILDREN    0x20000000


  #define GPIA_ASSOC       0x4000L

  #define DRO_FILL         1L
  #define DRO_OUTLINE      2L
  #define DRO_OUTLINEFILL  3L

  #define PMERR_INVALID_HAB                   0x104A

  /* ---------- PMWIN entry points ---------- */
  HAB   APIENTRY WinInitialize(ULONG flOptions);
  HMQ   APIENTRY WinCreateMsgQueue(HAB hab, LONG cMsg);
  BOOL  APIENTRY WinDestroyMsgQueue(HMQ hmq);
  BOOL  APIENTRY WinTerminate(HAB hab);
  HDC   APIENTRY WinOpenWindowDC(HWND hwnd);
  HPS   APIENTRY WinGetScreenPS(HWND hwndDesktop);
  BOOL  APIENTRY WinReleasePS(HPS hps);
  HWND  APIENTRY WinCreateWindow(HWND hwndParent, PCSZ pszClass,
                                 PCSZ pszName, ULONG flStyle,
                                 LONG x, LONG y, LONG cx, LONG cy,
                                 HWND hwndOwner, HWND hwndInsertBehind,
                                 ULONG id, PVOID pCtlData, PVOID pPresParams);
  HWND  APIENTRY WinCreateStdWindow(HWND hwndParent, ULONG flStyle,
                                    PULONG pflCreateFlags,
                                    PCSZ pszClientClass, PCSZ pszTitle,
                                    ULONG flClientStyle, HMODULE hmod,
                                    ULONG idResources, HWND *phwndClient);
  HWND  APIENTRY WinWindowFromID(HWND hwndParent, ULONG id);
  BOOL  APIENTRY WinShowWindow(HWND hwnd, BOOL fShow);
  BOOL  APIENTRY WinSetWindowPos(HWND hwnd, HWND hwndInsertBehind,
                                 LONG x, LONG y, LONG cx, LONG cy, ULONG fl);
  BOOL  APIENTRY WinDestroyWindow(HWND hwnd);
  BOOL  APIENTRY WinPostMsg(HWND hwnd, ULONG msg, MPARAM mp1, MPARAM mp2);
  BOOL    APIENTRY WinPeekMsg(HAB,PQMSG,HWND,ULONG,ULONG,ULONG);
  MRESULT APIENTRY WinSendMsg(HWND,ULONG,MPARAM,MPARAM);
  BOOL  APIENTRY WinGetMsg(HAB hab, PQMSG pqmsg, HWND hwndFilter,
                           ULONG msgFirst, ULONG msgLast);
  MRESULT APIENTRY WinDispatchMsg(HAB hab, PQMSG pqmsg);
  HPS   APIENTRY WinBeginPaint(HWND hwnd, HPS hps, PRECTL prcl);
  BOOL  APIENTRY WinEndPaint(HPS hps);

/* ========================================================================= */
/* === PMERR_* / ERRORID for the Win32 build of the GOCA orders tests ====== */
/* ========================================================================= */

/* F_gocaerr.h maps its GOCA_EC_* codes onto the OS/2 PM error numbers.
   On OS/2 they come from the pmerr.h of the toolchain; the Win32 branch
   has no OS/2 headers, so the codes live here.  Values verbatim from the
   authentic pmerr.h (PM Programming Reference, GPI error section). */
#define PMERR_OK                        0x0000
#define PMERR_INV_PATH_ID               0x20AE
#define PMERR_INV_IN_ELEMENT            0x2089
#define PMERR_ELEMENT_INCOMPLETE        0x202A
#define PMERR_ALREADY_IN_ELEMENT        0x2002
#define PMERR_ALREADY_IN_PATH           0x2003
#define PMERR_ALREADY_IN_AREA           0x2001
#define PMERR_AREA_INCOMPLETE           0x2005
#define PMERR_BASE_ERROR                0x2006
#define PMERR_COORDINATE_OVERFLOW       0x2014
#define PMERR_DYNAMIC_SEG_SEQ_ERROR     0x2028
#define PMERR_FONT_NOT_LOADED           0x202F
#define PMERR_INV_ANGLE_PARM            0x203F
#define PMERR_INV_CHAR_ANGLE_ATTR       0x204B
#define PMERR_INV_DRAW_CONTROL          0x2063
#define PMERR_INV_IMAGE_DATA_LENGTH     0x2082
#define PMERR_INV_IMAGE_FORMAT          0x2084
#define PMERR_INV_IN_AREA               0x2085
#define PMERR_INV_IN_IMAGE              0x208A
#define PMERR_INV_LENGTH_OR_COUNT       0x2092
#define PMERR_INV_MARKER_SET_ATTR       0x2099
#define PMERR_INV_MARKER_SYMBOL_ATTR    0x209A
#define PMERR_INV_IN_RETAIN_MODE        0x208C
#define PMERR_INV_IN_SEG                0x208D
#define PMERR_INV_IN_VECTOR_SYMBOL      0x208E
#define PMERR_INV_MULTIPLIER            0x20A7
#define PMERR_INV_ORDER_LENGTH          0x20AA
#define PMERR_INV_PATTERN_ATTR          0x20B0
#define PMERR_INV_PATTERN_SET_ATTR      0x20B2
#define PMERR_INV_RESERVED_FIELD        0x20C1
#define PMERR_INV_RESET_OPTIONS         0x20C2
#define PMERR_INV_SEG_NAME              0x20C8
#define PMERR_NOT_IN_AREA               0x20DD
#define PMERR_PATH_LIMIT_EXCEEDED       0x20ED
#define PMERR_PROLOG_ERROR              0x20F2
#define PMERR_PROLOG_SEG_ATTR_NOT_SET   0x20F3
#define PMERR_SEG_CALL_STACK_FULL       0x20FD
#define PMERR_TRUNCATED_ORDER           0x2107
#define PMERR_INV_IN_PATH               0x208B
#define PMERR_UNSUPPORTED_ATTR_VALUE    0x210A
#define PMERR_INV_CHAR_MODE_ATTR        0x204D

/* ERRORID and its extractors; the macro bodies are the LOUSHORT/HIUSHORT
   definitions of the OS/2 headers, spelled out because the Win32 branch
   does not include os2def.h. */
typedef ULONG ERRORID, *PERRORID;
#define ERRORIDERROR(errid)     ((USHORT)((ULONG)(errid)))
#define ERRORIDSEV(errid)       ((USHORT)(((ULONG)(errid) >> 16) & 0xffff))

/* CharStringPos options the parser's GCHST handling reads.  Values per
   pmgpi.h of the OS/2 toolkits (CHS_LEAVEPOS is documented in the PDRREF
   as "Leave current position at the start of the string"). */
#define CHS_OPAQUE      0x0001
#define CHS_VECTOR      0x0002
#define CHS_LEAVEPOS    0x0008
#define CHS_UNDERSCORE 0x0200
#define CHS_STRIKEOUT  0x0400

#ifdef INCL_WINERRORS

typedef struct _ERRINFO {
    USHORT  cbFixedErrInfo;
    ERRORID idError;
    USHORT  cDetailLevel;
    USHORT  offaoffszMsg;
    USHORT  offBinaryData;
} ERRINFO, *PERRINFO;

BOOL     APIENTRY WinFreeErrorInfo(PERRINFO);
PERRINFO APIENTRY WinGetErrorInfo(HAB);
ERRORID  APIENTRY WinGetLastError(HAB);

#endif

typedef MRESULT (_stdcall FNWP)(HWND,ULONG,MPARAM,MPARAM);
typedef FNWP *PFNWP;

typedef struct _SWP {
    ULONG fl;
    LONG  cy;
    LONG  cx;
    LONG  y;
    LONG  x;
    HWND  hwndInsertBehind;
    HWND  hwnd;
    ULONG ulReserved1;
    ULONG ulReserved2;
} SWP, *PSWP;

#ifdef INCL_WINPOINTERS
typedef struct _POINTERINFO {
    ULONG   fPointer;
    LONG    xHotspot;
    LONG    yHotspot;
    HBITMAP hbmPointer;
    HBITMAP hbmColor;
    HBITMAP hbmMiniPointer;
    HBITMAP hbmMiniColor;
} POINTERINFO, *PPOINTERINFO;
#endif

#if (defined(INCL_GPIBITMAPS) || !defined(INCL_NOCOMMON))

/* Fill options for GpiFloodFill */
#define FF_BOUNDARY                     0L
#define FF_SURFACE                      1L

#endif

#if defined(INCL_GPIPRIMITIVES) || !defined(INCL_NOCOMMON)

#define BA_NOBOUNDARY 0
#define BA_BOUNDARY   1
#define BA_ALTERNATE  0
#define BA_WINDING    2
#define BA_INCL       0
#define BA_EXCL       8

#endif

#define DEV_ERROR                 0
#define DEV_OK                    1
#define DEV_BAD_PARAMETERS        2
#define DEV_WARNING               3
#define DEV_PROP_BUF_TOO_SMALL    4
#define DEV_ITEM_BUF_TOO_SMALL    5
#define DEV_INV_INP_JOBPROPERTIES 6

#if defined(INCL_GPITRANSFORMS)

#define CVTC_WORLD        1
#define CVTC_MODEL        2
#define CVTC_DEFAULTPAGE  3
#define CVTC_PAGE         4
#define CVTC_DEVICE       5

#endif

#if defined(INCL_GPIREGIONS)
#define CRGN_OR   1
#define CRGN_COPY 2
#define CRGN_XOR  4
#define CRGN_AND  6
#define CRGN_DIFF 7

#define EQRGN_ERROR    0
#define EQRGN_NOTEQUAL 1
#define EQRGN_EQUAL    2

#define HRGN_ERROR ((HRGN)-1)

#define PRGN_ERROR   0
#define PRGN_OUTSIDE 1
#define PRGN_INSIDE  2

#define RECTDIR_LFRT_TOPBOT 1
#define RECTDIR_RTLF_TOPBOT 2
#define RECTDIR_LFRT_BOTTOP 3
#define RECTDIR_RTLF_BOTTOP 4

#define RGN_ERROR   0
#define RGN_NULL    1
#define RGN_RECT    2
#define RGN_COMPLEX 3

#define RRGN_ERROR   0
#define RRGN_OUTSIDE 1
#define RRGN_PARTIAL 2
#define RRGN_INSIDE  3

#endif

#ifdef INCL_WINSYS
#define SYSCLR_SHADOWHILITEBGND      (-50)
#define SYSCLR_SHADOWHILITEFGND      (-49)
#define SYSCLR_SHADOWTEXT            (-48)
#define SYSCLR_ENTRYFIELD            (-47)
#define SYSCLR_MENUDISABLEDTEXT      (-46)
#define SYSCLR_MENUHILITE            (-45)
#define SYSCLR_MENUHILITEBGND        (-44)
#define SYSCLR_PAGEBACKGROUND        (-43)
#define SYSCLR_FIELDBACKGROUND       (-42)
#define SYSCLR_BUTTONLIGHT           (-41)
#define SYSCLR_BUTTONMIDDLE          (-40)
#define SYSCLR_BUTTONDARK            (-39)
#define SYSCLR_BUTTONDEFAULT         (-38)
#define SYSCLR_TITLEBOTTOM           (-37)
#define SYSCLR_SHADOW                (-36)
#define SYSCLR_ICONTEXT              (-35)
#define SYSCLR_DIALOGBACKGROUND      (-34)
#define SYSCLR_HILITEFOREGROUND      (-33)
#define SYSCLR_HILITEBACKGROUND      (-32)
#define SYSCLR_INACTIVETITLETEXTBGND (-31)
#define SYSCLR_ACTIVETITLETEXTBGND   (-30)
#define SYSCLR_INACTIVETITLETEXT     (-29)
#define SYSCLR_ACTIVETITLETEXT       (-28)
#define SYSCLR_OUTPUTTEXT            (-27)
#define SYSCLR_WINDOWSTATICTEXT      (-26)
#define SYSCLR_SCROLLBAR             (-25)
#define SYSCLR_BACKGROUND            (-24)
#define SYSCLR_ACTIVETITLE           (-23)
#define SYSCLR_INACTIVETITLE         (-22)
#define SYSCLR_MENU                  (-21)
#define SYSCLR_WINDOW                (-20)
#define SYSCLR_WINDOWFRAME           (-19)
#define SYSCLR_MENUTEXT              (-18)
#define SYSCLR_WINDOWTEXT            (-17)
#define SYSCLR_TITLETEXT             (-16)
#define SYSCLR_ACTIVEBORDER          (-15)
#define SYSCLR_INACTIVEBORDER        (-14)
#define SYSCLR_APPWORKSPACE          (-13)
#define SYSCLR_HELPBACKGROUND        (-12)
#define SYSCLR_HELPTEXT              (-11)
#define SYSCLR_HELPHILITE            (-10)

#define SYSCLR_CSYSCOLORS 41

#endif

#ifdef INCL_WINBUTTONS

#define BS_PUSHBUTTON          0
#define BS_CHECKBOX            1
#define BS_AUTOCHECKBOX        2
#define BS_RADIOBUTTON         3
#define BS_AUTORADIOBUTTON     4
#define BS_3STATE              5
#define BS_AUTO3STATE          6
#define BS_USERBUTTON          7
#define BS_NOTEBOOKBUTTON      8
#define BS_PRIMARYSTYLES  0x000F

#define BS_TEXT           0x0010
#define BS_MINIICON       0x0020
#define BS_BITMAP         0x0040
#define BS_ICON           0x0080
#define BS_HELP           0x0100
#define BS_SYSCOMMAND     0x0200
#define BS_DEFAULT        0x0400
#define BS_NOPOINTERFOCUS 0x0800
#define BS_NOBORDER       0x1000
#define BS_NOCURSORSELECT 0x2000
#define BS_AUTOSIZE       0x4000

#define BN_CLICKED    1
#define BN_DBLCLICKED 2
#define BN_PAINT      3

#define BDS_HILITED  0x0100
#define BDS_DISABLED 0x0200
#define BDS_DEFAULT  0x0400

#define BM_CLICK           0x0120
#define BM_QUERYCHECKINDEX 0x0121
#define BM_QUERYHILITE     0x0122
#define BM_SETHILITE       0x0123
#define BM_QUERYCHECK      0x0124
#define BM_SETCHECK        0x0125
#define BM_SETDEFAULT      0x0126
#define BM_AUTOSIZE        0x0128

#pragma pack(2)

typedef struct _BTNCDATA {
    USHORT  cb;
    USHORT  fsCheckState;
    USHORT  fsHiliteState;
    LHANDLE hImage;
} BTNCDATA, *PBTNCDATA;

#pragma pack()

typedef struct _USERBUTTON {
    HWND  hwnd;
    HPS   hps;
    ULONG fsState;
    ULONG fsStateOld;
} USERBUTTON, *PUSERBUTTON;

#endif

#define WS_GROUP           0x00010000
#define WS_TABSTOP         0x00020000
#define WS_MULTISELECT     0x00040000

#ifdef INCL_WINFRAMECTLS

#define TBM_SETHILITE   0x01e3
#define TBM_QUERYHILITE 0x01e4

#endif

#if defined(INCL_WINFRAMEMGR) || !defined(INCL_NOCOMMON)

#define FCF_TITLEBAR        0x00000001
#define FCF_SYSMENU         0x00000002
#define FCF_MENU            0x00000004
#define FCF_SIZEBORDER      0x00000008
#define FCF_MINBUTTON       0x00000010
#define FCF_MAXBUTTON       0x00000020
#define FCF_MINMAX          0x00000030
#define FCF_VERTSCROLL      0x00000040
#define FCF_HORZSCROLL      0x00000080
#define FCF_DLGBORDER       0x00000100
#define FCF_BORDER          0x00000200
#define FCF_SHELLPOSITION   0x00000400
#define FCF_TASKLIST        0x00000800
#define FCF_NOBYTEALIGN     0x00001000
#define FCF_NOMOVEWITHOWNER 0x00002000
#define FCF_ICON            0x00004000
#define FCF_ACCELTABLE      0x00008000
#define FCF_SYSMODAL        0x00010000
#define FCF_SCREENALIGN     0x00020000
#define FCF_MOUSEALIGN      0x00040000
#define FCF_HIDEBUTTON      0x01000000
#define FCF_HIDEMAX         0x01000020
#define FCF_CLOSEBUTTON     0x04000000
#define FCF_AUTOICON        0x40000000
#define FCF_DBE_APPSTAT     0x80000000

#define FCF_STANDARD        0x0000CC3F

#define FS_ICON            0x00000001
#define FS_ACCELTABLE      0x00000002
#define FS_SHELLPOSITION   0x00000004
#define FS_TASKLIST        0x00000008
#define FS_NOBYTEALIGN     0x00000010
#define FS_NOMOVEWITHOWNER 0x00000020
#define FS_SYSMODAL        0x00000040
#define FS_DLGBORDER       0x00000080
#define FS_BORDER          0x00000100
#define FS_SCREENALIGN     0x00000200
#define FS_MOUSEALIGN      0x00000400
#define FS_SIZEBORDER      0x00000800
#define FS_AUTOICON        0x00001000
#define FS_DBE_APPSTAT     0x00008000

#define FS_STANDARD        0x0000000F

#define FF_FLASHWINDOW     0x0001
#define FF_ACTIVE          0x0002
#define FF_FLASHHILITE     0x0004
#define FF_OWNERHIDDEN     0x0008
#define FF_DLGDISMISSED    0x0010
#define FF_OWNERDISABLED   0x0020
#define FF_SELECTED        0x0040
#define FF_NOACTIVATESWP   0x0080
#define FF_DIALOGBOX       0x0100

#define FI_FRAME           1
#define FI_OWNERHIDE       2
#define FI_ACTIVATEOK      4
#define FI_NOMOVEWITHOWNER 8

#define FID_SYSMENU      0x8002
#define FID_TITLEBAR     0x8003
#define FID_MINMAX       0x8004
#define FID_MENU         0x8005
#define FID_VERTSCROLL   0x8006
#define FID_HORZSCROLL   0x8007
#define FID_CLIENT       0x8008
#define FID_DBE_APPSTAT  0x8010
#define FID_DBE_KBDSTAT  0x8011
#define FID_DBE_PECIC    0x8012
#define FID_DBE_KKPOPUP  0x8013

#define SC_SIZE           0x8000
#define SC_MOVE           0x8001
#define SC_MINIMIZE       0x8002
#define SC_MAXIMIZE       0x8003
#define SC_CLOSE          0x8004
#define SC_NEXT           0x8005
#define SC_APPMENU        0x8006
#define SC_SYSMENU        0x8007
#define SC_RESTORE        0x8008
#define SC_NEXTFRAME      0x8009
#define SC_NEXTWINDOW     0x8010
#define SC_TASKMANAGER    0x8011
#define SC_HELPKEYS       0x8012
#define SC_HELPINDEX      0x8013
#define SC_HELPEXTENDED   0x8014
#define SC_SWITCHPANELIDS 0x8015
#define SC_DBE_FIRST      0x8018
#define SC_DBE_LAST       0x801F
#define SC_BEGINDRAG      0x8020
#define SC_ENDDRAG        0x8021
#define SC_SELECT         0x8022
#define SC_OPEN           0x8023
#define SC_CONTEXTMENU    0x8024
#define SC_CONTEXTHELP    0x8025
#define SC_TEXTEDIT       0x8026
#define SC_BEGINSELECT    0x8027
#define SC_ENDSELECT      0x8028
#define SC_WINDOW         0x8029
#define SC_HIDE           0x802a

#define WM_FLASHWINDOW        0x0040
#define WM_FORMATFRAME        0x0041
#define WM_UPDATEFRAME        0x0042
#define WM_FOCUSCHANGE        0x0043

#define WM_SETBORDERSIZE      0x0044
#define WM_TRACKFRAME         0x0045
#define WM_MINMAXFRAME        0x0046
#define WM_SETICON            0x0047
#define WM_QUERYICON          0x0048
#define WM_SETACCELTABLE      0x0049
#define WM_QUERYACCELTABLE    0x004a
#define WM_TRANSLATEACCEL     0x004b
#define WM_QUERYTRACKINFO     0x004c
#define WM_QUERYBORDERSIZE    0x004d
#define WM_NEXTMENU           0x004e
#define WM_ERASEBACKGROUND    0x004f
#define WM_QUERYFRAMEINFO     0x0050
#define WM_QUERYFOCUSCHAIN    0x0051
#define WM_OWNERPOSCHANGE     0x0052
#define WM_CALCFRAMERECT      0x0053

#define WM_WINDOWPOSCHANGED   0x0055
#define WM_ADJUSTFRAMEPOS     0x0056
#define WM_QUERYFRAMECTLCOUNT 0x0059

#define WM_QUERYHELPINFO      0x005B
#define WM_SETHELPINFO        0x005C
#define WM_ERROR              0x005D
#define WM_REALIZEPALETTE     0x005E

#pragma pack(2)

typedef LHANDLE HSAVEWP;

typedef struct _FRAMECDATA {
    USHORT cb;
    ULONG  flCreateFlags;
    USHORT hmodResources;
    USHORT idResources;
} FRAMECDATA, *PFRAMECDATA;

#pragma pack()

#endif

#ifdef INCL_WINTRACKRECT

#define TF_LEFT              0x0001
#define TF_TOP               0x0002
#define TF_RIGHT             0x0004
#define TF_BOTTOM            0x0008
#define TF_MOVE              0x000F
#define TF_SETPOINTERPOS     0x0010
#define TF_GRID              0x0020
#define TF_STANDARD          0x0040
#define TF_ALLINBOUNDARY     0x0080
#define TF_VALIDATETRACKRECT 0x0100
#define TF_PARTINBOUNDARY    0x0200

typedef struct _TRACKINFO {
    LONG   cxBorder;
    LONG   cyBorder;
    LONG   cxGrid;
    LONG   cyGrid;
    LONG   cxKeyboard;
    LONG   cyKeyboard;
    RECTL  rclTrack;
    RECTL  rclBoundary;
    POINTL ptlMinTrackSize;
    POINTL ptlMaxTrackSize;
    ULONG  fs;
} TRACKINFO, *PTRACKINFO;

#endif

#ifdef INCL_WINMESSAGEMGR

#define HT_NORMAL      0
#define HT_TRANSPARENT (-1)
#define HT_DISCARD     (-2)
#define HT_ERROR       (-3)

#define PM_REMOVE   1
#define PM_NOREMOVE 0

#define BMSG_POST        0x0000
#define BMSG_SEND        0x0001
#define BMSG_POSTQUEUE   0x0002
#define BMSG_DESCENDANTS 0x0004
#define BMSG_FRAMEONLY   0x0008

#define QS_KEY                     0x0001
#define QS_MOUSEBUTTON             0x0002
#define QS_MOUSEMOVE               0x0004
#define QS_MOUSE                   (QS_MOUSEMOVE | QS_MOUSEBUTTON)
#define QS_TIMER                   0x0008
#define QS_PAINT                   0x0010
#define QS_POSTMSG                 0x0020
#define QS_SEM1                    0x0040
#define QS_SEM2                    0x0080
#define QS_SEM3                    0x0100
#define QS_SEM4                    0x0200
#define QS_SENDMSG                 0x0400
#define QS_MSGINPUT                0x0800

#define WPM_TEXT         0x0001
#define WPM_CTLDATA      0x0002
#define WPM_PRESPARAMS   0x0004
#define WPM_CCHTEXT      0x0008
#define WPM_CBCTLDATA    0x0010
#define WPM_CBPRESPARAMS 0x0020

typedef struct _WNDPARAMS {
    ULONG fsStatus;
    ULONG cchText;
    PSZ   pszText;
    ULONG cbPresParams;
    PVOID pPresParams;
    ULONG cbCtlData;
    PVOID pCtlData;
} WNDPARAMS, *PWNDPARAMS;

#define RUM_IN    1
#define RUM_OUT   2
#define RUM_INOUT 3

typedef struct _MQINFO {
    ULONG cb;
    PID   pid;
    TID   tid;
    ULONG cmsgs;
    PVOID pReserved;
} MQINFO, *PMQINFO;

#ifdef INCL_WINTYPES
#define DTYP_USER               (16384)

#define DTYP_CTL_ARRAY          (1)
#define DTYP_CTL_PARRAY         (-1)
#define DTYP_CTL_OFFSET         (2)
#define DTYP_CTL_LENGTH         (3)

#define DTYP_ACCEL              (28)
#define DTYP_ACCELTABLE         (29)
#define DTYP_ARCPARAMS          (38)
#define DTYP_AREABUNDLE         (139)
#define DTYP_ATOM               (90)
#define DTYP_BITMAPINFO         (60)
#define DTYP_BITMAPINFOHEADER   (61)
#define DTYP_BITMAPINFO2        (170)
#define DTYP_BITMAPINFOHEADER2  (171)
#define DTYP_BIT16              (20)
#define DTYP_BIT32              (21)
#define DTYP_BIT8               (19)
#define DTYP_BOOL               (18)
#define DTYP_BTNCDATA           (35)
#define DTYP_BYTE               (13)
#define DTYP_CATCHBUF           (141)
#define DTYP_CHAR               (15)
#define DTYP_CHARBUNDLE         (135)
#define DTYP_CLASSINFO          (95)
#define DTYP_COUNT2             (93)
#define DTYP_COUNT2B            (70)
#define DTYP_COUNT2CH           (82)
#define DTYP_COUNT4             (152)
#define DTYP_COUNT4B            (42)
#define DTYP_CPID               (57)
#define DTYP_CREATESTRUCT       (98)
#define DTYP_CURSORINFO         (34)
#define DTYP_DEVOPENSTRUC       (124)
#define DTYP_DLGTEMPLATE        (96)
#define DTYP_DLGTITEM           (97)
#define DTYP_ENTRYFDATA         (127)
#define DTYP_ERRORID            (45)
#define DTYP_FATTRS             (75)
#define DTYP_FFDESCS            (142)
#define DTYP_FIXED              (99)
#define DTYP_FONTMETRICS        (74)
#define DTYP_FRAMECDATA         (144)
#define DTYP_GRADIENTL          (48)
#define DTYP_HAB                (10)
#define DTYP_HACCEL             (30)
#define DTYP_HAPP               (146)
#define DTYP_HATOMTBL           (91)
#define DTYP_HBITMAP            (62)
#define DTYP_HCINFO             (46)
#define DTYP_HDC                (132)
#define DTYP_HENUM              (117)
#define DTYP_HHEAP              (109)
#define DTYP_HINI               (53)
#define DTYP_HLIB               (147)
#define DTYP_HMF                (85)
#define DTYP_HMQ                (86)
#define DTYP_HPOINTER           (106)
#define DTYP_HPROGRAM           (131)
#define DTYP_HPS                (12)
#define DTYP_HRGN               (116)
#define DTYP_HSEM               (140)
#define DTYP_HSPL               (32)
#define DTYP_HSWITCH            (66)
#define DTYP_HVPS               (58)
#define DTYP_HWND               (11)
#define DTYP_IDENTITY           (133)
#define DTYP_IDENTITY4          (169)
#define DTYP_IMAGEBUNDLE        (136)
#define DTYP_INDEX2             (81)
#define DTYP_IPT                (155)
#define DTYP_KERNINGPAIRS       (118)
#define DTYP_LENGTH2            (68)
#define DTYP_LENGTH4            (69)
#define DTYP_LINEBUNDLE         (137)
#define DTYP_LONG               (25)
#define DTYP_MARKERBUNDLE       (138)
#define DTYP_MATRIXLF           (113)
#define DTYP_MLECTLDATA         (161)
#define DTYP_MLEMARGSTRUCT      (157)
#define DTYP_MLEOVERFLOW        (158)
#define DTYP_OFFSET2B           (112)
#define DTYP_OWNERITEM          (154)
#define DTYP_PID                (92)
#define DTYP_PIX                (156)
#define DTYP_POINTERINFO        (105)
#define DTYP_POINTL             (77)
#define DTYP_PROGCATEGORY       (129)
#define DTYP_PROGRAMENTRY       (128)
#define DTYP_PROGTYPE           (130)
#define DTYP_PROPERTY2          (88)
#define DTYP_PROPERTY4          (89)
#define DTYP_QMSG               (87)
#define DTYP_RECTL              (121)
#define DTYP_RESID              (125)
#define DTYP_RGB                (111)
#define DTYP_RGNRECT            (115)
#define DTYP_SBCDATA            (159)
#define DTYP_SEGOFF             (126)
#define DTYP_SHORT              (23)
#define DTYP_SIZEF              (101)
#define DTYP_SIZEL              (102)
#define DTYP_STRL               (17)
#define DTYP_STR16              (40)
#define DTYP_STR32              (37)
#define DTYP_STR64              (47)
#define DTYP_STR8               (33)
#define DTYP_SWBLOCK            (63)
#define DTYP_SWCNTRL            (64)
#define DTYP_SWENTRY            (65)
#define DTYP_SWP                (31)
#define DTYP_TID                (104)
#define DTYP_TIME               (107)
#define DTYP_TRACKINFO          (73)
#define DTYP_UCHAR              (22)
#define DTYP_ULONG              (26)
#define DTYP_USERBUTTON         (36)
#define DTYP_USHORT             (24)
#define DTYP_WIDTH4             (108)
#define DTYP_WNDPARAMS          (83)
#define DTYP_WNDPROC            (84)
#define DTYP_WPOINT             (59)
#define DTYP_WRECT              (55)
#define DTYP_XYWINSIZE          (52)
#define DTYP_PACCEL             (-28)
#define DTYP_PACCELTABLE        (-29)
#define DTYP_PARCPARAMS         (-38)
#define DTYP_PAREABUNDLE        (-139)
#define DTYP_PATOM              (-90)
#define DTYP_PBITMAPINFO        (-60)
#define DTYP_PBITMAPINFOHEADER  (-61)
#define DTYP_PBITMAPINFO2       (-170)
#define DTYP_PBITMAPINFOHEADER2 (-171)
#define DTYP_PBIT16             (-20)
#define DTYP_PBIT32             (-21)
#define DTYP_PBIT8              (-19)
#define DTYP_PBOOL              (-18)
#define DTYP_PBTNCDATA          (-35)
#define DTYP_PBYTE              (-13)
#define DTYP_PCATCHBUF          (-141)
#define DTYP_PCHAR              (-15)
#define DTYP_PCHARBUNDLE        (-135)
#define DTYP_PCLASSINFO         (-95)
#define DTYP_PCOUNT2            (-93)
#define DTYP_PCOUNT2B           (-70)
#define DTYP_PCOUNT2CH          (-82)
#define DTYP_PCOUNT4            (-152)
#define DTYP_PCOUNT4B           (-42)
#define DTYP_PCPID              (-57)
#define DTYP_PCREATESTRUCT      (-98)
#define DTYP_PCURSORINFO        (-34)
#define DTYP_PDEVOPENSTRUC      (-124)
#define DTYP_PDLGTEMPLATE       (-96)
#define DTYP_PDLGTITEM          (-97)
#define DTYP_PENTRYFDATA        (-127)
#define DTYP_PERRORID           (-45)
#define DTYP_PFATTRS            (-75)
#define DTYP_PFFDESCS           (-142)
#define DTYP_PFIXED             (-99)
#define DTYP_PFONTMETRICS       (-74)
#define DTYP_PFRAMECDATA        (-144)
#define DTYP_PGRADIENTL         (-48)
#define DTYP_PHAB               (-10)
#define DTYP_PHACCEL            (-30)
#define DTYP_PHAPP              (-146)
#define DTYP_PHATOMTBL          (-91)
#define DTYP_PHBITMAP           (-62)
#define DTYP_PHCINFO            (-46)
#define DTYP_PHDC               (-132)
#define DTYP_PHENUM             (-117)
#define DTYP_PHHEAP             (-109)
#define DTYP_PHINI              (-53)
#define DTYP_PHLIB              (-147)
#define DTYP_PHMF               (-85)
#define DTYP_PHMQ               (-86)
#define DTYP_PHPOINTER          (-106)
#define DTYP_PHPROGRAM          (-131)
#define DTYP_PHPS               (-12)
#define DTYP_PHRGN              (-116)
#define DTYP_PHSEM              (-140)
#define DTYP_PHSPL              (-32)
#define DTYP_PHSWITCH           (-66)
#define DTYP_PHVPS              (-58)
#define DTYP_PHWND              (-11)
#define DTYP_PIDENTITY          (-133)
#define DTYP_PIDENTITY4         (-169)
#define DTYP_PIMAGEBUNDLE       (-136)
#define DTYP_PINDEX2            (-81)
#define DTYP_PIPT               (-155)
#define DTYP_PKERNINGPAIRS      (-118)
#define DTYP_PLENGTH2           (-68)
#define DTYP_PLENGTH4           (-69)
#define DTYP_PLINEBUNDLE        (-137)
#define DTYP_PLONG              (-25)
#define DTYP_PMARKERBUNDLE      (-138)
#define DTYP_PMATRIXLF          (-113)
#define DTYP_PMLECTLDATA        (-161)
#define DTYP_PMLEMARGSTRUCT     (-157)
#define DTYP_PMLEOVERFLOW       (-158)
#define DTYP_POFFSET2B          (-112)
#define DTYP_POWNERITEM         (-154)
#define DTYP_PPID               (-92)
#define DTYP_PPIX               (-156)
#define DTYP_PPOINTERINFO       (-105)
#define DTYP_PPOINTL            (-77)
#define DTYP_PPROGCATEGORY      (-129)
#define DTYP_PPROGRAMENTRY      (-128)
#define DTYP_PPROGTYPE          (-130)
#define DTYP_PPROPERTY2         (-88)
#define DTYP_PPROPERTY4         (-89)
#define DTYP_PQMSG              (-87)
#define DTYP_PRECTL             (-121)
#define DTYP_PRESID             (-125)
#define DTYP_PRGB               (-111)
#define DTYP_PRGNRECT           (-115)
#define DTYP_PSBCDATA           (-159)
#define DTYP_PSEGOFF            (-126)
#define DTYP_PSHORT             (-23)
#define DTYP_PSIZEF             (-101)
#define DTYP_PSIZEL             (-102)
#define DTYP_PSTRL              (-17)
#define DTYP_PSTR16             (-40)
#define DTYP_PSTR32             (-37)
#define DTYP_PSTR64             (-47)
#define DTYP_PSTR8              (-33)
#define DTYP_PSWBLOCK           (-63)
#define DTYP_PSWCNTRL           (-64)
#define DTYP_PSWENTRY           (-65)
#define DTYP_PSWP               (-31)
#define DTYP_PTID               (-104)
#define DTYP_PTIME              (-107)
#define DTYP_PTRACKINFO         (-73)
#define DTYP_PUCHAR             (-22)
#define DTYP_PULONG             (-26)
#define DTYP_PUSERBUTTON        (-36)
#define DTYP_PUSHORT            (-24)
#define DTYP_PWIDTH4            (-108)
#define DTYP_PWNDPARAMS         (-83)
#define DTYP_PWNDPROC           (-84)
#define DTYP_PWPOINT            (-59)
#define DTYP_PWRECT             (-55)
#define DTYP_PXYWINSIZE         (-52)
#endif

#endif

#ifdef INCL_WINENTRYFIELDS

#define ES_LEFT       0x00000000
#define ES_CENTER     0x00000001
#define ES_RIGHT      0x00000002
#define ES_AUTOSCROLL 0x00000004
#define ES_MARGIN     0x00000008
#define ES_AUTOTAB    0x00000010
#define ES_READONLY   0x00000020
#define ES_COMMAND    0x00000040
#define ES_UNREADABLE 0x00000080
#define ES_AUTOSIZE   0x00000200

#define ES_ANY        0x00000000
#define ES_SBCS       0x00001000
#define ES_DBCS       0x00002000
#define ES_MIXED      0x00003000

#define CBM_SHOWLIST      0x0170
#define CBM_HILITE        0x0171
#define CBM_ISLISTSHOWING 0x0172

#define CBID_LIST 0x029A
#define CBID_EDIT 0x029B

#define CBN_EFCHANGE 1
#define CBN_EFSCROLL 2
#define CBN_MEMERROR 3
#define CBN_LBSELECT 4
#define CBN_LBSCROLL 5
#define CBN_SHOWLIST 6
#define CBN_ENTER    7

#define CBS_SIMPLE       1
#define CBS_DROPDOWN     2
#define CBS_DROPDOWNLIST 4
#define CBS_COMPATIBLE   8

#define EN_SETFOCUS         0x0001
#define EN_KILLFOCUS        0x0002
#define EN_CHANGE           0x0004
#define EN_SCROLL           0x0008
#define EN_MEMERROR         0x0010
#define EN_OVERFLOW         0x0020
#define EN_INSERTMODETOGGLE 0x0040

#define EM_QUERYCHANGED   0x0140
#define EM_QUERYSEL       0x0141
#define EM_SETSEL         0x0142
#define EM_SETTEXTLIMIT   0x0143
#define EM_CUT            0x0144
#define EM_COPY           0x0145
#define EM_CLEAR          0x0146
#define EM_PASTE          0x0147
#define EM_QUERYFIRSTCHAR 0x0148
#define EM_SETFIRSTCHAR   0x0149
#define EM_QUERYREADONLY  0x014a
#define EM_SETREADONLY    0x014b
#define EM_SETINSERTMODE  0x014c

#pragma pack(2)

typedef struct _COMBOCDATA {
    ULONG cbSize;
    ULONG reserved;
    PVOID pHWXCtlData;
} COMBOCDATA, *PCOMBOCDATA;

typedef struct _ENTRYFDATA {
    USHORT cb;
    USHORT cchEditLimit;
    USHORT ichMinSel;
    USHORT ichMaxSel;
    PVOID  pHWXCtlData;
} ENTRYFDATA, *PENTRYFDATA;

#pragma pack()

#endif

#ifdef INCL_WINMENUS

#define MIT_END             (-1)
#define MIT_NONE            (-1)
#define MIT_MEMERROR        (-1)
#define MIT_ERROR           (-1)
#define MIT_FIRST           (-2)
#define MIT_LAST            (-3)
#define MID_ERROR           (-1)
#define MID_NONE            MIT_NONE

#define MIS_TEXT            0x0001
#define MIS_BITMAP          0x0002
#define MIS_SEPARATOR       0x0004
#define MIS_OWNERDRAW       0x0008
#define MIS_SUBMENU         0x0010
#define MIS_MULTMENU        0x0020
#define MIS_SYSCOMMAND      0x0040
#define MIS_HELP            0x0080
#define MIS_STATIC          0x0100
#define MIS_BUTTONSEPARATOR 0x0200
#define MIS_BREAK           0x0400
#define MIS_BREAKSEPARATOR  0x0800
#define MIS_GROUP           0x1000
#define MIS_SINGLE          0x2000

#define MIA_NODISMISS 0x0020
#define MIA_FRAMED    0x1000
#define MIA_CHECKED   0x2000
#define MIA_DISABLED  0x4000
#define MIA_HILITED   0x8000

#define MS_ACTIONBAR           0x0001
#define MS_TITLEBUTTON         0x0002
#define MS_VERTICALFLIP        0x0004
#define MS_CONDITIONALCASCADE  0x0040

#define PU_POSITIONONITEM   0x0001
#define PU_HCONSTRAIN       0x0002
#define PU_VCONSTRAIN       0x0004
#define PU_NONE             0x0000
#define PU_MOUSEBUTTON1DOWN 0x0008
#define PU_MOUSEBUTTON2DOWN 0x0010
#define PU_MOUSEBUTTON3DOWN 0x0018
#define PU_SELECTITEM       0x0020
#define PU_MOUSEBUTTON1     0x0040
#define PU_MOUSEBUTTON2     0x0080
#define PU_MOUSEBUTTON3     0x0100
#define PU_KEYBOARD         0x0200

#define MM_INSERTITEM          0x0180
#define MM_DELETEITEM          0x0181
#define MM_QUERYITEM           0x0182
#define MM_SETITEM             0x0183
#define MM_QUERYITEMCOUNT      0x0184
#define MM_STARTMENUMODE       0x0185
#define MM_ENDMENUMODE         0x0186
#define MM_REMOVEITEM          0x0188
#define MM_SELECTITEM          0x0189
#define MM_QUERYSELITEMID      0x018a
#define MM_QUERYITEMTEXT       0x018b
#define MM_QUERYITEMTEXTLENGTH 0x018c
#define MM_SETITEMHANDLE       0x018d
#define MM_SETITEMTEXT         0x018e
#define MM_ITEMPOSITIONFROMID  0x018f
#define MM_ITEMIDFROMPOSITION  0x0190
#define MM_QUERYITEMATTR       0x0191
#define MM_SETITEMATTR         0x0192
#define MM_ISITEMVALID         0x0193
#define MM_QUERYITEMRECT       0x0194
#define MM_QUERYDEFAULTITEMID  0x0431
#define MM_SETDEFAULTITEMID    0x0432

#define WinCheckMenuItem(hwndMenu, id, fcheck) \
    ((BOOL)WinSendMsg(hwndMenu, MM_SETITEMATTR, MPFROM2SHORT(id, TRUE), \
    MPFROM2SHORT(MIA_CHECKED, (USHORT)(fcheck) ? MIA_CHECKED : 0)))
#define WinIsMenuItemChecked(hwndMenu, id) \
    ((BOOL)WinSendMsg(hwndMenu, MM_QUERYITEMATTR, \
    MPFROM2SHORT(id, TRUE), MPFROMLONG(MIA_CHECKED)))
#define WinEnableMenuItem(hwndMenu, id, fEnable) \
    ((BOOL)WinSendMsg(hwndMenu, MM_SETITEMATTR, MPFROM2SHORT(id, TRUE), \
    MPFROM2SHORT(MIA_DISABLED, (USHORT)(fEnable) ? 0 : MIA_DISABLED)))
#define WinIsMenuItemEnabled(hwndMenu, id)  \
    (!(BOOL)WinSendMsg(hwndMenu, MM_QUERYITEMATTR, \
    MPFROM2SHORT(id, TRUE), MPFROMLONG(MIA_DISABLED)))
#define WinSetMenuItemText(hwndMenu, id, psz) \
    ((BOOL)WinSendMsg(hwndMenu, MM_SETITEMTEXT, MPFROMLONG(id), MPFROMP(psz)))
#define WinIsMenuItemValid(hwndMenu, id) \
    ((BOOL)WinSendMsg(hwndMenu, MM_ISITEMVALID, MPFROM2SHORT(id, TRUE), MPFROMLONG(FALSE)))

typedef struct _OWNERITEM {
    HWND   hwnd;
    HPS    hps;
    ULONG  fsState;
    ULONG  fsAttribute;
    ULONG  fsStateOld;
    ULONG  fsAttributeOld;
    RECTL  rclItem;
    LONG   idItem;
    ULONG  hItem;
} OWNERITEM, *POWNERITEM;

#pragma pack(2)

typedef struct _MENUITEM {
    SHORT  iPosition;
    USHORT afStyle;
    USHORT afAttribute;
    USHORT id;
    HWND   hwndSubMenu;
    ULONG  hItem;
} MENUITEM, *PMENUITEM;

#pragma pack()

#endif

#ifdef INCL_DOSSEMAPHORES

#define DC_SEM_SHARED   1
#define DCMW_WAIT_ANY   2
#define DCMW_WAIT_ALL   4

#define DCE_POSTONE     0x0800
#define DCE_AUTORESET   0x1000

#define SEM_IMMEDIATE_RETURN 0
#define SEM_INDEFINITE_WAIT  (-1)

typedef VOID    *HSEM;
typedef HSEM    *PHSEM;
typedef ULONG   HMUX, *PHMUX;

typedef struct _SEMRECORD {
    HSEM  hsemCur;
    ULONG ulUser;
} SEMRECORD, *PSEMRECORD;


/* ---------- MuxWait semaphores (Win32 emulation) ----------
* OS/2 HMUX groups several semaphores; DosWaitMuxWaitSem waits on the
* group (WAIT_ANY / WAIT_ALL) and returns the ulUser of the signalled
* record. Emulated with WaitForMultipleObjects. HMUX -> PWQMUX.
* hsemCur in SEMRECORD is an HSEM, which in this emulation is a Win32
* HANDLE produced by DosCreateEventSem / DosCreateMutexSem.
*/
#define F_QMUX_MAX 64   /* WaitForMultipleObjects limit (MAXIMUM_WAIT_OBJECTS) */

typedef struct _WQMUX {
    ULONG  flAttr;                    /* DCMW_WAIT_ANY / DCMW_WAIT_ALL */
    ULONG  cSem;
    HANDLE ahSem[F_QMUX_MAX];
    ULONG  aulUser[F_QMUX_MAX];
} WQMUX, *PWQMUX;

static inline APIRET DosCreateMuxWaitSem(const char *pszName, PHMUX phmux,
    ULONG flAttr, PSEMRECORD pSemRec, ULONG cSem)
{
    PWQMUX q;
    ULONG i;
    (void)pszName;
    if (!phmux) return 1;
    q = (PWQMUX)VirtualAlloc(NULL, sizeof(WQMUX), MEM_COMMIT, PAGE_READWRITE);
    if (!q) return ERROR_QUE_NO_MEMORY;
    q->flAttr = flAttr;
    q->cSem   = 0;
    if (pSemRec && cSem > 0) {
        if (cSem > F_QMUX_MAX) cSem = F_QMUX_MAX;
        for (i = 0; i < cSem; i++) {
            q->ahSem[i]   = (HANDLE)pSemRec[i].hsemCur;
            q->aulUser[i] = pSemRec[i].ulUser;
            q->cSem++;
        }
    }
    *phmux = (HMUX)q;
    return 0;
}

static inline APIRET DosAddMuxWaitSem(HMUX hmux, PSEMRECORD pSemRec)
{
    PWQMUX q = (PWQMUX)hmux;
    if (!q || !pSemRec) return 1;
    if (q->cSem >= F_QMUX_MAX) return ERROR_QUE_NO_MEMORY;
    q->ahSem[q->cSem]   = (HANDLE)pSemRec->hsemCur;
    q->aulUser[q->cSem] = pSemRec->ulUser;
    q->cSem++;
    return 0;
}

static inline APIRET DosDeleteMuxWaitSem(HMUX hmux, HSEM hsem)
{
    PWQMUX q = (PWQMUX)hmux;
    ULONG i;
    if (!q) return 1;
    for (i = 0; i < q->cSem; i++) {
        if (q->ahSem[i] == (HANDLE)hsem) {
            for (; i + 1 < q->cSem; i++) {
                q->ahSem[i]   = q->ahSem[i + 1];
                q->aulUser[i] = q->aulUser[i + 1];
            }
            q->cSem--;
            return 0;
        }
    }
    return 1;
}

static inline APIRET DosWaitMuxWaitSem(HMUX hmux, ULONG ulTimeout, PULONG pulUser)
{
    PWQMUX q = (PWQMUX)hmux;
    DWORD  dwTimeout = (ulTimeout == SEM_INDEFINITE_WAIT)
                       ? INFINITE : (DWORD)ulTimeout;
    BOOL   fWaitAll  = (q && (q->flAttr & DCMW_WAIT_ALL)) ? TRUE : FALSE;
    DWORD  dwWait;
    if (!q || q->cSem == 0) return 1;
    dwWait = WaitForMultipleObjects(q->cSem, q->ahSem, fWaitAll, dwTimeout);
    if (dwWait == WAIT_TIMEOUT) return 1;               /* sem timeout */
    if (dwWait == WAIT_FAILED)  return 1;
    if (!fWaitAll &&
        dwWait >= WAIT_OBJECT_0 && dwWait < WAIT_OBJECT_0 + q->cSem) {
        if (pulUser) *pulUser = q->aulUser[dwWait - WAIT_OBJECT_0];
    } else if (pulUser) {
        *pulUser = 0;
    }
    return 0;
}

static inline APIRET DosQueryMuxWaitSem(HMUX hmux, PULONG pcSem,
    PSEMRECORD pSemRec, PULONG pulFlags)
{
    PWQMUX q = (PWQMUX)hmux;
    ULONG i;
    if (!q) return 1;
    if (pulFlags) *pulFlags = q->flAttr;
    if (pcSem)    *pcSem    = q->cSem;
    if (pSemRec) {
        for (i = 0; i < q->cSem; i++) {
            pSemRec[i].hsemCur = (HSEM)q->ahSem[i];
            pSemRec[i].ulUser  = q->aulUser[i];
        }
    }
    return 0;
}

static inline APIRET DosCloseMuxWaitSem(HMUX hmux)
{
    PWQMUX q = (PWQMUX)hmux;
    if (!q) return 0;
    VirtualFree(q, 0, MEM_RELEASE);
    return 0;
}

  /* ---------- Semaphore helpers for Fs_ClientList ---------- */


  static inline APIRET DosRequestMutexSem(HMTX hmtx, ULONG ulTimeout) {
      DWORD dwTimeout = (ulTimeout == SEM_INDEFINITE_WAIT) ? INFINITE : (DWORD)ulTimeout;
      DWORD dwWait = WaitForSingleObject((HANDLE)hmtx, dwTimeout);
      return (dwWait == WAIT_OBJECT_0 || dwWait == WAIT_ABANDONED) ? 0 : 1;
  }
  static inline APIRET DosReleaseMutexSem(HMTX hmtx) {
      return ReleaseMutex((HANDLE)hmtx) ? 0 : 1;
  }

//APIRET APIENTRY DosWaitMuxWaitSem(HMUX,ULONG,PULONG);

static inline APIRET DosCreateEventSem(const char *pszName, HEV *phev,
                                       ULONG flAttr, BOOL fState)
{
    (void)flAttr;
    *phev = CreateEventA(NULL, TRUE, fState ? TRUE : FALSE, pszName);
    return (*phev != NULL) ? 0 : 1;
}

static inline APIRET DosPostEventSem(HEV hev)
{
    return SetEvent((HANDLE)hev) ? 0 : 1;
}

static inline APIRET DosResetEventSem(HEV hev, PULONG pulPostCt)
{
    BOOL ok = ResetEvent((HANDLE)hev);
    if (pulPostCt) *pulPostCt = 0;
    return ok ? 0 : 1;
}

static inline APIRET DosWaitEventSem(HEV hev, ULONG ulTimeout)
{
    DWORD dwTimeout = (ulTimeout == SEM_INDEFINITE_WAIT)
                      ? INFINITE : (DWORD)ulTimeout;
    DWORD dwWait = WaitForSingleObject((HANDLE)hev, dwTimeout);
    return (dwWait == WAIT_OBJECT_0) ? 0 : 1;
}

static inline APIRET DosCloseEventSem(HEV hev)
{
    return CloseHandle((HANDLE)hev) ? 0 : 1;
}

#endif

#ifdef INC_DOSMISC
#define QSV_MAX_PATH_LENGTH        1
#define QSV_MAX_TEXT_SESSIONS      2
#define QSV_MAX_PM_SESSIONS        3
#define QSV_MAX_VDM_SESSIONS       4
#define QSV_BOOT_DRIVE             5
#define QSV_DYN_PRI_VARIATION      6
#define QSV_MAX_WAIT               7
#define QSV_MIN_SLICE              8
#define QSV_MAX_SLICE              9
#define QSV_PAGE_SIZE             10
#define QSV_VERSION_MAJOR         11
#define QSV_VERSION_MINOR         12
#define QSV_VERSION_REVISION      13
#define QSV_MS_COUNT              14
#define QSV_TIME_LOW              15
#define QSV_TIME_HIGH             16
#define QSV_TOTPHYSMEM            17
#define QSV_TOTRESMEM             18
#define QSV_TOTAVAILMEM           19
#define QSV_MAXPRMEM              20
#define QSV_MAXSHMEM              21
#define QSV_TIMER_INTERVAL        22
#define QSV_MAX_COMP_LENGTH       23
#define QSV_FOREGROUND_FS_SESSION 24
#define QSV_FOREGROUND_PROCESS    25
#define QSV_NUMPROCESSORS         26
#define QSV_MAXHPRMEM             27
#define QSV_MAXHSHMEM             28
#define QSV_MAXPROCESSES          29
#define QSV_VIRTUALADDRESSLIMIT   30
#define QSV_INT10ENABLED          31
#define QSV_MAX                   QSV_INT10ENABLED

__declspec(dllimport) DWORD __stdcall GetTickCount(void);

static inline APIRET DosQuerySysInfo(ULONG iStart, ULONG iLast, PVOID pBuffer, ULONG cbBuf)
{
    if (iStart == QSV_MS_COUNT && iLast == QSV_MS_COUNT && cbBuf >= sizeof(ULONG)) {
        *(ULONG *)pBuffer = (ULONG)GetTickCount();
        return 0;
    }
    return 1;
}

#endif


#ifdef INCL_WINATOM

#define MAKEINTATOM(a)  ((PCH)MAKEULONG(a,0xffff))

typedef ULONG ATOM;
typedef LHANDLE HATOMTBL;

ATOM     APIENTRY WinAddAtom(HATOMTBL,PCSZ);
HATOMTBL APIENTRY WinCreateAtomTable(ULONG,ULONG);
ATOM     APIENTRY WinDeleteAtom(HATOMTBL,ATOM);
HATOMTBL APIENTRY WinDestroyAtomTable(HATOMTBL);
ATOM     APIENTRY WinFindAtom(HATOMTBL,PCSZ);
ULONG    APIENTRY WinQueryAtomLength(HATOMTBL,ATOM);
ULONG    APIENTRY WinQueryAtomName(HATOMTBL,ATOM,PCSZ,ULONG);
ULONG    APIENTRY WinQueryAtomUsage(HATOMTBL,ATOM);
HATOMTBL APIENTRY WinQuerySystemAtomTable(VOID);

#endif

#ifdef INCL_WINWINDOWMGR

#define SWP_SIZE            0x0001
#define SWP_MOVE            0x0002
#define SWP_ZORDER          0x0004
#define SWP_SHOW            0x0008
#define SWP_HIDE            0x0010
#define SWP_NOREDRAW        0x0020
#define SWP_NOADJUST        0x0040
#define SWP_ACTIVATE        0x0080
#define SWP_DEACTIVATE      0x0100
#define SWP_EXTSTATECHANGE  0x0200
#define SWP_MINIMIZE        0x0400
#define SWP_MAXIMIZE        0x0800
#define SWP_RESTORE         0x1000
#define SWP_FOCUSACTIVATE   0x2000
#define SWP_FOCUSDEACTIVATE 0x4000
#define SWP_NOAUTOCLOSE     0x8000

typedef struct _CLASSINFO {
    ULONG     flClassStyle;
    PFNWP     pfnWindowProc;
    ULONG     cbWindowData;
} CLASSINFO, *PCLASSINFO;

HPS     APIENTRY WinBeginPaint(HWND,HPS,PRECTL);
HWND    APIENTRY WinCreateWindow(HWND,PCSZ,PCSZ,ULONG,LONG,LONG,LONG,LONG,HWND,HWND,ULONG,PVOID,PVOID);
MRESULT APIENTRY WinDefWindowProc(HWND,ULONG,MPARAM,MPARAM);
BOOL    APIENTRY WinDestroyWindow(HWND);
BOOL    APIENTRY WinDrawBitmap(HPS,HBITMAP,PRECTL,PPOINTL,LONG,LONG,ULONG);
BOOL    APIENTRY WinDrawBorder(HPS,PRECTL,LONG,LONG,LONG,LONG,ULONG);
LONG    APIENTRY WinDrawText(HPS,LONG,PCH,PRECTL,LONG,LONG,ULONG);
BOOL    APIENTRY WinEnableWindow(HWND,BOOL);
BOOL    APIENTRY WinEnableWindowUpdate(HWND,BOOL);
BOOL    APIENTRY WinEndPaint(HPS);
BOOL    APIENTRY WinFillRect(HPS,PRECTL,LONG);
HPS     APIENTRY WinGetClipPS(HWND,HWND,ULONG);
HPS     APIENTRY WinGetPS(HWND);
HAB     APIENTRY WinInitialize(ULONG);
BOOL    APIENTRY WinInvalidateRect(HWND,PRECTL,BOOL);
BOOL    APIENTRY WinInvalidateRegion(HWND,HRGN,BOOL);
BOOL    APIENTRY WinInvertRect(HPS,PRECTL);
BOOL    APIENTRY WinIsChild(HWND,HWND);
BOOL    APIENTRY WinIsWindow(HAB,HWND);
BOOL    APIENTRY WinIsWindowEnabled(HWND);
BOOL    APIENTRY WinIsWindowShowing(HWND);
BOOL    APIENTRY WinIsWindowVisible(HWND);
LONG    APIENTRY WinLoadMessage(HAB,HMODULE,ULONG,LONG,PSZ);
LONG    APIENTRY WinLoadString(HAB,HMODULE,ULONG,LONG,PSZ);
LONG    APIENTRY WinMultWindowFromIDs(HWND,PHWND,ULONG,ULONG);
HDC     APIENTRY WinOpenWindowDC(HWND);
HAB     APIENTRY WinQueryAnchorBlock(HWND);
HWND    APIENTRY WinQueryDesktopWindow(HAB,HDC);
HWND    APIENTRY WinQueryObjectWindow(HWND);
ULONG   APIENTRY WinQueryVersion(HAB);
HWND    APIENTRY WinQueryWindow(HWND,LONG);
BOOL    APIENTRY WinQueryWindowPos(HWND,PSWP);
//BOOL    APIENTRY WinQueryWindowProcess(HWND,PPID,PTID);
BOOL    APIENTRY WinQueryWindowRect(HWND,PRECTL);
LONG    APIENTRY WinQueryWindowText(HWND,LONG,PCH);
LONG    APIENTRY WinQueryWindowTextLength(HWND);
BOOL    APIENTRY WinRegisterClass(HAB,PCSZ,PFNWP,ULONG,ULONG);
BOOL    APIENTRY WinReleasePS(HPS);
LONG    APIENTRY WinScrollWindow(HWND,LONG,LONG,PRECTL,PRECTL,HRGN,PRECTL,ULONG);
BOOL    APIENTRY WinSetActiveWindow(HWND,HWND);
BOOL    APIENTRY WinSetMultWindowPos(HAB,PSWP,ULONG);
BOOL    APIENTRY WinSetOwner(HWND,HWND);
BOOL    APIENTRY WinSetParent(HWND,HWND,BOOL);
BOOL    APIENTRY WinSetSysModalWindow(HWND,HWND);
BOOL    APIENTRY WinSetWindowPos(HWND,HWND,LONG,LONG,LONG,LONG,ULONG);
BOOL    APIENTRY WinSetWindowText(HWND,PCSZ);
BOOL    APIENTRY WinShowWindow(HWND,BOOL);
BOOL    APIENTRY WinTerminate(HAB);
BOOL    APIENTRY WinUpdateWindow(HWND);
HWND    APIENTRY WinWindowFromID(HWND,ULONG);
PFNWP   APIENTRY WinSubclassWindow(HWND,PFNWP);

#endif

static HANDLE g_critSecMtx     = NULL;
static LONG   g_critSecMtxInit = 0;

static inline APIRET DosEnterCritSec(VOID)
{
    if (InterlockedCompareExchange(&g_critSecMtxInit, 1, 0) == 0) {
        g_critSecMtx = CreateMutexA(NULL, FALSE, NULL);
        g_critSecMtxInit = 2;
    } else {
        while (g_critSecMtxInit != 2) Sleep(0);
    }
    if (g_critSecMtx) WaitForSingleObject(g_critSecMtx, INFINITE);
    return 0;
}

static inline APIRET DosExitCritSec(VOID)
{
    if (g_critSecMtx) ReleaseMutex(g_critSecMtx);
    return 0;
}


#ifdef __cplusplus
  }
#endif

#endif F_WINOS2_H
