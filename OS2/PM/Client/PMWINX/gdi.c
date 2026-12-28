#include "pmwinx.h"

/* =========================================================================
 * 1. СТРУКТУРЫ GDI-ОБЪЕКТОВ И ВСПОМОГАТЕЛЬНЫЕ ФУНКЦИИ ЦВЕТА / КООРДИНАТ
 * ========================================================================= */
typedef struct _WIN32_GDI_OBJ {
    OBJ_HEADER hdr;
    DWORD      color;
    int        style;
    int        width;
    HBITMAP    hbm_os2;
    HRGN       hrgn_os2;
    FATTRS     fattrs;
    LONG32     font_height;
    char       face_name[32];
} WIN32_GDI_OBJ;

/* Конвертация Win32 COLORREF (0x00BBGGRR) в OS/2 RGB (0x00RRGGBB) */
static LONG32 Win32ColorToOS2(DWORD cr) {
    BYTE r = (BYTE)(cr & 0xFF);
    BYTE g = (BYTE)((cr >> 8) & 0xFF);
    BYTE b = (BYTE)((cr >> 16) & 0xFF);
    return ((LONG32)r << 16) | ((LONG32)g << 8) | (LONG32)b;
}

/* Получение текущей высоты поверхности рисования для инверсии оси Y */
static LONG32 GetDCHeight(WIN32_DC *pdc) {
    SWP swp;
    if (!pdc) return 0;
    if (pdc->hwnd_os2 && WinQueryWindowPos(pdc->hwnd_os2, &swp)) {
        return swp.cy;
    }
    return pdc->height;
}

static LONG32 DCYToOS2(WIN32_DC *pdc, LONG32 y_win32) {
    LONG32 h = GetDCHeight(pdc);
    return (h > 0) ? (h - y_win32) : y_win32;
}

/* Переключение HPS в режим прямого RGB (LCOLF_RGB) */
static void EnsureRGBMode(WIN32_DC *pdc) {
    if (pdc && pdc->hps) {
        GpiCreateLogColorTable(pdc->hps, 0, LCOLF_RGB, 0, 0, NULL);
    }
}

/* =========================================================================
 * 2. КОНТЕКСТЫ УСТРОЙСТВ (GetDC, ReleaseDC, CreateCompatibleDC, DeleteDC)
 * ========================================================================= */

/* Ординал @263: GetDC */
HDC32 APIENTRY GETDC(HWND32 hWnd) {
    HWND hwnd = hWnd ? (HWND)hWnd : HWND_DESKTOP;
    HPS hps = WinGetPS(hwnd);
    WIN32_DC *pdc;

    if (!hps) return 0;
    pdc = (WIN32_DC *)HPSTOHDC(hps);
    if (pdc) {
        SWP swp;
        pdc->hwnd_os2     = hwnd;
        pdc->is_allocated = TRUE;
        if (WinQueryWindowPos(hwnd, &swp)) {
            pdc->width  = swp.cx;
            pdc->height = swp.cy;
        }
        EnsureRGBMode(pdc);
    }
    return (HDC32)pdc;
}

/* Ординал @560: ReleaseDC */
int APIENTRY RELEASEDC(HWND32 hWnd, HDC32 hDC) {
    WIN32_DC *pdc = (WIN32_DC *)hDC;
    if (!pdc || pdc->hdr.magic != OBJ_MAGIC) return 0;
    if (pdc->is_allocated && pdc->hps) {
        WinReleasePS(pdc->hps);
    }
    free(pdc);
    return 1;
}

/* Ординал @62: CreateCompatibleDC */
HDC32 APIENTRY CREATECOMPATIBLEDC(HDC32 hdc) {
    DEVOPENSTRUC dop;
    HDC hdc_mem;
    HPS hps_mem;
    SIZEL sizl = {0, 0};
    WIN32_DC *pdc;

    memset(&dop, 0, sizeof(dop));
    dop.pszLogAddress = (PSZ)"DISPLAY";
    dop.pszDriverName = (PSZ)"DISPLAY";

    hdc_mem = DevOpenDC(g_hab, OD_MEMORY, (PSZ)"*", 2, (PDEVOPENDATA)&dop, NULLHANDLE);
    if (!hdc_mem) return 0;

    hps_mem = GpiCreatePS(g_hab, hdc_mem, &sizl, PU_PELS | GPIF_DEFAULT | GPIT_MICRO | GPIA_ASSOC);
    if (!hps_mem) {
        DevCloseDC(hdc_mem);
        return 0;
    }

    pdc = (WIN32_DC *)calloc(1, sizeof(WIN32_DC));
    pdc->hdr.magic    = OBJ_MAGIC;
    pdc->hdr.type     = HTYPE_DC;
    pdc->hps          = hps_mem;
    pdc->hdc_os2      = hdc_mem;
    pdc->is_memory_dc = TRUE;
    pdc->is_allocated = TRUE;
    EnsureRGBMode(pdc);
    return (HDC32)pdc;
}

