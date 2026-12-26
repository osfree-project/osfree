.386
.model flat, c

EXTRN WinInitialize:NEAR
EXTRN WinTerminate:NEAR
EXTRN WinCreateMsgQueue:NEAR
EXTRN WinDestroyMsgQueue:NEAR
EXTRN WinDestroyWindow:NEAR
EXTRN WinCreateStdWindow:NEAR
EXTRN WinDefWindowProc:NEAR
EXTRN WinDispatchMsg:NEAR
EXTRN WinGetMsg:NEAR
EXTRN WinSendMsg:NEAR
EXTRN WinRegisterClass:NEAR
EXTRN WinAddAtom:NEAR
EXTRN WinAlarm:NEAR
EXTRN WinBeginEnumWindows:NEAR
EXTRN WinBeginPaint:NEAR
EXTRN WinCalcFrameRect:NEAR
EXTRN WinCancelShutdown:NEAR
EXTRN WinCloseClipbrd:NEAR
EXTRN WinCompareStrings:NEAR
EXTRN WinCopyAccelTable:NEAR
EXTRN WinCopyRect:NEAR
EXTRN WinCpTranslateChar:NEAR
EXTRN WinCpTranslateString:NEAR
EXTRN WinCreateAccelTable:NEAR
EXTRN WinCreateAtomTable:NEAR
EXTRN WinCreateCursor:NEAR
EXTRN WinCreatePointer:NEAR
EXTRN WinDdeInitiate:NEAR
EXTRN WinDdePostMsg:NEAR
EXTRN WinDdeRespond:NEAR
EXTRN WinDeleteAtom:NEAR
EXTRN WinDeleteLibrary:NEAR
EXTRN WinDestroyAccelTable:NEAR
EXTRN WinDestroyAtomTable:NEAR
EXTRN WinDestroyCursor:NEAR
EXTRN WinDestroyPointer:NEAR
EXTRN WinDismissDlg:NEAR
EXTRN WinDrawBitmap:NEAR
EXTRN WinDrawBorder:NEAR
EXTRN WinDrawPointer:NEAR
EXTRN WinEmptyClipbrd:NEAR
EXTRN WinEnablePhysInput:NEAR
EXTRN WinEnableWindow:NEAR
EXTRN WinEnableWindowUpdate:NEAR
EXTRN WinEndEnumWindows:NEAR
EXTRN WinEndPaint:NEAR
EXTRN WinEnumClipbrdFmts:NEAR
EXTRN WinEnumDlgItem:NEAR
EXTRN WinEqualRect:NEAR
EXTRN WinExcludeUpdateRegion:NEAR
EXTRN WinFillRect:NEAR
EXTRN WinFindAtom:NEAR
EXTRN WinFlashWindow:NEAR
EXTRN WinFocusChange:NEAR
EXTRN WinFreeErrorInfo:NEAR
EXTRN WinGetClipPS:NEAR
EXTRN WinGetCurrentTime:NEAR
EXTRN WinGetErrorInfo:NEAR
EXTRN WinGetKeyState:NEAR
EXTRN WinGetLastError:NEAR
EXTRN WinGetMaxPosition:NEAR
EXTRN WinGetMinPosition:NEAR
EXTRN WinGetNextWindow:NEAR
EXTRN WinGetPS:NEAR
EXTRN WinGetPhysKeyState:NEAR
EXTRN WinGetScreenPS:NEAR
EXTRN WinGetSysBitmap:NEAR
EXTRN WinInSendMsg:NEAR
EXTRN WinInflateRect:NEAR
EXTRN WinIntersectRect:NEAR
EXTRN WinInvalidateRect:NEAR
EXTRN WinInvalidateRegion:NEAR
EXTRN WinInvertRect:NEAR
EXTRN WinIsChild:NEAR
EXTRN WinIsPhysInputEnabled:NEAR
EXTRN WinIsRectEmpty:NEAR
EXTRN WinIsThreadActive:NEAR
EXTRN WinIsWindow:NEAR
EXTRN WinIsWindowEnabled:NEAR
EXTRN WinIsWindowShowing:NEAR
EXTRN WinIsWindowVisible:NEAR
EXTRN WinLoadAccelTable:NEAR
EXTRN WinLoadLibrary:NEAR
EXTRN WinLoadMenu:NEAR
EXTRN WinLoadMessage:NEAR
EXTRN WinLoadPointer:NEAR
EXTRN WinLoadString:NEAR
EXTRN WinLockVisRegions:NEAR
EXTRN WinLockWindowUpdate:NEAR
EXTRN WinMakePoints:NEAR
EXTRN WinMakeRect:NEAR
EXTRN WinMapDlgPoints:NEAR
EXTRN WinMapWindowPoints:NEAR
EXTRN WinMessageBox:NEAR
EXTRN WinMsgSemWait:NEAR
EXTRN WinNextChar:NEAR
EXTRN WinOffsetRect:NEAR
EXTRN WinOpenClipbrd:NEAR
EXTRN WinOpenWindowDC:NEAR
EXTRN WinPrevChar:NEAR
EXTRN WinProcessDlg:NEAR
EXTRN WinPtInRect:NEAR
EXTRN WinQueryAccelTable:NEAR
EXTRN WinQueryActiveWindow:NEAR
EXTRN WinQueryAnchorBlock:NEAR
EXTRN WinQueryAtomLength:NEAR
EXTRN WinQueryAtomName:NEAR
EXTRN WinQueryAtomUsage:NEAR
EXTRN WinQueryCapture:NEAR
EXTRN WinQueryClassName:NEAR
EXTRN WinQueryClipbrdData:NEAR
EXTRN WinQueryClipbrdFmtInfo:NEAR
EXTRN WinQueryClipbrdOwner:NEAR
EXTRN WinQueryClipbrdViewer:NEAR
EXTRN WinQueryCp:NEAR
EXTRN WinQueryCpList:NEAR
EXTRN WinQueryCursorInfo:NEAR
EXTRN WinQueryDesktopWindow:NEAR
EXTRN WinQueryDlgItemShort:NEAR
EXTRN WinQueryDlgItemText:NEAR
EXTRN WinQueryDlgItemTextLength:NEAR
EXTRN WinQueryFocus:NEAR
EXTRN WinQueryMsgPos:NEAR
EXTRN WinQueryMsgTime:NEAR
EXTRN WinQueryObjectWindow:NEAR
EXTRN WinQueryPointer:NEAR
EXTRN WinQueryPointerInfo:NEAR
EXTRN WinQueryPointerPos:NEAR
EXTRN WinQueryQueueInfo:NEAR
EXTRN WinQueryQueueStatus:NEAR
EXTRN WinQuerySysColor:NEAR
EXTRN WinQuerySysModalWindow:NEAR
EXTRN WinQuerySysPointer:NEAR
EXTRN WinQuerySysValue:NEAR
EXTRN WinQuerySystemAtomTable:NEAR
EXTRN WinQueryUpdateRect:NEAR
EXTRN WinQueryUpdateRegion:NEAR
EXTRN WinQueryVersion:NEAR
EXTRN WinQueryWindow:NEAR
EXTRN WinQueryWindowDC:NEAR
EXTRN WinQueryWindowPos:NEAR
EXTRN WinQueryWindowProcess:NEAR
EXTRN WinQueryWindowPtr:NEAR
EXTRN WinQueryWindowRect:NEAR
EXTRN WinQueryWindowText:NEAR
EXTRN WinQueryWindowTextLength:NEAR
EXTRN WinQueryWindowULong:NEAR
EXTRN WinQueryWindowUShort:NEAR
EXTRN WinRegisterUserDatatype:NEAR
EXTRN WinRegisterUserMsg:NEAR
EXTRN WinReleasePS:NEAR
EXTRN WinScrollWindow:NEAR
EXTRN WinSetAccelTable:NEAR
EXTRN WinSetActiveWindow:NEAR
EXTRN WinSetCapture:NEAR
EXTRN WinSetClassMsgInterest:NEAR
EXTRN WinSetClipbrdData:NEAR
EXTRN WinSetClipbrdOwner:NEAR
EXTRN WinSetClipbrdViewer:NEAR
EXTRN WinSetCp:NEAR
EXTRN WinSetDlgItemShort:NEAR
EXTRN WinSetDlgItemText:NEAR
EXTRN WinSetFocus:NEAR
EXTRN WinSetMsgInterest:NEAR
EXTRN WinSetMsgMode:NEAR
EXTRN WinSetMultWindowPos:NEAR
EXTRN WinSetOwner:NEAR
EXTRN WinSetParent:NEAR
EXTRN WinSetPointer:NEAR
EXTRN WinSetPointerPos:NEAR
EXTRN WinSetRect:NEAR
EXTRN WinSetRectEmpty:NEAR
EXTRN WinSetSynchroMode:NEAR
EXTRN WinSetSysColors:NEAR
EXTRN WinSetSysModalWindow:NEAR
EXTRN WinSetSysValue:NEAR
EXTRN WinSetWindowBits:NEAR
EXTRN WinSetWindowPos:NEAR
EXTRN WinSetWindowPtr:NEAR
EXTRN WinSetWindowText:NEAR
EXTRN WinSetWindowULong:NEAR
EXTRN WinSetWindowUShort:NEAR
EXTRN WinShowCursor:NEAR
EXTRN WinShowPointer:NEAR
EXTRN WinShowTrackRect:NEAR
EXTRN WinShowWindow:NEAR
EXTRN WinStartTimer:NEAR
EXTRN WinStopTimer:NEAR
EXTRN WinSubstituteStrings:NEAR
EXTRN WinSubtractRect:NEAR
EXTRN WinTrackRect:NEAR
EXTRN WinUnionRect:NEAR
EXTRN WinUpdateWindow:NEAR
EXTRN WinUpper:NEAR
EXTRN WinUpperChar:NEAR
EXTRN WinValidateRect:NEAR
EXTRN WinValidateRegion:NEAR
EXTRN WinWaitMsg:NEAR
EXTRN WinWindowFromDC:NEAR
EXTRN WinWindowFromID:NEAR
EXTRN WinWindowFromPoint:NEAR
EXTRN WinBroadcastMsg:NEAR
EXTRN WinPostQueueMsg:NEAR
EXTRN WinSendDlgItemMsg:NEAR
EXTRN WinTranslateAccel:NEAR
EXTRN WinCallMsgFilter:NEAR
EXTRN WinCreateFrameControls:NEAR
EXTRN WinCreateMenu:NEAR
EXTRN WinCreateWindow:NEAR
EXTRN WinDefDlgProc:NEAR
EXTRN WinDrawText:NEAR
EXTRN WinGetDlgMsg:NEAR
EXTRN WinMsgMuxSemWait:NEAR
EXTRN WinMultWindowFromIDs:NEAR
EXTRN WinPeekMsg:NEAR
EXTRN WinPostMsg:NEAR
EXTRN WinSetKeyboardStateTable:NEAR
EXTRN WinCreateDlg:NEAR
EXTRN WinDlgBox:NEAR
EXTRN WinLoadDlg:NEAR
EXTRN WinQueryClassInfo:NEAR
EXTRN WinReleaseHook:NEAR
EXTRN WinSetHook:NEAR
EXTRN WinSubclassWindow:NEAR
EXTRN WinSetClassThunkProc:NEAR
EXTRN WinQueryClassThunkProc:NEAR
EXTRN WinSetWindowThunkProc:NEAR
EXTRN WinQueryWindowThunkProc:NEAR
EXTRN WinQueryWindowModel:NEAR
EXTRN WinSetDesktopBkgnd:NEAR
EXTRN WinQueryDesktopBkgnd:NEAR
EXTRN WinPopupMenu:NEAR
EXTRN WinSetPresParam:NEAR
EXTRN WinQueryPresParam:NEAR
EXTRN WinRemovePresParam:NEAR
EXTRN WinRealizePalette:NEAR
EXTRN WinCreatePointerIndirect:NEAR
EXTRN WinSaveWindowPos:NEAR
EXTRN WINCREATEFARHEAP:NEAR
EXTRN WINDESTROYFARHEAP:NEAR
EXTRN WINALLOCFARMEM:NEAR
EXTRN WINFREEFARMEM:NEAR
EXTRN WINREALLOCFARMEM:NEAR
EXTRN WinGetErasePS:NEAR
EXTRN WinReleaseErasePS:NEAR
EXTRN DEBUG32INPUT:NEAR
EXTRN DEBUG32OUTPUT:NEAR
EXTRN DEBUG32CURPOS:NEAR
EXTRN DEBUG32CLS:NEAR
EXTRN Win32DebugBreak:NEAR
EXTRN WinSystemShutdown:NEAR
EXTRN WinBuildPtrHandle:NEAR
EXTRN WinExplodeWindow:NEAR
EXTRN WinSetAccelTableValue:NEAR
EXTRN WinQueryAccelTableValue:NEAR
EXTRN WinStretchPointer:NEAR
EXTRN AAB32GETREG:NEAR
EXTRN AAB32SETREG:NEAR
EXTRN WinSetPointerOwner:NEAR
EXTRN WinGetFrameTreePPSize:NEAR
EXTRN WinGetFrameTreePPs:NEAR
EXTRN WinSetFrameTreePPs:NEAR
EXTRN WinQueryProcessCP:NEAR
EXTRN WinVisRegionNotify:NEAR
EXTRN WinSetErrorInfo:NEAR
EXTRN WinWaitEventSem:NEAR
EXTRN WinRequestMutexSem:NEAR
EXTRN WinWaitMuxWaitSem:NEAR
EXTRN WinSetSysClipbrdViewer:NEAR
EXTRN WinSemQuery:NEAR
EXTRN WinSemEnter:NEAR
EXTRN WinSemLeave:NEAR
EXTRN WinLoadProcedure:NEAR
EXTRN WinDeleteProcedure:NEAR
EXTRN WinMoveCursor:NEAR
EXTRN WinQuerySendMsg:NEAR
EXTRN WinReplyMsg:NEAR
EXTRN WinWakeThread:NEAR
EXTRN WinQueueFromID:NEAR
EXTRN WinThreadAssocQueue:NEAR
EXTRN WinLockInput:NEAR
EXTRN WinSetSysFont:NEAR
EXTRN WinLockPointerUpdate:NEAR
EXTRN WinCheckInput:NEAR
EXTRN Far32LockupHook:NEAR
EXTRN WinQueryVisibleRegion:NEAR
EXTRN WinSetVisibleRegionNotify:NEAR
EXTRN WinSetSysPointerData:NEAR
EXTRN WinQuerySysPointerData:NEAR
EXTRN WinSeamlessBox:NEAR
EXTRN WinJiggleMouse:NEAR
EXTRN WinTrackSeamless:NEAR
EXTRN WinRegisterSeamlessProc:NEAR
EXTRN WinSetCharXlateTbl:NEAR
EXTRN WinMspInit:NEAR
EXTRN WinMspAlloc:NEAR
EXTRN WinMspFree:NEAR
EXTRN ThkDos16SetFgnd:NEAR
EXTRN InputGetDeviceInfo:NEAR
EXTRN WinRegisterPen:NEAR
EXTRN WinMessageBox2:NEAR
EXTRN fPenAvail:NEAR
EXTRN WinDrawTabbedText:NEAR
EXTRN PMREQUESTMUTEXSEM:NEAR
EXTRN PMRELEASEMUTEXSEM:NEAR
EXTRN WinQueryPointerClipRect:NEAR
EXTRN WinSetPointerClipRect:NEAR
EXTRN WinWaitMsgTimeout:NEAR
EXTRN WinIsWindowOfClass:NEAR
EXTRN WinSetAtomTableOwner:NEAR
EXTRN WinXxCreateHeap:NEAR
EXTRN WinXxDestroyHeap:NEAR
EXTRN WinXxAllocMem:NEAR
EXTRN WinXxFreeMem:NEAR
EXTRN WinXxAllocFill:NEAR
EXTRN WinXxReallocMem:NEAR
EXTRN WinXxQueryMemSize:NEAR
EXTRN WinSetClipRegion:NEAR
EXTRN WinQueryClipRegion:NEAR
EXTRN Win32AddClipbrdViewer:NEAR
EXTRN Win32RemoveClipbrdViewer:NEAR
EXTRN Win32QueryClipbrdViewerChain:NEAR
EXTRN Win32IncrementAtomUsage:NEAR
EXTRN DaxQueryOpenClipbrdWindow:NEAR
EXTRN WinSetDaxData:NEAR
EXTRN WinQueryDaxData:NEAR
EXTRN Win32SetKbdLayout:NEAR
EXTRN Win32GetAFCValue:NEAR
EXTRN Win32SetAFCValue:NEAR
EXTRN WinLoadVkeyGlyphXlatetbl:NEAR
EXTRN WinSetVKeyGlyphXlatetbl:NEAR
EXTRN WinQueryVKeyGlyphXlatetbl:NEAR
EXTRN WinTrackWindow:NEAR
EXTRN WinSemEnterTimeout:NEAR
EXTRN WinSetDesktopWorkArea:NEAR
EXTRN WinQueryDesktopWorkArea:NEAR
EXTRN Win32TranslateChar2:NEAR
EXTRN Win32WaitForIdleThread:NEAR
EXTRN WinXXCreateHeap2:NEAR
EXTRN WinQuerySharedHeapData:NEAR
EXTRN Win32QueryActiveOtherWindow:NEAR
EXTRN Win32EnumVkeyScanIDs:NEAR
EXTRN DaxCreateCaret:NEAR
EXTRN DaxDestroyCaret:NEAR
EXTRN DaxGetCaretBlinkTime:NEAR
EXTRN DaxHideCaret:NEAR
EXTRN DaxSetCaretBlinkTime:NEAR
EXTRN DaxShowCaret:NEAR
EXTRN DaxShowCursor:NEAR
EXTRN DaxSwapMouseButton:NEAR
EXTRN LookupAtom:NEAR
EXTRN DaxOpenClipbrd:NEAR

