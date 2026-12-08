/*!
   @file

   @ingroup pm

   @brief Presentation Manager 16-bit Graphics Programming Interface

   (c) osFree Project 2002-2008, <http://www.osFree.org>
   for licence see licence.txt in root directory, or project website

   @author Yuri Prokushev (yuri.prokushev@gmail.com)

*/

#ifndef GPI16DEV_INCLUDED
#define GPI16DEV_INCLUDED

/*!
 * @brief 16-bit forwarder for DevOpenDC.
 *
 * Creates a device context. The 16-bit prototype in this file is a
 * placeholder and does not match the real PM GPI signature (marked
 * "fix prototype !!!").
 *
 * @param [in] hab      Anchor-block handle.
 * @param [in] lType    Type of device context (e.g., OD_QUEUED, OD_DIRECT,
 *                      OD_INFO, OD_METAFILE, OD_MEMORY).
 * @param [in] pszToken Device-information token identifying the device
 *                      information held in the initialization file.
 * @param [in] lCount   Number of items present in the pData parameter.
 * @param [in] pData    Open-device-context data area (PDEVOPENDATA).
 * @param [in] hdcComp  Compatible-device-context handle (used when lType
 *                      is OD_MEMORY).
 * @return Device-context handle or error indicator.
 * @retval DEV_ERROR   Error occurred.
 * @retval !=0         Valid device-context handle (HDC).
 */
// fix prototype !!!
EXTERN USHORT APIENTRY16 DEVOPENDC(void)
{
#ifdef BIT32
	return unimplemented(__FUNCTION__);
#else
	return unimplemented(__FUNCTION__);
#endif
}

/*!
 * @brief 16-bit forwarder for DevCloseDC.
 *
 * Closes a device context. If the device context is a metafile device
 * context, the metafile handle is returned. The 16-bit prototype in
 * this file is a placeholder and does not match the real PM GPI
 * signature (marked "fix prototype !!!").
 *
 * @param [in] hdc  Device-context handle.
 * @return Error indicator or metafile handle.
 * @retval DEV_ERROR  Error occurred.
 * @retval DEV_OK     Device closed, but not a metafile device context.
 * @retval Other      Device closed, a metafile device context whose
 *                    metafile handle (HMF) is returned.
 */
// fix prototype !!!
EXTERN USHORT APIENTRY16 DEVCLOSEDC(void)
{
#ifdef BIT32
	return unimplemented(__FUNCTION__);
#else
	return unimplemented(__FUNCTION__);
#endif
}

/*!
 * @brief 16-bit forwarder for DevPostDeviceModes.
 *
 * Returns, and optionally sets, printer and job properties. The 16-bit
 * prototype in this file is a placeholder and does not match the real
 * PM GPI signature (marked "fix prototype !!!").
 *
 * @param [in]     hab           Anchor-block handle.
 * @param [in,out] pDriverData   Driver data area (PDRIVDATA). If NULL, the
 *                               required size of the data area is returned.
 * @param [in]     pszDriverName Name of the presentation device driver.
 * @param [in]     pszDeviceName Device-type name (e.g., model number).
 * @param [in]     pszName       Device name defined by the user on the
 *                               Control Panel.
 * @param [in]     flOptions     Dialog options (e.g., DPDM_POSTJOBPROP,
 *                               DPDM_CHANGEPROP, DPDM_QUERYJOBPROP).
 * @return Size/error indicator.
 * @retval DPDM_ERROR  Error occurred.
 * @retval DPDM_NONE   No settable options / no device modes.
 * @retval DEV_OK      Successful completion (when pDriverData != NULL).
 * @retval >0          Size in bytes required for pDriverData (when
 *                     pDriverData == NULL).
 */
// fix prototype !!!
EXTERN USHORT APIENTRY16 DEVPOSTDEVICEMODES(void)
{
#ifdef BIT32
	return unimplemented(__FUNCTION__);
#else
	return unimplemented(__FUNCTION__);
#endif
}

/*!
 * @brief 16-bit forwarder for DevEscape.
 *
 * Allows applications to access facilities of a device not otherwise
 * available through the API. Escape calls are, in general, sent to the
 * presentation device driver and must be understood by it.
 * The 16-bit prototype in this file is a placeholder and does not match
 * the real PM GPI signature (marked "fix prototype !!!").
 *
 * @param [in]     hdc       Device-context handle.
 * @param [in]     Code      Escape code.
 * @param [in]     InCount   Input data count. Number of bytes of data in
 *                           the InData buffer.
 * @param [in]     InData    The input data required for this escape.
 * @param [in,out] OutCount  Output data count. On input, the number of bytes
 *                           of data in the OutData buffer. On output, updated
 *                           to the number of bytes actually returned.
 * @param [out]    OutData   Output data buffer that receives the output from
 *                           this escape.
 * @return Implemented/error indicator.
 * @retval DEVESC_ERROR           Error occurred.
 * @retval DEVESC_NOTIMPLEMENTED  Escape not implemented for specified code.
 * @retval DEV_OK                 OK.
 */
// fix prototype !!!
EXTERN USHORT APIENTRY16 DEVESCAPE(void)
{
#ifdef BIT32
	return unimplemented(__FUNCTION__);
#else
	return unimplemented(__FUNCTION__);
#endif
}

