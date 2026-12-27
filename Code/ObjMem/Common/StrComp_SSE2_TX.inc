; ==================================================================================================
; Title:      StrComp_SSE2_TX.inc
; Author:     G. Friedrich
; Version:    C.1.0
; Notes:      Version C.1.0, December 2026
;               - Initial release.
;               - Character and bitness neutral code.
;               - Used for StrComp, StrCComp, StrIComp and StrCIComp:
;                   COMP_LIMITED = TRUE: the number of characters is limited.
;                   COMP_NOCASE  = TRUE: no case sensitivity.
;               - The first characters are compared alone, since different strings mostly differ
;                 there. Then 16 BYTEs of both strings are compared at once.
;               - The return value is the difference of the first unequal characters, without case
;                 sensitivity that of the upper case characters.
;               - Page safe: the loads don't cross a page boundary. The 16 BYTEs in front of a page
;                 end are compared character by character.
; ==================================================================================================


if COMP_NOCASE
ifndef UPPER_BIAS_SSE2
.const
align 16
if TARGET_STR_TYPE eq STR_TYPE_WIDE
  UPPER_BIAS_SSE2 dw 8 dup(7FFFh - "z")                 ;Maps "a".."z" to the 26 highest SWORDs
  UPPER_LIMIT_SSE2 dw 8 dup(7FFFh - 26)
  UPPER_DELTA_SSE2 dw 8 dup(0020h)
else
  UPPER_BIAS_SSE2 db 16 dup(7Fh - "z")                  ;Maps "a".."z" to the 26 highest SBYTEs
  UPPER_LIMIT_SSE2 db 16 dup(7Fh - 26)
  UPPER_DELTA_SSE2 db 16 dup(20h)
endif
endif
endif

if TARGET_STR_TYPE eq STR_TYPE_WIDE
  $pcmpeq  textequ <pcmpeqw>
  $pcmpgt  textequ <pcmpgtw>
  $padd    textequ <paddw>
else
  $pcmpeq  textequ <pcmpeqb>
  $pcmpgt  textequ <pcmpgtb>
  $padd    textequ <paddb>
endif

; --------------------------------------------------------------------------------------------------
; Procedure:  StrCompA_SSE2 / StrCompW_SSE2
; Purpose:    Compare 2 strings with case sensitivity.
; Arguments:  Arg1: -> String 1.
;             Arg2: -> String 2.
; Return:     If string 1 < string 2, then eax < 0.
;             If string 1 = string 2, then eax = 0.
;             If string 1 > string 2, then eax > 0.

; --------------------------------------------------------------------------------------------------
; Procedure:  StrCCompA_SSE2 / StrCCompW_SSE2
; Purpose:    Compare 2 strings with case sensitivity up to a maximal number of characters.
; Arguments:  Arg1: -> String 1.
;             Arg2: -> String 2.
;             Arg3: Maximal number of characters to compare. -1 = no limitation.
; Return:     If string 1 < string 2, then eax < 0.
;             If string 1 = string 2, then eax = 0.
;             If string 1 > string 2, then eax > 0.

; --------------------------------------------------------------------------------------------------
; Procedure:  StrICompA_SSE2 / StrICompW_SSE2
; Purpose:    Compare 2 strings without case sensitivity ("a".."z" = "A".."Z").
; Arguments:  Arg1: -> String 1.
;             Arg2: -> String 2.
; Return:     If string 1 < string 2, then eax < 0.
;             If string 1 = string 2, then eax = 0.
;             If string 1 > string 2, then eax > 0.

; --------------------------------------------------------------------------------------------------
; Procedure:  StrCICompA_SSE2 / StrCICompW_SSE2
; Purpose:    Compare 2 strings without case sensitivity ("a".."z" = "A".."Z") up to a
;             maximal number of characters.
; Arguments:  Arg1: -> String 1.
;             Arg2: -> String 2.
;             Arg3: Maximal number of characters to compare. -1 = no limitation.
; Return:     If string 1 < string 2, then eax < 0.
;             If string 1 = string 2, then eax = 0.
;             If string 1 > string 2, then eax > 0.