PUBLIC thunk_WinInitialize
PUBLIC thunk_WinTerminate
PUBLIC thunk_WinCreateMsgQueue
PUBLIC thunk_WinDestroyMsgQueue
PUBLIC thunk_WinDestroyWindow
PUBLIC thunk_WinCreateStdWindow
PUBLIC thunk_WinDefWindowProc
PUBLIC thunk_WinDispatchMsg
PUBLIC thunk_WinGetMsg
PUBLIC thunk_WinSendMsg
PUBLIC thunk_WinRegisterClass
PUBLIC thunk_WinAddAtom
PUBLIC thunk_WinAlarm
PUBLIC thunk_WinBeginEnumWindows
PUBLIC thunk_WinBeginPaint
PUBLIC thunk_WinCalcFrameRect
PUBLIC thunk_WinCancelShutdown
PUBLIC thunk_WinCloseClipbrd
PUBLIC thunk_WinCompareStrings
PUBLIC thunk_WinCopyAccelTable
PUBLIC thunk_WinCopyRect
PUBLIC thunk_WinCpTranslateChar
PUBLIC thunk_WinCpTranslateString
PUBLIC thunk_WinCreateAccelTable
PUBLIC thunk_WinCreateAtomTable
PUBLIC thunk_WinCreateCursor
PUBLIC thunk_WinCreatePointer
PUBLIC thunk_WinDdeInitiate
PUBLIC thunk_WinDdePostMsg
PUBLIC thunk_WinDdeRespond
PUBLIC thunk_WinDeleteAtom
PUBLIC thunk_WinDeleteLibrary
PUBLIC thunk_WinDestroyAccelTable
PUBLIC thunk_WinDestroyAtomTable
PUBLIC thunk_WinDestroyCursor
PUBLIC thunk_WinDestroyPointer
PUBLIC thunk_WinDismissDlg
PUBLIC thunk_WinDrawBitmap
PUBLIC thunk_WinDrawBorder
PUBLIC thunk_WinDrawPointer
PUBLIC thunk_WinEmptyClipbrd
PUBLIC thunk_WinEnablePhysInput
PUBLIC thunk_WinEnableWindow
PUBLIC thunk_WinEnableWindowUpdate
PUBLIC thunk_WinEndEnumWindows
PUBLIC thunk_WinEndPaint
PUBLIC thunk_WinEnumClipbrdFmts
PUBLIC thunk_WinEnumDlgItem
PUBLIC thunk_WinEqualRect
PUBLIC thunk_WinExcludeUpdateRegion
PUBLIC thunk_WinFillRect
PUBLIC thunk_WinFindAtom
PUBLIC thunk_WinFlashWindow
PUBLIC thunk_WinFocusChange
PUBLIC thunk_WinFreeErrorInfo
PUBLIC thunk_WinGetClipPS
PUBLIC thunk_WinGetCurrentTime
PUBLIC thunk_WinGetErrorInfo
PUBLIC thunk_WinGetKeyState
PUBLIC thunk_WinGetLastError
PUBLIC thunk_WinGetMaxPosition
PUBLIC thunk_WinGetMinPosition
PUBLIC thunk_WinGetNextWindow
PUBLIC thunk_WinGetPS
PUBLIC thunk_WinGetPhysKeyState
PUBLIC thunk_WinGetScreenPS
PUBLIC thunk_WinGetSysBitmap
PUBLIC thunk_WinInSendMsg
PUBLIC thunk_WinInflateRect
PUBLIC thunk_WinIntersectRect
PUBLIC thunk_WinInvalidateRect
PUBLIC thunk_WinInvalidateRegion
PUBLIC thunk_WinInvertRect
PUBLIC thunk_WinIsChild
PUBLIC thunk_WinIsPhysInputEnabled
PUBLIC thunk_WinIsRectEmpty
PUBLIC thunk_WinIsThreadActive
PUBLIC thunk_WinIsWindow
PUBLIC thunk_WinIsWindowEnabled
PUBLIC thunk_WinIsWindowShowing
PUBLIC thunk_WinIsWindowVisible
PUBLIC thunk_WinLoadAccelTable
PUBLIC thunk_WinLoadLibrary
PUBLIC thunk_WinLoadMenu
PUBLIC thunk_WinLoadMessage
PUBLIC thunk_WinLoadPointer
PUBLIC thunk_WinLoadString
PUBLIC thunk_WinLockVisRegions
PUBLIC thunk_WinLockWindowUpdate
PUBLIC thunk_WinMakePoints
PUBLIC thunk_WinMakeRect
PUBLIC thunk_WinMapDlgPoints
PUBLIC thunk_WinMapWindowPoints
PUBLIC thunk_WinMessageBox
PUBLIC thunk_WinMsgSemWait
PUBLIC thunk_WinNextChar
PUBLIC thunk_WinOffsetRect
PUBLIC thunk_WinOpenClipbrd
PUBLIC thunk_WinOpenWindowDC
PUBLIC thunk_WinPrevChar
PUBLIC thunk_WinProcessDlg
PUBLIC thunk_WinPtInRect
PUBLIC thunk_WinQueryAccelTable
PUBLIC thunk_WinQueryActiveWindow
PUBLIC thunk_WinQueryAnchorBlock
PUBLIC thunk_WinQueryAtomLength
PUBLIC thunk_WinQueryAtomName
PUBLIC thunk_WinQueryAtomUsage
PUBLIC thunk_WinQueryCapture
PUBLIC thunk_WinQueryClassName
PUBLIC thunk_WinQueryClipbrdData
PUBLIC thunk_WinQueryClipbrdFmtInfo
PUBLIC thunk_WinQueryClipbrdOwner
PUBLIC thunk_WinQueryClipbrdViewer
PUBLIC thunk_WinQueryCp
PUBLIC thunk_WinQueryCpList
PUBLIC thunk_WinQueryCursorInfo
PUBLIC thunk_WinQueryDesktopWindow
PUBLIC thunk_WinQueryDlgItemShort
PUBLIC thunk_WinQueryDlgItemText
PUBLIC thunk_WinQueryDlgItemTextLength
PUBLIC thunk_WinQueryFocus
PUBLIC thunk_WinQueryMsgPos
PUBLIC thunk_WinQueryMsgTime
PUBLIC thunk_WinQueryObjectWindow
PUBLIC thunk_WinQueryPointer
PUBLIC thunk_WinQueryPointerInfo
PUBLIC thunk_WinQueryPointerPos
PUBLIC thunk_WinQueryQueueInfo
PUBLIC thunk_WinQueryQueueStatus
PUBLIC thunk_WinQuerySysColor
PUBLIC thunk_WinQuerySysModalWindow
PUBLIC thunk_WinQuerySysPointer
PUBLIC thunk_WinQuerySysValue
PUBLIC thunk_WinQuerySystemAtomTable
PUBLIC thunk_WinQueryUpdateRect
PUBLIC thunk_WinQueryUpdateRegion
PUBLIC thunk_WinQueryVersion
PUBLIC thunk_WinQueryWindow
PUBLIC thunk_WinQueryWindowDC
PUBLIC thunk_WinQueryWindowPos
PUBLIC thunk_WinQueryWindowProcess
PUBLIC thunk_WinQueryWindowPtr
PUBLIC thunk_WinQueryWindowRect
PUBLIC thunk_WinQueryWindowText
PUBLIC thunk_WinQueryWindowTextLength
PUBLIC thunk_WinQueryWindowULong
PUBLIC thunk_WinQueryWindowUShort
PUBLIC thunk_WinRegisterUserDatatype
PUBLIC thunk_WinRegisterUserMsg
PUBLIC thunk_WinReleasePS
PUBLIC thunk_WinScrollWindow
PUBLIC thunk_WinSetAccelTable
PUBLIC thunk_WinSetActiveWindow
PUBLIC thunk_WinSetCapture
PUBLIC thunk_WinSetClassMsgInterest
PUBLIC thunk_WinSetClipbrdData
PUBLIC thunk_WinSetClipbrdOwner
PUBLIC thunk_WinSetClipbrdViewer
PUBLIC thunk_WinSetCp
PUBLIC thunk_WinSetDlgItemShort
PUBLIC thunk_WinSetDlgItemText
PUBLIC thunk_WinSetFocus
PUBLIC thunk_WinSetMsgInterest
PUBLIC thunk_WinSetMsgMode
PUBLIC thunk_WinSetMultWindowPos
PUBLIC thunk_WinSetOwner
PUBLIC thunk_WinSetParent
PUBLIC thunk_WinSetPointer
PUBLIC thunk_WinSetPointerPos
PUBLIC thunk_WinSetRect
PUBLIC thunk_WinSetRectEmpty
PUBLIC thunk_WinSetSynchroMode
PUBLIC thunk_WinSetSysColors
PUBLIC thunk_WinSetSysModalWindow
PUBLIC thunk_WinSetSysValue
PUBLIC thunk_WinSetWindowBits
PUBLIC thunk_WinSetWindowPos
PUBLIC thunk_WinSetWindowPtr
PUBLIC thunk_WinSetWindowText
PUBLIC thunk_WinSetWindowULong
PUBLIC thunk_WinSetWindowUShort
PUBLIC thunk_WinShowCursor
PUBLIC thunk_WinShowPointer
PUBLIC thunk_WinShowTrackRect
PUBLIC thunk_WinShowWindow
PUBLIC thunk_WinStartTimer
PUBLIC thunk_WinStopTimer
PUBLIC thunk_WinSubstituteStrings
PUBLIC thunk_WinSubtractRect
PUBLIC thunk_WinTrackRect
PUBLIC thunk_WinUnionRect
PUBLIC thunk_WinUpdateWindow
PUBLIC thunk_WinUpper
PUBLIC thunk_WinUpperChar
PUBLIC thunk_WinValidateRect
PUBLIC thunk_WinValidateRegion
PUBLIC thunk_WinWaitMsg
PUBLIC thunk_WinWindowFromDC
PUBLIC thunk_WinWindowFromID
PUBLIC thunk_WinWindowFromPoint
PUBLIC thunk_WinBroadcastMsg
PUBLIC thunk_WinPostQueueMsg
PUBLIC thunk_WinSendDlgItemMsg
PUBLIC thunk_WinTranslateAccel
PUBLIC thunk_WinCallMsgFilter
PUBLIC thunk_WinCreateFrameControls
PUBLIC thunk_WinCreateMenu
PUBLIC thunk_WinCreateWindow
PUBLIC thunk_WinDefDlgProc
PUBLIC thunk_WinDrawText
PUBLIC thunk_WinGetDlgMsg
PUBLIC thunk_WinMsgMuxSemWait
PUBLIC thunk_WinMultWindowFromIDs
PUBLIC thunk_WinPeekMsg
PUBLIC thunk_WinPostMsg
PUBLIC thunk_WinSetKeyboardStateTable
PUBLIC thunk_WinCreateDlg
PUBLIC thunk_WinDlgBox
PUBLIC thunk_WinLoadDlg
PUBLIC thunk_WinQueryClassInfo
PUBLIC thunk_WinReleaseHook
PUBLIC thunk_WinSetHook
PUBLIC thunk_WinSubclassWindow
PUBLIC thunk_WinSetClassThunkProc
PUBLIC thunk_WinQueryClassThunkProc
PUBLIC thunk_WinSetWindowThunkProc
PUBLIC thunk_WinQueryWindowThunkProc
PUBLIC thunk_WinQueryWindowModel
PUBLIC thunk_WinSetDesktopBkgnd
PUBLIC thunk_WinQueryDesktopBkgnd
PUBLIC thunk_WinPopupMenu
PUBLIC thunk_WinSetPresParam
PUBLIC thunk_WinQueryPresParam
PUBLIC thunk_WinRemovePresParam
PUBLIC thunk_WinRealizePalette
PUBLIC thunk_WinCreatePointerIndirect
PUBLIC thunk_WinSaveWindowPos
PUBLIC thunk_WINCREATEFARHEAP
PUBLIC thunk_WINDESTROYFARHEAP
PUBLIC thunk_WINALLOCFARMEM
PUBLIC thunk_WINFREEFARMEM
PUBLIC thunk_WINREALLOCFARMEM
PUBLIC thunk_WinGetErasePS
PUBLIC thunk_WinReleaseErasePS
PUBLIC thunk_DEBUG32INPUT
PUBLIC thunk_DEBUG32OUTPUT
PUBLIC thunk_DEBUG32CURPOS
PUBLIC thunk_DEBUG32CLS
PUBLIC thunk_Win32DebugBreak
PUBLIC thunk_WinSystemShutdown
PUBLIC thunk_WinBuildPtrHandle
PUBLIC thunk_WinExplodeWindow
PUBLIC thunk_WinSetAccelTableValue
PUBLIC thunk_WinQueryAccelTableValue
PUBLIC thunk_WinStretchPointer
PUBLIC thunk_AAB32GETREG
PUBLIC thunk_AAB32SETREG
PUBLIC thunk_WinSetPointerOwner
PUBLIC thunk_WinGetFrameTreePPSize
PUBLIC thunk_WinGetFrameTreePPs
PUBLIC thunk_WinSetFrameTreePPs
PUBLIC thunk_WinQueryProcessCP
PUBLIC thunk_WinVisRegionNotify
PUBLIC thunk_WinSetErrorInfo
PUBLIC thunk_WinWaitEventSem
PUBLIC thunk_WinRequestMutexSem
PUBLIC thunk_WinWaitMuxWaitSem
PUBLIC thunk_WinSetSysClipbrdViewer
PUBLIC thunk_WinSemQuery
PUBLIC thunk_WinSemEnter
PUBLIC thunk_WinSemLeave
PUBLIC thunk_WinLoadProcedure
PUBLIC thunk_WinDeleteProcedure
PUBLIC thunk_WinMoveCursor
PUBLIC thunk_WinQuerySendMsg
PUBLIC thunk_WinReplyMsg
PUBLIC thunk_WinWakeThread
PUBLIC thunk_WinQueueFromID
PUBLIC thunk_WinThreadAssocQueue
PUBLIC thunk_WinLockInput
PUBLIC thunk_WinSetSysFont
PUBLIC thunk_WinLockPointerUpdate
PUBLIC thunk_WinCheckInput
PUBLIC thunk_Far32LockupHook
PUBLIC thunk_WinQueryVisibleRegion
PUBLIC thunk_WinSetVisibleRegionNotify
PUBLIC thunk_WinSetSysPointerData
PUBLIC thunk_WinQuerySysPointerData
PUBLIC thunk_WinSeamlessBox
PUBLIC thunk_WinJiggleMouse
PUBLIC thunk_WinTrackSeamless
PUBLIC thunk_WinRegisterSeamlessProc
PUBLIC thunk_WinSetCharXlateTbl
PUBLIC thunk_WinMspInit
PUBLIC thunk_WinMspAlloc
PUBLIC thunk_WinMspFree
PUBLIC thunk_ThkDos16SetFgnd
PUBLIC thunk_InputGetDeviceInfo
PUBLIC thunk_WinRegisterPen
PUBLIC thunk_WinMessageBox2
PUBLIC thunk_fPenAvail
PUBLIC thunk_WinDrawTabbedText
PUBLIC thunk_PMREQUESTMUTEXSEM
PUBLIC thunk_PMRELEASEMUTEXSEM
PUBLIC thunk_WinQueryPointerClipRect
PUBLIC thunk_WinSetPointerClipRect
PUBLIC thunk_WinWaitMsgTimeout
PUBLIC thunk_WinIsWindowOfClass
PUBLIC thunk_WinSetAtomTableOwner
PUBLIC thunk_WinXxCreateHeap
PUBLIC thunk_WinXxDestroyHeap
PUBLIC thunk_WinXxAllocMem
PUBLIC thunk_WinXxFreeMem
PUBLIC thunk_WinXxAllocFill
PUBLIC thunk_WinXxReallocMem
PUBLIC thunk_WinXxQueryMemSize
PUBLIC thunk_WinSetClipRegion
PUBLIC thunk_WinQueryClipRegion
PUBLIC thunk_Win32AddClipbrdViewer
PUBLIC thunk_Win32RemoveClipbrdViewer
PUBLIC thunk_Win32QueryClipbrdViewerChain
PUBLIC thunk_Win32IncrementAtomUsage
PUBLIC thunk_DaxQueryOpenClipbrdWindow
PUBLIC thunk_WinSetDaxData
PUBLIC thunk_WinQueryDaxData
PUBLIC thunk_Win32SetKbdLayout
PUBLIC thunk_Win32GetAFCValue
PUBLIC thunk_Win32SetAFCValue
PUBLIC thunk_WinLoadVkeyGlyphXlatetbl
PUBLIC thunk_WinSetVKeyGlyphXlatetbl
PUBLIC thunk_WinQueryVKeyGlyphXlatetbl
PUBLIC thunk_WinTrackWindow
PUBLIC thunk_WinSemEnterTimeout
PUBLIC thunk_WinSetDesktopWorkArea
PUBLIC thunk_WinQueryDesktopWorkArea
PUBLIC thunk_Win32TranslateChar2
PUBLIC thunk_Win32WaitForIdleThread
PUBLIC thunk_WinXXCreateHeap2
PUBLIC thunk_WinQuerySharedHeapData
PUBLIC thunk_Win32QueryActiveOtherWindow
PUBLIC thunk_Win32EnumVkeyScanIDs
PUBLIC thunk_DaxCreateCaret
PUBLIC thunk_DaxDestroyCaret
PUBLIC thunk_DaxGetCaretBlinkTime
PUBLIC thunk_DaxHideCaret
PUBLIC thunk_DaxSetCaretBlinkTime
PUBLIC thunk_DaxShowCaret
PUBLIC thunk_DaxShowCursor
PUBLIC thunk_DaxSwapMouseButton
PUBLIC thunk_LookupAtom
PUBLIC thunk_DaxOpenClipbrd

