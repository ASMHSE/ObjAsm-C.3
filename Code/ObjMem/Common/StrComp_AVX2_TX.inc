; ==================================================================================================
; Title:      StrComp_AVX2_TX.inc
; Author:     G. Friedrich
; Version:    C.1.0
; Notes:      Version C.1.0, December 2026
;               - Initial release.
;               - Character and bitness neutral code.
;               - Used for StrComp, StrCComp, StrIComp and StrCIComp:
;                   COMP_LIMITED = TRUE: the number of characters is limited.
;                   COMP_NOCASE  = TRUE: no case sensitivity.
;               - The first characters are compared alone, since different strings mostly differ
;                 there. Then 32 BYTEs of both strings are compared at once.
;               - The return value is the difference of the first unequal characters, without case
;                 sensitivity that of the upper case characters.
;               - Page safe: the loads don't cross a page boundary. The 32 BYTEs in front of a page
;                 end are compared character by character.
; ==================================================================================================


if COMP_NOCASE
ifndef UPPER_BIAS_AVX2
.const
align 32
if TARGET_STR_TYPE eq STR_TYPE_WIDE
  UPPER_BIAS_AVX2 dw 16 dup(7FFFh - "z")                ;Maps "a".."z" to the 26 highest SWORDs
  UPPER_LIMIT_AVX2 dw 16 dup(7FFFh - 26)
  UPPER_DELTA_AVX2 dw 16 dup(0020h)
else
  UPPER_BIAS_AVX2 db 32 dup(7Fh - "z")                  ;Maps "a".."z" to the 26 highest SBYTEs
  UPPER_LIMIT_AVX2 db 32 dup(7Fh - 26)
  UPPER_DELTA_AVX2 db 32 dup(20h)
endif
endif
endif

if TARGET_STR_TYPE eq STR_TYPE_WIDE
  $vpcmpeq  textequ <vpcmpeqw>
  $vpcmpgt  textequ <vpcmpgtw>
  $vpadd    textequ <vpaddw>
else
  $vpcmpeq  textequ <vpcmpeqb>
  $vpcmpgt  textequ <vpcmpgtb>
  $vpadd    textequ <vpaddb>
endif

; --------------------------------------------------------------------------------------------------
; Procedure:  StrCompA_AVX2 / StrCompW_AVX2
; Purpose:    Compare 2 strings with case sensitivity.
; Arguments:  Arg1: -> String 1.
;             Arg2: -> String 2.
; Return:     If string 1 < string 2, then eax < 0.
;             If string 1 = string 2, then eax = 0.
;             If string 1 > string 2, then eax > 0.

; --------------------------------------------------------------------------------------------------
; Procedure:  StrCCompA_AVX2 / StrCCompW_AVX2
; Purpose:    Compare 2 strings with case sensitivity up to a maximal number of characters.
; Arguments:  Arg1: -> String 1.
;             Arg2: -> String 2.
;             Arg3: Maximal number of characters to compare. -1 = no limitation.
; Return:     If string 1 < string 2, then eax < 0.
;             If string 1 = string 2, then eax = 0.
;             If string 1 > string 2, then eax > 0.

; --------------------------------------------------------------------------------------------------
; Procedure:  StrICompA_AVX2 / StrICompW_AVX2
; Purpose:    Compare 2 strings without case sensitivity ("a".."z" = "A".."Z").
; Arguments:  Arg1: -> String 1.
;             Arg2: -> String 2.
; Return:     If string 1 < string 2, then eax < 0.
;             If string 1 = string 2, then eax = 0.
;             If string 1 > string 2, then eax > 0.

; --------------------------------------------------------------------------------------------------
; Procedure:  StrCICompA_AVX2 / StrCICompW_AVX2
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
  vpxor xmm0, xmm0, xmm0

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
  lea eax, [ecx + eax + PAGESIZE - 32]
  mov $Last, eax                                        ;-> last safe load of String1
  cmp ecx, eax
else
  lea r11d, [rcx + rdx]
  and eax, PAGESIZE - 1
  and r11d, PAGESIZE - 1
  cmp eax, r11d
  cmovb eax, r11d                                       ;eax = higher page offset of both strings
  neg rax
  lea r9, [rcx + rax + PAGESIZE - 32]                   ;r9 -> last safe load of String1
  cmp rcx, r9
endif
  ja @@Chars

align ALIGN_CODE
@@Block:
  vmovdqu ymm1, ymmword ptr [xcx]
  vmovdqu ymm2, ymmword ptr [xcx + xdx]
  $vpcmpeq ymm3, ymm1, ymm0                             ;ZTC
  $vpcmpeq ymm4, ymm1, ymm2                             ;Equal characters
  vpandn ymm4, ymm3, ymm4
  vpmovmskb eax, ymm4
  xor eax, -1
if COMP_NOCASE
  jnz @@Fold
else
  jnz @@Found
endif
@@NextBlock:
  add xcx, 32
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
  $vpadd ymm4, ymm1, ymmword ptr UPPER_BIAS_AVX2        ;Compare the upper case characters
  $vpadd ymm5, ymm2, ymmword ptr UPPER_BIAS_AVX2
  $vpcmpgt ymm4, ymm4, ymmword ptr UPPER_LIMIT_AVX2     ;All bits set where "a" <= char <= "z"
  $vpcmpgt ymm5, ymm5, ymmword ptr UPPER_LIMIT_AVX2
  vpand ymm4, ymm4, ymmword ptr UPPER_DELTA_AVX2
  vpand ymm5, ymm5, ymmword ptr UPPER_DELTA_AVX2
  vpxor ymm1, ymm1, ymm4                                ;Toggle BIT05 => upper case
  vpxor ymm2, ymm2, ymm5
  $vpcmpeq ymm1, ymm1, ymm2
  vpandn ymm1, ymm3, ymm1
  vpmovmskb eax, ymm1
  xor eax, -1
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
  vzeroupper                                            ;Avoid AVX-SSE transition penalties
@@Exit:
if TARGET_BITNESS eq 32
  ret $RetSize
else
  ret
endif

align ALIGN_CODE
@@Equal:
  xor eax, eax
  vzeroupper                                            ;Avoid AVX-SSE transition penalties
if TARGET_BITNESS eq 32
  ret $RetSize
else
  ret
endif

align ALIGN_CODE
@@Chars:                                                ;Compare the next 32 BYTEs one by one
if TARGET_BITNESS eq 32
  lea eax, [ecx + 32]
  mov $Last, eax
else
  lea r9, [rcx + 32]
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
  jnz @@Done
  ?mov edx, [esp + 8]                                   ;Only the case is different
  ??mov rdx, r10
  jmp @@NextChar
endif
if COMP_NOCASE
@@Done:
  vzeroupper                                            ;Avoid AVX-SSE transition penalties
if TARGET_BITNESS eq 32
  ret $RetSize
else
  ret
endif
endif
ProcName endp

OPTION PROC:DEFAULT
