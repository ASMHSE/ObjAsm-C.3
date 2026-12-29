; ==================================================================================================
; Title:      BStrECat_X.inc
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


$BStrCat textequ @CatStr(<BStrCat>, %SIMD_SUFFIX)

; --------------------------------------------------------------------------------------------------
; Procedure:  BStrECat
; Purpose:    Append a BSTR to another and return the address of the ZTC.
;             BStrECat does not perform any length checking. The destination buffer must have room
;             for at least BStrLength(Destination) + BStrLength(Source) + 1 characters.
; Arguments:  Arg1: -> Destination BSTR buffer.
;             Arg2: -> Added BSTR.
; Return:     xax -> ZTC.

.code
align ALIGN_CODE
ProcName proc pDstBStr:POINTER, pSrcBStr:POINTER
  invoke $BStrCat, pDstBStr, pSrcBStr
  mov xcx, pDstBStr
  mov eax, DWORD ptr [xcx - sizeof(DWORD)]
  add xax, xcx                                          ;xax -> ZTC
  ret
ProcName endp
