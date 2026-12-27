; ==================================================================================================
; Title:      GetBottomWindow_X.inc
; Author:     G. Friedrich
; Version:    C.1.0
; Notes:      Version C.1.0, December 2026
;               - Initial release.
;               - Replaces the separate 32 and 64 bit versions.
;               - Bitness neutral code.
; ==================================================================================================


; --------------------------------------------------------------------------------------------------
; Procedure:  GetBottomWindow
; Purpose:    Get the Z order bottom child window HANDLE.
; Arguments:  Arg1: Parent HWND.
; Return:     xax = Z order bottom child window HANDLE.

.code
align ALIGN_CODE
GetBottomWindow proc uses xdi hWnd:HANDLE
  xor edi, edi                                          ;Return 0 if there is no child window
  invoke GetTopWindow, hWnd
  .while xax != 0
    mov xdi, xax
    invoke GetWindow, xax, GW_HWNDNEXT
  .endw
  mov xax, xdi
  ret
GetBottomWindow endp
