; ==================================================================================================
; Title:      StrIStartsWith_SCL_TX.inc
; Author:     G. Friedrich
; Version:    C.1.0
; Notes:      Version C.1.0, December 2026
;               - Initial release.
;               - Character and bitness neutral code.
;               - Compares character by character up to the first difference.
; ==================================================================================================

; --------------------------------------------------------------------------------------------------
; Procedure:  StrIStartsWithA_SCL / _SSE2 / _AVX2, StrIStartsWithW_SCL / _SSE2 / _AVX2
; Purpose:    Compare the beginning of a string without case sensitivity.
;             Only the letters "A".."Z" and "a".."z" are compared without case sensitivity.
; Arguments:  Arg1: -> Analyzed string.
;             Arg2: -> Prefix string.
; Return:     eax = TRUE if the beginning matches, otherwise FALSE. An empty prefix always matches.

.code
align ALIGN_CODE
ProcName proc uses xsi xdi pString:POINTER, pPrefix:POINTER
if TARGET_BITNESS eq 32
  mov esi, pString
  mov edi, pPrefix
else
  mov rsi, rcx
  mov rdi, rdx
endif

align ALIGN_CODE
@@Next:
  movzx eax, CHR ptr [xdi]
  test eax, eax
  jz @@True                                             ;End of the prefix
  movzx ecx, CHR ptr [xsi]
  cmp ecx, eax
  je @@Same
  xor ecx, eax
  cmp ecx, 20h                                          ;Only the case bit may be different
  jne @@False
  or eax, 20h
  sub eax, "a"
  cmp eax, 26
  jae @@False                                           ;Not a letter
@@Same:
  add xsi, sizeof(CHR)
  add xdi, sizeof(CHR)
  jmp @@Next

@@True:
  mov eax, TRUE
  ret
@@False:
  xor eax, eax
  ret
ProcName endp
