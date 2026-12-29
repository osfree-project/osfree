/*!
 * @file Fs_wnd_menu.cpp
 * @brief WC_MENU window procedure implementation.
 */
#include "pmserver.hpp"
#include "Fs_wnd_menu.hpp"
#include "Fs_gpi.hpp"

#include <string.h>

/*!
 * @def F_MENU_HBAR_PAD_X
 * @brief Default horizontal padding per action-bar item in pels.
 */
#define F_MENU_HBAR_PAD_X   12L

/*!
 * @def F_MENU_CHAR_W
 * @brief Estimated character cell width in pels (placeholder font metric).
 */
#define F_MENU_CHAR_W       8L

/*!
 * @def F_MENU_ITEM_H
 * @brief Default vertical item height in pels.
 */
#define F_MENU_ITEM_H       20L

/*!
 * @def F_MENU_SEP_H
 * @brief Vertical separator height in pels.
 */
#define F_MENU_SEP_H        6L

/*!
 * @def F_MENU_SEP_W
 * @brief Horizontal separator width in pels.
 */
#define F_MENU_SEP_W        6L

/*!
 * @def F_MENU_TEXT_X0
 * @brief Left text inset in a vertical item, clearing the check glyph.
 */
#define F_MENU_TEXT_X0      16L

/*!
 * @def F_MENU_TEXT_X1
 * @brief Right text reserve in a vertical item, clearing the submenu arrow.
 */
#define F_MENU_TEXT_X1      12L

/*!
 * @def F_MENU_TEXT_HPAD
 * @brief Horizontal text inset on each side of an action-bar item.
 */
#define F_MENU_TEXT_HPAD    6L

/*!
 * @def F_MENU_TEXT_PAD_Y
 * @brief Vertical text inset inside an item rectangle.
 */
#define F_MENU_TEXT_PAD_Y   4L

/*!
 * @def F_MENU_POPUP_MARGIN
 * @brief Outer margin of a vertical popup frame, in pels.
 */
#define F_MENU_POPUP_MARGIN 2L

/*!
 * @brief Construct a WC_MENU window.
 * @return Nothing (constructor).
 */
Fs_WndMenu::Fs_WndMenu()
    : m_cItems(0),
      m_iSelected(-1),
      m_bMenuMode(FALSE),
      m_bCaptured(FALSE)
{
    memset(m_aItems, 0, sizeof(m_aItems));
}

/*!
 * @brief Destroy a WC_MENU window.
 * @return Nothing (destructor).
 */
Fs_WndMenu::~Fs_WndMenu()
{
}

/*!
 * @brief Test whether this menu acts as a horizontal action bar.
 * @return TRUE for action bar, FALSE for popup menu.
 * @retval TRUE   Menu has MS_ACTIONBAR style or FID_MENU id.
 * @retval FALSE  Menu is a popup or submenu.
 */
BOOL Fs_WndMenu::IsActionBar() const
{
    if (m_flStyle & MS_ACTIONBAR) return TRUE;
    if (m_ulId == FID_MENU)       return TRUE;
    return FALSE;
}

/*!
 * @brief Find item index by command ID, optionally recursing into submenus.
 * @param [in] id                 Command ID to find.
 * @param [in] bIncludeSubmenus   TRUE to search recursively.
 * @param [in] pOwner             Owning window registry.
 * @param [out] ppTargetMenu      Receives the menu containing the item.
 * @return Index of the item, or -1 if not found.
 * @retval >=0  Index of the menu item.
 * @retval -1   Item not found.
 */
SHORT Fs_WndMenu::FindIndexById(USHORT id, BOOL bIncludeSubmenus,
                                Fs_WndList *pOwner,
                                Fs_WndMenu **ppTargetMenu) const
{
    SHORT i;
    for (i = 0; i < m_cItems; i++) {
        if (m_aItems[i].id == id) {
            if (ppTargetMenu) *ppTargetMenu = (Fs_WndMenu *)this;
            return i;
        }
    }
    if (bIncludeSubmenus && pOwner) {
        for (i = 0; i < m_cItems; i++) {
            if ((m_aItems[i].afStyle & MIS_SUBMENU) &&
                m_aItems[i].hwndSubMenu != NULLHANDLE) {
                Fs_Wnd *pSub = pOwner->Find((ULONG)m_aItems[i].hwndSubMenu);
                if (pSub && pSub->GetClassAtom() == LOUSHORT((ULONG)(const void *)WC_MENU)) {
                    Fs_WndMenu *pSubMenu = (Fs_WndMenu *)pSub;
                    SHORT subIdx = pSubMenu->FindIndexById(id, TRUE, pOwner, ppTargetMenu);
                    if (subIdx >= 0) return subIdx;
                }
            }
        }
    }
    if (ppTargetMenu) *ppTargetMenu = NULL;
    return -1;
}

/*!
 * @brief Compute the preferred size of a vertical popup from its items.
 * @param [out] pcx  Receives the preferred width.
 * @param [out] pcy  Receives the preferred height.
 */
void Fs_WndMenu::CalcPreferredSize(LONG *pcx, LONG *pcy) const
{
    SHORT i;
    LONG  cxMax = 0L;
    LONG  cySum = 0L;

    for (i = 0; i < m_cItems; i++) {
        if (m_aItems[i].afStyle & MIS_SEPARATOR) {
            cySum += F_MENU_SEP_H;
        } else {
            LONG textW = (LONG)strlen(m_aItems[i].szText) * F_MENU_CHAR_W;
            if (textW > cxMax) cxMax = textW;
            cySum += F_MENU_ITEM_H;
        }
    }

    *pcx = cxMax + F_MENU_TEXT_X0 + F_MENU_TEXT_X1
                 + 2L * F_MENU_POPUP_MARGIN;
    *pcy = cySum + 2L * F_MENU_POPUP_MARGIN;
}

/*!
 * @brief Outline the rectangle a caption will occupy.
 * @param [in] hdc   Device context.
 * @param [in] idx   Menu item index.
 * @param [in] bSel  TRUE if the item is selected.
 * @param [in] bDis  TRUE if the item is disabled.
 */
void Fs_WndMenu::DrawTextPlaceholder(HDC hdc, SHORT idx,
                                     BOOL bSel, BOOL bDis) const
{
    const RECTL &r = m_aItems[idx].rclItem;
    LONG textW, x0, x1, y0, y1;

    if (!(m_aItems[idx].afStyle & MIS_TEXT)) return;

    textW = (LONG)strlen(m_aItems[idx].szText) * F_MENU_CHAR_W;
    if (textW <= 0L) return;

    if (IsActionBar()) {
        x0 = r.xLeft  + F_MENU_TEXT_HPAD;
        x1 = r.xRight - F_MENU_TEXT_HPAD;
    } else {
        x0 = r.xLeft + F_MENU_TEXT_X0;
        x1 = x0 + textW;
        if (x1 > r.xRight - F_MENU_TEXT_X1)
            x1 = r.xRight - F_MENU_TEXT_X1;
    }

    y0 = r.yBottom + F_MENU_TEXT_PAD_Y;
    y1 = r.yTop    - F_MENU_TEXT_PAD_Y;

    if (x1 <= x0 || y1 <= y0) return;

    SrvSetColor(hdc, bDis ? SYSCLR_MENUDISABLEDTEXT
                          : (bSel ? SYSCLR_HILITEFOREGROUND
                                  : SYSCLR_MENUTEXT));
    SrvDrawLine(hdc, x0, y0, x1, y0);
    SrvDrawLine(hdc, x0, y1, x1, y1);
    SrvDrawLine(hdc, x0, y0, x0, y1);
    SrvDrawLine(hdc, x1, y0, x1, y1);
}

/*!
 * @brief Recompute item bounding rectangles for current window geometry.
 */
