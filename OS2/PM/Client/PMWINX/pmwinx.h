#ifndef _PMWINX_H_
#define _PMWINX_H_

#define INCL_WIN
#define INCL_GPI
#define INCL_DOS
#define INCL_DOSERRORS
#define INCL_DEV
#include <os2.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>

/* =========================================================================
 * 1. БАЗОВЫЕ ТИПЫ WIN32 API (совместимые с 32-битным ABI OS/2)
 * ========================================================================= */
typedef unsigned long       DWORD;
typedef unsigned short      WORD;
typedef unsigned char       BYTE;
typedef int                 BOOL32;
typedef unsigned int        UINT;
typedef long                LONG32;
typedef unsigned long       ULONG32;
typedef long                LRESULT;
typedef unsigned long       WPARAM;
typedef long                LPARAM;
typedef void*               LPVOID;
typedef const void*         LPCVOID;
typedef char*               LPSTR;
typedef const char*         LPCSTR;
typedef wchar_t*            LPWSTR;
typedef const wchar_t*      LPCWSTR;

typedef LHANDLE             HANDLE32;
typedef LHANDLE             HWND32;
typedef LHANDLE             HDC32;
typedef LHANDLE             HINSTANCE32;
typedef LHANDLE             HMODULE32;
typedef LHANDLE             HMENU32;
typedef LHANDLE             HICON32;
typedef LHANDLE             HCURSOR32;
typedef LHANDLE             HBRUSH32;
typedef LHANDLE             HPEN32;
typedef LHANDLE             HFONT32;
typedef LHANDLE             HBITMAP32;
typedef LHANDLE             HRGN32;
typedef LHANDLE             HPALETTE32;
typedef LHANDLE             HGDIOBJ32;
typedef LHANDLE             HACCEL32;
typedef WORD                ATOM32;

typedef LRESULT (APIENTRY *WNDPROC32)(HWND32, UINT, WPARAM, LPARAM);
typedef BOOL32  (APIENTRY *DLGPROC32)(HWND32, UINT, WPARAM, LPARAM);
typedef DWORD   (APIENTRY *LPTHREAD_START_ROUTINE)(LPVOID);

/* Структуры геометрии Win32 */
typedef struct _POINT32 {
    LONG32 x;
    LONG32 y;
} POINT32, *LPPOINT32;

typedef struct _SIZE32 {
    LONG32 cx;
    LONG32 cy;
} SIZE32, *LPSIZE32;

typedef struct _RECT32 {
    LONG32 left;
    LONG32 top;
    LONG32 right;
    LONG32 bottom;
} RECT32, *LPRECT32;

typedef struct _MSG32 {
    HWND32  hwnd;
    UINT    message;
    WPARAM  wParam;
    LPARAM  lParam;
    DWORD   time;
    POINT32 pt;
} MSG32, *LPMSG32;

/* =========================================================================
 * 2. ВНУТРЕННИЕ СТРУКТУРЫ ТРАНСЛЯЦИИ (WIN32 <-> OS/2 PM)
 * ========================================================================= */
#define HTYPE_NONE      0
#define HTYPE_WINDOW    1
#define HTYPE_DC        2
#define HTYPE_PEN       3
#define HTYPE_BRUSH     4
#define HTYPE_FONT      5
#define HTYPE_BITMAP    6
#define HTYPE_REGION    7
#define HTYPE_PALETTE   8
#define HTYPE_FILE      9
#define HTYPE_THREAD    10
#define HTYPE_EVENT     11
#define HTYPE_MUTEX     12
#define HTYPE_SEMAPHORE 13

typedef struct _OBJ_HEADER {
    DWORD magic;
    int   type;
    int   ref_count;
} OBJ_HEADER;

#define OBJ_MAGIC 0x584E4957UL /* 'WINX' */

/* Контекст устройства Win32 поверх Presentation Space OS/2 */
typedef struct _WIN32_DC {
    OBJ_HEADER hdr;
    HPS        hps;
    HDC        hdc_os2;
    HWND       hwnd_os2;
    BOOL       is_allocated;
    BOOL       is_memory_dc;
    LONG32     width;
    LONG32     height;
    DWORD      text_color;
    DWORD      bk_color;
    int        bk_mode;
    int        rop2;
    POINT32    cur_pos;
    HGDIOBJ32  cur_pen;
    HGDIOBJ32  cur_brush;
    HGDIOBJ32  cur_font;
    HGDIOBJ32  cur_bitmap;
    HRGN32     cur_rgn;
} WIN32_DC;

/* Окно Win32 поверх окна OS/2 PM */
typedef struct _WIN32_WND {
    OBJ_HEADER hdr;
    HWND       hwnd_frame;   /* Рамка OS/2 (FID_FRAME) */
    HWND       hwnd_client;  /* Клиентская область OS/2 (FID_CLIENT) */
    WNDPROC32  wndproc;      /* Оконная процедура Win32 */
    DWORD      style;        /* Стили WS_* */
    DWORD      ex_style;     /* Расширенные стили WS_EX_* */
    LONG32     user_data;    /* GWL_USERDATA */
    LONG32     wnd_id;       /* GWL_ID */
    HMENU32    hmenu;
    HINSTANCE32 hinstance;
    char       class_name[128];
} WIN32_WND;

/* Вспомогательные функции трансляции координат (инверсия оси Y) */
LONG32 Win32YToOS2(HWND hwnd, LONG32 y_win32);
LONG32 OS2YToWin32(HWND hwnd, LONG32 y_os2);
void   Win32RectToOS2(HWND hwnd, const RECT32 *rcWin, RECTL *rcOS2);
void   OS2RectToWin32(HWND hwnd, const RECTL *rcOS2, RECT32 *rcWin);

/* Глобальные переменные состояния подсистемы Open32 */
extern HAB   g_hab;
extern HMQ   g_hmq;
extern DWORD g_last_error;

void SetLastError32(DWORD err);

#endif /* _PMWINX_H_ */


