; ==================================================================================================
; Title:      dec2xword_TX.inc
; Author:     G. Friedrich
; Version:    C.1.4
; Notes:      Version C.1.0, October 2017
;               - Initial release.
;             Version C.1.1 August 2023
;               - Proc frame bug corrected.
;             Version C.1.2, December 2026
;               - Too large numbers are reported as failed.
;             Version C.1.3, December 2026
;               - Faster loop, no registers are saved.
;             Version C.1.4, December 2026
;               - Too small negative numbers and a sign without digits are reported as failed.
;               - Negative numbers have their own loop.
; ==================================================================================================


; --------------------------------------------------------------------------------------------------
; Procedure:  dec2dwordA/dec2dwordW/dec2qwordA/dec2qwordW
; Purpose:    Convert a decimal string to a DWORD/QWORD.
; Arguments:  Arg1: -> Source string. Possible leading characters are " ", tab, "+" and "-",
;                   followed by a sequence of chars between "0".."9" and finalized by a ZTC.
;                   Other characters terminate the convertion returning zero, like a sign without
;                   digits and numbers that do not fit in a DWORD/QWORD.
;                   Range: -2^31..2^32-1 (DWORD) and -2^63..2^64-1 (QWORD).
; Return:     eax = Converted DWORD/QWORD.
;             ecx = Conversion result. Zero if succeeded, otherwise failed.

if TARGET_BITNESS eq 32
  $Str  textequ <ecx>
  $Num  textequ <edx>
else
  $Str  textequ <rcx>
  $Num  textequ <r8>
endif

OPTION PROC:NONE

.code
align ALIGN_CODE
ProcName proc pString:POINTER
if TARGET_BITNESS eq 32
  mov ecx, [esp + 4]                                    ;ecx -> String
elseif @InStr(1, %ProcName, <dword>)
  mov r9d, 0FFFFFFFFh                                   ;Largest result
else
  mov r9, 1999999999999999h                             ;Overflow check: (2^64 - 1)/10
endif
  xor $Num, $Num
@@:
  movzx eax, CHR ptr [$Str]
  add $Str, sizeof(CHR)
  cmp eax, " "                                          ;Skip leading blanks
  je @B
  cmp eax, 9
  je @B
  cmp eax, "-"
  je @@Minus
  cmp eax, "+"                                          ;Skip "+" 1 time
  jne @@Digit
  movzx eax, CHR ptr [$Str]                             ;At least one digit must follow
  add $Str, sizeof(CHR)

;The speed of both loops depends on their addresses: 16*N in 64 bit and 16*N + 8 in 32 bit
align ALIGN_CODE
@@Digit:
  sub eax, "0"
  cmp eax, 9
  ja @@Failed
if TARGET_BITNESS eq 32
  cmp edx, 19999999h                                    ;Overflow check: (2^32 - 1)/10
  ja @@Failed
  lea edx, [edx + 4*edx]
  add edx, edx
  add edx, eax                                          ;edx = eax + 10*edx
  jc @@Failed
elseif @InStr(1, %ProcName, <dword>)
  lea r8, [r8 + 4*r8]
  lea r8, [rax + 2*r8]                                  ;r8 = rax + 10*r8
  cmp r8, r9
  ja @@Failed
else
  cmp r8, r9
  ja @@Failed
  lea r8, [r8 + 4*r8]
  add r8, r8
  add r8, rax                                           ;r8 = rax + 10*r8
  jc @@Failed
endif
  movzx eax, CHR ptr [$Str]
  add $Str, sizeof(CHR)
  test eax, eax                                         ;Check for ZTC
  jnz @@Digit

  mov xax, $Num
  xor ecx, ecx                                          ;Success flag
if TARGET_BITNESS eq 32
  ret 4
else
  ret
endif

@@Minus:
if TARGET_BITNESS eq 64
  if @InStr(1, %ProcName, <dword>)
    mov r9d, 80000000h                                  ;Largest absolute value = 2^31
  else
    mov r9, 0CCCCCCCCCCCCCCCh                           ;Overflow check: 2^63/10
  endif
endif
  movzx eax, CHR ptr [$Str]                             ;At least one digit must follow
  add $Str, sizeof(CHR)

if TARGET_BITNESS eq 64
  align 16
else
  align ALIGN_CODE
endif
@@NegDigit:
  sub eax, "0"
  cmp eax, 9
  ja @@Failed
if TARGET_BITNESS eq 32
  cmp edx, 0CCCCCCCh                                    ;Overflow check: 2^31/10
  ja @@Failed
  lea edx, [edx + 4*edx]
  lea edx, [eax + 2*edx]                                ;edx = eax + 10*edx <= 2^31 + 1
elseif @InStr(1, %ProcName, <dword>)
  lea r8, [r8 + 4*r8]
  lea r8, [rax + 2*r8]                                  ;r8 = rax + 10*r8
  cmp r8, r9
  ja @@Failed
else
  cmp r8, r9
  ja @@Failed
  lea r8, [r8 + 4*r8]
  lea r8, [rax + 2*r8]                                  ;r8 = rax + 10*r8 <= 2^63 + 1
endif
  movzx eax, CHR ptr [$Str]
  add $Str, sizeof(CHR)
  test eax, eax                                         ;Check for ZTC
  jnz @@NegDigit

  mov xax, $Num
  neg xax                                               ;Sign correction
if TARGET_BITNESS eq 32
  test eax, eax
  jg @@Failed                                           ;Smaller than -2^31
elseife @InStr(1, %ProcName, <dword>)
  test rax, rax
  jg @@Failed                                           ;Smaller than -2^63
endif
  xor ecx, ecx                                          ;Success flag
if TARGET_BITNESS eq 32
  ret 4
else
  ret
endif

@@Failed:
  xor eax, eax
  mov ecx, -1
if TARGET_BITNESS eq 32
  ret 4
else
  ret
endif
ProcName endp

OPTION PROC:DEFAULT
