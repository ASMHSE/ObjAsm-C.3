; ==================================================================================================
; Title:      dec2xword_TX.inc
; Author:     G. Friedrich
; Version:    C.1.3
; Notes:      Version C.1.0, October 2017
;               - Initial release.
;             Version C.1.1 August 2023
;               - Proc frame bug corrected.
;             Version C.1.2, December 2026
;               - Too large numbers are reported as failed.
;             Version C.1.3, December 2026
;               - Faster loop, no registers are saved.
; ==================================================================================================


; --------------------------------------------------------------------------------------------------
; Procedure:  dec2dwordA/dec2dwordW/dec2qwordA/dec2qwordW
; Purpose:    Convert a decimal string to a DWORD/QWORD.
; Arguments:  Arg1: -> Source string. Possible leading characters are " ", tab, "+" and "-",
;                   followed by a sequence of chars between "0".."9" and finalized by a ZTC.
;                   Other characters terminate the convertion returning zero, like numbers that
;                   do not fit in a DWORD/QWORD.
; Return:     eax = Converted DWORD/QWORD.
;             ecx = Conversion result. Zero if succeeded, otherwise failed.

if TARGET_BITNESS eq 32
  $Str  textequ <ecx>
  $Num  textequ <edx>
  $Sign textequ <ebx>
else
  $Str  textequ <rcx>
  $Num  textequ <r8>
  $Sign textequ <rdx>
endif

OPTION PROC:NONE

.code
align ALIGN_CODE
ProcName proc pString:POINTER
if TARGET_BITNESS eq 32
  push ebx
  mov ecx, [esp + 8]                                    ;ecx -> String
elseif @InStr(1, %ProcName, <dword>)
  mov r9d, 0FFFFFFFFh                                   ;Largest result
else
  mov r9, 1999999999999999h                             ;Overflow check: (2^64 - 1)/10
endif
  xor $Num, $Num
  xor $Sign, $Sign
@@:
  movzx eax, CHR ptr [$Str]
  add $Str, sizeof(CHR)
  cmp eax, " "                                          ;Skip leading blanks
  je @B
  cmp eax, 9
  je @B
  cmp eax, "+"                                          ;Skip "+" 1 time
  je @@NextChar
  cmp eax, "-"
  jne @@Digit
  not $Sign
  jmp @@NextChar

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
@@NextChar:
  movzx eax, CHR ptr [$Str]
  add $Str, sizeof(CHR)
  test eax, eax                                         ;Check for ZTC
  jnz @@Digit

  lea xax, [$Num + $Sign]                               ;Sign correction
  xor ecx, ecx                                          ;Success flag
  xor xax, $Sign
if TARGET_BITNESS eq 32
  pop ebx
  ret 4
else
  ret
endif

@@Failed:
  xor eax, eax
  mov ecx, -1
if TARGET_BITNESS eq 32
  pop ebx
  ret 4
else
  ret
endif
ProcName endp

OPTION PROC:DEFAULT
