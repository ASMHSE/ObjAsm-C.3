; ==================================================================================================
; Title:      IsScrollbarVisible_X.inc
; Author:     G. Friedrich
; Version:    C.1.0
; Notes:      Version C.1.0, December 2026
;               - Initial release.
;               - Replaces the separate 32 and 64 bit versions.
;               - Bitness neutral code.
; ==================================================================================================


; --------------------------------------------------------------------------------------------------
; Procedure:  IsScrollBarVisible
; Purpose:    Determine if a Scrollbar is currently visible.
; Arguments:  Arg1: Main window handle that the scrollbar belongs to.
;             Arg2: Scrollbar type [SB_HORZ or SB_VERT].
; Return:     eax = TRUE if the scrollbar is visible, otherwise FALSE.

.code
align ALIGN_CODE
IsScrollBarVisible proc hWnd:HWND, dScrollbarType:DWORD
  invoke GetWindowLongPtr, hWnd, GWL_STYLE
  mov ecx, dScrollbarType
  .if ((ecx == SB_HORZ) && (eax & WS_HSCROLL)) || \
      ((ecx == SB_VERT) && (eax & WS_VSCROLL))
    mov eax, TRUE
    ret
  .endif
  xor eax, eax
  ret
IsScrollBarVisible endp
