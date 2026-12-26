; ==================================================================================================
; Title:      StrCNew_TX.inc
; Author:     G. Friedrich
; Version:    C.1.0
; Notes:      Version C.1.0, December 2026
;               - Initial release.
;               - Character and bitness neutral code.
;               - The including file must define ProcName and SIMD_SUFFIX (_SCL, _SSE2 or _AVX2).
;               - All called procedures use the same instruction set or, if they have no AVX2
;                 variant, AVX.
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
$StrCLength textequ @CatStr(<StrCLength>, %$ChrSuffix, %SIMD_SUFFIX)
$MemClone textequ @CatStr(<MemClone>, %$LowSuffix)

; --------------------------------------------------------------------------------------------------
; Procedure:  StrCNewA_SCL / _SSE2 / _AVX2, StrCNewW_SCL / _SSE2 / _AVX2
; Purpose:    Allocate a new copy of the source string with length limitation.
;             If the pointer to the source string is NULL, StrCNew returns NULL and doesn't allocate
;             any memory space. The allocated memory space is the limited length + ZTC.
; Arguments:  Arg1: -> Source string.
;             Arg2: Maximal character count.
; Return:     xax -> New string copy or NULL if failed.

.code
align ALIGN_CODE
ProcName proc uses xbx xdi xsi pString:POINTER, dMaxChars:DWORD
  if TARGET_BITNESS eq 32
    mov eax, pString                                    ;eax -> String
    mov edx, dMaxChars
  else
    mov rax, rcx                                        ;rax -> String
  endif
  test xax, xax                                         ;Is NULL => fail
  jz @F
  mov xsi, xax                                          ;xsi -> String
  invoke $StrCLength, xax, edx
  mov ebx, eax                                          ;ebx = number of characters
  invoke StrAlloc, eax
  test xax, xax
  jz @F                                                 ;Allocation failed
  if TARGET_STR_TYPE eq STR_TYPE_WIDE
    add ebx, ebx                                        ;Characters => BYTEs
  endif
  mov xdi, xax
  m2z CHR ptr [xdi + xbx]                               ;Set ZTC
  invoke $MemClone, xdi, xsi, ebx                       ;Copy the source string
  mov xax, xdi
@@:
  ret
ProcName endp
