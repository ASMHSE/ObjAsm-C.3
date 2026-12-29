; ==================================================================================================
; Title:      BStrCECopy_X.inc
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
; Procedure:  BStrCECopy
; Purpose:    Copy the source BSTR with length limitation and return the address of the ZTC.
;             The destination buffer should hold the maximum number of characters + 1.
; Arguments:  Arg1: -> Destination BSTR.
;             Arg2: -> Source BSTR.
;             Arg3: Maximal number of characters the destination string can hold excluding the ZTC.
; Return:     xax -> ZTC.

.code
align ALIGN_CODE
ProcName proc uses xbx pDstBStr:POINTER, pSrcBStr:POINTER, dMaxChars:DWORD
  ?mov ecx, pDstBStr
  ?mov edx, pSrcBStr
  ?mov eax, dMaxChars
  ??mov eax, r8d
  shl eax, 1                                            ;eax = dMaxChars in BYTEs
  cmp eax, DWORD ptr [xdx - sizeof(DWORD)]
  cmova eax, DWORD ptr [xdx - sizeof(DWORD)]            ;eax = BYTEs to copy
  lea xbx, [xcx + xax]                                  ;xbx -> ZTC of the destination
  mov DWORD ptr [xcx - sizeof(DWORD)], eax              ;Set the size
  invoke $MemClone, xcx, xdx, eax
  mov CHRW ptr [xbx], 0                                 ;Set ZTC
  mov xax, xbx
  ret
ProcName endp