.CODE

thunk_WinInitialize PROC
    JMP WinInitialize
thunk_WinInitialize ENDP

thunk_WinTerminate PROC
    JMP WinTerminate
thunk_WinTerminate ENDP

thunk_WinCreateMsgQueue PROC
    JMP WinCreateMsgQueue
thunk_WinCreateMsgQueue ENDP

thunk_WinDestroyMsgQueue PROC
    JMP WinDestroyMsgQueue
thunk_WinDestroyMsgQueue ENDP

thunk_WinDestroyWindow PROC
    JMP WinDestroyWindow
thunk_WinDestroyWindow ENDP

thunk_WinCreateStdWindow PROC
    JMP WinCreateStdWindow
thunk_WinCreateStdWindow ENDP

thunk_WinDefWindowProc PROC
    JMP WinDefWindowProc
thunk_WinDefWindowProc ENDP

thunk_WinDispatchMsg PROC
    JMP WinDispatchMsg
thunk_WinDispatchMsg ENDP

thunk_WinGetMsg PROC
    JMP WinGetMsg
thunk_WinGetMsg ENDP

thunk_WinSendMsg PROC
    JMP WinSendMsg
thunk_WinSendMsg ENDP

thunk_WinRegisterClass PROC
    JMP WinRegisterClass
