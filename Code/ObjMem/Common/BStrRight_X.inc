; ==================================================================================================
; Title:      BStrRight_X.inc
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
; Procedure:  BStrRight
; Purpose:    Copy the right n characters from the source string into the destination BSTR, that
;             must have enough room for the new BSTR.
; Arguments:  Arg1: -> Destination BSTR buffer.
;             Arg2: -> Source BSTR.
;             Arg3: Character count.
; Return:     eax = Copied characters.

.code
align ALIGN_CODE
ProcName proc uses xbx pDstBStr:POINTER, pSrcBStr:POINTER, dCharCount:DWORD
  ?mov ecx, pDstBStr
  ?mov edx, pSrcBStr
  ?mov eax, dCharCount
  ??mov eax, r8d
  mov ebx, DWORD ptr [xdx - sizeof(DWORD)]
  add xdx, xbx                                          ;xdx -> ZTC of the source
  shr ebx, 1                                            ;ebx = source length in characters
  cmp ebx, eax
  cmova ebx, eax                                        ;ebx = min(length, dCharCount)
  add ebx, ebx                                          ;ebx = size in BYTEs
  sub xdx, xbx                                          ;xdx -> first character to copy
  invoke $MemShift, xcx, xdx, ebx                       ;May overlap => set size and ZTC later
  mov xcx, pDstBStr
  mov DWORD ptr [xcx - sizeof(DWORD)], ebx              ;Set the size
  mov CHRW ptr [xcx + xbx], 0                           ;Set ZTC
  mov eax, ebx
  shr eax, 1                                            ;Return the character count
  ret
ProcName endp
