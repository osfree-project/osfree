#include "pmwinx.h"

/* Структура OPENFILENAMEA Win32 */
typedef struct _OPENFILENAME32 {
    DWORD       lStructSize;
    HWND32      hwndOwner;
    HINSTANCE32 hInstance;
    LPCSTR      lpstrFilter;
    LPSTR       lpstrCustomFilter;
    DWORD       nMaxCustFilter;
    DWORD       nFilterIndex;
    LPSTR       lpstrFile;
    DWORD       nMaxFile;
    LPSTR       lpstrFileTitle;
    DWORD       nMaxFileTitle;
    LPCSTR      lpstrInitialDir;
    LPCSTR      lpstrTitle;
    DWORD       Flags;
    WORD        nFileOffset;
    WORD        nFileExtension;
    LPCSTR      lpstrDefExt;
    LPARAM      lCustData;
    LPVOID      lpfnHook;
    LPCSTR      lpTemplateName;
} OPENFILENAME32, *LPOPENFILENAME32;

static BOOL32 RunFileDialog(LPOPENFILENAME32 lpofn, BOOL isSave) {
    FILEDLG fd;
    if (!lpofn || !lpofn->lpstrFile) return FALSE;

    memset(&fd, 0, sizeof(fd));
    fd.cbSize = sizeof(FILEDLG);
    fd.fl = FDS_CENTER | (isSave ? FDS_SAVEAS_DIALOG : FDS_OPEN_DIALOG);
    fd.pszTitle = (PSZ)(lpofn->lpstrTitle ? lpofn->lpstrTitle : (isSave ? "Save As" : "Open"));
    strncpy(fd.szFullFile, lpofn->lpstrFile, CCHMAXPATH - 1);

    if (WinFileDlg(HWND_DESKTOP, lpofn->hwndOwner ? (HWND)lpofn->hwndOwner : HWND_DESKTOP, &fd) == NULLHANDLE) {
        return FALSE;
    }
    if (fd.lReturn != DID_OK) return FALSE;

    strncpy(lpofn->lpstrFile, fd.szFullFile, lpofn->nMaxFile - 1);
    lpofn->lpstrFile[lpofn->nMaxFile - 1] = '\0';
    return TRUE;
}

/* Ординал @329: GetOpenFileNameA */
BOOL32 APIENTRY GETOPENFILENAME(LPOPENFILENAME32 lpofn) {
    return RunFileDialog(lpofn, FALSE);
}

/* Ординал @350: GetSaveFileNameA */
BOOL32 APIENTRY GETSAVEFILENAME(LPOPENFILENAME32 lpofn) {
    return RunFileDialog(lpofn, TRUE);
}

/* Ординал @37: ChooseFontA */
BOOL32 APIENTRY CHOOSEFONT(LPVOID lpcf) {
    FONTDLG fd;
    memset(&fd, 0, sizeof(fd));
    fd.cbSize = sizeof(FONTDLG);
    fd.fl = FNTS_CENTER;
    fd.pszTitle = (PSZ)"Font";
    return (WinFontDlg(HWND_DESKTOP, HWND_DESKTOP, &fd) != NULLHANDLE && fd.lReturn == DID_OK);
}

/* Ординал @1024: ShellExecuteA */
HINSTANCE32 APIENTRY SHELLEXECUTE(HWND32 hwnd, LPCSTR lpOperation, LPCSTR lpFile,
                                  LPCSTR lpParameters, LPCSTR lpDirectory, int nShowCmd) {
    STARTDATA sd;
    ULONG sid = 0;
    PID pid = 0;
    char objBuf[256];

    if (!lpFile) return (HINSTANCE32)2; /* ERROR_FILE_NOT_FOUND */

    memset(&sd, 0, sizeof(sd));
    sd.Length        = sizeof(STARTDATA);
    sd.Related       = SSF_RELATED_INDEPENDENT;
    sd.FgBg          = (nShowCmd == 0) ? SSF_FGBG_BACK : SSF_FGBG_FORE;
    sd.PgmName       = (PSZ)lpFile;
    sd.PgmInputs     = (PSZ)lpParameters;
    sd.ObjectBuffer  = objBuf;
    sd.ObjectBuffLen = sizeof(objBuf);

    if (DosStartSession(&sd, &sid, &pid) == NO_ERROR) {
        return (HINSTANCE32)33; /* > 32 означает успех в Win32 ShellExecute */
    }
    return (HINSTANCE32)2;
}

/* Ординал @714: WinExec */
UINT APIENTRY WINEXEC(LPCSTR lpCmdLine, UINT uCmdShow) {
    return (UINT)SHELLEXECUTE(0, "open", lpCmdLine, NULL, NULL, (int)uCmdShow);
}