thunk_WinRegisterClass ENDP

thunk_WinAddAtom PROC
    JMP WinAddAtom
thunk_WinAddAtom ENDP

thunk_WinAlarm PROC
    JMP WinAlarm
thunk_WinAlarm ENDP

thunk_WinBeginEnumWindows PROC
    JMP WinBeginEnumWindows
thunk_WinBeginEnumWindows ENDP

thunk_WinBeginPaint PROC
    JMP WinBeginPaint
thunk_WinBeginPaint ENDP

thunk_WinCalcFrameRect PROC
    JMP WinCalcFrameRect
thunk_WinCalcFrameRect ENDP

thunk_WinCancelShutdown PROC
    JMP WinCancelShutdown
thunk_WinCancelShutdown ENDP

thunk_WinCloseClipbrd PROC
    JMP WinCloseClipbrd
thunk_WinCloseClipbrd ENDP

thunk_WinCompareStrings PROC
    JMP WinCompareStrings
thunk_WinCompareStrings ENDP

thunk_WinCopyAccelTable PROC
    JMP WinCopyAccelTable
thunk_WinCopyAccelTable ENDP

thunk_WinCopyRect PROC
    JMP WinCopyRect
thunk_WinCopyRect ENDP

thunk_WinCpTranslateChar PROC
    JMP WinCpTranslateChar
thunk_WinCpTranslateChar ENDP

thunk_WinCpTranslateString PROC
    JMP WinCpTranslateString
thunk_WinCpTranslateString ENDP

thunk_WinCreateAccelTable PROC
    JMP WinCreateAccelTable
thunk_WinCreateAccelTable ENDP

thunk_WinCreateAtomTable PROC
    JMP WinCreateAtomTable
thunk_WinCreateAtomTable ENDP

thunk_WinCreateCursor PROC
    JMP WinCreateCursor
thunk_WinCreateCursor ENDP

thunk_WinCreatePointer PROC
    JMP WinCreatePointer
thunk_WinCreatePointer ENDP

thunk_WinDdeInitiate PROC
    JMP WinDdeInitiate
thunk_WinDdeInitiate ENDP

thunk_WinDdePostMsg PROC
    JMP WinDdePostMsg
thunk_WinDdePostMsg ENDP

thunk_WinDdeRespond PROC
    JMP WinDdeRespond
thunk_WinDdeRespond ENDP

thunk_WinDeleteAtom PROC
    JMP WinDeleteAtom
thunk_WinDeleteAtom ENDP

thunk_WinDeleteLibrary PROC
    JMP WinDeleteLibrary
thunk_WinDeleteLibrary ENDP

thunk_WinDestroyAccelTable PROC
    JMP WinDestroyAccelTable
thunk_WinDestroyAccelTable ENDP

thunk_WinDestroyAtomTable PROC
    JMP WinDestroyAtomTable
thunk_WinDestroyAtomTable ENDP

thunk_WinDestroyCursor PROC
    JMP WinDestroyCursor
