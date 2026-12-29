; ==================================================================================================
; Title:      BStrCopy_X.inc
; Author:     G. Friedrich
; Version:    C.1.1
; Notes:      Version C.1.0, December 2026
;               - Initial release.
;               - Replaces the separate 32 and 64 bit versions.
;               - Bitness neutral code.
;             Version C.1.1, December 2026
;               - SCL, SSE2 and AVX variants. The including file must define ProcName and
;                 SIMD_SUFFIX (_SCL, _SSE2 or _AVX). The called procedures use the same instruction
;                 set.
; ==================================================================================================


$MemShift textequ @CatStr(<MemShift>, %SIMD_SUFFIX)

; --------------------------------------------------------------------------------------------------
; Procedure:  BStrCopy
; Purpose:    Copy a BSTR to a destination buffer.
; Arguments:  Arg1: Destination BSTR buffer.
;             Arg2: Source BSTR.
; Return:     Nothing.

.code
align ALIGN_CODE
ProcName proc pDstBStr:POINTER, pSrcBStr:POINTER
  ?mov ecx, pDstBStr
  ?mov edx, pSrcBStr
  sub xcx, sizeof(DWORD)
  sub xdx, sizeof(DWORD)
  mov eax, DWORD ptr [xdx]
  add eax, sizeof(DWORD) + sizeof(CHRW)                 ;Size field (DWORD) + ZTC (WORD)
  invoke $MemShift, xcx, xdx, eax
  ret
ProcName endp
