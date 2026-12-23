/*!
 * @file Fs_wnd_static.hpp
 * @brief Static control window class (WC_STATIC).
 */
#ifndef FS_WND_STATIC_HPP
#define FS_WND_STATIC_HPP

#include "Fs_wnd.hpp"

/*!
 * @brief Server-side WC_STATIC window implementation.
 *
 * Supports SS_TEXT, SS_FGNDFRAME, SS_HALFTONEFRAME, SS_FGNDRECT,
 * SS_BKGNDRECT, SS_HALFTONERECT, SS_GROUPBOX, SS_ICON, SS_BITMAP,
 * SM_SETHANDLE / SM_QUERYHANDLE, and HT_TRANSPARENT hit-testing.
 */
class Fs_WndStatic : public Fs_Wnd {
public:
    Fs_WndStatic();
    virtual ~Fs_WndStatic();

    virtual MRESULT WndProc(Fs_WndList *pOwner, ULONG msg,
                            MPARAM mp1, MPARAM mp2);

private:
    ULONG m_hGraphic; /*!< HPOINTER or HBITMAP for SS_ICON / SS_BITMAP. */
};

#endif /* FS_WND_STATIC_HPP */