/* Ординал @135: DeleteDC */
BOOL32 APIENTRY DELETEDC(HDC32 hdc) {
    WIN32_DC *pdc = (WIN32_DC *)hdc;
    if (!pdc || pdc->hdr.magic != OBJ_MAGIC) return FALSE;
    if (pdc->is_memory_dc) {
        GpiAssociate(pdc->hps, NULLHANDLE);
        GpiDestroyPS(pdc->hps);
        DevCloseDC(pdc->hdc_os2);
    }
    free(pdc);
    return TRUE;
}

/* Ординалы @576, @572: SaveDC / RestoreDC */
int APIENTRY SAVEDC(HDC32 hdc) {
    WIN32_DC *pdc = (WIN32_DC *)hdc;
    return pdc ? (int)GpiSavePS(pdc->hps) : 0;
}

BOOL32 APIENTRY RESTOREDC(HDC32 hdc, int nSavedDC) {
    WIN32_DC *pdc = (WIN32_DC *)hdc;
    return pdc ? GpiRestorePS(pdc->hps, nSavedDC) : FALSE;
}

/* =========================================================================
 * 3. ОБЪЕКТЫ GDI (Перья, кисти, шрифты, битмапы, регионы, SelectObject)
 * ========================================================================= */

/* Ординал @87: CreatePen */
HPEN32 APIENTRY CREATEPEN(int fnPenStyle, int nWidth, DWORD crColor) {
    WIN32_GDI_OBJ *obj = (WIN32_GDI_OBJ *)calloc(1, sizeof(WIN32_GDI_OBJ));
    if (!obj) return 0;
    obj->hdr.magic = OBJ_MAGIC;
    obj->hdr.type  = HTYPE_PEN;
    obj->style     = fnPenStyle;
    obj->width     = nWidth > 0 ? nWidth : 1;
    obj->color     = crColor;
    return (HPEN32)obj;
}

/* Ординал @97: CreateSolidBrush */
HBRUSH32 APIENTRY CREATESOLIDBRUSH(DWORD crColor) {
    WIN32_GDI_OBJ *obj = (WIN32_GDI_OBJ *)calloc(1, sizeof(WIN32_GDI_OBJ));
    if (!obj) return 0;
    obj->hdr.magic = OBJ_MAGIC;
    obj->hdr.type  = HTYPE_BRUSH;
    obj->color     = crColor;
    return (HBRUSH32)obj;
}

/* Ординал @75: CreateFontA */
HFONT32 APIENTRY CREATEFONT(int nHeight, int nWidth, int nEscapement, int nOrientation,
                            int fnWeight, DWORD fdwItalic, DWORD fdwUnderline, DWORD fdwStrikeOut,
                            DWORD fdwCharSet, DWORD fdwOutputPrecision, DWORD fdwClipPrecision,
                            DWORD fdwQuality, DWORD fdwPitchAndFamily, LPCSTR lpszFace) {
    WIN32_GDI_OBJ *obj = (WIN32_GDI_OBJ *)calloc(1, sizeof(WIN32_GDI_OBJ));
    if (!obj) return 0;
    obj->hdr.magic   = OBJ_MAGIC;
    obj->hdr.type    = HTYPE_FONT;
    obj->font_height = (nHeight < 0) ? -nHeight : (nHeight > 0 ? nHeight : 12);

    memset(&obj->fattrs, 0, sizeof(FATTRS));
    obj->fattrs.usRecordLength = sizeof(FATTRS);
    if (fdwItalic)    obj->fattrs.fsSelection |= FATTR_SEL_ITALIC;
    if (fdwUnderline) obj->fattrs.fsSelection |= FATTR_SEL_UNDERSCORE;
    if (fdwStrikeOut) obj->fattrs.fsSelection |= FATTR_SEL_STRIKEOUT;
    if (fnWeight >= 700) obj->fattrs.fsSelection |= FATTR_SEL_BOLD;
    if (lpszFace) {
        strncpy(obj->fattrs.szFacename, lpszFace, FACESIZE - 1);
    }
    return (HFONT32)obj;
}

