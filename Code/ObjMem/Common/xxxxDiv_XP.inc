; ==================================================================================================
; Title:      xxxxDiv_XP.inc
; Author:     G. Friedrich
; Version:    C.1.0
; Notes:      Version C.1.0, December 2026
;               - Initial release. Replaces the separate sources of all divisions with double words.
;               - The including file must define ProcName, $Signed (0 or 1) and $Result (DIV_QUO,
;                 DIV_REM or DIV_BOTH).
;               - Bitness and platform independent code.
;               - The divisor is normalized, so only one division and one multiplication are needed.
;               - No stack frame and no loops.
; ==================================================================================================


;64 bit: the stack pointer isn't changed, so that a division exception can be unwound.

DIV_QUO  equ 1
DIV_REM  equ 2
DIV_BOTH equ 3

if TARGET_BITNESS eq 32
  @N0 equ 4                                             ;Stack positions of the arguments
  @N1 equ 8
  @D0 equ 12
  @D1 equ 16
endif

; --------------------------------------------------------------------------------------------------
; Macro:      ApplySign
; Purpose:    Negate a double word if the mask is -1.
; Arguments:  Arg1: Low word.
;             Arg2: High word.
;             Arg3: Mask register, 0 or -1.

ApplySign macro LoWord:req, HiWord:req, Mask:req
  xor LoWord, Mask
  xor HiWord, Mask
  sub LoWord, Mask
  sbb HiWord, Mask
endm

if $Signed
  $ArgType textequ <SXWORD>
else
  $ArgType textequ <XWORD>
endif

; --------------------------------------------------------------------------------------------------
; Macro:      Leave4
; Purpose:    Return, or jump to the code that sets the signs.
; Arguments:  Arg1: 0 to return.
;             Arg2: Label of the code that sets the signs.

Leave4 macro Negative:req, ExitLabel:req
  if Negative
    jmp ExitLabel
  elseif TARGET_BITNESS eq 32
    ret 16
  else
    ret
  endif
endm

; --------------------------------------------------------------------------------------------------
; Macro:      DivCode
; Purpose:    Complete division code up to the return.
; Arguments:  Arg1: 0 if both numbers are positive or unsigned, otherwise 1.

if TARGET_BITNESS eq 32
DivCode macro Negative:req
  local TwoDivisions, Hard, Exit, Correct, Corrected
  if Negative
    @S = 8
    push esi
    push edi
    mov eax, [esp + @S + @N1]
    mov ecx, [esp + @S + @N0]
    cdq
    mov edi, edx                                        ;edi = sign of the remainder
    ApplySign ecx, eax, edx
    mov [esp + @S + @N0], ecx
    mov [esp + @S + @N1], eax
    mov eax, [esp + @S + @D1]
    mov ecx, [esp + @S + @D0]
    cdq
    mov esi, edx
    xor esi, edi                                        ;esi = sign of the quotient
    ApplySign ecx, eax, edx
    mov edx, [esp + @S + @N1]
  else
    @S = 0
    mov eax, [esp + @D1]
    mov ecx, [esp + @D0]
    mov edx, [esp + @N1]
  endif
  test eax, eax
  jnz Hard

  ;The divisor has only one word
  cmp edx, ecx
  jae TwoDivisions
  mov eax, [esp + @S + @N0]
  div ecx
  if $Result eq DIV_QUO
    xor edx, edx
  elseif $Result eq DIV_REM
    mov eax, edx
    xor edx, edx
  else
    mov ecx, edx
    xor edx, edx
    xor ebx, ebx
  endif
  Leave4 Negative, Exit

align ALIGN_CODE
TwoDivisions:
  mov eax, edx
  xor edx, edx
  div ecx
  if $Result eq DIV_BOTH
    mov ebx, eax                                        ;High word of the quotient
  elseif $Result eq DIV_QUO
    mov [esp + @S + @N1], eax
  endif
  mov eax, [esp + @S + @N0]
  div ecx
  if $Result eq DIV_QUO
    mov edx, [esp + @S + @N1]
  elseif $Result eq DIV_REM
    mov eax, edx
    xor edx, edx
  else
    mov ecx, edx
    mov edx, ebx
    xor ebx, ebx
  endif
  Leave4 Negative, Exit

align ALIGN_CODE
Hard:                                                   ;edx = N1, eax = D1, ecx = D0
  if $Result ne DIV_BOTH
    push ebx
    @P = @S + 12
  else
    @P = @S + 8
  endif
  push esi
  push edi
  mov esi, eax
  mov ebx, ecx
  mov eax, edx
  mov edi, [esp + @P + @N0]
  bsr ecx, esi
  xor ecx, 31                                           ;Leading zeros of the divisor
  xor edx, edx
  shld edx, eax, cl                                     ;edx::eax::edi = dividend
  shld eax, edi, cl
  shl edi, cl
  shld esi, ebx, cl                                     ;esi::ebx = divisor
  shl ebx, cl
  div esi                                               ;Quotient or quotient + 1
  if $Result eq DIV_QUO
    mov ecx, edx
    mov esi, eax
    mul ebx
    cmp edi, eax
    mov eax, esi
    sbb ecx, edx
    jc Correct                                          ;Rare
Corrected:
    xor edx, edx
  else
    mov [esp + @P + @D1], ecx
    mov ecx, edx
    if $Result eq DIV_BOTH
      mov [esp + @P + @D0], eax
    endif
    mul ebx
    sub edi, eax                                        ;ecx::edi = remainder
    sbb ecx, edx
    mov edx, ecx
    jc Correct                                          ;Rare