thunk_WinDestroyCursor ENDP

thunk_WinDestroyPointer PROC
    JMP WinDestroyPointer
thunk_WinDestroyPointer ENDP

thunk_WinDismissDlg PROC
    JMP WinDismissDlg
thunk_WinDismissDlg ENDP

thunk_WinDrawBitmap PROC
    JMP WinDrawBitmap
thunk_WinDrawBitmap ENDP

thunk_WinDrawBorder PROC
    JMP WinDrawBorder
thunk_WinDrawBorder ENDP

thunk_WinDrawPointer PROC
    JMP WinDrawPointer
thunk_WinDrawPointer ENDP

thunk_WinEmptyClipbrd PROC
    JMP WinEmptyClipbrd
thunk_WinEmptyClipbrd ENDP

thunk_WinEnablePhysInput PROC
    JMP WinEnablePhysInput
thunk_WinEnablePhysInput ENDP

thunk_WinEnableWindow PROC
    JMP WinEnableWindow
thunk_WinEnableWindow ENDP

thunk_WinEnableWindowUpdate PROC
    JMP WinEnableWindowUpdate
thunk_WinEnableWindowUpdate ENDP

thunk_WinEndEnumWindows PROC
    JMP WinEndEnumWindows
thunk_WinEndEnumWindows ENDP

thunk_WinEndPaint PROC
    JMP WinEndPaint
thunk_WinEndPaint ENDP

thunk_WinEnumClipbrdFmts PROC
    JMP WinEnumClipbrdFmts
thunk_WinEnumClipbrdFmts ENDP

thunk_WinEnumDlgItem PROC
    JMP WinEnumDlgItem
thunk_WinEnumDlgItem ENDP

thunk_WinEqualRect PROC
    JMP WinEqualRect
thunk_WinEqualRect ENDP

thunk_WinExcludeUpdateRegion PROC
    JMP WinExcludeUpdateRegion
thunk_WinExcludeUpdateRegion ENDP

thunk_WinFillRect PROC
    JMP WinFillRect
thunk_WinFillRect ENDP

thunk_WinFindAtom PROC
    JMP WinFindAtom
thunk_WinFindAtom ENDP

thunk_WinFlashWindow PROC
    JMP WinFlashWindow
thunk_WinFlashWindow ENDP

thunk_WinFocusChange PROC
    JMP WinFocusChange
thunk_WinFocusChange ENDP

thunk_WinFreeErrorInfo PROC
    JMP WinFreeErrorInfo
thunk_WinFreeErrorInfo ENDP

thunk_WinGetClipPS PROC
    JMP WinGetClipPS
thunk_WinGetClipPS ENDP

thunk_WinGetCurrentTime PROC
    JMP WinGetCurrentTime
thunk_WinGetCurrentTime ENDP

thunk_WinGetErrorInfo PROC
    JMP WinGetErrorInfo
thunk_WinGetErrorInfo ENDP

thunk_WinGetKeyState PROC
    JMP WinGetKeyState
thunk_WinGetKeyState ENDP

thunk_WinGetLastError PROC
    JMP WinGetLastError
thunk_WinGetLastError ENDP

thunk_WinGetMaxPosition PROC
    JMP WinGetMaxPosition
thunk_WinGetMaxPosition ENDP

thunk_WinGetMinPosition PROC
    JMP WinGetMinPosition
thunk_WinGetMinPosition ENDP

thunk_WinGetNextWindow PROC
    JMP WinGetNextWindow
thunk_WinGetNextWindow ENDP

thunk_WinGetPS PROC
    JMP WinGetPS
thunk_WinGetPS ENDP

thunk_WinGetPhysKeyState PROC
    JMP WinGetPhysKeyState
thunk_WinGetPhysKeyState ENDP

thunk_WinGetScreenPS PROC
    JMP WinGetScreenPS
thunk_WinGetScreenPS ENDP

thunk_WinGetSysBitmap PROC
    JMP WinGetSysBitmap
thunk_WinGetSysBitmap ENDP

thunk_WinInSendMsg PROC
    JMP WinInSendMsg
thunk_WinInSendMsg ENDP

thunk_WinInflateRect PROC
    JMP WinInflateRect
thunk_WinInflateRect ENDP

thunk_WinIntersectRect PROC
    JMP WinIntersectRect
thunk_WinIntersectRect ENDP

thunk_WinInvalidateRect PROC
    JMP WinInvalidateRect
thunk_WinInvalidateRect ENDP

thunk_WinInvalidateRegion PROC
    JMP WinInvalidateRegion
thunk_WinInvalidateRegion ENDP

thunk_WinInvertRect PROC
    JMP WinInvertRect
thunk_WinInvertRect ENDP

thunk_WinIsChild PROC
    JMP WinIsChild
thunk_WinIsChild ENDP

thunk_WinIsPhysInputEnabled PROC
    JMP WinIsPhysInputEnabled
thunk_WinIsPhysInputEnabled ENDP

thunk_WinIsRectEmpty PROC
    JMP WinIsRectEmpty
thunk_WinIsRectEmpty ENDP

thunk_WinIsThreadActive PROC
    JMP WinIsThreadActive
thunk_WinIsThreadActive ENDP

thunk_WinIsWindow PROC
    JMP WinIsWindow
thunk_WinIsWindow ENDP

thunk_WinIsWindowEnabled PROC
    JMP WinIsWindowEnabled
thunk_WinIsWindowEnabled ENDP

thunk_WinIsWindowShowing PROC
    JMP WinIsWindowShowing
thunk_WinIsWindowShowing ENDP

thunk_WinIsWindowVisible PROC
    JMP WinIsWindowVisible
thunk_WinIsWindowVisible ENDP

thunk_WinLoadAccelTable PROC
    JMP WinLoadAccelTable
thunk_WinLoadAccelTable ENDP

thunk_WinLoadLibrary PROC
    JMP WinLoadLibrary
thunk_WinLoadLibrary ENDP

thunk_WinLoadMenu PROC
    JMP WinLoadMenu
thunk_WinLoadMenu ENDP

thunk_WinLoadMessage PROC
    JMP WinLoadMessage
thunk_WinLoadMessage ENDP

thunk_WinLoadPointer PROC
    JMP WinLoadPointer
thunk_WinLoadPointer ENDP

thunk_WinLoadString PROC
    JMP WinLoadString
thunk_WinLoadString ENDP

thunk_WinLockVisRegions PROC
    JMP WinLockVisRegions
thunk_WinLockVisRegions ENDP

thunk_WinLockWindowUpdate PROC
    JMP WinLockWindowUpdate
thunk_WinLockWindowUpdate ENDP

thunk_WinMakePoints PROC
    JMP WinMakePoints
thunk_WinMakePoints ENDP

thunk_WinMakeRect PROC
    JMP WinMakeRect
thunk_WinMakeRect ENDP

thunk_WinMapDlgPoints PROC
    JMP WinMapDlgPoints
thunk_WinMapDlgPoints ENDP

thunk_WinMapWindowPoints PROC
    JMP WinMapWindowPoints
thunk_WinMapWindowPoints ENDP

thunk_WinMessageBox PROC
    JMP WinMessageBox
thunk_WinMessageBox ENDP

thunk_WinMsgSemWait PROC
    JMP WinMsgSemWait
thunk_WinMsgSemWait ENDP

thunk_WinNextChar PROC
    JMP WinNextChar
thunk_WinNextChar ENDP

thunk_WinOffsetRect PROC
    JMP WinOffsetRect
thunk_WinOffsetRect ENDP

thunk_WinOpenClipbrd PROC
    JMP WinOpenClipbrd
thunk_WinOpenClipbrd ENDP

thunk_WinOpenWindowDC PROC
    JMP WinOpenWindowDC
thunk_WinOpenWindowDC ENDP

thunk_WinPrevChar PROC
    JMP WinPrevChar
thunk_WinPrevChar ENDP

thunk_WinProcessDlg PROC
    JMP WinProcessDlg
thunk_WinProcessDlg ENDP

thunk_WinPtInRect PROC
    JMP WinPtInRect
thunk_WinPtInRect ENDP

thunk_WinQueryAccelTable PROC
    JMP WinQueryAccelTable
thunk_WinQueryAccelTable ENDP

thunk_WinQueryActiveWindow PROC
    JMP WinQueryActiveWindow
thunk_WinQueryActiveWindow ENDP

thunk_WinQueryAnchorBlock PROC
    JMP WinQueryAnchorBlock
thunk_WinQueryAnchorBlock ENDP

thunk_WinQueryAtomLength PROC
    JMP WinQueryAtomLength
thunk_WinQueryAtomLength ENDP

thunk_WinQueryAtomName PROC
    JMP WinQueryAtomName
thunk_WinQueryAtomName ENDP

thunk_WinQueryAtomUsage PROC
    JMP WinQueryAtomUsage
thunk_WinQueryAtomUsage ENDP

thunk_WinQueryCapture PROC
    JMP WinQueryCapture
thunk_WinQueryCapture ENDP

thunk_WinQueryClassName PROC
    JMP WinQueryClassName
thunk_WinQueryClassName ENDP

thunk_WinQueryClipbrdData PROC
    JMP WinQueryClipbrdData
thunk_WinQueryClipbrdData ENDP

thunk_WinQueryClipbrdFmtInfo PROC
    JMP WinQueryClipbrdFmtInfo
thunk_WinQueryClipbrdFmtInfo ENDP

thunk_WinQueryClipbrdOwner PROC
    JMP WinQueryClipbrdOwner
thunk_WinQueryClipbrdOwner ENDP

thunk_WinQueryClipbrdViewer PROC
    JMP WinQueryClipbrdViewer
thunk_WinQueryClipbrdViewer ENDP

thunk_WinQueryCp PROC
    JMP WinQueryCp
thunk_WinQueryCp ENDP

thunk_WinQueryCpList PROC
    JMP WinQueryCpList
thunk_WinQueryCpList ENDP

thunk_WinQueryCursorInfo PROC
    JMP WinQueryCursorInfo
thunk_WinQueryCursorInfo ENDP

