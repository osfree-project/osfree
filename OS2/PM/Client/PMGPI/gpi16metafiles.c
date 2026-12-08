/*!
   @file

   @ingroup pm

   @brief Presentation Manager 16-bit Graphics Programming Interface

   (c) osFree Project 2002-2008, <http://www.osFree.org>
   for licence see licence.txt in root directory, or project website

   @author Yuri Prokushev (yuri.prokushev@gmail.com)

*/

#ifndef GPI16METAFILES_INCLUDED
#define GPI16METAFILES_INCLUDED

/*!
 * @brief 16-bit forwarder for GpiCopyMetaFile.
 *
 * Creates a new metafile, and copies the contents of an existing loaded
 * metafile into it.
 *
 * @param [in] a  Source metafile handle (HMF).
 * @return New metafile handle or error indicator.
 * @retval !0        New metafile handle.
 * @retval GPI_ERROR Error occurred.
 */
EXTERN HMF APIENTRY16 GPICOPYMETAFILE(HMF hmf)
{
#ifdef BIT32
	return GpiCopyMetaFile(hmf);
#else
	return unimplemented(__FUNCTION__);
#endif
}

/*!
 * @brief 16-bit forwarder for GpiCopyMetaFile.
 *
 * Creates a new metafile, and copies the contents of an existing loaded
 * metafile into it.
 *
 * @param [in] a  Source metafile handle (HMF).
 * @return New metafile handle or error indicator.
 * @retval !0        New metafile handle.
 * @retval GPI_ERROR Error occurred.
 */
EXTERN BOOL APIENTRY16 GPIDELETEMETAFILE(HMF hmf)
{
#ifdef BIT32
	return GpiDeleteMetaFile(hmf);
#else
	return unimplemented(__FUNCTION__);
#endif
}

/*!
 * @brief 16-bit forwarder for GpiLoadMetaFile.
 *
 * Loads data from a file into a metafile.
 *
 * @param [in] a  Anchor-block handle (HAB).
 * @param [in] b  Filename (PSZ). The name of the file that is to be loaded
 *                into a metafile.
 * @return Metafile handle or error indicator.
 * @retval !0        Metafile handle.
 * @retval GPI_ERROR Error occurred.
 */
EXTERN HMF APIENTRY16 GPILOADMETAFILE(HAB a, PSZ b)
{
#ifdef BIT32
	return GpiLoadMetaFile(a, b);
#else
	return unimplemented(__FUNCTION__);
#endif
}

/*!
 * @brief 16-bit forwarder for GpiPlayMetaFile.
 *
 * Causes a metafile to be "played" into a presentation space.
 *
 * @param [in]  a  Presentation-space handle (HPS).
 * @param [in]  b  Metafile handle (HMF). Handle of the metafile containing the data.
 * @param [in]  c  Count of elements in Optarray (LONG).
 * @param [in]  d  Array of options for playing (PLONG). The values of the elements
 *                 in this array determine what action is to be taken when the
 *                 metafile is played into the specified presentation space.
 * @param [out] e  Reserved (PLONG). The value 0 is always returned.
 * @param [in]  f  Count of bytes in Desc (LONG).
 * @param [out] g  Descriptive record (PSZ). A buffer that, on return, contains the
 *                 descriptive record, of up to 253 bytes, that is saved when the
 *                 metafile is created.
 * @return Correlation/error indicator.
 * @retval GPI_OK    Successful.
 * @retval GPI_HITS  Correlate hit(s).
 * @retval GPI_ERROR Error.
 */
EXTERN LONG APIENTRY16 GPIPLAYMETAFILE(HPS a, HMF b, LONG c, PLONG d, PLONG e, LONG f, PSZ g)
{
#ifdef BIT32
	return GpiPlayMetaFile(a, b, c, d, e, f, g);
#else
	return unimplemented(__FUNCTION__);
#endif
}

/*!
 * @brief 16-bit forwarder for GpiQueryMetaFileBits.
 *
 * Transfers a metafile to application storage.
 *
 * @param [in]  a  Memory-metafile handle (HMF).
 * @param [in]  b  Byte offset (LONG). Offset into the metafile data from which
 *                 the transfer must start.
 * @param [in]  c  Length in bytes of the metafile data to copy (LONG).
 * @param [out] d  Metafile data (PBYTE). Address in application storage into
 *                 which the metafile data is copied.
 * @return Success indicator.
 * @retval TRUE   Successful completion.
 * @retval FALSE  Error occurred.
 */
EXTERN BOOL APIENTRY16 GPIQUERYMETAFILEBITS(HMF a, LONG b, LONG c, PBYTE d)
{
#ifdef BIT32
	return GpiQueryMetaFileBits(a, b, c, d);
#else
	return unimplemented(__FUNCTION__);
#endif
}

/*!
 * @brief 16-bit forwarder for GpiQueryMetaFileLength.
 *
 * Returns the total length of a memory metafile, in bytes.
 *
 * @param [in] a  Memory-metafile handle (HMF).
 * @return Total length of the metafile or error indicator.
 * @retval >0            Total length of the metafile.
 * @retval GPI_ALTERROR  Error occurred.
 */
