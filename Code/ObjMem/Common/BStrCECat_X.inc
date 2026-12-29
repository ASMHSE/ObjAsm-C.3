; ==================================================================================================
; Title:      BStrCECat_X.inc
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


$BStrCCat textequ @CatStr(<BStrCCat>, %SIMD_SUFFIX)

; --------------------------------------------------------------------------------------------------
; Procedure:  BStrCECat
; Purpose:    Concatenate 2 BSTRs with length limitation and return the the address of the ZTC.
;             The destination string buffer should have at least enough room for the maximum number
;             of characters + 1.
; Arguments:  Arg1: -> Destination BSTR.
;             Arg2: -> Source BSTR.
;             Arg3: Maximal number of characters the destination string can hold excluding the ZTC.
; Return:     xax -> ZTC.

.code
align ALIGN_CODE
ProcName proc pDstBStr:POINTER, pSrcBStr:POINTER, dMaxChars:DWORD
  invoke $BStrCCat, pDstBStr, pSrcBStr, dMaxChars
  mov xcx, pDstBStr
  mov eax, DWORD ptr [xcx - sizeof(DWORD)]
  add xax, xcx                                          ;xax -> ZTC
  ret
ProcName endp