/* Ординал @61: CreateCompatibleBitmap */
HBITMAP32 APIENTRY CREATECOMPATIBLEBITMAP(HDC32 hdc, int nWidth, int nHeight) {
    WIN32_DC *pdc = (WIN32_DC *)hdc;
    BITMAPINFOHEADER2 bih;
    WIN32_GDI_OBJ *obj;
    HBITMAP hbm;

    if (!pdc) return 0;
    memset(&bih, 0, sizeof(bih));
    bih.cbFix     = sizeof(BITMAPINFOHEADER2);
    bih.cx        = nWidth;
    bih.cy        = nHeight;
    bih.cPlanes   = 1;
    bih.cBitCount = 24;

    hbm = GpiCreateBitmap(pdc->hps, &bih, 0, NULL, NULL);
    if (!hbm) return 0;

    obj = (WIN32_GDI_OBJ *)calloc(1, sizeof(WIN32_GDI_OBJ));
    obj->hdr.magic = OBJ_MAGIC;
    obj->hdr.type  = HTYPE_BITMAP;
    obj->hbm_os2   = hbm;
    obj->width     = nWidth;
    obj->height    = nHeight;
    return (HBITMAP32)obj;
}

/* Ординал @353: GetStockObject */
HGDIOBJ32 APIENTRY GETSTOCKOBJECT(int fnObject) {
    switch (fnObject) {
        case 0: return CREATESOLIDBRUSH(0x00FFFFFFUL); /* WHITE_BRUSH */
        case 1: return CREATESOLIDBRUSH(0x00C0C0C0UL); /* LTGRAY_BRUSH */
        case 2: return CREATESOLIDBRUSH(0x00808080UL); /* GRAY_BRUSH */
        case 3: return CREATESOLIDBRUSH(0x00404040UL); /* DKGRAY_BRUSH */
        case 4: return CREATESOLIDBRUSH(0x00000000UL); /* BLACK_BRUSH */
        case 6: return CREATEPEN(0, 1, 0x00FFFFFFUL);  /* WHITE_PEN */
        case 7: return CREATEPEN(0, 1, 0x00000000UL);  /* BLACK_PEN */
        default: return CREATEFONT(12, 0, 0, 0, 400, 0, 0, 0, 0, 0, 0, 0, 0, "System VIO");
    }
}

/* Ординал @585: SelectObject */
HGDIOBJ32 APIENTRY SELECTOBJECT(HDC32 hdc, HGDIOBJ32 hgdiobj) {
    WIN32_DC *pdc = (WIN32_DC *)hdc;
    WIN32_GDI_OBJ *obj = (WIN32_GDI_OBJ *)hgdiobj;
    HGDIOBJ32 prev = 0;

    if (!pdc || !obj || obj->hdr.magic != OBJ_MAGIC) return 0;

    switch (obj->hdr.type) {
        case HTYPE_PEN:
            prev = pdc->cur_pen;
            pdc->cur_pen = hgdiobj;
            GpiSetColor(pdc->hps, Win32ColorToOS2(obj->color));
            GpiSetLineWidth(pdc->hps, MAKEFIXED(obj->width, 0));
            break;
        case HTYPE_BRUSH:
            prev = pdc->cur_brush;
            pdc->cur_brush = hgdiobj;
            GpiSetBackColor(pdc->hps, Win32ColorToOS2(obj->color));
            break;
        case HTYPE_FONT: {
            SIZEF charBox;
            prev = pdc->cur_font;
            pdc->cur_font = hgdiobj;
            GpiCreateLogFont(pdc->hps, NULL, 1, &obj->fattrs);
            GpiSetCharSet(pdc->hps, 1);
            charBox.cx = MAKEFIXED(obj->font_height, 0);
            charBox.cy = MAKEFIXED(obj->font_height, 0);
            GpiSetCharBox(pdc->hps, &charBox);
            break;
        }
        case HTYPE_BITMAP:
            prev = pdc->cur_bitmap;
            pdc->cur_bitmap = hgdiobj;
            pdc->width  = obj->width;
            pdc->height = obj->height;
            GpiSetBitmap(pdc->hps, obj->hbm_os2);
            break;
    }
    return prev;
}

