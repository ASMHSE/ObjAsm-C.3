; ==================================================================================================
; Title:      BStrCat_X.inc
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


$MemClone textequ @CatStr(<MemClone>, %SIMD_SUFFIX)

; --------------------------------------------------------------------------------------------------
; Procedure:  BStrCat
; Purpose:    Concatenate 2 BSTRs.
; Arguments:  Arg1: Destination BSTR.
;             Arg2: Source BSTR.
; Return:     Nothing.

.code
align ALIGN_CODE
ProcName proc pDstBStr:POINTER, pSrcBStr:POINTER
  ?mov ecx, pDstBStr
  ?mov edx, pSrcBStr
  mov eax, DWORD ptr [xcx - sizeof(DWORD)]              ;eax = destination size in BYTEs
  mov edx, DWORD ptr [xdx - sizeof(DWORD)]              ;edx = source size in BYTEs
  add DWORD ptr [xcx - sizeof(DWORD)], edx              ;Set the new size
  add xcx, xax                                          ;xcx -> ZTC of the destination
  lea eax, [xdx + sizeof(CHRW)]                         ;Include the ZTC
  invoke $MemClone, xcx, pSrcBStr, eax
  ret
ProcName endp
