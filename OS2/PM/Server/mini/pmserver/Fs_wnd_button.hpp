/*!
 * @file Fs_wnd_button.hpp
 * @brief Button window class (WC_BUTTON).
 */
#ifndef FS_WND_BUTTON_HPP
#define FS_WND_BUTTON_HPP

#include "Fs_wnd.hpp"

/*!
 * @brief Server-side WC_BUTTON window implementation.
 *
 * Encapsulates push buttons, check boxes, 3-state boxes, radio buttons,
 * and user buttons along with their hilite/check/capture state.
 */
class Fs_WndButton : public Fs_Wnd {
public:
    Fs_WndButton();
    virtual ~Fs_WndButton();

    virtual MRESULT WndProc(Fs_WndList *pOwner, ULONG msg,
                            MPARAM mp1, MPARAM mp2);

    USHORT GetCheckState() const { return m_usCheck; }
    void   SetCheckState(USHORT s) { m_usCheck = s; }

private:
    void PerformClick(Fs_WndList *pOwner);
    void UncheckRadioGroup(Fs_WndList *pOwner);
    LONG QueryRadioCheckIndex(Fs_WndList *pOwner) const;

    BOOL   m_bHilited;
    USHORT m_usCheck;   /*!< 0 = unchecked, 1 = checked, 2 = indeterminate. */
    BOOL   m_bCaptured;
};

#endif /* FS_WND_BUTTON_HPP */
