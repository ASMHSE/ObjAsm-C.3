; ==================================================================================================
; Title:      xxxxDivRemEx_XP.inc
; Author:     G. Friedrich
; Version:    C.1.0
; Notes:      Version C.1.0, December 2026
;               - Initial release. Replaces uxxxDivRem_XP.inc and sxxxDivRem_XP.inc.
;               - The including file must define ProcName and $Signed (0 or 1).
;               - Bitness and platform independent code.
;               - No stack frame.
; ==================================================================================================


;64 bit: the stack pointer isn't changed, so that an exception can be unwound.
;The return value OF = 1 is set immediately before leaving the procedure.

if TARGET_BITNESS eq 32
  @Pushed = 12 + 8*$Signed
  @N0 equ <[esp + @Pushed + 4]>
  @N1 equ <[esp + @Pushed + 8]>
  @N2 equ <[esp + @Pushed + 12]>
  @N3 equ <[esp + @Pushed + 16]>
  $Q1 textequ <DWORD ptr [esp + @Pushed + 4]>           ;High word of the quotient
  $SC textequ <DWORD ptr [esp + @Pushed + 8]>           ;Shift count
  $D0 textequ <DWORD ptr [esp + @Pushed + 20]>
  $DH textequ <DWORD ptr [esp + @Pushed + 24]>
  $SQ textequ <DWORD ptr [esp]>                         ;Sign of the quotient
  $SR textequ <DWORD ptr [esp + 4]>                     ;Sign of the remainder
  $D1 textequ <ebp>
  $U1 textequ <esi>
  $U0 textequ <edi>
else
  $Q1 textequ <QWORD ptr [rsp + 8]>
  $SC textequ <QWORD ptr [rsp + 16]>
  $SQ textequ <QWORD ptr [rsp + 24]>
  $SR textequ <QWORD ptr [rsp + 32]>
  $D0 textequ <r10>
  $D1 textequ <r11>
  $U1 textequ <r8>
  $U0 textequ <r9>
endif

; --------------------------------------------------------------------------------------------------
; Macro:      DivStep
; Purpose:    Divide 3 words by 2 words.
; Arguments:  Arg1: Low word of the dividend, xdx:xax = high words.
; Return:     xcx = quotient, xbx:Arg1 = remainder.

DivStep macro LowWord:req
  local TooLarge, Adjust, Done
  cmp xdx, $D1
  jae TooLarge
  div $D1
  mov xcx, xax
  mov xbx, xdx
  mul $D0
  sub LowWord, xax
  sbb xbx, xdx
  jnc Done
Adjust:
  dec xcx
  add LowWord, $D0
  adc xbx, $D1
  jnc Adjust
  jmp Done
TooLarge:                                               ;Start with the quotient 2^32 or 2^64
  mov xbx, xax
  xor ecx, ecx
  sub xbx, $D0
  jmp Adjust
Done:
endm

if $Signed
  $ArgType textequ <SXWORD>
else
  $ArgType textequ <XWORD>
endif

OPTION PROC:NONE

.code
align ALIGN_CODE
ProcName proc xDividendLoLo:$ArgType, xDividendHiLo:$ArgType, \
              xDividendLoHi:$ArgType, xDividendHiHi:$ArgType, \
              xDivisorLo:$ArgType, xDivisorHi:$ArgType
if TARGET_BITNESS eq 32
  push ebp
  push esi
  push edi
  if $Signed
    mov edx, [esp + 28]                                 ;Dividend
    mov ebx, edx
    mov eax, [esp + 24]
    sar ebx, 31
    mov esi, [esp + 20]
    mov edi, [esp + 16]
    push ebx                                            ;Sign of the remainder
    jz @F
    xor edi, ebx
    xor esi, ebx
    xor eax, ebx
    xor edx, ebx
    sub edi, ebx
    sbb esi, ebx
    sbb eax, ebx
    sbb edx, ebx
@@:
    mov ebp, [esp + 40]                                 ;Divisor
    mov ecx, ebp
    sar ecx, 31
    xor ebx, ecx
    push ebx                                            ;Sign of the quotient
    mov ebx, $D0
    test ecx, ecx
    jz @F
    xor ebx, ecx
    xor ebp, ecx
    sub ebx, ecx
    sbb ebp, ecx
    mov $D0, ebx