if COMP_LIMITED
  $RetSize = 12
else
  $RetSize = 8
endif

OPTION PROC:NONE

.code
align ALIGN_CODE
if COMP_LIMITED
ProcName proc pString1:POINTER, pString2:POINTER, dMaxChars:DWORD
else
ProcName proc pString1:POINTER, pString2:POINTER
endif
if TARGET_BITNESS eq 32
  mov ecx, [esp + 4]                                    ;ecx -> String1
  mov edx, [esp + 8]                                    ;edx -> String2
  $Last textequ <[esp + 4]>
  $End  textequ <[esp + 12]>
else
  $Last textequ <r9>
  $End  textequ <r8>
endif
if COMP_LIMITED
if TARGET_BITNESS eq 32
  mov eax, [esp + 12]                                   ;eax = dMaxChars
  test eax, eax
  jz @@Exit
  if TARGET_STR_TYPE eq STR_TYPE_WIDE
    add eax, eax
    jnc @F
    mov eax, -1                                         ;Limit to FFFFFFFFh on overflow
@@:
  endif
  add eax, ecx
  jnc @F
  mov eax, -1
@@:
  mov [esp + 12], eax                                   ;Replace dMaxChars by the end address
else
  mov eax, r8d                                          ;Clear the upper DWORD
  test eax, eax
  jz @@Exit
  lea r8, [rcx + sizeof(CHR)*rax]                       ;r8 -> end = first BYTE beyond the limit
endif
endif
  movzx eax, CHR ptr [xcx]
  ??mov r10, rdx
  movzx edx, CHR ptr [xdx]
if COMP_NOCASE
  sub eax, "a"                                          ;Both characters are reduced by "a",
  sub edx, "a"                                          ;  so the difference doesn't change
  cmp eax, 26
  jae @F
  sub eax, 20h                                          ;"a".."z" => "A".."Z"
@@:
  cmp edx, 26
  jae @F
  sub edx, 20h
@@:
endif
  sub eax, edx
  jnz @@Exit                                            ;The first characters are different
if TARGET_BITNESS eq 32
  mov edx, [esp + 8]
  sub edx, ecx                                          ;edx = distance between the strings
  mov [esp + 8], edx
else
  sub r10, rcx                                          ;r10 = distance between the strings
  mov rdx, r10
endif
  pxor xmm0, xmm0

@@Page:                                                 ;Calculate how far the loads are safe
  mov eax, ecx
if TARGET_BITNESS eq 32
  add edx, ecx
  and eax, PAGESIZE - 1
  and edx, PAGESIZE - 1
  cmp eax, edx
  cmovb eax, edx                                        ;eax = higher page offset of both strings
  mov edx, [esp + 8]
  neg eax
  lea eax, [ecx + eax + PAGESIZE - 16]
  mov $Last, eax                                        ;-> last safe load of String1
  cmp ecx, eax
else
  lea r11d, [rcx + rdx]
  and eax, PAGESIZE - 1
  and r11d, PAGESIZE - 1
  cmp eax, r11d
  cmovb eax, r11d                                       ;eax = higher page offset of both strings
  neg rax
  lea r9, [rcx + rax + PAGESIZE - 16]                   ;r9 -> last safe load of String1
  cmp rcx, r9
endif
  ja @@Chars

align ALIGN_CODE
@@Block:
  movdqu xmm1, xmmword ptr [xcx]
  movdqu xmm2, xmmword ptr [xcx + xdx]
  movdqa xmm3, xmm0
  movdqa xmm4, xmm1
  $pcmpeq xmm3, xmm1                                    ;ZTC
  $pcmpeq xmm4, xmm2                                    ;Equal characters
  movdqa xmm5, xmm3
  pandn xmm5, xmm4
  pmovmskb eax, xmm5
  xor eax, 0FFFFh