thunk_WinQueryDesktopWindow PROC
    JMP WinQueryDesktopWindow
thunk_WinQueryDesktopWindow ENDP

thunk_WinQueryDlgItemShort PROC
    JMP WinQueryDlgItemShort
thunk_WinQueryDlgItemShort ENDP

thunk_WinQueryDlgItemText PROC
    JMP WinQueryDlgItemText
thunk_WinQueryDlgItemText ENDP

thunk_WinQueryDlgItemTextLength PROC
    JMP WinQueryDlgItemTextLength
thunk_WinQueryDlgItemTextLength ENDP

thunk_WinQueryFocus PROC
    JMP WinQueryFocus
thunk_WinQueryFocus ENDP

thunk_WinQueryMsgPos PROC
    JMP WinQueryMsgPos
thunk_WinQueryMsgPos ENDP

thunk_WinQueryMsgTime PROC
    JMP WinQueryMsgTime
thunk_WinQueryMsgTime ENDP

thunk_WinQueryObjectWindow PROC
    JMP WinQueryObjectWindow
thunk_WinQueryObjectWindow ENDP

thunk_WinQueryPointer PROC
    JMP WinQueryPointer
thunk_WinQueryPointer ENDP

thunk_WinQueryPointerInfo PROC
    JMP WinQueryPointerInfo
thunk_WinQueryPointerInfo ENDP

thunk_WinQueryPointerPos PROC
    JMP WinQueryPointerPos
thunk_WinQueryPointerPos ENDP

thunk_WinQueryQueueInfo PROC
    JMP WinQueryQueueInfo
thunk_WinQueryQueueInfo ENDP

thunk_WinQueryQueueStatus PROC
    JMP WinQueryQueueStatus
thunk_WinQueryQueueStatus ENDP

thunk_WinQuerySysColor PROC
    JMP WinQuerySysColor
thunk_WinQuerySysColor ENDP

thunk_WinQuerySysModalWindow PROC
    JMP WinQuerySysModalWindow
thunk_WinQuerySysModalWindow ENDP

thunk_WinQuerySysPointer PROC
    JMP WinQuerySysPointer
thunk_WinQuerySysPointer ENDP

thunk_WinQuerySysValue PROC
    JMP WinQuerySysValue
thunk_WinQuerySysValue ENDP

thunk_WinQuerySystemAtomTable PROC
    JMP WinQuerySystemAtomTable
thunk_WinQuerySystemAtomTable ENDP

thunk_WinQueryUpdateRect PROC
    JMP WinQueryUpdateRect
thunk_WinQueryUpdateRect ENDP

thunk_WinQueryUpdateRegion PROC
    JMP WinQueryUpdateRegion
thunk_WinQueryUpdateRegion ENDP

thunk_WinQueryVersion PROC
    JMP WinQueryVersion
thunk_WinQueryVersion ENDP

thunk_WinQueryWindow PROC
    JMP WinQueryWindow
thunk_WinQueryWindow ENDP

thunk_WinQueryWindowDC PROC
    JMP WinQueryWindowDC
thunk_WinQueryWindowDC ENDP

thunk_WinQueryWindowPos PROC
    JMP WinQueryWindowPos
thunk_WinQueryWindowPos ENDP

thunk_WinQueryWindowProcess PROC
    JMP WinQueryWindowProcess
thunk_WinQueryWindowProcess ENDP

thunk_WinQueryWindowPtr PROC
    JMP WinQueryWindowPtr
thunk_WinQueryWindowPtr ENDP

thunk_WinQueryWindowRect PROC
    JMP WinQueryWindowRect
thunk_WinQueryWindowRect ENDP

thunk_WinQueryWindowText PROC
    JMP WinQueryWindowText
thunk_WinQueryWindowText ENDP

thunk_WinQueryWindowTextLength PROC
    JMP WinQueryWindowTextLength
thunk_WinQueryWindowTextLength ENDP

thunk_WinQueryWindowULong PROC
    JMP WinQueryWindowULong
thunk_WinQueryWindowULong ENDP

thunk_WinQueryWindowUShort PROC
    JMP WinQueryWindowUShort
thunk_WinQueryWindowUShort ENDP

thunk_WinRegisterUserDatatype PROC
    JMP WinRegisterUserDatatype
thunk_WinRegisterUserDatatype ENDP

thunk_WinRegisterUserMsg PROC
    JMP WinRegisterUserMsg
thunk_WinRegisterUserMsg ENDP

thunk_WinReleasePS PROC
    JMP WinReleasePS
thunk_WinReleasePS ENDP

thunk_WinScrollWindow PROC
    JMP WinScrollWindow
thunk_WinScrollWindow ENDP

thunk_WinSetAccelTable PROC
    JMP WinSetAccelTable
thunk_WinSetAccelTable ENDP

thunk_WinSetActiveWindow PROC
    JMP WinSetActiveWindow
thunk_WinSetActiveWindow ENDP

thunk_WinSetCapture PROC
    JMP WinSetCapture
thunk_WinSetCapture ENDP

thunk_WinSetClassMsgInterest PROC
    JMP WinSetClassMsgInterest
thunk_WinSetClassMsgInterest ENDP

thunk_WinSetClipbrdData PROC
    JMP WinSetClipbrdData
thunk_WinSetClipbrdData ENDP

thunk_WinSetClipbrdOwner PROC
    JMP WinSetClipbrdOwner
thunk_WinSetClipbrdOwner ENDP

thunk_WinSetClipbrdViewer PROC
    JMP WinSetClipbrdViewer
thunk_WinSetClipbrdViewer ENDP

thunk_WinSetCp PROC
    JMP WinSetCp
thunk_WinSetCp ENDP

thunk_WinSetDlgItemShort PROC
    JMP WinSetDlgItemShort
thunk_WinSetDlgItemShort ENDP

thunk_WinSetDlgItemText PROC
    JMP WinSetDlgItemText
thunk_WinSetDlgItemText ENDP

thunk_WinSetFocus PROC
    JMP WinSetFocus
thunk_WinSetFocus ENDP

thunk_WinSetMsgInterest PROC
    JMP WinSetMsgInterest
thunk_WinSetMsgInterest ENDP

thunk_WinSetMsgMode PROC
    JMP WinSetMsgMode
thunk_WinSetMsgMode ENDP

thunk_WinSetMultWindowPos PROC
    JMP WinSetMultWindowPos
thunk_WinSetMultWindowPos ENDP

thunk_WinSetOwner PROC
    JMP WinSetOwner
thunk_WinSetOwner ENDP

thunk_WinSetParent PROC
    JMP WinSetParent
thunk_WinSetParent ENDP

thunk_WinSetPointer PROC
    JMP WinSetPointer
thunk_WinSetPointer ENDP

thunk_WinSetPointerPos PROC
    JMP WinSetPointerPos
thunk_WinSetPointerPos ENDP

thunk_WinSetRect PROC
    JMP WinSetRect
thunk_WinSetRect ENDP

thunk_WinSetRectEmpty PROC
    JMP WinSetRectEmpty
thunk_WinSetRectEmpty ENDP

thunk_WinSetSynchroMode PROC
    JMP WinSetSynchroMode
thunk_WinSetSynchroMode ENDP

thunk_WinSetSysColors PROC
    JMP WinSetSysColors
thunk_WinSetSysColors ENDP

thunk_WinSetSysModalWindow PROC
    JMP WinSetSysModalWindow
thunk_WinSetSysModalWindow ENDP

thunk_WinSetSysValue PROC
    JMP WinSetSysValue
thunk_WinSetSysValue ENDP

thunk_WinSetWindowBits PROC
    JMP WinSetWindowBits
thunk_WinSetWindowBits ENDP

thunk_WinSetWindowPos PROC
    JMP WinSetWindowPos
thunk_WinSetWindowPos ENDP

thunk_WinSetWindowPtr PROC
    JMP WinSetWindowPtr
thunk_WinSetWindowPtr ENDP

thunk_WinSetWindowText PROC
    JMP WinSetWindowText
thunk_WinSetWindowText ENDP

thunk_WinSetWindowULong PROC
    JMP WinSetWindowULong
thunk_WinSetWindowULong ENDP

thunk_WinSetWindowUShort PROC
    JMP WinSetWindowUShort
thunk_WinSetWindowUShort ENDP

thunk_WinShowCursor PROC
    JMP WinShowCursor
thunk_WinShowCursor ENDP

thunk_WinShowPointer PROC
    JMP WinShowPointer
thunk_WinShowPointer ENDP

thunk_WinShowTrackRect PROC
    JMP WinShowTrackRect
thunk_WinShowTrackRect ENDP

thunk_WinShowWindow PROC
    JMP WinShowWindow
thunk_WinShowWindow ENDP

thunk_WinStartTimer PROC
    JMP WinStartTimer
thunk_WinStartTimer ENDP

thunk_WinStopTimer PROC
    JMP WinStopTimer
thunk_WinStopTimer ENDP

thunk_WinSubstituteStrings PROC
    JMP WinSubstituteStrings
thunk_WinSubstituteStrings ENDP

thunk_WinSubtractRect PROC
    JMP WinSubtractRect
thunk_WinSubtractRect ENDP

thunk_WinTrackRect PROC
    JMP WinTrackRect
thunk_WinTrackRect ENDP

thunk_WinUnionRect PROC
    JMP WinUnionRect
thunk_WinUnionRect ENDP

thunk_WinUpdateWindow PROC
    JMP WinUpdateWindow
thunk_WinUpdateWindow ENDP

thunk_WinUpper PROC
    JMP WinUpper
thunk_WinUpper ENDP

thunk_WinUpperChar PROC
    JMP WinUpperChar
thunk_WinUpperChar ENDP

thunk_WinValidateRect PROC
    JMP WinValidateRect
thunk_WinValidateRect ENDP

thunk_WinValidateRegion PROC
    JMP WinValidateRegion
thunk_WinValidateRegion ENDP

thunk_WinWaitMsg PROC
    JMP WinWaitMsg
thunk_WinWaitMsg ENDP

thunk_WinWindowFromDC PROC
    JMP WinWindowFromDC
