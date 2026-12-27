; ==================================================================================================
; Title:      ActivatePrevInstance_TX.inc
; Author:     G. Friedrich
; Version:    C.1.0
; Notes:      Version C.1.0, December 2026
;               - Initial release.
;               - Replaces the separate 32 and 64 bit versions.
;               - Character and bitness neutral code.
; ==================================================================================================


; --------------------------------------------------------------------------------------------------
; Procedure:  ActivatePrevInstanceA / ActivatePrevInstanceW
; Purpose:    Activate a previously existing instance of an application.
; Arguments:  Arg1: -> Application name.
;             Arg2: -> Class name.
; Return:     xax = TRUE if activated, otherwise FALSE.

.code
align ALIGN_CODE
ProcName proc uses xdi pStringID:POINTER, pClassName:POINTER
  invoke GetPrevInstance, pStringID, pClassName
  test xax, xax
  jz @@Exit
  mov xdi, xax                                          ;xdi = hMainWnd or hPopupWnd
  invoke IsIconic, xdi                                  ;If the window is minimized
  .if xax == FALSE
    invoke SetForegroundWindow, xdi                     ;Activate the window
  .else
    invoke ShowWindow, xdi, SW_RESTORE                  ;Restore wnd to its normal placement
  .endif
  xor eax, eax
  inc xax                                               ;Return TRUE
@@Exit:
  ret
ProcName endp
