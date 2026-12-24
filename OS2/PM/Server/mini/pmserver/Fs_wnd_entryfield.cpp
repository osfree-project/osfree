/*!
 * @file Fs_wnd_entryfield.cpp
 * @brief WC_ENTRYFIELD window procedure implementation.
 */
#include "pmserver.hpp"
#include "Fs_wnd_entryfield.hpp"
#include "Fs_gpi.hpp"

#include <string.h>

/*!
 * @brief Construct a WC_ENTRYFIELD window.
 * @return Nothing (constructor).
 */
Fs_WndEntryField::Fs_WndEntryField()
    : m_usLen(0),
      m_usLimit(F_EF_DEFAULT_LIMIT),
      m_usSelMin(0),
      m_usSelMax(0),
      m_usFirstChar(0),
      m_bChanged(FALSE),
      m_bFocused(FALSE)
{
    m_szText[0] = '\0';
}

/*!
 * @brief Destroy a WC_ENTRYFIELD window.
 * @return Nothing (destructor).
 */
Fs_WndEntryField::~Fs_WndEntryField()
{
}

/*!
 * @brief Send a WM_CONTROL notification to the owner (or parent) window.
 * @param [in] pOwner  Owning window registry.
 * @param [in] usCode  EN_* notification code.
 */
void Fs_WndEntryField::NotifyOwner(Fs_WndList *pOwner, USHORT usCode)
{
    ULONG hwndNotify = m_iOwner ? m_iOwner : m_iParent;
    if (pOwner && hwndNotify != 0) {
        pOwner->PostMsg(hwndNotify, WM_CONTROL,
                        MPFROM2SHORT((USHORT)m_ulId, usCode),
                        MPFROMLONG(m_iHwnd));
    }
}

/*!
 * @brief Synchronise internal text buffer from m_szTitle if not yet populated.
 */
void Fs_WndEntryField::SyncFromTitle()
{
    if (m_usLen == 0 && m_szTitle[0] != '\0') {
        USHORT n = (USHORT)strlen(m_szTitle);
        if (n > m_usLimit) n = m_usLimit;
        if (n >= F_EF_MAX_BUF) n = F_EF_MAX_BUF - 1;
        memcpy(m_szText, m_szTitle, n);
        m_szText[n] = '\0';
        m_usLen     = n;
        m_usSelMin  = n;
        m_usSelMax  = n;
    }
}

/*!
 * @brief Delete currently selected range [m_usSelMin, m_usSelMax).
 */
void Fs_WndEntryField::DeleteSelection()
{
    USHORT delCount;
    if (m_usSelMax <= m_usSelMin || m_usSelMin >= m_usLen) return;
    if (m_usSelMax > m_usLen) m_usSelMax = m_usLen;

    delCount = (USHORT)(m_usSelMax - m_usSelMin);
    memmove(m_szText + m_usSelMin,
            m_szText + m_usSelMax,
            (size_t)(m_usLen - m_usSelMax + 1));
    m_usLen    = (USHORT)(m_usLen - delCount);
    m_usSelMax = m_usSelMin;
    SetTitle(m_szText);
}

/*!
 * @brief Insert one printable character at the current selection/caret.
 * @param [in] pOwner  Owning window registry.
 * @param [in] ch      ASCII character to insert.
 */
void Fs_WndEntryField::InsertChar(Fs_WndList *pOwner, char ch)
{
    USHORT maxCap = m_usLimit;
    if (maxCap >= F_EF_MAX_BUF) maxCap = F_EF_MAX_BUF - 1;

    if (m_flStyle & ES_READONLY) return;

    if (m_usSelMax > m_usSelMin)
        DeleteSelection();

    if (m_usLen >= maxCap) {
        NotifyOwner(pOwner, EN_OVERFLOW);
        return;
    }

    if (m_usSelMin > m_usLen) m_usSelMin = m_usLen;

    memmove(m_szText + m_usSelMin + 1,
            m_szText + m_usSelMin,
            (size_t)(m_usLen - m_usSelMin + 1));
    m_szText[m_usSelMin] = ch;
    m_usLen++;
    m_usSelMin++;
    m_usSelMax = m_usSelMin;
    m_bChanged = TRUE;
    SetTitle(m_szText);

    if (pOwner) pOwner->PostMsg(m_iHwnd, WM_PAINT, 0, 0);
    NotifyOwner(pOwner, EN_CHANGE);
}

