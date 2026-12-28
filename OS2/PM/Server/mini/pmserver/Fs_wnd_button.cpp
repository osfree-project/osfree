/*!
 * @file Fs_wnd_button.cpp
 * @brief WC_BUTTON window procedure implementation.
 */
#include "pmserver.hpp"
#include "Fs_wnd_button.hpp"
#include "Fs_gpi.hpp"

#include <string.h>

/*!
 * @brief Construct a WC_BUTTON window.
 * @return Nothing (constructor).
 */
Fs_WndButton::Fs_WndButton()
    : m_bHilited(FALSE), m_usCheck(0), m_bCaptured(FALSE)
{
}

/*!
 * @brief Destroy a WC_BUTTON window.
 * @return Nothing (destructor).
 */
Fs_WndButton::~Fs_WndButton()
{
}

/*!
 * @brief Uncheck all sibling radio buttons in the same WS_GROUP.
 * @param [in] pOwner  Owning window registry.
 */
void Fs_WndButton::UncheckRadioGroup(Fs_WndList *pOwner)
{
    int i, targetIdx = -1, startIdx = 0, endIdx = F_MAX_WINDOWS;

    if (!pOwner) return;

    for (i = 0; i < F_MAX_WINDOWS; i++) {
        if (pOwner->GetByIndex(i) == this) {
            targetIdx = i;
            break;
        }
    }
    if (targetIdx < 0) return;

    for (i = targetIdx; i >= 0; i--) {
        Fs_Wnd *pW = pOwner->GetByIndex(i);
        if (!pW || pW->GetParent() != m_iParent) continue;
        startIdx = i;
        if (pW->GetStyle() & WS_GROUP) break;
    }
    for (i = targetIdx + 1; i < F_MAX_WINDOWS; i++) {
        Fs_Wnd *pW = pOwner->GetByIndex(i);
        if (!pW || pW->GetParent() != m_iParent) continue;
        if (pW->GetStyle() & WS_GROUP) {
            endIdx = i;
            break;
        }
    }

    for (i = startIdx; i < endIdx; i++) {
        Fs_Wnd *pW = pOwner->GetByIndex(i);
        ULONG   btnType;
        if (!pW || pW == this || pW->GetParent() != m_iParent) continue;
        if (pW->GetClassAtom() != LOUSHORT((ULONG)(const void *)WC_BUTTON)) continue;

        btnType = pW->GetStyle() & 0x000FL;
        if (btnType == BS_RADIOBUTTON || btnType == BS_AUTORADIOBUTTON) {
            Fs_WndButton *pRadio = (Fs_WndButton *)pW;
            if (pRadio->GetCheckState() != 0) {
                pRadio->SetCheckState(0);
                pOwner->PostMsg(pRadio->GetHwnd(), WM_PAINT, 0, 0);
            }
        }
    }
}

/*!
 * @brief Return 0-based index of the checked radio button in this WS_GROUP.
 * @param [in] pOwner  Owning window registry.
 * @return Zero-based index, or -1 if none is checked.
 * @retval >=0  Index of the checked radio button.
 * @retval -1   No radio button in the group is checked.
 */
LONG Fs_WndButton::QueryRadioCheckIndex(Fs_WndList *pOwner) const
{
    int  i, targetIdx = -1, startIdx = 0, endIdx = F_MAX_WINDOWS;
    LONG idx = 0;

    if (!pOwner) return -1;

    for (i = 0; i < F_MAX_WINDOWS; i++) {
        if (pOwner->GetByIndex(i) == this) {
            targetIdx = i;
            break;
        }
    }
    if (targetIdx < 0) return -1;

    for (i = targetIdx; i >= 0; i--) {
        Fs_Wnd *pW = pOwner->GetByIndex(i);
        if (!pW || pW->GetParent() != m_iParent) continue;
        startIdx = i;
        if (pW->GetStyle() & WS_GROUP) break;
    }
    for (i = targetIdx + 1; i < F_MAX_WINDOWS; i++) {
        Fs_Wnd *pW = pOwner->GetByIndex(i);
        if (!pW || pW->GetParent() != m_iParent) continue;
        if (pW->GetStyle() & WS_GROUP) {
            endIdx = i;
            break;
        }
    }

    for (i = startIdx; i < endIdx; i++) {
        Fs_Wnd *pW = pOwner->GetByIndex(i);
        ULONG   btnType;
        if (!pW || pW->GetParent() != m_iParent) continue;
        if (pW->GetClassAtom() != LOUSHORT((ULONG)(const void *)WC_BUTTON)) continue;

        btnType = pW->GetStyle() & 0x000FL;
        if (btnType == BS_RADIOBUTTON || btnType == BS_AUTORADIOBUTTON) {
            Fs_WndButton *pRadio = (Fs_WndButton *)pW;
            if (pRadio->GetCheckState() == 1)
                return idx;
            idx++;
        }
    }
    return -1;
}