/* Ординал @140: DeleteObject / @6008: WinDeleteGraphicsObjectHandle */
BOOL32 APIENTRY DELETEOBJECT(HGDIOBJ32 hObject) {
    WIN32_GDI_OBJ *obj = (WIN32_GDI_OBJ *)hObject;
    if (!obj || obj->hdr.magic != OBJ_MAGIC) return FALSE;
    if (obj->hdr.type == HTYPE_BITMAP && obj->hbm_os2) {
        GpiDeleteBitmap(obj->hbm_os2);
    } else if (obj->hdr.type == HTYPE_REGION && obj->hrgn_os2) {
        GpiDestroyRegion(NULLHANDLE, obj->hrgn_os2);
    }
    free(obj);
    return TRUE;
}

BOOL32 APIENTRY WINDELETEGRAPHICSOBJECTHANDLE(HGDIOBJ32 hObj) {
    return DELETEOBJECT(hObj);
}

/* =========================================================================
 * 4. ПРИМИТИВЫ РИСОВАНИЯ, ТЕКСТ И БЛИТТИНГ (LineTo, Rectangle, TextOut, BitBlt)
 * ========================================================================= */

/* Ординал @491: MoveToEx / @456: LineTo */
BOOL32 APIENTRY MOVETOEX(HDC32 hdc, int X, int Y, LPPOINT32 lpPoint) {
    WIN32_DC *pdc = (WIN32_DC *)hdc;
    POINTL ptl;
if (!pdc) return FALSE;
if (lpPoint) *lpPoint = pdc->cur_pos;
pdc->cur_pos.x = X;
pdc->cur_pos.y = Y;
ptl.x = X;
ptl.y = DCYToOS2(pdc, Y);
return GpiMove(pdc->hps, &ptl);
}
BOOL32 APIENTRY LINETO(HDC32 hdc, int nXEnd, int nYEnd) {
WIN32_DC *pdc = (WIN32_DC *)hdc;
POINTL ptl;
if (!pdc) return FALSE;
pdc->cur_pos.x = nXEnd;
pdc->cur_pos.y = nYEnd;
ptl.x = nXEnd;
ptl.y = DCYToOS2(pdc, nYEnd);
return (GpiLine(pdc->hps, &ptl) != GPI_ERROR);
}
/* Ординал @634: SetPixel / @335: GetPixel */
DWORD APIENTRY SETPIXEL(HDC32 hdc, int X, int Y, DWORD crColor) {
WIN32_DC *pdc = (WIN32_DC *)hdc;
POINTL ptl;
if (!pdc) return 0xFFFFFFFFUL;
ptl.x = X;
ptl.y = DCYToOS2(pdc, Y);
GpiSetColor(pdc->hps, Win32ColorToOS2(crColor));
GpiSetPel(pdc->hps, &ptl);
return crColor;
}
DWORD APIENTRY GETPIXEL(HDC32 hdc, int nXPos, int nYPos) {
WIN32_DC *pdc = (WIN32_DC *)hdc;
POINTL ptl;
LONG32 c;
if (!pdc) return 0xFFFFFFFFUL;
ptl.x = nXPos;
ptl.y = DCYToOS2(pdc, nYPos);
c = GpiQueryPel(pdc->hps, &ptl);
return (((c & 0xFF) << 16) | (c & 0xFF00) | ((c >> 16) & 0xFF));
}
/* Ординал @539: Rectangle / @207: FillRect */
BOOL32 APIENTRY RECTANGLE(HDC32 hdc, int nLeftRect, int nTopRect, int nRightRect, int nBottomRect) {
WIN32_DC *pdc = (WIN32_DC *)hdc;
POINTL p1, p2;
if (!pdc) return FALSE;
p1.x = nLeftRect;
p1.y = DCYToOS2(pdc, nBottomRect);
p2.x = nRightRect - 1;
p2.y = DCYToOS2(pdc, nTopRect) - 1;
if (pdc->cur_brush) {
WIN32_GDI_OBJ *br = (WIN32_GDI_OBJ *)pdc->cur_brush;
GpiSetColor(pdc->hps, Win32ColorToOS2(br->color));
GpiMove(pdc->hps, &p1);
GpiBox(pdc->hps, DRO_FILL, &p2, 0, 0);
}
if (pdc->cur_pen) {
WIN32_GDI_OBJ *pen = (WIN32_GDI_OBJ *)pdc->cur_pen;
GpiSetColor(pdc->hps, Win32ColorToOS2(pen->color));
}
GpiMove(pdc->hps, &p1);
return (GpiBox(pdc->hps, DRO_OUTLINE, &p2, 0, 0) != GPI_ERROR);
}
int APIENTRY FILLRECT(HDC32 hDC, const RECT32 *lprc, HBRUSH32 hbr) {
WIN32_DC *pdc = (WIN32_DC *)hDC;
WIN32_GDI_OBJ *br = (WIN32_GDI_OBJ *)hbr;
RECTL rcl;
if (!pdc || !lprc) return 0;
rcl.xLeft   = lprc->left;
rcl.xRight  = lprc->right;
rcl.yTop    = DCYToOS2(pdc, lprc->top);
rcl.yBottom = DCYToOS2(pdc, lprc->bottom);
return WinFillRect(pdc->hps, &rcl, br ? Win32ColorToOS2(br->color) : SYSCLR_WINDOW);
}
/* Ординал @164: Ellipse */
BOOL32 APIENTRY ELLIPSE(HDC32 hdc, int nLeftRect, int nTopRect, int nRightRect, int nBottomRect) {
WIN32_DC *pdc = (WIN32_DC *)hdc;
POINTL center;
ARCPARAMS ap;
if (!pdc) return FALSE;
center.x = (nLeftRect + nRightRect) / 2;
center.y = DCYToOS2(pdc, (nTopRect + nBottomRect) / 2);
ap.lP = (nRightRect - nLeftRect) / 2;
ap.lQ = (nBottomRect - nTopRect) / 2;
ap.lR = 0;
ap.lS = 0;
GpiSetArcParams(pdc->hps, &ap);
GpiMove(pdc->hps, &center);
return (GpiFullArc(pdc->hps, DRO_OUTLINEFILL, MAKEFIXED(1, 0)) != GPI_ERROR);
}
/* Ординалы @649, @593, @594: SetTextColor / SetBkColor / SetBkMode */
DWORD APIENTRY SETTEXTCOLOR(HDC32 hdc, DWORD crColor) {
WIN32_DC *pdc = (WIN32_DC *)hdc;
DWORD old = pdc ? pdc->text_color : 0;
if (pdc) {
pdc->text_color = crColor;
GpiSetColor(pdc->hps, Win32ColorToOS2(crColor));
}
return old;
}
DWORD APIENTRY SETBKCOLOR(HDC32 hdc, DWORD crColor) {
WIN32_DC *pdc = (WIN32_DC *)hdc;
DWORD old = pdc ? pdc->bk_color : 0;
if (pdc) {
pdc->bk_color = crColor;
GpiSetBackColor(pdc->hps, Win32ColorToOS2(crColor));
}
return old;
}
int APIENTRY SETBKMODE(HDC32 hdc, int iBkMode) {
WIN32_DC *pdc = (WIN32_DC *)hdc;
int old = pdc ? pdc->bk_mode : 0;
if (pdc) {
pdc->bk_mode = iBkMode;
GpiSetBackMix(pdc->hps, (iBkMode == 1) ? BM_LEAVEALONE : BM_OVERPAINT);
}
return old;
}
/* Ординал @689: TextOutA / @162: DrawTextA */
BOOL32 APIENTRY TEXTOUT(HDC32 hdc, int nXStart, int nYStart, LPCSTR lpString, int cbString) {
WIN32_DC *pdc = (WIN32_DC *)hdc;
POINTL ptl;
FONTMETRICS fm;
if (!pdc || !lpString) return FALSE;
GpiQueryFontMetrics(pdc->hps, sizeof(FONTMETRICS), &fm);
ptl.x = nXStart;
/* В OS/2 координата текста — это baseline, а в Win32 — верхний край символа */
ptl.y = DCYToOS2(pdc, nYStart) - fm.lMaxAscender;
GpiSetColor(pdc->hps, Win32ColorToOS2(pdc->text_color));
return (GpiCharStringAt(pdc->hps, &ptl, cbString, (PCH)lpString) != GPI_ERROR);
}
int APIENTRY DRAWTEXT(HDC32 hDC, LPCSTR lpString, int nCount, LPRECT32 lpRect, UINT uFormat) {
WIN32_DC *pdc = (WIN32_DC *)hDC;
RECTL rcl;
ULONG flCmd = DT_LEFT | DT_TOP;
if (!pdc || !lpString || !lpRect) return 0;
if (nCount < 0) nCount = (int)strlen(lpString);
if (uFormat & 0x0001) flCmd = (flCmd & ~DT_LEFT) | DT_CENTER;   /* DT_CENTER /
if (uFormat & 0x0002) flCmd = (flCmd & ~DT_LEFT) | DT_RIGHT;    / DT_RIGHT /
if (uFormat & 0x0004) flCmd = (flCmd & ~DT_TOP)  | DT_VCENTER;  / DT_VCENTER /
if (uFormat & 0x0020) flCmd |= DT_WORDBREAK;                    / DT_SINGLELINE/WORDBREAK */
rcl.xLeft   = lpRect->left;
rcl.xRight  = lpRect->right;
rcl.yTop    = DCYToOS2(pdc, lpRect->top);
rcl.yBottom = DCYToOS2(pdc, lpRect->bottom);
return (int)WinDrawText(pdc->hps, nCount, (PCH)lpString, &rcl,
Win32ColorToOS2(pdc->text_color),
Win32ColorToOS2(pdc->bk_color), flCmd);
}
/* Ординал @18: BitBlt / @676: StretchBlt */
BOOL32 APIENTRY BITBLT(HDC32 hdcDest, int nXDest, int nYDest, int nWidth, int nHeight,
HDC32 hdcSrc, int nXSrc, int nYSrc, DWORD dwRop) {
WIN32_DC *dst = (WIN32_DC *)hdcDest;
WIN32_DC *src = (WIN32_DC *)hdcSrc;
POINTL aptl[3];
LONG32 rop = ROP_SRCCOPY;
if (!dst || !src) return FALSE;
if (dwRop == 0x00660046UL) rop = ROP_SRCINVERT;  /* SRCINVERT /
else if (dwRop == 0x008800C6UL) rop = ROP_SRCAND; / SRCAND /
else if (dwRop == 0x00EE0086UL) rop = ROP_SRCPAINT; / SRCPAINT /
else if (dwRop == 0x00000042UL) rop = ROP_ZERO;   / BLACKNESS /
else if (dwRop == 0x00FF0062UL) rop = ROP_ONE;    / WHITENESS */
/* Целевой прямоугольник (нижний левый и верхний правый углы в OS/2) */
aptl[0].x = nXDest;
aptl[0].y = DCYToOS2(dst, nYDest + nHeight);
aptl[1].x = nXDest + nWidth;
aptl[1].y = DCYToOS2(dst, nYDest);
/* Исходный нижний левый угол в OS/2 */
aptl[2].x = nXSrc;
aptl[2].y = DCYToOS2(src, nYSrc + nHeight);
return (GpiBitBlt(dst->hps, src->hps, 3, aptl, rop, BBO_IGNORE) != GPI_ERROR);
}
BOOL32 APIENTRY STRETCHBLT(HDC32 hdcDest, int nXOriginDest, int nYOriginDest, int nWidthDest, int nHeightDest,
HDC32 hdcSrc, int nXOriginSrc, int nYOriginSrc, int nWidthSrc, int nHeightSrc, DWORD dwRop) {
WIN32_DC *dst = (WIN32_DC *)hdcDest;
WIN32_DC *src = (WIN32_DC *)hdcSrc;
POINTL aptl[4];
if (!dst || !src) return FALSE;
aptl[0].x = nXOriginDest;
aptl[0].y = DCYToOS2(dst, nYOriginDest + nHeightDest);
aptl[1].x = nXOriginDest + nWidthDest;
aptl[1].y = DCYToOS2(dst, nYOriginDest);
aptl[2].x = nXOriginSrc;
aptl[2].y = DCYToOS2(src, nYOriginSrc + nHeightSrc);
aptl[3].x = nXOriginSrc + nWidthSrc;
aptl[3].y = DCYToOS2(src, nYOriginSrc);
return (GpiBitBlt(dst->hps, src->hps, 4, aptl, ROP_SRCCOPY, BBO_IGNORE) != GPI_ERROR);
}
