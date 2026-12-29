/*!
 * @file Fs_wnd.hpp
 * @brief Base server-side window class (Fs_Wnd) and window registry (Fs_WndList).
 */
#ifndef FS_WND_HPP
#define FS_WND_HPP

class Fs_Wnd;
class Fs_WndList;

#if defined(__OS2__) || defined(__OS2V2__)
/*!
 * @def PMCAPIENTRY
 * @brief Calling convention for PMTCP handler/callback typedefs (OS/2).
 */
#define PMCAPIENTRY _System
#elif defined(__WIN32__) || defined(_WIN32)
/*!
 * @def PMCAPIENTRY
 * @brief Calling convention for PMTCP handler/callback typedefs (Win32).
 */
#define PMCAPIENTRY __stdcall
#endif

/*!
 * @brief Server-side window procedure signature.
 *
 * Unlike PM's PFNWP (HWND, ULONG, MPARAM, MPARAM), the server variant
 * passes the window object pointer directly, since server-side subclass
 * procedures need access to the Fs_Wnd state.
 */
typedef MRESULT (PMCAPIENTRY *PFNWNDPROC)(Fs_Wnd *pWnd, Fs_WndList *pOwner, 
                                          ULONG msg, MPARAM mp1, MPARAM mp2);

/*!
 * @brief Base server-side window class.
 *
 * Holds common window state (handles, geometry, visibility, style, title,
 * parent/owner/Z-order, ctlData/presParams) and the virtual WndProc
 * (default implementation acts as WinDefWindowProc). Standard PM control
 * classes (Fs_WndFrame, Fs_WndTitleBar, Fs_WndButton, ...) derive from
 * Fs_Wnd and override WndProc.
 */
class Fs_Wnd {
public:
    Fs_Wnd();
    virtual ~Fs_Wnd();

    /*!
     * @brief Initialise window identity.
     * @param [in] iHwnd  Server-assigned HWND (monotonic, non-zero).
     * @param [in] iHab   Owning HAB id (0 allowed for desktop).
     * @return TRUE on success, FALSE if iHwnd == 0.
     */
    BOOL Init(ULONG iHwnd, ULONG iHab);

    /*! @brief Release owned HDC and memory blobs. */
    virtual void Shutdown();

    /* ---- Accessors ---- */
    BOOL  IsUsed()  const { return m_bUsed; }
    ULONG GetHwnd() const { return m_iHwnd; }
    ULONG GetHab()  const { return m_iHab;  }
    HDC   GetDC()   const { return m_hdc;   }
    /*! @brief PS currently handed out by BeginPaint, NULLHANDLE outside paint. */
    HPS GetPaintPS() const { return m_hpsPaint; }

    void  SetDC(HDC hdc)  { m_hdc = hdc; }
    void  ClearDC()       { m_hdc = NULL; }

    /*! @brief Return the window DC, opening and setting it up on first use. */
    HDC EnsureDC();

    /*! @brief Re-apply DC origin and clip from the current rectangle. */
    void ResetDC();

    /*!
     * @brief Compute the window's bottom-left origin in desktop (device) pels.
     */
    void GetScreenOrigin(LONG *px, LONG *py) const;

    /*!
     * @brief Server-side equivalent of WinBeginPaint.
     *
     * Clips the presentation space to the intersection of the update
     * region, the window rectangle and the optional bounding rectangle,
     * empties the update region and returns the presentation space.
     * When hpsIn is NULLHANDLE a new PS associated with the window DC
     * is created and owned by the paint; otherwise the caller's PS is
     * reused and returned unchanged.
     *
     * @param [in] hpsIn       Caller presentation space, or NULLHANDLE.
     * @param [in] prclBounds  Bounding rectangle in window coordinates,
     *                         NULL means no bounding rectangle.
     * @return Presentation space handle, NULLHANDLE on error.
     */
    HPS BeginPaint(HPS hpsIn, const RECTL *prclBounds);

    /*!
     * @brief Server-side equivalent of WinEndPaint.
     *
     * Restores the associated DC visible region to the full window
     * rectangle. Destroys the presentation space only when BeginPaint
     * created it itself; a caller-supplied PS is left alive.
     *
     * @param [in] hps  Presentation space returned by BeginPaint.
     * @return TRUE on success, FALSE if hps does not match the paint.
     */
    BOOL EndPaint(HPS hps);

    /*!
     * @brief Union a rectangle into the window update region.
     *
     * @param [in] prcl  Rectangle in window coordinates; NULL means the
     *                   whole window.
     * @return TRUE if the update region was empty before this call, i.e.
     *         the caller must queue WM_PAINT.
     */
    BOOL AddUpdateRect(const RECTL *prcl);

    LONG  GetX() const { return m_x; }
    LONG  GetY() const { return m_y; }
    LONG  GetCx() const { return m_cx; }
    LONG  GetCy() const { return m_cy; }
    BOOL  IsVisible() const { return m_bVisible; }
    ULONG GetStyle()  const { return m_flStyle; }
    const char *GetTitle() const { return m_szTitle; }