void Fs_WndMenu::RecalcLayout()
{
    SHORT i;
    if (m_cItems <= 0) return;

    if (m_ulId == FID_MINMAX || m_ulId == FID_SYSMENU) {
        LONG gap  = (m_ulId == FID_MINMAX) ? 2L : 0L;
        LONG btnH = (m_cy > 0) ? m_cy : F_MENU_ITEM_H;
        LONG btnW = btnH; /* Titlebar buttons are square in OS/2 Warp 4 */
        LONG totalNeed = m_cItems * btnW + (m_cItems > 1 ? (m_cItems - 1) * gap : 0);
        if (m_cx > 0 && totalNeed > m_cx) {
            btnW = (m_cx - (m_cItems - 1) * gap) / m_cItems;
            if (btnW < 8L) btnW = 8L;
        }
        LONG curX = (m_ulId == FID_MINMAX && m_cx > totalNeed)
                    ? (m_cx - totalNeed) : 0L;
        for (i = 0; i < m_cItems; i++) {
            m_aItems[i].iPosition       = i;
            m_aItems[i].rclItem.xLeft   = curX;
            m_aItems[i].rclItem.yBottom = 0L;
            m_aItems[i].rclItem.xRight  = curX + btnW;
            m_aItems[i].rclItem.yTop    = btnH;
            curX += btnW + gap;
        }
        return;
    }

    if (IsActionBar()) {
        LONG curX = 2L;
        for (i = 0; i < m_cItems; i++) {
            LONG itemW;
            if (m_aItems[i].afStyle & MIS_SEPARATOR) {
                itemW = F_MENU_SEP_W;
            } else {
                LONG textLen = (LONG)strlen(m_aItems[i].szText);
                itemW = textLen * F_MENU_CHAR_W + F_MENU_HBAR_PAD_X;
                if (itemW < 24L) itemW = 24L;
            }
            m_aItems[i].iPosition       = i;
            m_aItems[i].rclItem.xLeft   = curX;
            m_aItems[i].rclItem.yBottom = 1L;
            m_aItems[i].rclItem.xRight  = curX + itemW;
            m_aItems[i].rclItem.yTop    = (m_cy > 2L) ? (m_cy - 1L) : F_MENU_ITEM_H;
            curX += itemW;
        }
    } else {
        /* Vertical popup / submenu: OS/2 PM origin (0,0) is bottom-left */
        LONG cxNeed, cyNeed, curY;

        CalcPreferredSize(&cxNeed, &cyNeed);
        if (m_cx < cxNeed || m_cy < cyNeed) {
            SetSize((m_cx > cxNeed) ? m_cx : cxNeed,
                    (m_cy > cyNeed) ? m_cy : cyNeed);
            ResetDC();
        }

        curY = m_cy - F_MENU_POPUP_MARGIN;
        for (i = 0; i < m_cItems; i++) {
            LONG itemH = (m_aItems[i].afStyle & MIS_SEPARATOR)
                         ? F_MENU_SEP_H : F_MENU_ITEM_H;
            m_aItems[i].iPosition       = i;
            m_aItems[i].rclItem.xLeft   = F_MENU_POPUP_MARGIN;
            m_aItems[i].rclItem.xRight  = m_cx - F_MENU_POPUP_MARGIN;
            m_aItems[i].rclItem.yTop    = curY;
            m_aItems[i].rclItem.yBottom = curY - itemH;
            curY -= itemH;
        }
    }
}

/*!
 * @brief Return item index containing window-relative point, or -1.
 * @param [in] x  X coordinate in window space.
 * @param [in] y  Y coordinate in window space.
 * @return Index of the hit item, or -1 if none.
 * @retval >=0  Index of the menu item under the point.
 * @retval -1   No item at the given coordinates.
 */
SHORT Fs_WndMenu::HitTestItem(SHORT x, SHORT y) const
{
    SHORT i;
    for (i = 0; i < m_cItems; i++) {
        const RECTL &r = m_aItems[i].rclItem;
        if (x >= r.xLeft && x < r.xRight &&
            y >= r.yBottom && y < r.yTop) {
            return i;
        }
    }
    return -1;
}

/*!
 * @brief Post WM_MENUSELECT to owner/parent when selection changes.
 * @param [in] pOwner  Owning window registry.
 * @param [in] idx     Menu item index, or -1 for deselect.
 */
void Fs_WndMenu::NotifyOwnerSelect(Fs_WndList *pOwner, SHORT idx)
{
    ULONG  hwndNotify = m_iOwner ? m_iOwner : m_iParent;
    USHORT usId       = 0xFFFF;
    BOOL   bPostCmd   = FALSE;

    if (!pOwner || hwndNotify == 0) return;

    if (idx >= 0 && idx < m_cItems) {
        usId = m_aItems[idx].id;
        bPostCmd = ((m_aItems[idx].afStyle & MIS_SUBMENU) == 0 &&
                    (m_aItems[idx].afStyle & MIS_SEPARATOR) == 0 &&
                    (m_aItems[idx].afAttribute & MIA_DISABLED) == 0)
                   ? TRUE : FALSE;
    }

    pOwner->PostMsg(hwndNotify, WM_MENUSELECT,
                    MPFROM2SHORT(usId, bPostCmd ? TRUE : FALSE),
                    MPFROMLONG(m_iHwnd));
}

/*!
 * @brief Update m_iSelected, schedule repaint, and optionally notify owner.
 * @param [in] pOwner   Owning window registry.
 * @param [in] newIdx   New selection index, or -1 to clear.
 * @param [in] bNotify  TRUE to send notification to owner.
 */
void Fs_WndMenu::SelectIndex(Fs_WndList *pOwner, SHORT newIdx, BOOL bNotify)
{
    if (newIdx < -1 || newIdx >= m_cItems)
        newIdx = -1;

    if (newIdx >= 0 && (m_aItems[newIdx].afStyle & MIS_SEPARATOR))
        newIdx = -1;

    if (m_iSelected != newIdx) {
        m_iSelected = newIdx;
        if (pOwner) pOwner->PostMsg(m_iHwnd, WM_PAINT, 0, 0);
        if (bNotify) NotifyOwnerSelect(pOwner, newIdx);
    }
}

/*!
 * @brief Find next non-separator, non-disabled item in direction step.
 * @param [in] startIdx  Starting index.
 * @param [in] step      Direction (+1 forward, -1 backward).
 * @return Index of the next selectable item, or -1 if none.
 * @retval >=0  Index of the next selectable item.
 * @retval -1   No selectable item found.
 */
SHORT Fs_WndMenu::NextSelectableIndex(SHORT startIdx, SHORT step) const
{
    SHORT n, idx;
    if (m_cItems <= 0) return -1;

    idx = startIdx;
    for (n = 0; n < m_cItems; n++) {
        idx = (SHORT)(idx + step);
        if (idx < 0)          idx = (SHORT)(m_cItems - 1);
        if (idx >= m_cItems)  idx = 0;

        if (!(m_aItems[idx].afStyle & MIS_SEPARATOR) &&
            !(m_aItems[idx].afAttribute & MIA_DISABLED)) {
            return idx;
        }
    }
    return -1;
}

/*!
 * @brief Enter interactive menu mode and notify owner with WM_INITMENU.
 * @param [in] pOwner        Owning window registry.
 * @param [in] bSelectFirst  TRUE to select the first item.
 */
void Fs_WndMenu::EnterMenuMode(Fs_WndList *pOwner, BOOL bSelectFirst)
{
    ULONG hwndNotify = m_iOwner ? m_iOwner : m_iParent;

    if (!m_bMenuMode) {
        m_bMenuMode = TRUE;
        if (pOwner && hwndNotify != 0) {
            pOwner->PostMsg(hwndNotify, WM_INITMENU,
                            MPFROMSHORT((USHORT)m_ulId),
                            MPFROMLONG(m_iHwnd));
        }
    }
    if (bSelectFirst && m_iSelected < 0) {
        SHORT first = NextSelectableIndex(-1, 1);
        SelectIndex(pOwner, first, TRUE);
    }
}