EXTERN LONG APIENTRY16 GPIQUERYMETAFILELENGTH(HMF hmf)
{
#ifdef BIT32
	return GpiQueryMetaFileLength(hmf);
#else
	return unimplemented(__FUNCTION__);
#endif
}

/*!
 * @brief 16-bit forwarder for GpiSaveMetaFile.
 *
 * Saves a metafile to a file.
 *
 * @param [in] a  Metafile handle (HMF).
 * @param [in] b  Filename (PSZ). The name of the file to which the metafile
 *                is to be saved.
 * @return Success indicator.
 * @retval TRUE   Successful completion.
 * @retval FALSE  Error occurred.
 */
EXTERN BOOL APIENTRY16 GPISAVEMETAFILE(HMF hmf, PSZ b)
{
#ifdef BIT32
	return GpiSaveMetaFile(hmf, b);
#else
	return unimplemented(__FUNCTION__);
#endif
}

/*!
 * @brief 16-bit forwarder for GpiSetMetaFileBits.
 *
 * Transfers data from application storage to a memory metafile.
 *
 * @param [in] a  Memory-metafile handle (HMF).
 * @param [in] b  Byte offset (LONG). Offset into the metafile data at which
 *                the transfer must start.
 * @param [in] c  Length in bytes of the metafile data to copy (LONG).
 * @param [in] d  Metafile data (PBYTE). Address in application storage from
 *                which the metafile data is copied.
 * @return Success indicator.
 * @retval TRUE   Successful completion.
 * @retval FALSE  Error occurred.
 */
EXTERN BOOL APIENTRY16 GPISETMETAFILEBITS(HMF a, LONG b, LONG c, PBYTE d)
{
#ifdef BIT32
	return GpiSetMetaFileBits(a, b, c, d);
#else
	return unimplemented(__FUNCTION__);
#endif
}

/*!
 * @brief 16-bit PM GPI forwarder for GpiOpenMetaFile (PMGPI ordinal 242).
 *
 * This function is undocumented in the IBM PM GPI Reference. Based on
 * naming convention, it opens a metafile for recording GOCA orders on
 * a given HDC, and is the counterpart of GpiCloseMetaFile. The 16-bit
 * prototype in this file is a placeholder and does not match the real
 * PM GPI signature (marked "fix prototype !!!").
 *
 * @note Undocumented by IBM. Prototype is incomplete in this codebase.
 * @return Unimplemented-stub error code in both BIT32 and 16-bit paths.
 * @retval (unspecified)  The function currently returns unimplemented(FUNCTION)
 *                        regardless of build target.
 */
EXTERN USHORT APIENTRY16 GPIOPENMETAFILE(void)
{
#ifdef BIT32
	return unimplemented(__FUNCTION__);
#else
	return unimplemented(__FUNCTION__);
#endif
}

/*!
 * @brief 16-bit PM GPI forwarder for GpiCloseMetaFile (PMGPI ordinal 243).
 *
 * This function is undocumented in the IBM PM GPI Reference. According
 * to EDM2, the documented (but unverified) signature is
 * `HMF GpiCloseMetafile(HDC hdc)` — it closes a metafile previously
 * opened by GpiOpenMetaFile and returns the HMF handle. The 16-bit
 * prototype in this file is a placeholder and does not match the real
 * PM GPI signature (marked "fix prototype !!!").
 *
 * @note Undocumented by IBM. Prototype is incomplete in this codebase.
 * @return Unimplemented-stub error code in both BIT32 and 16-bit paths.
 * @retval (unspecified)  The function currently returns unimplemented(FUNCTION)
 *                        regardless of build target.
 */
EXTERN USHORT APIENTRY16 GPICLOSEMETAFILE(void)
{
#ifdef BIT32
	return unimplemented(__FUNCTION__);
#else
	return unimplemented(__FUNCTION__);
#endif
}

#if APILEVEL > 1
/*!
 * @brief 16-bit forwarder for GpiSuspendPlay.
 *
 * Suspends the playing of a metafile into the specified presentation
 * space. This allows an application to perform other drawing operations
 * or modify the presentation space state before resuming the metafile
 * playback.
 *
 * @param [in] hps  Presentation-space handle (HPS).
 * @return Success indicator.
 * @retval TRUE   Successful completion.
 * @retval FALSE  Error occurred.
 */
EXTERN BOOL APIENTRY16 GPISUSPENDPLAY(HPS hps)
{
#ifdef BIT32
	return GpiSuspendPlay(hps);
#else
	return unimplemented(__FUNCTION__);
#endif
}

/*!
 * @brief 16-bit forwarder for GpiResumePlay.
 *
 * Resumes the playing of a metafile that was previously suspended by
 * a call to GpiSuspendPlay.
 *
 * @param [in] hps  Presentation-space handle (HPS).
 * @return Success indicator.
 * @retval TRUE   Successful completion.
 * @retval FALSE  Error occurred.
 */
EXTERN BOOL APIENTRY16 GPIRESUMEPLAY(HPS hps)
{
#ifdef BIT32
	return GpiResumePlay(hps);
#else
	return unimplemented(__FUNCTION__);
#endif
}
#endif

#endif