    void SetRect(LONG x, LONG y, LONG cx, LONG cy)
    { m_x = x; m_y = y; m_cx = cx; m_cy = cy; }
    void SetPos(LONG x, LONG y) { m_x = x; m_y = y; }
    void SetSize(LONG cx, LONG cy) { m_cx = cx; m_cy = cy; }
    void SetVisible(BOOL v) { m_bVisible = v; }
    void SetStyle(ULONG s)  { m_flStyle = s; }
    void SetTitle(const char *t);
    void SetClassAtom(ATOM atom) { m_atomClass = atom; }

    /*! @brief Return the subclass procedure, or NULL if none is set. */
    PFNWNDPROC GetWndProc() const { return m_pfnwp; }

    /*!
     * @brief Replace this window's procedure (WinSubclassWindow).
     * @param [in] pfnwpNew  New procedure, or NULL to revert to the
     *                       class virtual WndProc.
     * @return Previous procedure (NULL if none was set).
     */
    PFNWNDPROC SetWndProc(PFNWNDPROC pfnwpNew);

    /* ---- Hierarchy / Z-order / class / id ---- */
    ULONG GetParent() const { return m_iParent; }
    ULONG GetOwner()  const { return m_iOwner;  }
    LONG  GetZOrder() const { return m_lZOrder; }
    ATOM  GetClassAtom() const { return m_atomClass; }
    ULONG GetId()     const { return m_ulId;   }

    void SetParent(ULONG p) { m_iParent = p; }
    void SetOwner(ULONG o)  { m_iOwner = o;  }
    void SetZOrder(LONG z)  { m_lZOrder = z; }
    void SetId(ULONG id)    { m_ulId = id;   }

    void SetCtlData(PBYTE p, ULONG cb)
    { if (m_pCtlData) DosFreeMem(m_pCtlData); m_pCtlData = p; m_cbCtlData = cb; }
    void SetPresParams(PBYTE p, ULONG cb)
    { if (m_pPresParams) DosFreeMem(m_pPresParams); m_pPresParams = p; m_cbPresParams = cb; }

    PBYTE GetCtlData()      const { return m_pCtlData;     }
    ULONG GetCbCtlData()    const { return m_cbCtlData;    }
    PBYTE GetPresParams()   const { return m_pPresParams;  }
    ULONG GetCbPresParams() const { return m_cbPresParams; }

    /*!
     * @brief Virtual window procedure (base acts as DefWindowProc).
     * @param [in] pOwner  Owning window registry.
     * @param [in] msg     Message identifier.
     * @param [in] mp1     First message parameter.
     * @param [in] mp2     Second message parameter.
     * @return Message result (MRESULT).
     */
    virtual MRESULT WndProc(Fs_WndList *pOwner, ULONG msg,
                            MPARAM mp1, MPARAM mp2);

protected:
    BOOL  m_bUsed;
    PFNWNDPROC m_pfnwp;    /*!< Subclass procedure, NULL if none. */
    ULONG m_iHwnd;
    ULONG m_iHab;
    HDC   m_hdc;

    RECTL m_rclUpdate;     /*!< Bounding box of the pending update region. */
    BOOL  m_bUpdateSet;    /*!< TRUE while an update area is pending.      */
    HPS   m_hpsPaint;      /*!< PS handed out by BeginPaint; NULLHANDLE
                                outside a paint.                           */
    BOOL  m_bPaintOwned;   /*!< TRUE when BeginPaint created m_hpsPaint.   */

    LONG  m_x, m_y, m_cx, m_cy;
    BOOL  m_bVisible;
    ULONG m_flStyle;
    char  m_szTitle[64];

    ULONG m_iParent;
    ULONG m_iOwner;
    LONG  m_lZOrder;
    ATOM  m_atomClass;
    ULONG m_ulId;

    PBYTE m_pCtlData;    ULONG m_cbCtlData;
    PBYTE m_pPresParams; ULONG m_cbPresParams;
};

/*!
 * @brief Registry of Fs_Wnd* instances, serialized by an OS/2 mutex.
 */
class Fs_WndList {
public:
    Fs_WndList();
    ~Fs_WndList();

    /*!
     * @brief Allocate a new window instance matching atomClass.
     * @param [in]  iHab       Owning HAB id.
     * @param [in]  atomClass  Window class atom (0 creates base Fs_Wnd).
     * @param [out] pNewHwnd   Receives the freshly assigned HWND.
     * @return Allocated Fs_Wnd* subclass instance, or NULL on failure.
     */
    Fs_Wnd *Create(ULONG iHab, ATOM atomClass, ULONG *pNewHwnd);

    /*! @brief Convenience overload creating a base Fs_Wnd (e.g. desktop). */
    Fs_Wnd *Create(ULONG iHab, ULONG *pNewHwnd)
    { return Create(iHab, 0, pNewHwnd); }

    /*! @brief Find a window by HWND. */
    Fs_Wnd *Find(ULONG iHwnd);

    /*! @brief Direct slot access by index [0..F_MAX_WINDOWS-1] (may be NULL). */
    Fs_Wnd *GetByIndex(int idx) const
    { return (idx >= 0 && idx < F_MAX_WINDOWS) ? m_apWnds[idx] : NULL; }