/*!
 * @brief Exit interactive menu mode, clear selection, and notify WM_MENUEND.
 * @param [in] pOwner    Owning window registry.
 * @param [in] bDismiss  TRUE to dismiss the menu.
 */
void Fs_WndMenu::ExitMenuMode(Fs_WndList *pOwner, BOOL bDismiss)
{
    ULONG hwndNotify = m_iOwner ? m_iOwner : m_iParent;

    m_bCaptured = FALSE;
    if (m_iSelected != -1) {
        m_iSelected = -1;
        if (pOwner) pOwner->PostMsg(m_iHwnd, WM_PAINT, 0, 0);
    }
    if (m_bMenuMode) {
        m_bMenuMode = FALSE;
        if (pOwner && hwndNotify != 0) {
            pOwner->PostMsg(hwndNotify, WM_MENUEND,
                            MPFROMSHORT((USHORT)m_ulId),
                            MPFROMLONG(m_iHwnd));
        }
    }
    if (bDismiss && !IsActionBar() && !(m_flStyle & MS_ACTIONBAR)) {
        if (pOwner)
            pOwner->SetWindowVisible(m_iHwnd, FALSE);
        else
            SetVisible(FALSE);
    }
}

/*!
 * @brief Execute or open submenu for item at idx.
 * @param [in] pOwner    Owning window registry.
 * @param [in] idx       Menu item index.
 * @param [in] usCmdSrc  Command source (CMDSRC_MENU, CMDSRC_PUSHBUTTON, etc).
 * @param [in] bPointer  TRUE if activated by pointer.
 */
void Fs_WndMenu::ActivateItem(Fs_WndList *pOwner, SHORT idx,
                              USHORT usCmdSrc, BOOL bPointer)
{
    ULONG hwndNotify = m_iOwner ? m_iOwner : m_iParent;
    Fs_MenuEntry *pItem;

    if (idx < 0 || idx >= m_cItems) return;
    pItem = &m_aItems[idx];

    if ((pItem->afStyle & MIS_SEPARATOR) ||
        (pItem->afAttribute & MIA_DISABLED)) {
        return;
    }

    if ((pItem->afStyle & MIS_SUBMENU) && pItem->hwndSubMenu != NULLHANDLE) {
        Fs_Wnd *pSub = pOwner ? pOwner->Find((ULONG)pItem->hwndSubMenu) : NULL;
        if (pSub) {
            pSub->SetVisible(TRUE);
            if (pOwner) {
                pOwner->PostMsg(hwndNotify, WM_INITMENU,
                                MPFROMSHORT(pItem->id),
                                MPFROMLONG(pItem->hwndSubMenu));
                pOwner->PostMsg((ULONG)pItem->hwndSubMenu, WM_PAINT, 0, 0);
            }
        }
        return;
    }

    /* Leaf item chosen: close menu mode unless MIA_NODISMISS is set */
    if (!(pItem->afAttribute & MIA_NODISMISS))
        ExitMenuMode(pOwner, TRUE);

    if (!pOwner || hwndNotify == 0) return;

    if (pItem->afStyle & MIS_SYSCOMMAND) {
        pOwner->PostMsg(hwndNotify, WM_SYSCOMMAND,
                        MPFROMSHORT(pItem->id),
                        MPFROM2SHORT(usCmdSrc, bPointer));
    } else if (pItem->afStyle & MIS_HELP) {
        pOwner->PostMsg(hwndNotify, WM_HELP,
                        MPFROMSHORT(pItem->id),
                        MPFROM2SHORT(usCmdSrc, bPointer));
    } else {
        pOwner->PostMsg(hwndNotify, WM_COMMAND,
                        MPFROMSHORT(pItem->id),
                        MPFROM2SHORT(usCmdSrc, bPointer));
    }
}

/*!
 * @brief Insert a menu item at iPos.
 * @param [in] iPos          Insertion position, or MIT_FIRST/MIT_END.
 * @param [in] afStyle       Menu item style flags (MIS_*).
 * @param [in] afAttr        Menu item attribute flags (MIA_*).
 * @param [in] id            Menu item command ID.
 * @param [in] hwndSubMenu   Submenu window handle, or NULLHANDLE.
 * @param [in] hItem         Item handle.
 * @param [in] pszText       Menu item text, or NULL.
 * @return Index of the inserted item, or MIT_MEMERROR on failure.
 * @retval >=0          Index of the inserted item.
 * @retval MIT_MEMERROR Menu is full.
 */
SHORT Fs_WndMenu::InsertEntry(SHORT iPos, USHORT afStyle, USHORT afAttr,
                              USHORT id, HWND hwndSubMenu, ULONG hItem,
                              const char *pszText)
{
    SHORT insertAt, i;

    if (m_cItems >= F_MENU_MAX_ITEMS)
        return MIT_MEMERROR;

    if (iPos == MIT_FIRST) {
        insertAt = 0;
    } else if (iPos == MIT_END || iPos < 0 || iPos > m_cItems) {
        insertAt = m_cItems;
    } else {
        insertAt = iPos;
    }

    for (i = m_cItems; i > insertAt; i--) {
        m_aItems[i] = m_aItems[i - 1];
        m_aItems[i].iPosition = i;
    }

    memset(&m_aItems[insertAt], 0, sizeof(Fs_MenuEntry));
    m_aItems[insertAt].iPosition   = insertAt;
    m_aItems[insertAt].afStyle     = afStyle;
    m_aItems[insertAt].afAttribute = afAttr;
    m_aItems[insertAt].id          = id;
    m_aItems[insertAt].hwndSubMenu = hwndSubMenu;
    m_aItems[insertAt].hItem       = hItem;
    if ((afStyle & MIS_TEXT) && pszText) {
        strncpy(m_aItems[insertAt].szText, pszText, F_MENU_MAX_TEXT - 1);
        m_aItems[insertAt].szText[F_MENU_MAX_TEXT - 1] = '\0';
    }
    m_cItems++;
    if (m_iSelected >= insertAt)
    m_iSelected++;
    RecalcLayout();
    return insertAt;
}

/*!
 * @brief Remove item at idx, optionally destroying its attached submenu.
 * @param [in] idx              Entry index.
 * @param [in] bDestroySubmenu  TRUE to destroy the submenu window.
 * @param [in] pOwner           Owning window registry.
 * @return TRUE on success, FALSE if index is invalid.
 * @retval TRUE   Entry deleted.
 * @retval FALSE  Invalid index.
 */
BOOL Fs_WndMenu::DeleteEntryAt(SHORT idx, BOOL bDestroySubmenu, Fs_WndList *pOwner)
{
    SHORT i;
    if (idx < 0 || idx >= m_cItems) return FALSE;if (bDestroySubmenu &&
        (m_aItems[idx].afStyle & MIS_SUBMENU) &&
        m_aItems[idx].hwndSubMenu != NULLHANDLE && pOwner) {
        pOwner->DestroyTree((ULONG)m_aItems[idx].hwndSubMenu);
    }
    for (i = idx; i < m_cItems - 1; i++) {
        m_aItems[i] = m_aItems[i + 1];
        m_aItems[i].iPosition = i;
    }
    memset(&m_aItems[m_cItems - 1], 0, sizeof(Fs_MenuEntry));
    m_cItems--;
    if (m_iSelected == idx)      m_iSelected = -1;
    else if (m_iSelected > idx)  m_iSelected--;
    RecalcLayout();
    return TRUE;
}

/*!
 * @brief Draw an OS/2 Warp 4 titlebar button cell (flat at rest, recessed when pressed).
 */