@@:
  else
    mov edx, @N3
    mov eax, @N2
    mov esi, @N1
    mov edi, @N0
    mov ebp, $DH
    mov ebx, $D0
  endif
else
  mov rax, r8                                           ;rdx:rax:r8:r9 = dividend
  mov r8, rdx
  mov rdx, r9
  mov r9, rcx
  mov r10, [rsp + 40]                                   ;r11:r10 = divisor
  mov r11, [rsp + 48]
  if $Signed
    mov rbx, rdx
    sar rbx, 63
    mov $SR, rbx
    jz @F
    xor r9, rbx
    xor r8, rbx
    xor rax, rbx
    xor rdx, rbx
    sub r9, rbx
    sbb r8, rbx
    sbb rax, rbx
    sbb rdx, rbx
@@:
    mov rcx, r11
    sar rcx, 63
    xor rbx, rcx
    mov $SQ, rbx
    test rcx, rcx
    jz @F
    xor r10, rcx
    xor r11, rcx
    sub r10, rcx
    sbb r11, rcx
@@:
  endif
endif

  ;Overflow if the high part of the dividend isn't less than the divisor
if TARGET_BITNESS eq 32
  cmp eax, ebx
else
  cmp rax, r10
endif
  mov xcx, xdx
  sbb xcx, $D1
  jae @@Overflow

  bsr xcx, $D1
  jz @@OneWord
  xor ecx, TARGET_BITNESS - 1                           ;Leading zeros of the divisor
  shld xdx, xax, cl
  shld xax, $U1, cl
  shld $U1, $U0, cl
  shl $U0, cl
if TARGET_BITNESS eq 32
  shld ebp, ebx, cl
  shl ebx, cl
  mov $D0, ebx
else
  shld r11, r10, cl
  shl r10, cl
endif
  mov $SC, xcx

  DivStep $U1
  mov $Q1, xcx
  mov xdx, xbx
  mov xax, $U1
  DivStep $U0
  mov xax, xcx
  mov xdx, $Q1
  mov xcx, $SC
  shrd $U0, xbx, cl
  shr xbx, cl
  mov xcx, $U0

@@Finish:                                               ;xdx:xax = quotient, xbx:xcx = remainder
if $Signed
  test xdx, xdx
  js @@CheckSign
@@SetSigns:
  mov $U1, $SQ
  mov $U0, $SR
  xor xax, $U1
  xor xdx, $U1
  sub xax, $U1
  sbb xdx, $U1
  xor xcx, $U0
  xor xbx, $U0
  sub xcx, $U0
  sbb xbx, $U0
endif
if TARGET_BITNESS eq 32
  if $Signed
    add esp, 8
  endif
  pop edi
  pop esi
  pop ebp
  test eax, eax                                         ;OF = 0
  ret 24
else
  test rax, rax                                         ;OF = 0
  ret
endif

align ALIGN_CODE
@@OneWord:                                              ;xdx = 0 here
  mov xdx, xax
  mov xax, $U1
if TARGET_BITNESS eq 32
  div ebx
else
  div r10
endif
  mov xcx, xax
  mov xax, $U0
if TARGET_BITNESS eq 32
  div ebx
else
  div r10
endif
  xchg xcx, xdx
  xor ebx, ebx
  jmp @@Finish

if $Signed
@@CheckSign:                                            ;Only the smallest number is valid
  cmp $SQ, 0
  je @@Overflow
  test xax, xax
  jnz @@Overflow
  lea $U1, [xdx + xdx]
  test $U1, $U1
  jz @@SetSigns
endif

@@Overflow:
if TARGET_BITNESS eq 32
  if $Signed
    add esp, 8
  endif
  pop edi
  pop esi
  pop ebp
  mov al, 7Fh
  inc al                                                ;OF = 1
  ret 24
else
  mov al, 7Fh
  inc al                                                ;OF = 1
  ret
endif
ProcName endp

OPTION PROC:DEFAULT