if COMP_NOCASE
  jnz @@Fold
else
  jnz @@Found
endif
@@NextBlock:
  add xcx, 16
if COMP_LIMITED
  cmp xcx, $End
  jae @@Equal                                           ;Limit reached
endif
  cmp xcx, $Last
  jbe @@Block
  jmp @@Page

if COMP_NOCASE
align ALIGN_CODE
@@Fold:
  movdqa xmm4, xmm1                                     ;Compare the upper case characters
  movdqa xmm5, xmm2
  $padd xmm4, xmmword ptr UPPER_BIAS_SSE2
  $padd xmm5, xmmword ptr UPPER_BIAS_SSE2
  $pcmpgt xmm4, xmmword ptr UPPER_LIMIT_SSE2            ;All bits set where "a" <= char <= "z"
  $pcmpgt xmm5, xmmword ptr UPPER_LIMIT_SSE2
  pand xmm4, xmmword ptr UPPER_DELTA_SSE2
  pand xmm5, xmmword ptr UPPER_DELTA_SSE2
  pxor xmm1, xmm4                                       ;Toggle BIT05 => upper case
  pxor xmm2, xmm5
  $pcmpeq xmm1, xmm2
  pandn xmm3, xmm1
  pmovmskb eax, xmm3
  xor eax, 0FFFFh
  jz @@NextBlock
endif
@@Found:
  bsf eax, eax
  add xcx, xax                                          ;xcx -> first difference or ZTC
if COMP_LIMITED
  cmp xcx, $End
  jae @@Equal                                           ;It is beyond the limit
endif
  movzx eax, CHR ptr [xcx]
@@Different:
  movzx edx, CHR ptr [xcx + xdx]
if COMP_NOCASE
  sub eax, "a"                                          ;Both characters are reduced by "a",
  sub edx, "a"                                          ;  so the difference doesn't change
  cmp eax, 26
  jae @F
  sub eax, 20h                                          ;"a".."z" => "A".."Z"
@@:
  cmp edx, 26
  jae @F
  sub edx, 20h
@@:
endif
  sub eax, edx
@@Exit:
if TARGET_BITNESS eq 32
  ret $RetSize
else
  ret
endif

align ALIGN_CODE
@@Equal:
  xor eax, eax
if TARGET_BITNESS eq 32
  ret $RetSize
else
  ret
endif

align ALIGN_CODE
@@Chars:                                                ;Compare the next 16 BYTEs one by one
if TARGET_BITNESS eq 32
  lea eax, [ecx + 16]
  mov $Last, eax
else
  lea r9, [rcx + 16]
endif
@@Char:
  movzx eax, CHR ptr [xcx]
  cmp $ChrReg(rax), CHR ptr [xcx + xdx]
if COMP_NOCASE
  jne @@CharFold
else
  jne @@Different
endif
  test eax, eax
  jz @@Equal                                            ;Both strings end here
@@NextChar:
  add xcx, sizeof(CHR)
if COMP_LIMITED
  cmp xcx, $End
  jae @@Equal                                           ;Limit reached
endif
  cmp xcx, $Last
  jb @@Char
  jmp @@Page

if COMP_NOCASE
@@CharFold:
  movzx edx, CHR ptr [xcx + xdx]
  sub eax, "a"                                          ;Both characters are reduced by "a",
  sub edx, "a"                                          ;  so the difference doesn't change
  cmp eax, 26
  jae @F
  sub eax, 20h                                          ;"a".."z" => "A".."Z"
@@:
  cmp edx, 26
  jae @F
  sub edx, 20h
@@:
  sub eax, edx
  jnz @@Exit
  ?mov edx, [esp + 8]                                   ;Only the case is different
  ??mov rdx, r10
  jmp @@NextChar
endif
ProcName endp

OPTION PROC:DEFAULT
