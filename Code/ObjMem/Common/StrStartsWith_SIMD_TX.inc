; ==================================================================================================
; Title:      StrStartsWith_SIMD_TX.inc
; Author:     G. Friedrich
; Version:    C.1.0
; Notes:      Version C.1.0, December 2026
;               - Initial release.
;               - Character and bitness neutral code.
;               - The including file must define ProcName and SIMD_SUFFIX (_SSE2 or _AVX2).
;               - The first character is compared alone, since most of the different strings
;                 differ there.
;               - Page safe: a block is only loaded if it does not cross a page boundary in any of
;                 the 2 strings, otherwise a single character is compared.
; ==================================================================================================

% include &ObjMemPath&Common\StrMacros_X.inc

; --------------------------------------------------------------------------------------------------
; Procedure:  StrStartsWithA_SCL / _SSE2 / _AVX2, StrStartsWithW_SCL / _SSE2 / _AVX2
; Purpose:    Compare the beginning of a string with case sensitivity.
; Arguments:  Arg1: -> Analyzed string.
;             Arg2: -> Prefix string.
; Return:     eax = TRUE if the beginning matches, otherwise FALSE. An empty prefix always matches.

OPTION PROC:NONE

.code
align ALIGN_CODE
ProcName proc pString:POINTER, pPrefix:POINTER
  ?mov ecx, [esp + 4]                                   ;xcx -> String
  ?mov edx, [esp + 8]                                   ;xdx -> Prefix
  sub xcx, xdx                                          ;xcx = distance between the strings
  movzx eax, CHR ptr [xdx]
  test eax, eax
  jz @@True                                             ;End of the prefix
  cmp $ChrReg(eax), CHR ptr [xcx + xdx]
  jne @@False
  $$vZero 0

align ALIGN_CODE
@@Next:
  mov eax, edx
  and eax, PAGESIZE - 1
  cmp eax, PAGESIZE - SIMD_BYTES
  ja @@Char
  lea eax, [ecx + edx]
  and eax, PAGESIZE - 1
  cmp eax, PAGESIZE - SIMD_BYTES
  ja @@Char
  $$vLoadU 1, <$Vec ptr [xdx]>
  $$vLoadU 2, <$Vec ptr [xcx + xdx]>
  $$vEq 2, $V1                                          ;Equal characters
  $$vEq 1, $V0                                          ;ZTC of the prefix
  $$vAndN 1, $V2                                        ;Equal characters in front of the ZTC
  $$vMask eax, 1
if SIMD_BYTES eq 32
  not eax
  test eax, eax
else
  xor eax, 0FFFFh
endif
  jnz @@Found
  add xdx, SIMD_BYTES
  jmp @@Next

@@Found:
  bsf eax, eax                                          ;First difference or ZTC of the prefix
  cmp CHR ptr [xdx + xax], 0
  $$vEnd
  mov eax, 0                                            ;Flags are not changed
  sete al
if TARGET_BITNESS eq 32
  ret 8
else
  ret
endif

align ALIGN_CODE
@@Char:
  movzx eax, CHR ptr [xdx]
  test eax, eax
  jz @@TrueEnd                                             ;End of the prefix
  cmp $ChrReg(eax), CHR ptr [xcx + xdx]
  jne @@FalseEnd
  add xdx, sizeof(CHR)
  jmp @@Next

@@TrueEnd:
  $$vEnd
@@True:
  mov eax, TRUE
if TARGET_BITNESS eq 32
  ret 8
else
  ret
endif
@@FalseEnd:
  $$vEnd
@@False:
  xor eax, eax
if TARGET_BITNESS eq 32
  ret 8
else
  ret
endif
ProcName endp

OPTION PROC:DEFAULT
