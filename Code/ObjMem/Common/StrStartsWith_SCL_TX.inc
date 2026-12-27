; ==================================================================================================
; Title:      StrStartsWith_SCL_TX.inc
; Author:     G. Friedrich
; Version:    C.1.0
; Notes:      Version C.1.0, December 2026
;               - Initial release.
;               - Character and bitness neutral code.
;               - Page safe: characters behind the first difference are not read.
; ==================================================================================================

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

align ALIGN_CODE
@@Next:
repeat 3
  movzx eax, CHR ptr [xdx]
  test eax, eax
  jz @@True                                             ;End of the prefix
  cmp $ChrReg(eax), CHR ptr [xcx + xdx]
  jne @@False
  add xdx, sizeof(CHR)
endm
  movzx eax, CHR ptr [xdx]
  test eax, eax
  jz @@True                                             ;End of the prefix
  cmp $ChrReg(eax), CHR ptr [xcx + xdx]
  jne @@False
  add xdx, sizeof(CHR)
  jmp @@Next

@@True:
  mov eax, TRUE
if TARGET_BITNESS eq 32
  ret 8
else
  ret
endif
@@False:
  xor eax, eax
if TARGET_BITNESS eq 32
  ret 8
else
  ret
endif
ProcName endp

OPTION PROC:DEFAULT
