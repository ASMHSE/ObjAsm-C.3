; ==================================================================================================
; Title:      StrDispose_X.inc
; Author:     G. Friedrich
; Version:    C.1.0
; Notes:      Version C.1.0, December 2026
;               - Initial release.
;               - Replaces the separate 32 and 64 bit versions.
;               - Bitness neutral code.
; ==================================================================================================


; --------------------------------------------------------------------------------------------------
; Procedure:  StrDispose
; Purpose:    Free the memory allocated for the string using StrNew, StrCNew, StrLENew or
;             StrAlloc.
;             If the pointer to the string is NULL, StrDispose does nothing.
; Arguments:  Arg1: -> String.
; Return:     Nothing.

.code
align ALIGN_CODE
StrDispose proc pString:POINTER
  ?mov ecx, pString
  .if xcx != NULL
    invoke GlobalFree, xcx
  .endif
  ret
StrDispose endp
