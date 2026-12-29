; ==================================================================================================
; Title:      BStrTrim_X.inc
; Author:     G. Friedrich
; Version:    C.1.1
; Notes:      Version C.1.0, December 2026
;               - Initial release.
;               - Replaces the separate 32 and 64 bit versions.
;               - Bitness neutral code.
;             Version C.1.1, December 2026
;               - SCL, SSE2 and AVX2 variants. The including file must define ProcName, SIMD_SUFFIX
;                 (_SCL, _SSE2 or _AVX2) and TRIM_SIDE (L, R or LR).
; ==================================================================================================


$TrimProc textequ @CatStr(<Str>, %TRIM_SIDE, <TrimW>, %SIMD_SUFFIX)

; --------------------------------------------------------------------------------------------------
; Procedure:  BStrLTrim / BStrRTrim / BStrLRTrim
; Purpose:    Trim blank characters and tabs from the beginning and/or the end of a BSTR.
;             Source and destination strings may overlap.
; Arguments:  Arg1: -> Destination BSTR buffer.
;             Arg2: -> Source BSTR.
; Return:     eax = Length of the destination BSTR in characters.

.code
align ALIGN_CODE
ProcName proc pDstBStr:POINTER, pSrcBStr:POINTER
  invoke $TrimProc, pDstBStr, pSrcBStr                  ;eax = new length in characters
  mov xcx, pDstBStr
  lea edx, [sizeof(CHRW)*xax]
  mov DWORD ptr [xcx - sizeof(DWORD)], edx              ;Set the size
  ret
ProcName endp