thunk_WinWindowFromDC ENDP

thunk_WinWindowFromID PROC
    JMP WinWindowFromID
thunk_WinWindowFromID ENDP

thunk_WinWindowFromPoint PROC
    JMP WinWindowFromPoint
thunk_WinWindowFromPoint ENDP

thunk_WinBroadcastMsg PROC
    JMP WinBroadcastMsg
thunk_WinBroadcastMsg ENDP

thunk_WinPostQueueMsg PROC
    JMP WinPostQueueMsg
thunk_WinPostQueueMsg ENDP

thunk_WinSendDlgItemMsg PROC
    JMP WinSendDlgItemMsg
thunk_WinSendDlgItemMsg ENDP

thunk_WinTranslateAccel PROC
    JMP WinTranslateAccel
thunk_WinTranslateAccel ENDP

thunk_WinCallMsgFilter PROC
    JMP WinCallMsgFilter
thunk_WinCallMsgFilter ENDP

thunk_WinCreateFrameControls PROC
    JMP WinCreateFrameControls
thunk_WinCreateFrameControls ENDP

thunk_WinCreateMenu PROC
    JMP WinCreateMenu
thunk_WinCreateMenu ENDP

thunk_WinCreateWindow PROC
    JMP WinCreateWindow
thunk_WinCreateWindow ENDP

thunk_WinDefDlgProc PROC
    JMP WinDefDlgProc
thunk_WinDefDlgProc ENDP

thunk_WinDrawText PROC
    JMP WinDrawText
thunk_WinDrawText ENDP

thunk_WinGetDlgMsg PROC
    JMP WinGetDlgMsg
thunk_WinGetDlgMsg ENDP

thunk_WinMsgMuxSemWait PROC
    JMP WinMsgMuxSemWait
thunk_WinMsgMuxSemWait ENDP

thunk_WinMultWindowFromIDs PROC
    JMP WinMultWindowFromIDs
thunk_WinMultWindowFromIDs ENDP

thunk_WinPeekMsg PROC
    JMP WinPeekMsg
thunk_WinPeekMsg ENDP

thunk_WinPostMsg PROC
    JMP WinPostMsg
thunk_WinPostMsg ENDP

thunk_WinSetKeyboardStateTable PROC
    JMP WinSetKeyboardStateTable
thunk_WinSetKeyboardStateTable ENDP

thunk_WinCreateDlg PROC
    JMP WinCreateDlg
thunk_WinCreateDlg ENDP

thunk_WinDlgBox PROC
    JMP WinDlgBox
thunk_WinDlgBox ENDP

thunk_WinLoadDlg PROC
    JMP WinLoadDlg
thunk_WinLoadDlg ENDP

thunk_WinQueryClassInfo PROC
    JMP WinQueryClassInfo
thunk_WinQueryClassInfo ENDP

thunk_WinReleaseHook PROC
    JMP WinReleaseHook
thunk_WinReleaseHook ENDP

thunk_WinSetHook PROC
    JMP WinSetHook
thunk_WinSetHook ENDP

thunk_WinSubclassWindow PROC
    JMP WinSubclassWindow
thunk_WinSubclassWindow ENDP

thunk_WinSetClassThunkProc PROC
    JMP WinSetClassThunkProc
thunk_WinSetClassThunkProc ENDP

thunk_WinQueryClassThunkProc PROC
    JMP WinQueryClassThunkProc
thunk_WinQueryClassThunkProc ENDP

thunk_WinSetWindowThunkProc PROC
    JMP WinSetWindowThunkProc
thunk_WinSetWindowThunkProc ENDP

thunk_WinQueryWindowThunkProc PROC
    JMP WinQueryWindowThunkProc
thunk_WinQueryWindowThunkProc ENDP

thunk_WinQueryWindowModel PROC
    JMP WinQueryWindowModel
thunk_WinQueryWindowModel ENDP

thunk_WinSetDesktopBkgnd PROC
    JMP WinSetDesktopBkgnd
thunk_WinSetDesktopBkgnd ENDP

thunk_WinQueryDesktopBkgnd PROC
    JMP WinQueryDesktopBkgnd
thunk_WinQueryDesktopBkgnd ENDP

thunk_WinPopupMenu PROC
    JMP WinPopupMenu
thunk_WinPopupMenu ENDP

thunk_WinSetPresParam PROC
    JMP WinSetPresParam
thunk_WinSetPresParam ENDP

thunk_WinQueryPresParam PROC
    JMP WinQueryPresParam
thunk_WinQueryPresParam ENDP

thunk_WinRemovePresParam PROC
    JMP WinRemovePresParam
thunk_WinRemovePresParam ENDP

thunk_WinRealizePalette PROC
    JMP WinRealizePalette
thunk_WinRealizePalette ENDP

thunk_WinCreatePointerIndirect PROC
    JMP WinCreatePointerIndirect
thunk_WinCreatePointerIndirect ENDP

thunk_WinSaveWindowPos PROC
    JMP WinSaveWindowPos
thunk_WinSaveWindowPos ENDP

thunk_WINCREATEFARHEAP PROC
    JMP WINCREATEFARHEAP
thunk_WINCREATEFARHEAP ENDP

thunk_WINDESTROYFARHEAP PROC
    JMP WINDESTROYFARHEAP
thunk_WINDESTROYFARHEAP ENDP

thunk_WINALLOCFARMEM PROC
    JMP WINALLOCFARMEM
thunk_WINALLOCFARMEM ENDP

thunk_WINFREEFARMEM PROC
    JMP WINFREEFARMEM
thunk_WINFREEFARMEM ENDP

thunk_WINREALLOCFARMEM PROC
    JMP WINREALLOCFARMEM
thunk_WINREALLOCFARMEM ENDP

thunk_WinGetErasePS PROC
    JMP WinGetErasePS
thunk_WinGetErasePS ENDP

thunk_WinReleaseErasePS PROC
    JMP WinReleaseErasePS
thunk_WinReleaseErasePS ENDP

thunk_DEBUG32INPUT PROC
    JMP DEBUG32INPUT
thunk_DEBUG32INPUT ENDP

thunk_DEBUG32OUTPUT PROC
    JMP DEBUG32OUTPUT
thunk_DEBUG32OUTPUT ENDP

thunk_DEBUG32CURPOS PROC
    JMP DEBUG32CURPOS
thunk_DEBUG32CURPOS ENDP

thunk_DEBUG32CLS PROC
    JMP DEBUG32CLS
thunk_DEBUG32CLS ENDP

thunk_Win32DebugBreak PROC
    JMP Win32DebugBreak
thunk_Win32DebugBreak ENDP

thunk_WinSystemShutdown PROC
    JMP WinSystemShutdown
thunk_WinSystemShutdown ENDP

thunk_WinBuildPtrHandle PROC
    JMP WinBuildPtrHandle
thunk_WinBuildPtrHandle ENDP

thunk_WinExplodeWindow PROC
    JMP WinExplodeWindow
thunk_WinExplodeWindow ENDP

thunk_WinSetAccelTableValue PROC
    JMP WinSetAccelTableValue
thunk_WinSetAccelTableValue ENDP

thunk_WinQueryAccelTableValue PROC
    JMP WinQueryAccelTableValue
thunk_WinQueryAccelTableValue ENDP

thunk_WinStretchPointer PROC
    JMP WinStretchPointer
thunk_WinStretchPointer ENDP

thunk_AAB32GETREG PROC
    JMP AAB32GETREG
thunk_AAB32GETREG ENDP

thunk_AAB32SETREG PROC
    JMP AAB32SETREG
thunk_AAB32SETREG ENDP

thunk_WinSetPointerOwner PROC
    JMP WinSetPointerOwner
thunk_WinSetPointerOwner ENDP

thunk_WinGetFrameTreePPSize PROC
    JMP WinGetFrameTreePPSize
thunk_WinGetFrameTreePPSize ENDP

thunk_WinGetFrameTreePPs PROC
    JMP WinGetFrameTreePPs
thunk_WinGetFrameTreePPs ENDP

thunk_WinSetFrameTreePPs PROC
    JMP WinSetFrameTreePPs
thunk_WinSetFrameTreePPs ENDP

thunk_WinQueryProcessCP PROC
    JMP WinQueryProcessCP
thunk_WinQueryProcessCP ENDP

thunk_WinVisRegionNotify PROC
    JMP WinVisRegionNotify
thunk_WinVisRegionNotify ENDP

thunk_WinSetErrorInfo PROC
    JMP WinSetErrorInfo
thunk_WinSetErrorInfo ENDP

thunk_WinWaitEventSem PROC
    JMP WinWaitEventSem
thunk_WinWaitEventSem ENDP

thunk_WinRequestMutexSem PROC
    JMP WinRequestMutexSem
thunk_WinRequestMutexSem ENDP

thunk_WinWaitMuxWaitSem PROC
    JMP WinWaitMuxWaitSem
thunk_WinWaitMuxWaitSem ENDP

thunk_WinSetSysClipbrdViewer PROC
    JMP WinSetSysClipbrdViewer
thunk_WinSetSysClipbrdViewer ENDP

thunk_WinSemQuery PROC
    JMP WinSemQuery
thunk_WinSemQuery ENDP

thunk_WinSemEnter PROC
    JMP WinSemEnter
thunk_WinSemEnter ENDP

thunk_WinSemLeave PROC
    JMP WinSemLeave
thunk_WinSemLeave ENDP

thunk_WinLoadProcedure PROC
    JMP WinLoadProcedure
thunk_WinLoadProcedure ENDP

thunk_WinDeleteProcedure PROC
    JMP WinDeleteProcedure
thunk_WinDeleteProcedure ENDP

thunk_WinMoveCursor PROC
    JMP WinMoveCursor
thunk_WinMoveCursor ENDP

thunk_WinQuerySendMsg PROC
    JMP WinQuerySendMsg
thunk_WinQuerySendMsg ENDP

thunk_WinReplyMsg PROC
    JMP WinReplyMsg
thunk_WinReplyMsg ENDP

thunk_WinWakeThread PROC
    JMP WinWakeThread
