; ==================================================================================================
; Title:      StrMove_WX.inc
; Author:     G. Friedrich
; Version:    C.1.0
; Notes:      Version C.1.0, December 2026
;               - Initial release.
;               - Replaces the separate 32 and 64 bit versions.
;               - Bitness neutral code.
; ==================================================================================================


; --------------------------------------------------------------------------------------------------
; Procedure:  StrMoveW
; Purpose:    Move part of a WIDE string. The ZTC is NOT appended automatically.
;             Source and destination strings may overlap.
; Arguments:  Arg1: -> Destination buffer.
;             Arg2: -> Source WIDE string.
;             Arg3: Character count.
; Return:     Nothing.

.code
align ALIGN_CODE
StrMoveW proc pDstStringW:POINTER, pSrcStringW:POINTER, dCharCount:DWORD
  ?mov ecx, pDstStringW
  ?mov edx, pSrcStringW
  ?mov eax, dCharCount
  ??mov eax, r8d
  add eax, eax                                          ;Convert to BYTEs
  invoke MemShift, xcx, xdx, eax
  ret
StrMoveW endp
