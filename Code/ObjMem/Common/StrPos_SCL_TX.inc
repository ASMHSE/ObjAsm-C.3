; ==================================================================================================
; Title:      StrPos_SCL_TX.inc
; Author:     G. Friedrich
; Version:    C.1.0
; Notes:      Version C.1.0, December 2026
;               - Initial release.
;               - Character and bitness neutral code.
;               - Used for StrPos (POS_LIMITED = FALSE) and StrCPos (POS_LIMITED = TRUE).
;               - The strings are read only once, their lengths are not needed.
;               - If string 1 ends while an occurrence is checked, there can't be a later one.
;               - Page safe: characters behind the ZTC or the limit are not read.
; ==================================================================================================


if TARGET_BITNESS eq 32
  $Str2  textequ <esi>                                  ;-> String2
  $Cand  textequ <edi>                                  ;-> Occurrence that is checked
  $Chr   textequ <ebx>
  $End   textequ <[esp + 24]>                           ;-> First BYTE beyond the limit
  $First textequ <edx>                                  ;First character of string 2
else
  $Str2  textequ <rdx>
  $Cand  textequ <r11>
  $Chr   textequ <r10d>
  $End   textequ <r8>
  $First textequ <r9d>
endif

; --------------------------------------------------------------------------------------------------
; Procedure:  StrPosA_SCL / StrPosW_SCL
; Purpose:    Find the first occurrence of string 2 in string 1.
; Arguments:  Arg1: -> String 1.
;             Arg2: -> String 2 = string to search for.
; Return:     xax -> Occurrence or NULL if not found. An empty string 2 is never found.

; --------------------------------------------------------------------------------------------------
; Procedure:  StrCPosA_SCL / StrCPosW_SCL
; Purpose:    Find the first occurrence of string 2 in string 1 with length limitation.
;             Characters beyond dMaxChars are not evaluated, so string 1 may have no ZTC there.
; Arguments:  Arg1: -> String 1.
;             Arg2: -> String 2 = string to search for.
;             Arg3: Maximal character count of string 1. -1 = no limitation.
; Return:     xax -> Occurrence or NULL if not found. An empty string 2 is never found.

if POS_LIMITED
  $RetSize = 12
else
  $RetSize = 8
endif

OPTION PROC:NONE

.code
align ALIGN_CODE
if POS_LIMITED
ProcName proc pString1:POINTER, pString2:POINTER, dMaxChars:DWORD
else
ProcName proc pString1:POINTER, pString2:POINTER
endif
if TARGET_BITNESS eq 32
  mov ecx, [esp + 4]                                    ;ecx -> String1
  mov edx, [esp + 8]                                    ;edx -> String2
endif
if POS_LIMITED
if TARGET_BITNESS eq 32
  mov eax, [esp + 12]                                   ;eax = dMaxChars
  test eax, eax
  jz @@Zero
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
  jz @@Zero
  lea r8, [rcx + sizeof(CHR)*rax]                       ;r8 -> end = first BYTE beyond the limit
endif
endif
if TARGET_BITNESS eq 32
  push ebx
  push esi
  push edi
  mov esi, edx
endif
  movzx $First, CHR ptr [$Str2]
  test $First, $First
  jz @@Null                                             ;String2 is empty

align ALIGN_CODE
@@Char:
repeat 4                                                ;Fewer jumps
  movzx eax, CHR ptr [xcx]
  add xcx, sizeof(CHR)
  cmp eax, $First
  je @@Check
  test eax, eax
  jz @@Null
if POS_LIMITED
  cmp xcx, $End
  jae @@Null
endif
endm
  jmp @@Char

align ALIGN_CODE
@@Null:
  xor eax, eax
@@Exit:
if TARGET_BITNESS eq 32
  pop edi
  pop esi
  pop ebx
  ret $RetSize
else
  ret
endif

align ALIGN_CODE
@@Check:                                                ;The first character fits, check the others
  sub xcx, sizeof(CHR)                                  ;xcx -> occurrence
  mov eax, sizeof(CHR)
@@CheckChar:
  movzx $Chr, CHR ptr [$Str2 + xax]
  test $Chr, $Chr
  jz @@Found
if POS_LIMITED
  lea $Cand, [xcx + xax]
  cmp $Cand, $End
  jae @@Null                                            ;Limit reached
endif
  cmp $SubReg($Chr, sizeof(CHR)), CHR ptr [xcx + xax]
  jne @@CheckEnd
  add xax, sizeof(CHR)
  jmp @@CheckChar
@@CheckEnd:
  cmp CHR ptr [xcx + xax], 0
  je @@Null                                             ;String1 is too short for a later occurrence
  add xcx, sizeof(CHR)
if POS_LIMITED
  cmp xcx, $End
  jae @@Null                                            ;Limit reached
endif
  jmp @@Char
@@Found:
  mov xax, xcx
  jmp @@Exit

if POS_LIMITED
@@Zero:
if TARGET_BITNESS eq 32
  ret $RetSize
else
  ret
endif
endif
ProcName endp

OPTION PROC:DEFAULT
