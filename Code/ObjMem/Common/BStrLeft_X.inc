; ==================================================================================================
; Title:      BStrLeft_X.inc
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
; Procedure:  BStrLeft
; Purpose:    Extract the left n characters of the source BSTR.
; Arguments:  Arg1: -> Destination BSTR.
;             Arg2: -> Source BSTR.
;             Arg3: Number of characters to extract.
; Return:     eax = Number of copied characters, not including the ZTC.

.code
align ALIGN_CODE
ProcName proc uses xbx pDstBStr:POINTER, pSrcBStr:POINTER, dCharCount:DWORD
  ?mov ecx, pDstBStr
  ?mov edx, pSrcBStr
  ?mov eax, dCharCount
  ??mov eax, r8d
  mov ebx, DWORD ptr [xdx - sizeof(DWORD)]
  shr ebx, 1                                            ;ebx = source length in characters
  cmp ebx, eax
  cmova ebx, eax                                        ;ebx = min(length, dCharCount)
  add ebx, ebx                                          ;ebx = size in BYTEs
  .if xcx != xdx && ebx != 0
    invoke $MemShift, xcx, xdx, ebx
  .endif
  mov xcx, pDstBStr
  mov DWORD ptr [xcx - sizeof(DWORD)], ebx              ;Set the size
  mov CHRW ptr [xcx + xbx], 0                           ;Set ZTC
  mov eax, ebx
  shr eax, 1                                            ;Return the character count
  ret
ProcName endp