static void DrawWarp4Button(HDC hdc, LONG x0, LONG y0, LONG x1, LONG y1, BOOL bSel)
{
    POINTL    p0;
    BOXPARAMS bp;

    if (x1 - x0 < 4 || y1 - y0 < 4) return;

    /* Flat light grey background (SYSCLR_BUTTONMIDDLE) */
    SrvSetColor(hdc, SYSCLR_BUTTONMIDDLE);
    p0.x = x0;
    p0.y = y0;
    GreSetCurrentPosition(hdc, &p0);
    bp.ptl.x   = x1;
    bp.ptl.y   = y1;
    bp.sizl.cx = 0;
    bp.sizl.cy = 0;
    GreBoxInterior(hdc, &bp);

    /* Draw recessed 3D border only when pressed */
    if (bSel) {
        SrvSetColor(hdc, SYSCLR_BUTTONDARK);
        SrvDrawLine(hdc, x0, y1, x1 + 1, y1);
        SrvDrawLine(hdc, x0, y0, x0, y1 + 1);

        SrvSetColor(hdc, SYSCLR_BUTTONLIGHT);
        SrvDrawLine(hdc, x0, y0, x1 + 1, y0);
        SrvDrawLine(hdc, x1, y0, x1, y1 + 1);
    }
}

/*!
 * @brief Menu (WC_MENU) window procedure.
 * @param [in] pOwner  Owning registry.
 * @param [in] msg     Message identifier.
 * @param [in] mp1     First message parameter.
 * @param [in] mp2     Second message parameter.
 * @return Message result (MRESULT).
 * @retval 0              Default processing or no result.
 * @retval MRFROMSHORT    Short result packed in MRESULT.
 * @retval MRFROMLONG     Long result packed in MRESULT.
 */
