/*!
 * @file Fs_wnd_menu.hpp
 * @brief WC_MENU (Fs_WndMenu) server-side window class declaration.
 */
#ifndef FS_WND_MENU_HPP
#define FS_WND_MENU_HPP

#include "Fs_wnd.hpp"

/*! @brief Maximum number of items stored in a single WC_MENU instance. */
#define F_MENU_MAX_ITEMS    64

/*! @brief Maximum text length per menu item (including NUL terminator). */
#define F_MENU_MAX_TEXT     64

/*! @brief Internal storage entry for one OS/2 PM MENUITEM. */
struct Fs_MenuEntry {
    SHORT  iPosition;               /*!< 0-based position in menu. */
    USHORT afStyle;                 /*!< MIS_* style flags. */
    USHORT afAttribute;             /*!< MIA_* attribute flags. */
    USHORT id;                      /*!< Item command identifier. */
    HWND   hwndSubMenu;             /*!< Submenu window handle (if MIS_SUBMENU). */
    ULONG  hItem;                   /*!< Item handle / bitmap / user value. */
    char   szText[F_MENU_MAX_TEXT]; /*!< Item caption text (MIS_TEXT). */
    RECTL  rclItem;                 /*!< Cached item bounding box in window coords. */
};

/*!
 * @class Fs_WndMenu
 * @brief Server-side implementation of the standard WC_MENU window class.
 *
 * Supports both horizontal action bars (MS_ACTIONBAR / FID_MENU) and
 * vertical popup / submenu lists, full MM_* item management, mouse
 * tracking, keyboard navigation, and OS/2 PM owner notifications
 * (WM_INITMENU, WM_MENUSELECT, WM_COMMAND / WM_SYSCOMMAND / WM_HELP,
 * and WM_MENUEND).
 */
class Fs_WndMenu : public Fs_Wnd {
public:
    Fs_WndMenu();
    virtual ~Fs_WndMenu();

    virtual MRESULT WndProc(Fs_WndList *pOwner, ULONG msg,
                            MPARAM mp1, MPARAM mp2);

private:
    Fs_MenuEntry m_aItems[F_MENU_MAX_ITEMS]; /*!< Ordered array of menu items. */
    SHORT        m_cItems;                   /*!< Active item count. */
    SHORT        m_iSelected;                /*!< Selected item index, or -1 if none. */
    BOOL         m_bMenuMode;                /*!< TRUE while menu tracking is active. */
    BOOL         m_bCaptured;                /*!< TRUE while mouse button is held down. */

    BOOL   IsActionBar() const;
    SHORT  FindIndexById(USHORT id, BOOL bIncludeSubmenus,
                         Fs_WndList *pOwner, Fs_WndMenu **ppTargetMenu) const;
    void   RecalcLayout();
    SHORT  HitTestItem(SHORT x, SHORT y) const;
    void   NotifyOwnerSelect(Fs_WndList *pOwner, SHORT idx);
    void   SelectIndex(Fs_WndList *pOwner, SHORT newIdx, BOOL bNotify);
    void   ActivateItem(Fs_WndList *pOwner, SHORT idx, USHORT usCmdSrc, BOOL bPointer);
    void   EnterMenuMode(Fs_WndList *pOwner, BOOL bSelectFirst);
    void   ExitMenuMode(Fs_WndList *pOwner, BOOL bDismiss);
    SHORT  InsertEntry(SHORT iPos, USHORT afStyle, USHORT afAttr,
                       USHORT id, HWND hwndSubMenu, ULONG hItem,
                       const char *pszText);
    BOOL   DeleteEntryAt(SHORT idx, BOOL bDestroySubmenu, Fs_WndList *pOwner);
    SHORT  NextSelectableIndex(SHORT startIdx, SHORT step) const;
};

#endif /* FS_WND_MENU_HPP */

