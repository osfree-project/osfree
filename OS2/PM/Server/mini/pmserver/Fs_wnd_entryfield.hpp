/*!
 * @file Fs_wnd_entryfield.hpp
 * @brief Single-line entry field window class (WC_ENTRYFIELD).
 */
#ifndef FS_WND_ENTRYFIELD_HPP
#define FS_WND_ENTRYFIELD_HPP

#include "Fs_wnd.hpp"

/*! @brief Default text limit for WC_ENTRYFIELD per OS/2 PM specification. */
#define F_EF_DEFAULT_LIMIT 32
/*! @brief Maximum internal buffer capacity in Fs_WndEntryField. */
#define F_EF_MAX_BUF       256

/*!
 * @brief Server-side WC_ENTRYFIELD window implementation.
 *
 * Supports ES_MARGIN 3D sunken frame, ES_READONLY, ES_AUTOSCROLL,
 * cursor/selection tracking (EM_SETSEL / EM_QUERYSEL), text limit
 * (EM_SETTEXTLIMIT), change tracking (EM_QUERYCHANGED), keyboard input
 * (WM_CHAR), focus notifications (EN_SETFOCUS / EN_KILLFOCUS), and
 * change/overflow notifications (EN_CHANGE / EN_OVERFLOW).
 */
class Fs_WndEntryField : public Fs_Wnd {
public:
    Fs_WndEntryField();
    virtual ~Fs_WndEntryField();

    virtual MRESULT WndProc(Fs_WndList *pOwner, ULONG msg,
                            MPARAM mp1, MPARAM mp2);

private:
    void NotifyOwner(Fs_WndList *pOwner, USHORT usCode);
    void SyncFromTitle();
    void DeleteSelection();
    void InsertChar(Fs_WndList *pOwner, char ch);

    char   m_szText[F_EF_MAX_BUF];
    USHORT m_usLen;
    USHORT m_usLimit;
    USHORT m_usSelMin;
    USHORT m_usSelMax;
    USHORT m_usFirstChar;
    BOOL   m_bChanged;
    BOOL   m_bFocused;
};

#endif /* FS_WND_ENTRYFIELD_HPP */
