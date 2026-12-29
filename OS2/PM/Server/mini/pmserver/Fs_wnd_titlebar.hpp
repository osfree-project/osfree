/*!
 * @file Fs_wnd_titlebar.hpp
 * @brief Title bar window class (WC_TITLEBAR).
 */
#ifndef FS_WND_TITLEBAR_HPP
#define FS_WND_TITLEBAR_HPP

#include "Fs_wnd.hpp"

/*!
 * @brief Server-side WC_TITLEBAR window implementation.
 *
 * Supports active/inactive highlight (TBM_SETHILITE / TBM_QUERYHILITE),
 * window drag initiation (posts WM_TRACKFRAME TF_MOVE), double-click
 * maximize/restore (posts WM_SYSCOMMAND SC_MAXIMIZE / SC_RESTORE),
 * and text parameter updates (WM_SETWINDOWPARAMS / WM_QUERYWINDOWPARAMS).
 */
class Fs_WndTitleBar : public Fs_Wnd {
public:
    Fs_WndTitleBar();
    virtual ~Fs_WndTitleBar();

    virtual MRESULT WndProc(Fs_WndList *pOwner, ULONG msg,
                            MPARAM mp1, MPARAM mp2);

private:
    BOOL m_bHilited;
};

#endif /* FS_WND_TITLEBAR_HPP */
