; ==================================================================================================
; Title:      BStrCopy_X.inc
; Author:     G. Friedrich
; Version:    C.1.0
; Notes:      Version C.1.0, December 2026
;               - Initial release.
;               - Replaces the separate 32 and 64 bit versions.
;               - Bitness neutral code.
; ==================================================================================================


; --------------------------------------------------------------------------------------------------
; Procedure:  BStrCopy
; Purpose:    Copy a BSTR to a destination buffer.
; Arguments:  Arg1: Destination BSTR buffer.
;             Arg2: Source BSTR.
; Return:     Nothing.

.code
align ALIGN_CODE
BStrCopy proc pDstBStr:POINTER, pSrcBStr:POINTER
  ?mov ecx, pDstBStr
  ?mov edx, pSrcBStr
  sub xcx, sizeof(DWORD)
  sub xdx, sizeof(DWORD)
  mov eax, DWORD ptr [xdx]
  add eax, sizeof(DWORD) + sizeof(CHRW)                 ;Size field (DWORD) + ZTC (WORD)
  invoke MemShift, xcx, xdx, eax
  ret
BStrCopy endp
