; ==================================================================================================
; Title:      StrA2BStr_X.inc
; Author:     G. Friedrich
; Version:    C.1.1
; Notes:      Version C.1.0, October 2017
;               - Initial release.
;             Version C.1.1, December 2026
;               - SCL, SSE2 and AVX variants. The including file must define ProcName and
;                 SIMD_SUFFIX (_SCL, _SSE2 or _AVX). The called procedures use the same instruction
;                 set.
; ==================================================================================================


$StrSizeA textequ @CatStr(<StrSizeA>, %SIMD_SUFFIX)

; --------------------------------------------------------------------------------------------------
; Procedure:  StrA2BStr
; Purpose:    Convert a ANSI string into a BSTR.
; Arguments:  Arg1: -> Destination BSTR buffer = Buffer address + sizeof(DWORD).
;             Arg2: -> Source ANSI string.
; Return:     eax = Number of BYTEs in the BSTR, including the ZTC.

.code
align ALIGN_CODE
ProcName proc pDstBStr:POINTER, pSrcStrA:POINTER
  local dSize:DWORD

  invoke $StrSizeA, pSrcStrA
  mov dSize, eax
  invoke MultiByteToWideChar, CP_ACP, 0, pSrcStrA, dSize, pDstBStr, dSize
  add eax, eax                                          ;Get number of BYTEs
  mov xdx, pDstBStr
  lea ecx, [eax - sizeof(CHRW)]                         ;Subract ZTC space
  mov DWORD ptr [xdx - sizeof(DWORD)], ecx              ;Store BSTR storage
  ret
ProcName endp
