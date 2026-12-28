; ==================================================================================================
; Title:      BStrMove_X.inc
; Author:     G. Friedrich
; Version:    C.1.0
; Notes:      Version C.1.0, December 2026
;               - Initial release.
;               - Replaces the separate 32 and 64 bit versions.
;               - Bitness neutral code.
; ==================================================================================================


; --------------------------------------------------------------------------------------------------
; Procedure:  BStrMove
; Purpose:    Move part of a BSTR. The ZTC is not appended automatically.
;             Source and destination strings may overlap.
; Arguments:  Arg1: -> Destination BSTR.
;             Arg2: -> Source BSTR.
;             Arg3: Character count.
; Return:     Nothing.

.code
align ALIGN_CODE
BStrMove proc pDstBStr:POINTER, pSrcBStr:POINTER, dCharCount:DWORD
  ?mov ecx, pDstBStr
  ?mov edx, pSrcBStr
  ?mov eax, dCharCount
  ??mov eax, r8d
  sub xcx, sizeof(DWORD)
  sub xdx, sizeof(DWORD)
  lea eax, [sizeof(CHRW)*xax + sizeof(DWORD) + sizeof(CHRW)] ;Size field + characters + ZTC
  invoke MemShift, xcx, xdx, eax
  ret
BStrMove endp
