; ==================================================================================================
; Title:      BStrMove_X.inc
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
; Procedure:  BStrMove
; Purpose:    Move part of a BSTR. The ZTC is not appended automatically.
;             Source and destination strings may overlap.
; Arguments:  Arg1: -> Destination BSTR.
;             Arg2: -> Source BSTR.
;             Arg3: Character count.
; Return:     Nothing.

.code
align ALIGN_CODE
ProcName proc pDstBStr:POINTER, pSrcBStr:POINTER, dCharCount:DWORD
  ?mov ecx, pDstBStr
  ?mov edx, pSrcBStr
  ?mov eax, dCharCount
  ??mov eax, r8d
  sub xcx, sizeof(DWORD)
  sub xdx, sizeof(DWORD)
  lea eax, [sizeof(CHRW)*xax + sizeof(DWORD) + sizeof(CHRW)] ;Size field + characters + ZTC
  invoke $MemShift, xcx, xdx, eax
  ret
ProcName endp
