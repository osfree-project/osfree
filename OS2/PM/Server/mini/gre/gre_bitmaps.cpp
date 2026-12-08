




/*!
 * @brief Dispatch for GreDeviceSetCursor — set the cursor bitmap.
 *
 * @param [in] hdc          Device context handle.
 * @param [in] pptlHotSpot  Pointer to a POINTL structure giving the hot
 *                          spot coordinates within the cursor bitmap:
 *                          - x: X-position of the hotspot within the cursor
 *                            bitmap
 *                          - y: Y-position of the hotspot within the cursor
 *                            bitmap
 * @param [in] hbm          Bitmap handle used for the cursor image. If hbm
 *                          is NULL, the cursor has no shape and its image
 *                          is removed from the display screen.
 * @param [in] pInstance    Pointer to instance data.
 * @param [in] lFunction    High-order WORD=flags; low-order
 *                          WORD=NGreDeviceSetCursor.
 *
 * @return BOOLEAN success indicator.
 * @retval TRUE   Successful.
 * @retval FALSE  Error.
 *
 * @par EDM2 Reference
 * GreDeviceSetCursor (https://www.edm2.com/index.php/GreDeviceSetCursor):
 * "GreDeviceSetCursor sets the cursor bit map that defines the cursor
 * shape."
 * "GreDeviceSetCursor is subject to all clipping."
 * "The handling routine takes the previous cursor bit map and replaces it
 * with the one indicated by hbm."
 *
 * @par Support
 * | Simulated | Hooked  | Chained |
 * |-----------|---------|---------|
 * | Yes(oth)  |Must(dsp)|  Can    |
 *
 * @par Possible Errors
 * When an error is detected, the handling routine must call WinSetErrorInfo
 * to post the condition. Error codes for conditions that the handling
 * routine is expected to check include:
 * - PMERR_DEV_FUNC_NOT_INSTALLED
 * - PMERR_INV_COORDINATE
 * - PMERR_INV_CURSOR_BITMAP
 * - PMERR_INV_HDC
 *
 * Refer to the "Error Explanations" section in the Presentation Manager
 * Programming Reference for further explanation.
 *
 */
GRE_DRV_5 (GreDeviceSetCursor)
