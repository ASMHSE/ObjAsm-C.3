; ==================================================================================================
; Title:      StrIStartsWith_SIMD_TX.inc
; Author:     G. Friedrich
; Version:    C.1.0
; Notes:      Version C.1.0, December 2026
;               - Initial release.
;               - Character and bitness neutral code.
;               - The including file must define ProcName and SIMD_SUFFIX (_SSE2 or _AVX2).
;               - Page safe: a block is only loaded if it does not cross a page boundary in any of
;                 the 2 strings, otherwise a single character is compared.
; ==================================================================================================

% include &ObjMemPath&Common\StrMacros_X.inc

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
  mov eax, 20h
  $$vSplat 1, eax                                       ;Case bit
if TARGET_STR_TYPE eq STR_TYPE_WIDE
  mov eax, 7FFFh - "z"
  $$vSplat 2, eax                                       ;"a".."z" => highest signed values
  mov eax, 7FFFh - 26
else
  mov eax, 7Fh - "z"
  $$vSplat 2, eax                                       ;"a".."z" => highest signed values
  mov eax, 7Fh - 26
endif
  $$vSplat 3, eax
  $$vZero 0

align ALIGN_CODE
@@Next:
  mov eax, esi
  and eax, PAGESIZE - 1
  cmp eax, PAGESIZE - SIMD_BYTES
  ja @@Char
  mov eax, edi
  and eax, PAGESIZE - 1
  cmp eax, PAGESIZE - SIMD_BYTES
  ja @@Char
  $$vLoadU 4, <$Vec ptr [xdi]>
  $$vLoadU 5, <$Vec ptr [xsi]>
  $$vXor 5, $V4                                         ;Differences
  $$vOr 4, $V1
  $$vAdd 4, $V2
  $$vGt 4, $V3                                          ;All bits set where the prefix has a letter
  $$vAnd 4, $V1
  $$vAndN 4, $V5                                        ;Ignore the case bit of these characters
  $$vEq 4, $V0
  $$vMask eax, 4
  $$vLoadU 5, <$Vec ptr [xdi]>
  $$vEq 5, $V0
  $$vMask ecx, 5                                        ;End of the prefix
if SIMD_BYTES eq 32
  not eax                                               ;Different characters
else
  xor eax, 0FFFFh
endif
  test ecx, ecx
  jnz @@Last
  test eax, eax
  jnz @@False
  add xsi, SIMD_BYTES
  add xdi, SIMD_BYTES
  jmp @@Next

@@Last:
  lea edx, [ecx - 1]
  not ecx
  and edx, ecx                                          ;BYTEs in front of the ZTC
  test eax, edx
  jnz @@False
@@True:
  $$vEnd
  mov eax, TRUE
  ret
@@False:
  $$vEnd
  xor eax, eax
  ret

@@Char:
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
ProcName endp
