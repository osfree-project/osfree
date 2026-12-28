/*!
 * @file Fs_class.hpp
 * @brief Server-side window class registry.
 *
 * Stores metadata for registered window classes (both built-in public
 * classes identified by integer atoms LOUSHORT(WC_*) and user-defined
 * classes identified by string atoms in the system atom table).
 */
#ifndef FS_CLASS_HPP
#define FS_CLASS_HPP

/*!
 * @brief One registered window class.
 */
struct Fs_ClassInfo {
    BOOL   bUsed;          /*!< TRUE if this slot is occupied. */
    ATOM   atom;           /*!< Integer atom (WC_*) or string atom (0xC000..0xFFFF). */
    ULONG  idClient;       /*!< Owning client process id, or 0 for public classes. */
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
     * @param [in] idClient      Owning process id (0 for built-in/public classes).
     * @param [in] atom          Integer or string atom from system atom table.
     * @param [in] pfnWndProc    Client-side window procedure.
     * @param [in] flStyle       Class style flags (CS_*).
     * @param [in] cbWindowData  Extra window data bytes.
     * @param [out] pbUpdated    Optional; set to TRUE if an existing private
     *                           class was replaced in place.
     * @return TRUE on success, FALSE on conflict with public class or full table.
     */
    BOOL Register(ULONG idClient, ATOM atom,
                  ULONG pfnWndProc, ULONG flStyle, ULONG cbWindowData,
                  BOOL *pbUpdated = NULL);

    /*!
     * @brief Find a class visible to idClient (private for idClient first, then public).
     * @param [in] idClient  Calling client process id (0 = public only).
     * @param [in] atom      Atom value.
     * @return Class info pointer, or NULL if not found or atom is 0.
     */
    Fs_ClassInfo *Find(ULONG idClient, ATOM atom);

    /*!
     * @brief Remove all private classes registered by idClient and release their atoms.
     * @param [in] idClient  Terminating client process id.
     * @param [in,out] pSysAtoms  System atom table (for decrementing string atom usage).
     */
    void DestroyByClient(ULONG idClient, F_ATOMTABLE *pSysAtoms);

private:
    enum { F_MAX_CLASSES = 64 };
    Fs_ClassInfo m_aClasses[F_MAX_CLASSES];
    HMTX         m_hmtx;

    void Lock();
    void Unlock();
};

#endif /* FS_CLASS_HPP */