    /*! @brief Find a child window of parent by id. */
    Fs_Wnd *WindowFromID(ULONG hwndParent, ULONG id);

    /*! @brief Destroy one window slot and delete its object. */
    BOOL Destroy(ULONG iHwnd);

    /*! @brief Destroy all windows owned by a given HAB. */
    int DestroyByHab(ULONG iHab);

    /*! @brief Count windows owned by a given HAB. */
    int CountByHab(ULONG iHab);

    /*! @brief Count all active windows in the registry. */
    int CountActive();

    /*! @brief Place hwnd in the sibling Z-order. */
    void PlaceWindow(ULONG hwnd, ULONG hwndInsertBehind);

    /*! @brief Destroy hwnd and all descendants (children before parent). */
    void DestroyTree(ULONG hwnd);

    /*! @brief Route one message to its target window's virtual WndProc. */
    MRESULT DispatchMsg(HWND hwnd, ULONG msg, MPARAM mp1, MPARAM mp2);

    /*! @brief Post a message asynchronously to a window's owning HAB queue. */
    BOOL PostMsg(ULONG hwnd, ULONG msg, MPARAM mp1, MPARAM mp2);

   /*!
    * @brief Post WM_QUIT to the queue of the HAB that owns iHwnd.
    *
    * Unlike PostMsg, the queued QMSG carries hwnd = NULLHANDLE, as WM_QUIT
    * is a queue-level sentinel and is not addressed to a window.
    *
    * @param [in] iHwnd  Window whose owning HAB queue receives WM_QUIT.
    * @return TRUE if the message was queued, FALSE otherwise.
    * @retval TRUE   WM_QUIT queued.
    * @retval FALSE  Window not found, HAB is 0, or no queue.
    */
    BOOL PostQuit(ULONG iHwnd);

    /*!
     * @brief Invalidate a window rectangle and queue WM_PAINT if needed.
     *
     * Server-side equivalent of WinInvalidateRect: the rectangle is
     * unioned into the window update region; WM_PAINT is posted only
     * when the region transitions from empty to non-empty.
     *
     * @param [in] hwnd    Target window handle.
     * @param [in] prcl    Rectangle in window coordinates; NULL means the
     *                     whole window.
     * @param [in] bErase  Accepted for API compatibility; WM_ERASEBACKGROUND
     *                     is not generated yet.
     * @return TRUE if the window was found, FALSE otherwise.
     */
    BOOL InvalidateRect(ULONG hwnd, const RECTL *prcl, BOOL bErase);

    /*!
     * @brief Post WM_PAINT to all visible windows whose rectangles
     *        intersect the given region, in Z-order (bottom to top).
     *
     * Used after a window is destroyed or hidden to expose the
     * underlying content. The window identified by hwndExclude is
     * skipped (typically the window being destroyed/hidden).
     *
     * @param [in] x           Left edge of the invalidated region.
     * @param [in] y           Bottom edge of the invalidated region.
     * @param [in] cx          Width of the invalidated region.
     * @param [in] cy          Height of the invalidated region.
     * @param [in] hwndExclude Window to skip (0 to skip none).
     * @return Nothing.
     */
    void InvalidateRect(LONG x, LONG y, LONG cx, LONG cy, ULONG hwndExclude);

    /*!
     * @brief Change window visibility and trigger expose repaints.
     *
     * When hiding a visible window, posts WM_PAINT to all underlying
     * windows that were obscured by it. When showing a hidden window,
     * posts WM_PAINT to the window itself so it paints on top.
     *
     * @param [in] hwnd      Window handle.
     * @param [in] bVisible  TRUE to show, FALSE to hide.
     * @return TRUE if the window was found, FALSE otherwise.
     */
    BOOL SetWindowVisible(ULONG hwnd, BOOL bVisible);


    /*!
     * @brief Find the window whose BeginPaint handed out this PS.
     * @param [in] hps  Presentation space handle.
     * @return Window pointer, or NULL if no paint owns this PS.
     */
    Fs_Wnd *FindByPaintPS(HPS hps);

    /*!
     * @brief Test whether hwndChild is a strict descendant of hwndAncestor.
     * @param [in] hwndChild     Candidate child window handle.
     * @param [in] hwndAncestor  Candidate ancestor window handle.
     * @return TRUE if hwndAncestor appears in the parent chain of hwndChild.
     * @retval TRUE   hwndAncestor found in the parent chain.
     * @retval FALSE  Either handle is 0, hwndChild == hwndAncestor,
     *                the chain is broken, or ancestor not found.
     */
    BOOL IsDescendant(ULONG hwndChild, ULONG hwndAncestor);

    /*! @brief Re-apply DC origin and clip for hwnd and all its descendants. */
    void ResetTreeDC(ULONG hwnd);

    /*! @brief Invalidate hwnd and all visible descendants top-down (parent before children). */
    void InvalidateTree(ULONG hwnd);


private:
    void Lock();
    void Unlock();

    Fs_Wnd *m_apWnds[F_MAX_WINDOWS];
    ULONG   m_ulNextHwnd;
    HMTX    m_hmtx;
};

#endif /* FS_WND_HPP */
