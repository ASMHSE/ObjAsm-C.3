; ==================================================================================================
; Title:      StrDelete_TX.inc
; Author:     G. Friedrich
; Version:    C.1.1
; Notes:      Version C.1.0, December 2026
;               - Initial release.
;               - Character and bitness neutral code.
;               - The including file must define ProcName and SIMD_SUFFIX (_SCL, _SSE2 or _AVX2).
;               - The other procedures are called in the same variant. If there is no AVX2 variant,
;                 AVX.
;             Version C.1.1, December 2026
;               - AVX2: calls the new AVX2 variant of StrLength.
; ==================================================================================================

if TARGET_STR_TYPE eq STR_TYPE_WIDE
  $ChrSuffix textequ <W>
else
  $ChrSuffix textequ <A>
endif
ifidn SIMD_SUFFIX, <_AVX2>
  $LowSuffix textequ <_AVX>                             ;No AVX2 variant available
else
  $LowSuffix textequ SIMD_SUFFIX
endif
$StrLength textequ @CatStr(<StrLength>, %$ChrSuffix, %SIMD_SUFFIX)
$MemShift textequ @CatStr(<MemShift>, %$LowSuffix)

; --------------------------------------------------------------------------------------------------
; Procedure:  StrDeleteA_SCL / _SSE2 / _AVX2, StrDeleteW_SCL / _SSE2 / _AVX2
; Purpose:    Remove characters from a string.
; Arguments:  Arg1: -> String.
;             Arg2: Zero based index of the first character to remove. If it is beyond the end,
;                   nothing is removed.
;             Arg3: Number of characters to remove. -1 = all up to the end.
; Return:     eax = New string length in characters.


.code
align ALIGN_CODE
ProcName proc uses xbx xdi pString:POINTER, dStartChar:DWORD, dCharCount:DWORD
if TARGET_BITNESS eq 64
  mov pString, rcx
  mov dStartChar, edx
  mov dCharCount, r8d
endif
  invoke $StrLength, pString
  mov ebx, eax                                          ;ebx = string length
  mov ecx, eax
  mov edi, dStartChar
  sub ecx, edi                                          ;ecx = characters behind the start
  jbe @@Exit
  mov eax, dCharCount
  cmp eax, ecx
  cmova eax, ecx                                        ;eax = characters to remove
  sub ebx, eax                                          ;ebx = new length
  mov xdx, pString
  lea xdi, [xdx + sizeof(CHR)*xdi]                      ;xdi -> first character to remove
  lea xdx, [xdi + sizeof(CHR)*xax]
  neg eax
  add eax, ecx
  lea eax, [sizeof(CHR)*eax + sizeof(CHR)]              ;Tail including the ZTC
  invoke $MemShift, xdi, xdx, eax
@@Exit:
  mov eax, ebx
  ret
ProcName endp