MRESULT Fs_WndMenu::WndProc(Fs_WndList *pOwner, ULONG msg,
MPARAM mp1, MPARAM mp2)
{
    int ctx;
    ctx = F_DbgCtxEnterf(F_DBG_SEC_FS_SERVER, F_DBG_LVL_VERBOSE,
        "[WND] MenuWndProc(hwnd=%lu, msg=0x%lx)",
        (unsigned long)m_iHwnd, (unsigned long)msg);
    switch (msg) {
        case WM_PAINT: {
            HDC   hdc;
            LONG  cx, cy;
            SHORT i;
            hdc = EnsureDC();
            if (hdc == NULLHANDLE) {
                F_DbgCtxExitf(ctx, "0 (no DC)");
                return 0;
            }
            RecalcLayout();
            cx = m_cx;
            cy = m_cy;

            /* Background fill */
            SrvFillWindow(hdc, cx, cy, SYSCLR_BUTTONMIDDLE);

            if (m_ulId == FID_SYSMENU) {
                BOOL bSel = (m_iSelected == 0);
                LONG side = (cx < cy) ? cx : cy;
                LONG x0 = 0, y0 = 0, x1 = side - 1, y1 = side - 1;
                if (x1 > x0 && y1 > y0) {
                    DrawWarp4Button(hdc, x0, y0, x1, y1, bSel);

                    /* OS/2 Warp 4 system menu glyph: down-pointing triangle over horizontal bar */
                    LONG shift = bSel ? 1 : 0;
                    LONG mx  = (x0 + x1) / 2 + shift;
                    LONG my  = (y0 + y1) / 2 - shift;
                    LONG halfW = (side >= 16) ? 4 : 3;

                    /* Downward triangle above center (white top/left, dark grey right) */
                    SrvSetColor(hdc, SYSCLR_BUTTONLIGHT);
                    SrvDrawLine(hdc, mx - halfW, my + 4, mx + halfW + 1, my + 4);
                    SrvDrawLine(hdc, mx - halfW, my + 4, mx, my);

                    SrvSetColor(hdc, SYSCLR_BUTTONDARK);
                    SrvDrawLine(hdc, mx, my, mx + halfW + 1, my + 4);
                    SrvDrawLine(hdc, mx - halfW + 1, my + 3, mx + halfW, my + 3);

                    /* Horizontal bar below triangle (white top/left, dark grey bottom/right) */
                    SrvSetColor(hdc, SYSCLR_BUTTONLIGHT);
                    SrvDrawLine(hdc, mx - halfW, my - 2, mx + halfW + 1, my - 2);
                    SrvSetColor(hdc, SYSCLR_BUTTONDARK);
                    SrvDrawLine(hdc, mx - halfW, my - 3, mx + halfW + 1, my - 3);
                }
                F_DbgCtxExitf(ctx, "0 (painted sysmenu %ldx%ld)", (long)cx, (long)cy);
                return 0;
            }

            if (m_ulId == FID_MINMAX) {
                /* Uniform light grey background (SYSCLR_BUTTONMIDDLE) */
                SrvFillWindow(hdc, cx, cy, SYSCLR_BUTTONMIDDLE);

                for (i = 0; i < m_cItems; i++) {
                    const RECTL &r = m_aItems[i].rclItem;
                    BOOL bSel = (i == m_iSelected);
                    BOOL bDis = ((m_aItems[i].afAttribute & MIA_DISABLED) != 0);
                    LONG x0 = r.xLeft;
                    LONG y0 = r.yBottom; /* Bottom in OS/2 PM */
                    LONG x1 = r.xRight - 1;
                    LONG y1 = r.yTop - 1; /* Top in OS/2 PM */
                    LONG w  = x1 - x0;
                    LONG h  = y1 - y0;
                    LONG shift = bSel ? 1 : 0;
                    LONG fgDark  = bDis ? SYSCLR_MENUDISABLEDTEXT : SYSCLR_BUTTONDARK;
                    LONG fgLight = SYSCLR_BUTTONLIGHT;

                    if (w <= 4 || h <= 4) continue;

                    DrawWarp4Button(hdc, x0, y0, x1, y1, bSel);

                    if (m_aItems[i].id == SC_CLOSE) {
                        /* 1st button: 2px raised square with diagonal slash (bottom-left to top-right) */
                        LONG pad = 2;
                        LONG cx0 = x0 + pad + shift;
                        LONG cy0 = y0 + pad - shift;
                        LONG cx1 = x1 - pad + shift;
                        LONG cy1 = y1 - pad - shift;
                        if (cx1 > cx0 + 4 && cy1 > cy0 + 4) {
                            /* Outer 1px raised bevel */
                            SrvSetColor(hdc, fgLight);
                            SrvDrawLine(hdc, cx0, cy1, cx1 + 1, cy1);
                            SrvDrawLine(hdc, cx0, cy0, cx0, cy1 + 1);
                            SrvSetColor(hdc, fgDark);
                            SrvDrawLine(hdc, cx0 + 1, cy0, cx1 + 1, cy0);
                            SrvDrawLine(hdc, cx1, cy0, cx1, cy1);

                            /* Inner 1px bevel */
                            SrvSetColor(hdc, fgLight);
                            SrvDrawLine(hdc, cx0 + 1, cy1 - 1, cx1, cy1 - 1);
                            SrvDrawLine(hdc, cx0 + 1, cy0 + 1, cx0 + 1, cy1);
                            SrvSetColor(hdc, fgDark);
                            SrvDrawLine(hdc, cx0 + 2, cy0 + 1, cx1, cy0 + 1);
                            SrvDrawLine(hdc, cx1 - 1, cy0 + 1, cx1 - 1, cy1 - 1);

                            /* Diagonal slash from bottom-left to top-right */
                            SrvSetColor(hdc, fgLight);
                            SrvDrawLine(hdc, cx0 + 2, cy0 + 2, cx1 - 1, cy1 - 1);
                            SrvSetColor(hdc, fgDark);
                            SrvDrawLine(hdc, cx0 + 3, cy0 + 2, cx1 - 1, cy1 - 2);
                        }
                    } else if (m_aItems[i].id == SC_MINIMIZE) {
                        /* 2nd button (Minimize): small centered 2px raised square */
                        LONG sq  = (w < h ? w : h) / 3;
                        if (sq < 5) sq = 5;
                        LONG sx0 = x0 + (w - sq) / 2 + shift;
                        LONG sy0 = y0 + (h - sq) / 2 - shift;
                        LONG sx1 = sx0 + sq;
                        LONG sy1 = sy0 + sq;

                        SrvSetColor(hdc, fgLight);
                        SrvDrawLine(hdc, sx0, sy1, sx1 + 1, sy1);
                        SrvDrawLine(hdc, sx0, sy0, sx0, sy1 + 1);

                        SrvSetColor(hdc, fgDark);
                        SrvDrawLine(hdc, sx0 + 1, sy0, sx1 + 1, sy0);
                        SrvDrawLine(hdc, sx1, sy0, sx1, sy1);
                    } else if (m_aItems[i].id == SC_HIDE) {
                        /* 2nd button (Hide): dotted raised square on flat background */
                        LONG pad = 3;
                        LONG sx0 = x0 + pad + shift;
                        LONG sy0 = y0 + pad - shift;
                        LONG sx1 = x1 - pad + shift;
                        LONG sy1 = y1 - pad - shift;
                        LONG k;

                        SrvSetColor(hdc, fgLight);
                        for (k = sx0; k <= sx1; k += 2)
                            SrvDrawLine(hdc, k, sy1, k + 1, sy1);
                        for (k = sy0; k <= sy1; k += 2)
                            SrvDrawLine(hdc, sx0, k, sx0, k + 1);

                        SrvSetColor(hdc, fgDark);
                        for (k = sx0; k <= sx1; k += 2)
                            SrvDrawLine(hdc, k, sy0, k + 1, sy0);
                        for (k = sy0; k <= sy1; k += 2)
                            SrvDrawLine(hdc, sx1, k, sx1, k + 1);
                    } else if (m_aItems[i].id == SC_MAXIMIZE) {
                        /* 3rd button (Maximize): large 2px raised frame on flat background */
                        LONG pad = 2;
                        LONG mx0 = x0 + pad + shift;
                        LONG my0 = y0 + pad - shift;
                        LONG mx1 = x1 - pad + shift;
                        LONG my1 = y1 - pad - shift;
                        if (mx1 > mx0 + 4 && my1 > my0 + 4) {
                            /* Outer 1px raised bevel */
                            SrvSetColor(hdc, fgLight);
                            SrvDrawLine(hdc, mx0, my1, mx1 + 1, my1);
                            SrvDrawLine(hdc, mx0, my0, mx0, my1 + 1);
                            SrvSetColor(hdc, fgDark);
                            SrvDrawLine(hdc, mx0 + 1, my0, mx1 + 1, my0);
                            SrvDrawLine(hdc, mx1, my0, mx1, my1);

                            /* Inner 1px bevel */
                            SrvSetColor(hdc, fgLight);
                            SrvDrawLine(hdc, mx0 + 1, my1 - 1, mx1, my1 - 1);
                            SrvDrawLine(hdc, mx0 + 1, my0 + 1, mx0 + 1, my1);
                            SrvSetColor(hdc, fgDark);
                            SrvDrawLine(hdc, mx0 + 2, my0 + 1, mx1, my0 + 1);
                            SrvDrawLine(hdc, mx1 - 1, my0 + 1, mx1 - 1, my1 - 1);
                        }
                    } else if (m_aItems[i].id == SC_RESTORE) {
                        /* 3rd button (Restore): two overlapping raised squares */
                        LONG pad = 2;
                        LONG rx0 = x0 + pad + shift;
                        LONG ry0 = y0 + pad - shift;
                        LONG rx1 = x1 - pad + shift;
                        LONG ry1 = y1 - pad - shift;
                        LONG off = 3;
                        if (rx1 - rx0 > 6 && ry1 - ry0 > 6) {
                            /* Back top-right square */
                            SrvSetColor(hdc, fgLight);
                            SrvDrawLine(hdc, rx0 + off, ry1, rx1 + 1, ry1);
                            SrvDrawLine(hdc, rx0 + off, ry1 - off, rx0 + off, ry1 + 1);
                            SrvSetColor(hdc, fgDark);
                            SrvDrawLine(hdc, rx1, ry0 + off, rx1, ry1);
                            SrvDrawLine(hdc, rx1 - off + 1, ry0 + off, rx1 + 1, ry0 + off);

                            /* Front bottom-left square */
                            SrvSetColor(hdc, fgLight);
                            SrvDrawLine(hdc, rx0, ry1 - off, rx1 - off + 1, ry1 - off);
                            SrvDrawLine(hdc, rx0, ry0, rx0, ry1 - off + 1);
                            SrvSetColor(hdc, fgDark);
                            SrvDrawLine(hdc, rx0 + 1, ry0, rx1 - off + 1, ry0);
                            SrvDrawLine(hdc, rx1 - off, ry0, rx1 - off, ry1 - off);
                        }
                    }
                }
                F_DbgCtxExitf(ctx, "0 (painted minmax %ldx%ld, items=%d)",
                              (long)cx, (long)cy, (int)m_cItems);
                return 0;
            }

            if (IsActionBar()) {
                /* Bottom border line separating action bar from client area */
                if (cx > 0 && cy > 0) {
                    SrvSetColor(hdc, SYSCLR_WINDOWFRAME);
                    SrvDrawLine(hdc, 0, 0, cx - 1, 0);
                }
            } else {
                /* 3D popup frame border */
                if (cx > 2 && cy > 2) {
                    SrvSetColor(hdc, SYSCLR_WINDOWFRAME);
                    SrvDrawLine(hdc, 0, 0, cx - 1, 0);
                    SrvDrawLine(hdc, 0, cy - 1, cx - 1, cy - 1);
                    SrvDrawLine(hdc, 0, 0, 0, cy - 1);
                    SrvDrawLine(hdc, cx - 1, 0, cx - 1, cy - 1);
                    SrvSetColor(hdc, SYSCLR_BUTTONLIGHT);
                    SrvDrawLine(hdc, 1, 1, 1, cy - 2);
                    SrvDrawLine(hdc, 1, cy - 2, cx - 2, cy - 2);
                    SrvSetColor(hdc, SYSCLR_BUTTONDARK);
                    SrvDrawLine(hdc, 1, 1, cx - 2, 1);
                    SrvDrawLine(hdc, cx - 2, 1, cx - 2, cy - 2);
                }
            }
            /* Draw each item */
            for (i = 0; i < m_cItems; i++) {
                const RECTL &r = m_aItems[i].rclItem;
                BOOL bSel = (i == m_iSelected);
                BOOL bDis = ((m_aItems[i].afAttribute & MIA_DISABLED) != 0);
                BOOL bChk = ((m_aItems[i].afAttribute & MIA_CHECKED) != 0);
                if (m_aItems[i].afStyle & MIS_SEPARATOR) {
                    if (IsActionBar()) {
                        LONG mx = (r.xLeft + r.xRight) / 2;
                        SrvSetColor(hdc, SYSCLR_BUTTONDARK);
                        SrvDrawLine(hdc, mx, r.yBottom + 2, mx, r.yTop - 2);
                    } else {
                        LONG my = (r.yBottom + r.yTop) / 2;
                        SrvSetColor(hdc, SYSCLR_BUTTONDARK);
                        SrvDrawLine(hdc, r.xLeft + 2, my + 1, r.xRight - 3, my + 1);
                        SrvSetColor(hdc, SYSCLR_BUTTONLIGHT);
                        SrvDrawLine(hdc, r.xLeft + 2, my, r.xRight - 3, my);
                    }
                    continue;
                }
                if (bSel && !bDis && r.xRight > r.xLeft && r.yTop > r.yBottom) {
                    POINTL    p0;
                    BOXPARAMS bp;
                    SrvSetColor(hdc, SYSCLR_HILITEBACKGROUND);
                    p0.x = r.xLeft; p0.y = r.yBottom;
                    GreSetCurrentPosition(hdc, &p0);
                    bp.ptl.x = r.xRight;
                    bp.ptl.y = r.yTop;
                    bp.sizl.cx = 0;
                    bp.sizl.cy = 0;
                    GreBoxInterior(hdc, &bp);
                }

                DrawTextPlaceholder(hdc, i, bSel, bDis);

                /* Checkmark glyph on left margin of vertical menu items */
                if (bChk && !IsActionBar() && (r.yTop - r.yBottom) >= 10) {
                    LONG cx0 = r.xLeft + 4;
                    LONG cy0 = (r.yBottom + r.yTop) / 2;
                    SrvSetColor(hdc, bDis ? SYSCLR_MENUDISABLEDTEXT
                        : (bSel ? SYSCLR_HILITEFOREGROUND
                        : SYSCLR_MENUTEXT));
                    SrvDrawLine(hdc, cx0, cy0, cx0 + 2, cy0 - 2);
                    SrvDrawLine(hdc, cx0 + 2, cy0 - 2, cx0 + 6, cy0 + 3);
                }
                /* Submenu arrow indicator on right edge of vertical menu items */
                if ((m_aItems[i].afStyle & MIS_SUBMENU) && !IsActionBar() &&
                    (r.xRight - r.xLeft) > 16) {
                    LONG ax = r.xRight - 8;
                    LONG ay = (r.yBottom + r.yTop) / 2;
                    SrvSetColor(hdc, bDis ? SYSCLR_MENUDISABLEDTEXT
                        : (bSel ? SYSCLR_HILITEFOREGROUND
                        : SYSCLR_MENUTEXT));
                    SrvDrawLine(hdc, ax, ay - 3, ax + 3, ay);
                    SrvDrawLine(hdc, ax + 3, ay, ax, ay + 3);
                    SrvDrawLine(hdc, ax, ay - 3, ax, ay + 3);
                }
            }
            F_DbgCtxExitf(ctx, "0 (painted menu %ldx%ld, items=%d, sel=%d)",
                (long)cx, (long)cy, (int)m_cItems, (int)m_iSelected);
            return 0;
        }

        case WM_SIZE:
            RecalcLayout();
            F_DbgCtxExitf(ctx, "0 (WM_SIZE %ldx%ld)", (long)m_cx, (long)m_cy);
            return 0;

        case MM_INSERTITEM:
        {
            PMENUITEM pmi   = (PMENUITEM)(mp1);
            PSZ       psz   = (PSZ)(mp2);
            SHORT     res;
            if (!pmi) {
                F_DbgCtxExitf(ctx, "MIT_ERROR (null MENUITEM)");
                return MRFROMSHORT(MIT_ERROR);
            }

        res = InsertEntry(pmi->iPosition, pmi->afStyle, pmi->afAttribute,
            pmi->id, pmi->hwndSubMenu, pmi->hItem,
            (const char *)psz);
        if (res >= 0 && pOwner)
            pOwner->PostMsg(m_iHwnd, WM_PAINT, 0, 0);

        F_DbgCtxExitf(ctx, "%d (MM_INSERTITEM id=%u)", (int)res, (unsigned)pmi->id);
        return MRFROMSHORT(res);
    }

    case MM_DELETEITEM:
    case MM_REMOVEITEM: {
        USHORT      id         = SHORT1FROMMP(mp1);
        BOOL        bInclude   = (SHORT2FROMMP(mp1) != 0);
        Fs_WndMenu *pTarget    = NULL;
        SHORT       idx        = FindIndexById(id, bInclude, pOwner, &pTarget);
        BOOL        bDestroy   = (msg == MM_DELETEITEM);

        if (idx >= 0 && pTarget) {
            pTarget->DeleteEntryAt(idx, bDestroy, pOwner);
            if (pOwner) pOwner->PostMsg(pTarget->GetHwnd(), WM_PAINT, 0, 0);
            F_DbgCtxExitf(ctx, "%d (%s id=%u)", (int)pTarget->m_cItems,
                          bDestroy ? "MM_DELETEITEM" : "MM_REMOVEITEM", (unsigned)id);
            return MRFROMSHORT(pTarget->m_cItems);
        }

        F_DbgCtxExitf(ctx, "MIT_ERROR (%s not found id=%u)",
                      bDestroy ? "MM_DELETEITEM" : "MM_REMOVEITEM", (unsigned)id);
        return MRFROMSHORT(MIT_ERROR);
    }

    case MM_QUERYITEMCOUNT:
F_DbgCtxExitf(ctx, "%d (MM_QUERYITEMCOUNT)", (int)m_cItems);
return MRFROMSHORT(m_cItems);case MM_ITEMIDFROMPOSITION: {
SHORT pos = SHORT1FROMMP(mp1);
if (pos >= 0 && pos < m_cItems) {
F_DbgCtxExitf(ctx, "0x%x (MM_ITEMIDFROMPOSITION pos=%d)",
(unsigned)m_aItems[pos].id, (int)pos);
return MRFROMSHORT(m_aItems[pos].id);
}
F_DbgCtxExitf(ctx, "MIT_ERROR (MM_ITEMIDFROMPOSITION pos=%d)", (int)pos);
return MRFROMSHORT(MIT_ERROR);
}case MM_ITEMPOSITIONFROMID: {
USHORT      id       = SHORT1FROMMP(mp1);
BOOL        bInclude = (SHORT2FROMMP(mp1) != 0);
Fs_WndMenu *pTarget  = NULL;
SHORT       idx      = FindIndexById(id, bInclude, pOwner, &pTarget);if (idx >= 0) {
F_DbgCtxExitf(ctx, "%d (MM_ITEMPOSITIONFROMID id=%u)", (int)idx, (unsigned)id);
return MRFROMSHORT(idx);
}
F_DbgCtxExitf(ctx, "MIT_NONE (MM_ITEMPOSITIONFROMID id=%u)", (unsigned)id);
return MRFROMSHORT(MIT_NONE);
}case MM_QUERYITEM: {
USHORT      id       = SHORT1FROMMP(mp1);
BOOL        bInclude = (SHORT2FROMMP(mp1) != 0);
PMENUITEM   pmi      = (PMENUITEM)(mp2);
Fs_WndMenu *pTarget  = NULL;
SHORT       idx      = FindIndexById(id, bInclude, pOwner, &pTarget);if (idx >= 0 && pTarget && pmi) {
const Fs_MenuEntry &e = pTarget->m_aItems[idx];
pmi->iPosition   = e.iPosition;
pmi->afStyle     = e.afStyle;
pmi->afAttribute = e.afAttribute;
pmi->id          = e.id;
pmi->hwndSubMenu = e.hwndSubMenu;
pmi->hItem       = e.hItem;
F_DbgCtxExitf(ctx, "TRUE (MM_QUERYITEM id=%u)", (unsigned)id);
return MRFROMLONG(TRUE);
}
F_DbgCtxExitf(ctx, "FALSE (MM_QUERYITEM id=%u)", (unsigned)id);
return MRFROMLONG(FALSE);
}case MM_SETITEM: {
PMENUITEM   pmi      = (PMENUITEM)(mp1);
BOOL        bInclude = (SHORT1FROMMP(mp2) != 0);
Fs_WndMenu *pTarget  = NULL;
SHORT       idx;if (!pmi) {
F_DbgCtxExitf(ctx, "FALSE (MM_SETITEM null)");
return MRFROMLONG(FALSE);
}
idx = FindIndexById(pmi->id, bInclude, pOwner, &pTarget);
if (idx >= 0 && pTarget) {
Fs_MenuEntry &e = pTarget->m_aItems[idx];
e.afStyle     = pmi->afStyle;
e.afAttribute = pmi->afAttribute;
e.hwndSubMenu = pmi->hwndSubMenu;
e.hItem       = pmi->hItem;
pTarget->RecalcLayout();
if (pOwner) pOwner->PostMsg(pTarget->GetHwnd(), WM_PAINT, 0, 0);
F_DbgCtxExitf(ctx, "TRUE (MM_SETITEM id=%u)", (unsigned)pmi->id);
return MRFROMLONG(TRUE);
}
F_DbgCtxExitf(ctx, "FALSE (MM_SETITEM id=%u)", (unsigned)pmi->id);
return MRFROMLONG(FALSE);
}case MM_QUERYITEMATTR: {
USHORT      id       = SHORT1FROMMP(mp1);
BOOL        bInclude = (SHORT2FROMMP(mp1) != 0);
USHORT      usMask   = SHORT1FROMMP(mp2);
Fs_WndMenu *pTarget  = NULL;
SHORT       idx      = FindIndexById(id, bInclude, pOwner, &pTarget);if (idx >= 0 && pTarget) {
USHORT val = (USHORT)(pTarget->m_aItems[idx].afAttribute & usMask);
F_DbgCtxExitf(ctx, "0x%x (MM_QUERYITEMATTR id=%u)", (unsigned)val, (unsigned)id);
return MRFROMSHORT(val);
}
F_DbgCtxExitf(ctx, "0 (MM_QUERYITEMATTR not found id=%u)", (unsigned)id);
return MRFROMSHORT(0);
}
case MM_SETITEMATTR: {
USHORT      id       = SHORT1FROMMP(mp1);
BOOL        bInclude = (SHORT2FROMMP(mp1) != 0);
USHORT      usMask   = SHORT1FROMMP(mp2);
USHORT      usFlags  = SHORT2FROMMP(mp2);
Fs_WndMenu *pTarget  = NULL;
SHORT       idx      = FindIndexById(id, bInclude, pOwner, &pTarget);
if (idx >= 0 && pTarget) {
Fs_MenuEntry &e = pTarget->m_aItems[idx];
e.afAttribute = (USHORT)((e.afAttribute & ~usMask) | (usFlags & usMask));
if (pOwner) pOwner->PostMsg(pTarget->GetHwnd(), WM_PAINT, 0, 0);
F_DbgCtxExitf(ctx, "TRUE (MM_SETITEMATTR id=%u -> 0x%x)",
(unsigned)id, (unsigned)e.afAttribute);
return MRFROMLONG(TRUE);
}
F_DbgCtxExitf(ctx, "FALSE (MM_SETITEMATTR id=%u)", (unsigned)id);
return MRFROMLONG(FALSE);
}
    case MM_QUERYITEMTEXTLENGTH: {
        USHORT      id      = SHORT1FROMMP(mp1);
        Fs_WndMenu *pTarget = NULL;
        SHORT       idx     = FindIndexById(id, FALSE, pOwner, &pTarget);

        if (idx >= 0 && pTarget) {
            SHORT len = (SHORT)strlen(pTarget->m_aItems[idx].szText);
            F_DbgCtxExitf(ctx, "%d (MM_QUERYITEMTEXTLENGTH id=%u)", (int)len, (unsigned)id);
            return MRFROMSHORT(len);
        }
        F_DbgCtxExitf(ctx, "0 (MM_QUERYITEMTEXTLENGTH id=%u)", (unsigned)id);
        return MRFROMSHORT(0);
    }

    case MM_QUERYITEMTEXT: {
        USHORT      id      = SHORT1FROMMP(mp1);
        SHORT       cbMax   = SHORT2FROMMP(mp1);
        PSZ         pszBuf  = (PSZ)mp2;
        Fs_WndMenu *pTarget = NULL;
        SHORT       idx     = FindIndexById(id, FALSE, pOwner, &pTarget);

        if (idx >= 0 && pTarget && pszBuf && cbMax > 0) {
            SHORT len = (SHORT)strlen(pTarget->m_aItems[idx].szText);
            if (len >= cbMax) len = (SHORT)(cbMax - 1);
            memcpy(pszBuf, pTarget->m_aItems[idx].szText, (size_t)len);
            pszBuf[len] = '\0';
            F_DbgCtxExitf(ctx, "%d (MM_QUERYITEMTEXT id=%u)", (int)len, (unsigned)id);
            return MRFROMSHORT(len);
        }
        F_DbgCtxExitf(ctx, "0 (MM_QUERYITEMTEXT id=%u)", (unsigned)id);
        return MRFROMSHORT(0);
    }

    case MM_SETITEMTEXT: {
        USHORT      id      = SHORT1FROMMP(mp1);
        PSZ         pszText = (PSZ)mp2;
        Fs_WndMenu *pTarget = NULL;
        SHORT       idx     = FindIndexById(id, FALSE, pOwner, &pTarget);

        if (idx >= 0 && pTarget) {
            Fs_MenuEntry &e = pTarget->m_aItems[idx];
            if (pszText) {
                strncpy(e.szText, (const char *)pszText, F_MENU_MAX_TEXT - 1);
                e.szText[F_MENU_MAX_TEXT - 1] = '\0';
            } else {
                e.szText[0] = '\0';
            }
            pTarget->RecalcLayout();
            if (pOwner) pOwner->PostMsg(pTarget->GetHwnd(), WM_PAINT, 0, 0);
            F_DbgCtxExitf(ctx, "TRUE (MM_SETITEMTEXT id=%u)", (unsigned)id);
            return MRFROMLONG(TRUE);
        }
        F_DbgCtxExitf(ctx, "FALSE (MM_SETITEMTEXT id=%u)", (unsigned)id);
        return MRFROMLONG(FALSE);
    }

    case MM_SETITEMHANDLE: {
        USHORT      id      = SHORT1FROMMP(mp1);
        ULONG       hNew    = LONGFROMMP(mp2);
        Fs_WndMenu *pTarget = NULL;
        SHORT       idx     = FindIndexById(id, FALSE, pOwner, &pTarget);

        if (idx >= 0 && pTarget) {
            pTarget->m_aItems[idx].hItem = hNew;
            F_DbgCtxExitf(ctx, "TRUE (MM_SETITEMHANDLE id=%u)", (unsigned)id);
            return MRFROMLONG(TRUE);
        }
        F_DbgCtxExitf(ctx, "FALSE (MM_SETITEMHANDLE id=%u)", (unsigned)id);
        return MRFROMLONG(FALSE);
    }
case MM_ISITEMVALID: {
USHORT      id       = SHORT1FROMMP(mp1);
BOOL        bInclude = (SHORT2FROMMP(mp1) != 0);
Fs_WndMenu *pTarget  = NULL;
SHORT       idx      = FindIndexById(id, bInclude, pOwner, &pTarget);
BOOL        bValid   = (idx >= 0 && pTarget != NULL) ? TRUE : FALSE;
F_DbgCtxExitf(ctx, "%d (MM_ISITEMVALID id=%u)", (int)bValid, (unsigned)id);
return MRFROMLONG(bValid);
}
case MM_SELECTITEM: {
USHORT id       = SHORT1FROMMP(mp1);
BOOL   bPost    = (SHORT2FROMMP(mp1) != 0);
BOOL   bInclude = (SHORT1FROMMP(mp2) != 0);
if (id == 0xFFFF) {
SelectIndex(pOwner, -1, TRUE);
F_DbgCtxExitf(ctx, "TRUE (MM_SELECTITEM deselect)");
return MRFROMLONG(TRUE);
}
Fs_WndMenu *pTarget = NULL;
SHORT idx = FindIndexById(id, bInclude, pOwner, &pTarget);
if (idx >= 0 && pTarget) {
pTarget->SelectIndex(pOwner, idx, TRUE);
if (bPost)
pTarget->ActivateItem(pOwner, idx, CMDSRC_MENU, FALSE);
F_DbgCtxExitf(ctx, "TRUE (MM_SELECTITEM id=%u, post=%d)",
(unsigned)id, (int)bPost);
return MRFROMLONG(TRUE);
}
F_DbgCtxExitf(ctx, "FALSE (MM_SELECTITEM id=%u)", (unsigned)id);
return MRFROMLONG(FALSE);
}
case MM_QUERYSELITEMID: {
BOOL bInclude = (SHORT1FROMMP(mp2) != 0);
if (m_iSelected >= 0 && m_iSelected < m_cItems) {
if (bInclude &&
(m_aItems[m_iSelected].afStyle & MIS_SUBMENU) &&
m_aItems[m_iSelected].hwndSubMenu != NULLHANDLE && pOwner) {
Fs_Wnd *pSub = pOwner->Find((ULONG)m_aItems[m_iSelected].hwndSubMenu);
if (pSub && pSub->GetClassAtom() == LOUSHORT((ULONG)(const void *)WC_MENU)) {
MRESULT subSel = pSub->WndProc(pOwner, MM_QUERYSELITEMID, mp1, mp2);
if (SHORT1FROMMR(subSel) != (SHORT)MIT_NONE) {
F_DbgCtxExitf(ctx, "0x%x (MM_QUERYSELITEMID sub)",
(unsigned)SHORT1FROMMR(subSel));
return subSel;
}
}
}
F_DbgCtxExitf(ctx, "0x%x (MM_QUERYSELITEMID)",
(unsigned)m_aItems[m_iSelected].id);
return MRFROMSHORT(m_aItems[m_iSelected].id);
}
F_DbgCtxExitf(ctx, "MIT_NONE (MM_QUERYSELITEMID)");
return MRFROMSHORT(MIT_NONE);
}
case MM_STARTMENUMODE: {
BOOL bShowSubmenu = (SHORT1FROMMP(mp1) != 0);
BOOL bResume      = (SHORT2FROMMP(mp1) != 0);
(void)bResume;
EnterMenuMode(pOwner, TRUE);
if (bShowSubmenu && m_iSelected >= 0)
ActivateItem(pOwner, m_iSelected, CMDSRC_MENU, FALSE);
F_DbgCtxExitf(ctx, "TRUE (MM_STARTMENUMODE)");
return MRFROMLONG(TRUE);
}
case MM_ENDMENUMODE: {
BOOL bDismiss = (SHORT1FROMMP(mp1) != 0);
ExitMenuMode(pOwner, bDismiss);
F_DbgCtxExitf(ctx, "TRUE (MM_ENDMENUMODE dismiss=%d)", (int)bDismiss);
return MRFROMLONG(TRUE);
}
case WM_BUTTON1DOWN: {
SHORT mx = SHORT1FROMMP(mp1);
SHORT my = SHORT2FROMMP(mp1);
SHORT hit;
RecalcLayout();
hit = HitTestItem(mx, my);
if (hit >= 0) {
m_bCaptured = TRUE;
EnterMenuMode(pOwner, FALSE);
SelectIndex(pOwner, hit, TRUE);
if (m_aItems[hit].afStyle & MIS_SUBMENU)
ActivateItem(pOwner, hit, CMDSRC_MENU, TRUE);
} else {
ExitMenuMode(pOwner, TRUE);
}
F_DbgCtxExitf(ctx, "1 (WM_BUTTON1DOWN hit=%d)", (int)hit);
return MRFROMLONG(TRUE);
}
case WM_MOUSEMOVE: {
if (m_bMenuMode || m_bCaptured) {
SHORT mx  = SHORT1FROMMP(mp1);
SHORT my  = SHORT2FROMMP(mp1);
SHORT hit = HitTestItem(mx, my);
if (hit >= 0 && hit != m_iSelected) {
SelectIndex(pOwner, hit, TRUE);
}
F_DbgCtxExitf(ctx, "1 (WM_MOUSEMOVE hit=%d)", (int)hit);
return MRFROMLONG(TRUE);
}
break;
}
case WM_BUTTON1UP: {
SHORT mx  = SHORT1FROMMP(mp1);
SHORT my  = SHORT2FROMMP(mp1);
SHORT hit = HitTestItem(mx, my);
m_bCaptured = FALSE;
if (hit >= 0) {
SelectIndex(pOwner, hit, FALSE);
if (!(m_aItems[hit].afStyle & MIS_SUBMENU))
ActivateItem(pOwner, hit, CMDSRC_MENU, TRUE);
} else if (!IsActionBar()) {
ExitMenuMode(pOwner, TRUE);
}
F_DbgCtxExitf(ctx, "1 (WM_BUTTON1UP hit=%d)", (int)hit);
return MRFROMLONG(TRUE);
}
case WM_CHAR: {
USHORT fsFlags = SHORT1FROMMP(mp1);
USHORT usVk    = SHORT2FROMMP(mp2);
BOOL   bHBar   = IsActionBar();
if (fsFlags & KC_KEYUP) break;
if (fsFlags & KC_VIRTUALKEY) {
switch (usVk) {
case VK_LEFT:
if (bHBar) {
EnterMenuMode(pOwner, FALSE);
SelectIndex(pOwner, NextSelectableIndex(m_iSelected, -1), TRUE);
} else {
ExitMenuMode(pOwner, TRUE);
}
F_DbgCtxExitf(ctx, "1 (WM_CHAR VK_LEFT)");
return MRFROMLONG(TRUE);
case VK_RIGHT:
if (bHBar) {
EnterMenuMode(pOwner, FALSE);
SelectIndex(pOwner, NextSelectableIndex(m_iSelected, 1), TRUE);
} else if (m_iSelected >= 0 &&
(m_aItems[m_iSelected].afStyle & MIS_SUBMENU)) {
ActivateItem(pOwner, m_iSelected, CMDSRC_MENU, FALSE);
}
F_DbgCtxExitf(ctx, "1 (WM_CHAR VK_RIGHT)");
return MRFROMLONG(TRUE);
case VK_UP:
if (!bHBar) {
EnterMenuMode(pOwner, FALSE);
SelectIndex(pOwner, NextSelectableIndex(m_iSelected, -1), TRUE);
}
F_DbgCtxExitf(ctx, "1 (WM_CHAR VK_UP)");
return MRFROMLONG(TRUE);
case VK_DOWN:
if (bHBar) {
EnterMenuMode(pOwner, TRUE);
if (m_iSelected >= 0 &&
(m_aItems[m_iSelected].afStyle & MIS_SUBMENU)) {
ActivateItem(pOwner, m_iSelected, CMDSRC_MENU, FALSE);
}
} else {
EnterMenuMode(pOwner, FALSE);
SelectIndex(pOwner, NextSelectableIndex(m_iSelected, 1), TRUE);
}
F_DbgCtxExitf(ctx, "1 (WM_CHAR VK_DOWN)");
return MRFROMLONG(TRUE);
case VK_NEWLINE:
case VK_ENTER:
if (m_iSelected >= 0) {
ActivateItem(pOwner, m_iSelected, CMDSRC_MENU, FALSE);
}
F_DbgCtxExitf(ctx, "1 (WM_CHAR VK_ENTER)");
return MRFROMLONG(TRUE);
case VK_ESC:
ExitMenuMode(pOwner, TRUE);
F_DbgCtxExitf(ctx, "1 (WM_CHAR VK_ESC)");
return MRFROMLONG(TRUE);
default:
break;
}
}
break;
}
case WM_HITTEST: {
USHORT ht = (m_flStyle & WS_DISABLED) ? HT_ERROR : HT_NORMAL;
F_DbgCtxExitf(ctx, "0x%x (WM_HITTEST)", (unsigned)ht);
return MRFROMSHORT(ht);
}
case WM_SYSCOLORCHANGE:
case WM_PRESPARAMCHANGED:
if (pOwner) pOwner->PostMsg(m_iHwnd, WM_PAINT, 0, 0);
F_DbgCtxExitf(ctx, "0 (repaint scheduled)");
return 0;
default:
break;
}
{
MRESULT mres = Fs_Wnd::WndProc(pOwner, msg, mp1, mp2);
F_DbgCtxExitf(ctx, "0x%lx (default)", (unsigned long)mres);
return mres;
}
}
