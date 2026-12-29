; ==================================================================================================
; Title:      BStrMid_X.inc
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
; Procedure:  BStrMid
; Purpose:    Extract a substring from a BSTR string.
; Arguments:  Arg1: -> Destination BSTR buffer.
;             Arg2: -> Source BSTR.
;             Arg3: Start character index. Index ranges [0 .. length-1].
;             Arg4: Character count.
; Return:     eax = String length.

.code
align ALIGN_CODE
ProcName proc uses xbx pDstBStr:POINTER, pSrcBStr:POINTER, dStartChar:DWORD, dCharCount:DWORD
  ?mov edx, pSrcBStr
  ?mov ecx, dStartChar
  ??mov ecx, r8d
  mov ebx, DWORD ptr [xdx - sizeof(DWORD)]
  shr ebx, 1                                            ;ebx = source length in characters
  .if ebx <= ecx
    xor ebx, ebx                                        ;Source too small => empty string
  .else
    sub ebx, ecx                                        ;ebx = available characters
    .if ebx > dCharCount
      mov ebx, dCharCount                               ;Clip to the requested count
    .endif
    add ebx, ebx                                        ;ebx = size in BYTEs
    lea xdx, [xdx + sizeof(CHRW)*xcx]                   ;xdx -> first source character
    invoke $MemShift, pDstBStr, xdx, ebx
  .endif
  mov xcx, pDstBStr
  mov DWORD ptr [xcx - sizeof(DWORD)], ebx              ;Set the size
  mov CHRW ptr [xcx + xbx], 0                           ;Set ZTC
  mov eax, ebx
  shr eax, 1                                            ;Return the character count
  ret
ProcName endp
