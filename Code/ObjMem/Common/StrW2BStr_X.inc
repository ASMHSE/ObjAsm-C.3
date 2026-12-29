; ==================================================================================================
; Title:      StrW2BStr_X.inc
; Author:     G. Friedrich
; Version:    C.1.1
; Notes:      Version C.1.0, October 2017
;               - Initial release.
;             Version C.1.1, December 2026
;               - SCL, SSE2 and AVX variants. The including file must define ProcName and
;                 SIMD_SUFFIX (_SCL, _SSE2 or _AVX). The called procedures use the same instruction
;                 set.
; ==================================================================================================


$StrSizeW textequ @CatStr(<StrSizeW>, %SIMD_SUFFIX)
$MemClone textequ @CatStr(<MemClone>, %SIMD_SUFFIX)

; --------------------------------------------------------------------------------------------------
; Procedure:  StrW2BStr
; Purpose:    Convert a WIDE string into a BSTR.
; Arguments:  Arg1: -> Destination BSTR buffer = Buffer address + sizeof(DWORD).
;             Arg2: -> Source WIDE string.
; Return:     eax = Number of BYTEs in the BSTR, including the ZTC.

.code
align ALIGN_CODE
ProcName proc pDstBStr:POINTER, pSrcStrW:POINTER
  invoke $StrSizeW, pSrcStrW
  mov xcx, pDstBStr
  lea edx, [eax - 2]                                    ;Size without the ZTC
  mov DWORD ptr [xcx - sizeof(DWORD)], edx              ;Store it
  invoke $MemClone, xcx, pSrcStrW, eax                  ;Copy the source string
  ret
ProcName endp