thunk_WinWakeThread ENDP

thunk_WinQueueFromID PROC
    JMP WinQueueFromID
thunk_WinQueueFromID ENDP

thunk_WinThreadAssocQueue PROC
    JMP WinThreadAssocQueue
thunk_WinThreadAssocQueue ENDP

thunk_WinLockInput PROC
    JMP WinLockInput
thunk_WinLockInput ENDP

thunk_WinSetSysFont PROC
    JMP WinSetSysFont
thunk_WinSetSysFont ENDP

thunk_WinLockPointerUpdate PROC
    JMP WinLockPointerUpdate
thunk_WinLockPointerUpdate ENDP

thunk_WinCheckInput PROC
    JMP WinCheckInput
thunk_WinCheckInput ENDP

thunk_Far32LockupHook PROC
    JMP Far32LockupHook
thunk_Far32LockupHook ENDP

thunk_WinQueryVisibleRegion PROC
    JMP WinQueryVisibleRegion
thunk_WinQueryVisibleRegion ENDP

thunk_WinSetVisibleRegionNotify PROC
    JMP WinSetVisibleRegionNotify
thunk_WinSetVisibleRegionNotify ENDP

thunk_WinSetSysPointerData PROC
    JMP WinSetSysPointerData
thunk_WinSetSysPointerData ENDP

thunk_WinQuerySysPointerData PROC
    JMP WinQuerySysPointerData
thunk_WinQuerySysPointerData ENDP

thunk_WinSeamlessBox PROC
    JMP WinSeamlessBox
thunk_WinSeamlessBox ENDP

thunk_WinJiggleMouse PROC
    JMP WinJiggleMouse
thunk_WinJiggleMouse ENDP

thunk_WinTrackSeamless PROC
    JMP WinTrackSeamless
thunk_WinTrackSeamless ENDP

thunk_WinRegisterSeamlessProc PROC
    JMP WinRegisterSeamlessProc
thunk_WinRegisterSeamlessProc ENDP

thunk_WinSetCharXlateTbl PROC
    JMP WinSetCharXlateTbl
thunk_WinSetCharXlateTbl ENDP

thunk_WinMspInit PROC
    JMP WinMspInit
thunk_WinMspInit ENDP

thunk_WinMspAlloc PROC
    JMP WinMspAlloc
thunk_WinMspAlloc ENDP

thunk_WinMspFree PROC
    JMP WinMspFree
thunk_WinMspFree ENDP

thunk_ThkDos16SetFgnd PROC
    JMP ThkDos16SetFgnd
thunk_ThkDos16SetFgnd ENDP

thunk_InputGetDeviceInfo PROC
    JMP InputGetDeviceInfo
thunk_InputGetDeviceInfo ENDP

thunk_WinRegisterPen PROC
    JMP WinRegisterPen
thunk_WinRegisterPen ENDP

thunk_WinMessageBox2 PROC
    JMP WinMessageBox2
thunk_WinMessageBox2 ENDP

thunk_fPenAvail PROC
    JMP fPenAvail
thunk_fPenAvail ENDP

thunk_WinDrawTabbedText PROC
    JMP WinDrawTabbedText
thunk_WinDrawTabbedText ENDP

thunk_PMREQUESTMUTEXSEM PROC
    JMP PMREQUESTMUTEXSEM
thunk_PMREQUESTMUTEXSEM ENDP

thunk_PMRELEASEMUTEXSEM PROC
    JMP PMRELEASEMUTEXSEM
thunk_PMRELEASEMUTEXSEM ENDP

thunk_WinQueryPointerClipRect PROC
    JMP WinQueryPointerClipRect
thunk_WinQueryPointerClipRect ENDP

thunk_WinSetPointerClipRect PROC
    JMP WinSetPointerClipRect
thunk_WinSetPointerClipRect ENDP

thunk_WinWaitMsgTimeout PROC
    JMP WinWaitMsgTimeout
thunk_WinWaitMsgTimeout ENDP

thunk_WinIsWindowOfClass PROC
    JMP WinIsWindowOfClass
thunk_WinIsWindowOfClass ENDP

thunk_WinSetAtomTableOwner PROC
    JMP WinSetAtomTableOwner
thunk_WinSetAtomTableOwner ENDP

thunk_WinXxCreateHeap PROC
    JMP WinXxCreateHeap
thunk_WinXxCreateHeap ENDP

thunk_WinXxDestroyHeap PROC
    JMP WinXxDestroyHeap
thunk_WinXxDestroyHeap ENDP

thunk_WinXxAllocMem PROC
    JMP WinXxAllocMem
thunk_WinXxAllocMem ENDP

thunk_WinXxFreeMem PROC
    JMP WinXxFreeMem
thunk_WinXxFreeMem ENDP

thunk_WinXxAllocFill PROC
    JMP WinXxAllocFill
thunk_WinXxAllocFill ENDP

thunk_WinXxReallocMem PROC
    JMP WinXxReallocMem
thunk_WinXxReallocMem ENDP

thunk_WinXxQueryMemSize PROC
    JMP WinXxQueryMemSize
thunk_WinXxQueryMemSize ENDP

thunk_WinSetClipRegion PROC
    JMP WinSetClipRegion
thunk_WinSetClipRegion ENDP

thunk_WinQueryClipRegion PROC
    JMP WinQueryClipRegion
thunk_WinQueryClipRegion ENDP

thunk_Win32AddClipbrdViewer PROC
    JMP Win32AddClipbrdViewer
thunk_Win32AddClipbrdViewer ENDP

thunk_Win32RemoveClipbrdViewer PROC
    JMP Win32RemoveClipbrdViewer
thunk_Win32RemoveClipbrdViewer ENDP

thunk_Win32QueryClipbrdViewerChain PROC
    JMP Win32QueryClipbrdViewerChain
thunk_Win32QueryClipbrdViewerChain ENDP

thunk_Win32IncrementAtomUsage PROC
    JMP Win32IncrementAtomUsage
thunk_Win32IncrementAtomUsage ENDP

thunk_DaxQueryOpenClipbrdWindow PROC
    JMP DaxQueryOpenClipbrdWindow
thunk_DaxQueryOpenClipbrdWindow ENDP

thunk_WinSetDaxData PROC
    JMP WinSetDaxData
thunk_WinSetDaxData ENDP

thunk_WinQueryDaxData PROC
    JMP WinQueryDaxData
thunk_WinQueryDaxData ENDP

thunk_Win32SetKbdLayout PROC
    JMP Win32SetKbdLayout
thunk_Win32SetKbdLayout ENDP

thunk_Win32GetAFCValue PROC
    JMP Win32GetAFCValue
thunk_Win32GetAFCValue ENDP

thunk_Win32SetAFCValue PROC
    JMP Win32SetAFCValue
thunk_Win32SetAFCValue ENDP

thunk_WinLoadVkeyGlyphXlatetbl PROC
    JMP WinLoadVkeyGlyphXlatetbl
thunk_WinLoadVkeyGlyphXlatetbl ENDP

thunk_WinSetVKeyGlyphXlatetbl PROC
    JMP WinSetVKeyGlyphXlatetbl
thunk_WinSetVKeyGlyphXlatetbl ENDP

thunk_WinQueryVKeyGlyphXlatetbl PROC
    JMP WinQueryVKeyGlyphXlatetbl
thunk_WinQueryVKeyGlyphXlatetbl ENDP

thunk_WinTrackWindow PROC
    JMP WinTrackWindow
thunk_WinTrackWindow ENDP

thunk_WinSemEnterTimeout PROC
    JMP WinSemEnterTimeout
thunk_WinSemEnterTimeout ENDP

thunk_WinSetDesktopWorkArea PROC
    JMP WinSetDesktopWorkArea
thunk_WinSetDesktopWorkArea ENDP

thunk_WinQueryDesktopWorkArea PROC
    JMP WinQueryDesktopWorkArea
thunk_WinQueryDesktopWorkArea ENDP

thunk_Win32TranslateChar2 PROC
    JMP Win32TranslateChar2
thunk_Win32TranslateChar2 ENDP

thunk_Win32WaitForIdleThread PROC
    JMP Win32WaitForIdleThread
thunk_Win32WaitForIdleThread ENDP

thunk_WinXXCreateHeap2 PROC
    JMP WinXXCreateHeap2
thunk_WinXXCreateHeap2 ENDP

thunk_WinQuerySharedHeapData PROC
    JMP WinQuerySharedHeapData
thunk_WinQuerySharedHeapData ENDP

thunk_Win32QueryActiveOtherWindow PROC
    JMP Win32QueryActiveOtherWindow
thunk_Win32QueryActiveOtherWindow ENDP

thunk_Win32EnumVkeyScanIDs PROC
    JMP Win32EnumVkeyScanIDs
thunk_Win32EnumVkeyScanIDs ENDP

thunk_DaxCreateCaret PROC
    JMP DaxCreateCaret
thunk_DaxCreateCaret ENDP

thunk_DaxDestroyCaret PROC
    JMP DaxDestroyCaret
thunk_DaxDestroyCaret ENDP

thunk_DaxGetCaretBlinkTime PROC
    JMP DaxGetCaretBlinkTime
thunk_DaxGetCaretBlinkTime ENDP

thunk_DaxHideCaret PROC
    JMP DaxHideCaret
thunk_DaxHideCaret ENDP

thunk_DaxSetCaretBlinkTime PROC
    JMP DaxSetCaretBlinkTime
thunk_DaxSetCaretBlinkTime ENDP

thunk_DaxShowCaret PROC
    JMP DaxShowCaret
thunk_DaxShowCaret ENDP

thunk_DaxShowCursor PROC
    JMP DaxShowCursor
thunk_DaxShowCursor ENDP

thunk_DaxSwapMouseButton PROC
    JMP DaxSwapMouseButton
thunk_DaxSwapMouseButton ENDP

thunk_LookupAtom PROC
    JMP LookupAtom
thunk_LookupAtom ENDP

thunk_DaxOpenClipbrd PROC
    JMP DaxOpenClipbrd
thunk_DaxOpenClipbrd ENDP

END