Corrected:
    mov ecx, [esp + @P + @D1]
    shrd edi, edx, cl
    shr edx, cl
    if $Result eq DIV_BOTH
      mov ebx, edx
      mov ecx, edi
      mov eax, [esp + @P + @D0]
      xor edx, edx
    else
      mov eax, edi
    endif
  endif
  pop edi
  pop esi
  if $Result ne DIV_BOTH
    pop ebx
  endif

  if Negative
Exit:
    if $Result eq DIV_REM
      ApplySign eax, edx, edi
    else
      ApplySign eax, edx, esi
      if $Result eq DIV_BOTH
        ApplySign ecx, ebx, edi
      endif
    endif
    pop edi
    pop esi
  endif
  ret 16

align ALIGN_CODE
Correct:                                                ;The quotient is too large by 1
  if $Result eq DIV_QUO
    dec eax
  else
    add edi, ebx
    adc edx, esi
    if $Result eq DIV_BOTH
      dec DWORD ptr [esp + @P + @D0]
    endif
  endif
  jmp Corrected
endm

else

DivCode macro Negative:req
  local TwoDivisions, Hard, Exit, Correct, Corrected, Short
  if Negative
    mov r10, rdx
    mov rax, r9
    sar r10, 63
    sar rax, 63
    ApplySign rcx, rdx, r10
    ApplySign r8, r9, rax
    xor rax, r10
    mov [rsp + 8], r10                                  ;Sign of the remainder
    mov [rsp + 16], rax                                 ;Sign of the quotient
  endif
  test r9, r9
  jnz Hard

  ;The divisor has only one word
  cmp rdx, r8
  jae TwoDivisions
  mov rax, rcx
  or rcx, r8
  shr rcx, 32
  or rcx, rdx
  jz Short
  div r8
  if $Result eq DIV_QUO
    xor edx, edx
  elseif $Result eq DIV_REM
    mov rax, rdx
    xor edx, edx
  else
    mov rcx, rdx
    xor edx, edx
    xor ebx, ebx
  endif
  Leave4 Negative, Exit

align ALIGN_CODE
Short:                                                  ;All values below 2^32
  div r8d
  if $Result eq DIV_QUO
    xor edx, edx
  elseif $Result eq DIV_REM
    mov eax, edx
    xor edx, edx
  else
    mov ecx, edx
    xor edx, edx
    xor ebx, ebx
  endif
  Leave4 Negative, Exit

align ALIGN_CODE
TwoDivisions:
  mov rax, rdx
  xor edx, edx
  div r8
  mov r11, rax                                          ;High word of the quotient
  mov rax, rcx
  div r8
  if $Result eq DIV_QUO
    mov rdx, r11
  elseif $Result eq DIV_REM
    mov rax, rdx
    xor edx, edx
  else
    mov rcx, rdx
    mov rdx, r11
    xor ebx, ebx
  endif
  Leave4 Negative, Exit

align ALIGN_CODE
Hard:
  mov r10, rcx
  mov rax, rdx
  bsr rcx, r9
  xor ecx, 63                                           ;Leading zeros of the divisor
  xor edx, edx
  shld rdx, rax, cl                                     ;rdx:rax:r10 = dividend
  shld rax, r10, cl
  shl r10, cl
  shld r9, r8, cl                                       ;r9:r8 = divisor
  shl r8, cl
  div r9                                                ;Quotient or quotient + 1
  mov r11, rdx
  if $Result eq DIV_QUO
    mov rcx, rax
    mul r8
    cmp r10, rax
    mov rax, rcx
    sbb r11, rdx
    jc Correct                                          ;Rare
Corrected:
    xor edx, edx
  else
    if $Result eq DIV_BOTH
      mov rbx, rax
    endif
    mul r8
    sub r10, rax                                        ;r11:r10 = remainder
    sbb r11, rdx
    jc Correct                                          ;Rare
Corrected:
    shrd r10, r11, cl
    shr r11, cl
    if $Result eq DIV_BOTH
      mov rax, rbx
      xor edx, edx
      mov rcx, r10
      mov rbx, r11
    else
      mov rax, r10
      mov rdx, r11
    endif
  endif

  if Negative
Exit:
    if $Result eq DIV_REM
      mov r10, [rsp + 8]
      ApplySign rax, rdx, r10
    else
      mov r10, [rsp + 16]
      ApplySign rax, rdx, r10
      if $Result eq DIV_BOTH
        mov r10, [rsp + 8]
        ApplySign rcx, rbx, r10
      endif
    endif
  endif
  ret

align ALIGN_CODE
Correct:                                                ;The quotient is too large by 1
  if $Result eq DIV_QUO
    dec rax
  else
    add r10, r8
    adc r11, r9
    if $Result eq DIV_BOTH
      dec rbx
    endif
  endif
  jmp Corrected
endm
endif

OPTION PROC:NONE

.code
align ALIGN_CODE
ProcName proc xDividendLo:$ArgType, xDividendHi:$ArgType, xDivisorLo:$ArgType, xDivisorHi:$ArgType
if $Signed
  if TARGET_BITNESS eq 32
    mov eax, [esp + @N1]
    or eax, [esp + @D1]
  else
    mov rax, rdx
    or rax, r9
  endif
  js @@Negative                                         ;At least one number is negative
endif
  DivCode 0

if $Signed
align ALIGN_CODE
@@Negative:
  DivCode 1
endif
ProcName endp

OPTION PROC:DEFAULT
