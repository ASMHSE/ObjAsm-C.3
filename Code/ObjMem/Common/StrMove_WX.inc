; ==================================================================================================
; Title:      StrMove_WX.inc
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
; Procedure:  StrMoveW
; Purpose:    Move part of a WIDE string. The ZTC is NOT appended automatically.
;             Source and destination strings may overlap.
; Arguments:  Arg1: -> Destination buffer.
;             Arg2: -> Source WIDE string.
;             Arg3: Character count.
; Return:     Nothing.

.code
align ALIGN_CODE
ProcName proc pDstStringW:POINTER, pSrcStringW:POINTER, dCharCount:DWORD
  ?mov ecx, pDstStringW
  ?mov edx, pSrcStringW
  ?mov eax, dCharCount
  ??mov eax, r8d
  add eax, eax                                          ;Convert to BYTEs
  invoke $MemShift, xcx, xdx, eax
  ret
ProcName endp