/*!
 * @brief 16-bit forwarder for DevQueryHardcopyCaps.
 *
 * Queries the hardcopy capabilities of a device.
 * The 16-bit prototype in this file is a placeholder and does not match
 * the real PM GPI signature (marked "fix prototype !!!").
 *
 * @param [in]  hdc        Device-context handle.
 * @param [in]  StartForm  Start-forms code. Forms code number from which
 *                         the query is to start (the first forms code is 0).
 * @param [in]  Forms      Number of forms to query. If zero, the number of
 *                         forms codes defined is returned.
 * @param [out] HcInfo     Hardcopy capabilities information. A buffer
 *                         containing the results of the query (Forms
 *                         copies of the HCINFO structure).
 * @return Details of forms or error indicator.
 * @retval DQHC_ERROR  Error occurred.
 * @retval >0          If Forms equals 0, number of forms available.
 *                     If Forms does not equal 0, number of forms returned.
 */
// fix prototype !!!
EXTERN USHORT APIENTRY16 DEVQUERYHARDCOPYCAPS(void)
{
#ifdef BIT32
	return unimplemented(__FUNCTION__);
#else
	return unimplemented(__FUNCTION__);
#endif
}

/*!
 * @brief 16-bit forwarder for DevQueryCaps.
 *
 * Queries the device characteristics and capabilities.
 * The 16-bit prototype in this file is a placeholder and does not match
 * the real PM GPI signature (marked "fix prototype !!!").
 *
 * @param [in]  hdc    Device-context handle.
 * @param [in]  Start  First item of information. The number of the first item
 *                     to be returned in Array, counting from zero.
 * @param [in]  Count  Count of items of information to be returned in Array.
 *                     Must be greater than zero.
 * @param [out] Array  Device capabilities. Array of Count elements containing
 *                     the requested capability values.
 * @return Success indicator.
 * @retval TRUE   Successful completion.
 * @retval FALSE  Error occurred.
 */
// fix prototype !!!
EXTERN USHORT APIENTRY16 DEVQUERYCAPS(void)
{
#ifdef BIT32
	return unimplemented(__FUNCTION__);
#else
	return unimplemented(__FUNCTION__);
#endif
}

#if APILEVEL > 1

/*!
 * @brief 16-bit forwarder for DevQueryDeviceNames.
 *
 * Causes a presentation driver to return the names and descriptions of
 * the devices it supports, and their data types. The 16-bit prototype
 * in this file is a placeholder and does not match the real PM GPI
 * signature (marked "fix prototype !!!").
 *
 * @param [in]     hab          Anchor-block handle.
 * @param [in]     DriverName   Fully-qualified name of the file containing
 *                              the presentation driver.
 * @param [in,out] dn           Maximum number of device names and descriptions
 *                              that can be returned. If zero, the number of
 *                              supported names is returned and buffers are
 *                              not updated. Otherwise, updated to the number
 *                              actually returned.
 * @param [out]    DeviceName   Array of null-terminated strings identifying
 *                              particular devices (e.g., model number).
 * @param [out]    DeviceDesc   Array of null-terminated strings describing
 *                              particular devices (e.g., model name).
 * @param [in,out] dt           Maximum number of data types that can be
 *                              returned. If zero, the number of supported
 *                              types is returned. Otherwise, updated to the
 *                              number actually returned.
 * @param [out]    DataType     Array of null-terminated strings identifying
 *                              valid data types (e.g., PM_Q_STD, PM_Q_RAW).
 * @return Success indicator.
 * @retval TRUE   Successful completion.
 * @retval FALSE  Error occurred.
 */
// fix prototype !!!
EXTERN USHORT APIENTRY16 DEVQUERYDEVICENAMES(void)
{
#ifdef BIT32
	return unimplemented(__FUNCTION__);
#else
	return unimplemented(__FUNCTION__);
#endif
}

// fix prototype !!!
/*!
 * @brief 16-bit forwarder for DevPostEscape.
 *
 * Posts an escape command to a queued device context. Unlike DevEscape,
 * which executes synchronously, DevPostEscape places the escape data
 * into the spooler queue for asynchronous processing by the presentation
 * device driver. The 16-bit prototype in this file defines 9 parameters
 * corresponding to the driver/device identification and escape payload.
 *
 * @param [in] a  Driver name (PCSZ). Fully-qualified name of the
 *                presentation driver.
 * @param [in] b  Device name (PCSZ). Device-type name (e.g., model number).
 * @param [in] c  Printer name (PCSZ). Device name defined by the user.
 * @param [in] d  Data type (PCSZ). Data type (e.g., PM_Q_STD, PM_Q_RAW).
 * @param [in] e  Escape code (ULONG). The escape function to be performed.
 * @param [in] f  Input data count (ULONG). Number of bytes in pInData.
 * @param [in] g  Input data (PBYTE). Buffer containing the input data
 *                required for this escape.
 * @param [in] h  Output data count (ULONG). Size of the pOutData buffer.
 * @param [in] i  Output data (PBYTE). Buffer to receive output from the
 *                escape (if applicable).
 * @return Success indicator.
 * @retval TRUE   Successful completion (posted to queue).
 * @retval FALSE  Error occurred.
 */
EXTERN USHORT   APIENTRY16 DEVPOSTESCAPE(PCSZ a,PCSZ b,PCSZ c,PCSZ d,ULONG e,ULONG f,PBYTE g,ULONG h,PBYTE i)
{
#ifdef BIT32
	return unimplemented(__FUNCTION__);
#else
	return unimplemented(__FUNCTION__);
#endif
}

#endif

#endif
