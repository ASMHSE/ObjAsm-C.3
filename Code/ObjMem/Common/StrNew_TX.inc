; ==================================================================================================
; Title:      StrNew_TX.inc
; Author:     G. Friedrich
; Version:    C.1.0
; Notes:      Version C.1.0, December 2026
;               - Initial release.
;               - Character and bitness neutral code.
;               - The including file must define ProcName and SIMD_SUFFIX (_SCL, _SSE2 or _AVX).
;               - All called procedures use the same instruction set.
; ==================================================================================================


if TARGET_STR_TYPE eq STR_TYPE_WIDE
  $ChrSuffix textequ <W>
else
  $ChrSuffix textequ <A>
endif
$StrSize textequ @CatStr(<StrSize>, %$ChrSuffix, %SIMD_SUFFIX)
$MemClone textequ @CatStr(<MemClone>, %SIMD_SUFFIX)

; --------------------------------------------------------------------------------------------------
; Procedure:  StrNewA_SCL / _SSE2 / _AVX, StrNewW_SCL / _SSE2 / _AVX
; Purpose:    Allocate a new copy of the source string.
;             If the pointer to the source string is NULL, StrNew returns NULL and doesn't allocate
;             any memory space. Otherwise, StrNew makes a duplicate of the source string.
;             The allocated memory space is Length(String) + ZTC.
; Arguments:  Arg1: -> Source string.
; Return:     xax -> New string copy or NULL if failed.

.code
align ALIGN_CODE
ProcName proc uses xbx xdi xsi pString:POINTER
  if TARGET_BITNESS eq 32
    mov eax, pString                                    ;eax -> String
  else
    mov rax, rcx                                        ;rax -> String
  endif
  test xax, xax                                         ;Is NULL => fail
  jz @F
  mov xsi, xax                                          ;xsi -> String
  invoke $StrSize, xax
  mov ebx, eax                                          ;ebx = size including the ZTC
  sub eax, sizeof(CHR)
  if TARGET_STR_TYPE eq STR_TYPE_WIDE
    shr eax, 1                                          ;eax = number of characters
  endif
  invoke StrAlloc, eax
  test xax, xax                                         ;Check allocation
  jz @F                                                 ;Allocation failed
  mov xdi, xax
  invoke $MemClone, xdi, xsi, ebx                       ;Copy the source string
  mov xax, xdi
@@:
  ret
ProcName endp