/*!
 * @brief Perform click transition (auto-toggle and owner notification).
 * @param [in] pOwner  Owning window registry.
 */
void Fs_WndButton::PerformClick(Fs_WndList *pOwner)
{
    ULONG  btnType    = m_flStyle & 0x000FL;
    ULONG  hwndNotify = m_iOwner ? m_iOwner : m_iParent;
    USHORT usId       = (USHORT)m_ulId;

    if (btnType == BS_AUTOCHECKBOX) {
        m_usCheck = (m_usCheck == 0) ? 1 : 0;
        if (pOwner) pOwner->PostMsg(m_iHwnd, WM_PAINT, 0, 0);
    } else if (btnType == BS_AUTO3STATE) {
        m_usCheck = (USHORT)((m_usCheck + 1) % 3);
        if (pOwner) pOwner->PostMsg(m_iHwnd, WM_PAINT, 0, 0);
    } else if (btnType == BS_AUTORADIOBUTTON) {
        UncheckRadioGroup(pOwner);
        m_usCheck = 1;
        if (pOwner) pOwner->PostMsg(m_iHwnd, WM_PAINT, 0, 0);
    }

    if (!pOwner || hwndNotify == 0) return;

    if (btnType == BS_PUSHBUTTON) {
        ULONG cmdMsg = (m_flStyle & BS_SYSCOMMAND) ? WM_SYSCOMMAND : WM_COMMAND;
        pOwner->PostMsg(hwndNotify, cmdMsg,
                        MPFROM2SHORT(usId, 0),
                        MPFROM2SHORT(CMDSRC_PUSHBUTTON, TRUE));
    } else {
        pOwner->PostMsg(hwndNotify, WM_CONTROL,
                        MPFROM2SHORT(usId, BN_CLICKED),
                        MPFROMLONG(m_iHwnd));
    }
}

/*!
 * @brief Button (WC_BUTTON) window procedure.
 * @param [in] pOwner  Owning registry.
 * @param [in] msg     Message id.
 * @param [in] mp1     First message parameter.
 * @param [in] mp2     Second message parameter.
 * @return Message result (MRESULT).
 * @retval 0              Default processing or no result.
 * @retval MRFROMSHORT    Short result packed in MRESULT.
 * @retval MRFROMLONG     Long result packed in MRESULT.
 */
