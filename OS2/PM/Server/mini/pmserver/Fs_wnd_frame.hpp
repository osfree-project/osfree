/*!
 * @file Fs_wnd_frame.hpp
 * @brief Frame window class (WC_FRAME).
 */
#ifndef FS_WND_FRAME_HPP
#define FS_WND_FRAME_HPP

#include "Fs_wnd.hpp"

/*!
 * @brief Server-side WC_FRAME window implementation.
 */
class Fs_WndFrame : public Fs_Wnd {
public:
    Fs_WndFrame();
    virtual ~Fs_WndFrame();

    /*! @brief Lay out standard frame controls and client inside current bounds. */
    void FormatFrame(Fs_WndList *pOwner);

    virtual MRESULT WndProc(Fs_WndList *pOwner, ULONG msg,
                            MPARAM mp1, MPARAM mp2);
};

#endif /* FS_WND_FRAME_HPP */
