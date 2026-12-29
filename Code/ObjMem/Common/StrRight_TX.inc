; ==================================================================================================
; Title:      StrRight_TX.inc
; Author:     G. Friedrich
; Version:    C.1.1
; Notes:      Version C.1.0, December 2026
;               - Initial release.
;               - Replaces the separate 32 and 64 bit versions.
;               - Character and bitness neutral code.
;             Version C.1.1, December 2026
;               - SCL, SSE2 and AVX variants. The including file must define ProcName and
;                 SIMD_SUFFIX (_SCL, _SSE2 or _AVX). The called procedures use the same instruction
;                 set.
; ==================================================================================================


$StrLength textequ @CatStr(<StrLength>, %TARGET_STR_AFFIX, %SIMD_SUFFIX)
$MemShift textequ @CatStr(<MemShift>, %SIMD_SUFFIX)

; --------------------------------------------------------------------------------------------------
; Procedure:  StrRightA / StrRightW
; Purpose:    Copy the right n characters from the source string into the destination buffer.
; Arguments:  Arg1: -> Destination character buffer.
;             Arg2: -> Source string.
;             Arg3: Character count.
; Return:     eax = Number of characters.

.code
align ALIGN_CODE
ProcName proc uses xbx pBuffer:POINTER, pSrcString:POINTER, dCharCount:DWORD
  invoke $StrLength, pSrcString
  mov ebx, dCharCount
  cmp ebx, eax
  cmova ebx, eax                                        ;ebx = min(length, dCharCount)
  sub eax, ebx                                          ;eax = characters to skip
  mov xdx, pSrcString
  lea xdx, [xdx + sizeof(CHR)*xax]                      ;xdx -> first character to copy
  mov eax, ebx
if TARGET_STR_TYPE eq STR_TYPE_WIDE
  add eax, eax                                          ;Convert to BYTEs
endif
  invoke $MemShift, pBuffer, xdx, eax
  mov eax, ebx                                          ;Return the number of copied characters
  mov xdx, pBuffer
  m2z CHR ptr [xdx + sizeof(CHR)*xax]                   ;Set ZTC
  ret
ProcName endp
