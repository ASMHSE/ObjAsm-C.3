; ==================================================================================================
; Title:      StrComp_SCL_TX.inc
; Author:     G. Friedrich
; Version:    C.1.0
; Notes:      Version C.1.0, December 2026
;               - Initial release.
;               - Character and bitness neutral code.
;               - Used for StrComp, StrCComp, StrIComp and StrCIComp:
;                   COMP_LIMITED = TRUE: the number of characters is limited.
;                   COMP_NOCASE  = TRUE: no case sensitivity.
;               - The return value is the difference of the first unequal characters, without case
;                 sensitivity that of the upper case characters.
;               - Page safe: characters behind the first difference, the ZTC or the limit are not
;                 read.
; ==================================================================================================


; --------------------------------------------------------------------------------------------------
; Procedure:  StrCompA_SCL / StrCompW_SCL
; Purpose:    Compare 2 strings with case sensitivity.
; Arguments:  Arg1: -> String 1.
;             Arg2: -> String 2.
; Return:     If string 1 < string 2, then eax < 0.
;             If string 1 = string 2, then eax = 0.
;             If string 1 > string 2, then eax > 0.

; --------------------------------------------------------------------------------------------------
; Procedure:  StrCCompA_SCL / StrCCompW_SCL
; Purpose:    Compare 2 strings with case sensitivity up to a maximal number of characters.
; Arguments:  Arg1: -> String 1.
;             Arg2: -> String 2.
;             Arg3: Maximal number of characters to compare. -1 = no limitation.
; Return:     If string 1 < string 2, then eax < 0.
;             If string 1 = string 2, then eax = 0.
;             If string 1 > string 2, then eax > 0.

; --------------------------------------------------------------------------------------------------
; Procedure:  StrICompA_SCL / StrICompW_SCL
; Purpose:    Compare 2 strings without case sensitivity ("a".."z" = "A".."Z").
; Arguments:  Arg1: -> String 1.
;             Arg2: -> String 2.
; Return:     If string 1 < string 2, then eax < 0.
;             If string 1 = string 2, then eax = 0.
;             If string 1 > string 2, then eax > 0.

; --------------------------------------------------------------------------------------------------
; Procedure:  StrCICompA_SCL / StrCICompW_SCL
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
  $Chr2 textequ <edx>
else
  $Chr2 textequ <r9d>
endif
if COMP_LIMITED
if TARGET_BITNESS eq 32
  mov eax, [esp + 12]                                   ;eax = dMaxChars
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
  $End textequ <[esp + 12]>
else
  mov r8d, r8d                                          ;Clear the upper DWORD
  lea r8, [rcx + sizeof(CHR)*r8]                        ;r8 -> end = first BYTE beyond the limit
  $End textequ <r8>
endif
endif
  sub xdx, xcx                                          ;xdx = distance between the strings
if COMP_LIMITED
  cmp xcx, $End
  jae @@Equal                                           ;dMaxChars = 0
endif

align ALIGN_CODE
@@Char:
  movzx eax, CHR ptr [xcx]
  cmp $ChrReg(rax), CHR ptr [xcx + xdx]
  jne @@Different
@@Next:
  add xcx, sizeof(CHR)
if COMP_LIMITED
  test eax, eax
  jz @@Equal                                            ;Both strings end here
  cmp xcx, $End
  jb @@Char
@@Equal:
  xor eax, eax
else
  test eax, eax
  jnz @@Char                                            ;Exit with eax = 0 if both strings end here
endif
@@Exit:
if TARGET_BITNESS eq 32
  ret $RetSize
else
  ret
endif

align ALIGN_CODE
@@Different:
if COMP_NOCASE
  xor eax, 20h
  cmp $ChrReg(rax), CHR ptr [xcx + xdx]                 ;Do they differ only in BIT05?
  jne @@Calculate
  or eax, 20h
  sub eax, "a"
  cmp eax, 26
  jae @@Calculate
  add xcx, sizeof(CHR)                                  ;Same letter, only the case is different
if COMP_LIMITED
  cmp xcx, $End
  jae @@Equal                                           ;Limit reached
endif
  movzx eax, CHR ptr [xcx]                              ;Next 2 characters here: fewer jumps
  cmp $ChrReg(rax), CHR ptr [xcx + xdx]
  jne @@Different
  add xcx, sizeof(CHR)
  test eax, eax
  jz @@Exit                                             ;Both strings end here
if COMP_LIMITED
  cmp xcx, $End
  jae @@Equal                                           ;Limit reached
endif
  movzx eax, CHR ptr [xcx]
  cmp $ChrReg(rax), CHR ptr [xcx + xdx]
  je @@Next
  jmp @@Different
@@Calculate:
  movzx eax, CHR ptr [xcx]
  movzx $Chr2, CHR ptr [xcx + xdx]
  sub eax, "a"                                          ;Both characters are reduced by "a",
  sub $Chr2, "a"                                        ;  so the difference doesn't change
  cmp eax, 26
  jae @F
  sub eax, 20h                                          ;"a".."z" => "A".."Z"
@@:
  cmp $Chr2, 26
  jae @F
  sub $Chr2, 20h
@@:
  sub eax, $Chr2
  if TARGET_BITNESS eq 32
    ret $RetSize
  else
    ret
  endif
else
  movzx ecx, CHR ptr [xcx + xdx]
  sub eax, ecx
  if TARGET_BITNESS eq 32
    ret $RetSize
  else
    ret
  endif
endif
ProcName endp

OPTION PROC:DEFAULT