MRESULT Fs_WndButton::WndProc(Fs_WndList *pOwner, ULONG msg,
                              MPARAM mp1, MPARAM mp2)
{
    int   ctx;
    ULONG btnType = m_flStyle & 0x000FL;

    ctx = F_DbgCtxEnterf(F_DBG_SEC_FS_SERVER, F_DBG_LVL_VERBOSE,
                         "[WND] ButtonWndProc(hwnd=%lu, msg=0x%lx)",
                         (unsigned long)m_iHwnd, (unsigned long)msg);

    switch (msg) {

    case WM_PAINT: {
        HDC  hdc;
        LONG cx, cy;

        hdc = EnsureDC();
        if (hdc == NULLHANDLE) {
            F_DbgCtxExitf(ctx, "0 (no DC)");
            return 0;
        }
        cx = m_cx;
        cy = m_cy;

        if (btnType == BS_USERBUTTON) {
            ULONG hwndNotify = m_iOwner ? m_iOwner : m_iParent;
            if (pOwner && hwndNotify != 0) {
                pOwner->PostMsg(hwndNotify, WM_CONTROL,
                                MPFROM2SHORT((USHORT)m_ulId, BN_PAINT),
                                MPFROMLONG(m_iHwnd));
            }
            F_DbgCtxExitf(ctx, "0 (BS_USERBUTTON BN_PAINT)");
            return 0;
        }

        if (btnType == BS_CHECKBOX || btnType == BS_AUTOCHECKBOX ||
            btnType == BS_3STATE   || btnType == BS_AUTO3STATE) {
            LONG boxSize = 12;
            LONG bx = 2;
            LONG by = (cy - boxSize) / 2;
            if (by < 1) by = 1;

            SrvFillWindow(hdc, cx, cy, SYSCLR_DIALOGBACKGROUND);

            if (cx > bx + boxSize && cy >= boxSize) {
                POINTL    p0;
                BOXPARAMS bp;

                SrvSetColor(hdc, m_bHilited ? SYSCLR_BUTTONMIDDLE : SYSCLR_WINDOW);
                p0.x = bx; p0.y = by;
                GreSetCurrentPosition(hdc, &p0);
                bp.ptl.x = bx + boxSize; bp.ptl.y = by + boxSize;
                bp.sizl.cx = 0; bp.sizl.cy = 0;
                GreBoxInterior(hdc, &bp);

                SrvSetColor(hdc, SYSCLR_BUTTONDARK);
                SrvDrawLine(hdc, bx, by, bx, by + boxSize - 1);
                SrvDrawLine(hdc, bx, by + boxSize - 1, bx + boxSize - 1, by + boxSize - 1);

                SrvSetColor(hdc, SYSCLR_BUTTONLIGHT);
                SrvDrawLine(hdc, bx, by, bx + boxSize - 1, by);
                SrvDrawLine(hdc, bx + boxSize - 1, by, bx + boxSize - 1, by + boxSize - 1);

                if (m_usCheck == 1) {
                    SrvSetColor(hdc, SYSCLR_WINDOWTEXT);
                    SrvDrawLine(hdc, bx + 2, by + 5, bx + 5, by + 2);
                    SrvDrawLine(hdc, bx + 5, by + 2, bx + 9, by + 9);
                    SrvDrawLine(hdc, bx + 2, by + 6, bx + 5, by + 3);
                    SrvDrawLine(hdc, bx + 5, by + 3, bx + 9, by + 10);
                } else if (m_usCheck == 2) {
                    LONG ix, iy;
                    SrvSetColor(hdc, SYSCLR_BUTTONDARK);
                    for (iy = by + 2; iy < by + boxSize - 2; iy += 2) {
                        for (ix = bx + 2 + (iy & 1); ix < bx + boxSize - 2; ix += 2) {
                            SrvDrawLine(hdc, ix, iy, ix, iy);
                        }
                    }
                }
            }
            F_DbgCtxExitf(ctx, "0 (painted checkbox %ldx%ld, check=%u)",
                          (long)cx, (long)cy, (unsigned)m_usCheck);
            return 0;
        }

        if (btnType == BS_RADIOBUTTON || btnType == BS_AUTORADIOBUTTON) {
            LONG rSize = 12;
            LONG rx = 2;
            LONG ry = (cy - rSize) / 2;
            if (ry < 1) ry = 1;

            SrvFillWindow(hdc, cx, cy, SYSCLR_DIALOGBACKGROUND);

            if (cx > rx + rSize && cy >= rSize) {
                LONG midX = rx + rSize / 2;
                LONG midY = ry + rSize / 2;

                SrvSetColor(hdc, SYSCLR_BUTTONDARK);
                SrvDrawLine(hdc, rx + 1, midY, midX, ry + rSize - 1);
                SrvDrawLine(hdc, midX, ry + rSize - 1, rx + rSize - 1, midY);

                SrvSetColor(hdc, SYSCLR_BUTTONLIGHT);
                SrvDrawLine(hdc, rx + 1, midY, midX, ry + 1);
                SrvDrawLine(hdc, midX, ry + 1, rx + rSize - 1, midY);

                if (m_usCheck == 1) {
                    SrvSetColor(hdc, SYSCLR_WINDOWTEXT);
                    SrvDrawLine(hdc, midX - 2, midY, midX + 2, midY);
                    SrvDrawLine(hdc, midX, midY - 2, midX, midY + 2);
                    SrvDrawLine(hdc, midX - 1, midY - 1, midX + 1, midY + 1);
                    SrvDrawLine(hdc, midX - 1, midY + 1, midX + 1, midY - 1);
                }
            }
            F_DbgCtxExitf(ctx, "0 (painted radiobutton %ldx%ld, check=%u)",
                          (long)cx, (long)cy, (unsigned)m_usCheck);
            return 0;
        }

        /* Default: BS_PUSHBUTTON */
        SrvFillWindow(hdc, cx, cy, SYSCLR_BUTTONMIDDLE);

        if (!(m_flStyle & BS_NOBORDER) && cx > 4 && cy > 4) {
            LONG inset = 0;
LONG clrTopLeft     = m_bHilited ? SYSCLR_BUTTONDARK  : SYSCLR_BUTTONLIGHT;
LONG clrBottomRight = m_bHilited ? SYSCLR_BUTTONLIGHT : SYSCLR_BUTTONDARK;
if (m_flStyle & BS_DEFAULT) {
SrvFrameWindow(hdc, cx, cy, SYSCLR_BUTTONDEFAULT);
inset = 1;
}
SrvSetColor(hdc, SYSCLR_WINDOWFRAME);
SrvDrawLine(hdc, inset, inset, cx - 1 - inset, inset);
SrvDrawLine(hdc, inset, cy - 1 - inset, cx - 1 - inset, cy - 1 - inset);
SrvDrawLine(hdc, inset, inset, inset, cy - 1 - inset);
SrvDrawLine(hdc, cx - 1 - inset, inset, cx - 1 - inset, cy - 1 - inset);
SrvSetColor(hdc, clrTopLeft);
SrvDrawLine(hdc, inset + 1, inset + 1, inset + 1, cy - 2 - inset);
SrvDrawLine(hdc, inset + 1, cy - 2 - inset, cx - 2 - inset, cy - 2 - inset);
SrvSetColor(hdc, clrBottomRight);
SrvDrawLine(hdc, inset + 1, inset + 1, cx - 2 - inset, inset + 1);
SrvDrawLine(hdc, cx - 2 - inset, inset + 1, cx - 2 - inset, cy - 2 - inset);
}
F_DbgCtxExitf(ctx, "0 (painted pushbutton %ldx%ld, hilite=%d)",
(long)cx, (long)cy, (int)m_bHilited);
return 0;
}
case BM_SETHILITE: {
BOOL bOld = m_bHilited;
BOOL bNew = (SHORT1FROMMP(mp1) != 0);
m_bHilited = bNew;
if (bOld != bNew && pOwner)
pOwner->PostMsg(m_iHwnd, WM_PAINT, 0, 0);
F_DbgCtxExitf(ctx, "0x%lx (BM_SETHILITE -> %d)",
(unsigned long)bOld, (int)bNew);
return MRFROMLONG(bOld);
}
case BM_QUERYHILITE:
F_DbgCtxExitf(ctx, "0x%lx (BM_QUERYHILITE)", (unsigned long)m_bHilited);
return MRFROMLONG(m_bHilited);
case BM_SETCHECK: {
USHORT usOld = m_usCheck;
USHORT usNew = SHORT1FROMMP(mp1);
if (btnType == BS_3STATE || btnType == BS_AUTO3STATE) {
if (usNew > 2) usNew = 2;
} else {
usNew = (usNew != 0) ? 1 : 0;
}
m_usCheck = usNew;
if (usOld != usNew && pOwner)
pOwner->PostMsg(m_iHwnd, WM_PAINT, 0, 0);
F_DbgCtxExitf(ctx, "0x%lx (BM_SETCHECK -> %u)",
(unsigned long)usOld, (unsigned)usNew);
return MRFROMSHORT(usOld);
}
case BM_QUERYCHECK:
F_DbgCtxExitf(ctx, "0x%lx (BM_QUERYCHECK)", (unsigned long)m_usCheck);
return MRFROMSHORT(m_usCheck);
case BM_QUERYCHECKINDEX: {
LONG idx = QueryRadioCheckIndex(pOwner);
F_DbgCtxExitf(ctx, "%ld (BM_QUERYCHECKINDEX)", (long)idx);
return MRFROMLONG(idx);
}
case BM_SETDEFAULT: {
BOOL  bDef  = (SHORT1FROMMP(mp1) != 0);
ULONG flOld = m_flStyle;
if (bDef) m_flStyle |= BS_DEFAULT;
else      m_flStyle &= ~BS_DEFAULT;
if (flOld != m_flStyle && pOwner)
pOwner->PostMsg(m_iHwnd, WM_PAINT, 0, 0);
F_DbgCtxExitf(ctx, "1 (BM_SETDEFAULT -> %d)", (int)bDef);
return MRFROMLONG(TRUE);
}
case BM_CLICK:
PerformClick(pOwner);
F_DbgCtxExitf(ctx, "0 (BM_CLICK)");
return 0;
case WM_BUTTON1DOWN:
m_bCaptured = TRUE;
if (!m_bHilited) {
m_bHilited = TRUE;
if (pOwner) pOwner->PostMsg(m_iHwnd, WM_PAINT, 0, 0);
}
F_DbgCtxExitf(ctx, "1 (WM_BUTTON1DOWN)");
return MRFROMLONG(TRUE);
case WM_MOUSEMOVE:
if (m_bCaptured) {
SHORT mx = SHORT1FROMMP(mp1);
SHORT my = SHORT2FROMMP(mp1);
BOOL  bInside = (mx >= 0 && mx < m_cx && my >= 0 && my < m_cy);
if (m_bHilited != bInside) {
m_bHilited = bInside;
if (pOwner) pOwner->PostMsg(m_iHwnd, WM_PAINT, 0, 0);
}
}
break;
case WM_BUTTON1UP:
if (m_bCaptured) {
SHORT mx = SHORT1FROMMP(mp1);
SHORT my = SHORT2FROMMP(mp1);
BOOL  bInside = (mx >= 0 && mx < m_cx && my >= 0 && my < m_cy);
m_bCaptured = FALSE;
if (m_bHilited) {
m_bHilited = FALSE;
if (pOwner) pOwner->PostMsg(m_iHwnd, WM_PAINT, 0, 0);
}
if (bInside)
PerformClick(pOwner);
F_DbgCtxExitf(ctx, "1 (WM_BUTTON1UP inside=%d)", (int)bInside);
return MRFROMLONG(TRUE);
}
break;
case WM_BUTTON1DBLCLK:
if (btnType == BS_USERBUTTON || btnType == BS_RADIOBUTTON ||
btnType == BS_AUTORADIOBUTTON) {
ULONG hwndNotify = m_iOwner ? m_iOwner : m_iParent;
if (pOwner && hwndNotify != 0) {
pOwner->PostMsg(hwndNotify, WM_CONTROL,
MPFROM2SHORT((USHORT)m_ulId, BN_DBLCLICKED),
MPFROMLONG(m_iHwnd));
}
}
F_DbgCtxExitf(ctx, "1 (WM_BUTTON1DBLCLK)");
return MRFROMLONG(TRUE);
case WM_CHAR: {
USHORT fsFlags = SHORT1FROMMP(mp1);
USHORT usVk    = SHORT2FROMMP(mp2);
if ((fsFlags & KC_VIRTUALKEY) && usVk == VK_SPACE) {
BOOL bKeyUp = ((fsFlags & KC_KEYUP) != 0);
if (!bKeyUp && !m_bHilited) {
m_bHilited = TRUE;
if (pOwner) pOwner->PostMsg(m_iHwnd, WM_PAINT, 0, 0);
} else if (bKeyUp && m_bHilited) {
m_bHilited = FALSE;
if (pOwner) pOwner->PostMsg(m_iHwnd, WM_PAINT, 0, 0);
PerformClick(pOwner);
}
F_DbgCtxExitf(ctx, "1 (WM_CHAR VK_SPACE)");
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
