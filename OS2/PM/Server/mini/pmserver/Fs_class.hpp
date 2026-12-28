/*!
 * @file Fs_class.hpp
 * @brief Server-side window class registry.
 *
 * Stores metadata for registered window classes (both built-in like
 * WC_FRAME and user-defined via WinRegisterClass). Each class has a
 * name, optional atom, window procedure address (client-side), style
 * flags, and extra data size.
 */
#ifndef FS_CLASS_HPP
#define FS_CLASS_HPP

/*!
 * @brief One registered window class.
 */
struct Fs_ClassInfo {
    BOOL   bUsed;          /*!< TRUE if this slot is occupied. */
    ULONG  atom;           /*!< Atom from system atom table, or 0. */
    char   szName[32];     /*!< Class name (for lookup before atom). */
    ULONG  pfnWndProc;     /*!< Client-side window procedure address. */
    ULONG  flStyle;        /*!< Class style flags (CS_*). */
    ULONG  cbWindowData;   /*!< Extra window data bytes. */
};

/*!
 * @brief Registry of window classes.
 */
class Fs_ClassList {
public:
    Fs_ClassList();
    ~Fs_ClassList();

    /*!
     * @brief Register a new window class.
     * @param [in] pszClass      Class name (NUL-terminated).
     * @param [in] atom          Atom from system atom table (0 if not registered).
     * @param [in] pfnWndProc    Client-side window procedure.
     * @param [in] flStyle       Class style flags.
     * @param [in] cbWindowData  Extra window data bytes.
     * @return TRUE on success, FALSE if name already exists or table full.
     */
    BOOL Register(const char *pszClass, ULONG atom,
                  ULONG pfnWndProc, ULONG flStyle, ULONG cbWindowData);

    /*!
     * @brief Find a class by name.
     * @param [in] pszClass  Class name.
     * @return Class info pointer, or NULL if not found.
     */
    Fs_ClassInfo *FindByName(const char *pszClass);

    /*!
     * @brief Find a class by atom.
     * @param [in] atom  Atom value.
     * @return Class info pointer, or NULL if not found or atom is 0.
     */
    Fs_ClassInfo *FindByAtom(ULONG atom);

    /*!
     * @brief Query class info (for WinQueryClassInfo).
     * @param [in]  pszClass     Class name.
     * @param [out] pflStyle     Receives class style.
     * @param [out] ppfnWndProc  Receives window procedure.
     * @param [out] pcbWindowData Receives extra data size.
     * @return TRUE if found, FALSE otherwise.
     */
    BOOL QueryInfo(const char *pszClass, ULONG *pflStyle,
                   ULONG *ppfnWndProc, ULONG *pcbWindowData);

private:
    enum { F_MAX_CLASSES = 64 };
    Fs_ClassInfo m_aClasses[F_MAX_CLASSES];
    HMTX         m_hmtx;

    void Lock();
    void Unlock();
};

#endif /* FS_CLASS_HPP */