/*!
 * @brief Entry field (WC_ENTRYFIELD) window procedure.
 * @param [in] pOwner  Owning registry.
 * @param [in] msg     Message id.
 * @param [in] mp1     First message parameter.
 * @param [in] mp2     Second message parameter.
 * @return Message result (MRESULT).
 * @retval 0            Handled with zero result or unhandled.
 * @retval MRFROMLONG   Boolean or packed selection range result.
 * @retval MRFROMSHORT  Short status or offset result.
 */
MRESULT Fs_WndEntryField::WndProc(Fs_WndList *pOwner, ULONG msg,
                                  MPARAM mp1, MPARAM mp2)
{
    int ctx;

    SyncFromTitle();

    ctx = F_DbgCtxEnterf(F_DBG_SEC_FS_SERVER, F_DBG_LVL_VERBOSE,
                         "[WND] EntryFieldWndProc(hwnd=%lu, msg=0x%lx)",
                         (unsigned long)m_iHwnd, (unsigned long)msg);

    switch (msg) {

    case WM_PAINT: {
        HDC  hdc;
        LONG cx, cy;
        LONG margin = (m_flStyle & ES_MARGIN) ? 2 : 0;

        hdc = EnsureDC();
        if (hdc == NULLHANDLE) {
            F_DbgCtxExitf(ctx, "0 (no DC)");
            return 0;
        }
        cx = m_cx;
        cy = m_cy;

        /* Entry field interior background */
        SrvFillWindow(hdc, cx, cy,
                      (m_flStyle & ES_READONLY) ? SYSCLR_DIALOGBACKGROUND
                                                : SYSCLR_ENTRYFIELD);

        /* ES_MARGIN: 3D sunken frame around the text box */
        if ((m_flStyle & ES_MARGIN) && cx > 4 && cy > 4) {
            /* Outer sunken bevel (top/left dark, bottom/right light) */
            SrvSetColor(hdc, SYSCLR_BUTTONDARK);
            SrvDrawLine(hdc, 0, 0, 0, cy - 1);
            SrvDrawLine(hdc, 0, cy - 1, cx - 1, cy - 1);

            SrvSetColor(hdc, SYSCLR_BUTTONLIGHT);
            SrvDrawLine(hdc, 0, 0, cx - 1, 0);
            SrvDrawLine(hdc, cx - 1, 0, cx - 1, cy - 1);

            /* Inner frame border */
            SrvSetColor(hdc, SYSCLR_WINDOWFRAME);
            SrvDrawLine(hdc, 1, 1, 1, cy - 2);
            SrvDrawLine(hdc, 1, cy - 2, cx - 2, cy - 2);
            SrvDrawLine(hdc, 1, 1, cx - 2, 1);
            SrvDrawLine(hdc, cx - 2, 1, cx - 2, cy - 2);
        }

        /* Draw caret bar when focused (8 pels per char cell placeholder) */
        if (m_bFocused && cx > margin * 2 + 2 && cy > margin * 2 + 2) {
            LONG visChars = (m_usSelMin >= m_usFirstChar)
                            ? (LONG)(m_usSelMin - m_usFirstChar) : 0;
            LONG caretX   = margin + 2 + visChars * 8;
            if (caretX < cx - margin - 1) {
                SrvSetColor(hdc, SYSCLR_WINDOWTEXT);
                SrvDrawLine(hdc, caretX, margin + 2, caretX, cy - margin - 3);
            }
        }

        F_DbgCtxExitf(ctx, "0 (painted entryfield %ldx%ld, len=%u, sel=%u..%u)",
                      (long)cx, (long)cy,
                      (unsigned)m_usLen,
                      (unsigned)m_usSelMin, (unsigned)m_usSelMax);
        return 0;
    }

    case EM_SETTEXTLIMIT: {
        USHORT usNew = SHORT1FROMMP(mp1);
        if (usNew == 0 || usNew >= F_EF_MAX_BUF)
            usNew = F_EF_MAX_BUF - 1;
        m_usLimit = usNew;
        if (m_usLen > m_usLimit) {
            m_szText[m_usLimit] = '\0';
            m_usLen = m_usLimit;
            if (m_usSelMin > m_usLen) m_usSelMin = m_usLen;
            if (m_usSelMax > m_usLen) m_usSelMax = m_usLen;
            SetTitle(m_szText);
        }
        F_DbgCtxExitf(ctx, "1 (EM_SETTEXTLIMIT -> %u)", (unsigned)m_usLimit);
        return MRFROMLONG(TRUE);
    }

    case EM_SETSEL: {
        USHORT sMin = SHORT1FROMMP(mp1);
        USHORT sMax = SHORT2FROMMP(mp1);
        if (sMin > m_usLen) sMin = m_usLen;
        if (sMax > m_usLen) sMax = m_usLen;
        if (sMax < sMin) {
            USHORT tmp = sMin; sMin = sMax; sMax = tmp;
        }
        m_usSelMin = sMin;
        m_usSelMax = sMax;
        if (pOwner) pOwner->PostMsg(m_iHwnd, WM_PAINT, 0, 0);
        F_DbgCtxExitf(ctx, "1 (EM_SETSEL %u..%u)",
                      (unsigned)m_usSelMin, (unsigned)m_usSelMax);
        return MRFROMLONG(TRUE);
    }

    case EM_QUERYSEL: {
        MRESULT mr = MPFROM2SHORT(m_usSelMin, m_usSelMax);
        F_DbgCtxExitf(ctx, "0x%lx (EM_QUERYSEL %u..%u)",
                      (unsigned long)mr,
                      (unsigned)m_usSelMin, (unsigned)m_usSelMax);
        return mr;
    }

    case EM_QUERYCHANGED: {
        BOOL bOld = m_bChanged;
        m_bChanged = FALSE;
        F_DbgCtxExitf(ctx, "%d (EM_QUERYCHANGED)", (int)bOld);
        return MRFROMLONG(bOld);
    }

    case EM_SETREADONLY: {
        BOOL  bRo   = (SHORT1FROMMP(mp1) != 0);
        ULONG flOld = m_flStyle;
        if (bRo) m_flStyle |= ES_READONLY;
        else     m_flStyle &= ~ES_READONLY;
        if (flOld != m_flStyle && pOwner)
            pOwner->PostMsg(m_iHwnd, WM_PAINT, 0, 0);
        F_DbgCtxExitf(ctx, "1 (EM_SETREADONLY -> %d)", (int)bRo);
        return MRFROMLONG(TRUE);
    }

    case EM_QUERYREADONLY: {
        BOOL bRo = ((m_flStyle & ES_READONLY) != 0) ? TRUE : FALSE;
        F_DbgCtxExitf(ctx, "%d (EM_QUERYREADONLY)", (int)bRo);
        return MRFROMLONG(bRo);
    }

    case EM_SETFIRSTCHAR: {
        USHORT usFirst = SHORT1FROMMP(mp1);
        if (usFirst > m_usLen) usFirst = m_usLen;
        m_usFirstChar = usFirst;
        if (pOwner) pOwner->PostMsg(m_iHwnd, WM_PAINT, 0, 0);
        F_DbgCtxExitf(ctx, "1 (EM_SETFIRSTCHAR -> %u)", (unsigned)m_usFirstChar);
        return MRFROMLONG(TRUE);
    }

    case EM_QUERYFIRSTCHAR:
        F_DbgCtxExitf(ctx, "%u (EM_QUERYFIRSTCHAR)", (unsigned)m_usFirstChar);
        return MRFROMSHORT(m_usFirstChar);

    case EM_CLEAR:
    case EM_CUT:
        if (!(m_flStyle & ES_READONLY) && m_usSelMax > m_usSelMin) {
            DeleteSelection();
            m_bChanged = TRUE;
            if (pOwner) pOwner->PostMsg(m_iHwnd, WM_PAINT, 0, 0);
            NotifyOwner(pOwner, EN_CHANGE);
        }
        F_DbgCtxExitf(ctx, "1 (EM_CLEAR/EM_CUT)");
        return MRFROMLONG(TRUE);

    case WM_SETFOCUS: {
        BOOL bGain = (SHORT1FROMMP(mp2) != 0);
        m_bFocused = bGain;
        if (pOwner) pOwner->PostMsg(m_iHwnd, WM_PAINT, 0, 0);
        NotifyOwner(pOwner, bGain ? EN_SETFOCUS : EN_KILLFOCUS);
        F_DbgCtxExitf(ctx, "0 (WM_SETFOCUS gain=%d)", (int)bGain);
        return 0;
    }

    case WM_BUTTON1DOWN: {
        SHORT mx = SHORT1FROMMP(mp1);
        LONG  margin = (m_flStyle & ES_MARGIN) ? 2 : 0;
        LONG  relX   = mx - margin - 2;
        USHORT pos   = m_usFirstChar;

        if (relX > 0)
            pos = (USHORT)(m_usFirstChar + (USHORT)(relX / 8));
        if (pos > m_usLen) pos = m_usLen;

        m_usSelMin = pos;
        m_usSelMax = pos;
        if (!m_bFocused) {
            m_bFocused = TRUE;
            NotifyOwner(pOwner, EN_SETFOCUS);
        }

if (pOwner) pOwner->PostMsg(m_iHwnd, WM_PAINT, 0, 0);
F_DbgCtxExitf(ctx, "1 (WM_BUTTON1DOWN pos=%u)", (unsigned)pos);
return MRFROMLONG(TRUE);
}
case WM_CHAR: {
USHORT fsFlags = SHORT1FROMMP(mp1);
USHORT usCh    = SHORT1FROMMP(mp2);
USHORT usVk    = SHORT2FROMMP(mp2);
if (fsFlags & KC_KEYUP) break;
if (fsFlags & KC_VIRTUALKEY) {
switch (usVk) {
case VK_LEFT:
if (m_usSelMin > 0) m_usSelMin--;
m_usSelMax = m_usSelMin;
if (pOwner) pOwner->PostMsg(m_iHwnd, WM_PAINT, 0, 0);
F_DbgCtxExitf(ctx, "1 (VK_LEFT)");
return MRFROMLONG(TRUE);
case VK_RIGHT:
if (m_usSelMin < m_usLen) m_usSelMin++;
m_usSelMax = m_usSelMin;
if (pOwner) pOwner->PostMsg(m_iHwnd, WM_PAINT, 0, 0);
F_DbgCtxExitf(ctx, "1 (VK_RIGHT)");
return MRFROMLONG(TRUE);
case VK_HOME:
m_usSelMin = 0;
m_usSelMax = 0;
if (pOwner) pOwner->PostMsg(m_iHwnd, WM_PAINT, 0, 0);
F_DbgCtxExitf(ctx, "1 (VK_HOME)");
return MRFROMLONG(TRUE);
case VK_END:
m_usSelMin = m_usLen;
m_usSelMax = m_usLen;
if (pOwner) pOwner->PostMsg(m_iHwnd, WM_PAINT, 0, 0);
F_DbgCtxExitf(ctx, "1 (VK_END)");
return MRFROMLONG(TRUE);
case VK_BACKSPACE:
if (!(m_flStyle & ES_READONLY)) {
if (m_usSelMax > m_usSelMin) {
DeleteSelection();
m_bChanged = TRUE;
if (pOwner) pOwner->PostMsg(m_iHwnd, WM_PAINT, 0, 0);
NotifyOwner(pOwner, EN_CHANGE);
} else if (m_usSelMin > 0) {
m_usSelMin--;
m_usSelMax = (USHORT)(m_usSelMin + 1);
DeleteSelection();
m_bChanged = TRUE;
if (pOwner) pOwner->PostMsg(m_iHwnd, WM_PAINT, 0, 0);
NotifyOwner(pOwner, EN_CHANGE);
}
}
F_DbgCtxExitf(ctx, "1 (VK_BACKSPACE)");
return MRFROMLONG(TRUE);
case VK_DELETE:
if (!(m_flStyle & ES_READONLY)) {
if (m_usSelMax > m_usSelMin) {
DeleteSelection();
m_bChanged = TRUE;
if (pOwner) pOwner->PostMsg(m_iHwnd, WM_PAINT, 0, 0);
NotifyOwner(pOwner, EN_CHANGE);
} else if (m_usSelMin < m_usLen) {
m_usSelMax = (USHORT)(m_usSelMin + 1);
DeleteSelection();
m_bChanged = TRUE;
if (pOwner) pOwner->PostMsg(m_iHwnd, WM_PAINT, 0, 0);
NotifyOwner(pOwner, EN_CHANGE);
}
}
F_DbgCtxExitf(ctx, "1 (VK_DELETE)");
return MRFROMLONG(TRUE);
default:
break;
}
}
if ((fsFlags & KC_CHAR) && usCh >= 0x20 && usCh < 0x7F) {
InsertChar(pOwner, (char)usCh);
F_DbgCtxExitf(ctx, "1 (KC_CHAR '%c')", (char)usCh);
return MRFROMLONG(TRUE);
}
break;
}
default:
break;
}
{
MRESULT mres = Fs_Wnd::WndProc(pOwner, msg, mp1, mp2);
F_DbgCtxExitf(ctx, "0x%lx (default)", (unsigned long)mres);
return mres;
}
}
